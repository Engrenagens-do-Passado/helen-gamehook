namespace HelenHook.Discovery;

/** @brief Versioned console failure that cannot be mistaken for successful inspection output. */
public sealed class DiscoveryError {
    /** @brief Error envelope schema shared with this tool's successful reports. */
    public int Schema => 1;
    /** @brief Producer identifier for automation and reproducibility. */
    public string ToolVersion => "helen-discovery/0.1";
    /** @brief Failure category; never signals a partial success or an approved binding. */
    public required string Error { get; init; }
    /** @brief Human-readable cause, serialized with JSON escaping. */
    public required string Message { get; init; }
}
