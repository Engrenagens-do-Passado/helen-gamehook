using Microsoft.Data.Sqlite;

/// @brief Evaluate the supported English HUD paths without equating a catalog lookup to a frame on screen.
internal sealed class CoverageHud {
    /// @brief Total number of triggerable English phrases per export.
    readonly Dictionary<string, int> Source = new(StringComparer.Ordinal);
    /// @brief Accepted phrases using the plain input, or body masks on Knight.
    readonly Dictionary<string, int> Matches = new(StringComparer.Ordinal);
    /// @brief Speaker-prefixed matches are a separate way to address the same source phrases.
    readonly Dictionary<string, int> Labeled = new(StringComparer.Ordinal);
    /// @brief Per-export rejection reasons for the plain key or mask, accumulated across split cues.
    readonly Dictionary<string, SortedSet<string>> Blockers = new(StringComparer.Ordinal);
    /// @brief Candidate phrases in the primary path, counting repeated bodies in different exports.
    internal int Lines => Matches.Values.Sum();
    /// @brief Events with at least one primary candidate. A split event can still have missing phrases.
    internal int Events => Matches.Count;
    /// @brief Events that become eligible only if the game submits the speaker-prefixed HUD form.
    internal int PrefixedOnly => Labeled.Keys.Count(id => !Matches.ContainsKey(id));
    /// @brief Serializable breakdown of the checks performed for this specific adapter.
    internal object Details { get; }

    /// @brief Hold the complete disposition alongside the aggregate counts for export.
    CoverageHud(Dictionary<string, List<CoverageLine>> source, object details) {
        Details = details;
        foreach (var track in source) { Source.Add(track.Key, track.Value.Count); }
    }

    /// @brief Return a bounded count for one export, treating a missing lookup as zero matches.
    internal int Count(string id) => Matches.GetValueOrDefault(id);

    /// @brief How many lines in this export would resolve with the original speaker prefix.
    internal int LabeledCount(string id) => Labeled.GetValueOrDefault(id);

    /// @brief Keep every reason when different phrases of the same export fail different checks.
    void Reject(string id, string reason) {
        if (!Blockers.TryGetValue(id, out SortedSet<string>? reasons)) {
            reasons = new(StringComparer.Ordinal);
            Blockers.Add(id, reasons);
        }
        reasons.Add(reason);
    }

    /// @brief Empty status means all triggerable English lines have a primary candidate.
    internal string Reasons(string id) {
        if (!Source.ContainsKey(id)) { return "noEnglishTrigger"; }
        return Blockers.TryGetValue(id, out SortedSet<string>? reasons) ? string.Join('|', reasons) : "";
    }

    /// @brief Provide both lookup paths without counting a caption twice in the primary totals.
    internal object Summary() => new {
        sourceEvents = Source.Count, sourceLines = Source.Values.Sum(),
        candidateEvents = Events, candidateLines = Lines,
        completeEvents = Matches.Count(pair => pair.Value == Source[pair.Key]),
        prefixedEvents = Labeled.Count, prefixedLines = Labeled.Values.Sum(),
        prefixedOnlyEvents = PrefixedOnly, anyFormEvents = Events + PrefixedOnly, details = Details
    };

    /// @brief Native split tracks require identical start times. A single cue only needs a counterpart.
    static bool Aligned(List<CoverageLine> rows, List<CoverageLine>? translated) {
        return translated != null && rows.Count == translated.Count &&
            (rows.Count == 1 || rows.Select(line => line.Start).SequenceEqual(translated.Select(line => line.Start)));
    }

    /// @brief A prefixed key is a separate lookup only when the English source has a display label.
    static string? Label(CoverageLine line) {
        return line.Name == null ? null : CoverageLine.Normalize(line.Name + ": " + line.Key);
    }

    /// @brief Add one occurrence to the single collision map, keeping per-form counts separately.
    static void Merge(Dictionary<string, CoverageKey> index, Dictionary<string, int> counts,
                      string key, CoverageLine? target) {
        if (!index.TryGetValue(key, out CoverageKey? entry)) {
            entry = new();
            index.Add(key, entry);
        }
        entry.Add(target);
        counts[key] = counts.GetValueOrDefault(key) + 1;
    }

