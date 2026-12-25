using HelenCaptions;
using System.Security.Cryptography;
using System.Text.Json;

/// @brief Bind exact native speaker IDs to the English CharacterNames table. Styling is a presentation choice only.
internal sealed class AsylumNames {
    /// @brief Pin localization to the same GOTY release as the wave audit.
    const string LocalizationHash = "074F225C8105FA7FCB953DA2646373A4A4C5621572E5E5B190B778698C1E56D7";

    /// @brief Labels copied verbatim from the UI, never matched by filename, voice type or wording.
    readonly Dictionary<string, string> Names = new(StringComparer.Ordinal);
    /// @brief Count native character IDs with no exact UI key separately from localized labels.
    readonly SortedSet<string> RawIds = new(StringComparer.Ordinal);
    /// @brief Keep the number of localized events distinct from the number of different characters.
    int Localized;
    /// @brief Retain the raw conversation ID when the localized table has no exact match.
    int Raw;

    /// @brief Read only the character section and register only IDs attached to actual conversation exports.
    public static AsylumNames Load(string root, CaptionDatabase db, JsonElement packages) {
        string file = Path.Combine(root, "Localization", "INT", "Frontend.int");
        byte[] bytes = File.ReadAllBytes(file);
        if (Convert.ToHexString(SHA256.HashData(bytes)) != LocalizationHash) {
            throw new InvalidDataException("Unexpected GOTY INT CharacterNames source");
        }
        AsylumNames result = new();
        bool active = false;
        using StreamReader reader = new(new MemoryStream(bytes));
        while (reader.ReadLine() is string line) {
            if (line.StartsWith('[')) {
                active = line == "[CharacterNames]";
            } else if (active && !string.IsNullOrWhiteSpace(line)) {
                int separator = line.IndexOf('=');
                if (separator <= 0) {
                    throw new InvalidDataException("Invalid CharacterNames entry");
                }
                // Voice_of_Arkham is explicitly blank. Never turn that entry into a display label.
                if (string.IsNullOrWhiteSpace(line[(separator + 1)..])) continue;
                result.Names.Add(line[..separator], line[(separator + 1)..]);
            }
        }
        SortedSet<string> actors = new(StringComparer.Ordinal);
        foreach (JsonElement package in packages.EnumerateArray()) {
            foreach (JsonElement line in package.GetProperty("lines").EnumerateArray()) {
                if (line.GetProperty("waveIds").GetArrayLength() > 0) actors.Add(line.GetProperty("character").GetString()!);
            }
        }
        foreach (string actor in actors) {
            if (result.Names.TryGetValue(actor, out string? name)) {
                db.SetSpeaker(actor, "en", name, Accent(actor));
            } else {
                result.RawIds.Add(actor);
                db.SetSpeaker(actor, "en", actor, Accent(actor));
            }
        }
        return result;
    }

    /// @brief Use the HelenCaptions Arkham palette on dark backgrounds. White is the neutral text accent.
    static int Accent(string id) => id switch {
        "Batman" => 0x83CEFF, "Joker" => 0xB5ED80, "Oracle" => 0xD3B7FF, "Harley_Quinn" => 0xFFA3BE,
        "Jim_Gordon" => 0xFFCC76, "Poison_Ivy" => 0xA6E9AD, "Scarecrow" => 0xFFD67A,
        "Riddler" => 0x8DEAC2, "Zsasz" => 0xFFAF90,
        _ => 0xFFFFFF
    };

    /// @brief Distinguish unlocalized character keys from English display labels for assistive reading.
    public bool IsRaw(string actor) => RawIds.Contains(actor);

    /// @brief Count only nonempty subtitles that have an explicit native character ID.
    public void Count(string? actor, int lines) {
        if (actor == null) return;
        if (RawIds.Contains(actor)) Raw += lines;
        else Localized += lines;
    }

    /// @brief Document label provenance separately from the mod's optional accent colors.
    public object Report() => new {
        source = "Localization/INT/Frontend.int", sha256 = LocalizationHash, section = "CharacterNames",
        localized = Localized, raw = Raw, rawIds = RawIds, palette = "HelenCaptions"
    };
}