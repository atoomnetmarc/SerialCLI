/*
 *
 * Copyright Marc Ketel
 * SPDX-License-Identifier: Apache-2.0
 *
 */

#pragma once

#include <stddef.h>

/* The AVR toolchain has no C++ standard library. */
#ifdef __AVR__
#include <avr/pgmspace.h>
#else
#include <functional>
#endif

/*
 * Text for a command name, a help text or the help title. On an AVR this text
 * is in flash, so that it takes no RAM. Use the macro inside a function.
 */
#ifdef __AVR__
#define CLI_TEXT(text) PSTR(text)
#else
#define CLI_TEXT(text) (text)
#endif

/*
 * Compile-time budget. Each project overrides these through build_flags so the
 * command table and the input buffer fit the target's RAM.
 */
#ifndef CLI_MAX_COMMANDS
#define CLI_MAX_COMMANDS 32
#endif

#ifndef CLI_INPUT_BUFFER_SIZE
#define CLI_INPUT_BUFFER_SIZE 256
#endif

namespace cli {
#ifdef __AVR__
    using CommandHandler = void (*)(int argc, char **argv);
    using OutputCallback = void (*)(const char *data, size_t len);
#else
    using CommandHandler = std::function<void(int argc, char **argv)>;
    using OutputCallback = std::function<void(const char *data, size_t len)>;
#endif

    /* On an AVR, name and help point to flash: use CLI_TEXT. */
    struct CommandDef {
        const char *name;
        CommandHandler handler;
        const char *help;
    };

    /*
     * Push-driven command line. The owner feeds received characters with
     * feed() and supplies an output callback; the class never touches a UART
     * itself and never blocks. Command names match without regard to ASCII
     * case.
     */
    class SerialCli {
    public:
        static constexpr size_t MAX_COMMANDS = CLI_MAX_COMMANDS;
        static constexpr size_t INPUT_BUFFER_SIZE = CLI_INPUT_BUFFER_SIZE;

        /* Construct the parser with an output callback and optional help title. On an AVR, the title points to flash. */
        explicit SerialCli(OutputCallback onOutput, const char *helpTitle = nullptr);

        /* Register a command, replacing an existing name; false on invalid input or a full table. */
        bool registerCommand(const CommandDef &cmd);

        /* Feed one received character into the parser. */
        void feed(char c);

        /* Write a NUL-terminated string through the output callback. */
        void write(const char *text);

        /* Write a printf-formatted string, truncated to the internal line buffer. */
        void writef(const char *format, ...) __attribute__((format(printf, 2, 3)));

        /* Return the number of registered commands. */
        size_t commandCount(void) const;

        /* Return the command at index, or nullptr when out of range. */
        const CommandDef *commandAt(size_t index) const;

    private:
        OutputCallback _onOutput;
        const char *_helpTitle;
        CommandDef _commands[MAX_COMMANDS] = {};
        size_t _commandCount = 0;
        char _buffer[INPUT_BUFFER_SIZE] = {};
        size_t _pos = 0;

        /* Dispatch a complete, mutable command line. */
        void dispatch(char *line);

        /* Write a CLI_TEXT string, and return its length. */
        size_t writeText(const char *text);

        /* Print the help header and one line per registered command. */
        void cmdHelp(int argc, char **argv);
    };
}
