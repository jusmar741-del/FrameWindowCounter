# Frame Window Counter

A non-GD style frame counter for Geometry Dash.

Every time you click (or release), the mod measures how many frames (physics steps at 240 Hz) passed since your last input and files it into a bucket:

| Bucket | Meaning |
|--------|---------|
| 9-12 | ~20 Hz frame perfect |
| 7-8  | ~30 Hz |
| 5-6  | ~40 Hz |
| 4    | ~60 Hz |
| 3    | ~80 Hz |
| 2    | ~120 Hz |
| 1    | 240 Hz - a hard 1-frame jump |

- Counter overlay in the top-left, color coded
- A colored ring with the gap number is drawn at every click
- Resets every attempt (optional)
