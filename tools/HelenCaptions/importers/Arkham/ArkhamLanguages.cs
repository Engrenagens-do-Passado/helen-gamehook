/// @brief Locales from the three verified builds. Dialogue arrays and USM channels have independent orders.
internal static class ArkhamLanguages {
    /// @brief UE3 package and frontend folder codes mapped to the catalog locale.
    internal static readonly IReadOnlyDictionary<string, string> Codes = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase) {
        ["INT"] = "en", ["POR"] = "pt-BR", ["FRA"] = "fr", ["ITA"] = "it", ["DEU"] = "de",
        ["ESN"] = "es-ES", ["ESM"] = "es-419", ["JPN"] = "ja", ["KOR"] = "ko", ["RUS"] = "ru", ["POL"] = "pl"
    };
    /// @brief Knight AkDialogueEvent order, including the single-string English case.
    internal static readonly string[] KnightDialogue = ["INT", "FRA", "ITA", "DEU", "ESN", "ESM", "POR", "JPN", "KOR", "RUS", "POL"];
    /// @brief USM packet languages in City and Origins, with Brazilian Portuguese on channel eight.
    static readonly string[] ClassicMovie = ["INT", "FRA", "ITA", "DEU", "ESN", "RUS", "POL", "ESM", "POR", "JPN", "KOR"];
    /// @brief Knight movies move Japanese ahead of Latin American Spanish and Portuguese.
    static readonly string[] KnightMovie = ["INT", "FRA", "ITA", "DEU", "ESN", "JPN", "ESM", "POR", "RUS", "POL", "KOR"];

    /// @brief A new code requires an explicit mapping before the importer may publish its wording.
    internal static string Locale(string language) {
        string code = language.StartsWith("LANG_", StringComparison.OrdinalIgnoreCase) ? language[5..] : language;
        if (!Codes.TryGetValue(code, out string? locale)) { throw new InvalidDataException("Unknown language " + language); }
        return locale;
    }

    /// @brief Validate the channel separately from the game's dialogue index.
    internal static string Movie(string title, int channel) {
        ReadOnlySpan<string> order = title == "knight" ? KnightMovie : ClassicMovie;
        if ((uint)channel >= (uint)order.Length) { throw new InvalidDataException("Unknown USM channel " + channel); }
        return Locale(order[channel]);
    }
}
