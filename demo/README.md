# SerialCLI browser demo

This demo runs the [example project](../example-project/src/main.cpp) on an emulated ESP32-C5 in the browser. The page shows the XIAO ESP32-C5 board with its user LED and the serial console. The visitor installs nothing.

`www/demo.css` gives the page the look of [DevicePortal](https://github.com/atoomnetmarc/DevicePortal).

## Build and run

You need PlatformIO and curl. Python 3 serves the site.

```
./build.sh
python3 -m http.server -d dist
```

Open <http://localhost:8000>. The folder `dist` is a static site, so any web server can host it.

## How it works

| File                     | Purpose                                                                 |
| ------------------------ | ----------------------------------------------------------------------- |
| `build.sh`               | Builds the firmware, downloads the emulator and puts the site in `dist` |
| `www/main.js`            | Connects the page and the emulator                                      |
| `www/emulator-worker.js` | Runs the emulator in a web worker and reads the pin of the user LED     |
| `www/xiao.js`            | Draws the board and the user LED                                        |

The emulator is [esp-emu](https://github.com/espressif/esp-emulator) by Espressif (Apache-2.0). The firmware is the same as for the real board. PlatformIO downloads the SerialCLI library from GitHub, as `example-project/platformio.ini` tells it to, so the demo does not contain local changes to the library.

The serial console is the USB Serial/JTAG port of the ESP32-C5. The firmware echoes each command. The page sends a whole line at once.

The user LED is on GPIO27 and is active low. It is lit after the start, because the firmware makes the pin an output and does not set its level.

The firmware never sleeps, so the emulator has to calculate every instruction. On a computer that cannot do this in real time, the value of `uptime` runs slower than the clock on the wall.
