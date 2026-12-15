# SampleLAB

[Sample Editing](README.md) · [SampleLAB](samplelab.md) · [SmartSlice](smartslice.md) · [Zoom](zoom.md) · [CFADE](cfade.md)

I picked a few things people kept asking for in the Digitakt community. Some of them I only half understood. I learnt a hell of a lot about sampling making this.

SampleLAB started in the recorder. Once I had it working I wanted to use it on all the samples I already had on the +Drive.

[Open a sample](#open-a-sample) · [Find the snare](#find-the-snare) · [Save to +Drive or pool](#keep-one-or-take-them-all)

## Open a sample

After recording, stop at **TRIM** and push **A**. For an old sample, use **B:LOAD** from idle RECORD or stopped TRIM. Inside SampleLAB, push **D** and pick **LOAD FROM +DRIVE**.

<img src="media/reddit/04-samplelab-drive-load.gif" width="384" alt="Loading a sample from the +Drive">

## Find the snare

Push **H** for Settings. Select **CHOP** with D, push **B** to select **AUTO** and turn it to set sensitivity. Press **YES: ANALYZE**. If you know you want eight regions, try COUNT. For eight equal parts, use EVEN.

<img src="media/reddit/02-samplelab-smartchop-edit.gif" width="384" alt="Chopping the break and trimming the selected region">

There’s a small detail in **AUTO** that matters on a snare. By the time you detect the hit, it’s already started.

SmartChop checks the level in 1 ms chunks. It compares each chunk with the previous one and with a slower average of what’s been happening underneath. The sensitivity setting and the peak level of the recording both affect how big a jump counts as a hit.

Once it finds one, it backs up 2 ms to place the marker. That’s the bit I’d otherwise be trying to put back with the START knob.

On the waveform, turn **A** to choose a hit and push it to fit that hit on screen. Adjust the start with **E** and the end with **F**.

I spent ages going back and forth between the whole recording and one hit, trying to get those two knobs to feel right. If I’m looking at the whole break I want to get across it fairly quickly. Once the snare fills the screen I might be trying to get rid of the tiniest bit of hi-hat at the end.

So the amount **E** and **F** move depends on how much audio I can see. Turn **G** to zoom. Hold **E** or **F** as you turn it for single-frame edits.

<img src="docs/images/6x/lab-fit.png" width="320" alt="Selected region fitted to the screen"> <img src="docs/images/6x/lab-trim-end.png" width="320" alt="Trimming the end of the hit">

I also asked for a separate **Trim to Selected Slice** function. We put it in. Then I realised I could already select the slice and save it.

We took it out.

## Keep one or take them all

Turn **H** and press **YES**. If it says ANALYZE, finish that first and check the prompt again.

| Action | Result |
| --- | --- |
| PLAY | Hear the selected hit |
| SAVE | Save this hit as a new sample on the +Drive |
| POOL | Save it to the +Drive and add it to the project’s sample pool |
| SAVE ALL | Save every region in CHOP as a separate sample on the +Drive |
| ALL POOL | Save all the hits and add them to the sample pool in one go |

<img src="docs/images/6x/save-all.png" width="288" alt="Save all regions"> <img src="docs/images/6x/pool.png" width="288" alt="Pool assignment complete">

Save the project to keep pool assignments. Marker undo won’t remove exported files or reverse pool assignments.

[Controls and examples](docs/HOW_TO.md#samplelab-load-edit-and-save) · [Get the pack](README.md#windows) · [Mac](macos/README.md) · [Credits](../README.md#credits-and-source)
