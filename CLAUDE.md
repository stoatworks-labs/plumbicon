# plumbicon

A camera tube as an FFGL **effect** (`PB01`) for Resolume Arena/Avenue: a
photoconductive target that stores charge, and an electron beam that reads it
by discharging it. Lag, comet tails, blocked highlights and burn-in all fall
out of that one store. C++17 + GLSL 4.10, CMake MODULE → universal `.bundle`
(macOS) + Windows `.dll`. MIT. Public at github.com/stoatworks-labs/plumbicon,
released at v0.1.0 on 2026-09-23; the source is 0.1.1 (one field per host
instant, alpha, the host's GL state handed back, six presets in Resolume's own
menu). 24 parameters (19 controls + a five-entry About block). User guide:
`docs/USER-GUIDE.md` (the only copy anyone edits), rendered to
`docs/USER-GUIDE.pdf` and https://stoatworks-labs.com/software/plumbicon/guide/
by the website's `build_guides.py`.

**This is the camera, not the screen.** Nothing here models a display. Phosphor
persistence, ghosting, vertical hold, dot crawl and the shadow mask are
`old-cathode`'s, which is a sibling rather than a competitor — put this first
and that after it and you have the whole chain.

Read `AGENTS.md` before changing `targetField()`, the tube table or a tolerance.

## Commands (CMake)
- Configure: `cmake -B build -DCMAKE_BUILD_TYPE=Release`
- Fast dev build: add `-DCMAKE_OSX_ARCHITECTURES=arm64`
- Universal (what ships): `cmake -B build-universal -DCMAKE_BUILD_TYPE=Release`
- Build: `cmake --build build`
- Install into Arena: `cmake --install build`
- Render a frame offline: `./build/pbtest --out /tmp/f.png --size 1920x1080`
- Set anything by name: `--set "Type=2" --set "Beam Current=0.5"`
- List parameters, with type and range: `./build/pbtest --list`
- The test card alone: `./build/pbtest --card /tmp/card.png`
- Film a clip through it: `... | ./build/pbtest --pipe --size 1920x1080 [--script cues.txt] | ...`
  — raw RGBA frames on stdin, raw RGBA frames on stdout, the fleet's format, so
  one filming script drives any of the plugins. A `--script` line is
  `frame  Parameter Name  value`. **A reel has to be filmed from its first
  frame**: the target carries charge across fields, so there is no seeking.
- Draw every instant N times, as Resolume does: `--repeat N`, with any check,
  `--out` or `--pipe`. The picture must not change.

Every parameter is 0..1 except `Type` and `Field Mode`, which are options and
are set by value (`Type=2` is Vidicon, not the second row of the dropdown).

## Verify
- Everything: `tools/verify.sh` (fresh universal build, all ten checks, lag,
  comet and burn again at `--repeat 3`, sweep, oxbow, and the Arena presets step)
- A highlight switched off: `./build/pbtest --lag`
- The tail behind a moving one: `./build/pbtest --comet`
- The target saturates: `./build/pbtest --capacity`
- Both poles of the burn: `./build/pbtest --burn`
- A beam above capacity is the identity: `./build/pbtest --passthrough`
- An instant drawn two or three times is the same picture, bitwise; a stopped
  clock and a host with no SetTime still run a field a draw: `./build/pbtest --repeats`
- The constructor takes microseconds and makes no folder: `./build/pbtest --construct`
- The host's GL state comes back, and a host with blending on gets the same
  picture: `./build/pbtest --glstate`
- Tails over transparency carry coverage, a hole stays (0,0,0,0): `./build/pbtest --alpha`
- Switching Field Mode keeps the target and its burn: `./build/pbtest --fieldmode`
- No dead controls: `python3 tools/sweep.py` (`--size WxH`, `--jobs N`)
- Render cost: `./build/pbtest --bench`

**Every one of those needs a GL 4.1 context**, because the model lives in GLSL
rather than in C++. A GPU-less CI runner still gets one from Apple's software
renderer, and CI runs the five physics checks there (`--lag` to
`--passthrough`); the five host checks and the x3 pass run only in
`verify.sh`. `--list` needs no context at all. See AGENTS.md.

## Notes
- **Nothing is drawn.** Lag, comet tails, blocked highlights and burn-in are
  all consequences of `targetField()` in `Shaders.cpp`. If you are tempted to
  add a term to make one of them appear, the mechanism has been lost somewhere
  above and that is the bug. The **one** exception is the Image Orthicon's
  black halo, which is a different physical mechanism and is flagged as a
  bolted-on term everywhere it appears.
