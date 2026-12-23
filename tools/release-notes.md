**TODO: one or two sentences: what is this release about?**

## What's new in {{version}}

- **TODO.** What changed, in words a grown-up without the code understands.
- Unchanged: TODO.

## Upgrading from {{since}}

**TODO: does the upgrade keep the pets? Say how that was checked. If the saves changed, also correct the table and "Upgrade flash" below.**

## Install

**The easy way:** open [the website](https://benvanmierloo.github.io/imagibuddy/#install) in Chrome or Edge on a computer. It always installs the latest release.

**By hand:** both files are the gift build: every animal's art is compiled in, and there are no Wi-Fi details or other personal settings inside. Use [esptool](https://docs.espressif.com/projects/esptool/), or a browser flasher such as [ESP Web Tools](https://esphome.github.io/esp-web-tools/) or [Adafruit's ESPTool](https://adafruit.github.io/Adafruit_WebSerial_ESPTool/).

| File | For | Flash at | Keeps the pets and settings? |
|---|---|---|---|
| `{{new}}` | a new board, or a fresh start | `0x0` | **No**, it wipes them |
| `{{update}}` | a board that already runs ImagiBuddy | `0x10000` | **Yes** |

### Clean flash (new board)

The full image: bootloader, partition table and firmware in one file. Afterwards the board starts in first-time setup.

```sh
esptool --chip esp32 erase-flash
esptool --chip esp32 write-flash 0x0 {{new}}
```

In a browser flasher: erase, then write the file at offset `0`.

Even without the erase, this file wipes the pets and settings, because it overwrites the part of the flash where they are stored.

### Upgrade flash (keep the pets)

The firmware only. It leaves the saved pets and settings alone. **Don't erase first.**

```sh
esptool --chip esp32 write-flash 0x10000 {{update}}
```

In a browser flasher: write the file at offset `0x10000`, with no erase.

This works on a board already flashed with ImagiBuddy's partition table (1.0.0, or any build since the move to `max_app_4MB`). If you're not sure, or the board doesn't start after the upgrade, do a clean flash.

If the flasher can't connect, hold BOOT while it connects. Never hold BOOT while switching the board on for normal use: that starts download mode.

SHA-256:
- `{{new}}`: `{{new_sha256}}`
- `{{update}}`: `{{update_sha256}}`

### Or build from source

With PlatformIO and bun: `bun erase && bun upload:gift` for a clean flash, or `bun upload:gift` alone to upgrade and keep the pets. See the [README](https://github.com/{{repo}}/blob/v{{version}}/README.md) for hardware, battery and commands, and [the game logic](https://github.com/{{repo}}/blob/v{{version}}/docs/game-logic.md) for every rule.

**Full changelog:** [v{{since}}...v{{version}}](https://github.com/{{repo}}/compare/v{{since}}...v{{version}})

## Credits

ImagiBuddy started as a fork of Elliot Boney's [Giraffegotchi](https://github.com/elliotboney/giraffegotchi).
