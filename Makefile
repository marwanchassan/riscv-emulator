CXX = g++
CXXFLAGS = -std=c++17 -Wall -O2

COMMON = device.cpp cpu.cpp elf.cpp network.cpp

all: emulator tests

emulator: main.cpp $(COMMON)
	$(CXX) $(CXXFLAGS) -o emulator main.cpp $(COMMON)

tests: tests.cpp $(COMMON)
	$(CXX) $(CXXFLAGS) -o tests tests.cpp $(COMMON)

fuzz: fuzz.cpp $(COMMON)
	$(CXX) -std=c++17 -Wall -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined -o fuzz fuzz.cpp $(COMMON)

check: emulator
	./emulator firmware/rvtest.elf 0
	./emulator firmware/timer.elf 0
	./emulator firmware/hello.elf 0

clean:
	rm -f emulator tests