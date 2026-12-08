# πToniC — User Manual

An eight-voice drum synthesizer featuring a collection of Patternarium presets.

πToniC features 8 independent drum voices, each combining filtered noise with a morphing oscillator, a scanned wavetable or WAV sample playback.

Its sound engine includes pitch modulation, amplitude envelopes, drive, EQ and individual voice controls.

Shared stereo reverb and tempo-synced delay complete the engine.

Explore **150 converted Patternarium BEST kit presets**, then make them your own.

## 1. Play

**A01–A08** select a voice for editing. MIDI notes **36–43** trigger the eight voices without changing your selection. Notes 0–7 are also accepted as drum-path aliases.

Use the Force's own Step Sequencer. For notes 36–43 on A01–A08:

**SHIFT + STEP SEQUENCER → Scale: Chromatic → Snap to Scale: On.**

Check the starting register. **TRIGGER** previews the selected voice. Envelopes set the sound's duration; releasing the pad does not cut the hit.

The eight voices have individual colours. A thin focus outline follows the focused control for the data wheel. A visual pulse marks an accepted trigger; muted voices and voices excluded by Solo do not flash.



## 2. TONE

Choose **SYNTH** to shape a sound, **WAVETABLE** to scan a wavetable, or **SAMPLE** to start with a WAV. Each voice has its own choice.

### SYNTH — shape a hit

![SYNTH](images/Remote%20Screen%202026-12-07%2018.48.23.png)


- **FREQUENCY** tunes the oscillator.
- **WAVE MORPH** moves through sine, triangle, saw and square.
- **AMP ATTACK / DECAY** shape the amplitude envelope.
- **PITCH MODE** selects DECAY, SINE or NOISE modulation.
- **PITCH AMOUNT** sets the pitch excursion in semitones.
- **PITCH TIME / RATE** sets milliseconds in DECAY mode and Hz in SINE / NOISE. SINE and NOISE swing the pitch by ±AMOUNT/2; NOISE is a sample-and-hold random value redrawn RATE times per second.
- **PITCH VELOCITY** makes pitch modulation respond to playing velocity.

### WAVETABLE — scan a table (1.2.0)

![WAVETABLE](images/Remote%20Screen%202026-12-07%2018.48.52.png)

- **TABLE**: PWM, HARMONICS, FORMANT, SYNC, FOLD, CRUSH, FM or NOISE. Each table chains 16 waveforms, computed without aliasing.
- **POS** sets the start position in the table. The display shows that waveform; drag it to set POS.
- **END** sets the end position.
- **SCAN TIME** sets the travel time from POS to END, 1 to 10,000 ms. The scan restarts on every hit and does not depend on pitch.
- **SCAN**: ONE (one way, stops on END), LOOP (restarts) or PING-PONG (back and forth).
- FREQUENCY, AMP and PITCH work as in SYNTH. For a fixed timbre, set END to the POS value.

TABLE and SCAN open like PITCH MODE; their value is shown next to them. Settings belong to each voice and to each A / B bank, and can be automated or locked per step.

### SAMPLE — start with a sound

![SAMPLE](images/Remote%20Screen%202026-12-07%2018.49.32.png)


A recorded kick? A texture? A found sound?

Choose **SAMPLE**, press **LOAD**, then tap your WAV file.

**USER / SD** and **DRIVES** choose the storage location. **UP** goes up a folder; **PREVIOUS / NEXT** turn the pages. **CANCEL** closes the browser.

Mono or stereo WAV, **up to 10 seconds**: PCM 16/24/32-bit or float32, 8–192 kHz. The browser shows up to 256 entries per folder.

**TUNE** shifts pitch by up to ±48 semitones. Zero plays at the original speed. Higher pitches also make the sound shorter.

**START** chooses the starting point as a percentage of the whole file.

Each note retriggers the sample: one-shot playback, without looping or time-stretch.

The **AMP** envelope, pitch modulation, noise and effects remain available. Try a short sample with a little noise: a new percussion sound takes shape.

### Read the LCD

