# MirthMancer

Build a playable FM-1 for improvised poetry. Keep one C implementation for device, host and browser. This repository must build from a clean checkout using only public inputs. Never depend on sibling repositories, unpublished headers, user paths, credentials or an external editor.

## Where to Work

- `app/` holds the entry point, panel, score, audio and 240 × 240 display. Keep the FM-1 update loader and panel calibration intact. Use the pinned SDK interfaces in `.sdk/base/include/plat.h`. Do not edit the cache.
- `assets/` contains original artwork. Edit the conversion in `tools/`, never the generated pixels. Keep attribution separate from code licensing.
- Keep external hosts compatible. Document controller numbers, ranges, defaults and file format changes. Preserve existing IDs. Never reuse channel 16 CC 112–113. Add playback fixtures in `tests/` for new events. Keep optional inputs optional.
- Preserve timing across key releases, editing and scene changes. Keep the audio path bounded. Avoid allocation, storage writes, unbounded loops or display work in the audio callback. Measure package size, RAM and peak audio load before making device claims.

## Before Handing Off

Run `./build.sh test`, `./build.sh web` and `./build.sh package` as described in README. The device artifact is `app/build/mirthmancer.fwsc`. Check the generated firmware.json and public card against actual behavior. Distinguish source simulation from a package boot and real hardware. Do not flash, restore, publish, include device data or send a release automatically. Keep working notes in ignored .agents/ and standalone contributor docs in the README or docs/.

## Extension Points and Checks

- Start with [the control manifest](app/controls.json) and [score protocol](docs/Protocol.md). The SDK unity build includes audio.h, performance.h, panel.h and display.h through app.c. Keep C helpers prefixed with mm_. The SDK supplies a freestanding device environment. Use single-precision constants and fastmath.h. A successful host build does not check the device linker.
- The controller manifest is the public reference. Preserve array order for v1. Keep the device file layout fixed at 14,980 bytes and test any format migration before accepting files. Account for the alternating slot copies and calibration area. Never use a physical dump to test exchange.
- Add simulator scripts under tests/ and run `./build.sh test`. Check `./build.sh preview` at 127.0.0.1:5187/emu/ and `./build.sh package`. Read app/build/sizes.json, confirm the ID and report the SHA-256 digest. Keep generated screenshots in docs/ only when they are intended examples. Leave build outputs and toolchains ignored.
