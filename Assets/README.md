# GBDV 2 Assets

This directory contains replaceable visual assets for the compact guitar multi-effects pedal interface.

## Structure

- `Chassis/` — front-panel and enclosure artwork.
- `Screen/` — screen backgrounds, frames and optional display textures.
- `Knobs/` — shared rotary-knob artwork. The two encoder instances rotate independently in the UI.
- `Footswitch/` — footswitch cap and indicator artwork.
- `Icons/` — effect-category and navigation icons.

## Asset guidelines

- Prefer transparent PNG for raster artwork; SVG is acceptable for clean scalable icons when supported by the UI renderer.
- Keep source artwork at 2x or 3x the intended display resolution.
- Use transparent backgrounds for separate controls.
- Keep the chassis, screen, knobs and footswitch as separate layers/files. Do not bake movable controls into the chassis image.
- The two physical encoders should reuse the same knob artwork but have independent value, angle and interaction state.
- Keep filenames stable and descriptive. Avoid embedding parameter values or animation frames into a control's base filename.

## Planned visual layers

1. Chassis front panel.
2. Screen bezel / screen background.
3. Two independent rotary knobs.
4. Footswitch cap and status ring/LED.
5. Optional labels and small status icons.

No production artwork is included yet; these folders are asset destinations and integration guidance.
