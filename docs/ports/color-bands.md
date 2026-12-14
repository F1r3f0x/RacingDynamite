# Windows palette bands

## Classifying a palette

[Color_ClassifyPaletteBands](../../tracking/behavior/0x24e0.json) visits all 256 entries four times. The brightness of a color is the integer mean of its red, green and blue bytes. The lists overlap and preserve palette order.

| List | Included brightness |
| --- | --- |
| 0 | 0 through 95 |
| 1 | 33 through 159 |
| 2 | 97 through 223 |
| 3 | 161 through 255 |

Each list ends with a signed −1. When all 256 colors qualify, that terminator overwrites the first word of the next list or the green table. Later writes can replace it. The [classifier tests](../../tests/color_bands/contract.py) compare the order of those writes as well as the final tables.

The game then computes red and green chromaticity as 255 times the channel divided by the RGB sum, truncating fractions. Black yields 85 for both. After publishing a nonblack color's red value, the game reloads all three bytes. In the overlapping input test, the red store changes (0, 1, 0) to black. The second division faults before the green store. See the [original classifier analysis](../ghidra/windows_color_classifier_matching.md).

## Searching one band

[Color_FindNearestColorBanded](../../tracking/behavior/0x26c0.json) adds the target channels and chooses a list using signed shifts. With sum `s`, the list number is `((s >> 1) + (s >> 2)) >> 6`, capped at three. A negative result remains negative. Any negative list entry ends traversal.

Only candidates strictly between `max(0, target red chromaticity − 20)` and `target red chromaticity + 20` qualify. The game accumulates squared differences in red, green, blue order and stops evaluating a candidate as soon as the partial distance reaches the current best. The first equal-distance entry wins. The red lookup loads the square table pointer before the palette byte. Green and blue load it afterward. Controlled pointer changes in the [search tests](../../tests/color_bands/contract.py) distinguish these orders by the first faulting address.

At a best squared distance above 2,048, including no qualifying entry, the game reads and forwards the third caller word and searches the entire palette. A guarded stack fixture confirms the word stays unread on the fast path. See the [original search analysis](../ghidra/windows_color_banded_search_matching.md).

The [native shading caller](../../tests/color_bands/caller.c) requests gray 180. The bright list contains (212, 212, 180), at distance 2,048. Gray 160 is closer, but outside that list. The caller selects the bright entry. Changing the fallback to include equality fails this test, as does including gray 96 in the darkest list.

These comparisons cover synthetic palettes, selected overlaps, arithmetic boundaries, and memory and divide faults. They check external access order, partial results and normal cdecl returns. They do not verify fault recovery, arbitrary invalid addresses, private stack aliases, all shading or blend tables, or rendered color accuracy.
