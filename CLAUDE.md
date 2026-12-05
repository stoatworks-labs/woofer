# woofer

The clip printed on a loudspeaker cone that the music drives, for Resolume Arena/Avenue, as
one FFGL effect: a real driver's Thiele–Small parameters in a sealed box, voltage-driven by the
audio waveform from earshot and integrated at 32 kHz, Bl(x), a stiffening suspension, an
adiabatic air spring, the stop at Xmech and four breakup modes; the front drawn as a lit
heightfield through a pinhole. C++/GLSL, CMake MODULE → universal `.bundle` (macOS) + Windows
`.dll` (built on GitHub's Windows runner). MIT. Public: `github.com/stoatworks-labs/woofer`.

| id | display name | bundle | type |
| --- | --- | --- | --- |
| `WF01` | `SW Woofer` | `Woofer.bundle`, `com.stoatworks.ffgl.woofer` | effect |

Read `AGENTS.md` before touching the integrator (`DriverModel::Run`), Bl(x) and the stop
(`Driver.cpp`), the profile table and the roll (`Profile.cpp`), the fallback
(`AudioInput::Pull`), the device menu (`AudioInput::Refresh`/`Select`) or the clock.

## Commands (CMake)
- Configure: `cmake -B build -DCMAKE_BUILD_TYPE=Release`
- Fast dev build: add `-DCMAKE_OSX_ARCHITECTURES=arm64`
- Build: `cmake --build build -j8`
- Install to Resolume: `cmake --install build`. Never from a shared session on this Mac: Arena
  here runs Allan's show, and the fleet's agents take turns through the `arena-mac` lock.
- Render offline: `./build/wftest --out /tmp/w.png` (the defaults on the harness's card, fed
  its track of kicks, hats and a 55 Hz bass through earshot's `feed()`, 3 s in); the summary
  line gives the driver, x now, max |x| against Xmech and the stop hits
- Your own audio: `--wav song.wav` (16/24/32-bit PCM or float), `--silent`, `--left-only`,
  `--host-fft` (nothing fed: Resolume's FFT buffer only, a synthetic kick spectrum)
- List parameters: `./build/wftest --list`
- Set anything by name: `./build/wftest --set "Driver=26 cm Woofer" --set "Drive=0.8"`
  (a standard control takes the host's 0..1; an option takes its name)
- Film: `./build/wftest --film 600 --size 1280x720 --script cues | ffmpeg -f rawvideo -pix_fmt rgba -s 1280x720 -r 60 -i - out.mp4`
- A clip through it: `ffmpeg -i in.mov -f rawvideo -pix_fmt rgba - | ./build/wftest --pipe --fps 30 --size WxH --wav in.wav | ffmpeg -f rawvideo -pix_fmt rgba -s WxH -r 30 -i - out.mp4`
  (stderr ends with how far the music drove the cone)

## Verify
- Everything: `OXBOW=/path/to/oxbow tools/verify.sh` under bash (GLSL reserved words,
  `glslc`, the submodule pin, the earshot snapshot, a fresh universal build with no warnings
  outside the SDK and the snapshot, lipo, plist, ad-hoc signature, `oxbow probe` and
  `selftest` with `WOOFER_NO_DEVICES=1` -- oxbow is required, never skipped; every check at
  1280x720 and 320x180; nine again on Apple's software renderer (rest magnify alpha resize
  fallback devices premul glstate governor); `--worstframe` on the software renderer at
  1920x1080; `--offline` with no GL context; `--pipe` with the track and `--wav`; the negative
  controls; 21 mutants; the sweep; the "Arena presets" step; the bench). `KEEP_BUILD=1` reuses
  `build-verify/`.
- Every check at once: `./build/wftest --all` (21 checks, 196 measurements). One at a time, each at both rasters (`--size WxH`: that raster alone):
  - **Physics, CPU only** (run under `WFTEST_NO_GL=1` by `--offline`): `--smallsignal` (X/V
    against the sealed box's closed form with Le), `--harmonics` (none inside the plateau;
    the air spring's H2 from perturbation theory), `--xmech` (never past Xmech; the Height
    view needs GL), `--framerate` (bit-identical trace at 24/30/60/144 fps), `--pumping`
    (kick against hat), `--flattop` (Bl's fall flattens the peak), `--drift` (the offset
    coil's walk and the box's push), `--surround` (the roll bends, never stretches).
  - **Picture**: `--rest` (silence is the clip), `--magnify` (DC stroke and the pinhole),
    `--alpha` (mix(clip alpha, 1, Mix)), `--resize` (a new raster changes only the drawing).
  - **Audio**: `--fallback` (Resolume's FFT: 63 Hz, the sample count, the amber lamp, a
    millisecond clock), `--hostbins` (Resolume's bins as Arena builds them: the bass band's
    share of bin 0 and the host's rate; named apart from the `--host-fft` source flag),
    `--devices` (the menu, states and lamp on a scripted backend).
  - **The host's habits (0.1.2)**: `--premul` (a premultiplied clip prints as the linear mix of
    the clear and opaque clip), `--repeat` (three draws at one host time = one draw, picture
    and trace, input and fallback), `--glstate` (a dirtied host through InitGL, frames at full
    size and through the coarse buffer, DeInitGL: nothing changed, the picture a clean host's),
    `--construct` (no GL: every constructor under 1 ms with a 150 ms scripted list, nothing
    listed or written; the first InitGL lists once; a saved key waits, then opens or goes
    Missing; InitGL makes the log folder through a path with a quote), `--governor` (the rows
    and divisor it plans at a given cost; a GPU that keeps up is not limited; the blit within a
    code), `--worstframe` (the slowest of 12 frames, governor as shipped, <= 250 ms;
    `WFTEST_DEBUG=1` prints every frame). Rigs run with the governor off unless `rig.governed`.
- The checks can fail: `./build/wftest --negative` (22 wrong models; `WFTEST_NEGATIVE=name`
  runs one check's), `tools/mutate.sh` (21 mutants, arm64, 320x180, perl alarm at 300 s).
- No dead controls: `python3 tools/sweep.py` (`--bare` drops the contexts).
- Render cost: `./build/wftest --bench` (720p, 1080p); `--bench4k` adds one 4K run.
- `WFTEST_RENDERER=software` runs any of it on Apple's software renderer.
- **No step opens an audio device.** wftest installs earshot's scripted backend before any
  plugin exists; verify.sh sets `WOOFER_NO_DEVICES=1` for oxbow. Keep it that way: a
  microphone prompt in a test run is a bug.
- Shared Mac: arm64 builds while iterating, no 4K loops, never kill a process you didn't start.
- Browser demo (`demo/`, AGENTS.md "Browser demo"): after ANY change under `source/` or
  `external/earshot/`, rerun `demo/tools/build-wasm.sh` (emscripten) and commit its outputs;
  after a shader change, `python3 demo/tools/check_shaders.py --write`. verify.sh fails until
  you do. Against wftest: `python3 demo/tools/crosscheck.py --wftest build/wftest`.

## Arena presets
- SW Woofer (`presets/arena/Video Effects/SW Woofer/`) has six, all Arena-only (no Preset
  control): Kick Pump, Bottoming Out, Midwoofer Breakup, Paper Cone, Raking Light, Long Lens.
  Ledger `WF01` (`arena_presets_embed(woofer_core … WF01)`).
- **`presets/arena.json` is hand-written.** Edit it, then
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`
  for `presets/arena/**.xml`, compiled in by `cmake/ArenaPresets.cmake`. Commit both. verify.sh's
  "Arena presets" step runs `build . --check` (`ARENA_PRESETS_KIT` overrides the path; skipped
  loudly without the backend checkout).
- `keep`: Audio Input, Channel, FFT Law, Audio, Size, Status Lamp, View, Mix, Opacity. Never
  the Height view in a preset (it can flash); measure any new preset for flashes with xenon's
  flashcheck rule through `--pipe` (every preset now: 0 transitions a second).
- `presets/arena-schema.json` is `arena_presets.py harvest <worktree>` against a running Arena;
  redo it when a control changes. `check` and `shots` need Arena restarted on the new build.
- `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are vendored by the kit's
  `sync.sh`; edit the master. The constructor calls `installBundled` (not under
  `__EMSCRIPTEN__`), which writes only inside Arena/Avenue, once per process, and never deletes:
  keep preset names stable once shipped. `build-wasm.sh` and `check_shaders.py` skip
  `ArenaPresets.cpp`.

## Notes
- **The constructor lists nothing, opens nothing, touches no disk outside Resolume** (inside
  Resolume, `installBundled` writes the presets) **and starts no thread**: Arena overtakes a
  slow constructor (eidophone's crash), and its scan dlcloses the bundle while dyld's loader
  lock is held. Never start a thread from a constructor or a static. Slow one-time work (the
  device list, the profile table, the log folder) is the first InitGL's. Before it the Audio
  Input menu has two entries.
- **A host-bound pixel-unpack buffer breaks `glTexImage2D(nullptr)` allocation**, not only
  uploads: ProcessOpenGL unbinds it and resets the unpack store first; `ScopedGLState` puts the
  host's back.
- **Software-renderer timings swing ~10x under load**: never tighten `--worstframe` from a quiet
  run.
- **The physics is on the CPU in double at the audio rate**: RK4, two substeps per 32 kHz tap
  sample, Catmull–Rom between samples (so the trace runs one sample behind the volts), the
  modes discretised exactly. Every sample's state goes into a 0.256 s ring (the stop is
  enforced at every substep); the picture is drawn from the ring, so it depends on the audio,
  never on how it was chunked into frames.
- **The GPU only looks things up**: the CPU builds a 1024-bin, 16-row profile table per frame
  (rest radius, normal, paint, bare reflectance, lift); the shader indexes it by screen radius.
  No time and no trig reach a shader.
- All host parameters are 0..1 and mapped in `Controls.cpp`; options hold the element index,
  except Audio Input, whose values are `earshot::deviceKey(name)`.
- GLSL reserved words (`patch sample input output filter common active half layout flat
  packed`, `noise1`–`noise4`) must not be identifiers; `verify.sh` greps for them.
- Override `SetTextParameter` to return `FF_SUCCESS` for the About block, or no host can
  instantiate the plugin.
- `woofer_core` is an OBJECT library: the plugin registers itself from a file-scope
  constructor nothing references.
- The macOS build must be universal. Check with `lipo`, never the build log.
- `external/earshot/` is a snapshot of earshot (`github.com/stoatworks-labs/earshot`) at
  `02306da`, unpatched (`SNAPSHOT`). Never edit it here; change earshot upstream and take a new
  snapshot. Its own CLAUDE.md and AGENTS.md are earshot's as of that commit, status lines and all.
- **Generated, never edited here:** `source/StoatworksAbout*.h` (stoatworks-backend's
  `sync-about.py`, from the website's projects.json) and `ATTRIBUTIONS.md` (`sync-attributions.py`,
  from the backend's `attributions/derived.json`). A regenerated About header changes the
  parameter count (wincheck's `-Params`) and the demo's `inputs.sha256`: re-run
  `demo/tools/build-wasm.sh` after it.
- **CI** (`.github/workflows/ci.yml`): macOS builds arm64 with the tools and runs `--list`,
  `--offline` and `glslc`; Windows builds the DLL with MSVC and loads it as a host does
  (`tools/wincheck.ps1`, whose `-Params` changes whenever a control or the About block does).
  `release.yml` builds the universal bundle and the DLL with their zips, `.dmg` and installer;
  dispatched by hand it builds without publishing, and a `v*` tag publishes. Actions only
  because the repo is public: a private copy must never enable them.
- Checkout: `~/Projects/resolume/woofer`, public at `github.com/stoatworks-labs/woofer`. The
  spec is `~/Projects/resolume/specs/SPEC-woofer.md`.

## Diagnostics

`source/Diag.{h,cpp}`: log file only, no crash handler (this runs inside Resolume). The folder is
made with mkdir(2), never a shell, by InitGL's first line (or the preset installer's logger
inside Resolume), never by the constructor.

    ~/Library/Logs/woofer/woofer.YYYY-MM-DD.log
    %LOCALAPPDATA%\woofer\logs\woofer.YYYY-MM-DD.log

`WOOFER_LOG_DIR` overrides the folder.
