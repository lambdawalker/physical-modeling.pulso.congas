# Execution ownership and migration

Cuero 2 resolves each key to a drum and physical recipe. Native and HTML editors share `cueroexec::Draft`, validation, name encoding, routing, copy/save and audition messages. The audio callback consumes a bounded queue of draft recipes without changing host parameters.

## Ownership

| Quantity | Owner | Retired duplicate |
|---|---|---|
| Contact area, compliance and geometry | Profile palm share, finger firmness/spread, hand angle, cup | Gesture/articulation selector, per-drum firmness/span/cup/angle |
| Position and scatter | Profile X/Y, signed channel movement, rotated bounded area | Strike radius and per-drum aim variations |
| Secondary contact / friction | Unilateral compliant contact and hand motion | Snap, slap delay, rebound multiplier, prescribed rub impulses |
| Active hand pressure | Profile closing/hold/release equation, live CC1 takeover | Separate hidden stroke damping and duplicate pressure/release controls |
| Player variation | Common player, then explicit profile variation | Cuero Accent, Drift, Humanize, Fatigue, Velocity curve |
| Body response | Cuero membrane, shell and cavity | Common generic contact/material overlay |
| Microphone and room | Common recording, inserts and returns | Cuero legacy bleed and room/send stage |

The stationary Common auxiliary damper remains independent of the moving execution hand. Tuning, decay and level variations still belong to their instrument controls. The solver receives a recipe, never an articulation name. A Rebound recipe applies follow-through before withdrawal; the solver determines whether and when contact repeats. It does not promise exactly two strikes. An authored flam with an exact interval should use two MIDI notes.

The contact model resolves finger and palm masses against compliant surfaces, with force capped at 300 N per contact and contact simulation bounded to 120 ms. Tangential advection uses local modal gradients. This is a bounded musical approximation, not a measured hand or membrane finite-element model.

## Editing

Ctrl-click any key. Choose its drum, profile and layout. Save updates all bindings of the selected profile across layouts. The affected-key list is available in both views. Copy allocates a free user profile and changes only this binding; a new layout copies all resolved assignments. Duplicate names and full banks are rejected before any writes. Disabling a key saves a silent binding without editing the shared recipe.

Changes remain a draft until Save. Audition uses the same physical resolver but does not write the bank or key map. Cancel, Escape and closing the dialog discard the draft. Both renderers offer a position map, rotated variation area, pressure graph, 3D positioning, concentric variation controls and typed values. The pressure graph assumes initial grip zero; actual closing begins at the current live grip.

Position is offset plus signed CC displacement, then variation inside the rotated area and playable surface. Rejection is bounded to 32 attempts; failure uses the playable center. Common player scatter can move this resolved point afterward. Disable player scatter for exact position comparisons.

## State compatibility

- All previously published host parameter indices remain reserved. Canonical storage is appended after Common's model fields. Hidden storage is serialized by hosts and WAM but excluded from HTML controls and search.
- Raw zero means an unauthored canonical field. On recall, it derives from the initial recipe and available authored legacy values. Canonical values use `value + 1`, so an explicit physical zero remains distinguishable from a default.
- Authored legacy gesture, X/Y/area, pressure and release values are translated into physical inputs. Authored legacy names and user slots remain occupied. First saving a canonical profile materializes all fields; subsequent hidden legacy parameter changes cannot overwrite it.
- Kit version 6 adds the canonical bank and eight user layouts. Versions 1–5 remain readable and are translated lazily. Parsing validates the complete kit before applying it.
- Legacy snap, artificial secondary-contact timing and old room/bleed stages have no equivalent output multiplier. They are intentionally retired. Old projects and kits retain their parameter IDs but **do not promise identical audio**. Keep the previous plug-in version for exact recall.
- Twelve initial recipes leave four new profile slots in the 16-slot route format. Existing user slots consume that capacity rather than being overwritten. Eight additional layout slots are independent of the five factory layouts.

Common is pinned to `58d566e9690e994d0025daa560ca7cb53d5c0021` in the submodule, manifest and reusable workflow. This includes the latest Common main plus the CC-test correction in [Common #28](https://github.com/lambdawalker/physical-modeling.pulso.common/pull/28). This is a development commit pin; publishing a stable release still needs the normal dependency release checks.

## Verification

Run `bash scripts/test.sh` for DSP, editor transactions, kit recall, MIDI routing, control response and sample-rate stress. Build the portable native VST3/CLAP with `make -C Source PORTABLE_UI=1 -j4`.

Build Wasm with `scripts/web.sh`, then run `node web/test-layout.cjs dist/web/Cuero` with Playwright installed. The Common workflow discovers this product test automatically. `SCREENSHOT_DIR` retains desktop and phone previews. The Common browser suite additionally checks renderer switches, MIDI audio, GPU fallback and instance isolation.

These checks establish functional behavior, finite audio and state consistency. Listening in a DAW and on target Android hardware remains necessary before publishing a sound-model release.
