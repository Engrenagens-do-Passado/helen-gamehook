using HelenCaptions;
using Microsoft.Data.Sqlite;
using System.Text.Json;

/// @brief Validate the strict native Asylum export independently of the optional authored editing workflow.
internal static class NativeEnglishChecks {
    /// @brief Count real database rows instead of trusting the importer's summary.
    static void Expect(SqliteConnection connection, string sql, long expected) {
        using SqliteCommand command = connection.CreateCommand();
        command.CommandText = sql;
        if (command.ExecuteScalar() is not long count || count != expected) {
            throw new InvalidDataException($"Expected {expected} for {sql}");
        }
    }

    /// @brief Verify all gaps refer to actual, uncaptioned events and no authored wording or credits slipped in.
    public static void Verify(string file, string report) {
        using SqliteConnection connection = new(new SqliteConnectionStringBuilder {
            DataSource = file, Mode = SqliteOpenMode.ReadOnly, Pooling = false
        }.ToString());
        connection.Open();
        Expect(connection, "SELECT count(*) FROM pragma_foreign_key_check", 0);
        Expect(connection, "SELECT count(*) FROM wording WHERE origin != 'import' OR locale != 'en'", 0);
        Expect(connection, "SELECT count(*) FROM speaker", 0);
        Expect(connection, "SELECT count(*) FROM event WHERE id LIKE 'wave:%'", 4184);
        Expect(connection, "SELECT count(*) FROM localized_cue WHERE event_id LIKE 'wave:%'", 3862);
        Expect(connection, "SELECT count(speaker_id) FROM cue WHERE event_id LIKE 'wave:%'", 1086);
        Expect(connection, "SELECT count(*) FROM cue c JOIN event e ON c.event_id=e.id WHERE c.speaker_id IS NOT e.character_id", 0);
        Expect(connection, "SELECT count(*) FROM localized_cue WHERE event_id LIKE 'movie:%' AND end_ms IS NOT NULL", 237);
        Expect(connection, "SELECT count(*) FROM localized_cue WHERE event_id LIKE 'movie:%' AND end_ms IS NULL", 2);
        Expect(connection, "SELECT count(DISTINCT event_id) FROM cue WHERE end_ms IS NOT NULL", 26);
        using SqliteCommand evidence = connection.CreateCommand();
        evidence.CommandText = "SELECT provenance FROM source WHERE id='audit:english'";
        string json = File.ReadAllText(report);
        if (evidence.ExecuteScalar() as string != json) throw new InvalidDataException("Coverage evidence differs");
        using JsonDocument audit = JsonDocument.Parse(json);
        JsonElement cinema = audit.RootElement.GetProperty("cinema");
        if (cinema.GetProperty("unbound").EnumerateObject().Count() != 13 ||
            cinema.GetProperty("videos").EnumerateObject().Count() != 45) {
            throw new InvalidDataException("Incomplete movie inventory");
        }
        HashSet<string> missing = new(StringComparer.Ordinal);
        HashSet<string> hashes = new(StringComparer.Ordinal);
        foreach (JsonElement row in audit.RootElement.GetProperty("gaps").EnumerateArray()) {
            if (!hashes.Add(row.GetProperty("sha256").GetString()!)) throw new InvalidDataException("Duplicate audio");
            foreach (JsonElement item in row.GetProperty("events").EnumerateArray()) {
                if (!missing.Add(item.GetString()!)) throw new InvalidDataException("Duplicate event");
            }
        }
        using SqliteCommand query = connection.CreateCommand();
        query.CommandText = "SELECT id FROM event WHERE id LIKE 'wave:%' EXCEPT SELECT event_id FROM cue";
        using SqliteDataReader rows = query.ExecuteReader();
        if (hashes.Count != 235 || missing.Count != 322) throw new InvalidDataException("Unexpected native gaps");
        while (rows.Read()) {
            if (!missing.Remove(rows.GetString(0))) throw new InvalidDataException("Unreported gap");
        }
        if (missing.Count != 0) throw new InvalidDataException("Incorrect gap report");
        VerifyTimes(file);
        Console.WriteLine("Native INT inventory, character IDs, untimed evidence and movie intervals passed.");
    }

    /// @brief Exercise two named scenes, the unnamed interval gap and a loading screen separately.
    static void VerifyTimes(string file) {
        using CaptionDatabase db = CaptionDatabase.Open(file);
        const string cave = "movie:Cave_B1_MixSyrum";
        const string scarecrow = "movie:Max_S3_sequence";
        if (db.Read(cave, "en").Count != 4 || db.Read(cave, "en", 0).Single().Id != "Cave_B1.CH6_Cave_seq1.07" ||
            db.Read(cave, "en", 1920).Count != 0 || db.Read(scarecrow, "en").Count != 2 ||
            db.Read(scarecrow, "en", 1259).Count != 0 || db.Read(scarecrow, "en", 1260).Single().Id != "Scarecrow_Taunts.SC_Inject.01" ||
            db.Read(scarecrow, "en", 4420).Count != 0 || db.Read("movie:Loading", "en").Count != 0 ||
            db.Read("movie:704_JokerTransform", "en", 52000).Count != 0) {
            throw new InvalidDataException("Unexpected native interval selection");
        }
    }
}