<a href="docs/brand/Parallax.png"><img align="right" width="100" src="docs/brand/Parallax-icon.png" alt="Parallax logo"></a>

# Parallax

[Italiano](README.md) · **English** · [Parallax 1.4.0](CHANGELOG.md) · Windows x64 · VST2 · VST3 · Standalone

**Parallax turns a mono mic signal into a stereo voice you can move in real time.** Widen your voice, place it around the listener on headphones, or let your pitch and rhythm steer it as you speak. The pseudo-stereo and binaural processing keeps running with the editor closed, even without a DAW.

**[Download for Windows x64](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/download/v1.4.0/Parallax-1.4.0-Windows-x64.zip)** · [DLL for Equalizer APO and Voicemeeter](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/download/v1.4.0/Parallax-1.4.0-Voicemeeter-x64.zip) · [Listen on headphones · 20 seconds](docs/1.3/voce-scena-3d.wav)

[![Parallax 1.3.0 in English. The 3D Scene shows the main voice, three copies, a hand-drawn path and four voice-controlled movement settings.](docs/1.3/scene-en.png)](docs/scena-3d.md)

| **0 samples** | **20 instances** | **1.946% per instance** | **13 missed deadlines** |
| :---: | :---: | :---: | :---: |
| Latency added to the direct signal | Chaos with eight copies | Share of block time at the 99th percentile | Across 22,500 groups of 20 calls |

