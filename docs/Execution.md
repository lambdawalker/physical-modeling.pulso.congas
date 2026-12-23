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

Changes remain a draft until Save. Audition uses the same physical resolver but does not write the bank or key map. Cancel, Escape and closing the dialog discard the draft. Changing the assigned drum preserves the current unsaved recipe. Editing either axis or switching back to the head projects the draft immediately onto the playable surface. Both renderers offer a position map, rotated variation area, pressure graph, 3D positioning, concentric variation controls and typed values. The pressure graph assumes initial grip zero; actual closing begins at the current live grip.

Position is offset plus signed CC displacement, then variation inside the rotated area and playable surface. Rejection is bounded to 32 attempts; failure uses the playable center. Common player scatter can move this resolved point afterward. Disable player scatter for exact position comparisons.

## State compatibility

- All previously published host parameter indices remain reserved. Canonical storage is appended after Common's model fields. Hidden storage is serialized by hosts and WAM but excluded from HTML controls and search.
- Raw zero means an unauthored canonical field. On recall, it derives from the initial recipe and available authored legacy values. Canonical values use `value + 1`, so an explicit physical zero remains distinguishable from a default.
- Authored legacy gesture, X/Y/area, pressure and release values are translated into physical inputs. Authored legacy names and user slots remain occupied. First saving a canonical profile materializes all fields; subsequent hidden legacy parameter changes cannot overwrite it.
- Kit version 8 appends the global conga set after the 16 contact assignments introduced in version 7. Older kits select Set 1. The **Conga set** parameter follows the existing host parameters and leaves their IDs unchanged.
- Kit version 6 adds the canonical bank and eight user layouts. Versions 1–5 remain readable and are translated lazily. Parsing validates the complete kit before applying it.
- Legacy snap, artificial secondary-contact timing and old room/bleed stages have no equivalent output multiplier. They are intentionally retired. Old projects and kits retain their parameter IDs but **do not promise identical audio**. Keep the previous plug-in version for exact recall.
- Twelve initial recipes leave four new profile slots in the 16-slot route format. Existing user slots consume that capacity rather than being overwritten. Eight additional layout slots are independent of the five factory layouts.

Common is pinned consistently in the submodule, dependency manifest and reusable workflow. Both editor views use Common's execution schema, native and HTML surface maps, icons, controls and panel shell.

## Verification

Run `bash scripts/test.sh` for DSP, editor transactions, kit recall, MIDI routing, control response and sample-rate stress. Build the portable native VST3/CLAP with `make -C Source PORTABLE_UI=1 -j4`.

Build Wasm with `scripts/web.sh`, then run `node web/test-layout.cjs dist/web/Cuero` with Playwright installed. The Common workflow discovers this product test automatically. `SCREENSHOT_DIR` retains desktop and phone previews. The Common browser suite additionally checks renderer switches, MIDI audio, GPU fallback and instance isolation.

These checks establish functional behavior, finite audio and state consistency. Listening in a DAW and on target Android hardware remains necessary before publishing a sound-model release.

## Editor categories

| Panel | Per-key controls |
|---|---|
| Assignment | Layout, profile, drum, Strike/Choke, enabled key, X/Y controller interpretation |
| Strike position | X, Y, independent scatter, area rotation/shape, head/rim/shell |
| Hand contact | MIDI/fixed velocity and variation, palm share, finger firmness/spread, hand angle, palm cup |
| Hand motion | Tangential speed and direction, follow-through, withdrawal acceleration and start time |
| Grip and closing | Target grip and variation, hand position/area, closing switch, delay/time/curve |
| Release | Release switch, hold delay, opening time, remaining grip and curve |

Closing and release switches retain their values when disabled. Velocity remains a From MIDI/Fixed selector. Choke disables impact controls and changes the same pressure envelope used by a strike. The HTML pressure graph is sampled by C++ from that equation, rather than maintaining a second JavaScript implementation.

## HTML panel parity

| Native workflow | HTML location |
|---|---|
| Play, Body, Mix | Named categories; all retained knobs can also be scrolled in All |
| Studio Bodies/Contact/Player/Outputs/Inspect | Studio, Player, Outputs and Inspect; shared tabbed panel |
| Mic + FX Strip/Mics/Shape/Space/Compare | Recording, Microphones, FX and Room; shared tabbed panel |
| Two-bar score | Steps; native 32-cell data, hit recipe, velocity, timing and MIDI export |
| Library | Native kit slots/import/export and factory kits |
| Controller assignment | MIDI panel and each knob’s main/variation CC badge |
| Surface/contact/release editors | Per-key execution editor, plus local audition map beside piano |

No legacy gesture/pressure control is restored to fill an empty panel. The HTML panels consume native IDs and actions. Studio plots use engine spectrum meters and native mode geometry; the microphone graph uses the native polar response. Hidden execution storage, routing words and retired controls stay outside ordinary controls and search.

Common owns the reusable Studio/recording panels, parameter widgets, search behavior, graph rendering, presentation adapters and shared styles. Cuero owns conga-specific grouping, assignment, library/score actions and profile semantics. Search supports category names and current/all active drum/microphone scope; all-slot results show teal owner superscripts. Portrait focus temporarily changes the camera and restores the landscape view when rotated back.

## Surface and microphone presentation

S1 is the head (disk), S2 the rim (annulus), and S3 the shell (unwrapped cylinder). The outline button changes presentation without editing physical coordinates or variation shape. Shift-drag adjusts the independent X/Y scatter. Main-map settings are local audition state; per-key settings remain isolated drafts until Save. Valid 3D draft clicks place and audition; camera drags do not strike.

Fresh Cuero instances place the primary microphone at 65° elevation above the head. Audio, native and HTML defaults use the same value. Saved elevation values, including zero, remain authoritative. Physical pickup positions use centimetres converted to Art model units, without compressing distance for display. A Classic pickup uses its original top-mounted rig when physical radiation is disabled; enabling a physical pickup uses the audio engine's actual position. This changes fresh-default physical pickup sound, while preserving authored microphone settings.
