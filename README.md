# Kaze Drive

An original, single-player arcade racer set on a fictional Japanese island. Drive from the cherry trees at Sakura Quay to the streets of Hikari City and up to Shiro Pass. The world spans roughly 4 × 4 km with 51 km of roads, three cities and seven garages.

**[Download the Linux x86-64 build](https://github.com/Carlshg/RacingGBD/raw/refs/heads/main/dist/KazeDrive-linux-x86_64.tar.gz)** · [Driver guide and controls](PLAY.md) · [Browse the source](src/)

![The Kaze Drive main menu at sunrise](docs/title.jpg)

## Play on Steam Deck

In Desktop Mode, extract the archive and run `KazeDrive/kaze-drive`. Keep the assets folder beside it. Add the executable to Steam as a non-Steam game for Gaming Mode. Use a standard gamepad layout and leave forced Proton compatibility off.

- **RT** accelerates, **LT** brakes or reverses, tapping **A** mid-turn initiates a drift and holding **RB** activates Focus.
- **View** opens the races. Choose the event with D-pad up and down and the difficulty with left and right.
- **X** enters the nearby garage or opens the garage map. On the map, press **A** for road directions or **Y** to fast-travel.
- **Y** in free roam starts a shift in a taxi, bus or refuse truck. You keep driving from your current position. Follow the gold route to the first stop.
- **Menu** opens the pause screen. Use **Save Game**, click the left stick or press **F5** for a manual save. Autosave runs roughly every 45 seconds and on purchases, rewards and exit.
- **D-pad Left** or **T** cycles the three original radio stations and Off.

Updating from the first build? Extract the new archive into the same location and keep the assets folder with the game. Your old profile is read automatically. The new **Continue** option restores the last saved free-roam position.

The target is 60 fps at 1280 × 800. The default Deck preset adjusts draw distance and shadows first. If frame rates stay low, it can render the 3D view at 80% or 70% while keeping the HUD sharp. Fast runs the 3D view at 80% with shorter range and dynamic shadows off. A physical Steam Deck performance test is still needed to confirm the minimum frame rate.

## Explore the island

![The coupe, cherry blossoms, wheel and distant volcano at sunrise](docs/sunrise.jpg)

Choose **Sunrise Drive** for the waterfront at dawn, or select **Sunrise Here** from Pause to keep your current spot. Look around with the right stick. Kasumi mixes tiled houses, timber balconies, stalls and a castle. Hikari has a lattice observation tower and stepped office blocks. Follow the eastern shore to Aobane's cargo cranes, or climb the pass to the summit observatory.

![The 12 places and a road route to the Asahi Wheel](docs/places.jpg)

Open **View → Y** or **M → J** for Places. Pick a landmark, follow the mint route and drive through its gold stamp. Each first visit pays ¥700 and fully restores Focus. All 12 stamps stay on your saved profile.

| Asahi riverfront | Kasumi market |
|---|---|
| ![Turning wheel over the water](docs/wheel.jpg) | ![Lanterns and food stalls beside the castle](docs/market.jpg) |
| **Farm roads** | **Hikari Tower** |
| ![Houses, street gardens and a vending machine](docs/homes.jpg) | ![Looking up at Hikari Tower at dusk](docs/tower.jpg) |

## Race for the podium

![Six-car starting grid on the waterfront](docs/race.jpg)

There are eight checkpoint events including two city circuits. Five computer-controlled drivers steer, brake for bends and change pace with difficulty. You can ram rivals and nearby traffic. Impacts change their speed, position and heading. The race map tracks personal bests and wins. Only the top three earn money.

| Difficulty | First | Second | Third | Fourth to sixth |
|---|---:|---:|---:|---:|
| Easy | ¥6,000 | ¥3,600 | ¥1,800 | ¥0 |
| Normal | ¥9,000 | ¥5,400 | ¥2,700 | ¥0 |
| Hard | ¥13,500 | ¥8,100 | ¥4,050 | ¥0 |

The finish gate appears only for the last checkpoint of an active race. Cross it and keep driving as the standings and payout appear. Press **Y** or **J** to replay, or let the panel fade as you return to free roam.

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

Time and weather change continuously. Street lamps, shopfronts and tree cover feed a light map built when the island loads. The day and night cycle blends that light with moving shadows, brake lights, headlights and wet-road reflections.

![Rain and headlights in Hikari City after dark](docs/night.jpg)

## Build from source

Use a C++17 compiler and GNU Make on x86-64 Linux. The build links against the SDL2, desktop OpenGL and zlib runtime libraries. It needs an OpenGL 3.3 core context. All geometry, sound and music are generated in the game. The packed font atlas is included. See [font credits](assets/Fonts.txt).

```sh
make
./kaze-drive --windowed
```

| Command | What it checks or produces |
|---|---|
| `make test` | Automated drives over all races and work routes, difficulty, payouts, garage and landmark routes, menus, radio, purchases, saves, handling and world cycles |
| `make smoke` | Offscreen OpenGL checks for 27 scenes and menus and full drives with scenery collisions. Requires SDL's offscreen driver and a working GL implementation. |
| `./kaze-drive --benchmark --windowed` | Three 1280 × 800 scripted rendering runs with fixed scenery settings, average fps and frame times. Add `--fast` to test the lighter preset with a 1024 × 640 scene and 1280 × 800 HUD. |
| `./kaze-drive --screenshots` | Writes the visual test scenes to PPM files in the current directory |
| `make package` | Builds the Linux archive in the build directory |

For handheld verification, check the waterfront grid, Hikari in rain and Shiro Pass on real hardware. A sustained 60 fps requires frame times of about 16.67 ms or lower. The built-in counter shows a rolling average. Use the benchmark's worst-frame measurement to check for drops.

The included archive has SHA-256 `bbeff4c1efd0ac53ffef499bd28acb9a013333a7fe90a8d01f06239a92679847`.