Measured offline on Windows 11 x64 with a Ryzen 5 3600X at 48 kHz and 128 samples per block. [Multi-Voice benchmark method and results](docs/scena-3d.md#multi-voice-ottimizzato-su-windows-x64)

[Install](#install-on-windows-x64) · [First listen](#first-listen) · [3D Scene](#using-3d-scene-and-voice-motion) · [Spatial modes](#from-panning-to-immersive-output) · [Live and MIDI](#live-midi-and-osc) · [Discord](#stereo-voice-on-discord-with-voicemeeter-banana) · [Presets](#audio-examples-and-presets) · [Build](#build-and-test)

## One phrase, three ways to move it

[**Play the stereo demo**](docs/1.3/voce-scena-3d.wav) on headphones. You’ll hear the [same mono recording](docs/audio/voce-mono.wav) three times. Listen for where each syllable starts and what happens as the voice trails off.

| Start | What changes | What to listen for |
| ---: | --- | --- |
| **0.00 s** | **Figure eight** trajectory | The voice follows a repeating path that changes both direction and height. |
| **6.75 s** | **Voice Motion** turns on | Emphasis, pitch and brightness now shape the path as the speaker talks. |
| **13.50 s** | **Voice Object Engine** joins in | Three copies surround the original voice, each with its own position, delay and pitch. |

![Stereo levels in the demo. At 3.6 seconds into each pass, the right channel leads by 4.5 dB in the first pass, then the left leads by 2.5 and 2.2 dB.](docs/1.3/stereo-balance.svg)

Compare **3.60 s** and **10.35 s** in the file. At the same point in the phrase, the right channel is **4.5 dB louder** with the figure eight alone. With Voice Motion on, the left channel is **2.5 dB louder**. Across all three passes, the RMS level of the mono fold-down stays **within 0.001 dB** of the original recording.

<details>
<summary>How to read the chart and reproduce the measurement</summary>

The [offline renderer](Tests/Render.cpp) processes the voice at 48 kHz in `scene`, `reactive` and `objects` modes. The WAV contains three 6.5-second passes with 250 ms of silence between them. The figure eight runs at 0.26 Hz. Mono Safe and Smart Guard are on throughout.

Each bar represents 100 ms of the 16-bit stereo WAV. The chart plots `20 × log10(RMS(L) / RMS(R))`. Positive values mean the left channel is louder. Negative values mean the right is louder. Windows below −52 dBFS stereo RMS are omitted. The highlighted interval runs from 3.6 to 3.7 seconds into each pass.

The mono comparison uses `M = (L + R) / 2` and measures `20 × log10(RMS(M) / RMS(original))` over the entire phrase, excluding the added gaps. A close level match does not imply identical waveforms. The chart measures channel balance. It cannot tell you how high or how far away the voice sounds.

</details>

## Why choose Parallax for live vocals?

Our goal is to make Parallax **the world’s best plugin for placing a live voice in stereo**. Here are three ways to judge it on your own microphone.

1. **Go from close and steady to moving without breaking the phrase.** Start with *Vocal Close*, then switch on *Voice Motion*. Turn it off again and keep your copies, positions and modulation settings.
2. **Hear what a mono listener gets.** Toggle *Mono Check* as you widen the voice. Watch the L/R correlation meter and the amount of width reduction.
3. **Close the editor and keep talking.** The processor continues to track the voice, move the sources and protect the output. You can recall four live scenes over MIDI or OSC.

The [five-plugin comparison](Study/09-benchmark.md) includes measurements of **Wider 2** and **Stereo Touch** on the project’s source files. The other three entries are based on product documentation. These tests cover individual features and listening situations. They do not establish an overall sound-quality ranking.

## Install on Windows x64

Pick **one archive** and extract it in full. Before upgrading, close any applications using Parallax and keep a copy of the previous version. The bundled `LEGGIMI.md` and detailed guides are in Italian. The steps below cover installation and Discord setup in English.

| Where you want to use Parallax | Download | What to open or install |
| --- | --- | --- |
| Equalizer APO and Voicemeeter Banana | [Voicemeeter package](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/download/v1.4.0/Parallax-1.4.0-Voicemeeter-x64.zip) | Use `Parallax.dll` and one profile, B1 or B2. [Set up Discord](#stereo-voice-on-discord-with-voicemeeter-banana) |
| A VST3-compatible DAW | [Full package](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/download/v1.4.0/Parallax-1.4.0-Windows-x64.zip) | Copy the entire `VST3\Parallax.vst3` folder into `C:\Program Files\Common Files\VST3\`, rescan your plugins and insert Parallax on the track. |
| A microphone and headphones without a DAW | Full package | Run `Standalone\Parallax.exe`. Select your microphone and a stereo output. Start at low volume. |
| VB-CABLE or Bridge for Equalizer APO | Full package | Open `Mic\ParallaxMic.exe`. See [Parallax Mic](docs/microfono.md) for routing details. |

The full package also includes the DLL and both profiles under `VST2`. The binaries are unsigned. [Release 1.4.0 and SHA-256 checksums](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/tag/v1.4.0) · [Quick start](docs/inizia.md)

> **Optional driver.** The [Parallax Stereo Mic 0.8.2 WaveRT driver](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/tag/driver-v0.8.2) is a separate, unsigned pre-release for temporary lab use. You can use Parallax in a DAW, with Voicemeeter or with VB-CABLE without installing this driver. [Requirements and removal](Driver/README.md)

## First listen

> **New in 1.4.0** · [3D Scene](docs/scena-3d.md#rotazione-della-voce-principale) offers six new rotation modes alongside Original. Open Assistant → [Calibrate voice](docs/editor-preset.md#calibrazione-vocale) to get suggestions for your voice. Open **3D Scene → [Multi-Voice](docs/scena-3d.md#multi-voice-spatial-engine)** for eight modes with up to eight rotating copies.

If the editor opens in Italian, click the **IT** gear in the top right and select **English**. Parallax remembers your choice.

1. **Start with just the microphone.** Route it to a stereo output. Choose **Init** and leave **Mono Safe** on. Compare **Mix** at 0% and 100% at similar listening levels.
2. **Place the voice.** Try **Left only**, **Centre** and **Right only**. Drag the dot for any position in between. Turn **Fixed Position** off before trying movement.
3. **Open 3D Scene.** Turn on **3D Voice**, choose **Figure eight** and speak. Toggle **Voice Motion** to hear how your delivery changes the path. Add the copies once you’re happy with the main voice.
4. **Check the result.** Press **Mono Check**, then switch back to stereo. Use **A/B** to compare two settings. **Save** stores all 140 parameters in an XML file. **Open** also reads presets from earlier versions.

<details>
<summary>See the main editor and keyboard shortcuts</summary>

![The English editor processing the demo voice with Vocal Wide. The goniometer, output spectrum, correlation and gain reduction meters sit above the voice and motion controls.](docs/1.3/editor-en.png)

- The **IT / EN** gear changes the editor language. Parameter names in the DAW stay the same.
- Click **Custom** or the current preset name a second time to close the menu without changing anything. **Esc** also closes it.
- **A > B** copies the current settings to the other slot. Each slot keeps up to 100 **Undo** and **Redo** steps while the editor is open.
- Use **Tab** to move between controls and the arrow keys to adjust them. The editor scales from 832 × 576 to 1664 × 1152 when the host supports resizing.

[Editor and preset guide](docs/editor-preset.md) · [Parameters, ranges and defaults](docs/parametri.md)

</details>

## Using 3D Scene and Voice Motion

The map shows the main voice **V** and three copies **A**, **B** and **C** around the listener. Drag a point to change its direction and distance. Hold **Shift** and drag to adjust elevation. During playback, the rings show where the audio engine places each source.

All four switches start off. You can automate them independently. Opening or closing the map leaves the sound unchanged.

| Switch | What it does |
| --- | --- |
| **3D Voice** | Place the binaural source by azimuth, elevation and distance from 0.30 to 6 m. Adjust Size, Focus and Doppler. Choose **Fixed**, **Orbit**, **Figure eight**, **Spiral**, **Drift** or **Draw**. |
| **Voice Motion** | Works on its own. Map level to spread, pitch to height, brightness to pan and rhythm to speed. Invert any mapping or set it to zero. Leave **3D Voice** on to keep the underlying trajectory when you turn Voice Motion off. |
| **Voice Object Engine** | Add up to three copies of the same input. Give each its own position, level, delay of up to 400 ms, pitch shift of ±12 semitones and orbit speed. Set a copy’s level to zero to mute it. |
| **Smart Guard** | Controls the added stereo energy in three bands split at 180 Hz and 4,200 Hz. It also works in regular stereo mode. |

The interactive scene takes mono or stereo input and produces stereo output. With **Mono Safe** on, a copy placed dead centre may sound very quiet. Try moving it to one side. [3D Scene guide](docs/scena-3d.md)

## From panning to immersive output

| Goal | What to try |
| --- | --- |
| Widen a voice while keeping it centred | Choose **Stereo**. Set Width from 0 to 200% and adjust Character, Mix and Output Gain. Low Motion and High Motion control movement in each band independently. |
| Pan the entire voice between the ears | Enable **Full Auto Pan** in Stereo. Adjust Pan Depth and Rate, or press Reverse. At 0.25 Hz a complete cycle takes four seconds. |
| Design a movement pattern | Choose Sine, Triangle, Square, Random or an eight-point Draw curve. Use Rate Sync, Phase Offset, Humanize, One Shot and Trigger. Without a valid host tempo, playback follows the free Rate setting. |
| Place a source over headphones | **3D Binaural** uses a parametric head-related transfer function (HRTF) to simulate differences in arrival time, level and tone between the ears. Try +60° azimuth for left and −60° for right. |
| Orbit the listener | **4D Orbit** holds elevation constant. **8D Orbit** rises and falls twice per revolution. Both trajectories work over stereo headphones. |
| Work in Ambisonics | **Ambisonics** gives you binaural monitoring on a stereo bus. In a compatible DAW you can also encode or decode first-order AmbiX using four ACN/SN3D channels in W, Y, Z, X order. |
| Route to speakers | Choose a **5.1** or **7.1.2** bus in a compatible host and adjust LFE Send. The 7.1.2 PCM bed can feed Dolby Atmos Renderer. Objects, metadata and Atmos mastering require external tools. |

The VST2 DLL has two inputs and two outputs. For multichannel routing, choose the bus layout in your DAW. [Spatial modes and AmbiX](docs/spaziale.md) · [Multichannel output and LFE](docs/live.md#uscite-su-diffusori)

## Stereo engine and safeguards

In Stereo mode, Parallax keeps the centre signal, **Mid**, and creates a **Side** signal using different all-pass filter chains in two frequency bands. With a mono source, the engine adds Side to the left channel and subtracts it from the right. Averaging the channels cancels the added Side and recovers Mid before output limiting.

| Control | When to use it |
| --- | --- |
| **Neural Stereo** | A small neural network running locally adjusts the width above and below 1.8 kHz. It creates a new stereo image. A mono recording alone cannot reveal where the instruments originally stood. |
| **Auto** | Adjusts width in response to attacks, spectral content and existing stereo information. |
| **Reference Match** | Play at least one second of a stereo reference and press **Learn reference**. Parallax stores two values, the Side/Mid ratio and the balance between bands. Fine-tune the latter with **Reference Tilt**. |
| **Bass Mono** and **Transient Preserve** | Keep frequencies below the cutoff out of the movement and reduce widening on attacks. Listen to the first consonant of a word or the pick hitting a guitar string. |
| **Artifact Guard** | Reduces lingering Side energy when a new attack arrives. Use it alongside the three-band Smart Guard if needed. |
| **Mono Safe** and output limiter | Width decreases gradually when L/R correlation gets too low. The limiter controls output sample peaks. |

Use the goniometer, output spectrum and L/R correlation meter to see how the sound changes. **Width reduction** and **Limiter reduction** show how much the safeguards are doing. [Adaptive analysis](docs/motore-adattivo.md) · [Neural model and training](Study/train_stereo.py) · [Signal path](docs/architettura.md)

## Live, MIDI and OSC

Open **Live / I/O** to prepare four scenes you can recall during a performance. **Live Mode** skips the audio engine’s FFT analysis while keeping the envelopes, parameter smoothing and safeguards active. The editor can still display the spectrum.

<details>
<summary>See the Live / I/O panel and external controls</summary>

![The English Live / I/O panel with four live scenes, cloud folder selection, a MIDI input and a local OSC receiver.](docs/1.3/live-en.png)

- **Scenes.** Use **Store 1–4** to save settings and **Scene 1–4** to recall them. To share scenes between computers, select a folder your cloud client already syncs. Local slots last until the plugin instance closes.
- **MIDI.** Choose a physical or virtual system MIDI port. Use Control Change messages for parameters and Program Change 0–3 to recall scenes 1–4.
- **OSC.** Start the local receiver on `127.0.0.1`. The default port is `9000`. Send a float32 value of `0.75` to `/parallax/width` for 150% Width, or an int32 from 1 to 4 to `/parallax/scene` to recall a scene.

[Setup, MIDI mapping and OSC addresses](docs/live.md)

</details>

## Stereo voice on Discord with Voicemeeter Banana

**Microphone → Voicemeeter Banana → Voicemeeter Out B1 → Equalizer APO with Parallax.dll → Discord**

Use the [Voicemeeter package](https://github.com/ImHisako/Parallax-Pseudo-Stereo/releases/download/v1.4.0/Parallax-1.4.0-Voicemeeter-x64.zip) with [Voicemeeter Banana](https://vb-audio.com/Voicemeeter/banana.htm) and [Equalizer APO](https://sourceforge.net/projects/equalizerapo/). Keep Banana running. You can close both editors.

1. **Send only the microphone to B1.** Choose your microphone under **Stereo Input 1**. Enable **Mono** and **B1** on that strip. Turn B1 off on the other strips, especially the one playing Discord audio. Leave **Mono off on the B1 master**.
2. **Enable capture processing.** In Equalizer APO’s Device Selector, select **Capture devices → Voicemeeter Out B1**. Set the Windows recording device to two channels at 48 kHz. Restart if prompted.
3. **Copy the DLL and profile** to the folders below. Open `config.txt` and add `Include: Parallax-B1.txt` once, **before any `Device:` filters**. An earlier filter targeting another device can exclude B1. Keep the rest of the file intact and save.
4. **Set up Discord.** In **Voice & Video**, select **Voicemeeter Out B1** as the input and your headphones as the output. Turn off **Bypass System Audio Input Processing** if available, then leave and rejoin the call.
5. **Listen at the receiving end.** Speak for eight seconds. With the default profile, the voice travels from right to left in two seconds and returns to the right in the next two. The call must carry both channels for the listener to hear the movement.

| File in the Voicemeeter package | Default destination |
| --- | --- |
| `Parallax.dll` | `C:\Program Files\EqualizerAPO\VSTPlugins\` |
| `Voicemeeter\Parallax-B1.txt` for Equalizer APO | `C:\Program Files\EqualizerAPO\config\` |
| `Voicemeeter\XT\Parallax-B1.txt` for [EqualizerAPO-XT](https://github.com/115dkk/EqualizerAPO-XT) | `%LOCALAPPDATA%\EqualizerAPO-XT\config\` |

**For XT**, use the same DLL and copy only the profile from the `XT` subfolder. Keep the filename and the same `Include` line. If your DLL is elsewhere, open the loaded plugin and choose **Voicemeeter → Copy XT filter for Out B1** or **B2**. Replace the old block in the profile to keep your current settings. Build from these sources to get the XT profiles and menu items. With the published v1.4.0 ZIP, edit only the DLL path after `Library` and keep `ChunkData` intact. [Copy instructions](docs/voicemeeter.md#equalizerapo-xt)

<details>
<summary>Set up B2, use VB-CABLE or troubleshoot a call</summary>

The included profile uses **Full Auto Pan** with Rate free at 0.25 Hz, Pan Depth and Mix at 100%, Output Gain at −6.1 dB and Mono Check off. To export your settings, choose **Voicemeeter → Copy filter for Out B1** or **Copy filter for Out B2** and replace the old filter block in the profile. Avoid adding a second DLL instance. Banana’s meters show the signal before Parallax, so both sides may still look identical.

**For B2**, use B2 on the microphone strip and master, enable **Voicemeeter Out B2** in Device Selector and choose it as the Discord input. Use `Include: Parallax-B2.txt` with the matching profile. [B1 and B2 guide](docs/voicemeeter.md)

**With Parallax Mic and [VB-CABLE](https://vb-audio.com/Cable/)**, send your microphone to **CABLE Input** and choose **CABLE Output** as the Discord input. Use local effects, or stop the microphone and choose **Bridge for Equalizer APO** to run the DLL on the output device. Use one processing path at a time. [Parallax Mic setup](docs/microfono.md)

| Symptom | What to check |
| --- | --- |
| The microphone name is red and B1 shows no signal | In Banana, try the same device under MME and select **Menu → Restart Audio Engine**. |
| The call picks up games or other people’s voices | Turn B1 off on VAIO and AUX. Send just the microphone to the call bus. |
| PC audio disappears | If you use Banana only for the mic, clear **Hardware Out → A1** on versions that allow it, then select your headphones again in Windows. |
| The voice stays in the centre | Check Mono on the master, Mono Check in Parallax, the position of `Include` and Discord’s processing bypass. Confirm that the client sends stereo and the listener hears both channels. |
| The voice stays on one side | Turn **Fixed Position** off. To hear the profile’s pan again, choose **Stereo** and turn off 3D Voice, Voice Motion and Voice Object Engine. |

In a [live B1 test](next_gen_pseudo_stereo_todo.md) at 48 kHz, the right channel led by about 25 dB. Two seconds later, the left led by about 24 dB. The listener confirmed the motion on a call using a stereo-enabled client. Live B2 operation and end-to-end latency still need verification.

</details>

## Audio examples and presets

The menu includes **Init** and [seven factory presets](Presets/Factory.xml). The links in the first column play examples from version 0.5. To hear the three-copy scene, open the [1.3.0 demo](docs/1.3/voce-scena-3d.wav).

| Listen to the preset | Width | What to listen for |
| --- | ---: | --- |
| [Vocal Close](docs/fasi-9-10/vocal-close.wav) | 60% | An intimate, steady voice with no movement. |
| [Vocal Wide](docs/fasi-9-10/vocal-wide.wav) | 134% | Sustained vowels opening up in stereo. |
| [Acoustic Guitar](docs/fasi-9-10/acoustic-guitar.wav) | 112% | Preserved pick attack and subtle high-frequency movement. |
| [Synth Pad](docs/fasi-9-10/synth-pad.wav) | 145% | A movement cycle synced to one bar of 4/4. |
| [Drum Room](docs/fasi-9-10/drum-room.wav) | 118% | Diffuse width with Transient Preserve at 98%. |
| [Broadcast Safe](docs/fasi-9-10/broadcast-safe.wav) | 52% | Restrained width with Auto enabled and output at −1 dB. |
| [Extreme FX](docs/fasi-9-10/extreme-fx.wav) | 184% | A hand-drawn trajectory synced to quarter notes. |

<details>
<summary>More listening examples, stereo and mono comparisons, and XML presets</summary>

[Voice with Full Auto Pan](docs/audio/voce-parallax-full-pan.wav) · [Stereo movement](docs/audio/voce-auto-pan-demo.wav) · [Mono fold-down](docs/audio/voce-auto-pan-somma-mono.wav) · [Seven legacy XML presets](docs/fasi-9-10/Parallax-0.5-preset-XML.zip)

These clips trace the engine’s development from the first prototype to adaptive processing.

| Source | Original | Prototype | Adaptive engine |
| --- | --- | --- | --- |
| Voice | [Mono](docs/audio/voce-mono.wav) | [Stereo](docs/fase-5/voce-parallax.wav) · [Fold-down](docs/fase-5/voce-somma.wav) | [Stereo](docs/fasi-6-8/voce-parallax.wav) · [Fold-down](docs/fasi-6-8/voce-somma.wav) |
| Guitar | [Mono](docs/audio/chitarra-mono.wav) | [Stereo](docs/fase-5/chitarra-parallax.wav) · [Fold-down](docs/fase-5/chitarra-somma.wav) | [Stereo](docs/fasi-6-8/chitarra-parallax.wav) · [Fold-down](docs/fasi-6-8/chitarra-somma.wav) |
| Pad | [Mono](docs/audio/pad-mono.wav) | [Stereo](docs/fase-5/pad-parallax.wav) · [Fold-down](docs/fase-5/pad-somma.wav) | [Stereo](docs/fasi-6-8/pad-parallax.wav) · [Fold-down](docs/fasi-6-8/pad-somma.wav) |

For interactive listening, download the repository and open the [audio moodboard](docs/moodboard.html) or the [processing comparison](docs/fasi-6-8/confronto.html) in your browser. Keep the folder structure intact. You can also compare the goniometer views for the [prototype](docs/fase-5/goniometro.png) and the [adaptive engine](docs/fasi-6-8/goniometro.png).

</details>

## Performance and verification

The [Windows x64 Release build of 1.3.0](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52856399916/job/163626656354) measured **20 JUCE instances running in sequence** on an Intel Xeon Platinum 8573C at 48 kHz with 128-sample buffers and the editor closed. Each profile ran for 10 seconds of warm-up followed by 60 seconds of offline audio, or 450,000 measured calls.

| Profile | Per-instance time at p99 | Share of block time at p99 | Missed group deadlines |
| --- | ---: | ---: | ---: |
| **Full 3D Scene** | **45.3 µs** | **1.699%** | **0 of 22,500** |
| 8D | 25.7 µs | 0.964% | 0 of 22,500 |
| Ambisonics | 26.8 µs | 1.005% | 0 of 22,500 |
| Live | 31.9 µs | 1.196% | 0 of 22,500 |
| Neural Stereo | 35.2 µs | 1.320% | 0 of 22,500 |

**What the 2% target means.** Each block lasts 2.667 ms. The goal is for 99% of calls to take less than 53.33 µs per instance. With Spiral, Voice Motion, three copies and Smart Guard enabled, the slowest group of 20 instances took **1.274 ms**. The percentage measures one call against the block deadline. Total system CPU usage is a different metric.

**What to expect on your computer.** The direct signal has zero samples of added latency. Copies and Doppler add intentional delays to the effect. Your interface, buffer size, applications and network all contribute to the latency you hear. In [WSL on a Ryzen 5 3600X](docs/scena-3d.md#misure-offline), the full scene exceeded 2% at p99. Live monitoring with 20 instances on that machine still needs testing.

| Check on the [published build](https://github.com/ImHisako/Parallax-Pseudo-Stereo/actions/runs/52856399916) | Result |
| --- | --- |
| Windows x64 | 22 tests passed in Debug and 22 in Release. The VST2 DLL ran in an independent test host and the VST3 ran in Pedalboard. |
| Processor stability | Two hours of offline audio, switching between processing and bypass, with the editor closed and no host tempo. |
| Linux and Ardour 8 | 16 tests passed. Preset recall, automation, session reopening and a 20-instance VST3 session were verified. |
| WaveRT x64 driver | The build, package, INF file and catalogue were checked without installing the driver. |

## Build and test

Parallax uses **C++17, JUCE 8 and CMake 3.22 or later**. On Windows, install the Visual Studio x64 C++ tools and 64-bit Python 3.9 or later. Open PowerShell in the repository root to build both configurations, run the tests and profile the full scene.

```powershell
cmake -S . -B build -A x64 -DBUILD_TESTING=ON
cmake --build build --config Debug --parallel 3
ctest --test-dir build -C Debug --output-on-failure --no-tests=error
cmake --build build --config Release --parallel 3
ctest --test-dir build -C Release --output-on-failure --no-tests=error
.\build\stage\Release\Profile\ParallaxProfile.exe --scene
```

Look for the binaries in `build\stage\Release\`. The [profiler](Tests/Profile.cpp) also accepts `--8d`, `--ambisonics`, `--live` and `--neural`. Windows reports are in the `Profile` folder of the GitHub Actions Release build artifacts. Linux is used for testing. AU is configured in CMake. macOS builds and tests are planned.

### Project documentation

- **Using Parallax** · [Quick start](docs/inizia.md) · [Editor and presets](docs/editor-preset.md) · [Parameters](docs/parametri.md) · [3D Scene](docs/scena-3d.md) · [Live / I/O](docs/live.md)
- **Design** · [Product specification](docs/prodotto.md) · [DSP studies](Study/README.md) · [Prototype](docs/prototipo.md) · [Block diagram](docs/schema-segnale.svg) · [Architecture checks](docs/verifica-architettura.md)
- **Quality** · [Tests and compatibility](docs/qa.md) · [Optimisation protocol](docs/ottimizzazione.md) · [Historical results](docs/fase-11/risultati.md) · [Roadmap](next_gen_pseudo_stereo_todo.md)
- **Distribution** · [Build guide](docs/build.md) · [Test workflow](.github/workflows/build.yml) · [Changelog](CHANGELOG.md) · [GPLv3 licence](LICENSE)
