/// @brief One timed USM phrase with its own language and exclusive end time.
/// @param Locale Language resolved from the game's subtitle channel assignment.
/// @param Start First visible millisecond on the movie clock.
/// @param End First millisecond after the phrase.
/// @param Text Localized UTF-8 dialogue without the container's duration prefix.
internal sealed record MovieLine(string Locale, int Start, int End, string Text);
