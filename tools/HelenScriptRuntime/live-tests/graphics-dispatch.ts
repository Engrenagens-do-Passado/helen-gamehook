/// <reference path="../helen-live.d.ts" />

/** @brief Fixture-only six-field policy: proposes changed draft values, while native code alone applies and verifies them. */
helen.onEvent((id: number, values: readonly number[]): number[] => {
    if (id !== 31 || values.length !== 14) { throw new Error("Invalid graphics fixture request"); }
    let changed = 0;
    for (let index = 0; index < 6; ++index) {
        if (values[1 + index] !== values[7 + index]) { changed |= 1 << index; }
    }
    if ((changed & ~values[0]) !== 0) { throw new Error("Unapproved graphics fixture change"); }
    return [changed, ...values.slice(7, 13), values[13]];
});
