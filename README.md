# πToniC

An eight-voice drum synthesizer featuring a collection of Patternarium presets.

πToniC features 8 independent drum voices, each combining filtered noise with a morphing oscillator, a scanned wavetable or WAV sample playback.

Its sound engine includes pitch modulation, amplitude envelopes, drive, EQ and individual voice controls.

Shared stereo reverb and tempo-synced delay complete the engine.


![πToniC 1.3.1 on Akai Force](docs/images/Remote%20Screen%202026-12-07%2018.46.41.png)

## Features

- Light interface with colour-coded voices, values below knobs and graphical sound displays.
- Five pages: MIXER, TONE, NOISE, CHARACTER and EFFECTS.


- Per-voice SYNTH / WAVETABLE / SAMPLE source with mono/stereo WAV loading (up to ten seconds).
- TUNE and START controls, waveform overview and contextual SAMPLE Q-Links.
- Samples keep their original paths; no audio is embedded in presets or projects.


- Eight independent voices on MIDI notes 36–43.
- Oscillator morphing, amplitude and pitch envelopes, sine/noise pitch modulation.
- Filtered noise with EXP, LINEAR and MOD envelopes; optional independent stereo noise.
- Per-voice drive, EQ, velocity response, pan and choke groups.
- A/B sound comparison, subtle ALTER and full RAND VOICE variation.
- Eight-channel mixer with mute, solo and individual reverb/delay sends.
- Shared stereo reverb and a tempo-synchronised or free-time delay.
- Five touch pages, contextual Q-Links and voice trigger activity.
- 150 converted Patternarium BEST kits in the native PRESET menu.
- Native preset and project-state storage, including edited sounds and effects.

## Download and install

πToniC **1.3.1** — [release v1.3.1](https://github.com/timomacquis/piToniC-MPC/releases/tag/v1.3.1):

| Device generation | Download |
| --- | --- |
| **Gen1 / Force** (ARM32) and **Gen2** (ARM64, not tested on hardware) | [piToniC-1.3.1-mpc-sdk.zip](https://github.com/timomacquis/piToniC-MPC/releases/download/v1.3.1/piToniC-1.3.1-mpc-sdk.zip) |

Unzip, copy the folder **`Timo - VST - πToniC`** into **`VST2 Plugins`** at the root of a drive (User Memory: `/sdcard/VST2 Plugins`), then restart MPC. This is the installation method defined by Akai's plugin SDK: no installer script, no `Synths` folder, no MPC.settings entry. Requires MPC OS 3.10.1+ with Enhancements and External Plugin Support enabled. Hardware use: Akai Force.

See [Installation and removal](docs/INSTALLATION.md).

## Play

On Force, use **SHIFT + STEP SEQUENCER → Chromatic → Snap to Scale: On**, and check that the starting note is 36. A01–A08 then trigger the eight voices in order.

Factory sends start at zero. Raise a REVERB or DELAY send in MIXER, then adjust its return in MIXER. Use EFFECTS to shape the reverb or delay.

[User manual](docs/USER-MANUAL.md) · [Mode d’emploi français](docs/MODE-EMPLOI.md)


## Interface on Akai Force (1.3.1)

### TONE / SYNTH

![TONE / SYNTH](docs/images/Remote%20Screen%202026-12-07%2018.48.23.png)

### TONE / WAVETABLE

![TONE / WAVETABLE](docs/images/Remote%20Screen%202026-12-07%2018.48.52.png)

### TONE / SAMPLE

![TONE / SAMPLE](docs/images/Remote%20Screen%202026-12-07%2018.49.32.png)

### NOISE

![NOISE](docs/images/Remote%20Screen%202026-12-07%2018.50.28.png)

### CHARACTER

![CHARACTER](docs/images/Remote%20Screen%202026-12-07%2018.50.41.png)

### EFFECTS

![EFFECTS](docs/images/Remote%20Screen%202026-12-07%2018.51.55.png)

## Import additional kits

Use **IMPORT KIT** on MIXER to load compatible `.mtpreset` sound kits, including Patternarium downloads. The eight sounds are imported; patterns and tempo are not imported.

## Development


## Credits and licence

πToniC by Timo. The compiled plugin and original documentation are distributed under [PolyForm Noncommercial 1.0.0](LICENSE). You may use and share them for noncommercial purposes. Selling them or including them in a commercial product requires written permission. This repository distributes the compiled plugin, documentation and licences. Third-party components retain their own licences. See [THIRD-PARTY.md](THIRD-PARTY.md) and the plugin's licenses folder.

Voice and effects architecture draws on WeirdDrums by Daniele Filaretti and Weird Dreams by Vincent Fillion. The MPC wrapper and packaging tools originate from the Open MPC project. Titillium Web is distributed under the SIL Open Font License.

The 150 factory kits are converted parameter recipes from the Patternarium Best of Generation G04–G28 collection. Original generated sounds: Sonic Charge / Patternarium. Attribution and selection provenance accompany the bank. πToniC uses its own independent sound engine.

See [THIRD-PARTY.md](THIRD-PARTY.md) and the bank's NAMES.md / CONVERSION-REPORT.json. No proprietary DSP is included.

Unofficial community software; not affiliated with Akai, inMusic or Sonic Charge.

## Offline illustrated manuals

- English illustrated manual · [PDF](docs/piToniC-1.3.1-User-manual-EN.pdf) · [Offline HTML](docs/USER-MANUAL.html) (use **Download raw file**, then open in a browser)
- [Mode d'emploi HTML français](docs/MODE-EMPLOI.html)

Download the raw HTML file to read offline with all screenshots embedded.
