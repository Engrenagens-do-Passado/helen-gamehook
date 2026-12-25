using System.Text.Json;

/// @brief Regression checks for the four accessible Steam imports. No dialogue text or media is required here.
internal static class CoverageChecks {
    /// @brief Compare an exact aggregate against a known catalog or independent runtime audit.
    static void Expect(JsonElement item, string key, int expected) {
        if (item.GetProperty(key).GetInt32() != expected) {
            throw new InvalidDataException($"Wrong {key}, expected {expected}");
        }
    }

    /// @brief Require unknown ID coverage, even for logs that report successful panel activations.
    static void CheckObservations(JsonElement game) {
        JsonElement observed = game.GetProperty("observed");
        if (observed.GetProperty("distinctGameplayEvents").ValueKind != JsonValueKind.Null) {
            throw new InvalidDataException("A presentation is not an event ID");
        }
        bool hasMarkers = false;
        HashSet<string> ids = new(StringComparer.Ordinal);
        HashSet<string> files = new(StringComparer.Ordinal);
        foreach (JsonElement session in observed.GetProperty("sessions").EnumerateArray()) {
            if (session.GetProperty("presentations").GetInt32() <= 0 ||
                !files.Add(session.GetProperty("sha256").GetString()!)) {
                throw new InvalidDataException("Empty or duplicate session");
            }
            int legacy = session.GetProperty("legacy").GetInt32();
            int ambiguous = session.GetProperty("ambiguous").GetInt32();
            int total = legacy + ambiguous;
            if (legacy < 0 || ambiguous < 0) { throw new InvalidDataException("Invalid marker count"); }
            foreach (JsonProperty entry in session.GetProperty("candidates").EnumerateObject()) {
                int count = entry.Value.GetInt32();
                if (count <= 0 || entry.Name is "" or "ambiguous") {
                    throw new InvalidDataException("Invalid candidate");
                }
                ids.Add(entry.Name);
                total = checked(total + count);
            }
            Expect(session, "presentations", total);
            hasMarkers |= total != legacy;
        }
        if (hasMarkers) { Expect(observed, "distinctCatalogCandidates", ids.Count); }
        else if (observed.GetProperty("distinctCatalogCandidates").ValueKind != JsonValueKind.Null) {
            throw new InvalidDataException("Unexpected candidates without identity records");
        }
    }

    /// @brief Match Asylum runtime counts, City collision tests, localized Origins labels and actual HKH1 totals.
    internal static void Verify(string directory) {
        using JsonDocument doc = JsonDocument.Parse(File.ReadAllBytes(Path.Combine(directory, "coverage.json")));
        Expect(doc.RootElement, "version", 2);
        Dictionary<string, JsonElement> games = doc.RootElement.GetProperty("games").EnumerateArray()
            .ToDictionary(game => game.GetProperty("game").GetString()!, StringComparer.Ordinal);
        if (games.Count != 4) { throw new InvalidDataException("Expected four catalogs"); }
        foreach (JsonElement game in games.Values) { CheckObservations(game); }
        JsonElement aa = games["asylum"];
        Expect(aa.GetProperty("gameplay"), "events", 4184);
        Expect(aa.GetProperty("gameplay"), "withoutText", 322);
        Expect(aa.GetProperty("asylumAudit"), "unboundKeys", 13);
        Expect(aa.GetProperty("asylumAudit"), "localizedLabels", 1018);
        Expect(aa.GetProperty("asylumAudit"), "rawLabels", 68);
        JsonElement hud = aa.GetProperty("hud");
        if (hud.GetProperty("ptBR").ValueKind != JsonValueKind.Null) {
            throw new InvalidDataException("Unexpected Asylum Portuguese output");
        }
        JsonElement plain = hud.GetProperty("en").GetProperty("details").GetProperty("plain");
        Expect(plain, "distinctInputs", 3034);
        Expect(plain.GetProperty("distinctByStatus"), "withLabel", 1001);

        JsonElement city = games["city"].GetProperty("hud").GetProperty("ptBR");
        Expect(city, "sourceEvents", 14779);
        Expect(city, "sourceLines", 15316);
        Expect(city, "candidateLines", 13791);
        Expect(city, "prefixedLines", 13924);
        Expect(city, "prefixedOnlyEvents", 161);
        Expect(city, "anyFormEvents", 13951);
        Expect(games["origins"].GetProperty("hud").GetProperty("ptBR"), "prefixedOnlyEvents", 323);
        JsonElement status = city.GetProperty("details").GetProperty("plain").GetProperty("linesByStatus");
        Expect(status, "ambiguous", 410);
        Expect(status, "unaligned", 1115);
        Expect(status, "withLabel", 13388);
        JsonElement origins = games["origins"].GetProperty("languages").EnumerateArray()
            .Single(row => !row.GetProperty("movie").GetBoolean() && row.GetProperty("locale").GetString() == "pt-BR");
        Expect(origins, "lines", 20955);
        Expect(origins, "displayLabels", 20953);

        JsonElement knight = games["knight"].GetProperty("hud").GetProperty("ptBR");
        Expect(knight, "candidateEvents", 68139);
        Expect(knight.GetProperty("details"), "bodyMasks", 16899);
        Expect(knight.GetProperty("details"), "nameMasks", 105);
        string[] rows = File.ReadAllLines(Path.Combine(directory, "events.csv"));
        if (rows.Length != 140980 || rows.Count(row => row.EndsWith(",noImportedText", StringComparison.Ordinal)) != 25621 ||
            rows.Count(row => row.EndsWith(",maskLimits", StringComparison.Ordinal)) != 2679 ||
            rows.Count(row => row.EndsWith(",noTranslationConsensus", StringComparison.Ordinal)) != 4646) {
            throw new InvalidDataException("Wrong event inventory or rejection totals");
        }
        Console.WriteLine("Arkham coverage checks passed.");
    }
}
