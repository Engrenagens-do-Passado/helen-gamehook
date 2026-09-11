/** @brief Proves terminal errors remain deliverable after consuming the one-shot capability. */
helen.onReady((): number => {
    const snapshot: number = helen.readSnapshot();
    throw new Error(`Snapshot was ${snapshot}; the following TypeScript operation failed`);
});