One waveform for mono. Two for stereo.

The display frames the sound with a small margin after its tail. Leading silence stays visible; the file and playback stay unchanged.

The **dashed line** marks START. If the starting point lies beyond the displayed region, the line stays at the right edge.

The waveform is prepared at loading and cached. Loading errors appear in place of the filename.

### Keep your sounds together

**A / B** keeps two TUNE/START settings for the same file. **ALTER** and **RAND VOICE** keep the sample while varying its settings.

The first two Q-Links become **TUNE and START**. Switch back to SYNTH and they return to **FREQUENCY and WAVE MORPH**.

**Presets and projects store the sample path, not the audio itself.** Keep files in their original locations. Automatic collection beside the preset is not available yet.

## 3. NOISE

![NOISE](images/Remote%20Screen%202026-12-07%2018.50.28.png)


**NOISE MIX** balances oscillator and noise.

**FILTER MODE** selects LP, BP or HP. Shape it with **CUTOFF** and **RESONANCE**.

**NOISE ATTACK / DECAY** set the noise envelope. Choose **EXP**, **LINEAR** or **MOD** with NOISE ENVELOPE. MOD repeats short bursts during the attack.

**STEREO NOISE** uses independent noise sources on the two sides. OFF uses a common source.

## 4. CHARACTER

![CHARACTER](images/Remote%20Screen%202026-12-07%2018.50.41.png)


Want a little bite? Turn up **DRIVE** (0–100 %).

Shape the colour with **EQ FREQUENCY / GAIN**.

**LEVEL** sets its volume in dB (−inf to +10 dB). **OSC VELOCITY / NOISE VELOCITY** control the two velocity responses. **PAN** places the voice in stereo.

Voices in the same **CHOKE GROUP** cut one another off. Choose OFF to let them ring independently.

## 5. EFFECTS

![EFFECTS](images/Remote%20Screen%202026-12-07%2018.51.55.png)


Space on the left: **REVERB**.

Echoes on the right: **DELAY**.

All eight voices share these effects. Feed them from the MIXER sends; the dry sound stays present. The effects run in parallel.

### Reverb

- **SIZE** changes the reverb network's size.
- **DECAY** sets a nominal decay of 0.2–8 seconds. Filtering and diffusion affect the perceived tail.
- **DAMPING** darkens the tail.
- **RETURN** sets the overall reverb level.

### Delay

**SYNC** follows MPC's tempo. Turn TIME to choose **1/16, 1/8, 1/8 D, 1/4 or 1/2**. D means dotted.

Switch to **FREE** for **20–1,500 ms**.

**FEEDBACK** sets the repeats, up to 90%. **TONE** filters their high frequencies. **RETURN** sets the overall delay level.

The stereo delay crosses its feedback between left and right. Changing TIME moves the read position smoothly and can bend the pitch of existing repeats.

SYNC uses valid host tempo between 20 and 400 BPM; it falls back to 120 BPM before receiving tempo. The buffer covers all offered divisions within that range.

**ON / OFF** fades the effect input and return. The internal tail drains while OFF; quickly re-enabling can reveal the remainder.

### EXTENDED (1.1.0)

The **EXTENDED** button at the bottom of the page swaps the reverb and delay for πMorpH's **Tidal Verb** and **Dub Station** delay. When active, the page shows their controls; off, the original effects return. ON, RETURN and the MIXER sends are shared by both.

Existing presets and projects open with EXTENDED off and sound as before. A new instance starts with EXTENDED on.

- **TYPE** (next to the REVERB title): ROOM, HALL, SPRING, PLATE, MODULATED, REVERSE, HALO, HALO+, ABYSS, CASCADE.
- **DECAY**, **LIVELINESS**, **WARMTH** shape the tail's length, movement and warmth.
- **SYNC / FREE** and **TIME**: **1/16, 1/8, 1/8 D, 1/4, 1/4 D, 1/2, 1** in SYNC; **10–2,000 ms** in FREE.
- **FEEDBACK** up to 120% for dub self-oscillation.
- **FILTER**: low-pass to the left (LP), high-pass to the right (HP), neutral at the centre.

