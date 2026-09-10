/** @brief Narrow evaluation API, not the final SDK; runtime enforcement remains in the native capability bridge. */
interface HelenProofApi {
    /** @brief Registers one synchronous callback during initialization; invoked once afterward, never retried. */
    readonly onReady: (callback: () => number) => void;
    /** @brief Reads the approved fixture once per session; accepts no paths, addresses, or capability identifiers. */
    readonly readSnapshot: () => number;
}

/** @brief Native-owned, nonreplaceable host binding published only after source/session validation. */
declare const helen: HelenProofApi;
