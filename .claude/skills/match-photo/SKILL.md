---
name: match-photo
description: Rebuild a photograph as a procedural C++ scene and render it in Arnold, checking it against the photo by measurement. Use when someone asks to recreate, match or rebuild a photo in Arnold.
---

# Rebuild a photograph in Arnold

Work in this order. Each step has a check; don't go on until it passes.

## 1. Choose the photograph
- Pick hard edges and repeated parts (buildings, objects). Avoid recognisable people.
- A second photograph of the same place is worth a lot: it fixes depth. Check that the licence allows reuse, and keep the credit.

## 2. Solve the camera
- Read 20 or more matching points off enlarged crops. Use known straight lines and right angles.
- Solve position, direction and focal length with least squares (`tools/calib.py`).
- **Check:** known points land within a few pixels in every photograph.

## 3. Measure, then build
- Flatten the photo onto each wall plane (`tools/elev.py`) and read sizes in metres.
- Put sizes in one table and build from a small kit of parts (`src/kit.h`): boxes, swept mouldings, turnings, fretwork.
- Give each physical piece its own random number (`fresh()`). It drives colour variation, and step 7 needs it.
- **Check:** outline the mesh over the photo with `tools/preview.cpp`. No Arnold needed.

## 4. Light
- Render sun and sky as separate light groups in one pass. Solve their strengths, the paint colours and the tone curve together (`tools/solve.py`).
- Sun direction comes from a shadow whose caster you can identify.
- **Check:** compare flat areas in light and in shade, not the average of the frame.

## 5. Detail and wear
- Fix the largest visible error first. Compare 100% crops side by side.
- Trees: trace crown outline and main limbs, then grow leaves inside. Even spacing looks fake; clump them.

## 6. Render and develop
- Test at quarter size. Then one full render with albedo, normal and id outputs.
- Denoise, apply the solved tone curve, add the grain measured in the photo's sky.

## 7. Settle the geometry onto the photo
- `tools/settle.py` measures the gap across each edge and lets every piece shift, stretch and lean slightly.
- **Do not use a smooth warp.** It gave better numbers and visibly bent the timber.
- Slide pieces along the wall they sit on, not square to the camera, or thin trim sinks into the wall.
- Let small beads and buttons follow what they sit on. Fitted alone, they jitter.
- Move a roof and the boarding under it as one piece, or the boarding shows through.
- Mask repeating shingles: they lock onto the wrong row.
- **Check:** test on whole areas left out of the fit, then look from the second camera.

## 8. Report honestly
- Give the measured gap, what share of edges could be matched at all, and what is still guessed.