With no send open, the EXTENDED effects use no CPU.

## 6. MIXER

![MIXER](images/Remote%20Screen%202026-12-07%2018.46.41.png)


Each voice has **LEVEL, PAN, REVERB, DELAY, M and S**.

**REVERB / DELAY** set its two sends, after level and pan. Start with one send, then adjust the effect's RETURN.

**M** silences the voice.

**S** plays only soloed voices. Multiple solos are allowed; Mute takes precedence.

Mute and Solo have distinct visual states. Existing effect tails may continue after muting a voice.

All factory sends start at zero: raise a send to hear an effect. Networks with no input or tail skip their audio processing.

## 7. Explore

**A / B** compares two sound states for the selected voice.

**ALTER** makes a small variation.

**RAND VOICE** creates a new timbre.

These preserve LEVEL, PAN, MUTE, SOLO, CHOKE, sends and shared effects. Sends are mix settings shared by both A/B sound states.

## 8. Q-Links

Left to right on the Force's eight physical encoders:

| Page | Controls |
| --- | --- |
| TONE · SYNTH | Frequency · Wave Morph · Amp Attack · Amp Decay · Pitch Amount · Pitch Time / Rate · Pitch Velocity · unused |
| TONE · WAVETABLE | Frequency · Pos · End · Scan Time · Amp Attack · Amp Decay · Pitch Amount · Pitch Time / Rate; Pitch Velocity 9th (second row, KNOB) |
| TONE · SAMPLE | Tune · Start · Amp Attack · Amp Decay · Pitch Amount · Pitch Time / Rate · Pitch Velocity · unused |
| NOISE | Noise Mix · Cutoff · Resonance · Noise Attack · Noise Decay · unused · unused · unused |
| CHARACTER | Drive · EQ Frequency · EQ Gain · Level · Osc Velocity · Noise Velocity · Pan · unused |
| EFFECTS | Reverb Size · Decay · Damping · Return · Delay Time · Feedback · Tone · Return |
| EFFECTS · EXTENDED | Decay · Liveliness · Warmth · Return · Delay Time · Feedback · Filter · Return |
| MIXER | Level A01 through A08 |

TONE, NOISE and CHARACTER follow the selected voice. EFFECTS controls the shared processors; its TIME encoder follows SYNC / FREE. MIXER always controls all eight levels. Use touch and the data wheel for sends.

## 9. Presets and projects

The native **PRESET** menu lists 150 converted Patternarium BEST kits. Selecting a kit recalls all eight voices and their A/B sound states. The first program loads when you insert the instrument.

Use MPC's native preset save function to keep your own kits, including sends and effects. A project stores the selected program and your edits. Audio tails are transient and are cleared on state recall.

Legacy πToniC PT1 states load with zero sends and default effects. Older binaries cannot load new effect-enriched states.

The kits are adapted Patternarium parameter recipes for πToniC's own engine. Source credits accompany the bank.


### Selection panels

Selectors open a compact panel over the dimmed current screen. Choose an option or close the panel without changing the setting.


## Selectors and import

**IMPORT KIT**

On MIXER, load a compatible `.mtpreset` kit (Microtonic file format), including Patternarium downloads. Import replaces the eight A/B sounds, selects SYNTH and A, clears mute/solo and resets sends. Existing effects and loaded sample references are retained; patterns, tempo and swing are not imported.

![IMPORT KIT](images/Remote%20Screen%202026-12-07%2018.47.02.png)

**PITCH MODE**

![PITCH MODE](images/Remote%20Screen%202026-12-07%2018.48.28.png)

**TABLE**

![TABLE](images/Remote%20Screen%202026-12-07%2018.48.42.png)

**LOAD SAMPLE**

![LOAD SAMPLE](images/Remote%20Screen%202026-12-07%2018.49.20.png)

**CHOKE GROUP**

![CHOKE GROUP](images/Remote%20Screen%202026-12-07%2018.50.45.png)
