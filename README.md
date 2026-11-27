# Kaboom Arena (CSD1451 — Team BEAN)

A real-time 2D action game built in C/C++ on DigiPen's Alpha Engine (`AEEngine`), featuring a fixed-timestep update loop, binary tile collision detection, custom 3x3 matrix math, and particle effects.

> **Attribution Note:** This repository is a public portfolio mirror of our DigiPen Singapore CSD1451 team project (`Nichhhhhh/CSD1451_BEAN`), preserved with full commit history to credit all contributors.

---

## Problem & Constraint
Deliver deterministic 60 FPS 2D physics, collision resolution, and responsive combat controls in native C/C++ without relying on a high-level commercial game engine.

## Design Choice & Trade-off
- **Chosen:** A fixed-timestep game loop paired with axis-separated binary grid collision checks and a lightweight custom `Matrix3x3` transform library.
- **Trade-off:** Less flexible than arbitrary polygon physics, in exchange for predictable frame-rate-independent movement and zero tunneling bugs on fast projectiles and player dashes.

## What Was Tested, What Failed & What Changed
- **Tested:** Frame-time stability, corner/wall collision edge cases, multi-entity particle bursts, and clean memory teardown across level transitions.
- **What failed:** Early combined X/Y collision resolution caused players to snag on tile seams and occasionally clip through corners during simultaneous movement.
- **What changed:** Split collision snapping into sequential horizontal and vertical passes with explicit hot-spot checks, eliminating wall snags and keeping memory allocations flat across resets.

## Build & Run
1. Open the Visual Studio solution inside the `BEAN/` directory on Windows.
2. Select **Release** or **Debug** (`x64`) and build (`Ctrl + Shift + B`).
3. Run (`F5`) to launch Kaboom Arena.

---

## Team & Credits (Team BEAN)
Built collaboratively for CSD1451 at SIT–DigiPen Singapore:
- **Muhammad Afif Jazimin Bin Johari** ([@nimizaj](https://github.com/nimizaj)) — Core gameplay systems, collision/physics, and C/C++ implementation
- **Tan Kai Wen Nichelle** ([@Nichhhhhh](https://github.com/Nichhhhhh)) — Repository owner & co-developer
- **Ericia Ng** ([@ngericiaa](https://github.com/ngericiaa)) — Co-developer
- **[@brandodado](https://github.com/brandodado)** — Co-developer
