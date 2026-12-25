using System.Globalization;
using System.Security.Cryptography;
using System.Text.Json;
using HelenCaptions;

/// @brief Pair numbered and named Bink timing tracks with the corresponding INT localization keys.
internal static class MovieImport {
    /// @brief Only verified English text files may resolve video keys in this edition.
    static readonly Dictionary<string, string> EnglishFiles = new(StringComparer.Ordinal) {
        ["Cutscene.int"] = "1f953b287ce1ab6dea5163b780f44ad5e3ea4227508f751c5e863d9b2e9d90a3",
        ["Cave_B1.int"] = "f8fb0dad0fc820e6e7cfb1fe8cc0bc63281310144233b6e2716fe75458ada1cc",
        ["Scarecrow_Taunts.int"] = "a1f394d4df1cabeb4f04740693dcbc035dfa9f3db78394a82cf6522985b2749f"
    };

    /// @brief Keep subtitle keys distinct from the long per-character dialogue summaries.
    static Dictionary<string, string> ReadLines(string file, string prefix) {
        if (!EnglishFiles.TryGetValue(Path.GetFileName(file), out string? expected) ||
            Convert.ToHexStringLower(SHA256.HashData(File.ReadAllBytes(file))) != expected) {
            throw new InvalidDataException($"Unexpected English localization: {file}");
        }
        Dictionary<string, string> result = new(StringComparer.OrdinalIgnoreCase);
        string section = "";
        foreach (string line in File.ReadLines(file)) {
            if (line.StartsWith('[') && line.EndsWith(']')) {
                section = line[1..^1];
            } else if ((prefix.Length > 0 || section.StartsWith("CH", StringComparison.Ordinal)) && !string.IsNullOrWhiteSpace(line)) {
                int equals = line.IndexOf('=');
                if (equals <= 0) {
                    throw new InvalidDataException($"Malformed localization entry in {section}");
                }
                result.Add(prefix + section + "." + line[..equals], line[(equals + 1)..]);
            }
        }
        return result;
    }

    /// @brief Preserve overlapping intervals and retain untimed text only for review.
    public static void Load(CaptionDatabase db, string root, EnglishCoverage coverage) {
        string directory = Path.Combine(root, "Movies");
        string english = Path.Combine(root, "Localization", "INT");
        string cutscene = Path.Combine(english, "Cutscene.int");
        Dictionary<string, string> numbered = ReadLines(cutscene, "");
        HashSet<string> bound = new(StringComparer.OrdinalIgnoreCase);
        foreach (string video in Directory.GetFiles(directory, "*.bik").Order(StringComparer.Ordinal)) {
            string stem = Path.GetFileNameWithoutExtension(video);
            string file = Path.ChangeExtension(video, ".txt");
            if (!File.Exists(file)) {
                coverage.Movies.Add(stem, "no-timing-file");
                continue;
            }
            string[] rows = File.ReadAllLines(file);
            if (stem.StartsWith("Loading", StringComparison.Ordinal)) {
                if (rows.FirstOrDefault() != "1000 15000" ||
                    rows.Skip(1).Any(line => line.Trim().Length > 0 && !line.StartsWith("0,0, Frontend.Tips.", StringComparison.Ordinal))) {
                    throw new InvalidDataException($"Unrecognized non-dialogue track: {stem}");
                }
                coverage.Movies.Add(stem, "loading-tips");
                continue;
            }
            // A three-part key names the localization file explicitly. Two-part keys belong to Cutscene.int.
            string? source = null;
            string? first = rows.Skip(1).FirstOrDefault(row => !string.IsNullOrWhiteSpace(row));
            if (first != null) {
                string[] parts = first.Split(',').Last().Trim().Split('.');
                if (parts.Length == 3) {
                    source = parts[0];
                    if (source.Length == 0 || !source.All(c => char.IsAsciiLetterOrDigit(c) || c == '_')) {
                        throw new InvalidDataException($"Invalid INT file key in {stem}");
                    }
                } else if (parts.Length != 2) {
                    throw new InvalidDataException($"Unrecognized localization key in {stem}");
                }
            }
            string localization = source == null ? cutscene : Path.Combine(english, source + ".int");
            Dictionary<string, string> texts = source == null ? numbered : ReadLines(localization, source + ".");
            string localizationHash = EnglishFiles[Path.GetFileName(localization)];
            string eventId = "movie:" + stem;
            string hash = Convert.ToHexStringLower(SHA256.HashData(File.ReadAllBytes(file)));
            db.AddSource(eventId, JsonSerializer.Serialize(new {
                localizationFile = Path.GetFileName(localization), localizationHash, timingHash = hash, rows
            }));
            db.AddEvent(eventId, eventId, stem, stem);
            coverage.Movies.Add(stem, rows.Length == 0 ? "empty-timing-file" : "dialogue");
            if (rows.Length == 0) {
                continue;
            }
            if (rows[0].Trim() != "1000 0") {
                throw new InvalidDataException($"Unknown timing units in {file}");
            }
            foreach (string row in rows.Skip(1).Where(r => !string.IsNullOrWhiteSpace(r))) {
                string[] fields = row.Split(',', StringSplitOptions.TrimEntries);
                if (fields.Length != 3 || (fields[0] == "") != (fields[1] == "")) {
                    throw new InvalidDataException($"Malformed timing in {file}: {row}");
                }
                long? start = fields[0] == "" ? null : long.Parse(fields[0], CultureInfo.InvariantCulture);
                long? end = fields[1] == "" ? null : long.Parse(fields[1], CultureInfo.InvariantCulture);
                string key = fields[2];
                bound.Add(key);
                if (!texts.TryGetValue(key, out string? text) || string.IsNullOrWhiteSpace(text)) {
                    if (start != null) {
                        throw new InvalidDataException($"Missing timed text for {key}");
                    }
                    continue;
                }
                db.AddCue(eventId, key, "dialogue", start, end, null);
                db.ImportText(eventId, key, "en", text);
                coverage.MovieLine(eventId, key, start);
            }
        }
        foreach (KeyValuePair<string, string> entry in numbered) {
            if (!bound.Contains(entry.Key) && !string.IsNullOrWhiteSpace(entry.Value)) {
                coverage.Unbound.Add(entry.Key, entry.Value);
            }
        }
    }
}