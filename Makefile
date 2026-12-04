CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2

cpu: cpu.cpp
	$(CXX) $(CXXFLAGS) -o $@ $<

run: cpu
	./cpu fibonacci.asm
	./cpu multiply.asm

clean:
	rm -f cpu
