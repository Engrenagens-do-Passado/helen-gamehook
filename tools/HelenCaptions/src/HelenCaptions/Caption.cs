namespace HelenCaptions;

/// @brief A localized cue, including unresolved native timing and optional reviewed speaker styling.
public sealed class Caption {
    /// @brief Stable cue key within the event, suitable for corrections.
    public required string Id { get; init; }
    /// @brief Distinguishes dialogue, sounds, radio and internal speech.
    public required string Kind { get; init; }
    /// @brief Inclusive event-relative start when supplied by the source.
    public required long? StartMs { get; init; }
    /// @brief Exclusive end when supplied. A missing end must be resolved by the host.
    public required long? EndMs { get; init; }
    /// @brief Wording selected only for the requested language.
    public required string Text { get; init; }
    /// @brief Character identity independent of the voice used.
    public required string? SpeakerId { get; init; }
    /// @brief Display label when the locale has an approved name.
    public required string? Name { get; init; }
    /// @brief Optional 24-bit speaker accent in RGB order.
    public required int? Rgb { get; init; }
    /// @brief Raw voice preset, never promoted to character identity.
    public required string? VoiceType { get; init; }
}
