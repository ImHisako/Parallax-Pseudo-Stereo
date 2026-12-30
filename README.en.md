<a href="docs/brand/Parallax.png"><img align="right" width="104" src="docs/brand/Parallax-icon.png" alt="Parallax logo"></a>

# Parallax-Pseudo-Stereo

[Italiano](README.md) · **English**

**Parallax turns a mono microphone signal into pseudo-stereo in real time.** Listen on headphones or stream your voice live. You can adjust stereo width and movement during a call.

Use **Spatial Mode** for [binaural 3D, 4D and 8D orbits, and Ambisonics](docs/spaziale.md) (Italian guide). Open **Live / I/O** for [Neural Stereo, transient protection, four scenes, MIDI, OSC and cloud folder sync](docs/live.md) (Italian guide). Your DAW can also request 5.1 output or a 7.1.2 bed for Dolby Atmos Renderer.

Use **Left only**, **Centre** or **Right only** to place your voice, or drag the control to any position in between. The **IT / EN** gear lets you switch the editor between Italian and English.

## Download Parallax 1.3.0 for Windows x64

- [Equalizer APO and Voicemeeter Banana](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/download/v1.3.0/Parallax-1.3.0-Voicemeeter-x64.zip) · Includes the VST2 DLL, B1/B2 profiles and a Discord setup guide.
- [Full package](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/download/v1.3.0/Parallax-1.3.0-Windows-x64.zip) · Also includes the VST3 plugin, the standalone app and Parallax Mic.

Extract one archive. The binaries are unsigned. The [experimental driver for lab testing](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/tag/driver-v0.8.2) is available separately as an unsigned pre-release. The bundled `LEGGIMI.md` and the supporting guides linked below are in Italian. The full Discord walkthrough is available in English on this page.

[Quick start](docs/inizia.md) · [Changelog](CHANGELOG.md) · [Release and SHA-256 checksums](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/tag/v1.3.0)

## Guides and resources

Parallax includes a [3D scene](docs/scena-3d.md) with three optional voice copies, speech-driven movement and three-band protection.

