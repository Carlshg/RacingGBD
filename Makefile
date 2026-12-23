CXX ?= g++
CXXFLAGS ?= -std=c++17 -O3 -Wall -Wextra -Wpedantic
LDLIBS = -l:libSDL2-2.0.so.0 -l:libGL.so.1 -l:libz.so.1
GAME = kaze-drive
$(GAME): src/main.cpp src/*.hpp tests/*.hpp vendor/minimp3.h
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDLIBS)

test: $(GAME)
	mkdir -p build
	./$(GAME) --test

smoke: $(GAME)
	SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy ./$(GAME) --smoke

package: $(GAME)
	mkdir -p build/KazeDrive
	cp $(GAME) PLAY.md build/KazeDrive/
	cp -R assets build/KazeDrive/
	strip build/KazeDrive/$(GAME)
	tar -czf build/KazeDrive-linux-x86_64.tar.gz -C build KazeDrive

windows:
	python3 tools/windows.py

clean:
	rm -f $(GAME)
	rm -rf build
.PHONY: clean test package windows smoke
