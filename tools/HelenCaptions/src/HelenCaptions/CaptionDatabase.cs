using Microsoft.Data.Sqlite;

namespace HelenCaptions;

/// @brief Owns one local game catalog. Writers commit explicitly and readers never create files.
public sealed class CaptionDatabase : IDisposable {
    /// @brief A new, unpublished file belongs to this writer until the first successful commit.
    string? UnpublishedFile;
    /// @brief Open connection dedicated to this session and its active transaction.
    readonly SqliteConnection Connection;
    /// @brief Non-null only during a write session. Disposal rolls back uncommitted edits.
    readonly SqliteTransaction? Transaction;

    /// @brief Begin the transaction before exposing any write operations.
    CaptionDatabase(SqliteConnection connection, bool writable) {
        Connection = connection;
        Transaction = writable ? connection.BeginTransaction() : null;
    }

    /// @brief Reserve a new path exclusively, keeping existing edits safe from repeat imports.
    public static CaptionDatabase Create(string file, string game, string build) {
        ArgumentException.ThrowIfNullOrWhiteSpace(game);
        ArgumentException.ThrowIfNullOrWhiteSpace(build);
        using (File.Open(file, FileMode.CreateNew, FileAccess.Write, FileShare.None)) { }
        try {
            CaptionDatabase db = Connect(file, true);
            try {
                using StreamReader sql = new(typeof(CaptionDatabase).Assembly
                    .GetManifestResourceStream("HelenCaptions.Schema.sql") ?? throw new InvalidDataException("Missing schema"));
                db.Execute(sql.ReadToEnd());
                db.Execute("INSERT INTO game VALUES(1, $0, $1)", game, build);
                db.AddSource("author", """{"origin":"author"}""");
                db.UnpublishedFile = Path.GetFullPath(file);
                return db;
            } catch {
                db.Dispose();
                throw;
            }
        } catch {
            File.Delete(file);
            throw;
        }
    }

    /// @brief Refuse foreign schemas before allowing a caller to read or edit the database.
    public static CaptionDatabase Open(string file, bool writable = false) {
        CaptionDatabase db = Connect(file, writable);
        try {
            using SqliteCommand check = db.Command("""
                SELECT 1 FROM pragma_application_id, pragma_user_version, game
                WHERE application_id=1212371024 AND user_version=1 AND singleton=1
                """);
            if (check.ExecuteScalar() == null) {
                throw new InvalidDataException("Unsupported HelenCaptions database.");
            }
            return db;
        } catch {
            db.Dispose();
            throw;
        }
    }

    /// @brief Use explicit SQLite modes and release the file immediately on disposal.
    static CaptionDatabase Connect(string file, bool writable) {
        SqliteConnection connection = new(new SqliteConnectionStringBuilder {
            DataSource = Path.GetFullPath(file), ForeignKeys = true, Pooling = false,
            Mode = writable ? SqliteOpenMode.ReadWrite : SqliteOpenMode.ReadOnly
        }.ToString());
        try {
            connection.Open();
            return new CaptionDatabase(connection, writable);
        } catch {
            connection.Dispose();
            throw;
        }
    }

    /// @brief Keep external text out of SQL and bind optional source fields as database nulls.
    SqliteCommand Command(string sql, params object?[] values) {
        SqliteCommand cmd = Connection.CreateCommand();
        cmd.CommandText = sql;
        cmd.Transaction = Transaction;
        for (int i = 0; i < values.Length; ++i) {
            cmd.Parameters.AddWithValue("$" + i, values[i] ?? DBNull.Value);
        }
        return cmd;
    }

    /// @brief A completed transaction cannot be reused for further mutations.
    void Execute(string sql, params object?[] values) {
        if (Transaction?.Connection == null) {
            throw new InvalidOperationException("An active edit session is required.");
        }
        using SqliteCommand cmd = Command(sql, values);
        cmd.ExecuteNonQuery();
    }

