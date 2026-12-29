# Cuero

[HTML benchmark](benchmark/index.html) · [Sound measurements](benchmark/README.md) · [MIDI and profile mapping](benchmark/cases.json) · [Contact comparison](Demos/Contact-AB.wav)

**Download Cuero** · [Windows x64 (.exe)](https://lambdawalker.github.io/physical-modeling.pulso/download/Cuero/windows/) · [macOS universal (.dmg)](https://lambdawalker.github.io/physical-modeling.pulso/download/Cuero/macos/) · [Debian / Ubuntu amd64 (.deb)](https://lambdawalker.github.io/physical-modeling.pulso/download/Cuero/linux/)

**[▶ Play Cuero in your browser](https://lambdawalker.github.io/physical-modeling.pulso.congas/play/)** · [Download desktop plug-ins](https://github.com/lambdawalker/physical-modeling.pulso.congas/releases/latest)

[Open the Cuero guide](https://lambdawalker.github.io/physical-modeling.pulso.congas/) · [All Pulso instruments](https://lambdawalker.github.io/physical-modeling.pulso/)

Cuero models three sets of Tumba, Conga and Quinto drums for VST3, CLAP, standalone and browser playback. Each drum has six mapped strokes, independent tuning and its own microphone placement.

Choose **Library → Conga set** to switch between the three tunings. In the desktop editor, click the set name at the top to advance or right-click to go back. Set 1 is the default. Play **Q, A, Z** for the three open tones. Set 2 has the highest pitches. Set 3 pairs a longer-ringing Tumba with a Quinto close in pitch to Set 1. Switching sets keeps the key map and your edits. The next strike uses the new set.

[Hear eight bars](Demos/Cuero.wav) · [Download the MIDI](Demos/Cuero.mid) · [Player guide](Source/standalone/PLAY.txt) · [Model and measurements](docs/Model.md) · [Calibration results](docs/Improvements.md) · [Roadmap](docs/Roadmap.md)

![Cuero's instrument viewport (earlier interface)](Screenshots/Viewport.png)

[Model + I/O and output pairs](#modeling-and-capture) · [Pulso feature guide](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/roadmap.md)

## Microphones, effects and 3D navigation

Open **Mic + FX** in the upper left of the viewport. The microphone follows the selected slot and shares its controls with the mixer.

- **Dynamic** emphasizes the impact and body of a hit.
- **Condenser** brings out the first edge and high-frequency detail.
- **Ribbon** rounds the attack and adds warmth at close range.

Start at the same distance and angle when comparing models. Turn a knob by dragging vertically or click its number, type a value and press Enter. Use **Environment → Ambience** for early stereo reflections (0–100%, default 0%). **Bypass FX** also silences Ambience. Older sessions may recall the previous Room return value.

Low cut, tone and compression operate on each source with shared settings. Reverb adds a stereo tail with adjustable decay. Echo has time in milliseconds and feedback. Both returns start at zero. In either split mode, listen to the Room output for the returns. The new controls are available for host automation.

In 3D, drag the middle mouse button to orbit, hold Shift while dragging it to pan, and use Ctrl with the middle button or the wheel to zoom. Home resets the view when the editor has keyboard focus. Left and right buttons retain the playing gestures.

### Virtual studio

**Mics** gives each selected source two microphone paths. On paired engines the controls apply to both channels. A starts on Classic and B starts off. With Radiation enabled, Classic A uses an omnidirectional reference. For placement, select Omni, Cardioid, Supercardioid or Figure 8. The model controls the capsule color independently. Start with Cardioid at 24 cm and a 0° angle. Drag the polar plot horizontally for azimuth and vertically for elevation. Shift-drag changes the distance. These edits move the capsule in the 3D view. Orbiting the camera never changes the mix.

- Azimuth 0° faces the player. Positive angles move right. Elevation +90° is above the source. Angle rotates the capsule off axis. Face away reverses the aim. On the 2D plot the bright dot shows placement and amber indicates negative polarity. In the 3D overlay amber identifies A, teal identifies B and lavender indicates reversed polarity.
- Select a pickup pattern on B to enable the second mic. Try a close dynamic and a more distant ribbon. Mute either channel to hear the other. Flip B changes polarity. With two physical patterns, Align delays each earlier path to the corresponding later arrival. The pair feeds the existing source pan and bus.
- **Shape** controls attack and sustain, drive, a peaking EQ with adjustable frequency and Q, compression and a stereo-linked sample peak limiter. The limiter is off at 0 dB. A negative ceiling enables it. The input compressor is the same control as on Strip.
- **Space** selects Booth, Wood, Stone or Hall. Raise Early for the first wall reflections and IR mix for the later synthetic stereo response. Reverb adds a separate diffuse tail. Set Echo above zero, then choose Free for milliseconds or a tempo division. T means triplet and D means dotted. The clock follows host tempo when available, then the internal tempo or 120 BPM. Bypass FX keeps the microphones active.
- **Compare** switches between two editor memories for the current source and shared effects. Switch to B, edit, then click A to return. Copy overwrites the other memory. Level match uses a smoothed RMS estimate for each source before the room returns. It cannot match a muted mic or compensate for a deep polar null. Allow several hits to settle.
- Save and load three user slots separately for All, Mics, Inserts or Space. Saved presets are shared across Pulso editors on the same account. Only the current settings live in host automation. A/B scratch memories last until the editor closes. No operation changes a tuning, note map or execution profile.

With **Radiation** enabled, each capsule receives separate contributions from the parts of the instrument that produce sound. Distance and angle affect their arrival and tone. The drawing compresses long distances. Built-in rooms are synthetic. **Custom IR** uses a WAV you supply.

## Execution profiles

**Ctrl-click any piano key** to open its execution profile. In HTML, touch-and-hold or Ctrl+Enter also opens it. Select the drum, profile and layout, edit a draft, and press **Space** or click **Audition** to hear the unsaved hit. Space still types a space when editing a name. Cancel and Escape discard changes.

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

A teal outline follows the pointer. The panel receiving a keystroke flashes amber. Move over the controls and type to search. Move to the piano or 3D scene to play. If you clicked the search field, click outside it to return to playing.

Click a number to type a value; Enter applies it and Escape cancels it. Ordinary instrument controls retain their CC assignment badges. Hand contact and release live exclusively in the per-key editor. Body, tuning, decay, microphone and effects controls stay outside it.

Use Q W E R T Y for the six Tumba strokes. Try Q R T R W E Q Q as even eighth notes. Use A S D F G H for Conga and Z X C V B N for Quinto. Use the Steps panel for pattern playback.

Hover the 2D map to preview a grey strike point. Press **Space** to play there. Move off the playable surface but stay inside its panel to play the pulsing amber circle instead. Each press gives one hit. Piano notes and computer keys over the 3D scene move the circle to the actual hit point, including any position variation. This leaves saved execution profiles unchanged.

Click the 3D head, rim or shell to audition that surface. The toolbar and **Edit execution profile** button remain available beside the piano. Kit Library saves instrument settings, key assignments, layouts and execution profiles together.

Cuero 2 changes the excitation model. Existing host IDs remain reserved and kits 1–7 can be read, but old renders will not sound identical. See [execution ownership and migration](docs/Execution.md).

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

The default layout follows the same three source octaves for all sets. Each row plays C, C♯, D, D♯, E and F. Host octave labels vary, so use the MIDI note numbers.

| Instrument | MIDI | Computer keys | Open tone |
|---|---|---|---|
| Tumba (Low) | 48–53 | Q W E R T Y | 220 Hz |
| Conga (Mid) | 60–65 | A S D F G H | 265 Hz |
| Quinto (High) | 72–77 | Z X C V B N | 364 Hz |

The six strokes in order are open tone, bright attack, low hit, dry knock, muted tone and bright short hit. All other notes are inactive. Use the execution editor to configure any of the 18 keys and the Steps panel to audition patterns. **Groove** switches playback between the internal tempo and the host transport.

Try **T, G and B** for muted Tumba, Conga and Quinto (MIDI 52, 64 and 76). Listen for a short pitched body behind the attack, especially on the Set 3 Tumba. The updated open and muted tones can change the balance of saved mixes. Check each drum’s Level before changing the grip envelope.

[Compare the open and muted strokes](Demos/Head-AB.wav) · [Listening order](docs/Improvements.md) · [Read the measurements](benchmark/README.md)

## Controllers and recall

CC1 takes over the active hand-pressure envelope over 5 ms. CC7 and CC10 control level and pan. CC64, channel pressure and key pressure provide additional live damping. CC106/107 move the independent resting-hand point. CC120 stops all sound; CC123 closes sounding heads. Custom mappings take priority over factory mappings.

Legacy contact CCs and parameter IDs remain reserved for recall. New contact edits belong to execution profiles; the old gesture, snap, rebound, slap-delay and duplicated pressure/release controls are hidden in both editors and search. The Common auxiliary damper is a separate stationary contact, with its own position and pressure.

Slots follow the Tumba, Conga, Quinto order, repeating for extra drums. Earlier kits retain their drum count and playing settings. Older multi-drum kits use the new slot order. Sympathetic resonance starts at zero for isolated strikes. [Model and measurements](docs/Model.md) describe the calibration.

Library stores eight numbered kits under `~/.cuero` or the Windows user profile. Version 8 kits save the conga set, stroke assignments and execution profiles. Earlier kits open on Set 1. In a DAW, automate **Conga set** between strokes. **Drag or save MIDI** exports the two-bar groove with swing and authored microtiming. Preserve MIDI channels on playback.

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
- **Move the resting hand.** In Bodies, select Part 1, play MIDI 48 and raise Pressure. Drag the damper toward the rim. The strike point on the key stays in place.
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
