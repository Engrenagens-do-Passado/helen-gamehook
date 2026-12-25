/// @brief One shared plain or prefixed HUD key. A conflicting translation cannot become valid on a later hit.
internal sealed class CoverageKey {
    /// @brief First available target text, kept only in memory for exact equality checks.
    string? Text;
    /// @brief Only the first target can introduce a speaker. Later occurrences can remove it.
    CoverageLine? Named;
    /// @brief One missing translation or inconsistent set of starts blocks this key.
    bool Unaligned;
    /// @brief Two different localized bodies for the same visible key block substitution.
    bool Conflict;

    /// @brief Report one mutually exclusive disposition, giving missing alignment precedence over ambiguity.
    internal string Status => Unaligned ? "unaligned" : Conflict ? "ambiguous" : Named == null ? "withoutLabel" : "withLabel";

    /// @brief Apply the same speaker name and RGB consensus used by the native adapters.
    internal void Add(CoverageLine? target) {
        if (target == null) {
            Unaligned = true;
        } else if (Text == null) {
            Text = target.Key;
            Named = target.Name == null ? null : target;
        } else if (Text != target.Key) {
            Conflict = true;
        } else if (Named != null && (Named.Name != target.Name || Named.Color != target.Color)) {
            Named = null;
        }
    }
}
