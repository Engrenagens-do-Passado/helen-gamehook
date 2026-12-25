/// @brief Resolve City television subtitle references against the matching UE3 localization table.
internal sealed class CityMovieText {
    /// @brief Only references from the two shipped subtitle dictionaries are accepted.
    readonly Dictionary<string, string> Text = new(StringComparer.OrdinalIgnoreCase);

    /// @brief Build the exact packet identifiers from localized section names and keys.
    internal CityMovieText(string root) {
        foreach (var language in ArkhamLanguages.Codes) {
            string directory = Path.Combine(root, "Localization", language.Key);
            foreach (string table in new[] { "TVMOVIE", "PDLC" }) {
                string section = "";
                foreach (string row in File.ReadLines(Path.Combine(directory, table + "." + language.Key))) {
                    string text = row.Trim();
                    if (text.StartsWith('[') && text.EndsWith(']')) {
                        section = text[1..^1];
                        continue;
                    }
                    if (section.Length == 0 || text.StartsWith(';') ||
                        (table == "PDLC" && !section.Equals("TVMOVIE", StringComparison.OrdinalIgnoreCase))) { continue; }
                    int delimiter = text.IndexOf('=');
                    if (delimiter < 1) { continue; }
                    string key = text[..delimiter].Trim();
                    string value = text[(delimiter + 1)..].Trim();
                    if (table == "TVMOVIE") {
                        if (section == "CH7_UNDER_C4_STRANGE" && key.StartsWith("SEQUENCE", StringComparison.Ordinal)) {
                            key = "SEQUENCE_" + section + "_" + key["SEQUENCE".Length..];
                        }
                        key = section + "_" + key;
                    }
                    string id = $"{language.Value}:{table}.{section}.{key}";
                    if (!Text.TryAdd(id, value)) { throw new InvalidDataException("Duplicate City movie key " + id); }
                }
            }
        }
    }

    /// @brief Keep literal dialogue intact. A broken key must fail the import rather than leak into a caption.
    internal string Resolve(MovieLine line, out string? character) {
        int separator = line.Text.IndexOf('@');
        if (separator < 0) {
            character = null;
            return line.Text;
        }
        character = line.Text[..separator].Trim();
        string id = line.Locale + ":" + line.Text[(separator + 1)..];
        if (character.Length == 0 || !Text.TryGetValue(id, out string? text) || string.IsNullOrWhiteSpace(text)) {
            throw new InvalidDataException("Unresolved City movie key " + id);
        }
        return text;
    }
}
