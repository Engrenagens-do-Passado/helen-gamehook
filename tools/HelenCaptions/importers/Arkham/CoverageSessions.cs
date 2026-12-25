using Microsoft.Data.Sqlite;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;

/// @brief Count only presentation records from explicitly selected gameplay sessions. Legacy logs have no event ID.
internal static class CoverageSessions {
    /// @brief Recognize each adapter's own panel messages and reject empty, unrelated or duplicated evidence.
    internal static object Read(string[] arguments, string game, StringBuilder notes, SqliteConnection db) {
        string pattern = game switch {
            "asylum" => @"^\[captions\] speech rows=\d+ length=\d+ speaker=.* visible=1$",
            "city" or "origins" => @"^\[" + game + @"\] selected channel=\d+ length=\d+ speaker=.*$",
            "knight" => @"^(?:\d+ [\d.]+ )?Knight HUD cue \d+ rgb [0-9a-fA-F]+ at \d+$",
            _ => throw new ArgumentException("Unknown game")
        };
        Regex presentation = new(pattern, RegexOptions.CultureInvariant, TimeSpan.FromSeconds(1));
        HashSet<string> hashes = new(StringComparer.Ordinal);
        List<object> sessions = new();
        HashSet<string> catalog = new(StringComparer.Ordinal);
        bool hasIdentityEvidence = false;
        using SqliteCommand verify = db.CreateCommand();
        verify.CommandText = """
            SELECT EXISTS(SELECT 1 FROM localized_cue WHERE event_id=$id AND start_ms IS NOT NULL
                AND end_ms IS NULL AND event_id GLOB $prefix)
            """;
        verify.Parameters.AddWithValue("$prefix", game == "asylum" ? "wave:*" : "dialogue:*");
        SqliteParameter identifier = verify.Parameters.Add("$id", SqliteType.Text);
        foreach (string arg in arguments.Where(arg => arg.StartsWith(game + "=", StringComparison.Ordinal))) {
            string file = arg[(game.Length + 1)..];
            using FileStream stream = File.OpenRead(file);
            string sha256 = Convert.ToHexString(SHA256.HashData(stream));
            if (!hashes.Add(sha256)) { throw new InvalidDataException("Duplicate session for " + game); }
            stream.Position = 0;
            using StreamReader reader = new(stream, new UTF8Encoding(false, true), true);
            int presentations = 0, movies = 0, ambiguous = 0, legacy = 0;
            SortedDictionary<string, int> candidates = new(StringComparer.Ordinal);
            while (reader.ReadLine() is string line) {
                if (game == "knight" && line.Contains("Knight movie cue ", StringComparison.Ordinal)) { ++movies; }
                const string marker = " catalog=";
                int split = line.IndexOf(marker, StringComparison.Ordinal);
                if (!presentation.IsMatch(split < 0 ? line : line[..split])) { continue; }
                ++presentations;
                if (split < 0) {
                    ++legacy;
                    continue;
                }
                string id = line[(split + marker.Length)..];
                hasIdentityEvidence = true;
                if (id == "ambiguous") {
                    ++ambiguous;
                    continue;
                }
                if (catalog.Add(id)) {
                    identifier.Value = id;
                    if (verify.ExecuteScalar() is not 1L) {
                        throw new InvalidDataException("Unknown gameplay catalog ID in " + file);
                    }
                }
                candidates[id] = candidates.GetValueOrDefault(id) + 1;
            }
            if (presentations == 0) { throw new InvalidDataException("No gameplay presentations for " + game + " in " + file); }
            string name = Path.GetFileName(file);
            sessions.Add(new { name, sha256, presentations, legacy, ambiguous, candidates, knightMovieStarts = game == "knight" ? movies : (int?)null });
            notes.AppendLine($"| {game} | {name.Replace("|", "\\|")} | {presentations} | {legacy} | {ambiguous} | {(legacy == presentations ? "—" : candidates.Count.ToString())} |");
        }
        return new {
            distinctGameplayEvents = (int?)null, reason = "no-native-engine-event-ids",
            distinctCatalogCandidates = hasIdentityEvidence ? catalog.Count : (int?)null,
            sessions
        };
    }
}
