# Kaze Drive

An original, single-player arcade racer set on a fictional Japanese island. Drive from the cherry trees at Sakura Quay to the streets of Hikari City and up to Shiro Pass. The world spans roughly 4 × 4 km with 51 km of roads, three cities and seven garages.

**[Download the Linux x86-64 build](https://github.com/Carlshg/RacingGBD/raw/refs/heads/main/dist/KazeDrive-linux-x86_64.tar.gz)** · [Driver guide and controls](PLAY.md) · [Browse the source](src/)

![The starting coupe at Sakura Quay, facing the city and the snow-capped volcano](docs/start.jpg)

## Play on Steam Deck

In Desktop Mode, extract the archive and run `KazeDrive/kaze-drive`. Keep the assets folder beside it. Add the executable to Steam as a non-Steam game for Gaming Mode. Use a standard gamepad layout and leave forced Proton compatibility off.

- **RT** accelerates, **LT** brakes or reverses, **A** pulls the handbrake and **RB** slows time and improves steering while held.
- **View** opens the races. Choose the event with D-pad up and down and the difficulty with left and right.
- **X** enters the nearby garage or opens the garage map. On the map, press **A** for road directions or **Y** to fast-travel.
- **Y** in free roam starts a job when you're driving a taxi, bus or refuse truck.
- **Menu** opens controls, graphics, audio and free-roam clock and weather settings. You can also abandon an event there.

The target is 60 fps at 1280 × 800. The default Deck preset adapts draw distance and shadow rendering to frame times. Use Fast to keep the lower-load settings. A physical Steam Deck performance test is still needed to confirm the minimum frame rate.

## Race for the podium

![Six-car starting grid on the waterfront](docs/race.jpg)

There are eight checkpoint events including two city circuits. Five computer-controlled drivers follow the course, brake for bends and change pace with difficulty. The race map tracks personal bests and wins. Only the top three earn money.

| Difficulty | First | Second | Third | Fourth to sixth |
|---|---:|---:|---:|---:|
| Easy | ¥6,000 | ¥3,600 | ¥1,800 | ¥0 |
| Normal | ¥9,000 | ¥5,400 | ¥2,700 | ¥0 |
| Hard | ¥13,500 | ¥8,100 | ¥4,050 | ¥0 |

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

![A refuse truck approaching a pickup ring in the rain](docs/work.jpg)

## World and handling

The fixed-step driving model combines vehicle-specific acceleration, speed-sensitive steering, lateral tire slip, handbrake slides and different levels of off-road traction. Focus slows the simulation to 34% speed while keeping steering responsive. Daylight and weather cycle continuously as you drive. Rain reduces grip and city windows and lamps light up at night.

![Rain and headlights in Hikari City after dark](docs/night.jpg)

## Build from source

Use a C++17 compiler and GNU Make on x86-64 Linux. The build links against the SDL2, desktop OpenGL and zlib runtime libraries. It needs an OpenGL 3.3 core context. All geometry, sound and music are generated in the game. The packed font atlas is included. See [font credits](assets/Fonts.txt).

```sh
make
./kaze-drive --windowed
```

| Command | What it checks or produces |
|---|---|
| `make test` | Automated drives over all races and work routes, difficulty, payouts, garage directions, purchases, saves, handling and world cycles |
| `make smoke` | Offscreen OpenGL checks for 13 scenes and menus and full drives with scenery collisions. Requires SDL's offscreen driver and a working GL implementation. |
| `./kaze-drive --benchmark --windowed` | Three 1280 × 800 scripted rendering runs with fixed scenery settings, average fps and frame times. Add `--fast` to test the lighter preset. |
| `./kaze-drive --screenshots` | Writes the visual test scenes to PPM files in the current directory |
| `make package` | Builds the Linux archive in the build directory |

For handheld verification, check the waterfront grid, Hikari in rain and Shiro Pass on real hardware. A sustained 60 fps requires frame times of about 16.67 ms or lower. The built-in counter shows a rolling average. Use the benchmark's worst-frame measurement to check for drops.

The included archive has SHA-256 `8a327b78852dafb40edaed07cd4dbe587694b456c35d394c3618b36b587ac423`.
