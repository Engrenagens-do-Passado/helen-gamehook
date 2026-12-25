/// <reference path="../../helen-live.d.ts" />
/// <reference path="../../../../games/HelenBatmanAA/scripts/live-subtitles/SubtitleEvents.ts" />
/// <reference path="../../../../games/HelenBatmanAA/scripts/live-graphics/GraphicsEvents.ts" />

/** @brief Neutral fixture handler uses only the bounded numeric event API; native profiles own every resource mapping. */
helen.onEvent((id: number, values: readonly number[]): number[] => {
    if (id === 9) {
        return [values[0] + 1];
    }
    if (id === 17) {
        return [values[0], values[1]];
    }
    if (id === 31) {
        if (values.length === 30) { return BatmanGraphics.GraphicsEvents.Handle(id, values); }
        return [values[0] * 2];
    }
    if (id === 23 || id === 24) {
        return BatmanSubtitles.SubtitleEvents.Handle(id, values);
    }
    throw new Error("Unknown neutral fixture event");
});
