/// @brief Keep the catalog identity and original-text presence of one dialogue export during an offline census.
internal sealed class GapEvent {
    /// @brief Require complete event identity while retaining genuinely optional character and voice evidence.
    internal GapEvent(string id, string source, string nativeKey, string path, string? character, string? voice, bool hasImportedText) {
        Id = id;
        Source = source;
        NativeKey = nativeKey;
        Path = path;
        Character = character;
        Voice = voice;
        HasImportedText = hasImportedText;
    }

    /// @brief Stable catalog identity combining the package filename with its one-based export number.
    internal string Id { get; }
    /// @brief Exact source filename; package paths are never inferred from dialogue wording.
    internal string Source { get; }
    /// @brief Original one-based export index expressed as an invariant decimal string.
    internal string NativeKey { get; }
    /// @brief Native object name, including any numbered FName suffix.
    internal string Path { get; }
    /// @brief Explicit native character identifier, absent when the game stores voice metadata alone.
    internal string? Character { get; }
    /// @brief Original resolved voice type; this value never implies a particular character identity.
    internal string? Voice { get; }
    /// @brief True only when at least one original imported wording row exists in any catalog locale.
    internal bool HasImportedText { get; }

}
