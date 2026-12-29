# plumbicon

> **AI-assisted project.** This codebase was created with [Claude](https://claude.com/claude-code)
> (Anthropic), directed and reviewed by a human author. The model only runs on
> the GPU and has no C++ mirror, so `pbtest` drives the real plugin class
> headlessly and holds what comes back to closed forms: the discharge recursion,
> a tail of `v × fields` pixels, over-exposures compared bit for bit, and the
> burn accumulator against both its poles over 700 fields. Each check runs at
> two rasters and fails if they disagree, and every tolerance comes from the
> arithmetic or the GLSL specification rather than from whatever this GPU printed
> first. On macOS it's been loaded into Arena 7.29 to check its presets, on a
> still picture: **tails and burn on moving video haven't been watched in
> Resolume yet**, only in the harness. The numbers, and how it got on in Arena
> on Windows, are under [Status](#status).

A camera tube, as an FFGL effect for [Resolume](https://resolume.com) Arena and
Avenue. Inside it there's a **photoconductive target that stores charge** and an
electron beam that reads it by discharging it, and the smear, the comet tails
and the burn-in all come out of that, with no filter adding them on top.

![A test card through the plugin: a bright disc dragging a comet tail, a blocked-up white plate with a burn shadow around it, and a blown highlight on the ramp](docs/hero.png)

<sub>The repo's test card through the plugin at its defaults. The tail behind
the disc, the blue trailing edge on the bar, the white plate with no detail in
it and the faint rectangle etched around it all come from one store of charge,
seen from four angles. Rendered by `pbtest`, the offline harness, rather than
captured from Resolume.</sub>

<!-- downloads:start -->

## Download

**[v0.1.1](https://github.com/stoatworks-labs/plumbicon/releases/tag/v0.1.1)** — prebuilt for macOS and Windows. Pick your platform:

<details>
<summary><b>macOS</b> — Universal (Apple Silicon + Intel)</summary>

| Build | Download | Size |
| --- | --- | --- |
| Universal (Apple Silicon + Intel) · .dmg disk image | [`plumbicon-0.1.1-macos-universal.dmg`](https://github.com/stoatworks-labs/plumbicon/releases/download/v0.1.1/plumbicon-0.1.1-macos-universal.dmg) | 269 KB |
| Universal (Apple Silicon + Intel) · .zip archive | [`plumbicon-macos-universal.zip`](https://github.com/stoatworks-labs/plumbicon/releases/latest/download/plumbicon-macos-universal.zip) | 223 KB |

</details>

<details>
<summary><b>Windows</b> — x64</summary>

| Build | Download | Size |
| --- | --- | --- |
| x64 · .exe installer | [`plumbicon-0.1.1-windows-x86_64-setup.exe`](https://github.com/stoatworks-labs/plumbicon/releases/download/v0.1.1/plumbicon-0.1.1-windows-x86_64-setup.exe) | 267 KB |
| x64 · .zip archive | [`plumbicon-windows-x86_64.zip`](https://github.com/stoatworks-labs/plumbicon/releases/latest/download/plumbicon-windows-x86_64.zip) | 141 KB |

</details>

All builds, checksums and release notes: [github.com/stoatworks-labs/plumbicon/releases](https://github.com/stoatworks-labs/plumbicon/releases).

macOS builds are signed and notarised and open normally. The Windows builds are unsigned, so SmartScreen warns once.

<!-- downloads:end -->

## This is the camera, not the screen

Nothing here models a display. There's no phosphor, no ghosting, no vertical
hold, no dot crawl, no shadow mask, no scanline and no tracking error. Those
all belong to [old-cathode](https://github.com/stoatworks-labs/old-cathode),
which is a sibling rather than a competitor: put **plumbicon** on the layer and
**old-cathode** after it and you've got the whole chain, camera then monitor.

It's an easy one to mix up, so: if you want the picture to look like it's *on*
an old television, that's the other plugin. This one is what the picture looked
like on its way *into* one.

## The one idea

A camera tube's target stores charge. Light charges it, the beam reads it by
taking the charge away, and **the beam can only take so much per pass.** That's
one sentence, one function, about fifteen lines of GLSL. Everything the tube is
famous for is what's left over:

- **Lag.** A highlight that charged the target harder than the beam can
  discharge is still there on the next field, so it gets read out again.
- **A comet tail.** That residue sits at *every point the highlight has passed
  over*, and a moving highlight has passed over a line of them. **Nothing draws
  a tail.**
- **Blocked highlights.** The target saturates. Past that, more light isn't
  more charge, so the detail inside a highlight is never stored and can't be
  read back.
- **Burn-in.** A second, far slower accumulator biases the local sensitivity
  down where the target has been bright, and recovers on a slower pole than it
  rose on, because a tube etches faster than it recovers.

Three more things fall out that I wasn't aiming for. **A smear changes colour**,
because the store is per channel: a bluish highlight lags in blue and not in
red. **Two Fields doubles the tail**, because the beam visits a line every
other field, so it holds its residue twice as long. And **Two Fields twitters
on motion, and only on motion**: a moving edge is caught at two different
positions on alternate lines, because those lines were last read one field
apart, while a static area has no line structure at all. Nothing in the code
has an opinion about lines except the parity test.

The rule I've stuck to is that if an artefact needs a term of its own to
appear, the mechanism has been lost somewhere. There's only **one** bolted-on
term in this plugin, the Image Orthicon's black halo, which is a different
physical mechanism entirely, and it's flagged as such everywhere it appears,
including in [AGENTS.md](AGENTS.md).

![The same card as an Image Orthicon: a heavy comet tail with a dark ring around every highlight](docs/orthicon.png)

<sub>`Type = Image Orthicon`. The dark ring around the disc, the plate and the
bar is the halo, and it's the one thing here that's drawn rather than
derived. An Image Orthicon's halo is a redistribution of secondary electrons
knocked off the target, and nothing in a charge store can produce it.</sub>

## Be honest about the input

**A real comet tail comes from something a hundred times brighter than peak
white**: a lamp in shot, a sun glint, a welding arc. A clip has no such thing.
Everything above white was thrown away before this plugin ever saw it.

So `Sensitivity` is the exposure control that pushes the clip's own highlights
past the point where the beam can keep up, and that costs some headroom in the
midtones. No setting gives a comet tail on a correctly exposed 8-bit picture,
because there's nothing in one for the tail to come from. That's why the
defaults are a slightly over-exposed plumbicon.

Two numbers are worth knowing, because between them they're the whole
instrument:

- **`Target Capacity ÷ Beam Current` is the length of the tail**, in fields.
- **`Beam Current ÷ Sensitivity` is the light level at which the target starts
  blocking up.**

They're independent, which is why both controls exist.

[![Plumbicon — a tube camera as an effect, for Resolume](docs/video-thumb.png)](https://www.youtube.com/watch?v=HQ-j39oUCgE)

*[Watch it](https://www.youtube.com/watch?v=HQ-j39oUCgE) (49 seconds):
highlights lingering as the beam current comes down, comet tails that nothing
draws, the four tube types, Two Fields doubling the lag, highlights blocking
up past the target's capacity, and a burn-in left behind when the camera looks
away. It's all the plugin's own output. An FFGL plugin doesn't have a window to
film, so the footage comes from this repo's offline harness (`pbtest --pipe`,
driven by a cue sheet) rather than off a screen, and the clips are Resolume's
bundled demo media.*

## Controls

| Group | |
| --- | --- |
| **Tube** | Type, Sensitivity, Target Capacity, Beam Current, Transfer Gamma, Dark Current. |
| **Lag** | Lag Amount, Recovery, Field Mode (Frame / Two Fields). |
| **Burn** | Burn Rate, Burn Recovery, Burn Depth. |
| **Optics** | Halation, Halation Radius, Bloom Threshold, Halo. |
| **Output** | Monochrome, Noise, Mix. |

**`Type` pins eight of them.** Plumbicon, Vidicon, Saticon and Image Orthicon
are the same model with different constants, and while one is selected the
Transfer Gamma, Dark Current, Target Capacity, Lag Amount, Burn and Halo
sliders are **inert**: they show a value and don't change the picture. Set
`Type = Custom` to drive them yourself; Custom starts from the Plumbicon row,
so switching to it changes nothing until you move a slider. Sensitivity and
Beam Current are always live, because those are how a camera gets lined up on
the day rather than what the tube is made of.

**Time is measured in fields, and a field is one frame of the composition.**
Lag is a field figure in every tube data sheet (a 50 Hz and a 60 Hz tube with
the same third-field lag behave identically per field), so the model counts
fields and never reads a clock. The upshot is that the look depends on your
composition's frame rate. So does a real camera's. Resolume draws each frame
two or three times, for the preview, the output and the thumbnails; the
plugin runs a field on the first draw and shows the same field again on the
others, so tails and burn are the length they say in Resolume too. Up to
v0.1.0 every draw ran a field, and tails there came out two to three times
too short.

**A Transfer Gamma below 1.0 lifts the picture.** A vidicon's really is about
0.65, and a real chain hands that signal to a display that re-applies about
2.2. This plugin is the camera, and it doesn't correct for a display it doesn't
model. That's what the Vidicon type looks like on its own, and it's why
old-cathode exists.

**Transparency is kept.** Dark current and noise are scaled to the clip's
coverage, so a transparent area nothing bright has crossed stays transparent,
and a tail or halation that crosses a transparent area carries its own coverage instead of
glowing through. Opaque clips render exactly as they did in v0.1.0.

## Presets in Resolume's own menu

Plumbicon puts six presets in **Resolume's own preset menu** for the effect,
the dropdown at the top of its panel:

- **Studio Plumbicon**: a clean colour studio camera.
- **Stage Lights**: an over-exposed 1980s concert look, with comet tails on the
  lights.
- **Saticon News**: a 1980s news camera, slightly lifted, with tails up to
  about five fields.
- **Vidicon Smear**: milky and smeary, with tails of about nine fields and
  heavy burn.
- **Orthicon 1950s**: black and white, with the image orthicon's dark halo
  round bright edges.
- **Burnt-in CCTV**: grey, noisy and interlaced. It burns in over about five
  seconds and takes about two minutes to clear.

There's nothing to install. The first time Arena or Avenue loads the plugin, it
writes them into

```
~/Documents/Resolume Arena/Presets/Video Effects/SW Plumbicon/
```

before Resolume reads that folder, so they're there on the first launch. They
are ordinary Resolume presets. Plumbicon only replaces a file it wrote and you
haven't changed since: edit one and yours stays, delete one and it stays
deleted (delete the whole `SW Plumbicon` folder to have them all back). Set the
environment variable `STOATWORKS_ARENA_PRESETS=off` to stop it writing anything.

The presets leave Mix and Arena's own Opacity alone. The five that pick a
tube also set the eight controls their Type pins to that tube's own values, so
switching to Custom afterwards changes nothing. Burn-in lasts across a change
of preset: only a change of size clears it.

## Status

**v0.1.1, and still early days** (v0.1.0 was built 2026-09-22 and released
2026-09-23). Verified by measurement on an M4 Max, macOS 26.4. On macOS,
v0.1.1 was loaded into Resolume Arena 7.29 from a local build and driven
through Arena's REST API: all six presets are listed and recall exactly, and
`tools/verify.sh` passes. The presets were drawn there on a still test card,
so tails and burn on moving video in Resolume haven't been watched; the
harness checks those. On Windows, In Resolume Arena 7.27.1 on software rendering, v0.1.1 loads, draws and stays up, all 6 presets are listed and recall exactly, and every control the gate probes changes the picture except Recovery, which reads dead there (Burn Recovery is skipped for the same reason). That's the gate's blind spot, as at v0.1.0: it shows the plugin one still picture, and lag only leaves something for Recovery to act on when the picture moves; `tools/sweep.py` proves it live over 40 fields. For v0.1.0: a CI build of the v0.1.0 source went through the fleet's Arena gate on 2026-09-23 (Resolume Arena 7.27.1 on win-lab, Mesa llvmpipe, no GPU). It loads from Extra Effects, registers as `SW Plumbicon` / `PB01` / effect, all 25 host parameters (Arena's Opacity plus these 24) match the declaration in name, order, type, range and default, it renders, and Arena's log stays clean. 18 of the 20 controls the gate probes measurably moved the picture. **Recovery and Burn Rate read as dead**, because the gate holds a still picture for about a second after each change and those two only act on motion and over many fields; the harness sweep proves both live over 40 and 90 fields. That's a blind spot in the gate rather than a fault in the plugin. It says nothing about speed or a real GPU.

User guide: [docs/USER-GUIDE.md](docs/USER-GUIDE.md), also at
https://stoatworks-labs.com/software/plumbicon/guide/

| Check | Result |
| --- | --- |
| Discharge recursion | a saturated highlight switched off reads **1.000, 1.000, 1.000, 1.000, 0.277, 0.000** over six fields against a predicted 1.000 ×4, 0.2769813, 0.000 — four fields flat, one partial, then **exactly** zero. Linear, not exponential, and it stops dead |
| Two Fields | the tail runs **12 fields against 6**, and adjacent rows follow the alternating recursion to 2.6e-7 |
| Comet tail | a 64 px highlight at 4 px/field leaves **16 px** against 16 predicted, at 320×64 and 1280×128 |
| Target saturation | patches at **10×** and **100×** capacity both read `0.115470044` — the same bits — and that is `capacity × gain` exactly |
| Burn | tracks the closed form to **2e-7** over 400 fields of rise at six sample points, and to 2e-7 after 300 fields of recovery |
| Pass-through | a beam above capacity is the identity to **5.96e-8**, against an 8e-6 tolerance derived from the GLSL spec's accuracy for `pow`. Alpha is bitwise |
| Repeat draws | drawn twice and three times, as Resolume draws it, **0 of 90 instants** differ from drawn once, bitwise, on four settings; lag, comet and burn pass again with every instant drawn three times |
| Transparency | a tail over a transparent area has full coverage; a transparent area never lit stays **exactly (0,0,0,0)** with noise and dark current on; an alpha ramp keeps its colour through the transfer gamma to about 1e-7 |
| Field Mode | switching to Two Fields and back keeps 400 fields of burn, to 2.5e-7 of the closed form |
| Host GL state | the host's state comes back after every kind of frame, and a host that leaves blending on gets the same picture, bitwise |
| Constructor | about **15 µs** for the slowest of twenty, with no shell and no log folder made there |
| No dead controls | all **19** swept parameters measurably change the picture |
| Shaders | all **6** compile through `glslc`, including the four assembled at run time that exist in no file |
| In an FFGL host | `oxbow` instantiates it and renders **120 frames, gl error 0x0, PASS** — `SW Plumbicon` / `PB01` / `effect`, 24 parameters in six groups (23 before the About block gained its User guide entry; re-run 2026-09-23) |
| macOS binary | universal (`x86_64 arm64`), exports `plugMain`, the plist is right, and it ad-hoc signs |
| Render cost | 0.60–0.64 ms/frame at 720p, 1.20–1.30 at 1080p, 4.50–4.63 at 4K |

**The memory is the headline, not the time.** The target is two picture-sized
**RGBA32F** buffers: 28 MB at 720p, 63 MB at 1080p, and **253 MB at 4K**.
`Field Mode = Two Fields` doubles it. 32F isn't me being cautious: the burn
accumulator moves by 1e-5 of its range per field, an order of magnitude below a
half float's epsilon at 1.0, so in 16F it would never start at all. Stack this
on four 4K layers and you'll notice.

**Not done:** tails and burn on moving video in Resolume (the presets were
drawn there on a still picture); the universal build has never run on an Intel
Mac; no OpenFX port. The
Windows x64 DLL is compiled with MSVC by `release.yml` on GitHub. The
tube-type constants are judged rather than taken off a data sheet, the burn
time constants are faster than a real tube's so the effect can be shown in a
take, and the halation is two Gaussians rather than a measured point-spread
function. `Field Mode` models the scan cadence, not an interlaced signal: the
output is progressive, and interlace *on a display* is left to old-cathode on
purpose. CI (`ci.yml`, on GitHub's macOS runner) builds the plugin, compiles
every shader and runs the five physics checks on a GPU-less runner's software
renderer (the first run there caught a tolerance this Mac's GPU had hidden);
a second job runs all ten checks on Linux through Mesa's llvmpipe;
`tools/verify.sh` on a machine with a GPU is the full gate, with all ten checks,
the three-draw pass and the presets. See
[AGENTS.md](AGENTS.md) for the full list of what's assumed rather than
measured, for the traps, and for a line-by-line account of where every
tolerance in the harness comes from.

**Browser demo:** [plumbicon-demo.stoatworks-labs.com](https://plumbicon-demo.stoatworks-labs.com)
runs the plugin's own shaders (`targetField()` in all four passes that use it,
assembled in the plugin's order) ported to WebGL2, and
`demo/tools/check_shaders.py` holds that GLSL and its assembly
character-for-character against `source/Shaders.cpp` (`tools/verify.sh` runs it).
The control conversions, the tube table and the frame sequence beside them are a
hand translation that nothing checks but a reader. A field there is one frame of
the page, so tails are as long in seconds as your display's refresh rate makes
them. It needs `EXT_color_buffer_float` for the RGBA32F target and won't start
without it.

## Build

Needs CMake 3.15+, a C++17 compiler, and the FFGL SDK submodule.

```bash
git clone --recursive https://github.com/stoatworks-labs/plumbicon
cd plumbicon
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build    # → ~/Documents/Resolume Arena/Extra Effects
```

macOS builds universal (arm64 + x86_64) by default. Add
`-DCMAKE_OSX_ARCHITECTURES=arm64` for a faster development build.

## Building and testing

The offline harness drives the real plugin class in a headless GL context.
Every check needs a GPU, because the model is a fragment shader.

    ./build/pbtest --out /tmp/frame.png     the test card, through the tube
    ./build/pbtest --lag                    a highlight switched off
    ./build/pbtest --comet                  the tail behind a moving one
    ./build/pbtest --capacity               the target saturates
    ./build/pbtest --burn                   both poles of the accumulator
    ./build/pbtest --passthrough            a beam above capacity is the identity
    ./build/pbtest --repeats                an instant drawn three times is the same picture
    ./build/pbtest --construct              the constructor takes microseconds
    ./build/pbtest --glstate                the host's GL state comes back
    ./build/pbtest --alpha                  tails over transparency carry coverage
    ./build/pbtest --fieldmode              Field Mode keeps the target
    ./build/pbtest --lag --repeat 3         any check, each instant drawn three times
    ./build/pbtest --bench                  720p, 1080p and 4K
    python3 tools/sweep.py                  no control is silently dead
    tools/verify.sh                         all of it, plus a real host load

### On Linux

The harness also builds and runs on Linux, headless, through EGL. The plugin
itself is not supported there: Resolume has no Linux build.

Use CMake 3.15+, a C++17 compiler, zlib, GLEW 2.2, GLVND and an EGL driver
with device enumeration, platform device, pbuffers and desktop GL 4.1 core.
On Ubuntu the development packages are `libegl-dev`, `libopengl-dev`,
`libglew-dev` and `zlib1g-dev`. For software CI include `libegl-mesa0` and
`libgl1-mesa-dri`. The pinned FFGL SDK builds locally. No Resolume installation,
window system, monitor or virtual display is needed.

```sh
git submodule update --init --recursive
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target pbtest --parallel
unset DISPLAY WAYLAND_DISPLAY
build/pbtest --require-hardware --lag
bash tools/verify-linux.sh
```

Linux tries hardware first and reports vendor, renderer and version on stderr.
Add `--require-hardware` to rendering commands to reject software or devices
without recognized DRM or CUDA identification. On multi-vendor GLVND
systems `LIBGL_ALWAYS_SOFTWARE=1` affects Mesa only. Select the Mesa vendor
JSON via `__EGL_VENDOR_LIBRARY_FILENAMES` as well to isolate llvmpipe.
`--list` and `--card` need no GL context. `--pipe` uses the same RGBA8 format as
on macOS. Logs use `PLUMBICON_LOG_DIR` or XDG state under the home directory.

## Licence

MIT — see [LICENSE](LICENSE).

<!-- attributions:start -->
This project is built on other people's work — see [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
<!-- attributions:end -->
