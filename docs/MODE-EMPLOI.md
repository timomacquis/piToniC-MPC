# πToniC 1.4.0 — mode d’emploi

Une boîte à rythmes à huit voix. Chaque voix associe du bruit filtré à un oscillateur, une table d’ondes ou un sample WAV. 150 kits Patternarium BEST sont inclus.

## Jouer

- Les notes MIDI **36 à 43** jouent les voix A01 à A08. Les notes 0 à 7 fonctionnent aussi.
- Toucher A01–A08 choisit la voix à régler. On peut jouer une voix et en régler une autre. Un pad s’éclaire quand sa voix joue.
- TRIGGER fait entendre la voix choisie. La durée du son vient des enveloppes : relâcher la note ne le coupe pas.

**Step Sequencer de la Force** : SHIFT + STEP SEQUENCER → Scale : Chromatic → Snap to Scale activé, puis vérifier que la première note est 36.

Chaque potentiomètre se règle au doigt ou à la grosse molette. [Les Q-Links](#q-links) suivent la page ouverte.

## Presets et projets

Choisir un kit dans la liste PRESET charge les huit voix. La sauvegarde de preset de la Force garde aussi les envois, les effets et les sons A / B.

Un projet enregistré avec la 1.3 ou la 1.4 ne s’ouvre plus avec une version 1.2 ou plus ancienne.

## MIXER

![Page MIXER](images/1.4.0/mixer.png)

- REV et DEL envoient la voix vers la réverbe et le delay, après LEVEL et PAN.
- Le curseur horizontal règle le panoramique, le fader le niveau, de −inf à +10 dB.
- M coupe la voix, S l’isole. On peut isoler plusieurs voix. M reste prioritaire.
- Les deux faders de droite règlent le retour du delay et de la réverbe.

Les envois des kits d’usine sont à zéro : monter REV ou DEL pour entendre un effet.

## TONE : SYNTH

![Page TONE, source SYNTH](images/1.4.0/tone-synth.png)

**OSCILLATOR**

- FREQUENCY règle la hauteur.
- WAVE MORPH passe de sinus à triangle, dent de scie puis carré.

**AMP**

- ATTACK et DECAY façonnent le volume.

**PITCH**

- DECAY fait chuter ou monter la hauteur à chaque frappe. SINE la fait osciller. NOISE tire des hauteurs au hasard.
- AMOUNT règle l’écart en demi-tons, dans les deux sens. SINE et NOISE utilisent la moitié de cet écart, au-dessus et en dessous.
- TIME / RATE est une durée en ms avec DECAY, une vitesse en Hz avec SINE et NOISE. SINE plafonne à 2 000 Hz.
- VELOCITY lie l’effet à la force de frappe.

## TONE : WAVETABLE

![Page TONE, source WAVETABLE](images/1.4.0/tone-wavetable.png)

- TABLE choisit une table de 16 formes d’onde.
- POS est le départ, END l’arrivée, SCAN TIME la durée du trajet, de 1 à 10 000 ms. Glisser le doigt sur l’écran règle aussi POS.
- SCAN : ONE s’arrête sur END, LOOP recommence, PING-PONG fait l’aller-retour.
- Pour un timbre fixe, mettre END à la valeur de POS.

![Choix de la table](images/1.4.0/table.png)

## TONE : SAMPLE

![Page TONE, source SAMPLE](images/1.4.0/tone-sample.png)

- LOAD ouvre le navigateur. USER / SD et DRIVES choisissent le support, UP remonte d’un dossier.
- WAV mono ou stéréo, **10 secondes au plus** : 16, 24 ou 32 bits, ou float32, de 8 à 192 kHz.
- TUNE transpose de ±48 demi-tons. Plus aigu, le son devient plus court.
- START choisit le départ, en pourcentage du fichier. Le trait pointillé le montre.

Les presets et projets retiennent **le chemin du fichier, pas le son** : garder les WAV au même endroit.

## NOISE

![Page NOISE](images/1.4.0/noise.png)

- NOISE MIX dose oscillateur et bruit. Les deux colonnes montrent la balance.
- STEREO utilise un bruit différent à gauche et à droite.
- LP, BP, HP, CUTOFF et RESONANCE filtrent le bruit. Le graphe montre la vraie réponse.
- ATTACK et DECAY façonnent le bruit. EXP et LINEAR changent la courbe. MOD répète des rafales pendant l’attaque, comme un clap.

## CHARACTER

![Page CHARACTER](images/1.4.0/character.png)

- DRIVE sature la voix. FREQUENCY et GAIN règlent l’égaliseur.
- OSC et NOISE dosent l’effet de la force de frappe sur l’oscillateur et le bruit. Le graphe montre le niveau, de la frappe douce à la frappe forte.
- LEVEL et PAN sont les mêmes que dans MIXER.
- Les voix d’un même CHOKE GROUP se coupent entre elles, comme un charleston ouvert et fermé.

**Outils en bas de page**

- SOUND A / B garde deux versions du son de la voix.
- ALTER le varie légèrement, RAND VOICE en crée un nouveau.
- LEVEL, PAN, MUTE, SOLO, CHOKE, les envois et les effets ne bougent pas.

## EFFECTS

![Page EFFECTS](images/1.4.0/effects.png)

Les huit voix partagent ces deux effets, qui fonctionnent en parallèle.

**REVERB**

- TYPE choisit parmi dix espaces.
- DECAY règle la longueur, LIVELINESS le mouvement, WARMTH la chaleur.

**DELAY**

- SYNC cale TIME sur le tempo, de 1/16 à une mesure (« 1/8 D » est une croche pointée). Sans SYNC, de 10 à 2 000 ms.
- FEEDBACK monte à 120 %, pour un delay dub qui s’emballe.
- FILTER coupe les aigus à gauche (LP), les graves à droite (HP).

## IMPORT KIT

![IMPORT KIT](images/1.4.0/import-kit.png)

Dans MIXER, charge un kit `.mtpreset`, le format de Microtonic et de Patternarium.

- L’import **remplace les huit sons, A et B**. Il passe en SYNTH, retire MUTE et SOLO et remet les envois à zéro.
- Les effets et les samples chargés restent.
- Les patterns, le tempo et le swing ne sont pas importés.

## Q-Links

| Page | Dans l’ordre |
| --- | --- |
| MIXER | Les huit LEVEL, puis le retour DELAY et le retour REVERB |
| TONE, SYNTH | Frequency, Wave Morph, Attack, Decay, Amount, Time / Rate, Velocity |
| TONE, WAVETABLE | Frequency, Pos, End, Scan Time, Attack, Decay, Amount, Time / Rate, puis Velocity |
| TONE, SAMPLE | Tune, Start, Attack, Decay, Amount, Time / Rate, Velocity |
| NOISE | Noise Mix, Cutoff, Resonance, Attack, Decay |
| CHARACTER | Drive, EQ Frequency, EQ Gain, Osc, Noise, Level, Pan |
| EFFECTS | Decay, Liveliness, Warmth, libre, Time, Feedback, Filter |

À partir du neuvième réglage, passer à la seconde rangée avec KNOB.
