# MirthMancer Protocol V1

## Controller Map

[controls.json](../app/controls.json) defines the patch names, parameter order, maximum values and all 48 defaults. [The converter](../tools/art.py) produces the corresponding C header at build time. Send ordinary MIDI notes on channel 1 to latch a pad, or channel 2 to play and release organ notes. Channel 14 control changes use status byte `BD` in hexadecimal. The table uses decimal controller and data values. Reserve channel 16 messages 112 and 113 for external displays.

| CC | Meaning |
| --- | --- |
| 0–2, 3–5 | Pad and organ endpoints A, B (0–5), then blend (0–100) |
| 6, 7, 8 | Upper mode 0–2, scene 0–5 and automatic scene selection 0–1 |
| 9–12 | Reactive, rhythmic, compositional and conversational amount, each 0–100 |
| 13, 14 | Timing 0–2 (pause, continue, next cue) and default break 0–2 (suspend, dissolve, freeze) |
| 15, 16 | BPM minus 40 and swing percent 0–50 |
| 17–18 | Pad and organ pattern lengths 1–64 |
| 19–23 | Pad and organ gain 0–100, patterns enabled, Listen and key offset 0–11 |
| 24–47 | Six consecutive groups of four visual levels, each 0–100 in pad, organ, pulse, voice order |
| 50–55 | Set lane, zero-based index, pitch, gate percent, shift plus 45, then write with velocity. Zero velocity disables the step. |
| 60 | Command as listed below |
| 61, 62, 63 | Commit a fresh voice intensity (0–100), set stress for the next intensity, or report source loss |
| 64, 65 | Establish a session and identify the session of subsequent cues |
| 66, 67 | Open or request save to user slot 0–7 while stopped. Replacing a saved slot requires a second request. |
| 68 | Read a simulator-provided scratch score after stopping. This leaves the editor dirty. |
| 69–71 | Optional cue timestamp in milliseconds, least significant seven bits first, wrapping after 21 bits |
| 123 | Stop immediately |

The CC 60 commands in order from 0 through 12 are Play, Stop, End, Suspend, Dissolve, Freeze, Resume, Arm, Record, Undo, New, Advance and Disarm. Space commands across scans. Stop takes precedence over a pending action. End fades for 1.6 seconds. The next Play restarts the arrangement. A new manual note can also begin a new free performance.

A host sets a new session at Play. Send 65, 69, 70, 71, 62, 61 in that order for each cue. Send healthy silence as zero at the same rate. The reference interval is 40 ms. Different sessions and older timestamps are ignored. A gap over 320 ms or CC 63 cancels voice-driven actions and drops the arm latch. Returning levels may animate the display. Send Arm deliberately and supply fresh speech for music. Never send a recording in these messages. [cues.py](../tests/cues.py) emits a deterministic host script.

## MMC1 Score

Each file is exactly 14,980 bytes. All multibyte fields are little-endian. The host rejects unsupported versions, decreasing event times and out-of-range values. Reserved bytes and unused records should be zeroed on creation.

| Offset | Structure |
| --- | --- |
| 0 | Four ASCII bytes MMC1 |
| 4, 8, 12 | Unsigned 32-bit composition ID, revision and duration in ms (up to 3,600,000) |
| 16, 18 | Unsigned 16-bit event count (0–1,200) and reserved field |
| 20 | 48 controller bytes, indexed by CC number |
| 68 | Pad then organ, 64 steps each. Each step has unsigned byte pitch, velocity, gate and signed byte shift from −45 to +45. |
| 580 | 1,200 fixed 12-byte event records. Use only the count declared above. |

An event contains an unsigned 32-bit onset in ms, unsigned 16-bit duration in ms, four unsigned bytes for kind, note, strength and ownership, then an unsigned 16-bit phrase ID. Kind 0 latches a pad when duration is zero. Kind 1 strikes an organ note. Kind 2 writes a controller using note as ID and strength as value. Kind 3 marks a section. Kind 4 releases the pad. Kind 5 carries compact speech timing using note for stress and strength for level. The rhythmic grid uses an independent index per lane and a shared clock. A sixteenth lasts 15,000 divided by BPM in ms.

Ownership 0 indicates the performer or score. Ownership 1 keeps the actual generated note. Ownership 2 leaves that generated event available for editing but skips playback so a new response can take its place. A kept event suppresses new generation for its phrase and instrument, independent of its edited onset. A live voice stream overrides embedded cues while fresh.

## Storage and Recovery

Eight named project files, 01.mmc through 08.mmc, use [SDK companion services](https://github.com/tidelands/fm1-base/blob/7bc43d485ee4bc3e2735f05beab88d5e897e4940/docs/COMPANION.md). Each occupies a pair of 16 KiB sectors starting at offset `0x97000 + 0x8000 * slot`. The 32-byte header stores the sequence and CRC values. A new complete copy becomes current only after verification. Upload staging, edit memory and undo storage are separate. Save locally and stop playback before attempting exchange.

Simulators may stage a CRC-32 followed by one MMC1 file at virtual offset `0xD7000` and send CC 68. The firmware only reads this window. External tools must use the named companion files on actual equipment. The panel calibration region starts at `0xDC000`. Do not transfer full flash images as projects.

The SDK host tests simulate disconnection during upload and a subsequent resume. They cannot establish electrical power-loss behavior, physical flash life or hardware compatibility.
