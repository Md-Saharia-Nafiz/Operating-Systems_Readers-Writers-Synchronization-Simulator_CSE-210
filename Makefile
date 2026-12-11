# Makefile for the Readers-Writers project (CSE 210)  --  needs g++ with C++20
CXX      = g++
CXXFLAGS = -Wall -Wextra -O2 -std=c++20 -pthread
TARGET   = rw

all: $(TARGET)

$(TARGET): Reader_Writer.cpp
	$(CXX) $(CXXFLAGS) -o $(TARGET) Reader_Writer.cpp

# Demo targets (fixed seed so runs are repeatable)
run: $(TARGET)       # normal run, readers-preference
	./$(TARGET) -p reader -r 3 -w 2 -t 8 -s 42

starve: $(TARGET)    # many readers -> writers starve
	./$(TARGET) -p reader -r 6 -w 2 -t 8 -s 42

writer: $(TARGET)    # writers-preference; many writers -> readers starve
	./$(TARGET) -p writer -r 3 -w 4 -t 8 -s 42

fair: $(TARGET)      # starvation-free (FIFO) solution, same load as starve
	./$(TARGET) -p fair -r 6 -w 2 -t 8 -s 42

race: $(TARGET)      # no synchronization -> race condition
	./$(TARGET) -p none -r 4 -w 3 -t 5 -s 42

clean:
	rm -f $(TARGET)

.PHONY: all run starve writer fair race clean
