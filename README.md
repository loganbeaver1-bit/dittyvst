# Ditty

A VST3 that generates melodies as MIDI. Pick a key, scale and traits, press Generate, drag the result onto a track. "Ditty" is a working title.

## Get the plugin

**Option A: let GitHub build it (nothing to install).** Put this folder in a GitHub repository, including the `.github` folder. Open the Actions tab, wait for the build, and download `Ditty-Windows`. There is a Mac build too, but it is unsigned, so macOS will warn about it.

**Option B: build it on your PC.** Install Git and Visual Studio 2022 (the free Community edition) with "Desktop development with C++". Then double-click `build-windows.bat`. It downloads the JUCE framework the first time.

Then put `Ditty.vst3` in `C:\Program Files\Common Files\VST3` and rescan. In Reaper: Options > Preferences > Plug-ins > VST > Re-scan.

## Use it

1. Put Ditty on its own track as an instrument.
2. **Tempo** follows the DAW, or choose Manual.
3. **Note rate** is the length of one step in the melody: 1/8 gives eighth notes, 1/8 dotted gives dotted ones, and so on. Quick and Slow double or halve it.
4. Set bars, key, scale and octave, and click any mix of traits. Opposites such as Quick and Slow switch each other off.
5. **Generate** makes a new melody. The arrows step through the last 32.
6. **Drag MIDI to your track**, or drag the piano roll itself. Dragged clips are kept in `Documents\Ditty\Dragged MIDI`, so projects that refer to them keep working.

**Variations.** Load a MIDI file (button, or drop it on the window) or use a melody you generated. Set the amount and press Make variation. Each press starts again from the original, so it never drifts away. The selected traits steer what changes.

**Metalcore row.** Anthem lead (big chorus hook), Breakdown (low syncopated chugs), Pedal riff (melody over a muted low root), Industrial (driving synth pulse), Ethereal (high, wide, floating), Moody (sparse and off the beat), Shred run (fast scale sequences), Sickly sweet (cute and staccato with sour notes). Minor, Harmonic Minor and Phrygian suit them best.

**Call and response.** When it's on, Generate writes phrases in pairs. The call ends on an open note and leaves a gap; the response echoes the call's rhythm in a new register and resolves to the root. With an arpeggio on, the response is the arp in another octave. Phrases are 2 bars each from 8 bars up, 1 bar each for shorter melodies.

**Arp 3.** Draw in the bars. The bottom is a rest, 1 is the chord's root, and higher values climb the chord. Minus and plus set 2 to 8 steps.

**Hearing it.** There is a simple built-in preview sound. To play your own synth live, put it after Ditty on the same track and turn Preview volume down. Turn off "Play with DAW" once you have dragged the clip out, or you will hear it twice.

## Change it

- `Source/Engine.cpp` is the melody generator. Each trait is one line in `traits()`, so they are easy to tune.
- `Source/PluginProcessor.cpp` handles playback, MIDI files and project saving. `Source/PluginEditor.cpp` is the interface.
- Tests: configure with `-DDITTY_TESTS=ON`, then build `EngineTests` and `PluginTests`.

## Licences

Ditty uses JUCE 8, which is AGPLv3 or a commercial JUCE licence. Read the terms at juce.com before you sell or distribute it. The fonts (Fira Sans, Archivo Black) are under the SIL Open Font License.
