using Microsoft.Data.Sqlite;

/// @brief Compare a fresh native-only import with a known combined catalog without writing to either.
internal static class ArkhamChecks {
    /// @brief Use a read-only connection string for both catalogs, including the attached reference.
    static string ReadOnly(string file) => new SqliteConnectionStringBuilder {
        DataSource = Path.GetFullPath(file), Mode = SqliteOpenMode.ReadOnly, Pooling = false
    }.ToString();

    /// @brief Reject a single missing or changed native field, including the original voice reference.
    static void SameRows(SqliteConnection connection, string projection) {
        using SqliteCommand cmd = connection.CreateCommand();
        string incoming = "SELECT " + projection;
        string original = incoming.Replace(" FROM main.", " FROM original.", StringComparison.Ordinal);
        cmd.CommandText = $"SELECT EXISTS({incoming} EXCEPT {original}) OR EXISTS({original} EXCEPT {incoming})";
        if ((long)cmd.ExecuteScalar()! != 0) {
            throw new InvalidDataException("Changed source data in " + projection);
        }
    }

    /// @brief Require an approved build, full locale set and a direct character field for every gameplay credit.
    internal static void Verify(string original, string accessible) {
        using SqliteConnection connection = new(ReadOnly(accessible));
        connection.Open();
        using SqliteCommand cmd = connection.CreateCommand();
        cmd.CommandText = "PRAGMA trusted_schema=OFF; PRAGMA temp_store=MEMORY; PRAGMA query_only=ON; ATTACH DATABASE $file AS original";
        cmd.Parameters.AddWithValue("$file", Path.GetFullPath(original));
        cmd.ExecuteNonQuery();
        cmd.CommandText = """
            SELECT title_id FROM main.game WHERE (title_id,build_id) IN (
                ('batman-arkham-origins','steam-243683'),('batman-arkham-city','steam-3718300'),
                ('batman-arkham-knight','steam-13250859'))
            """;
        string game = cmd.ExecuteScalar() as string ?? throw new InvalidDataException("Unknown Arkham edition");
        SameRows(connection, "* FROM main.game");
        SameRows(connection, "* FROM main.source");
        SameRows(connection, "* FROM main.event");
        SameRows(connection, "event_id,id,start_ms,end_ms FROM main.cue");
        SameRows(connection, "* FROM main.wording");
        cmd.CommandText = """
            SELECT EXISTS(SELECT 1 FROM cue c JOIN event e ON e.id=c.event_id
                          WHERE c.event_id LIKE 'dialogue:%' AND c.speaker_id IS NOT e.character_id)
                OR EXISTS(SELECT 1 FROM wording WHERE origin != 'import')
                OR (SELECT count(DISTINCT locale) FROM wording) != 11
                OR EXISTS(SELECT 1 FROM pragma_foreign_key_check)
            """;
        if ((long)cmd.ExecuteScalar()! != 0) { throw new InvalidDataException("Unverified character or text"); }
        if (game == "batman-arkham-knight") {
            SameRows(connection, "event_id,id,kind FROM main.cue WHERE event_id LIKE 'movie:%'");
            cmd.CommandText = """
                SELECT count(*),sum(kind='thought'),sum(kind NOT IN ('thought','dialogue'))
                FROM cue WHERE event_id LIKE 'dialogue:%'
                """;
            using (SqliteDataReader kinds = cmd.ExecuteReader()) {
                if (!kinds.Read() || kinds.GetInt64(0) != 75950 || kinds.GetInt64(1) != 831 || kinds.GetInt64(2) != 0) {
                    throw new InvalidDataException("Expected 831 explicit Knight thought cues");
                }
            }
            cmd.CommandText = """
                SELECT count(*) FROM cue WHERE
                    (event_id='dialogue:Ace.upk#2498' AND kind='thought') OR
                    (event_id='dialogue:Ace.upk#3420' AND kind='dialogue')
                """;
            if ((long)cmd.ExecuteScalar()! != 2) { throw new InvalidDataException("Incorrect Ace channel"); }
            cmd.CommandText = "SELECT EXISTS(SELECT 1 FROM speaker) OR EXISTS(SELECT 1 FROM cue WHERE speaker_id IS NOT NULL)";
            if ((long)cmd.ExecuteScalar()! != 0) { throw new InvalidDataException("Knight has voice metadata only"); }
        } else {
            SameRows(connection, "event_id,id,kind FROM main.cue");
            SameRows(connection, "id,locale,name FROM main.speaker");
            SameRows(connection, "event_id,id,speaker_id FROM main.cue");
        }
        cmd.CommandText = """
            SELECT locale,count(*),count(name),count(voice_type),sum(kind='thought') FROM localized_cue
            WHERE event_id LIKE 'dialogue:%' GROUP BY locale ORDER BY locale
            """;
        using SqliteDataReader rows = cmd.ExecuteReader();
        while (rows.Read()) {
            Console.WriteLine($"{game} {rows.GetString(0)} lines={rows.GetInt64(1)} names={rows.GetInt64(2)} voices={rows.GetInt64(3)} thoughts={rows.GetInt64(4)}");
        }
    }
}
