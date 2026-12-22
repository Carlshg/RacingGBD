# Kaze Drive

An original, single-player arcade racer set on a fictional Japanese island. Drive from the cherry trees at Sakura Quay to the streets of Hikari City and up to Shiro Pass. The world spans roughly 4 × 4 km with 51 km of roads, three cities and seven garages.

**[Windows x64 ZIP](https://github.com/Carlshg/RacingGBD/raw/refs/heads/main/dist/KazeDrive-Windows-x64.zip)** · **[Steam Deck / Linux x86-64](https://github.com/Carlshg/RacingGBD/raw/refs/heads/main/dist/KazeDrive-linux-x86_64.tar.gz)** · [Driver guide and controls](PLAY.md) · [Browse the source](src/)

![The Kaze Drive main menu at sunrise](docs/title.jpg)

## Play on Windows

Extract the full ZIP and launch **KazeDrive/KazeDrive.exe**. The build targets 64-bit Windows 10 and 11 and needs an OpenGL 3.3 graphics driver. Keep SDL2.dll and the assets folder with the game. This test build is unsigned.

Open **Settings → Display → Screen Mode & Resolution** from the main menu or use **Display** in Pause. Choose fullscreen or windowed, then a resolution. **Native** uses your desktop resolution. Select **Apply** and confirm within 12 seconds to save. The previous mode returns automatically if you wait. Use `--windowed` at launch to recover from a display problem.

Drive with WASD, tap Space to drift and hold Shift for Focus. Open the map with M or pause with Esc. Use the arrow keys to navigate menus and Enter to select.

![Display mode and resolution settings](docs/display.jpg)

## Play on Steam Deck

In Desktop Mode, extract the archive and run `KazeDrive/kaze-drive`. Keep the assets folder beside it. Add the executable to Steam as a non-Steam game for Gaming Mode. Use a standard gamepad layout and leave forced Proton compatibility off.

- **RT** accelerates, **LT** brakes or reverses, tapping **A** mid-turn initiates a drift and holding **RB** activates Focus.
- **View** opens the island map. Aim with the left stick or snap to a symbol with the D-pad. Set a route with **A**. Press **X** on the map to find public parking.
- **X** on the road opens a nearby race or tuning garage. To fast-travel to a workshop, select a mint G on the island map and press **Y**.
- **Y** in free roam starts a shift in a taxi, bus or refuse truck. You keep driving from your current position. Follow the gold route to the first stop.
- **Menu** opens the pause screen. Use **Save Game**, click the left stick or press **F5** for a manual save. Autosave runs roughly every 45 seconds and on purchases, rewards and exit.
- **D-pad Left** or **T** cycles the three original radio stations and Off.

Profiles from all three earlier builds load automatically. **Continue** restores the last saved free-roam position. [The driver guide](PLAY.md#saving-and-performance) covers backups and transferring a profile between PC and Deck.

## Settings

Open **Settings** from the main menu or Pause. Switch between Graphics, Display and Driving & Audio with **LB / RB** or **Q / E**. Choose Fast, Deck, High or Ultra. Changing an individual graphics option creates a Custom preset. You can switch presets and return to Custom without losing those changes.

![Graphics settings with the Deck preset](docs/settings.jpg)

Deck targets 60 fps at 1280 × 800. It adapts distance and detail, shadows and then 3D resolution if performance drops. For more detail, try High at 100% scale. Ultra uses 125% scale, 4K shadows and a 2 km view distance. Check the FPS counter before deciding which settings to keep. Performance on a physical Steam Deck still needs verification.

## One island map

Press **M** or **View** to open all 39 destinations. Move the cursor with the mouse, WASD or left stick. Arrow keys and the D-pad snap to nearby pins. Use the scroll wheel, Q / E or LB / RB to zoom. Left click, Enter or A sets a route. Pick an empty spot for a custom road waypoint. During a race or shift the same map displays your active route.

![Island map with every type of destination and a road route to Hikari Sky Park](docs/map.jpg)

## Public parking and stunts

On the map, press **G** or **X** to focus the parking entrances in turn. Blue P symbols mark the two rooftop garages. Violet P symbols lead underground. For a first visit, follow the route to **Hikari Sky Park** just west of the bridge in Hikari City.

Drive in from the south and take the first right. The first side ramp leads to the second floor. Cross the far aisle and take the opposite ramp for the third floor. Follow yellow exit signs to return to the street. Your floor and ramp position are saved.

| Entering Hikari Sky Park | The first ramp to P2 |
|---|---|
| ![Street entrance to three floors](docs/entrance.jpg) | ![Wayfinding arrows on the P2 ramp](docs/ramp.jpg) |
| **Hikari department store** | **Kasumi inn** |
| ![Parking below the department store](docs/mall.jpg) | ![B1 to B3 below the inn](docs/inn.jpg) |

| Hikari Sky Park | Hikari Underpass |
|---|---|
| ![Rooftop deck among the towers](docs/rooftop.jpg) | ![Underground parking with fluorescent lights](docs/basement.jpg) |
| **Bay Launch** | **Breaking a poster** |
| ![A marked approach and striped jump ramp](docs/jump.jpg) | ![Debris flying from the first poster](docs/smash.jpg) |

Hit six ramps and two ground-level runs to smash all eight posters. Each pays ¥1,000 once and restores Focus. Crates break apart and return after you leave. Six gravel trails cross the countryside. Follow the tan lines on the map past cedar stands, maple trees, bamboo, rock outcrops and wildflower meadows.

![A gravel shortcut through Ume Valley](docs/country.jpg)

## Street duels and traffic

Drive with traffic in a non-work car in free roam with no active GPS route. A nearby driver may challenge you. Press **J / Y** to accept or **N / B** to decline. The race starts immediately with both cars in motion. Follow the checkpoints to the randomly selected finish. A win pays ¥2,000, ¥3,000 or ¥4,500 on Easy, Normal or Hard. Traffic stays on the road during duels.

![A driver invites you to a street duel](docs/invitation.jpg)

City lights alternate green, amber and red with a short all-red interval. Local drivers brake for red lights, wait for the crossing to open and queue behind a stopped player. Competing drivers race through the signals.

![Red signals at dusk in Hikari](docs/signal.jpg)

## Explore the island

![The coupe, cherry blossoms, wheel and distant volcano at sunrise](docs/sunrise.jpg)

Choose **Sunrise Drive** for the waterfront at dawn, or select **Sunrise Here** from Pause to keep your current spot. Look around with the right stick. Kasumi mixes tiled houses, timber balconies, stalls and a castle. Hikari has a lattice observation tower and stepped office blocks. Follow the eastern shore to Aobane's cargo cranes, or climb the pass to the summit observatory.

![The 12 places and a road route to the Asahi Wheel](docs/places.jpg)

Select a gold flower on the map, follow the mint route and drive through its gold stamp. Each first visit pays ¥700 and fully restores Focus. All 12 stamps stay on your saved profile.

| Asahi riverfront | Kasumi market |
|---|---|
| ![Turning wheel over the water](docs/wheel.jpg) | ![Lanterns and food stalls beside the castle](docs/market.jpg) |
| **Farm roads** | **Hikari Tower** |
| ![Houses, street gardens and a vending machine](docs/homes.jpg) | ![Looking up at Hikari Tower at dusk](docs/tower.jpg) |

## Race for the podium

Route to a pink double chevron. When you reach the start, press **X** on the controller or **G or Enter** on the keyboard. Choose difficulty, review the payouts and confirm. To jump straight to the entry screen from the map, highlight a race and press **Y** or **J**.

| Roadside start | Race entry |
|---|---|
| ![Start prompt in free roam](docs/roadstart.jpg) | ![Difficulty and podium prizes](docs/entry.jpg) |

![Six-car starting grid on the waterfront](docs/race.jpg)

There are eight checkpoint events including two city circuits. Five computer-controlled drivers steer, brake for bends and change pace with difficulty. You can ram rivals and nearby traffic. Impacts change their speed, position and heading. The island map tracks personal bests and wins. Only the top three earn money.

| Difficulty | First | Second | Third | Fourth to sixth |
|---|---:|---:|---:|---:|
| Easy | ¥6,000 | ¥3,600 | ¥1,800 | ¥0 |
| Normal | ¥9,000 | ¥5,400 | ¥2,700 | ¥0 |
| Hard | ¥13,500 | ¥8,100 | ¥4,050 | ¥0 |

The finish gate appears only for the last checkpoint of an active race. Cross it and keep driving as the standings and payout appear. Press **Y** or **J** to replay, or let the panel fade as you return to free roam.

| Free roam | Final checkpoint |
|---|---|
| ![Open road at the Redline Bay endpoint](docs/freeroam.jpg) | ![The same intersection with an accepted race at its final checkpoint](docs/lastgate.jpg) |

![The race results panel while the car keeps moving](docs/finish.jpg)

## Build your collection

![Live preview of paint, aero, trim, lights, tires, brakes and engine stages](docs/garage.jpg)

Start with ¥6,500, a street coupe and all three work vehicles. The 15-vehicle roster includes a 4×4, muscle car, hot hatch, sports car, pickup, grand tourer, rally car, minivan, supercar, wagon and hypercar. Choose primary and secondary paint, livery, spoiler, trim and underglow. Buy up to three stages each for the engine, tires and brakes. Purchases, earnings and records save locally.

![Seven garage locations and a route to Hikari West](docs/directory.jpg)

Each garage shares your cars and wallet. Drive to a mint G sign or select a destination for directions or free fast travel. All work vehicles are available immediately.

| Job | How it pays |
|---|---|
| Taxi | Pick up a passenger and finish quickly for a higher fare, between ¥1,250 and ¥5,000. |
| Bus | Take passengers on a six-stop line. Earn ¥300 per passenger delivered. |
| Refuse truck | Collect six bins and deliver the load to the dump to earn ¥5,100. |

![A refuse truck following the pickup route in the rain](docs/work.jpg)

## World and handling

![A controlled power slide at the quay](docs/drift.jpg)

Turn at over 31 km/h and tap **A** or **Space**. Use throttle and steering to sustain the slide. Countersteer or lift to regain grip. Tire marks, smoke and colored streaks follow the wheels. Pause shows your best drift score. On level grass the starter coupe reaches about 100 km/h.

Focus lasts about 8.7 seconds on a full charge and slows time to 23.5%. It tightens steering and helps you catch a slide. Drifting speeds up the recharge.

Time and weather change continuously. Street lamps, shopfronts and tree cover feed a light map built when the island loads. The day and night cycle blends that light with softer moving shadows, headlight beams, reflections on wet roads and glows around visible lamps. The Fast preset cuts back on these effects.

| Hikari after dark | Sakura Quay |
|---|---|
| ![Rain and headlights in Hikari City](docs/night.jpg) | ![Street lamps at the waterfront](docs/lanterns.jpg) |

## Build from source

Use a C++17 compiler and GNU Make on x86-64 Linux. The build links against the SDL2, desktop OpenGL and zlib runtime libraries. It needs an OpenGL 3.3 core context. All geometry, sound and music are generated in the game. The packed font atlas is included. See [font credits](assets/Fonts.txt).

```sh
make
./kaze-drive --windowed
```

| Command | What it checks or produces |
|---|---|
| `make test` | All 39 map pins, eight drive-up race starts, jobs, duels, queues, parking routes, rewards, settings, resolution rollback and previous profiles |
| `make smoke` | Offscreen OpenGL checks for 66 scenes and menus, all presets, race gate visibility and continuous drives through every parking level with scenery collisions. Requires SDL's offscreen driver and a working GL implementation. |
| `./kaze-drive --benchmark --windowed` | Three 1280 × 800 scripted rendering runs with fixed scenery settings, average fps and frame times. Add `--fast` to test the lighter preset with a 1024 × 640 scene and 1280 × 800 HUD. |
| `./kaze-drive --screenshots` | Writes the visual test scenes to PPM files in the current directory |
| `make package` | Builds the Linux archive in the build directory |
| `make windows` | Cross-compiles and packages the Windows x64 ZIP with the dependencies below |

### Build Windows x64 from Linux

Use Python 3 and the pinned Zig and SDL2 packages. The packaging script verifies the SDL2 wheel, links the executable and includes the runtime, notice, guide and font files.

```sh
python3 -m pip install --target build/zig ziglang==0.14.1
python3 -m pip download --only-binary=:all: --platform win_amd64 -d build pysdl2-dll==2.32.10
ZIG="$PWD/build/zig/ziglang/zig" make windows
```

For handheld verification, check the waterfront grid, Hikari in rain and Shiro Pass on real hardware. A sustained 60 fps requires frame times of about 16.67 ms or lower. The built-in counter shows a rolling average. Use the benchmark's worst-frame measurement to check for drops.

### SHA-256 checksums

```text
0845fd1603b415d35e227586902bbe6e70f21d661c1dd19d38455f05e5a56760  KazeDrive-Windows-x64.zip
7469269d23bd5b675e68f52ed994116aefa03c1751bafcf16e57d9617dee8009  KazeDrive-linux-x86_64.tar.gz
```
