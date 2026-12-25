using HelenCaptions;
using Microsoft.Data.Sqlite;

/// @brief Check additional City video subtitles against the original accessible import of Steam 3718300.
internal static class CityStereoChecks {
    /// @brief Reject both a missing observation and a zero result from the aggregate invariant.
    static void Require(SqliteConnection connection, string query, string reason) {
        using SqliteCommand check = connection.CreateCommand();
        check.CommandText = query;
        if (check.ExecuteScalar() is not 1L) { throw new InvalidDataException(reason); }
    }

    /// @brief Confirm unchanged original rows, native timing, missing credits and exclusive end times.
    internal static void Verify(string original, string expanded) {
        using SqliteConnection connection = new(new SqliteConnectionStringBuilder {
            DataSource = Path.GetFullPath(expanded), Mode = SqliteOpenMode.ReadOnly, Pooling = false
        }.ToString());
        connection.Open();
        using SqliteCommand attach = connection.CreateCommand();
        attach.CommandText = "PRAGMA trusted_schema=OFF; PRAGMA temp_store=MEMORY; PRAGMA query_only=ON; ATTACH DATABASE $file AS original";
        attach.Parameters.AddWithValue("$file", Path.GetFullPath(original));
        attach.ExecuteNonQuery();
        Require(connection, """
            SELECT (SELECT count(*) FROM game WHERE title_id='batman-arkham-city' AND build_id='steam-3718300')=1
              AND NOT EXISTS(SELECT * FROM game EXCEPT SELECT * FROM original.game)
              AND NOT EXISTS(SELECT 1 FROM pragma_foreign_key_check)
              AND (SELECT count(*) FROM original.localized_cue WHERE event_id LIKE 'movie:%')=760
              AND (SELECT count(*) FROM original.localized_cue WHERE event_id LIKE 'dialogue:%')=168782
              AND NOT EXISTS(SELECT * FROM original.localized_cue EXCEPT SELECT * FROM main.localized_cue)
              AND NOT EXISTS(SELECT * FROM main.localized_cue WHERE event_id NOT IN
                 (SELECT id FROM source WHERE json_extract(provenance,'$.directory')='MoviesStereo')
                 EXCEPT SELECT * FROM original.localized_cue)
            """, "City baseline or dialogue changed");
        Require(connection, """
            WITH extra AS (
              SELECT c.* FROM localized_cue c JOIN source s ON c.event_id=s.id
              WHERE json_extract(s.provenance,'$.directory')='MoviesStereo'
            )
            SELECT count(*)=3843 AND count(DISTINCT event_id)=20 AND count(name)=0 AND count(speaker_id)=0
              AND count(rgb)=0 AND sum(locale='en')=347 AND sum(locale='pt-BR')=352
              AND sum(event_id='movie:0_CW_Intro')=99 AND sum(event_id='movie:0_01')=0
              AND sum(origin='import' AND start_ms>=0 AND end_ms>start_ms)=3843
              AND NOT EXISTS(SELECT event_id FROM extra GROUP BY event_id HAVING count(DISTINCT locale)<>11)
            FROM extra
            """, "Unexpected City stereo coverage, timing or speaker");
        using CaptionDatabase db = CaptionDatabase.Open(expanded);
        foreach (string locale in new[] { "en", "pt-BR" }) {
            const string intro = "movie:0_CW_Intro";
            if (db.Read(intro, locale, 11183).Count != 0 || db.Read(intro, locale, 11184).Count != 1 ||
                db.Read(intro, locale, 12160).Count != 1 || db.Read(intro, locale, 12161).Count != 0) {
                throw new InvalidDataException("Incorrect City opening interval " + locale);
            }
        }
        Console.WriteLine("City 3718300: verified 20 additional movies, 3843 localized cues and unchanged baseline.");
    }
}
