# How To

[QoL and demo projects](README.md) · [Set track and pattern colors](colors.md)

Open **Settings → Personalize → QoL Options**. Move with the arrows, press **YES** to toggle an option or choose a value, and press **NO** to go back. On first installation all 18 switches are off. The device saves both ON and OFF choices, plus Piano, Piano C and P-lock colors. Wait for **SAVING SETTINGS** to clear before switching off. Track and pattern colors follow each saved Project. Track labels apply to the current power session.

## Lights and marks

**Save your Project to a +Drive slot before setting track or pattern colors.** If the picker says **SAVE PROJECT FIRST**, the selected pad shows a preview and **YES** cannot keep the color. Use **Settings → Project → Save Project**, or load a Project already in a slot. The device stores the palette for that saved Project on its +Drive. The explicit editors preview and save with their respective modifier held even when the normal selector's color switch is off. Transfer Projects still use the stock Project5 format.

| Option | Use it for |
| --- | --- |
| **P-lock Colors** | Spot locked note trigs in Grid Recording. Use **Set P-lock Color** directly below the switch. The default is magenta and there are eight stock colors. |
| **Microtiming Colors** | Spot both early and late notes in the same fixed stock Piano color at normal global brightness. Microtiming takes priority over P-lock color on the same trig. Use the stock Micro Timing screen to see the direction. |
| **Set Piano Color** | Pick the color of ordinary keys in Piano keyboard mode. Press **YES** to save it on the device. **STOCK** restores the factory key color. |
| **Set Piano C Color** | Pick the color of the C markers in Piano keyboard mode. **STOCK** restores their factory color. The Grid microtiming cue has its own fixed stock color. |
| **Page Activity** | In Grid, yellow shows an available, unselected page with trigs on the current track. The selected and playing pages retain their native priority. |
| **MIDI Activity** | See a short cyan cue on a MIDI track as it sends a note. Hold **TRK** to see the track lights. |
| **Pattern Colors** | Open **Set Pattern Color** in QoL Options. Hold **PTN** and press **TRIG 1–16** to select a pattern in the displayed bank. **UP/DOWN** previews the color on its pad and **YES** saves it. **LEFT/RIGHT** changes banks. |
| **Track Colors** | Open **Set Track Color** in QoL Options. Hold **TRK** and press **TRIG 1–16** to select a track. **UP/DOWN** previews the color on its pad and **YES** saves it. Select the next TRIG while staying in the editor. |
| **Dirty Pattern** | A **+** by the pattern title signals a difference from the saved Pattern or Kit. |
| **Active LFO** | A small wave marks a parameter assigned to an active audio LFO. |
| **Modified Param Dot** | A dot marks a base parameter that differs from the saved value. The compare action is next to this option. |

Releasing **TRK** or **PTN** restores the normal pad lights and keeps the color editor open. Hold the button again to see the preview. You can keep a color selected and press **TRIG → YES** for each slot you want to paint. **NO** leaves the editor and discards an unconfirmed color. Use the stock track and pattern choosers for normal switching, queueing and chains. Wait for the footer to show **SAVED** before switching off. If it shows **COLOR NOT SAVED**, press **YES** again to retry.

### Preview and confirm

| Track T04 before YES | Track T04 after YES |
| --- | --- |
| <img src="media/track-color-preview.png" width="384" alt="T04 showing BLUE above the save footer before confirmation"> | <img src="media/track-color-saved.png" width="384" alt="T04 showing SAVED BLUE"> |

| Pattern A04 before YES | Pattern A04 after YES |
| --- | --- |
| <img src="media/pattern-color-preview.png" width="384" alt="Pattern A04 with BLUE selected for preview"> | <img src="media/pattern-color-saved.png" width="384" alt="Pattern A04 showing SAVING COLORS after YES"> |

*OLED captures from the final combined build in the emulator.*

[Set P-lock Color](media/plock-color.png) · [Set Piano Color](media/piano-color.png) · [Set Piano C Color](media/piano-c-color.png). Each uses the same title band above the color list.

When playing in Piano mode, hold **TRK** for the normal track chooser. Release **TRK** to see the Piano palette and C markers again.

## Copy, paste and clear

**Smart Clipboard** is the first row in QoL Options. After a copy, highlight that row and check the footer for the type and available source information.

**Safe Paste** shows a native confirmation in the supported sequencer and setup contexts. On the demo Project, copy **A01** with **FUNC + RECORD** outside Grid Recording, then choose **A02** and press **FUNC + STOP**. The dialog should show **PASTE TO A02?** and **FROM A01**. **NO** leaves A02 as it was. **YES** uses the regular paste operation. Repeat the stock shortcut to Undo. In Grid Recording the same shortcuts apply to the selected track. The confirmation covers the implemented pattern, track, page, trig, parameter/setup and song-row paths.

**Safe Clear** asks before clearing the supported track and pattern targets. Existing stock confirmation and Undo apply where those contexts already provide them.

## Tracks, patterns and encoders

| Option | Use it for |
| --- | --- |
| **Track Labels** | Choose **Set Track Label** for the selected track. Up to five characters, independent of its Sound or preset name. |
| **Next Pattern Name** | See the waiting pattern's name in the header when you choose a single next pattern during normal playback. |
| **Pattern Preview** | Read the candidate name in the PTN chooser before confirming. Stock NO, queueing and pattern chains stay available. |
| **Direct PTN Jump** | Opt in to switching at the next eligible tick for single-pattern selections on internal clock. Song Mode, queued chains and external clock use the stock path. |
| **Encoder Fine Mode** | Reduce acceleration for supported fractional parameter encoders. Stock push-and-turn coarse control remains available. |
| **Real Units** | See verified units in supported popups, including sample TUNE in semitones, Delay TIME in ms or seconds, and audio LFO speed in Hz. |

## Check the saved sample start

Load the demo Project and use **A02 COPY AND COMPARE**, **T1 → SRC**. Change **STRT**. In **QoL Options**, select **Compare STRT Base** and press **YES**. It reads the saved sample start and the current base value without editing either. If the saved context is loading, open it again after a moment. The current comparison applies to **One Shot STRT** with a saved Project. The two numbers are base values before any LFO or p-lock is applied.

[Quick Start](quick-start.md) · [Back to QoL](README.md)
