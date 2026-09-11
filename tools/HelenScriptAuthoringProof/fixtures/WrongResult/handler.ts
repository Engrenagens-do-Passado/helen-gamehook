/** @brief Exercises host result validation rather than a thrown JavaScript exception. */
helen.onReady((): number => {
    helen.readSnapshot();
    return 41;
});
