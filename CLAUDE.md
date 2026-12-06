# CLAUDE.md — orientation for Claude Code

You are working on **Claude Pocket**, firmware for the **M5Stack Cardputer
ADV** that turns the device into a voice assistant talking to the Anthropic
and OpenAI APIs.

**Read [`docs/SPEC.md`](docs/SPEC.md) first** — it carries both the original
brief and the implementation notes (§12) that explain the non-obvious
decisions in this codebase.

## Helping someone set up their device

This repo is a DNZ (De Nieuwe Zaak) Christmas gift. Many people opening it
are **not developers** and want their Cardputer working. If the user asks to
set up, build, flash or "get this running", follow the **Setup steps** in
[`README-DNZ.md`](README-DNZ.md) and explain each step in plain language.

Rules for that flow:

- **Never ask for API keys or Wi-Fi passwords in the chat**, and never print
  `firmware/config.h`. Copy `config.example.h` → `config.h`, open it for the
  user (`open` on macOS, `start` on Windows, or name the path), tell them
  which lines to fill in (keys come from Keeper), and wait for "done".
- Check the result without printing the keys, e.g.
  `grep -c 'replace-me' firmware/config.h` must be `0`, plus a length or
  prefix check (`sk-ant-`, `sk-`).
- Install PlatformIO Core if `pio` is missing (`brew install platformio` on
  macOS, otherwise `python3 -m pip install --user platformio`; fall back to
  `python3 -m platformio` if `pio` isn't on PATH).
- Find the port with `pio device list` (macOS: `/dev/cu.usbmodem*`), then
  `cd firmware && pio run -t upload`. If no port shows up, walk them through
  a data cable check and download mode (hold G0, tap RST, release G0).
- Never commit `config.h`, and don't commit or push anything unless asked.
- Finish by pointing them at "First use on the device" and "Wi-Fi tips" in
  `README-DNZ.md` (2.4 GHz only, no enterprise or captive-portal Wi-Fi).

Quick orientation:

- **Board:** Cardputer ADV, ESP32-S3FN8 (StampS3A), **no PSRAM** (the main
  memory constraint — see SPEC §12.2).
- **Stack:** Arduino/C++ with M5Unified / M5GFX / M5Cardputer on
  `arduino-esp32 2.0.x` via `platformio.ini`. Do not try to upgrade to
  arduino-esp32 3.x — SPEC §12.1 explains why.
- **Pipeline:** Whisper (`gpt-4o-mini-transcribe`) → `claude-sonnet-4-6` →
  OpenAI TTS (`gpt-4o-mini-tts`, PCM). Mic samples and TTS audio both
  pass through LittleFS files rather than living in RAM.
- **Budgets** (set together so the UX feels symmetric): 30 s recording, 2.5 s
  VAD silence, `CLAUDE_MAX_TOKENS = 120` ≈ 30 s of speech, 1.5 MB
  LittleFS partition fits the resulting TTS body.
- **Look:** Anthropic brand palette (Ivory `#faf9f5`, Orange `#d97757`,
  Dark `#141413`); animated Claude spark on every state. See SPEC §7.
- **Secrets:** keys live in `firmware/config.h` (copy of
  `config.example.h`); **`config.h` is git-ignored** — never commit it.

## Current state

All shipping milestones (M0 – M6) are implemented under `firmware/src/`:
launcher, status bar, Snake (with difficulty menu), Settings (Wi-Fi
scanner, BT toggle, volume), the full Pocket voice pipeline with VAD,
auto-speak, conversation history, and animated spark across every state.

Open work:

- **Claude Buddy** entry is still a stub; the BLE companion lives in the
  MicroPython buddy bundle and hasn't been ported yet.
- **Wake word (M7)** — needs a custom "Claude" ESP-SR WakeNet model,
  not started.
- TLS currently uses `setInsecure()`. For a public deployment, pin a root
  CA bundle and verify certificates.