    /// @brief Count accepted input occurrences only after every competing translation has been seen.
    static object Summarize(Dictionary<string, CoverageKey> index, Dictionary<string, int> counts) {
        return new {
            distinctInputs = counts.Count, lines = counts.Values.Sum(),
            distinctByStatus = counts.Keys.GroupBy(key => index[key].Status).ToDictionary(group => group.Key, group => group.Count()),
            linesByStatus = counts.GroupBy(pair => index[pair.Key].Status).ToDictionary(group => group.Key, group => group.Sum(pair => pair.Value))
        };
    }

    /// @brief Reproduce AsylumSpeechIndex or OriginsCaptions. Plain and labeled inputs share all collisions.
    internal static CoverageHud Text(Dictionary<string, List<CoverageLine>> source,
                                     Dictionary<string, List<CoverageLine>> destination, bool asylum) {
        Dictionary<string, CoverageKey> index = new(StringComparer.Ordinal);
        Dictionary<string, int> plain = new(StringComparer.Ordinal);
        Dictionary<string, int> prefixed = new(StringComparer.Ordinal);
        int unaligned = 0;
        foreach (var track in source) {
            destination.TryGetValue(track.Key, out List<CoverageLine>? translated);
            bool aligned = Aligned(track.Value, translated);
            if (!aligned) { unaligned += track.Value.Count; }
            for (int i = 0; i < track.Value.Count; ++i) {
                CoverageLine line = track.Value[i];
                CoverageLine? target = aligned ? translated![i] : null;
                Merge(index, plain, line.Key, target);
                if (!asylum && Label(line) is string label) { Merge(index, prefixed, label, target); }
            }
        }
        CoverageHud report = new(source, new {
            unalignedSourceLines = unaligned, plain = Summarize(index, plain), prefixed = Summarize(index, prefixed)
        });
        foreach (var track in source) {
            foreach (CoverageLine line in track.Value) {
                if (index[line.Key].Status is "withLabel" or "withoutLabel") {
                    report.Matches[track.Key] = report.Count(track.Key) + 1;
                } else {
                    report.Reject(track.Key, index[line.Key].Status);
                }
                if (!asylum && Label(line) is string label && index[label].Status is ("withLabel" or "withoutLabel")) {
                    report.Labeled[track.Key] = report.Labeled.GetValueOrDefault(track.Key) + 1;
                }
            }
        }
        return report;
    }

    /// @brief Count only verified mask candidates. The HUD still needs an independently matched visible name.
    internal static CoverageHud Knight(SqliteConnection db, Dictionary<string, List<CoverageLine>> source, string root) {
        KnightHudFont font = new(Path.Combine(root, "CookedPCConsole", "fonts_en.upk"));
        int names = KnightHudIndex.Names(Path.Combine(root, "Localization", "INT", "CHARACTER.int"))
            .Count(name => KnightHudIndex.Fits(font.Measure(name + ": "), true));
        using SqliteCommand sql = db.CreateCommand();
        sql.CommandText = KnightHudIndex.Pairs;
        using SqliteDataReader rows = sql.ExecuteReader();
        HashSet<string> eligible = new(StringComparer.Ordinal);
        HashSet<string> outsideLimits = new(StringComparer.Ordinal);
        int consensus = 0, entries = 0;
        while (rows.Read()) {
            consensus += rows.GetInt32(2);
            string text = rows.GetString(1);
            if (KnightHudIndex.Fits(font.Measure(text), false)) {
                eligible.Add(text);
                entries += rows.GetInt32(2);
            } else {
                outsideLimits.Add(text);
            }
        }
        if (names == 0 || eligible.Count == 0 || source.Values.Any(lines => lines.Count != 1)) {
            throw new InvalidDataException("Invalid HKH1 input");
        }
        CoverageHud report = new(source, new {
            nameMasks = names, bodyMasks = eligible.Count, withoutConsensus = source.Count - consensus,
            outsideMaskLimits = consensus - entries, requiresVisibleName = true
        });
        foreach (var track in source) {
            string text = track.Value[0].Body;
            if (eligible.Contains(text)) {
                report.Matches.Add(track.Key, 1);
            } else {
                report.Reject(track.Key, outsideLimits.Contains(text) ? "maskLimits" : "noTranslationConsensus");
            }
        }
        if (report.Events != entries) { throw new InvalidDataException("Knight catalog and HUD masks disagree"); }
        return report;
    }
}
