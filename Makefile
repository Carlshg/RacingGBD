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
	cp -R assets Steam-Art build/KazeDrive/
	strip build/KazeDrive/$(GAME)
	tar -czf build/KazeDrive-linux-x86_64.tar.gz -C build KazeDrive

windows:
	python3 tools/windows.py

clean:
	rm -f $(GAME)
	rm -rf build
.PHONY: clean test package windows smoke

# Export the game scenes and original menu mark at Steam library sizes.
.PHONY: artwork
artwork:
	mkdir -p build Steam-Art
	cp -R assets build/
	$(CXX) -std=c++17 -O1 -Wall -Wextra tools/steam.cpp -o build/steam-art $(LDLIBS)
	SDL_VIDEODRIVER=offscreen ./build/steam-art
	convert build/hero.pam -strip -sampling-factor 4:4:4 -quality 94 Steam-Art/hero.jpg
	convert build/banner.pam -resize 920x430 -strip -sampling-factor 4:4:4 -quality 95 Steam-Art/banner.jpg
	convert build/cover.pam -resize 600x900 -strip -sampling-factor 4:4:4 -quality 95 Steam-Art/cover.jpg
	convert build/logo.pam -strip Steam-Art/logo.png
	convert build/icon.pam -resize 512x512 -strip Steam-Art/icon.png
	convert build/icon.pam -define icon:auto-resize=256,128,64,48,32,24,16 Steam-Art/KazeDrive.ico
	convert build/icon.pam -resize 128x128 -depth 8 BMP:assets/icon.bmp
