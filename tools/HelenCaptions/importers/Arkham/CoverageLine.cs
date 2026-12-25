using Microsoft.Data.Sqlite;

/// @brief One triggerable caption in the native reader's ordering. Keep exact text for the Knight mask index.
internal sealed class CoverageLine {
    /// @brief Start in milliseconds within a single event, not the campaign clock.
    internal long Start { get; }
    /// @brief Original localized body as stored, before any whitespace handling.
    internal string Body { get; }
    /// @brief Text key normalized exactly as in the x86 runtime.
    internal string Key { get; }
    /// @brief Optional localized label used in the prefixed lookup.
    internal string? Name { get; }
    /// @brief RGB participates in speaker consensus even when the visible names agree.
    internal int? Color { get; }

    /// @brief Preserve non-ASCII spaces and punctuation. Only these four ASCII separators collapse.
    internal static string Normalize(string input) {
        return string.Join(' ', input.Split([' ', '\t', '\r', '\n'], StringSplitOptions.RemoveEmptyEntries));
    }

    /// @brief Read a single nonempty source row. Partial speaker data cannot represent a native label.
    internal CoverageLine(SqliteDataReader row) {
        Start = row.GetInt64(1);
        Body = row.GetString(2);
        Key = Normalize(Body);
        Name = row.IsDBNull(3) ? null : row.GetString(3);
        Color = row.IsDBNull(4) ? null : row.GetInt32(4);
        if (Start < 0 || Key.Length == 0 || (Name == null) != (Color == null)) {
            throw new InvalidDataException("Invalid triggered caption");
        }
    }

    /// @brief Reproduce CaptionCatalog.ReadTriggered with case-sensitive event IDs and deterministic timing order.
    internal static Dictionary<string, List<CoverageLine>> Read(SqliteConnection db, string locale, bool asylum) {
        using SqliteCommand sql = db.CreateCommand();
        sql.CommandText = """
            SELECT event_id,start_ms,body,name,rgb FROM localized_cue
            WHERE locale=$locale AND start_ms IS NOT NULL AND end_ms IS NULL
            ORDER BY event_id,start_ms,id
            """;
        sql.Parameters.AddWithValue("$locale", locale);
        using SqliteDataReader rows = sql.ExecuteReader();
        Dictionary<string, List<CoverageLine>> tracks = new(StringComparer.Ordinal);
        while (rows.Read()) {
            string id = rows.GetString(0);
            if (!id.StartsWith(asylum ? "wave:" : "dialogue:", StringComparison.Ordinal)) {
                throw new InvalidDataException("Unexpected gameplay key");
            }
            if (!tracks.TryGetValue(id, out List<CoverageLine>? lines)) {
                lines = new();
                tracks.Add(id, lines);
            }
            CoverageLine line = new(rows);
            if (asylum && (lines.Count != 0 || line.Start != 0)) {
                throw new InvalidDataException("Unexpected Asylum track");
            }
            lines.Add(line);
        }
        if (tracks.Count == 0) { throw new InvalidDataException("No gameplay rows for " + locale); }
        return tracks;
    }
}