    /// @brief Store original evidence once per source, including source-specific version data.
    public void AddSource(string id, string provenanceJson) =>
        Execute("INSERT INTO source VALUES($0,$1)", id, provenanceJson);

    /// @brief Register an event even when the original game shipped without any subtitle.
    public void AddEvent(string id, string source, string nativeKey, string path,
            string? characterId = null, string? voiceType = null) =>
        Execute("INSERT INTO event VALUES($0,$1,$2,$3,$4,$5)", id, source, nativeKey, path, characterId, voiceType);

    /// @brief Give each interval its own key so simultaneous lines and multiple speakers remain independent.
    public void AddCue(string eventId, string cue, string kind, long? startMs, long? endMs, string? speaker) =>
        Execute("INSERT INTO cue VALUES($0,$1,$2,$3,$4,$5)", eventId, cue, kind, startMs, endMs, speaker);

    /// @brief Preserve original wording. Repeated imports into an occupied key fail.
    public void ImportText(string eventId, string cue, string locale, string text) {
        ArgumentException.ThrowIfNullOrWhiteSpace(text);
        Execute("INSERT INTO wording VALUES($0,$1,$2,'import',$3)", eventId, cue, locale, text);
    }

    /// @brief Add a translation or replace the author's revision without touching native text.
    public void SetText(string eventId, string cue, string locale, string text) {
        ArgumentException.ThrowIfNullOrWhiteSpace(text);
        Execute("""
            INSERT INTO wording VALUES($0,$1,$2,'author',$3)
            ON CONFLICT(event_id,cue_id,locale,origin) DO UPDATE SET body=excluded.body
            """, eventId, cue, locale, text);
    }

    /// @brief Approve the localized label and RGB accent for an identity across events.
    public void SetSpeaker(string id, string locale, string name, int rgb) =>
        Execute("""
            INSERT INTO speaker VALUES($0,$1,$2,$3)
            ON CONFLICT(id,locale) DO UPDATE SET name=excluded.name,rgb=excluded.rgb
            """, id, locale, name, rgb);

    /// @brief Resolve all localized lines for playback, or only fully timed intervals active at a position.
    public IReadOnlyList<Caption> Read(string eventId, string locale, long? positionMs = null) {
        if (positionMs < 0) {
            throw new ArgumentOutOfRangeException(nameof(positionMs));
        }
        using SqliteCommand cmd = Command("""
            SELECT id,kind,start_ms,end_ms,body,speaker_id,name,rgb,voice_type
            FROM localized_cue WHERE event_id=$0 AND locale=$1
            AND ($2 IS NULL OR (start_ms <= $2 AND end_ms > $2))
            ORDER BY start_ms, id
            """, eventId, locale, positionMs);
        using SqliteDataReader row = cmd.ExecuteReader();
        List<Caption> result = new();
        while (row.Read()) {
            result.Add(new Caption {
                Id = row.GetString(0), Kind = row.GetString(1),
                StartMs = row.IsDBNull(2) ? null : row.GetInt64(2),
                EndMs = row.IsDBNull(3) ? null : row.GetInt64(3),
                Text = row.GetString(4), SpeakerId = row.IsDBNull(5) ? null : row.GetString(5),
                Name = row.IsDBNull(6) ? null : row.GetString(6),
                Rgb = row.IsDBNull(7) ? null : row.GetInt32(7),
                VoiceType = row.IsDBNull(8) ? null : row.GetString(8)
            });
        }
        return result;
    }

    /// @brief Publish a complete write session. Close the session before reopening the database.
    public void Commit() {
        (Transaction ?? throw new InvalidOperationException("Read-only catalog.")).Commit();
        UnpublishedFile = null;
    }

    /// @brief Discard pending edits and release native SQLite file handles.
    public void Dispose() {
        Transaction?.Dispose();
        Connection.Dispose();
        if (UnpublishedFile != null) {
            File.Delete(UnpublishedFile);
            UnpublishedFile = null;
        }
    }
}
