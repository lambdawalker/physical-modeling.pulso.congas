# Cuero

**Download Cuero** · [Windows x64 (.exe)](https://lambdawalker.github.io/physical-modeling.pulso/download/Cuero/windows/) · [macOS universal (.dmg)](https://lambdawalker.github.io/physical-modeling.pulso/download/Cuero/macos/) · [Debian / Ubuntu amd64 (.deb)](https://lambdawalker.github.io/physical-modeling.pulso/download/Cuero/linux/)

**[▶ Play Cuero in your browser](https://lambdawalker.github.io/physical-modeling.pulso.congas/play/)** · [Download desktop plug-ins](https://github.com/lambdawalker/physical-modeling.pulso.congas/releases/latest)

[Open the Cuero guide](https://lambdawalker.github.io/physical-modeling.pulso.congas/) · [All Pulso instruments](https://lambdawalker.github.io/physical-modeling.pulso/)

A physically modeled conga family for VST3 and standalone performance. Start with a conga, tumba and quinto. Add up to four more drums, from a pocket drum and a requinto to a 14-inch super tumba. All 27 profiles use the same synthesis engine. There is no sample library to install.

[Hear eight bars](Demos/Cuero.wav) · [Download the MIDI](Demos/Cuero.mid) · [Compare three tunings](Demos/Trios.wav) · [Player guide](Source/standalone/PLAY.txt) · [Model and measurements](docs/Model.md) · [Roadmap](docs/Roadmap.md)

![Cuero's instrument viewport (earlier interface)](Screenshots/Viewport.png)

[Model + I/O and output pairs](#modeling-and-capture) · [Pulso feature guide](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/roadmap.md)

## Microphones, effects and 3D navigation

Open **Mic + FX** in the upper left of the viewport. The microphone follows the selected slot and shares its controls with the mixer.

- **Dynamic** emphasizes the impact and body of a hit.
- **Condenser** brings out the first edge and high-frequency detail.
- **Ribbon** rounds the attack and adds warmth at close range.

Start at the same distance and angle when comparing models. Turn a knob by dragging vertically or click its number, type a value and press Enter. Use **Bypass FX** to compare processing while keeping the mic and the existing room sound.

Low cut, tone and compression operate on each source with shared settings. Reverb adds a stereo tail with adjustable decay. Echo has time in milliseconds and feedback. Both returns start at zero. In either split mode, listen to the Room output for the returns. The new controls are available for host automation.

In 3D, drag the middle mouse button to orbit, hold Shift while dragging it to pan, and use Ctrl with the middle button or the wheel to zoom. Home resets the view when the editor has keyboard focus. Left and right buttons retain the playing gestures.

### Virtual studio

**Mics** gives each selected source two microphone paths. On paired engines the controls apply to both channels. A starts on Classic and B starts off. With Radiation enabled, Classic A uses an omnidirectional reference. For placement, select Omni, Cardioid, Supercardioid or Figure 8. The model controls the capsule color independently. Start with Cardioid at 24 cm and a 0° angle. Drag the polar plot horizontally for azimuth and vertically for elevation. Shift-drag changes the distance. These edits move the capsule in the 3D view. Orbiting the camera never changes the mix.

- Azimuth 0° faces the player. Positive angles move right. Elevation +90° is above the source. Angle rotates the capsule off axis. Face away reverses the aim. On the 2D plot the bright dot shows placement and amber indicates negative polarity. In the 3D overlay amber identifies A, teal identifies B and lavender indicates reversed polarity.
- Select a pickup pattern on B to enable the second mic. Try a close dynamic and a more distant ribbon. Mute either channel to hear the other. Flip B changes polarity. With two physical patterns, Align delays each earlier path to the corresponding later arrival. The pair feeds the existing source pan and bus.
- **Shape** controls attack and sustain, drive, a peaking EQ with adjustable frequency and Q, compression and a stereo-linked sample peak limiter. The limiter is off at 0 dB. A negative ceiling enables it. The input compressor is the same control as on Strip.
- **Space** selects Booth, Wood, Stone or Hall. Raise Early for the first wall reflections and IR mix for the later synthetic stereo response. Reverb adds a separate diffuse tail. Set Echo above zero, then choose Free for milliseconds or a tempo division. T means triplet and D means dotted. The clock follows host tempo when available, then the internal tempo or 120 BPM. Bypass FX leaves the microphones and original instrument ambience active.
- **Compare** switches between two editor memories for the current source and shared effects. Switch to B, edit, then click A to return. Copy overwrites the other memory. Level match uses a smoothed RMS estimate for each source before the room returns. It cannot match a muted mic or compensate for a deep polar null. Allow several hits to settle.
- Save and load three user slots separately for All, Mics, Inserts or Space. Saved presets are shared across Pulso editors on the same account. Only the current settings live in host automation. A/B scratch memories last until the editor closes. No operation changes a tuning, note map or execution profile.

With **Radiation** enabled, each capsule receives separate contributions from the parts of the instrument that produce sound. Distance and angle affect their arrival and tone. The drawing compresses long distances. Built-in rooms are synthetic. **Custom IR** uses a WAV you supply.

## Execution profiles

**Ctrl-click any piano key** to open its execution profile. In HTML, touch-and-hold or Ctrl+Enter also opens it. Select the drum, profile and layout, edit a draft, and use **Audition** before saving. Cancel and Escape discard changes.

**Save** updates the shared profile; **Copy for this key** creates an independent profile and changes only this assignment. The affected-key list includes every saved layout. **New layout** copies all resolved assignments before changing the selected key. Twelve initial recipes and four user profile slots are available, plus eight user layouts. Names accept 1–24 printable ASCII characters. Older authored profile slots remain reserved.

| Group | Physical inputs |
|---|---|
| Position | Surface, X/Y, independent variation, area shape and angle |
| Hand contact | MIDI or fixed velocity, velocity variation, palm contact, firmness, angle, finger spread, cup |
| Hand motion | Tangential speed/direction, follow-through, withdrawal and its delay |
| Grip and closing | Amount/variation, hand position/area, closing delay/time/curve, pressure-only action |
| Release | Enable, delay, time, remaining grip and curve |

Open tone, bass, slap and rebound are initial configurations of these inputs. They do not select separate synthesis algorithms. Pressure-only profiles change a ringing head without adding an impact. Repeated contact follows the moving hand's compliance, follow-through and withdrawal; there is no forced secondary-impulse control.

The position map and pressure graph update with the draft. Drag the point to place it, Shift-drag to change variation, or right-click to audition. **Edit on 3D instrument** lets you drag on the assigned drum, then return to the editor. The pressure graph starts from zero; an actual closing action starts from the current grip. Middle-drag orbits the instrument and Shift-middle-drag pans it.

Both VST and HTML use concentric variation knobs, editable readouts and Shift-drag on the inner knob. Ctrl-scroll changes a profile value; Ctrl-Shift-scroll changes its variation. Zero variation fixes the value. A 25% depth means ±25% of the full range, clipped to playable bounds. The rotated position area uses bounded rejection sampling on the selected surface.

### MIDI movement

The X/Y controller mode is saved with the instance and applies across layouts.

| Mode | X | Y |
|---|---|---|
| Switches (default) | CC102, negative if CC112 ≥ 64 | CC103, negative if CC113 ≥ 64 |
| Bipolar | CC102 − 64 | CC103 − 64 |
| Separate | CC102 − CC112 | CC103 − CC113 |

CC121 clears movement on that channel. Position is resolved as profile offset + controller movement + variation. Common then applies its enabled player behavior once. Turn off player scatter/humanization when comparing exact positions.

## Editing and playing

Click a number to type a value; Enter applies it and Escape cancels it. Ordinary instrument controls retain their CC assignment badges. Hand contact and release live exclusively in the per-key editor. Body, tuning, decay, microphone and effects controls stay outside it.

Start with Q for the conga, A for the tumba and X for two bars of marcha. Try W E R E W E Q Q as even eighth notes. Select a drum to change the visible computer-keyboard pair. Drag or scroll the piano to reach other MIDI notes. Studio provides the original twelve-key ordering as explicit execution recipes; Rock, Cha-cha, Salsa and Timba supply compact layouts.

Click the 3D head, rim or shell to audition that surface. The toolbar and **Edit execution profile** button remain available beside the piano. Kit Library saves instrument settings, key assignments, layouts and execution profiles together.

Cuero 2 changes the excitation model. Existing host IDs remain reserved and kits 1–5 can be read, but old renders will not sound identical. See [execution ownership and migration](docs/Execution.md).

## Install

Starting with **2.0.0**, each release has its own VST3 ID and filename. After a rescan, select **Cuero 2.0.0** or **Cuero Multi 2.0.0** in your DAW. Keep the previous pair during setup so projects can reopen the plug-ins they used. Choose removal only if you no longer need that pair. Older releases share the original IDs, so keep one unversioned pair for those projects. The standalone app updates in place.

See [all Cuero releases](https://github.com/lambdawalker/physical-modeling.pulso.congas/releases) for older versions and portable packages. The release includes `SHA256SUMS` for package verification.

Get a completed [Actions build](https://github.com/lambdawalker/physical-modeling.pulso.congas/actions/workflows/release.yml). The `cuero-packages` artifact holds Linux and Windows installers and the three portable standalone archives. The `cuero-macos-installer` artifact contains the Mac installer. The `listening-guide` artifact opens offline in a browser. GitHub requires sign-in to download workflow artifacts.

| System | Install | Standalone |
|---|---|---|
| Linux x86-64 | Use `sudo apt install ./Cuero-2.0.0-Linux-amd64.deb` on Debian or Ubuntu, or extract the VST3 ZIP to `~/.vst3`. Change the package path with `sudo dpkg-reconfigure cuero-congas`. | Run `cuero` or unpack the tarball and keep SDL2 beside the executable. |
| Windows x64 | Run the unsigned Setup executable. Choose a writable VST3 folder your host scans. | Run Cuero from the Start menu or extract the portable ZIP with its DLL. |
| macOS 11+ on Intel or Apple silicon | Open the DMG and run Install Cuero. The installer is ad hoc signed and unnotarized. | Run `~/Applications/Cuero.app` or unpack the universal app ZIP. |

Rescan the chosen VST3 folder. **Cuero** mixes stereo. In By instrument mode, **Cuero Multi** sends drums 1–7 to stereo pairs 1–7 and the wet room to pair 8. Enable extra buses in the DAW. Both editions share the same controls. Standalone MIDI uses ALSA, WinMM or Core MIDI. The standalone app requests stereo audio at 48 kHz.

## Note map

Conga, tumba and quinto start on MIDI **36**, **48** and **60**. The four additional drums start on **72**, **84**, **96** and **108**. A note's octave selects the drum regardless of MIDI channel. Host octave labels vary.

| Offset | Stroke | First row | Second row |
|---|---|---|---|
| 0 | Open tone | Q | A |
| 1 | Heel | W | S |
| 2 | Toe or fingertip | E | D |
| 3 | Closed slap | R | F |
| 4 | Bass | T | G |
| 5 | Muted tone | Y | H |
| 6 | Open slap | U | J |
| 7 | Touch | I | K |
| 8 | Rim | O | L |
| 9 | Choke | P | Z |
| 10 | Press bend | piano or MIDI | piano or MIDI |
| 11 | Rebound | piano or MIDI | piano or MIDI |

Notes **24–27** use channels 1–7 to address the drum directly. They trigger muted slap, shell tap, finger rub and fixed open in that order. The classic pad labels resolve to physical recipes. Choke closes the hand without an impact. Note-off lets it ring.

Notes **30–35** play Marcha, Son 2-3, Son 3-2, Bolero, Cha-cha and Guaguancó. These are two-bar playing studies. The [Steps editor](Screenshots/Steps.png) uses 32 sixteenth notes per drum. Click an empty cell to insert the selected stroke, right-click to erase, then change velocity or timing. A first edit copies the current factory pattern. **Groove** switches between internal tempo and the host transport. The six trigger notes always recall the original phrases. Use the loop to hear your edited pattern.

## Controllers and recall

CC1 takes over the active hand-pressure envelope over 5 ms. CC7 and CC10 control level and pan. CC64, channel pressure and key pressure provide additional live damping. CC106/107 move the independent resting-hand point. CC120 stops all sound; CC123 closes sounding heads. Custom mappings take priority over factory mappings.

Legacy contact CCs and parameter IDs remain reserved for recall. New contact edits belong to execution profiles; the old gesture, snap, rebound, slap-delay and duplicated pressure/release controls are hidden in both editors and search. The Common auxiliary damper is a separate stationary contact, with its own position and pressure.

Library stores eight numbered kits under `~/.cuero` or the Windows user profile. Version 6 kits include the new execution bank. **Drag or save MIDI** exports the two-bar groove with swing and authored microtiming. Preserve MIDI channels on playback.

## Build and verify

Install [uv](https://docs.astral.sh/uv/getting-started/installation/) for the Python tools. Run scripts with `uv run`. The first run can download the interpreter and dependencies declared in each script.

Clone with `git clone --recursive` or initialize an existing checkout with `git submodule update --init --recursive`. The Linux plug-in needs a C++20 compiler, GNU Make, pkg-config, Cairo, X11/XCB, Xext, Xrandr, OpenGL and EGL development files. The Linux graphics build targets SSE4.2. The [workflow](.github/workflows/release.yml) lists the Ubuntu packages, compiler and pinned cross-build dependencies.

```sh
make -C Source -j2 vst3
make -C Source -j2 MULTI=1 vst3
scripts/test.sh
uv run scripts/check-vst3.py bin
uv run Source/tools/demo.py
```

The two bundles appear under `bin/`. Run `uv run Source/tests/host.py bin/Cuero-2.0.0.vst3` with Pedalboard, mido and NumPy to check the hosted instrument. The C++ tests cover all profiles, stroke selection, control changes, output buses, timing, rates, kit recall and interaction geometry. [Measurement instructions](docs/Model.md) describe the optional analysis tools.

For portable builds on Linux, install the workflow toolchain and `uv`, set `DEPS` to a new temporary directory, run `Source/standalone/setup.sh` once, then `scripts/build.sh` and `packaging/linux-windows.sh`. The native macOS job combines the two architectures and checks both VST3s and the installer. Pushing to main builds artifacts. A matching version tag is required for publishing release assets. Run `scripts/site.sh` for the static listening guide and a self-contained `Downloads/Cuero-Listening-Guide.html` that works offline. The Pages workflow is a manual deployment.

Built with [DPF](https://github.com/DISTRHO/DPF), [bgfx](https://github.com/bkaradzic/bgfx) and SDL2. The Linux VST3 uses an off-screen bgfx view. Standalone apps and the portable plug-in editors draw the same 3D geometry in software. Audio runs independently. See [LICENSE](LICENSE) and the third-party notices in the packages.

## Shared Pulso dependencies

After cloning or pulling, run `git submodule update --init --recursive` from this repository. The product pins [Common](https://github.com/lambdawalker/physical-modeling.pulso.common) for DSP, MIDI, editor and build code and [Art](https://github.com/lambdawalker/physical-modeling.pulso.art) for procedural 3D models. Both are build-time dependencies under `Source/vendor/pulso/`. No separate library installation is needed to play the instrument.

## Modeling and capture

Open **Model + I/O** beside **Mic + FX** in Cuero 2.0.0. Start with the factory map. To compare one control, keep velocity fixed and turn off Player humanization and variation.

- **Separate touch and aim.** Open a key profile, use a low palm share near the outer head, and compare closing and release with the position fixed.
- **Move the resting hand.** In Bodies, select Part 1, play MIDI 36 and raise Pressure. Drag the damper toward the rim. The strike point on the key stays in place.
- **Play two hands.** In Player enable Two hands and Alternate. Compare left and right touch on repeated eighths. Set both strengths equal to isolate the effect of touch.

**Two hands** enables separate strength, scatter and touch. **Alternate** changes hand choice during quick repetitions. A key's execution profile supplies physical hand inputs. Turning off **Persistence** restarts the struck resonators on the next hit.

**Inspect** shows the spectrum and a slow-motion illustration of a mode. Switch on **Pickup 3D** under Outputs to see how each microphone faces the source. For a measured room, choose **Import WAV** in the plug-in or drop a WAV on the standalone window. Enable **Custom IR** and raise **IR mix**.

### Cuero Multi routing

Open **Outputs**, leave **Independent outs** on and click the route name. Each number below is a stereo pair in your DAW.

| Route | What to connect |
| --- | --- |
| One mix | Pair 1 carries the complete mix by default. The standard VST3 and standalone always use stereo. |
| By instrument | Drums 1–7 use pairs 1–7. Room uses pair 8. |
| By mic | A stays on the original part pairs. B uses pairs 9–15 in the same order. Room stays on 8. |

Select **Live stage** on the current strip to activate B. If the host shows fewer than 15 pairs, rescan Multi and enable the additional returns. To restore the older split layout, select **By instrument**.

[Physical model](docs/Model.md) · [Controls and IR formats](https://github.com/lambdawalker/physical-modeling.pulso.common/blob/7bb6dfc3fc4a58f2b270fddba331977dd913f105/docs/Modeling.md) · [Compare takes in Escenario](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/escenario.md#compare-and-listen)

## CLAP and browser builds

The shared build produces stereo and Multi CLAP alongside VST3 (`make -C Source clap-versioned` and `make -C Source MULTI=1 clap-versioned`). Installers include CLAP in the platform standard location; separate CLAP ZIPs are also produced.

For the browser build, activate Emscripten 4.0.22 and run `scripts/web.sh --sdk /path/to/webaudiomodules-sdk`. Serve `dist/web/Cuero` over HTTPS or localhost, then open `index.html`. Compatible WAM 2 hosts load `index.js`. Choose Native UI for the full portable editor, or HTML + WebGL (preview) for responsive concentric HTML knobs (amber value / teal variation) and GPU-rendered Art models. Both views use the same AudioWorklet and retain sound settings when switching. Direct links accept `?view=native` and `?view=html`. Hardware MIDI, WAV import and shared JSON presets are available; native profile pickers, pattern editing and browser-local kits remain in Native UI. The earlier plain HTML editor remains at `wam.html`; WAM hosts still use its accessible controls. See [web build details](https://github.com/lambdawalker/physical-modeling.pulso.common/blob/7bb6dfc3fc4a58f2b270fddba331977dd913f105/docs/Web.md).

After the Pages workflow deploys this revision, [play Cuero in your browser](https://lambdawalker.github.io/physical-modeling.pulso.congas/play/).

The HTML editor follows the native concentric-knob and piano design, with separate CC assignments and a visible Web MIDI input selector. Hover the piano or 3D scene to use computer-keyboard shortcuts. In both the VST and web editors, hold Shift when starting a drag on the inner knob to adjust its outer variation ring.
