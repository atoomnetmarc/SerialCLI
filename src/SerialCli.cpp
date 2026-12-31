/*
 *
 * Copyright Marc Ketel
 * SPDX-License-Identifier: Apache-2.0
 *
 */

#include "SerialCli.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#ifndef __AVR__
#include <strings.h>
#endif

namespace cli {
    /* Read one character of a CLI_TEXT string. */
    static char readText(const char *text) {
#ifdef __AVR__
        return pgm_read_byte(text);
#else
        return *text;
#endif
    }

    /* Compare a string with a CLI_TEXT string without regard to ASCII case. */
    static bool isText(const char *string, const char *text) {
#ifdef __AVR__
        return strcasecmp_P(string, text) == 0;
#else
        return strcasecmp(string, text) == 0;
#endif
    }

    /* Compare two CLI_TEXT strings without regard to ASCII case. */
    static bool isSameText(const char *a, const char *b) {
        while (tolower(readText(a)) == tolower(readText(b))) {
            if (readText(a) == '\0') {
                return true;
            }
            a++;
            b++;
        }
        return false;
    }

    SerialCli::SerialCli(OutputCallback onOutput, const char *helpTitle)
        : _onOutput(onOutput), _helpTitle(helpTitle) {
        if (!_onOutput) {
            _onOutput = [](const char *data, size_t len) {
                (void)data;
                (void)len;
            };
        }

        _buffer[0] = '\0';
    }

    bool SerialCli::registerCommand(const CommandDef &cmd) {
        if (cmd.name == nullptr || readText(cmd.name) == '\0' || !cmd.handler) {
            return false;
        }

        /* Re-registering a name replaces the earlier definition. */
        for (size_t i = 0; i < _commandCount; ++i) {
            if (isSameText(_commands[i].name, cmd.name)) {
                _commands[i] = cmd;
                return true;
            }
        }

        if (_commandCount >= MAX_COMMANDS) {
            return false;
        }

        _commands[_commandCount++] = cmd;
        return true;
    }

    void SerialCli::feed(char c) {
        if (c == 0x7F || c == '\b') {
            if (_pos > 0) {
                _pos--;
                _onOutput("\b \b", 3);
            }
            return;
        }

        if (c == '\n' || c == '\r') {
            /* '\r\n' dispatches once: the second terminator finds an empty buffer. */
            if (_pos > 0) {
                _buffer[_pos] = '\0';
                _pos = 0;
                _onOutput("\r\n", 2);
                dispatch(_buffer);
            }
            return;
        }

        if (_pos < INPUT_BUFFER_SIZE - 1) {
            _buffer[_pos++] = c;
            _onOutput(&c, 1);
        }
        /* Buffer full: drop the character, never overflow. */
    }

    void SerialCli::dispatch(char *line) {
        line += strspn(line, " ");

        if (*line == '\0') {
            return;
        }

        /*
         * Tokenize in place. The line buffer is not needed after dispatch, so
         * this costs no extra stack on the SAMD21.
         */
        constexpr size_t MAX_ARGS = 16;
        char *argv[MAX_ARGS] = {};
        int argc = 0;

        char *p = line;
        while (*p != '\0' && argc < static_cast<int>(MAX_ARGS)) {
            p += strspn(p, " ");
            if (*p == '\0') {
                break;
            }

            /* A quoted argument ends at a quote before a space or the line end. */
            if (*p == '"') {
                char *end = p + 1;
                while ((end = strchr(end, '"')) != nullptr && end[1] != ' ' && end[1] != '\0') {
                    end++;
                }
                if (end != nullptr) {
                    *end = '\0';
                    argv[argc++] = p + 1;
                    p = end + 1;
                    continue;
                }
            }

            argv[argc++] = p;
            p += strcspn(p, " ");
            if (*p == ' ') {
                *p++ = '\0';
            }
        }

        if (argc == 0) {
            return;
        }

        if (isText(argv[0], CLI_TEXT("help"))) {
            cmdHelp(argc, argv);
            return;
        }

        for (size_t i = 0; i < _commandCount; ++i) {
            if (isText(argv[0], _commands[i].name)) {
                _commands[i].handler(argc, argv);
                return;
            }
        }

        writeText(CLI_TEXT("Unknown command: '"));
        write(argv[0]);
        writeText(CLI_TEXT("'. Try 'help'.\r\n"));
    }

    size_t SerialCli::writeText(const char *text) {
#ifdef __AVR__
        size_t len = 0;
        for (char c; (c = readText(text + len)) != '\0'; ++len) {
            _onOutput(&c, 1);
        }
        return len;
#else
        write(text);
        return strlen(text);
#endif
    }

    void SerialCli::write(const char *text) {
        if (text == nullptr) {
            return;
        }

        _onOutput(text, strlen(text));
    }

    void SerialCli::writef(const char *format, ...) {
        char line[160];

        va_list args;
        va_start(args, format);
        int len = vsnprintf(line, sizeof(line), format, args);
        va_end(args);

        if (len <= 0) {
            return;
        }

        /* vsnprintf returns the length without truncation. */
        _onOutput(line, strlen(line));
    }

    size_t SerialCli::commandCount(void) const {
        return _commandCount;
    }

    const CommandDef *SerialCli::commandAt(size_t index) const {
        if (index >= _commandCount) {
            return nullptr;
        }

        return &_commands[index];
    }

    void SerialCli::cmdHelp([[maybe_unused]] int argc, [[maybe_unused]] char **argv) {
        constexpr size_t NAME_WIDTH = 18;

        writeText(CLI_TEXT("=== "));
        writeText(_helpTitle != nullptr ? _helpTitle : CLI_TEXT("Serial commands"));
        writeText(CLI_TEXT(" ===\r\n"));

        for (size_t i = 0; i < _commandCount; ++i) {
            writeText(CLI_TEXT("  "));
            for (size_t len = writeText(_commands[i].name); len < NAME_WIDTH; ++len) {
                writeText(CLI_TEXT(" "));
            }
            writeText(CLI_TEXT(" "));
            if (_commands[i].help != nullptr) {
                writeText(_commands[i].help);
            }
            writeText(CLI_TEXT("\r\n"));
        }
    }
}
