CXX = g++
CXXFLAGS = -std=c++17 -Wall -O2

COMMON = device.cpp cpu.cpp elf.cpp network.cpp

all: emulator tests

emulator: main.cpp $(COMMON)
	$(CXX) $(CXXFLAGS) -o emulator main.cpp $(COMMON)

tests: tests.cpp $(COMMON)
	$(CXX) $(CXXFLAGS) -o tests tests.cpp $(COMMON)

clean:
	rm -f emulator tests