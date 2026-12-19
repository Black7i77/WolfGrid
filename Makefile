CXX ?= g++
CXXFLAGS ?= -O2 -std=c++17 -Wall -Wextra
LDLIBS ?= -lSDL2 -lGL
HEADERS := $(wildcard src/*.h) $(wildcard third_party/*.h)
.PHONY: all test clean
all: wolfgrid
wolfgrid: src/main.cpp vendor.o $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< vendor.o $(LDFLAGS) $(LDLIBS) -o $@
vendor.o: src/vendor.cpp $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -Wno-missing-field-initializers -c $< -o $@
checks: tests/checks.cpp vendor.o $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< vendor.o $(LDFLAGS) $(LDLIBS) -o $@
test: checks
	./checks
clean:
	rm -f wolfgrid vendor.o checks input-check

.PHONY: test-ui
input-check: tests/input.cpp vendor.o $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< vendor.o $(LDFLAGS) $(LDLIBS) -o $@
test-ui: input-check
	SDL_VIDEODRIVER=offscreen EGL_PLATFORM=surfaceless ./input-check
