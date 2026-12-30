# Leveler — experimental VST3 prototype

A manual vocal-leveling effect for Ableton Live and other VST3 hosts.

## Build
GitHub Actions builds an Intel macOS VST3 for x86_64. Open the **Actions** tab and download the artifact named `Leveler-macOS-Intel-VST3` after a successful run.

## First prototype workflow
1. Insert Leveler on the vocal track.
2. Press **CAPTURE PASS**.
3. Start playback from the beginning and let the full vocal pass play.
4. Stop the transport. The waveform is captured.
5. Drag across the waveform to select a time range. Drag vertically to set its gain, from -24 dB at the bottom to +12 dB at the top.
6. Play the track again to hear the captured pass with the manual gain regions applied.

## Prototype limitations
- Captured audio is held in plugin memory and is not saved into the Ableton project. Re-capture after reopening a project.
- Capture is limited to 180 seconds.
- This is an early prototype: test on a duplicate track and keep the original vocal recording untouched.
- The first version uses 256 fixed gain regions rather than editable clip boundaries or fades.
