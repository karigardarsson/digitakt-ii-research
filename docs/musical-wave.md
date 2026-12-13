# Musical WAVE and Déjà Vu

[All-in-One beta](ALL_IN_ONE_v0.3.0.md) · [Control reference](DIGITAKT_II_ALL_IN_ONE_USER_GUIDE.md) · [Digitakt II](../README.md)

When the random LFO lands on a phrase I like, I want to hear it again.

<a href="screens/dt2-lfo-controls.svg"><img src="screens/dt2-lfo-controls.svg" width="590" alt="LFO control map with the five loop lengths and SPH settings for new values, repeat and reorder"></a>

*Control map from the All-in-One guide. Click to enlarge.*

## Keep a loop with Déjà Vu

On an audio track, send one LFO to the filter cutoff and give it some depth. Turn **WAVE** past RAND to **DV-F**. Set **MODE** to **HOLD**. On these added waves that label means an eight-value loop.

| Turn SPH | Listen for |
| --- | --- |
| 0 | Each position gets a new value as the loop visits it. |
| 64 | The loop keeps moving through the same values in the same order. |
| Above 64 | The same values start trading places. At 127 it tries a swap on every advance. |

Switch to **DV-T** to start reading from the beginning on each track trigger. The stored values survive. SPD and MULT set the pace, so eight values can take more or less than eight sequencer steps.

## Pitch the sample with Musical WAVE

On a SAMPLE track, choose **SAMPLE TUNE** as the destination. Start with a low depth. Try **PMAJ**, then **HIRA**, with SPH at 64. Bring up the depth to hear larger jumps.

| WAVE | Tuning offsets in semitones, repeated each octave |
| --- | --- |
| PMAJ | 0 · 2 · 4 · 7 · 9 |
| HIRA | 0 · 2 · 3 · 7 · 8 |

The scale applies to the tuning offset. The Digitakt doesn’t listen for the original pitch of the sample. The note you play still matters.

[All seven scales and MODE lengths](DIGITAKT_II_ALL_IN_ONE_USER_GUIDE.md) · [v0.3.0 beta and known issues](ALL_IN_ONE_v0.3.0.md)

## Earlier editions

The earlier Déjà Vu builds have DV-F and DV-T. The combined OS 1.17 edition also has One-Shot Zoom up to 3.75×. For 64× zoom see [Universal Zoom](../sample-editing/zoom.md).

[Earlier releases and hardware notes](../README.md#older-editions) · [Windows builder source](../windows-builder/README.md)

My Musical WAVE additions build on the Déjà Vu loop behavior. Mutable Instruments’ Marbles inspired the concept. Bezronczek’s Syntakt Firmware Workbench provided the DV-F/DV-T reference. [Origins and notices](../THIRD_PARTY_NOTICES.md)
