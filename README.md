![](serialcli.png)

# SerialCLI

A running firmware is a black box. SerialCLI gives you a serial command line to inspect its state and change its behaviour while it runs.

## What you get

- Register case-insensitive commands to read state, change settings and trigger actions at runtime.
- Double quotes keep spaces in an argument: `wifi "My network"`. An argument that starts with a quote but has no closing quote is used as typed.
- Generated `help` output from the command table, with a title per project.
- No UART dependency and no heap allocation; buffers and the command table are compile-time sized.
- Runs on an AVR too. The AVR toolchain has no `std::function`, so the callbacks there are plain functions or lambdas without captures. The command names, the help texts and the title are in flash there: write them as `CLI_TEXT("state")`. On other platforms this macro changes nothing.

## Usage

The [`example-project`](example-project/src/main.cpp) sketch shows the full setup on a seeed_xiao_esp32c5: output callback, three commands and the feed loop.

## Demo

Try SerialCLI in your browser: <https://atoomnetmarc.github.io/SerialCLI/>

The browser demo runs the example project on an emulated ESP32-C5, with a serial console that you can type in. See [how it works](demo/README.md).

## Testing

Run `make test` to build and run the host tests with the system C++ compiler. Run `make test-avr` to check that the library compiles with `avr-g++`.

## License

[![License](https://img.shields.io/badge/License-Apache%202.0-blue.svg)](https://opensource.org/licenses/Apache-2.0)
