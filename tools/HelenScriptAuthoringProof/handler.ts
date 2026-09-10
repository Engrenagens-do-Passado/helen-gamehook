/** @brief Reads the single approved fixture value; no process, filesystem, or network API is available. */
const snapshot: number = helen.readSnapshot();
if (!Number.isInteger(snapshot)) {
    throw new Error("Fixture snapshot must be an integer");
}
if (snapshot !== 42) {
    throw new Error("Unexpected fixture snapshot");
}
snapshot;
