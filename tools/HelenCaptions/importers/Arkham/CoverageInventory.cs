using Microsoft.Data.Sqlite;
using System.Text;
using System.Text.Json;

/// @brief Read the imported event inventory independently of localized wording and rendering eligibility.
internal static class CoverageInventory {
    /// @brief Refuse a different edition, a partial event census, orphaned rows or authored substitutions.
    internal static void Validate(SqliteConnection db, string game, string build, int expected) {
        using SqliteCommand sql = db.CreateCommand();
        sql.CommandText = "PRAGMA trusted_schema=OFF; PRAGMA query_only=ON; PRAGMA temp_store=MEMORY";
        sql.ExecuteNonQuery();
        sql.CommandText = """
            SELECT count(*) FROM pragma_application_id,pragma_user_version,game
            WHERE application_id=1212371024 AND user_version=1 AND singleton=1
            AND title_id=$game AND build_id=$build
            AND (SELECT count(*) FROM event WHERE id GLOB $prefix)=$expected
            AND NOT EXISTS(SELECT 1 FROM event WHERE id NOT GLOB $prefix AND id NOT GLOB 'movie:*')
            AND NOT EXISTS(SELECT 1 FROM wording WHERE origin<>'import')
            AND NOT EXISTS(SELECT 1 FROM cue c JOIN event e ON e.id=c.event_id
                           WHERE c.event_id GLOB $prefix AND c.speaker_id IS NOT e.character_id)
            AND (SELECT count(DISTINCT locale) FROM wording WHERE event_id GLOB $prefix)=$languages
            AND NOT EXISTS(SELECT 1 FROM pragma_foreign_key_check)
            """;
        sql.Parameters.AddWithValue("$game", "batman-arkham-" + game);
        sql.Parameters.AddWithValue("$build", build);
        sql.Parameters.AddWithValue("$expected", expected);
        sql.Parameters.AddWithValue("$languages", game == "asylum" ? 1 : 11);
        sql.Parameters.AddWithValue("$prefix", game == "asylum" ? "wave:*" : "dialogue:*");
        if (sql.ExecuteScalar() is not 1L) {
            throw new InvalidDataException("Expected an unedited, complete gameplay import for " + game + " " + build);
        }
    }

    /// @brief Count lines and distinct events per locale and media type. A label is not proof of actor identity.
    internal static List<object> Languages(SqliteConnection db, string game, StringBuilder table) {
        using SqliteCommand sql = db.CreateCommand();
        sql.CommandText = """
            SELECT locale, event_id GLOB 'movie:*' AS movie, count(DISTINCT event_id), count(*),
                   count(speaker_id), count(name), count(end_ms)
            FROM localized_cue GROUP BY locale,movie ORDER BY movie,locale
            """;
        using SqliteDataReader rows = sql.ExecuteReader();
        List<object> result = new();
        while (rows.Read()) {
            string locale = rows.GetString(0);
            bool movie = rows.GetBoolean(1);
            int events = rows.GetInt32(2), lines = rows.GetInt32(3), speakerIds = rows.GetInt32(4);
            int displayLabels = rows.GetInt32(5), timed = rows.GetInt32(6);
            result.Add(new { locale, movie, events, lines, speakerIds, displayLabels, timed });
            string medium = movie ? "Vídeo" : "Jogo";
            table.AppendLine($"| {game} | {medium} | {locale} | {events} | {lines} | {speakerIds} | {displayLabels} | {timed} |");
        }
        return result;
    }

    /// @brief Read Asylum's package audit instead of treating the raw ID fallback as a localized name.
    internal static object Asylum(SqliteConnection db) {
        using SqliteCommand sql = db.CreateCommand();
        sql.CommandText = "SELECT provenance FROM source WHERE id='audit:english'";
        using JsonDocument doc = JsonDocument.Parse(sql.ExecuteScalar() as string ??
            throw new InvalidDataException("Missing Asylum English audit"));
        JsonElement root = doc.RootElement;
        if (!root.TryGetProperty("accessibility", out JsonElement accessibility)) {
            throw new InvalidDataException("Asylum needs an accessible import");
        }
        JsonElement names = accessibility.GetProperty("names");
        JsonElement cinema = root.GetProperty("cinema");
        return new {
            localizedLabels = names.GetProperty("localized").GetInt32(),
            rawLabels = names.GetProperty("raw").GetInt32(),
            audioGroupsWithMissingExports = root.GetProperty("speech").GetProperty("recordingsWithoutText").GetInt32(),
            auditedVideos = cinema.GetProperty("videos").EnumerateObject().Count(),
            unboundKeys = cinema.GetProperty("unbound").EnumerateObject().Count()
        };
    }

    /// @brief Start with all game exports, including zero-cue records. Emit no script text in the private CSV.
    internal static object Events(SqliteConnection db, string game, CoverageHud english, CoverageHud? portuguese,
                                  StringBuilder summary, StringBuilder csv, StringBuilder gaps) {
        using SqliteCommand sql = db.CreateCommand();
        sql.CommandText = """
            SELECT e.id,e.character_id IS NOT NULL,e.voice_type IS NOT NULL,
                   count(w.locale),count(*) FILTER(WHERE w.locale='en'),count(*) FILTER(WHERE w.locale='pt-BR')
            FROM event e LEFT JOIN wording w ON w.event_id=e.id
            WHERE e.id NOT GLOB 'movie:*' GROUP BY e.id ORDER BY e.id
            """;
        using SqliteDataReader rows = sql.ExecuteReader();
        SortedDictionary<string, int> blocked = new(StringComparer.Ordinal);
        int events = 0, withoutText = 0, withEnglish = 0, withPortuguese = 0, both = 0, characters = 0, voices = 0;
        while (rows.Read()) {
            string id = rows.GetString(0);
            int character = rows.GetInt32(1), voice = rows.GetInt32(2);
            int total = rows.GetInt32(3), en = rows.GetInt32(4), pt = rows.GetInt32(5);
            ++events;
            characters += character;
            voices += voice;
            if (total == 0) { ++withoutText; }
            if (en > 0) { ++withEnglish; }
            if (pt > 0) { ++withPortuguese; }
            if (en > 0 && pt > 0) { ++both; }
            string escaped = id.Replace("\"", "\"\"");
            string blocker = total == 0 ? "noImportedText" : en == 0 ? "noEnglish" :
                portuguese?.Reasons(id) ?? english.Reasons(id);
            if (blocker.Length > 0) { blocked[blocker] = blocked.GetValueOrDefault(blocker) + 1; }
            string prefixed = game is "city" or "origins" ? portuguese!.LabeledCount(id).ToString() : "";
            csv.AppendLine($"{game},\"{escaped}\",{character},{voice},{total},{en},{pt},{english.Count(id)},{portuguese?.Count(id)},{prefixed},{blocker}");
        }
        string onlyNamed = game is "city" or "origins" ? portuguese!.PrefixedOnly.ToString() : "—";
        summary.AppendLine($"| {game} | {events} | {withoutText} | {withEnglish} | {withPortuguese} | {both} | {english.Events} | {portuguese?.Events.ToString() ?? "—"} | {onlyNamed} |");
        foreach (var item in blocked) { gaps.AppendLine($"| {game} | {item.Key} | {item.Value} |"); }
        return new { events, withoutText, withEnglish, withPortuguese, both, characters, voices, blocked };
    }
}
