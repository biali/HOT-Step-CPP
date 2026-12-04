CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2
INCLUDES  = -I../src

test-philox: test-philox.cpp ../src/philox.h
	$(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ $< -lm

test-lrc-words: test-lrc-words.cpp ../src/lrc-words.h ../src/lrc-alignment.h
	$(CXX) $(CXXFLAGS) $(INCLUDES) -o $@ $<

clean:
	rm -f test-philox test-lrc-words philox-noise.f32

.PHONY: clean
