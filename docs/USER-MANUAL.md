# πToniC 1.4.0 — user manual

An eight-voice drum machine. Each voice combines filtered noise with an oscillator, a wavetable or a WAV sample. 150 Patternarium BEST kits are included.

## Play

- MIDI notes **36 to 43** play voices A01 to A08. Notes 0 to 7 also work.
- Touch A01–A08 to choose the voice to edit. You can play one voice while editing another. A pad lights up when its voice plays.
- TRIGGER previews the chosen voice. The envelopes set the length of the sound: releasing the note does not cut it.

**Force Step Sequencer**: SHIFT + STEP SEQUENCER → Scale: Chromatic → Snap to Scale on, then check that the first note is 36.

Set any knob by touch or with the main data wheel. [The Q-Links](#q-links) follow the open page.

## Presets and projects

Choosing a kit in the PRESET list loads all eight voices. Saving a preset on the Force also keeps the sends, the effects and the A / B sounds.

A project saved with 1.3 or 1.4 no longer opens in version 1.2 or older.

## MIXER

![MIXER page](images/1.4.0/mixer.png)

- REV and DEL send the voice to the reverb and the delay, after LEVEL and PAN.
- The horizontal slider sets the pan, the fader sets the level, from −inf to +10 dB.
- M mutes the voice, S solos it. Several voices can be soloed. M takes priority.
- The two faders on the right set the delay and reverb returns.

Factory kits have their sends at zero: raise REV or DEL to hear an effect.

## TONE: SYNTH

![TONE page, SYNTH source](images/1.4.0/tone-synth.png)

**OSCILLATOR**

- FREQUENCY sets the pitch.
- WAVE MORPH moves from sine to triangle, saw, then square.

**AMP**

- ATTACK and DECAY shape the volume.

**PITCH**

- DECAY makes the pitch fall or rise on every hit. SINE makes it oscillate. NOISE picks random pitches.
- AMOUNT sets the range in semitones, in either direction. SINE and NOISE use half of it, above and below.
- TIME / RATE is a time in ms with DECAY, a speed in Hz with SINE and NOISE. SINE stops at 2,000 Hz.
- VELOCITY ties the effect to how hard you play.

## TONE: WAVETABLE

![TONE page, WAVETABLE source](images/1.4.0/tone-wavetable.png)

- TABLE picks a table of 16 waveforms.
- POS is the start, END the destination, SCAN TIME the travel time, from 1 to 10,000 ms. You can also drag on the display to set POS.
- SCAN: ONE stops on END, LOOP starts again, PING-PONG goes back and forth.
- For a fixed tone, set END to the value of POS.

![Choosing a table](images/1.4.0/table.png)

## TONE: SAMPLE

![TONE page, SAMPLE source](images/1.4.0/tone-sample.png)

- LOAD opens the browser. USER / SD and DRIVES choose the storage, UP goes up one folder.
- Mono or stereo WAV, **10 seconds at most**: 16, 24 or 32-bit, or float32, from 8 to 192 kHz.
- TUNE transposes by ±48 semitones. Higher pitches make the sound shorter.
- START sets the starting point, as a percentage of the file. The dashed line shows it.

Presets and projects store **the path of the file, not the sound**: keep your WAV files in the same place.

## NOISE

![NOISE page](images/1.4.0/noise.png)

- NOISE MIX balances oscillator and noise. The two columns show the balance.
- STEREO uses different noise on the left and right.
- LP, BP, HP, CUTOFF and RESONANCE filter the noise. The graph shows the real response.
- ATTACK and DECAY shape the noise. EXP and LINEAR change the curve. MOD repeats bursts during the attack, like a clap.

## CHARACTER

![CHARACTER page](images/1.4.0/character.png)

- DRIVE saturates the voice. FREQUENCY and GAIN set the EQ.
- OSC and NOISE set how much playing strength affects the oscillator and the noise. The graph shows the level, from a soft hit to a hard one.
- LEVEL and PAN are the same as in MIXER.
- Voices in the same CHOKE GROUP cut each other off, like an open and a closed hi-hat.

**Tools at the bottom of the page**

- SOUND A / B keeps two versions of the voice.
- ALTER varies it slightly, RAND VOICE creates a new one.
- LEVEL, PAN, MUTE, SOLO, CHOKE, the sends and the effects stay as they are.

## EFFECTS

![EFFECTS page](images/1.4.0/effects.png)

All eight voices share these two effects, which run in parallel.

**REVERB**

- TYPE picks one of ten spaces.
- DECAY sets the length, LIVELINESS the movement, WARMTH the warmth.

**DELAY**

- SYNC locks TIME to the tempo, from 1/16 to one bar (“1/8 D” is a dotted eighth). Without SYNC, from 10 to 2,000 ms.
- FEEDBACK goes up to 120%, for a runaway dub delay.
- FILTER cuts the highs to the left (LP), the lows to the right (HP).

## IMPORT KIT

![IMPORT KIT](images/1.4.0/import-kit.png)

On MIXER, loads an `.mtpreset` kit, the Microtonic and Patternarium format.

- The import **replaces all eight sounds, A and B**. It switches to SYNTH, clears MUTE and SOLO and resets the sends to zero.
- The effects and the loaded samples stay.
- Patterns, tempo and swing are not imported.

## Q-Links

| Page | In order |
| --- | --- |
| MIXER | The eight LEVELs, then the DELAY return and the REVERB return |
| TONE, SYNTH | Frequency, Wave Morph, Attack, Decay, Amount, Time / Rate, Velocity |
| TONE, WAVETABLE | Frequency, Pos, End, Scan Time, Attack, Decay, Amount, Time / Rate, then Velocity |
| TONE, SAMPLE | Tune, Start, Attack, Decay, Amount, Time / Rate, Velocity |
| NOISE | Noise Mix, Cutoff, Resonance, Attack, Decay |
| CHARACTER | Drive, EQ Frequency, EQ Gain, Osc, Noise, Level, Pan |
| EFFECTS | Decay, Liveliness, Warmth, unused, Time, Feedback, Filter |

From the ninth control on, switch to the second row with KNOB.
