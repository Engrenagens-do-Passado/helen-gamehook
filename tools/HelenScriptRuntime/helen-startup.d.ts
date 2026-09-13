/** @brief Startup-only scripting surface; native code independently validates every returned scalar proposal. */
interface HelenStartupApi {
    /** @brief Immutable numeric setting captured by the trusted profile before any dependent native hooks are installed. */
    readonly input: number;
    /** @brief Registers one synchronous result callback; promises, repeated registration and asynchronous jobs are rejected. */
    readonly onReady: (callback: () => number) => void;
}

/** @brief Nonreplaceable worker-local binding with no filesystem, process, pointer or arbitrary native-call access. */
declare const helen: HelenStartupApi;