- [Set up Discord with Voicemeeter Banana and Equalizer APO](#stereo-voice-on-discord-with-voicemeeter-banana) · Use `Parallax.dll` on its own to pan your voice from right to left, even with both editors closed.
- [Parallax Mic, Bridge and Full Auto Pan for Discord](docs/microfono.md) · You can use [standard VB-CABLE](https://vb-audio.com/Cable/). Choose **CABLE Input** as the output in Parallax Mic and **CABLE Output** as the input in Discord. The app starts with its built-in effects. To control the effects from the VST2 plugin on the selected output, stop the microphone and choose **Bridge per Equalizer APO** (Bridge for Equalizer APO). Use the DLL from the same full package for Full Auto Pan, Pan Depth and Reverse.
- [Experimental Parallax driver](Driver/README.md) · A temporary development session requires a Windows environment that already allows the unsigned driver. The driver requires a signature for distribution. To remove it, choose **Disinstalla driver** (Uninstall driver) or run `Mic/ParallaxRemoveMic.exe`.
- [Product specification 1.0](docs/prodotto.md)
- [Audio moodboard](docs/moodboard.html) · Open the file locally in your browser to compare voice, guitar and synth in mono and stereo.
- [DSP studies and plugin comparisons](Study/README.md)
- [Signal flow](docs/architettura.md) · [Block diagram](docs/schema-segnale.svg) · [Design verification](docs/verifica-architettura.md)
- [Audio examples and presets](#audio-examples-and-presets) · Compare the originals, the stereo output and the mono fold-down.
- [Phase 12 testing and feature freeze for 1.0](docs/qa.md)
- [Optimizations and test procedure](docs/ottimizzazione.md) · [Performance with 20 instances and comparison with version 0.5](docs/fase-11/risultati.md)
- [Editor, A/B comparison, presets and Auto mode](docs/editor-preset.md)
- [Parameters, defaults, synchronization and state](docs/parametri.md)
- [Pseudo-stereo prototype and phase 5 measurements](docs/prototipo.md) · [Goniometer snapshot](docs/fase-5/goniometro.png)

## Stereo voice on Discord with Voicemeeter Banana

**Your microphone → Voicemeeter Banana → Voicemeeter Out B1 → Equalizer APO with Parallax.dll → Discord**

Banana sends your voice to both channels of B1. Parallax then pans it between the listener’s left and right ears. Your PC audio still goes straight to your headphones. Keep Banana running. You can close both editors and leave **Listen to this device** off. This setup works without `ParallaxMic.exe`, VB-CABLE or the Parallax driver.

> **Check this setting in Discord** — On the sending client, turn off **Bypass System Audio Input Processing**. When enabled, it can skip Equalizer APO’s effects. The client must also transmit voice in stereo for listeners to hear the movement. The B1 test succeeded with Illegalcord’s StereoInstaller.

### 1. Prepare the files on Windows x64

Install [Voicemeeter Banana](https://vb-audio.com/Voicemeeter/banana.htm) and [Equalizer APO](https://sourceforge.net/projects/equalizerapo/). Restart Windows after installation. Download and extract the [Voicemeeter package](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/download/v1.3.0/Parallax-1.3.0-Voicemeeter-x64.zip).

Close the editors and back up any existing Parallax DLL. For a standard installation, copy the two files to the folders below. If you downloaded the full package, both files are under `VST2`.

| File in the Voicemeeter package | Destination folder |
| --- | --- |
| `Parallax.dll` | `C:\Program Files\EqualizerAPO\VSTPlugins\` |
| `Voicemeeter\Parallax-B1.txt` | `C:\Program Files\EqualizerAPO\config\` |

### 2. Route only your microphone to B1

Open **Voicemeeter Banana**. If the only routing buttons you see are A and B, you opened the Standard edition. Close it and launch Banana from the Start menu.

| Where to look | What to set |
| --- | --- |
| **Stereo Input 1**, the leftmost strip | Select **your microphone** by its name in Windows. Try WDM first. If the name stays red, select the same microphone under MME. |
| Buttons on the first strip | Turn on **Mono** and **B1**. Turn off A1, A2, A3, B2 and Mute. Center the pan and set the fader to 0 dB. |
| All other strips, including VAIO and AUX | Turn off **B1** to keep games, music and other callers’ voices out of your microphone feed. |
| **Master Section → B1** | Choose **Normal mode**. Leave **Mono** and **Mute** off and the fader at 0 dB. |
| **Hardware Out → A1**, top right | If you use Banana only for your microphone, leave A1 unassigned. If it already has a device, choose **Remove Device Selection**. Keep your usual headphones or speakers as the Windows output. |

Speak and check that both the microphone and B1 meters move. The left and right meters on B1 should move together in Banana because Parallax processes the signal after the mixer.

### 3. Apply Parallax to Voicemeeter Out B1

1. Open **Equalizer APO → Device Selector → Capture devices** and enable **Voicemeeter Out B1 (VB-Audio Voicemeeter VAIO)**. You can keep any effects already configured on your microphone. Confirm and restart if prompted.
2. In the Windows recording device properties, check that B1 uses **2 channels at 48,000 Hz**. Your microphone can stay mono.
3. In Equalizer APO’s **Configuration Editor**, open `C:\Program Files\EqualizerAPO\config\config.txt`. Add the following line **before any `Device:` filter**, including the one for your microphone. Keep the rest of the file intact.

   ```text
   Include: Parallax-B1.txt
   ```

4. If the line starts with `#`, remove that character to enable it. Save with **Ctrl+S**. The profile already loads the DLL on B1, so avoid adding a second instance of Parallax.

The bundled profile enables **Full Auto Pan** with **Pan Depth** and **Mix** at 100%, **Rate** set to 0.25 Hz in free-running mode, **Mono Check** off and **Output Gain** at −6.1 dB. To change the speed, open the VST filter in `Parallax-B1.txt`, adjust **Rate**, apply the change and save. At 0.5 Hz, a full cycle takes two seconds.

### 4. Set up Discord and test a call

1. On the sending client, open **User Settings → Voice & Video**. Choose **Voicemeeter Out B1** as the input and your headphones as the output.
2. Expand the advanced voice settings and turn off **Bypass System Audio Input Processing**. For the first test, also turn off Krisp, echo cancellation and automatic gain control if available.
3. Leave and rejoin the call. Close the editors, keep Banana running and speak for at least eight seconds. Ask the listener to wear stereo headphones. If you use a second account to listen, mute its microphone and keep its audio output on.
4. With the default profile, your voice moves **from right to left in two seconds and back to the right in another two**. Direct monitoring on your microphone plays your voice before Parallax applies the pan. Check the effect at the receiving end.

### Troubleshooting

| Symptom | What to check |
| --- | --- |
| The microphone name stays red and the B1 meter is idle | In **Stereo Input 1**, clear the selection, choose your microphone again under MME and select **Menu → Restart Audio Engine**. |
| You lose PC audio | Clear **Hardware Out → A1** and select your physical output device again in Windows. Recent versions of Banana can run without A1 using the [internal clock](https://voicemeeter.com/voicemeeter-updates-february-2024/). |
| Your voice stays centered | Check that the profile is active before `Device:`, **Mono** is off on the B1 master and Discord’s bypass setting is off. Confirm that the sending client transmits two channels and the listener has mono audio turned off. |

To use **B2**, switch from B1 to B2 on the microphone strip, in the master section, in Device Selector and in Discord’s input settings. Copy and include `Parallax-B2.txt` in place of the B1 profile. The [B1/B2 profile guide](docs/voicemeeter.md) also explains how to export settings from the DLL.

## Audio examples and presets

Put on headphones and listen to [a voice with Full Auto Pan](docs/audio/voce-parallax-full-pan.wav). You can also compare the [stereo movement demo](docs/audio/voce-auto-pan-demo.wav) with its [mono fold-down](docs/audio/voce-auto-pan-somma-mono.wav).

To use the [audio moodboard](docs/moodboard.html) and the [interactive comparison](docs/fasi-6-8/confronto.html), download the repository and open the HTML pages locally. Keep the folder structure intact.

| Source | Mono original | Prototype | Adaptive engine |
| --- | --- | --- | --- |
| Voice | [WAV](docs/audio/voce-mono.wav) | [Stereo](docs/fase-5/voce-parallax.wav) · [Mono fold-down](docs/fase-5/voce-somma.wav) | [Stereo](docs/fasi-6-8/voce-parallax.wav) · [Mono fold-down](docs/fasi-6-8/voce-somma.wav) |
| Guitar | [WAV](docs/audio/chitarra-mono.wav) | [Stereo](docs/fase-5/chitarra-parallax.wav) · [Mono fold-down](docs/fase-5/chitarra-somma.wav) | [Stereo](docs/fasi-6-8/chitarra-parallax.wav) · [Mono fold-down](docs/fasi-6-8/chitarra-somma.wav) |
| Synth pad | [WAV](docs/audio/pad-mono.wav) | [Stereo](docs/fase-5/pad-parallax.wav) · [Mono fold-down](docs/fase-5/pad-somma.wav) | [Stereo](docs/fasi-6-8/pad-parallax.wav) · [Mono fold-down](docs/fasi-6-8/pad-somma.wav) |

Compare the goniometer plots for the [prototype](docs/fase-5/goniometro.png) and the [adaptive engine](docs/fasi-6-8/goniometro.png). To try the settings in the plugin, download the [seven XML presets](docs/fasi-9-10/Parallax-0.5-preset-XML.zip) and follow the [preset guide](docs/editor-preset.md).

**Listen to the presets** · [Vocal Close](docs/fasi-9-10/vocal-close.wav) · [Vocal Wide](docs/fasi-9-10/vocal-wide.wav) · [Acoustic Guitar](docs/fasi-9-10/acoustic-guitar.wav) · [Synth Pad](docs/fasi-9-10/synth-pad.wav) · [Drum Room](docs/fasi-9-10/drum-room.wav) · [Broadcast Safe](docs/fasi-9-10/broadcast-safe.wav) · [Extreme FX](docs/fasi-9-10/extreme-fx.wav)

## Build and test

The [GitHub Actions workflow](.github/workflows/build.yml) sets up JUCE 8, builds Debug and Release configurations on Windows x64 and runs CTest. A Linux job tests the VST3 plugin in Ardour. The [build guide](docs/build.md) describes the tests and how to download packages from **Artifacts**. macOS builds are planned for the end of the project.

Parallax includes a vector editor, seven presets, Auto mode, Reference Match, [two-band analysis and movement](docs/motore-adattivo.md), transient protection, adaptive width control, mono monitoring and a correlation meter. For a first comparison, leave **Width** at 100% and switch **Mix** between 0% and 100%. The VST2 DLL has two inputs and two outputs.

| Use | File in the full package |
| --- | --- |
| VST filter in Equalizer APO x64 | `VST2/Parallax.dll` |
| VST3-compatible DAW | The entire `VST3/Parallax.vst3` folder |
| Standalone app | `Standalone/Parallax.exe` |
| VB-CABLE with built-in effects or Bridge | `Mic/ParallaxMic.exe` |

The `Profile` folder in the Windows Release artifacts on GitHub Actions contains performance tools and stability reports.

The automated VST2 test uses an independent test host. In a live test with a mono microphone and Equalizer APO at 48 kHz, we measured the panning on B1 and confirmed that the listener heard the movement in stereo during a call. Live B2 operation and end-to-end latency still need verification.

To reproduce the Windows x64 builds, install CMake, the Visual Studio C++ tools and 64-bit Python 3.9 or later. Run these commands in PowerShell from the project root.

```powershell
cmake -S . -B build -A x64 -DBUILD_TESTING=ON
cmake --build build --config Debug --parallel 3
ctest --test-dir build -C Debug --output-on-failure --no-tests=error
cmake --build build --config Release --parallel 3
ctest --test-dir build -C Release --output-on-failure --no-tests=error
```
