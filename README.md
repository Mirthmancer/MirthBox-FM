# MirthMancer

MirthBox-FM contains a development firmware for the M-VAVE FM-1. It accompanies improvised poetry with a sustained synth pad, a playable techno organ, two repeating patterns and a recorder. Six scenes animate Mirthmancer’s artwork on the LCD.

![MirthMancer sigil on the simulated 240 by 240 FM-1 display](docs/sigil.png) ![Held chord and upper-row accent on the same display](docs/chord.png)

This is a local development build. The host simulator, browser preview and device package share the app under [app/](app/). A physical installation, recovery and release have yet to be verified.

## First Preview

Clone the repository and open a terminal in its root. Use Python 3.12 or newer with venv and pip, Bash, curl, a C compiler and an internet connection for setup. macOS and x86-64 Linux are the intended build platforms. Downloads stay in ignored directories. The browser build uses the SDK’s pinned Zig.

```sh
./build.sh preview
```

Open [the local preview](http://127.0.0.1:5187/emu/) and choose **Switch on**. Start with the volume low. Tap a lower key and release it. The chord continues. Play short upper-key accents, turn KNOB1 to blend the pad, then turn PRESETS to see the eye or the spiral. Press PLAY/STOP to silence a held chord. Use Ctrl-C in the terminal to finish. An optional fm1-reader checkout adds a synthesized screen reader voice. The instrument runs without it.

## Performance Controls

| Control | On Stage |
| --- | --- |
| Lower row | Latch one of 16 harmonies. The next press replaces the pad. |
| Upper row | Add organ extensions, timed chord stabs or independent scale notes. OCT− and OCT+ change the mapping for the next press. |
| KNOB1, KNOB2 | Morph the pad and organ respectively. |
| KNOB3, KNOB4 | Set response to voice intensity and the amount of musical reply. |
| SELECT, ALGORITHM | Select a parameter and change its value. These include both sound pairs, levels, tempo offset from 40 BPM, swing, transposition, timing and automatic behavior. |
| PRESETS | Select Sigil, Invocation, Oculus, Vortex, Florilegium or Constellation. |
| FX, ENV, LFO | Suspend, Dissolve or Freeze. Repeat the same button to resume. HOME plus FX uses the saved Caesura. |
| ARP | Resume a break, arm speech following or, once armed, cue the next section and a response. |
| PLAY/STOP | Start the score when silent. Stop playback, a sounding instrument or an active break immediately. |
| SEL | Fade out over 1.6 seconds and cancel queued replies. |
| HOME | Return to the stage from an editor. |

Choose Strings, Breath, Choir, Glass, Drone or Pulse for each pad endpoint. Choose House, Dub, Crystal, Cathedral, Rotary or Industrial for each organ endpoint. The engines share the stereo output and delay. Freeze uses the recent instrument mix only. Try Pulse with repeated upper-key taps.

Set any of **Reactive**, **Rhythmic**, **Compose** and **Answer** to zero to remove that contribution. Reactivity makes room under loud words. Repeated stresses can add accents. Composition can change the pad at phrase boundaries. A gap in healthy speech can invite a short answer. Use the Listen setting or ARP to arm. An external cue source or embedded timing events can drive the voice path. Unplugging a cue source cancels its replies. Returning input can light the eye immediately. Re-arm before expecting music. A muted source that continues sending silent frames can resemble a deliberate pause.

Choose **Pause** to hold the score clock, **Continue** to skip intervening attacks or **Next cue** to jump to a later section marker. A marker resets both patterns. Add a later marker before relying on a jump. The audio effect and timing policy are separate.

## Composition and Editing

- Press GLO and turn SELECT. Positions 1–8 are writable. Position 9 starts a blank score. Positions 10 and 11 open studies. ARP opens your selection. Press SAVE while stopped to write the selected user slot. Repeat when asked to confirm replacing an existing version or discarding edits. An asterisk indicates unsaved work. Virtual flash is temporary. Export important work through a compatible host before closing it.
- Press REC, perform and press REC again. Each take adds timed events. Manually played events and generated responses remain separately editable. The recorder stores gestures and notes. It does not sample the microphone. Capacity is 1,200 events per slot. Dense speech cues count against this limit.
- Press SEQ. ALGORITHM switches between pad and organ. PRESETS changes the current loop length from 1 to 64 steps. OCT− and OCT+ page through 16 steps at a time. Toggle a step with the lower row, focus it with SELECT and use the four knobs for pitch, strength, gate and timing offset. ARP toggles both patterns. Both follow one sixteenth-note clock. A zero pad gate latches and organ pitch zero follows the pad an octave up. Use PLAY to audition.
- Press EDIT once for events. OCT switches layers, ALGORITHM steps by phrase and SELECT by event. PRESETS moves by whole seconds. The knobs edit onset, duration, pitch or parameter ID, and strength. ARP auditions. ENV sets a generated part for that phrase to keep or regenerate. Regeneration needs a new trigger, such as a marker or fresh vocal cues. LFO inserts a marker at the passage start.
- Press EDIT again to replace a passage. SELECT and PRESETS set the start and end by seconds. KNOB1 and KNOB2 fine-tune them. Choose the layer with OCT. REC replaces attacks beginning inside that interval. Notes starting before the passage stay in the score. FX undoes one edit in the sequencer, events or passage editor while stopped.
- A third EDIT opens the scene mixer. Choose a scene with PRESETS and adjust its pad, organ, pulse and voice levels with KNOB1–4. A fourth EDIT returns to the stage. Set Transitions on to follow section changes.

## First Contribution

In [app/controls.json](app/controls.json), change the first element of `defaults` from 0 to 3 to hear Glass on the next boot. To change only the default flower response, adjust element 25 from 80 toward 100. Run the preview again. Keep the supplied defaults when contributing an unrelated change.

The synthesis tables are in [app/audio.h](app/audio.h). Control routing lives in [app/panel.h](app/panel.h). Timing and responses live in [app/performance.h](app/performance.h). [app/display.h](app/display.h) draws the scenes in two LCD strips. Change the source or generator and rebuild. Generated headers and downloaded dependencies are disposable.

```sh
./build.sh test
./build.sh web
./build.sh package
```

Tests drive the host simulator, compare the card capture and send full and interrupted transfers through the SDK’s simulated companion. The browser output is under `app/build/emu/`. [Protocol.md](docs/Protocol.md) describes the controller and file interfaces. For a reproducible issue, include the source revision, target and shortest panel sequence. Keep personal recordings and device identifiers private.

## Device Package

The package build uses JieLi’s Linux compiler. On macOS, start Docker or Podman first. The SDK checks memory usage and builds the update loader. Inspect `app/build/sizes.json` and compute the digest of `app/build/mirthmancer.fwsc` using `shasum -a 256`. Nothing in the build installs firmware. If the compiler mirror is unavailable, a previously downloaded archive matching the JieLi filename and SHA-256 in `.sdk/base/tools/toolchain.lock` may be placed in `.sdk/base/.toolchain/downloads/` after the first host build. The setup script verifies the archive on use. The DEV ID `FM-1_76400` is shared across builds. Identify a specific package by its digest.

The pinned sources are [fm1-base](https://github.com/tidelands/fm1-base/tree/7bc43d485ee4bc3e2735f05beab88d5e897e4940) and [felucca-bsp](https://github.com/hugelton/felucca-bsp/tree/e2b245b032017b5978aca1dcdffe2be7933d0f48). [tools/bootstrap.py](tools/bootstrap.py) records the exact sources and checksums of three AC79 packaging inputs. Bluetooth and Wi-Fi are disabled. Review the [upstream notices](https://github.com/tidelands/fm1-base/blob/7bc43d485ee4bc3e2735f05beab88d5e897e4940/LICENSING.md) before distributing a build.

## Fork and Release Checklist

1. Keep the [GPLv3 license](LICENSE) and upstream notices. The synth sounds are generated from code. The two pattern studies are included as editable examples. No sample packs or voice recordings are bundled.
2. The six PNGs in `assets/` were supplied for Mirthmancer’s identity. Confirm permission to redistribute the art, name and derived screenshots separately before publication. Forks should replace the images and branding. Preserve filenames or update [tools/art.py](tools/art.py).
3. Choose a fresh product identity and check for collisions. Update app.h, fm1.toml, USB strings, repository URLs, the host executable name in build.sh and tests, the words file and the listing. Capture a new native screen for docs/sigil.png.
4. Rebuild in a clean checkout. Check the SDK-generated firmware.json and the separate [Hub card](fmhub.json). Verify the source tag, version, checksum and loader. Follow the [Hub maker reference](https://thefirmwarehub.com/kb/) and [submission guide](https://thefirmwarehub.com/submit/).
5. With explicit owner approval and verified backups, document physical installation from V15 and another firmware and a successful exit from this candidate. Check the real panel, storage, signal levels, audio load and restoration separately. Only then consider a tagged release asset, ownership verification and submission. CI performs builds and tests only.
