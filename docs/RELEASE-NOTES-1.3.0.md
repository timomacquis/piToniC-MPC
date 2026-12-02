# πToniC 1.3.0

- **New sound engine**: the voice engine of πToresQ, calibrated against Microtonic by measurement — decays and attacks to −60 dB, Microtonic distortion, filtered-noise level compensated by Q, EQ bell with gain make-up, velocity curves, oscillator start phase and wave shapes, SINE and **NOISE** pitch modulation (±AMOUNT/2), **MOD** noise envelope, filter and EQ tails, Microtonic output level.
- **Ranges as in Microtonic**: LEVEL in dB (−inf … +10), DRIVE 0–100 %, RESONANCE 0.1–10,000. PITCH MODE RANDOM is now NOISE, NOISE ENVELOPE CLAP is now MOD.
- **Revised `.mtpreset` import**: DistAmt, Level (dB) and Q are taken as they are, with no common attenuation. The 150 built-in Patternarium kits were reconverted from their original files with these rules (same kits, order and names).
- **Compatibility**: projects and presets from 1.0–1.2.0 are converted on load (LEVEL % → dB keeping the output volume, DRIVE dB → %); their sound is close, not identical. Projects saved with 1.3.0 do not open in 1.2.0. UID and parameter indices are unchanged; automation already recorded on LEVEL, DRIVE or RESONANCE is shifted.

Gen2 remains untested on hardware. Microtonic and Patternarium are trademarks of Sonic Charge; πToniC is not affiliated with Sonic Charge.
