/** @brief Reads the approved fixture once native setup and script registration have completed. */
helen.onReady((): number => {
    const snapshot: number = helen.readSnapshot();
    if (!Number.isInteger(snapshot)) {
        throw new Error("Fixture snapshot must be an integer");
    }
    if (snapshot !== 42) {
        throw new Error("Unexpected fixture snapshot");
    }
    return snapshot;
});
