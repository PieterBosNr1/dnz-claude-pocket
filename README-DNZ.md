# Claude Pocket: DNZ setup 🎄

Happy holidays from **De Nieuwe Zaak**! Your M5Stack Cardputer ADV turns
into a pocket voice assistant: press OK, speak, and Claude answers out loud.

This page gets it running in about 15 minutes. The easiest route is to let
**Claude Code** do the work for you.

---

## What you need

- The **Cardputer ADV** and a **USB-C data cable** (some charge-only cables
  won't work).
- A Mac, Windows or Linux computer with **[Claude Code](https://claude.com/claude-code)**
  installed.
- The **two API keys** (Anthropic + OpenAI). Pieter shares these with you
  through **Keeper**. Keep them there; don't paste them in Slack, mail or a
  chat with Claude.
- A **2.4 GHz Wi-Fi network** (see the [Wi-Fi tips](#wi-fi-tips) below).

---

## Option A: let Claude Code set it up (recommended)

1. Plug the Cardputer into your computer with the USB-C cable and switch it on.
2. Open a terminal in a folder where you want the project, start `claude`,
   and paste this prompt:

```text
Set up my M5Stack Cardputer ADV with the Claude Pocket firmware from
https://github.com/PieterBosNr1/dnz-claude-pocket.

Clone the repository here if it isn't already, then follow README-DNZ.md
("Setup steps") from start to finish: install PlatformIO if needed, create
firmware/config.h from the example, build, and flash the device.

Never ask me to paste API keys or Wi-Fi passwords into this chat. Create
config.h, open it for me, tell me exactly which lines to fill in (I have
the keys in Keeper), and wait until I say I'm done. Then check that the
placeholders are gone without printing the keys.

Explain each step briefly in plain language. I'm not necessarily a developer.
```

3. Claude installs the tools, prepares the config file and pauses. Fill in
   the two keys from Keeper (and optionally your Wi-Fi), save the file, and
   tell Claude you're done.
4. Claude builds and flashes the firmware. When the Cardputer restarts, you
   see the Claude menu. Continue at [First use](#first-use-on-the-device).

---

## Option B: do it yourself

### Setup steps

These are the steps Claude Code follows too.

**1. Get the code**

```bash
git clone https://github.com/PieterBosNr1/dnz-claude-pocket.git
cd dnz-claude-pocket
```

**2. Install PlatformIO Core** (the build and flash tool, command `pio`)

- macOS: `brew install platformio`
- Windows / Linux: install Python 3, then `python3 -m pip install --user platformio`
  (on Windows use `py -m pip install --user platformio`)

Check it with `pio --version`. If `pio` isn't found after a pip install, use
`python3 -m platformio` in its place.

**3. Create your config file**

```bash
cp firmware/config.example.h firmware/config.h
```

Open `firmware/config.h` and fill in:

| Line | What to put there |
| --- | --- |
| `ANTHROPIC_API_KEY` | The Anthropic key from Keeper (starts with `sk-ant-`) |
| `OPENAI_API_KEY` | The OpenAI key from Keeper (starts with `sk-`) |
| `DEFAULT_WIFI_SSID` / `DEFAULT_WIFI_PASS` | *Optional.* Your own Wi-Fi name and password. You can also leave these empty and pick a network on the device. |

Keep the quotes around each value. `config.h` is ignored by git, so your
keys never end up on GitHub. **Never commit this file.**

**4. Build and flash**

```bash
cd firmware
pio run -t upload
```

The first build takes a few minutes because PlatformIO downloads the ESP32
toolchain and libraries. After that it's under a minute. When you see
`SUCCESS`, the Cardputer restarts with the new firmware.

**5. (Optional) Watch the logs**

```bash
pio device monitor
```

Press `Ctrl+C` to stop. Handy when something doesn't work.

---

## First use on the device

- **Navigate:** `;` = up, `.` = down (or `W` / `S`). **OK / Enter** opens an item.
- **Wi-Fi:** if you didn't put Wi-Fi in `config.h`, go to **Settings → Wi-Fi**,
  pick your network and type the password. The device remembers it.
- **Talk to Claude:** open **Claude Pocket**, press OK, speak, and wait. It
  notices when you stop talking and answers out loud.
- Also try **Translator**, **Weather**, **Radio**, **Snake** and **Orbit Fighter**.

## Wi-Fi tips

- The Cardputer only works on **2.4 GHz** Wi-Fi, not 5 GHz. Most home
  routers broadcast both. If your network doesn't show up, look for a
  2.4 GHz or "guest" variant.
- Networks that ask for a **username and password** (company or "enterprise"
  Wi-Fi) or a **login page in the browser** (hotels, trains) won't work.
- **Phone hotspot** is the easiest fallback. On an iPhone, turn on
  *Personal Hotspot → Maximize Compatibility* to force 2.4 GHz.

## Troubleshooting

| Problem | Fix |
| --- | --- |
| No serial port found / upload fails to connect | Try another USB-C cable (data, not charge-only) and another USB port. If that fails, put the device in download mode: hold **G0** on the back, press and release **RST**, release **G0**, and upload again. |
| `fatal error: ../config.h: No such file` | You skipped step 3: copy `config.example.h` to `config.h`. |
| Claude Pocket shows an authentication / 401 error | A key is wrong or still the placeholder. Copy it again from Keeper, check the quotes, flash again. |
| Wi-Fi won't connect | See [Wi-Fi tips](#wi-fi-tips). |
| Something else | Run `pio device monitor`, reproduce the problem, and paste the log into Claude Code. **Check that the log contains no keys before sharing it with anyone.** |

---

More about how the firmware works: [`README.md`](README.md) and
[`docs/SPEC.md`](docs/SPEC.md). Original project by
[Christian (Nachtfux)](https://github.com/Nachtfux/claude-pocket), MIT licensed.
