CXX = g++
CXXFLAGS = -std=c++17 -Wall -O2
COMMON = device.cpp cpu.cpp elf.cpp network.cpp
HEADERS = $(wildcard *.hpp)

all: emulator

emulator: main.cpp $(COMMON) $(HEADERS)
	$(CXX) $(CXXFLAGS) -o emulator main.cpp $(COMMON)

fuzz: fuzz.cpp $(COMMON) $(HEADERS)
	$(CXX) -std=c++17 -Wall -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined -o fuzz fuzz.cpp $(COMMON)

check: emulator
	./emulator firmware/rvtest.elf 0
	./emulator firmware/timer.elf 0
	./emulator firmware/hello.elf 0

clean:
	rm -f emulator fuzz
