CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Werror

build/test_serial_cli: test/test_serial_cli.cpp src/SerialCli.cpp src/SerialCli.h
	mkdir -p build
	$(CXX) $(CXXFLAGS) -I src test/test_serial_cli.cpp src/SerialCli.cpp -o $@

.PHONY: test test-avr clean
test: build/test_serial_cli
	./build/test_serial_cli

test-avr:
	avr-g++ -mmcu=atmega328p -Os -std=c++17 -Wall -Wextra -Werror -fsyntax-only src/SerialCli.cpp

clean:
	rm -rf build
