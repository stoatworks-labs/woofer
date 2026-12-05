# woofer

> **AI-assisted project.** This codebase was created with [Claude](https://claude.com/claude-code)
> (Anthropic), directed and reviewed by a human author. **It has run in Resolume only briefly,
> on one layer over a still (Arena 7.29.0 on a Mac, 7.27.1 on Windows), and it has never opened
> a live audio device. In Arena on the Mac, Resolume's own FFT moves the cone with a demo drum
> loop playing, but only a little at the default Drive: about 4% of its stroke at the peaks.**
> v0.1.2 has been loaded in Arena 7.29 on the Mac only through Arena's REST API: its six presets
> were listed, recalled exactly and each drawn there as a still on a test picture, never watched
> moving. v0.1.2 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (2 skipped). What's established is established
> by an offline harness, `wftest`, that drives the real plugin class through the same
> `ProcessOpenGL` a host calls, in a headless GL context on a synthetic clock, on this Mac's GPU
> at two rasters, and feeds it audio through the same earshot `feed()` path a device would use.
> The cone's stroke matches the sealed box's closed-form transfer function, coil inductance
> included, to **3.2e-4** over 24 sines from 10 Hz to 2 kHz on all five drivers; the coil
> **never passes Xmech** at any substep; a sine inside the motor's linear range makes no
> harmonic above **−175 dB**, and in a box the air spring's second harmonic is the one
> second-order perturbation theory predicts to **1e-5**. The same audio at 24, 30, 60 and 144
> fps gives a **bit-identical** trace. **22** deliberately wrong models and **21** one-character
> mutants of the shipped code are all caught. What the cone looks like beyond the datasheets'
> numbers (its profile, its breakup modes, how hard the stop is) is **chosen**, not measured:
> see [Status](#status).

A loudspeaker for [Resolume](https://resolume.com) Arena and Avenue, as an FFGL effect,
**SW Woofer**: your clip is printed on the front of a real woofer, and the music drives the
woofer.

![A 30 cm woofer seen face-on, filling most of the frame's height, with a city skyline at
dusk printed across its cone, dust cap and surround and carrying on unprinted-on across the
baffle around it. The cone is mid-stroke toward the camera: the skyline on it is magnified
and smeared radially by an 8 ms exposure, the surround's roll is creased where it bends, and
a glossy highlight sits on the dust cap and the upper left of the roll](docs/hero.png)

<sub>One frame rendered by `wftest`, not captured from Resolume: the defaults on the harness's
card, 5.5 s into its track of kicks, hats and a bass note (`--frames 330`).</sub>

<!-- downloads:start -->

## Download

**[v0.1.2](https://github.com/stoatworks-labs/woofer/releases/tag/v0.1.2)** — prebuilt for macOS and Windows. Pick your platform:

<details>
<summary><b>macOS</b> — Universal (Apple Silicon + Intel)</summary>

| Build | Download | Size |
| --- | --- | --- |
| Universal (Apple Silicon + Intel) · .dmg disk image | [`woofer-0.1.2-macos-universal.dmg`](https://github.com/stoatworks-labs/woofer/releases/download/v0.1.2/woofer-0.1.2-macos-universal.dmg) | 646 KB |
| Universal (Apple Silicon + Intel) · .zip archive | [`woofer-macos-universal.zip`](https://github.com/stoatworks-labs/woofer/releases/latest/download/woofer-macos-universal.zip) | 572 KB |

</details>

<details>
<summary><b>Windows</b> — x64</summary>

| Build | Download | Size |
| --- | --- | --- |
| x64 · .exe installer | [`woofer-0.1.2-windows-x86_64-setup.exe`](https://github.com/stoatworks-labs/woofer/releases/download/v0.1.2/woofer-0.1.2-windows-x86_64-setup.exe) | 384 KB |
| x64 · .zip archive | [`woofer-windows-x86_64.zip`](https://github.com/stoatworks-labs/woofer/releases/latest/download/woofer-windows-x86_64.zip) | 272 KB |

</details>

All builds, checksums and release notes: [github.com/stoatworks-labs/woofer/releases](https://github.com/stoatworks-labs/woofer/releases).

macOS builds are signed and notarised and open normally. The Windows builds are unsigned, so SmartScreen warns once.

<!-- downloads:end -->

## Video

> **Photosensitivity warning:** the Height view can flash with loud music: it shows the cone's
> movement as grey across the whole driver, and on a loud track that swings more than three times
> a second. The video shows only the default Lit view, and large-area flashes in it are kept to
> three a second or fewer.

[![Woofer: your clip on a real loudspeaker, and the music drives it, for Resolume](docs/video-thumb.png)](https://www.youtube.com/watch?v=xohNJxZC2gg)

## The one idea

**The clip is printed on the front of a loudspeaker, and the music drives the loudspeaker.**

Nothing is animated by a parameter. A cone driver set by the Thiele–Small parameters of a real
datasheet sits in a sealed box and is voltage-driven by the audio waveform. Its coil and cone
are integrated at the audio rate (32 kHz, RK4, two substeps a sample), with the motor's force
factor falling as the coil leaves the gap, the suspension stiffening, an adiabatic air spring,
a hard stop at the maximum mechanical excursion, and four breakup modes. The stroke moves the
printed clip toward and away from a pinhole camera, the surround's roll bends to follow it
without stretching, and the whole front is lit as a heightfield.

## What falls out

- **Kicks pump the cone; hi-hats leave it still.** Above the box's resonance the stroke falls
  as 1/f², so a kick moves the cone millimetres and a hat at the same level moves it microns
  (8 559 to 89 030 times less, measured). Nothing in the code looks at frequency.
- **A big hit flat-tops.** Past Xmax the coil leaves the gap and the force per amp falls: the
  stroke compresses and its peaks flatten.
- **The coil bottoms.** At ±Xmech the stroke stops, whatever the drive, and the status lamp
  flashes white.
- **An overdriven cone drifts.** With the coil set off the gap's centre, the stroke's mean walks
  toward the strong side below resonance and away from it above. A small box pushes it outward
  on its own.
- **The clip stretches and creases.** At rest the picture is exactly the clip. A cone coming
  toward the camera magnifies its part of the clip; the roll's printing compresses over its
  crest; on a full inward stroke the foot the printing never reached shows bare.
- **The cone rings.** Breakup modes ripple its surface, sharply on the aluminium sub near 4 kHz,
  broadly on the paper cones. **Ripple** exaggerates them as a laser vibrometer's plot does;
  at true scale they are microns.

## Where the audio comes from

From an audio input, through [earshot](https://github.com/stoatworks-labs/earshot), the fleet's
live-audio front end ([a snapshot](external/earshot/SNAPSHOT) of commit `02306da`, unmodified). Pick the input in **Audio Input**: it
is remembered by name, so a composition reopened on another day finds the same device, and a
device that has gone shows as missing rather than quietly becoming another one. **Rescan
Inputs** lists what is plugged in now. The device is opened off the render thread.

**From v0.1.2 the input list is made when the effect first draws, not when it is added.** v0.1.1
listed the inputs in every constructor, about 150 ms the first time (CoreAudio's first list).
Arena creates a plugin while it is still tearing down the last one, and a constructor that slow
is the pattern that crashed Arena when a sibling plugin, eidophone, was tested; woofer itself
was never seen to crash Arena. Now the list is made once per Resolume session, the first time a
woofer draws, and every woofer shares it. Until then the Audio Input menu shows only "None (host
FFT)" and "System default". A device plugged in later needs **Rescan Inputs**. A composition
that saved a device stays on Resolume's FFT until the list is in, then opens the device by name,
or shows it as missing.

**On macOS the microphone permission belongs to Resolume, not to this plugin.** The first time
any plugin inside Resolume opens an input, macOS asks whether *Resolume* may use the
microphone. If that was refused, macOS hands Resolume silence rather than an error: the lamp
goes **steady red** after 3 s of exact zeros, and the fix is System Settings → Privacy &
Security → Microphone → Resolume Arena. An unpatched Dante receiver or an empty loopback looks
the same.

**With no input chosen ("None (host FFT)"), woofer falls back to Resolume's own FFT, and that
is much less.** The FFT gives four band levels a frame, no phase and no waveform, so woofer
synthesises a sine per band (63, 400, 1600 and 6400 Hz) whose level follows the band. On the
fallback the cone still pumps on the bass and stays still on the hats, and Bl(x), the stop
and the drift all still act; but **it cannot show the music's waveform** (two kicks of
different pitch look the same), **its level is not calibrated** (how Resolume lays out its bins
was measured in Arena 7.29.0, and **FFT Law**'s default, Linear Mag, reads them that way; how hard
a band's level drives the cone is a choice, set by **Drive**), and **it steps once a frame**, so
unlike the audio-input path it depends on the frame rate. The lamp is **amber** whenever the
fallback is driving. **In Arena 7.29.0 on a Mac it moves the cone, but at the default Drive only
by about 4% of its stroke on a demo drum loop**: see [In Resolume](#in-resolume), which also
says what Resolume's **Audio** setting (Composition, Local, External) changes.

The status lamp, a small LED below and right of the driver: **green** an input is delivering;
**amber** Resolume's FFT; **blinking red** the chosen input is missing or failed (the FFT
drives meanwhile); **steady red** the input is open but silent; a **white flash** on each hit
of the stop. **Status Lamp** turns it off.

## Controls

| Group | Control | What it does | Default |
| --- | --- | --- | --- |
| Driver | **Driver** | 10 cm full-range, 18 cm midwoofer, 26 cm woofer, 30 cm subwoofer (Scan-Speak), 18 in PA sub (B&C) | 30 cm Subwoofer |
| | **Box Qtc** | the sealed box, as its Q (0.30–1.50); at or below the driver's own Qts it is an open baffle | 0.707 |
| | **Xmax** | ×0.25–×2 the coil's overhang: how far it goes before leaving the gap | ×1 |
| | **Coil Offset** | the coil's rest position off the gap's centre, ±0.3 of the gap's height | +0.1 |
| | **Breakup** | ×0.25–×4 every breakup mode's frequency | ×1 |
| Audio | **Audio Input** | None (host FFT), System default, or a device by name | None (host FFT) |
| | **Rescan Inputs** | list the inputs again | |
| | **Channel** | L+R, Left or Right | L+R |
| | **Drive** | the amplifier: −20 to +30 dB over the voltage at which full-scale DC holds the cone at Xlin | +18 dB |
| | **FFT Law** | how the fallback reads Resolume's bins: Linear/Log × Magnitude/Power (Arena's, measured: Linear Mag) | Linear Mag |
| Look | **Size** | the driver's overall diameter, 0.3–1.5 × the frame height | 0.95 |
| | **Camera** | its distance, 1–5 × the driver's diameter: perspective | 1.5 |
| | **Exposure** | 0–40 ms of motion blur, the same at any frame rate | 8 ms |
| | **Ripple** | 0–1000 × display gain on the breakup modes | 150 × |
| | **Light Angle**, **Light Turn** | the key light's elevation (10–90°) and azimuth | 40°, 135° |
| | **Ambient** | the fill's share | 0.2 |
| | **Gloss** | specular on the moving parts | 0.85 |
| | **Status Lamp** | Off, On | On |
| | **View** | Lit, or Height (the axial displacement as grey) | Lit |
| | **Mix** | with the clip | 1 |

The output is **opaque**: alpha is mix(clip alpha, 1, Mix). Where the clip is transparent the
bare driver shows (a dark cone, a grey flange); outside the driver the clip carries on across
the baffle, unlit.

## Presets in Resolume's preset menu

From v0.1.2, Resolume's own preset menu (the dropdown at the top of the effect's panel) has six
presets for SW Woofer. Woofer has no Preset control, so all six are Arena-only:

- **Kick Pump**: the 30 cm sub, coil centred, in a bigger box (Qtc 0.5), Drive +20 dB, a
  12 ms exposure, glossy under a light 30° up: it pumps hard on the kick; on a
  loud master it still bottoms on many hits.
- **Bottoming Out**: the 18 in PA sub in a small box (Qtc 0.9), half the Xmax, the coil well off
  centre (+0.25) and Drive at full (+30 dB): the peaks flatten, the coil hits its stop and drifts,
  and the lamp flashes white.
- **Midwoofer Breakup**: the 18 cm midwoofer close up (Camera 1.2), its breakup modes an octave
  up (×2), Ripple 600 ×, Drive +12 dB and a short 4 ms exposure.
- **Paper Cone**: the 10 cm full-range, breakup ×4 and Ripple at full (1000 ×), no motion blur,
  matt (Gloss 0.15) under a high light (60°) with more fill.
- **Raking Light**: the 30 cm sub at the defaults' Drive, lit from 15° above the cone and from
  the side (Turn 90°), almost no fill and full gloss, so every ripple and crease of the roll
  catches the light; a 20 ms exposure.
- **Long Lens**: the 26 cm woofer in a small box (Qtc 1.1), Drive +20 dB, seen from as far as
  Camera goes (5 diameters), so the perspective barely swells.

Drive is relative to the input's level, so how often Bottoming Out (and, on a loud master, Kick
Pump) hits the stop depends on how loud your music is. The presets leave Audio Input, Rescan
Inputs, Channel, FFT Law, Resolume's Audio setting, Size, Status Lamp, View, Mix and Arena's own
Opacity alone, so they never change where the sound comes from, the framing or the view. None of
them uses the Height view.

There's nothing to install. The first time Arena or Avenue loads woofer, it writes them into
`Documents/Resolume Arena/Presets/Video Effects/SW Woofer/` (Avenue's own folder in Avenue)
before Resolume reads that folder. Woofer only replaces a preset it wrote and you haven't edited:
edit one and yours stays, delete one and it stays gone. Delete the folder to get them all back,
or set `STOATWORKS_ARENA_PRESETS=off` to stop it writing anything. Outside Resolume it writes no
presets.

**Flashing.** Every preset, and the defaults, was measured offline for flashes over 10 s at
60 fps on the harness's music and on Resolume's FFT: none made a single flash, over the whole
picture or in any third of it. The lamp's white flash on a stop hit is a few pixels.

## Status

**v0.1.2, 5 December 2026: fixes for how Resolume runs a plugin, and six presets in Resolume's
own menu** (v0.1.1, 19 November, read Resolume's FFT as Arena 7.29.0 was measured to send it, at
the host's sample rate, through earshot `02306da`; v0.1.0 was 18 November). **Run in Resolume
only briefly, on one layer over a still; there Resolume's FFT moves the cone a little with music
playing (about 4% of its stroke at the peaks at the default Drive), and no live audio device has
ever been opened.**

### Fixed in v0.1.2

- **Keyed clips' soft edges are no longer darker.** Resolume hands an effect its clip
  premultiplied by alpha, and woofer printed it as if it weren't, so a half-transparent edge
  came out far too dark (71–73 codes off in `--premul` on v0.1.1's code). Opaque clips are
  unchanged.
- **On Resolume's FFT the cone moves the same in the preview, the output and the thumbnails.**
  Resolume draws each frame more than once at the same time; on v0.1.1 each repeat draw zeroed
  the bands' previous levels, so a frame drawn three times drove the cone differently from one
  drawn once (up to 25 mm apart in `--repeat`). An audio input was never affected.
- **On a slow or software renderer a frame takes tens of milliseconds, not seconds.** On Apple's
  software renderer a frame took 1.7 s at 1080p and 7 s at 4K, which stalls a host. Woofer now
  times its own drawing on the GPU and keeps it to about a 60th of a second: first it takes fewer
  motion-blur steps (the exposure gets coarser), then it draws at up to a quarter of the
  resolution each way and scales up. On that renderer a 1080p frame now takes about 26 ms and a
  4K one about 100 ms. A GPU that keeps up is never limited, and the picture there is unchanged.
- **Adding woofer no longer lists the audio inputs** (about 150 ms on v0.1.1): see [Where the
  audio comes from](#where-the-audio-comes-from).
- **Resolume's drawing state is handed back as it was found.** v0.1.1 left the host's program,
  two texture units, its read framebuffer and its pixel-store settings changed after a frame, and
  with a host's pixel-unpack buffer bound its own picture was wrong.
- **The log folder is made without a shell**, so a quote in the home folder's path no longer
  stops the log being written.

### Measured offline, on macOS

`tools/verify.sh` passes on this machine (Apple Silicon, macOS 26) against a fresh universal
Release build of v0.1.2 (5 December 2026), its oxbow host step and its "Arena presets" step
included. Every check below runs at **two rasters**, 1280×720 and 320×180, and the picture
checks again on **Apple's software renderer** at 320×180. Audio is
synthetic, fed through earshot's `feed()`; the device menu runs on earshot's scripted capture
backend. **No step opens or lists a real audio device.**

| check | result |
| --- | --- |
| `--smallsignal` | complex X/V by single-bin DFT over the steady state, against Bl/[(Re + sLe)(Mms s² + Rms s + Kt) + Bl² s]: 24 third-octave sines 10 Hz–2 kHz × 5 drivers × (Qtc 0.707 box, open baffle), worst **3.15e-4** relative at 2032 Hz (tolerance 1e-3, twice the Catmull–Rom midpoint error there) |
| `--harmonics` | (a) open baffle, half the Bl plateau: loudest of H2–H5 **−175.1 dB** re H1 (≤ −120); (b) Qtc 0.707 box: H2/H1 against k2 = γ(γ+1)P0 Sd³/2Vb² through the linear compliance at 2ω, ratio **0.99999–1.00001** (within 2 %) |
| `--xmech` | Drive +30 dB, 25 Hz sine and kicks, every driver: max \|x\| over every substep **= Xmech exactly**, the stop engaged (100–62 506 hits); in the Height view the dust cap never codes past Xmech |
| `--framerate` | 24, 30 and 144 fps against 60: **0 of 63 988** tap samples differ in x, v, i or any mode; the Lit frame at audio time 1 s is **0 codes** apart at 24 and 60 fps |
| `--pumping` | a kick and a 7 kHz hat at the same peak level: kick/hat stroke **8 559–89 030** (≥ 1000) on every driver; in the Height view at the defaults the kick moves the dust cap **90.5 codes**, the hat **0.000** |
| `--flattop` | Qtc 0.707 box at fc/4, linear prediction 1.8 Xlin, off the stop: the peak falls **19–29 %** short (> 6.25 %, Bl's deficit at Xlin), crest **1.327–1.367** (< √2 − 0.01); at a tenth of the plateau the crest is √2 within **4.8e-4** |
| `--drift` | (a) offset 0: mean **≤ 3.6e-16** Xlin; (b) offset +0.1 Hg: **−0.035 to −0.048** Xlin at fs/2 (in), **+0.076 to +0.096** at 2fs (out); (c) −0.1 Hg mirrors within **3.5e-7**; (d) Qtc 1.2: the air spring's rectified k2⟨x²⟩/Kt to **2e-5** |
| `--surround` | a full-stroke run: the roll's length within **6.5e-7** of πw/2 (≤ 3e-6, the polyline's chord deficit); unpainted area **0** at rest and at +Xmech, **3.1–6.2 %** at −Xmech |
| `--rest` | at silence, Ambient 1, Gloss 0: **0.000 codes** from the clip; at the defaults, outside the driver, **0.000** |
| `--magnify` | DC holds the 30 cm at Bl V/(Re Kms) to **1.4e-13**; a ring printed at 158.34 px appears at **162.92 px**, the pinhole says 163.01 (40.67 against 40.75 at 320×180; within 0.5 px) |
| `--alpha` | output alpha against mix(clip alpha, 1, Mix) at Mix 0, 0.5, 1: **0.000 codes**; where the clip is clear the bare driver shows whatever the clip's colour |
| `--resize` | 1280×720 → 960×540 after 60 frames: the trace unbroken, the next frame **0 codes** from a run at 960×540 throughout (on Apple's software renderer, within 0.001 codes: it is not bit-reproducible under load) |
| `--fallback` | no input, bin 0 pulsing: the cone pumps, its strongest frequency **63 Hz**, **64 000** samples over 120 frames at 1/60 s, the lamp **amber**; the same with a millisecond host clock at 4.99e8; the top band alone moves it **1.8e-5** as much |
| `--hostbins` | Resolume's 64 bins built as Arena 7.29.0 was measured to build them (2048-point Hann, 16 fine bins a bin, held 2048 samples), nothing fed, at 48 and 44.1 kHz: earshot reads them at the host's rate; a 100 Hz tone gives the 20–200 Hz band **√(180/375) = 0.6928** of bin 0's level to **4e-8** (0.7228 at 44.1 kHz), and bin 0's energy splits between it and the 200–800 Hz band with nothing lost (to 4e-7); the cone's 63 Hz stroke is the closed form's for that share to **0.2 %** (5.7 % of Xmech); every kick of a 128 BPM loop pumps it (17.7–19.5 % of Xmech), its hats alone **4.3e-6** as much; FFT Law and the host's rate changed in the same frame both land (Log Power at 44.1 kHz, then Linear Mag at 96 kHz: the band at √(180/750) to 4e-8); a rate of 0 keeps 48 kHz. Built against earshot 8124191 it fails 7 measurements, and against a build that configures the law and the rate separately, 2 |
| `--devices` | scripted backend: the menu by name and key; Running and green, no stop hit; frames during a 300 ms open take **2.2–3.2 ms** more than the longest frame before it (≤ 100); Silent and steady red; a saved device that has gone is Missing and blinks, nothing opened in its place; Rescan reopens it by name |
| `--premul` | a premultiplied clip at coverage 0.25 and 0.5 prints, in linear light, as the mix of the clear and the opaque clip: **0.000 codes** off (≤ 1), on the GPU and the software renderer; v0.1.1's code was 71–73 codes off |
| `--repeat` | 90 frames drawn once and three times at one host time, an input and the fallback, seconds and milliseconds: **0** floats of the picture and **0** trace samples differ; on v0.1.1's code the fallback differed in 46 933 of 47 466 samples |
| `--glstate` | a dirtied host state through InitGL, 30 frames at full size and through the coarse buffer, and DeInitGL: **nothing** changed, the picture **0 codes** from a clean host's, on the GPU and the software renderer; v0.1.1 changed the program, both texture units, the read framebuffer and the unpack store, and drew 255 codes wrong |
| `--construct` | seven constructors with a device list made to cost 150 ms: the process's first **0.055 ms** (< 1; v0.1.1 151 ms), none lists or makes earshot's engine or writes to disk; the first InitGL lists once, into every menu; a saved input waits on the host FFT, then opens by name or goes Missing; Rescan; InitGL makes the log folder with mkdir(2) through a path with a quote in it |
| `--governor` | at a given cost a pixel-row, the exposure rows and the coarse buffer it plans (16 rows at 1/1 down to 1 row at 1/4, at most 1/60 s of GPU time); this GPU is never limited; a coarse frame blitted up is **0.30–0.63 codes** from full size on average (≤ 1); on the software renderer it is limited |
| `--worstframe` | the slowest of 12 frames after the first three, the defaults on the music: **3.0 ms** at 720p on this GPU; in verify.sh, **25.3 ms** at 1920×1080 on the software renderer (≤ 250; v0.1.1 1737 ms, and 7076 ms at 4K, now 100 ms) |
| `--pipe` | 2.5 frames in, exactly 2 out, with the track and with `--wav`; bad cues, settings and WAVs refused; a closed stdout (`\| head -c 1`) exits 1, not 141 |
| `--negative` | **22** deliberately wrong models, **22** caught |
| mutation | **21** one-character mutants of the shipped GLSL and C++, **21** caught |
| Arena presets | the preset XML compiled into the plugin is what `presets/arena.json` says |
| `tools/sweep.py` | all **19** sweepable controls measurably change the picture, with and without their contexts |
| shaders | both compile through `glslc`, not merely through Apple's driver |
| the bundle | universal (`x86_64 arm64`), exports `plugMain`, ad-hoc signs; `oxbow` reads `SW Woofer` / `WF01` / `effect` and renders through it |

Render cost: see [AGENTS.md](AGENTS.md#cost). macOS only.

### In Resolume

- **v0.1.2 in Arena 7.29 on an Apple Silicon Mac** (5 December 2026), the build `verify.sh`
  checks, through Arena's REST API: it loaded, all six presets were listed in Resolume's menu and
  each recalled exactly, and each was drawn there as a still on a test picture. The stills are
  silent, so the cone sat at rest in every one; none was watched moving, and nothing else in
  v0.1.2 was checked in Arena. The fixes above are proven by the harness against what Arena
  does, not watched in Arena.
- **v0.1.2 on Windows:** Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none (2 skipped).
- **Arena 7.29.0 on an Apple Silicon Mac** (v0.1.0 and v0.1.1), with the release workflow's universal bundle (signed
  ad hoc), mounted over Arena's REST API in a new composition, on one layer over a white still,
  with the Audio buffer on Composition and Audio Input on None (host FFT): it registers as
  `SW Woofer` / `WF01`, an effect, with all 28 parameters shown (Opacity and the 27 declared);
  at rest the frame holds still and the lamp is amber (Resolume's FFT); Mix 0 is identical to
  the still.
- **Value or index: value.** Choosing a "(none)" spare slot (the 14th entry, whose value is 0,
  the same as None (host FFT)'s) reads back as None (host FFT), index 0; the plugin did nothing
  (no `audio input:` line in the log, the lamp still amber), where an index would have reached it
  as 13 and blinked the lamp red; and the composition saved to a scratch copy writes no Audio
  Input value at all (it was at its default, 0), while Driver and Channel are written as their
  values (`value="2"`, `value="1"`). So Arena hands the plugin, and keeps, the entry's value,
  which for a device is its name key. No real device was chosen.
- **Resolume's FFT moves the cone, a little; in 0.1.1 by about 0.69 of what it did.** On
  19 November 2026, an A/B: the v0.1.0 release's bundle, then 0.1.1's (the build `verify.sh`
  checks, signed ad hoc), each in its own Arena launch and a new composition, with Arena's demo
  loop `Beat 001.wav` (the sound file) playing on the layer below, the Audio buffer on
  Composition and Audio Input on None (host FFT). Read off the Height view's dust cap in
  snapshots about a fifth of a second apart, at the default Drive (+18 dB) and FFT Law (Linear
  Mag, Arena's), the cone peaked at **9.9% of Xmech** (2.1% RMS, 100 snapshots) on 0.1.0 and
  **3.9%** (1.05% RMS) on 0.1.1; at +24 dB 5.6% and 4.8%; at +30 dB, the most Drive gives, 18.6%
  and 19.4%. Snapshots this sparse can't resolve a factor of 0.69 in one burst (the same 0.1.0
  bundle peaked at 5.6% in a run of 50 earlier that day), so pooled over the three Drives, scaled
  to +18 dB, 250 snapshots each: the RMS went from 1.63% to 1.12% of Xmech, **0.69** of it, where
  `--hostbins` says 0.693. 0.1.1 logged `host audio at 48000 Hz: Resolume's FFT bins are 375 Hz
  each` once. Under the laws Arena doesn't use, at +18 dB, 0.1.1 peaked at 13.4% (Linear Power),
  11.7% (Log Mag) and 56% (Log Power). With nothing playing, and again once the loop was cleared,
  every snapshot was the rest code (0.43%), on both; the Lit view changed over the driver in 19
  of 19 snapshot pairs with the loop playing and in none once it was cleared. Arena's quieter
  `Bass 001.wav` (−40 dBFS RMS, 18 dB under Beat 001) stayed within one step of the Height view
  at +18 dB and peaked at 1.3% at +30 dB, on both. No microphone prompt appeared, no device was
  opened, and no show or preference was written. The first check (18 November) saw nothing
  because it played `Beat 001.mov`, which is picture only: Arena's demo clips keep their sound in
  the matching `.wav` files.
- **The v0.1.1 release's own bundle** (Developer ID-signed and notarised, `spctl` accepted), in a
  third launch after the tag, the same probe: a peak of **3.9%** of Xmech (1.0% RMS) at the
  default Drive and FFT Law, 0.70 of v0.1.0's RMS pooled over the three Drives, the rest code with
  nothing playing before and after, `host audio at 48000 Hz` logged once, and no show or
  preference written.
- **Arena's Audio setting decides what it hears.** On Composition woofer hears every clip in the
  composition; on Local only the clip it is on, so over the still it stayed at rest; on External
  (Arena's own audio input) it stayed at rest too. On a clip carrying Beat 001's sound in its own
  file, with nothing else playing, Local and Composition both moved it (peaks of 5.6%, v0.1.0)
  and External didn't. No microphone prompt appeared and no device was opened.
- **Windows: Arena 7.27.1 on win-lab** (Mesa llvmpipe, no GPU, no sound device), with the v0.1.1
  release's own x64 DLL (v0.1.0's gave the same): the fleet's Arena gate passed 9 checks, failed
  none and skipped 2. It loads, registers as `WF01`, an effect, shows all 28 controls with the declared
  name, order, type, range and default, renders, and 10 controls move a still cone's picture.
  The 11 that act only on a moving cone are skipped there (no sound device), and Rescan Inputs
  and Status Lamp (an LED too small for the gate's thumbnail) are recorded inert. Arena's log
  was clean and it survived the run. The MSVC build of woofer and of earshot has no warnings,
  and `tools/wincheck.ps1` loads the DLL as a host does and reads back its 27 parameters.
- It has never been in a show, and nothing was timed inside Resolume.

### Not established

- **Music inside Resolume, beyond one loop.** Resolume's FFT moves the cone in Arena on the Mac,
  a little at the default Drive (above), but only Arena's demo stems have been played to it
  there, and Avenue has never loaded it.
- **No live audio device** has been opened, by woofer or by earshot. The device menu, the
  states and the lamp are proved on a scripted backend.
- **The fallback is uncalibrated.** At the default Drive a band level of 1 in Resolume's FFT
  drives the cone onto the stop; Arena's demo drum loop at its own level (−22 dBFS RMS) puts a
  mean of 0.02 and a peak of 0.11 in Resolume's lowest bin and gave peaks of about 4% of Xmech,
  and what a full mix gives is unknown. A band level above 1 is taken as 1. Resolume's lowest
  bin spans 0–375 Hz, so the kick, the bass line and the low toms arrive as one number; the bass
  band (the 63 Hz sine) takes 180/375 of its energy and the next band the rest (in v0.1.0 the
  bass band took all of it).
- **The audio analysis costs CPU it does not use**: about 0.5 ms a frame on the render thread
  (onsets, pitch and tempo, which woofer never reads), with no switch in this version.
- **The Height view can flash** with loud music: over three flashes a second over large areas
  on 5 to 10 of Resolume's 33 demo clips with a master at about −11 dBFS RMS or hotter. The Lit
  view, the default, added no flash to any clip at any Drive. The [user
  guide](https://stoatworks-labs.com/software/woofer/guide/#flashing) has the table.
- **Chosen, not measured:** the cone's profile and the dust cap's and surround's shapes, the
  suspension's stiffening (no datasheet gives Kms(x)), the stop's restitution (0.3), the fringe
  field's width, the breakup modes (read by eye off the response plots; their shapes and
  participation are assumed), the B&C's Xmech (not printed), the bare materials' colours.
- **Left out:** vented boxes, Le(x), thermal compression, rocking and azimuthal modes,
  self-shadowing, sound out.
- The defaults were chosen over seven of Resolume's bundled clips through `--pipe`, with their
  own soundtracks and a mix of them mastered to −12 dBFS, looked at as stills, not in a show.
- **The governor has only met Apple's software renderer**, in the harness. How much it takes
  off on another slow renderer, inside Resolume, is unmeasured.
- No Preset control (the six presets are Arena-only) and no OpenFX port. The [user
  guide](https://stoatworks-labs.com/software/woofer/guide/) is `docs/USER-GUIDE.md`.

## Browser demo

[woofer-demo.stoatworks-labs.com](https://woofer-demo.stoatworks-labs.com/) runs the plugin in
your browser: its own C++, the plugin class with the driver integrated in double at 32 kHz, the
profile table, its audio input and earshot under it, compiled unmodified to WebAssembly and
drawing with its own GLSL in WebGL2. The page is the host, and it never opens or lists an audio
device or asks for a microphone. It feeds the plugin through earshot's `feed()` as `wftest`
does: `wftest`'s own track of kicks, hats and a 55 Hz bass, the track on the left channel only,
silence, or an audio file of yours decoded in the page and never uploaded; or nothing at all,
with `wftest --host-fft`'s made-up kick spectrum in the Audio buffer for the plugin's own
fallback. Audio Input, Rescan Inputs and the live-device path are not in the browser. A frame of
the page matched `wftest`'s on the same settings and audio to one 8-bit code in five cases (the
fallback case does not match, and [AGENTS.md](AGENTS.md#browser-demo) says why). It opens in the
Lit view; the Height view can flash with loud music, and the page says so at the top. It is a
demo, not the plugin, and the page lists what it leaves out. Resolume's preset menu isn't on the
page (it keeps its own eleven presets), and the governor is off there.

## Build

macOS (universal: Apple Silicon and Intel):

```bash
git clone --recursive <this repo>
```

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build build
```

```bash
cmake --install build
```

The last one copies `Woofer.bundle` into `~/Documents/Resolume Arena/Extra Effects`. Restart
Arena and it is under Effects as **SW Woofer**.

Windows needs Visual Studio 2022 and vcpkg (for GLEW). The release DLL is built on GitHub's
Windows runner by `.github/workflows/release.yml`.

## Building and testing

```bash
OXBOW=/path/to/oxbow tools/verify.sh
```

That's the whole lot: shader hygiene and `glslc`, the submodule pin and the earshot snapshot, a
fresh universal build with no warnings, the bundle's architecture, plist and ad-hoc signature, a
host's view of it through `oxbow` (required), every check at two rasters and the picture checks
(premultiplied clip, GL state and governor included) on the software renderer, the worst frame on
the software renderer at 1920×1080, `--offline` with no GL context, the pipe, the negative
controls, the mutants, the sweep for dead controls, the Arena presets and the render cost. `CLAUDE.md` lists the checks one by
one; `./build/wftest --all` runs them all.

A clip through it, with its soundtrack:

```bash
ffmpeg -i clip.mov -f rawvideo -pix_fmt rgba - \
  | ./build/wftest --pipe --fps 30 --size 1280x720 --wav clip.wav \
  | ffmpeg -f rawvideo -pix_fmt rgba -s 1280x720 -r 30 -i - out.mp4
```

## License

MIT. See [LICENSE](LICENSE) and [ATTRIBUTIONS.md](ATTRIBUTIONS.md).

<!-- attributions:start -->
This project is built on other people's work — see [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
<!-- attributions:end -->
