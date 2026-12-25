using System.Text.RegularExpressions;
using HelenCaptions;

/// @brief Publish reviewed display labels without exposing internal actor numbers or spoiler aliases.
internal sealed class SpeakerCredits {
    /// @brief Stable RGB choices for major characters across the three games.
    static readonly Dictionary<string, int> Colors = new(StringComparer.OrdinalIgnoreCase) {
        ["Batman"] = 0x83ceff, ["Joker"] = 0xb5ed80, ["Bane"] = 0xffa485, ["Shiva"] = 0xd3b7ff,
        ["Zsasz"] = 0xffaf90, ["Alfred"] = 0xffcc76, ["Oracle"] = 0xd3b7ff, ["Catwoman"] = 0xf7add8,
        ["Robin"] = 0xffb686, ["Nightwing"] = 0xa3efff, ["Harley Quinn"] = 0xffa3be,
        ["Scarecrow"] = 0xffd67a, ["Penguin"] = 0xffcb88, ["Riddler"] = 0x8deac2,
        ["Hugo Strange"] = 0xffbda1, ["Two-Face"] = 0xe9aeff, ["Jim Gordon"] = 0xffcc76,
        ["Deathstroke"] = 0xffb67d, ["Poison Ivy"] = 0xa6e9ad, ["Black Mask"] = 0xffad96,
        ["Mister Freeze"] = 0x94e6ff, ["Thug"] = 0xffb592, ["Militia"] = 0xfacc90,
        ["Police officer"] = 0xa0e7ef, ["Guard"] = 0xa0e7ef
    };
    /// @brief Portuguese display names are editorial labels. Imported dialogue remains verbatim.
    static readonly Dictionary<string, string> Portuguese = new() {
        ["Joker"] = "Coringa", ["Catwoman"] = "Mulher-Gato", ["Penguin"] = "Pinguim",
        ["Riddler"] = "Charada", ["Harley Quinn"] = "Arlequina", ["Two-Face"] = "Duas-Caras",
        ["Scarecrow"] = "Espantalho", ["Poison Ivy"] = "Hera Venenosa", ["Black Mask"] = "Máscara Negra",
        ["Oracle"] = "Oráculo", ["Thug"] = "Capanga", ["Militia"] = "Miliciano",
        ["Police officer"] = "Policial", ["Guard"] = "Guarda", ["Firefighter"] = "Bombeiro",
        ["Prisoner"] = "Prisioneiro", ["Civilian"] = "Civil", ["Hostage"] = "Refém",
        ["Assassin"] = "Assassino", ["Doctor"] = "Médico", ["Batcomputer"] = "Batcomputador"
    };
    /// @brief Each raw ID is registered once in the current game's transaction.
    readonly Dictionary<string, string?> Registered = new(StringComparer.Ordinal);

    /// @brief Origins and City publish HUD labels through its localized CharacterNames tables.
    readonly OriginsNames? NativeNames;

    /// @brief Accessible imports require an explicit character and use only localized frontend names.
    readonly bool NativeOnly;

    /// @brief Keep the credit policy local to one game import. Knight supplies voice metadata only.
    internal SpeakerCredits(OriginsNames? names, bool nativeOnly) {
        NativeNames = names;
        NativeOnly = nativeOnly;
    }

    /// @brief Resolve voice-only entries through a limited allowlist and collapse numbered roles.
    static string? Label(string raw, bool voiceOnly) {
        string key = Regex.Replace(raw, @"(Tape$|_)", " ").Trim();
        key = Regex.Replace(key, @"\s*[0-9]+$", "");
        string? label = key switch {
            "Alfred Pennyworth" => "Alfred", "HarleyQuinn" => "Harley Quinn",
            "TwoFace" => "Two-Face", "Gordon" => "Jim Gordon", "PoisonIvy" => "Poison Ivy",
            "Black Mask Joker" => "Black Mask", "Cash" => "Aaron Cash", "penguin" => "Penguin",
            "JokerNarrator" => "Joker", "JackRyder" => "Jack Ryder", "BatComputer" => "Batcomputer",
            "Militia" or "HeavyArmourMilitia" or "MilitiaLeader" => "Militia",
            "CopMale" or "CopFemale" or "GCPD Officer" or "Police Officer" => "Police officer",
            "GEN Guard" or "Prison Officer" => "Guard", "Fireman" => "Firefighter",
            "Male Hostage" or "Female Hostage" => "Hostage", "Male Doc" or "Female Doc" => "Doctor",
            "CivilianMale" or "CivilianFemale" or "Male Civilian" or "DinerCivilianMale" or "DinerCivilianFemale" => "Civilian",
            "TYGER" or "Prisoner" or "Assassin" or "SWAT" => key, "Swat Officer" => "SWAT",
            "Voice" or "Talking Head" => null,
            _ when key.EndsWith("Thug", StringComparison.OrdinalIgnoreCase) => "Thug",
            _ when Colors.ContainsKey(key) => key,
            _ when !voiceOnly && !Regex.IsMatch(raw, @"[0-9_]") && key != "Voice" => key,
            _ => null
        };
        return label;
    }

    /// @brief Keep native character IDs even without display labels. Unreviewed voices stay in voice_type only.
    internal string? Register(CaptionDatabase db, string? character, string? voice) {
        if (NativeOnly) {
            if (character == null) { return null; }
            if (Registered.TryAdd(character, character)) {
                NativeNames?.Register(db, character, Colors.GetValueOrDefault(character, 0xc5ddff));
            }
            return character;
        }
        string? raw = character ?? voice;
        if (raw == null) { return null; }
        if (Registered.TryGetValue(raw, out string? known)) { return known; }
        string? label = Label(raw, character == null);
        if (NativeNames != null && character != null) {
            NativeNames.Register(db, character, label != null ? Colors.GetValueOrDefault(label, 0xc5ddff) : 0xc5ddff);
        } else if (label != null) {
            int rgb = Colors.GetValueOrDefault(label, 0xc5ddff);
            db.SetSpeaker(raw, "en", label, rgb);
            db.SetSpeaker(raw, "pt-BR", Portuguese.GetValueOrDefault(label, label), rgb);
        }
        string? credit = label == null ? character : raw;
        Registered.Add(raw, credit);
        return credit;
    }
}
