/// @brief Resolve Origins and City package character IDs to the exact labels used by the single-player HUD.
internal sealed class OriginsNames {
    /// @brief Keys are catalog locales, with independent named role maps for each game language.
    readonly Dictionary<string, Dictionary<string, string>> Tables = [];

    /// @brief Read installed HUD labels once per game. The on-disk casing differs by locale.
    internal OriginsNames(string game) {
        foreach (var entry in ArkhamLanguages.Codes) {
            string directory = Path.Combine(game, "Localization", entry.Key);
            string file = Directory.EnumerateFiles(directory).Single(path =>
                Path.GetFileName(path).Equals("FRONTEND." + entry.Key, StringComparison.OrdinalIgnoreCase));
            Tables.Add(entry.Value, Read(file));
        }
    }

    /// @brief Read just CharacterNames. Preserve deliberate empty labels such as City PUBLIC. Reject malformed rows, duplicates and missing sections.
    static Dictionary<string, string> Read(string source) {
        Dictionary<string, string> names = new(StringComparer.OrdinalIgnoreCase);
        bool active = false;
        foreach (string row in File.ReadLines(source)) {
            string line = row.Trim();
            if (line.StartsWith('[')) {
                active = line.Equals("[CharacterNames]", StringComparison.OrdinalIgnoreCase);
            } else if (active && line.Length > 0 && !line.StartsWith(';')) {
                int separator = line.IndexOf('=');
                if (separator < 1 ||
                    !names.TryAdd(line[..separator].Trim(), line[(separator + 1)..].Trim())) {
                    throw new InvalidDataException($"Invalid or duplicate character name in {source}: {line}");
                }
            }
        }
        if (names.Count == 0) { throw new InvalidDataException($"Missing CharacterNames in {source}"); }
        return names;
    }

    /// @brief Preserve the original ID and leave untranslated roles unlabelled instead of guessing their name.
    internal void Register(HelenCaptions.CaptionDatabase db, string raw, int rgb) {
        string key = raw.Replace(' ', '_');
        foreach (var table in Tables) {
            if (table.Value.TryGetValue(key, out string? label) && label.Length != 0) {
                db.SetSpeaker(raw, table.Key, label, rgb);
            } else {
                Console.Error.WriteLine($"Missing {table.Key} CharacterNames entry for {raw}");
            }
        }
    }
}