- **Time is in FIELDS, one per host INSTANT, not one per `ProcessOpenGL`
  call.** There is no clock in the charge model. Lag is a field figure in every
  tube data sheet, and counting fields is what makes every check exact.
  Resolume draws each instant two or three times (preview, output,
  thumbnails) and restates the same `SetTime` for each; when every draw ran a
  field, tails came out two to three times too short there and burn built two
  to three times too fast. A draw closer than `kRepeatSeconds` (0.0005) to the
  last field's raw `SetTime` value now re-shows that field: the optics and the
  composite run, the target and the held signal do not. It compares raw
  values, so no clock unit is ever decided. After `kMaxRepeats` (8) repeats in
  a row the clock is taken as stopped and every draw runs a field again; a
  host that never calls `SetTime` gets a field per draw. Both constants are in
  `Plumbicon.cpp`. `SetTime` is read for that and nothing else.
- **Alpha is premultiplied, in and out.** `targetField()` takes the source's
  coverage: the transfer gamma bends un-premultiplied light, and dark current
  and noise are scaled by coverage, so a transparent area the clip never lit
  stays (0,0,0,0). The output's coverage is `max( source alpha, brightest
  signal channel )`, blended in by Mix, so a tail or halation over a hole
  carries its own coverage instead of glowing through it. An opaque clip's
  alpha is unchanged, bitwise.
- **`Capacity / Beam Current` is the length of the tail**, in fields.
  **`Beam Current / Sensitivity`** is the light level at which the target
  starts blocking up. They are independent and that is why both controls exist.
- **The beam current is also the CEILING on the signal**, so `VideoGain` in
  `Controls.cpp` lines the rest of the chain up with it. Without that, turning
  the lag up hands back a dim grey picture instead of a smeared one.
- **A tube type is an OVERRIDE, not a write.** `Effective()` is the one place
  that reads the table. Eight controls are inert unless `Type` is `Custom`, and
  `tools/sweep.py` gives every one of them a `Type=0` context. Their defaults
  are the Plumbicon row, so switching to `Custom` changes nothing (two were
  not until 2026-09-23 — `4d1fd7f`).
- **A sub-unity Transfer Gamma lifts the picture**, because a real chain hands
  that signal to a display that re-applies about 2.2. This plugin is the
  camera; the correction is the monitor's job.
- `sample`, `half`, `layout`, `filter`, `input`, `output`, `common`, `active`,
  `patch`, `flat` are GLSL reserved words. A shader error surfaces only at
  runtime, in the diagnostics log, as "the effect does nothing" — and four of
  the six shaders here are assembled at run time, so the line number is in a
  file that does not exist.
- **Integer arithmetic for the line parity and the noise hash.** A float `mod`
  on a line index can return the divisor instead of zero, and
  `fract( sin( x ) )` depends on the driver's `sin`.
- **`ScopedFBOBinding` restores the framebuffer and NOT the viewport**; every
  `ffglex::Scoped*` binding clears to 0 rather than restoring. Allocate every
  buffer before anything binds a texture. **`HostGLState` in `Plumbicon.cpp`
  does the restoring** (units 0 to 4, the active unit, program, vertex array,
  array buffer, both framebuffers, viewport, clear colour) and turns blending
  off for the duration, in `InitGL` and `ProcessOpenGL`. Never rely on a
  `Scoped*` helper to hand the host anything back. `pbtest --glstate` checks it.
- **A resize clears the target, and nothing else does.** Switching Field Mode
  keeps it, burn included; `SeedHeld()` fills the new held pair so the lines
  the first Two Fields field does not visit show the last Frame field.
- **The constructor must take microseconds.** Arena 7.29 tears one instance
  down on another thread while it builds the next. No disk work there:
  `diag::init()` runs at the top of `InitGL`. The one exception is the Arena
  presets installer (below): once per process, and only inside Resolume, where
  its log line opens the log early.
- `SetParamInfo` clamps a STANDARD default into 0..1 before `SetParamRange` can
  widen it, which is why every numeric control here is 0..1 and the conversions
  live in `Controls.cpp`.
- Override `SetTextParameter` to return `FF_SUCCESS` for the About block, or no
  host can instantiate the plugin at all.
- `source/StoatworksAbout.h` is GENERATED by stoatworks-backend's
  `sync-about.py` and `ATTRIBUTIONS.md` by `sync-attributions.py`; the project
  is registered there and in the website's `projects.json`. Never hand-edit
  either file.
- `plumbicon_core` is an **OBJECT** library, not STATIC — the plugin registers
  itself from a file-scope constructor nothing references by name.
- **Arena presets**: six presets in Resolume's own preset menu, written on the
  first load in Arena or Avenue into `Documents/Resolume Arena/Presets/Video
  Effects/SW Plumbicon/`. To change one: edit `presets/arena.json`, run
  `arena_presets.py build .` (stoatworks-backend's `resolume-presets/`), commit
  the regenerated `presets/arena/**.xml`, and rebuild: each XML is a CMake
  configure dependency, so the next build reconfigures and compiles the new
  bytes in. `verify.sh`'s "Arena presets" step fails if the XML is stale
  (skipped without the kit). `source/ArenaPresets.{h,cpp}` and
  `cmake/ArenaPresets.cmake` are vendored: fix them in the backend and re-run
  its `sync.sh`. `installBundled()` is called at the end of the constructor,
  runs once per process, and outside Resolume writes and logs nothing. See
  AGENTS.md.
- macOS build must be universal. Verify with `lipo`, never the build log.
- FFGL id is `PB01`. Display name `SW Plumbicon` (16 characters is the limit).

## Memory
Two picture-sized **RGBA32F** buffers: 28 MB at 720p, 63 MB at 1080p, 253 MB at
4K. `Field Mode = Two Fields` doubles it. 32F is not caution — the burn
accumulator moves by 1e-5 of its range per field, an order of magnitude below a
half-float's epsilon at 1.0, so in 16F it would never start.

## Not done yet
- **Resolume on macOS: the presets only.** 0.1.1 was loaded into Arena 7.29 on
  the M4 Max from a local build and driven through its REST API: all six
  presets are listed and recall exactly. They were drawn on a still test card,
  so tails and burn on moving video have not been watched in Resolume; the
  physics is still proven offline against the real plugin class in a headless
  GL context, plus one load through `oxbow`. On Windows, In Resolume Arena 7.27.1 on software rendering, v0.1.1 loads, draws and stays up, all 6 presets are listed and recall exactly, and every control the gate probes changes the picture except Recovery, which reads dead there (Burn Recovery is skipped for the same reason). That's the gate's blind spot, as at v0.1.0: it shows the plugin one still picture, and lag only leaves something for Recovery to act on when the picture moves; `tools/sweep.py` proves it live over 40 fields. A CI build of v0.1.0 passed Resolume Arena 7.27.1's gate on llvmpipe on 2026-09-23 (8 of 9 checks; Recovery and Burn Rate read dead on the gate's still picture — see README Status).
- The universal build has never run on an Intel Mac.
- No OpenFX port. The Windows x64 DLL is compiled
  with MSVC by `release.yml` on GitHub; render cost figures are macOS-only.

## Browser demo

`demo/` is the page at **plumbicon-demo.stoatworks-labs.com**: the plugin's own
shaders, copied across unedited and assembled as `Shaders.cpp` assembles them,
plus a hand port of `Controls.cpp`, `Tubes.h`, `Effective()` and the frame
sequence. Run `python3 demo/tools/check_shaders.py` after touching any shader —
verify.sh fails on drift — and copy the C++ across rather than editing
`plugin.js` by hand. The page carries 0.1.1's shader changes (alpha) and its
Field Mode handling (`SeedHeld`, the undone parity); its own repeat rule is a
redraw at an unchanged page clock. Built on the shared kit in `infrastructure/stoatworks-backend/resolume-demo/`, vendored into `demo/vendor/` by its `sync.sh` — fix a kit bug THERE, never here. There is no build step: `cf-run npx wrangler deploy` from the repo root uploads `demo/` as it stands, and the page is verified by content (its `<title>`), never by status code. `AGENTS.md` has what the page leaves out and why.

## Diagnostics

`source/Diag.{h,cpp}` — log file only, no crash handler (this runs inside
Resolume). It exists for the one failure that actually happens: a shader that
will not compile, which otherwise looks like "the effect does nothing" with no
message anywhere.

    ~/Library/Logs/plumbicon/plumbicon.YYYY-MM-DD.log        macOS
    %LOCALAPPDATA%\plumbicon\logs\plumbicon.YYYY-MM-DD.log   Windows

Override the directory with `PLUMBICON_LOG_DIR`. The log is opened at the first
`InitGL`, not when the plugin loads (in Resolume a line from the presets
installer can open it earlier). On macOS the folder is made with `mkdir(2)`,
one component at a time, as Windows always did with `CreateDirectoryA`: the old
`std::system( "mkdir -p '...'" )` in the constructor cost milliseconds and
broke on a path with an apostrophe in it. `diag::init()` runs once per
process, which `pbtest --construct` relies on.
