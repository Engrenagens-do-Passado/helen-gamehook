/** @brief Demonstrates a TypeScript ready callback error delivered from the restricted worker. */
helen.onReady((): number => {
    throw new Error("This is a TypeScript error from inside the LPAC worker");
});
