CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2
INCLUDES  = -I../src

test-philox: test-philox.cpp ../src/philox.h
	$(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ $< -lm

test-solver-sde: test-solver-sde.cpp ../src/solvers/solver-sde.h ../src/solvers/solver-interface.h ../src/philox.h
	$(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ $<

test-lrc-words: test-lrc-words.cpp ../src/lrc-words.h ../src/lrc-alignment.h
	$(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ $<

clean:
	rm -f test-philox test-solver-sde test-lrc-words philox-noise.f32

.PHONY: clean
