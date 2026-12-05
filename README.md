# Gauge

![Gauge watching the machine](screenshot.png)

Gauge is one window on the machine's load: the processor, the memory and the
network, read from `/proc` and refreshed every second while the window is
active. It follows the Omarchy theme and language, and stops reading when the
window is in the background or paused.

## Shortcuts

| Key   | Action                          |
| ----- | ------------------------------- |
| Space | Pause or resume the readings    |
| R     | Read again now                  |
| ?     | Show or hide the shortcuts      |
| Q     | Quit                            |

## Build

```sh
./bin/build
./bin/test
```

`cmake --install build --prefix ~/.local` puts the app in the launcher
(`Super + Space`) for this user.