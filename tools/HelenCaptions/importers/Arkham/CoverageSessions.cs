using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;

/// @brief Count only presentation records from explicitly selected gameplay sessions. Legacy logs have no event ID.
internal static class CoverageSessions {
    /// @brief Recognize each adapter's own panel messages and reject empty, unrelated or duplicated evidence.
    internal static object[] Read(string[] arguments, string game, StringBuilder notes) {
        string pattern = game switch {
            "asylum" => @"^\[captions\] speech rows=\d+ length=\d+ speaker=.* visible=1$",
            "city" or "origins" => @"^\[" + game + @"\] selected channel=\d+ length=\d+ speaker=.*$",
            "knight" => @"^(?:\d+ [\d.]+ )?Knight HUD cue \d+ rgb [0-9a-fA-F]+ at \d+$",
            _ => throw new ArgumentException("Unknown game")
        };
        Regex presentation = new(pattern, RegexOptions.CultureInvariant, TimeSpan.FromSeconds(1));
        HashSet<string> hashes = new(StringComparer.Ordinal);
        List<object> sessions = new();
        foreach (string arg in arguments.Where(arg => arg.StartsWith(game + "=", StringComparison.Ordinal))) {
            string file = arg[(game.Length + 1)..];
            using FileStream stream = File.OpenRead(file);
            string sha256 = Convert.ToHexString(SHA256.HashData(stream));
            if (!hashes.Add(sha256)) { throw new InvalidDataException("Duplicate session for " + game); }
            stream.Position = 0;
            using StreamReader reader = new(stream, new UTF8Encoding(false, true), true);
            int presentations = 0, movies = 0;
            while (reader.ReadLine() is string line) {
                if (presentation.IsMatch(line)) { ++presentations; }
                if (game == "knight" && line.Contains("Knight movie cue ", StringComparison.Ordinal)) { ++movies; }
            }
            if (presentations == 0) { throw new InvalidDataException("No gameplay presentations for " + game + " in " + file); }
            string name = Path.GetFileName(file);
            sessions.Add(new { name, sha256, presentations, knightMovieStarts = game == "knight" ? movies : (int?)null });
            notes.AppendLine($"| {game} | {name.Replace("|", "\\|")} | {presentations} |");
        }
        return sessions.ToArray();
    }
}
