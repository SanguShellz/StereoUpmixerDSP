Stereo Upmixer - foobar2000 DSP (2.1, 5.1 and focused 7.1)

INSTALL (prebuilt, foobar2000 v2, 64-bit)
Download foo_dsp_stereo_upmixer.fb2k-component from the Releases page, then either double-click it or
open foobar2000 > Preferences > Components > Install... and pick the file, and restart foobar2000.
Remove any older foo_dsp_upmix21 / foo_dsp_stereoupmixer components first (they use the same DSP ID).

BUILD (Windows, 64-bit, Visual Studio 2022 or 2026 with "Desktop development with C++")
1. Double-click setup.bat once. It downloads the foobar2000 SDK from foobar2000.org into a "sdk" folder next
   to this project (it needs an internet connection; 7-Zip is used to unpack it if installed, otherwise
   Windows' own tar).
   Already have the SDK? Unpack it so that  sdk\foobar2000  and  sdk\pfc  exist, or set an environment
   variable FB2K_SDK to the folder that contains "foobar2000" and "pfc".
2. Open foo_dsp_stereo_upmixer.sln in Visual Studio, choose Release | x64, Build.
3. Close foobar2000 and copy x64\Release\foo_dsp_stereo_upmixer.dll to
   %APPDATA%\foobar2000-v2\user-components-x64\foo_dsp_stereo_upmixer\foo_dsp_stereo_upmixer.dll
   (delete any older foo_dsp_upmix21 / foo_dsp_stereoupmixer component folders first).

USE
Preferences > Playback > DSP Manager: add "Stereo Upmixer", select it and click Configure.
Pick the mode at the top left of the dialog; controls that a mode does not use are greyed out.
The dialog has two columns: levels, crossover and high-pass on the left, and how the surrounds are made
(focus, amount, cuts, rear share, separation, delay) on the right. Each setting shows its value next to its slider.
The window is sized from the dialog font and display scaling and is kept inside the screen's work area.

MODES
  2.1  FL FR LFE. No processing delay. L/R pass through (level + optional high-pass); LFE is the
       low-passed (L+R)/2. Optional checkbox outputs it in a 5.1 layout for devices that reject
       3 channels.
  5.1  FL FR C LFE BL BR. Direct sound stays in front, centred sound moves to the centre,
       ambience goes to the back pair ("Surround level").
  7.1  FL FR C LFE BL BR SL SR. Same, with the ambience shared between sides and rears.
  Latency in 5.1 / 7.1: 2048 samples (about 43 ms at 48 kHz). The LFE is delayed to match.

SETTINGS
  Front / Center / Side / Rear (Surround in 5.1) / LFE level   -30..+12 dB each
  Crossover (LFE)        40..200 Hz  (LFE low-pass, and the optional L/R high-pass)
  Focus                  how strictly "direct" is defined; higher = more goes to surrounds
  Surround amount        maximum share of ambience moved to the surrounds
  Center focus           how much centred direct sound moves from front to center
  Surround low/high cut  surrounds get nothing well below / above these frequencies
  Rear share             7.1: share of the surround ambience sent to rears (rest to sides)
  Side/rear separation   7.1: how different the rears are from the sides. Routes the most diffuse and the
                         highest-frequency ambience to the rears (sides keep more of the upper mids), and
                         feeds the rears a cross-mixed blend of left and right ambience. 0 = same ambience
                         in both pairs. The total surround energy does not change.
  Rear delay             0..30 ms
  High-pass L/R          removes bass from the front channels so the LFE carries it alone
  Reset                  restores all settings except the selected mode

Settings saved by the previous 7.1-only build load as 7.1 with their old values.
