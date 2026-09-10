namespace HelenHook.Discovery;

/** @brief Complete bounded candidate list for one exact byte pattern in captured file-backed sections. */
public sealed class PatternSearchReport {
    /** @brief Version of the discovery result schema. */
    public int Schema => 1;
    /** @brief Identifies the producer independently of runtime handler versions. */
    public string ToolVersion => "helen-discovery/0.1";
    /** @brief Search results do not authorize memory access or become trusted bindings. */
    public string Trust => "unapproved-observation";
    /** @brief Fingerprint of the single captured executable searched. */
    public required string Sha256 { get; init; }
    /** @brief Exact lowercase bytes searched; no wildcard or text-encoding interpretation. */
    public required string Pattern { get; init; }
    /** @brief Complete number of matches; exceeding the requested bound produces an error instead. */
    public int CandidateCount => Candidates.Count;
    /** @brief Distinguishes no result, one candidate and ambiguity without implying runtime validation. */
    public string Status => Candidates.Count == 0 ? "none" : Candidates.Count == 1 ? "unique-candidate" : "ambiguous";
    /** @brief Read-only evidence for each match, including RVA, file offset and expected bytes. */
    public required IReadOnlyList<RvaObservation> Candidates { get; init; }
}
