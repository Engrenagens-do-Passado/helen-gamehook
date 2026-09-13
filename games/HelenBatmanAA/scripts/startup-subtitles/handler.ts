/** @brief Maps Batman's six subtitle-size setting states to the existing native subtitle hook's scale values. */
function MapSubtitleScale(): number {
    switch (helen.input) {
        case 0: return 1;
        case 1: return 1.5;
        case 2: return 2;
        case 3: return 4;
        case 4: return 6;
        case 5: return 8;
        default: throw new Error("Subtitle size must be an integer from 0 through 5");
    }
}

helen.onReady(MapSubtitleScale);
