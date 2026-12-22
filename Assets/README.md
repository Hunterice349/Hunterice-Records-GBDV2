# GBDV 2 Assets

This is the single, flat directory for replaceable production artwork. Do not create nested asset folders.

## Expected files

Use descriptive filenames in this directory. The initial integration expects these logical layers:

- chassis/front-panel artwork (static background)
- display frame and optional screen background
- shared rotary-knob artwork (one source image reused by independent controls)
- footswitch artwork and, if supplied separately, its indicator/LED
- optional icons and overlays

The exact filenames and dimensions will be finalized after the production images are uploaded and inspected.

## Artwork and interaction rules

- Prefer transparent PNG for separate movable elements. Keep the chassis as a separate static image.
- Supply artwork at 2x or 3x its intended on-screen size where practical.
- Do not bake movable knobs or the footswitch into the chassis image.
- The same knob image may be reused by multiple controls, but every instance has independent parameter value and rotation.
- The pointer/white marker is part of the knob artwork and must rotate with that image.
- The rotation pivot must be calibrated against the actual supplied image; do not assume the image centre is the visual pivot.
- Knob travel is bounded from minimum at the left stop to maximum at the right stop. No continuous 360-degree spinning.
- Screen text, values and interactive controls remain live UI elements rather than flattened into the chassis artwork.

No production artwork is included yet. The directory is intentionally flat and ready for the supplied images.
