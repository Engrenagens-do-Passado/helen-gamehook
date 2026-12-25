/** @brief Worker-only event registration surface; numbers are proposals, not filesystem, process or memory authority. */
declare const helen: {
    /** @brief Registers once during source initialization; each bounded event must complete synchronously with finite numeric data. */
    readonly onEvent: (callback: (eventId: number, values: readonly number[]) => readonly number[]) => void;
};
