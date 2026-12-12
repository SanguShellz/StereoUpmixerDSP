<p align="center"><img src="docs/logo1.png" alt="Stereo Upmixer (DSP)" width="288"></p>

# Stereo Upmixer (DSP) for foobar2000

A DSP for **foobar2000 v2 (64-bit, Windows)** that upmixes stereo music to **2.1, 5.1 or a focused 7.1**, with a clean low-passed **LFE** channel that can drive a subwoofer or a bass shaker.

One DSP, one settings dialog: pick the mode, tune the sliders, hear the change live.

## Features

- **Three modes in one DSP**: 2.1 (FL FR LFE), 5.1 (FL FR C LFE BL BR) and 7.1 (adds SL SR).
- **Focused upmix** (5.1 / 7.1): direct sound stays in front, centred sound moves to the centre channel, and only the ambience is moved to the sides and rears. It works per frequency bin (STFT), so a single instrument does not smear into the surrounds.
- **Clean LFE**: (L+R)/2, low-passed with a 4th-order Linkwitz-Riley filter (40 to 300 Hz), up to +30 dB of gain, followed by a soft limiter so large boosts do not hard-clip. An optional high-pass on L/R avoids doubled bass.
- **Bass to center** (new in 1.1.0): optionally adds the LFE bass to the centre channel too, for a bass shaker wired to a centre/sub jack.
- Per-group levels, surround focus/amount/cuts, rear share, side/rear separation and rear delay.
- Live updates: dragging a slider changes the sound while the music plays.

## Requirements

- Windows, **foobar2000 v2.x, 64-bit**.
- An output device that accepts the channel count you choose (3 channels for 2.1, 6 for 5.1, 8 for 7.1). For devices that reject 3 channels, 2.1 mode can output a 5.1 layout instead.
- The Microsoft Visual C++ runtime (the component links against it, like most foobar2000 components).

## Install

1. Download `foo_dsp_stereo_upmixer.fb2k-component` from the [Releases](../../releases) page.
2. Double-click it, or open foobar2000 > **Preferences > Components > Install...** and pick the file.
3. Restart foobar2000.

If you used an older build, remove the `foo_dsp_upmix21` and `foo_dsp_stereoupmixer` components first (they use the same DSP ID).

## Use

1. Open **Preferences > Playback > DSP Manager**.
2. Add **Stereo Upmixer (DSP)** to the active DSP list, select it and click **Configure**.
3. Pick the **Mode** at the top left. Controls that a mode does not use are greyed out.

The dialog has two columns: levels, crossover, high-pass and bass-to-center on the left; how the surrounds are made on the right. Each setting shows its value next to its slider.

## Modes

| Mode | Output channels | Notes |
|---|---|---|
| 2.1 | FL FR LFE | No processing delay. L/R pass through (level and optional high-pass); LFE is the low-passed (L+R)/2. An optional checkbox outputs it in a 5.1 layout for devices that reject 3 channels. |
| 5.1 | FL FR C LFE BL BR | Direct sound stays in front, centred sound moves to the centre, ambience goes to the back pair ("Surround level"). |
| 7.1 | FL FR C LFE BL BR SL SR | As 5.1, with the ambience shared between the sides and the rears. |

In 5.1 and 7.1 the processing delay is 2048 samples (about 43 ms at 48 kHz). The LFE is delayed to match, so everything stays aligned.

## Settings

| Setting | Range | What it does |
|---|---|---|
| Front / Center / Side / Rear level | -30 to +12 dB | Gain of each channel group (Rear is "Surround" in 5.1) |
| Bass (LFE) level | -30 to +30 dB | LFE gain. A soft limiter on the LFE output keeps high gains from hard-clipping |
| Bass to center | 0 to 100 % | Also mixes the low-passed LFE into the center channel. Default 0 = off. See [Bass shakers](#bass-shakers-and-subwoofers) |
| Crossover (LFE) | 40 to 300 Hz | LFE low-pass frequency, and the optional L/R high-pass |
| Focus | 0 to 100 % | How strictly "direct" is defined; higher moves more to the surrounds |
| Surround amount | 0 to 100 % | Maximum share of ambience moved to the surrounds |
| Center focus | 0 to 100 % | How much centred direct sound moves from front to centre |
| Surround low cut / high cut | 100 to 1000 Hz / 2 to 16 kHz | Surrounds get nothing well below or above these |
| Rear share | 0 to 100 % | 7.1: share of the surround ambience sent to the rears (the rest goes to the sides) |
| Side/rear separation | 0 to 100 % | 7.1: how different the rears are from the sides. The total surround energy does not change |
| Rear delay | 0 to 30 ms | Delay of the rear pair |
| High-pass L/R | on / off | Removes bass from the front channels so the LFE carries it alone |
| Reset | | Restores all settings except the selected mode |

Defaults are starting points; tune them by ear.

## Bass shakers and subwoofers

- **Subwoofer or receiver**: use 2.1, 5.1 or 7.1 and set the **Bass (LFE) level** and **Crossover** to taste. The LFE is a normal LFE channel, so the receiver's own bass management applies.
- **Bass shaker on a centre/sub jack** (one jack carrying C on one wire and LFE on the other): turn **Bass to center** up (100 % is a good starting point) so both wires carry bass. It needs a centre channel: 5.1, 7.1, or 2.1 with the 5.1 layout ticked. Other channels are not touched.
- A shaker responds to more than the narrowest bass: try a crossover of 150 to 300 Hz, and raise the LFE level; the limiter keeps it from clipping.
- If the front speakers already play the same bass, tick **High-pass L/R** to avoid doubling it.

## Build from source

Windows, 64-bit, Visual Studio 2022 or 2026 with **Desktop development with C++**.

1. Double-click `setup.bat` once. It downloads the foobar2000 SDK from foobar2000.org into a `sdk` folder next to the project (needs an internet connection; 7-Zip is used to unpack it if installed, otherwise Windows' own `tar`).
   Already have the SDK? Unpack it so that `sdk\foobar2000` and `sdk\pfc` exist, or set the environment variable `FB2K_SDK` to the folder that contains `foobar2000` and `pfc`.
2. Open `foo_dsp_stereo_upmixer.sln`, choose **Release | x64** and build.
3. Close foobar2000 and copy `x64\Release\foo_dsp_stereo_upmixer.dll` to
   `%APPDATA%\foobar2000-v2\user-components-x64\foo_dsp_stereo_upmixer\foo_dsp_stereo_upmixer.dll`
   (delete any older component folders first).

The signal processing is in `stereo_upmixer_core.h` and has no SDK dependency. Settings are stored in the DSP preset as a list of floats; new settings are appended, so presets saved by older versions still load.

## Known limitations

- Only stereo input is processed.
- Large LFE boosts are soft-limited; the other channels have no limiter, so large level boosts there can clip.
- Dragging a slider rebuilds the DSP each step, which can cause brief glitches while dragging.

- New **Bass to center** setting (0 to 100 %, off by default) for a bass shaker on a centre/sub jack.

## AI Disclosure

This project was created with the assistance of AI.

## Changelog

### 1.1.0
- **Bass (LFE) level** now goes up to **+30 dB** (was +12).
- **Soft limiter** on the LFE output, so high gains saturate smoothly instead of hard clipping.
- **Crossover** now goes up to **300 Hz** (was 200).
- New **Bass to center** setting (0 to 100 %, off by default) for a bass shaker on a centre/sub jack.
- Presets saved by 1.0.0 still load; the new setting starts at 0.

### 1.0.0
- First release: 2.1, 5.1 and focused 7.1 modes in one DSP, with a low-passed LFE channel and a two-column settings dialog.
