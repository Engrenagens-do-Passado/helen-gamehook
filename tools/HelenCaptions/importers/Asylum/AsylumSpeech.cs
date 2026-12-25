using System.Text.Json;

/// @brief Resolve speech metadata by package-local object links, keeping the action context when an export is reused.
internal sealed class AsylumSpeech {
    /// @brief Native conversation identity and English text are independent of action classification.
    readonly AsylumNames Names;
    /// @brief Distinct uses of each wave in the current package only.
    readonly Dictionary<int, HashSet<string>> Uses = new();
    /// @brief Only actions explicitly disabling subtitles are included here, even if the audio has no native text.
    readonly SortedDictionary<string, List<int>> Disabled = new(StringComparer.Ordinal);
    /// @brief Preserve ambiguity when the same event can be played via different channels.
    readonly SortedSet<string> Mixed = new(StringComparer.Ordinal);
    /// @brief Event IDs with an English subtitle that a linked action explicitly disables.
    readonly SortedSet<string> DisabledWithText = new(StringComparer.Ordinal);
    /// @brief Number of original actions carrying bSubtitles=false, including actions without a wave.
    int DisabledActions;
    /// @brief Count actual caption rows tagged thought in this import.
    int Thoughts;
    /// @brief Count actual caption rows reached through radio actions.
    int Radio;

    /// @brief Reuse the exact name table throughout one import.
    public AsylumSpeech(AsylumNames names) {
        Names = names;
    }

    /// @brief Resolve direct speech, random choices, and conversations in the audited sibling. Never join IDs across maps.
    public void BeginPackage(JsonElement package, HashSet<int> ids) {
        Uses.Clear();
        string source = package.GetProperty("localized").GetString()!;
        ILookup<int, JsonElement> lines = package.GetProperty("lines").EnumerateArray()
            .ToLookup(line => line.GetProperty("conversation").GetInt32());
        foreach (JsonElement action in package.GetProperty("actions").EnumerateArray()) {
            string kind = "dialogue";
            if (action.GetProperty("kind").GetString() == "RSeqAct_RadioDialogueLine") {
                kind = action.TryGetProperty("bIsThought", out JsonElement flag) && flag.GetBoolean() ? "thought" : "radio";
            }
            bool disabled = action.TryGetProperty("bSubtitles", out JsonElement show) && !show.GetBoolean();
            if (disabled) ++DisabledActions;
            IEnumerable<JsonElement> waves;
            if (action.TryGetProperty("waveIds", out JsonElement direct)) {
                waves = direct.EnumerateArray();
            } else if (action.TryGetProperty("conversation", out JsonElement conversation)) {
                waves = lines[conversation.GetInt32()].SelectMany(line => line.GetProperty("waveIds").EnumerateArray());
            } else {
                continue;
            }
            foreach (int id in waves.Select(item => item.GetInt32()).Distinct()) {
                if (!ids.Contains(id)) throw new InvalidDataException($"Invalid wave link in {source} #{id}");
                if (!Uses.TryGetValue(id, out HashSet<string>? uses)) {
                    uses = new(StringComparer.Ordinal);
                    Uses.Add(id, uses);
                }
                uses.Add(kind);
                if (disabled) {
                    string key = FormattableString.Invariant($"wave:{source}#{id}");
                    if (!Disabled.TryGetValue(key, out List<int>? actions)) {
                        actions = new();
                        Disabled.Add(key, actions);
                    }
                    actions.Add(action.GetProperty("id").GetInt32());
                }
            }
        }
        foreach (JsonElement bark in package.GetProperty("barks").EnumerateArray()) {
            foreach (JsonElement wave in bark.GetProperty("waveIds").EnumerateArray()) {
                if (Uses.TryGetValue(wave.GetInt32(), out HashSet<string>? uses)) uses.Add("dialogue");
            }
        }
    }

    /// @brief Apply a channel tag only when every linked use agrees. Conflicts retain ordinary dialogue presentation.
    public string Kind(int id, string key) {
        if (!Uses.TryGetValue(id, out HashSet<string>? uses)) return "dialogue";
        if (uses.Count == 1) return uses.Single();
        Mixed.Add(key);
        return "dialogue";
    }

    /// @brief Count only imported text. Never turn a missing subtitle into a fabricated sound description.
    public void Track(string key, string? actor, string kind, int count) {
        Names.Count(actor, count);
        if (kind == "thought") Thoughts += count;
        else if (kind == "radio") Radio += count;
        if (count > 0 && Disabled.ContainsKey(key)) DisabledWithText.Add(key);
    }

    /// @brief Keep a trace from each explicitly disabled event to its native action IDs for future playback checks.
    public object Report() => new {
        names = Names.Report(), thought = Thoughts, radio = Radio, mixedUse = Mixed, disabledActions = DisabledActions,
        disabledByAction = Disabled, disabledWithText = DisabledWithText
    };
}