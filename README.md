# Kaze Drive

An original, single-player arcade racer set on a fictional Japanese island. Drive from the cherry trees at Sakura Quay to the streets of Hikari City and up to Shiro Pass. The world spans roughly 4 × 4 km with 51 km of roads, three cities and seven garages.

**[Windows x64 ZIP](https://github.com/Carlshg/RacingGBD/raw/refs/heads/main/dist/KazeDrive-Windows-x64.zip)** · **[Steam Deck / Linux x86-64](https://github.com/Carlshg/RacingGBD/raw/refs/heads/main/dist/KazeDrive-linux-x86_64.tar.gz)** · [Driver guide and controls](PLAY.md) · [Browse the source](src/)

![The Kaze Drive main menu at sunrise](docs/title.jpg)

## Play on Windows

Extract the full ZIP and launch **KazeDrive/KazeDrive.exe**. The build targets 64-bit Windows 10 and 11 and needs an OpenGL 3.3 graphics driver. Keep SDL2.dll and the assets folder with the game. This test build is unsigned.

Open **Settings → Display → Screen Mode & Resolution** from the main menu or press **F2** while driving and switch to Display. Choose fullscreen or windowed, then a resolution. **Native** uses your desktop resolution. Select **Apply** and confirm within 12 seconds to save. The previous mode returns automatically if you wait. Use `--windowed` at launch to recover from a display problem.

Drive with WASD, tap Space to drift, hold Left Ctrl for nitrous after fitting a kit and hold Shift for Focus. Open the map with M or pause with Esc. Click menu items or use the arrow keys and Enter. Right-click or press Esc to go back.

![Display mode and resolution settings](docs/display.jpg)

## Play on Steam Deck

In Desktop Mode, extract the archive and run `KazeDrive/kaze-drive`. Keep the assets folder beside it. Add the executable to Steam as a non-Steam game for Gaming Mode. Use a standard gamepad layout and leave forced Proton compatibility off.

- **RT** accelerates and **LT** brakes or reverses. Tap **X** mid-turn to drift and hold **RB** for Focus. Hold **A** to use nitrous after fitting a kit.
- **View** opens the island map. Aim with the left stick or snap to a symbol with the D-pad. Set a route with **A**. Press **X** on the map to find public parking.
- **D-pad Up** on the road opens a nearby race or tuning garage. To fast-travel to a workshop, select a mint G on the island map and press **Y**.
- **Y** in free roam starts a shift in a taxi, bus or refuse truck. You keep driving from your current position. Follow the gold route to the first stop.
- **Menu** opens Pause. Press **Y** there to open Settings during free roam, a race or a job. Use **Save Game**, click the left stick or press **F5** for a manual save. Autosave runs roughly every 45 seconds and on purchases, rewards and exit.
- **D-pad Left** or **T** cycles the three original radio stations and Off.

Version 10 imports profiles from versions 1 through 9.1 and preserves saved Custom graphics. Back up your profile before switching versions, as earlier games cannot read the new save format. **Continue** restores the last saved free-roam position. [The driver guide](PLAY.md#saving-and-performance) covers backups and transferring a profile between PC and Deck.

## New in version 10

### Asahi Pier and Aobane Port

Drive north from Sakura Quay and turn right just before the bridge. **Asahi Pier** has an illuminated wheel, food and game stalls, a moving seven-car coaster and a swing carousel. You can drive along the boardwalk and under the track. The rides are animated scenery.

| Asahi Pier at dusk | The wheel and the midway |
|---|---|
| ![Entrance and lights](docs/pier.jpg) | ![Food stalls and the illuminated wheel](docs/midway.jpg) |
| **Coaster and swings** | **Asahi River** |
| ![The carousel under the coaster](docs/swings.jpg) | ![A ferry passing the rides](docs/ferry.jpg) |

Follow the Aobane Docks marker west through the port gate. Take the truck lane between the container stacks or explore the loading bays and reach stackers. The crane trolleys shuttle loads between the ship and the yard. Ferries, launches, sailboats and freighters have new hulls and deck details.

| Port entrance | Inside the cargo yard |
|---|---|
| ![Twin lanes at the port gate](docs/terminal.jpg) | ![Cranes and a parked reach stacker near the cargo ship](docs/docks.jpg) |

### Rivals and directions

All nine fields match the car you bring, including engine upgrades, braking, tire grip and nitrous. Check the rival speed range on the difficulty screen. On **Hard**, drivers brake later and get up to 10.5% extra top speed when recovering lost ground. Assistance fades as the gap closes. Rivals still need traction, a clear line and time to accelerate. **Street duels are always Hard** and pay ¥4,500 for a win.

The Island Loop regression test runs the five opponents against a fixed 3:42 reference pace with a stage-two Kaze RS. It measures the distance each car has left after 222 seconds with rival contact enabled. The reference car supplies a pace only. A real drive can give different results.

Mark a destination to follow mint arrows on the pavement, or follow gold arrows during a job. Race gates tilt with the road and put each post on the surface.

| Road guidance | White Summit |
|---|---|
| ![Route arrows climbing toward the gates](docs/climbarrows.jpg) | ![The race gate follows the grade](docs/camber.jpg) |

### Controls and Steam artwork

**D-pad Right** is free by default, including on imported profiles that used it for Settings. Open **Menu → Y**. In the **Controls** tab, highlight a cell and use **X**, **Delete**, **Backspace** or **Clear Binding**. Assign L4, L5, R4 and R5 directly when the controller reports distinct paddles. The [driver guide](PLAY.md#controls) covers the Steam Input keyboard fallback.

![Unassigned controller shortcut and Clear Binding in the controls tab](docs/clearbinding.jpg)

Both downloads include the [Steam-Art folder](Steam-Art/README.txt). The game renderer captures the title view, chase camera, menu logo and icon. Use **hero.jpg** and **logo.png** on the Steam game page, **cover.jpg** and **banner.jpg** on library tiles, and **icon.png** for the Deck shortcut. The Windows executable includes the same icon.

![Steam banner captured from the game](Steam-Art/banner.jpg)

## Separate parking exits

All four [public car parks](#public-parking-and-stunts) now have a return ramp on the opposite side of each floor and a separate exit to the street. Follow the mint arrows to explore and the yellow arrows to leave. In free roam the minimap shows your floor and both routes.

| Hikari Sky Park, P3 to P2 | Hikari Underpass, B1 to the street |
|---|---|
| ![Yellow exit ramp on the west side of the roof](docs/returnentry.jpg) | ![The separate exit from the basement to street level](docs/basementexit.jpg) |

## Island Loop update

**Island Loop** starts on the east road north of Aobane. Race five rivals through 206 gates on one 15.36 km lap around the island. Select a race on the map to see its course in pink and the route to the start in mint.

| Island Loop | Aobane Docks |
|---|---|
| ![Perimeter circuit selected on the map](docs/islandloop.jpg) | ![Kaze Maru moored under the loading cranes](docs/freighter.jpg) |

**Settings → Controls** lets you remap driving actions for keyboard and controller. Select a cell, then press a key or button, pull a trigger or move a stick. Pick Hold or Toggle separately for Focus and Nitrous. Menu and map navigation stay fixed.

| Bindings and modes | Drift Art preview |
|---|---|
| ![Controls tab with both devices](docs/controls.jpg) | ![Sakura effect in a tuning garage](docs/art.jpg) |

You can start or hold a drift in Focus. Choose Neon Ink, Sakura, Lightning, Embers or Clean in the garage. Each change costs ¥350. The blue Nitrous gauge matches Focus, and the jets and drift graphics now cast light and reflect on wet pavement.

| Sakura in the rain | Lightning after dark |
|---|---|
| ![Blossoms and exhaust jets in Focus](docs/sakura.jpg) | ![Blue lightning over reflective tarmac](docs/lightning.jpg) |

Traffic brakes earlier for corners, checks for space beyond the intersection and gives drivers already turning room to finish. A bus can use more steering lock at low speed. Cars that get wedged can back out or rejoin in a clear gap.

**Pass FM** plays Eurobeat, **Coast FM** plays city pop and **Night FM** plays drift phonk. Each station has a separate 90-second instrumental. **Settings → Driving & Audio → Open Spotify** opens the web player in your browser and mutes the in-game radio on launch. Sign-in and playback stay in Spotify. See [the radio guide](PLAY.md#radio-and-spotify) for the track list and Steam Deck instructions.

## Tuning and street duels

Find **Nitrous** below Brakes in every tuning garage. Stage 1 costs ¥1,800 and lasts 2.5 seconds. Higher stages deliver more power and longer bursts. Hold **A** or **Left Ctrl** and watch the blue Nitrous gauge. Release to recharge while driving. Drifting refills the tank faster.

| Fitting a nitrous kit | Boosting along the quay |
|---|---|
| ![Stage 2 in the garage](docs/tuning.jpg) | ![Twin blue exhaust jets and nitrous meter](docs/nitrous.jpg) |

Street duel rivals judge gaps in both directions, brake when boxed in, recover after contact and change pace for corners and passes. They also use nitrous when they have an opening. The same driver returns to traffic at the end of the duel.

All 15 vehicles have recessed wheel wells, rim barrels and inset hubs. The Aoi Liner has a front passenger entrance ahead of the wheel and a wider door between the axles. **Settings → Driving & Audio → Drift Sound** adjusts the new tire sound independently of music and engine volume.

| Aoi Liner | Drift volume |
|---|---|
| ![Bus with two clear curbside doors](docs/bus.jpg) | ![Drift volume under Driving and Audio](docs/audio.jpg) |

On Shiro Pass, live reflections follow the incline. The city car parks also have new street entrances, shopfronts, floor markings and district signs.

| Rain on the climb | Storm on the descent |
|---|---|
| ![Wet asphalt reflects the gates above Hikari](docs/rainpass.jpg) | ![Torii gates reflected on downhill asphalt](docs/stormpass.jpg) |
| **Aobane steelwork** | **Kasumi after dark** |
| ![Orange trusses by Aobane harbour](docs/portgate.jpg) | ![The tiled gateway and shop lights at Kasumi](docs/innnight.jpg) |

## Island update

The driving HUD now uses the same sunrise emblem, type and controls as the menus. The minimap shows the shoreline. Roads meet at 85 rebuilt junctions with curved curbs, continuous edge markings and smoother transitions onto side streets. Garage barriers follow the ramps up and down.

| Sakura Quay | Hikari Sky Park |
|---|---|
| ![The driving HUD and a curved side street at Sakura Quay](docs/quayturn.jpg) | ![Solid rails along the ramp to P2](docs/guardrail.jpg) |

In free roam, choose **Pause → Weather** to try Clear, Cloudy, Rain, Storm or Fog. Rain falls through the scene, blows across the road in gusts and sprays off the tires. Storm brings lightning and delayed thunder. Fog cuts visibility as the road dries. Asphalt collects puddles, lane paint catches narrow highlights, and concrete and gravel stay duller.

| Storm at the waterfront | Fog in Hikari |
|---|---|
| ![Wind-driven rain from the chase camera](docs/storm.jpg) | ![Hikari City in fog after rain](docs/fog.jpg) |

Ferries, launches, sailboats and cargo ships follow 18 routes around the island. You can go over the side of a bridge or drive off a bank. Falling from a bridge returns you to a safe lane on the same span. A fall from shore returns you about 10 metres inland, facing away from the water. Races and jobs continue during recovery.

| Asahi River | Going over the quay |
|---|---|
| ![Ferry sailing past the observation wheel](docs/river.jpg) | ![Water entry and automatic recovery](docs/splash.jpg) |

| Sakura Quay harbour | Hikari Underpass |
|---|---|
| ![Passenger boat and sailboats off Sakura Quay](docs/harbour.jpg) | ![Solid retaining walls at the basement entrance](docs/retainingwall.jpg) |

## Wheels and headlights

The Enma X and Raijin 01 keep their low hoods. Raised fenders and slightly smaller, inset tires keep the tread covered even at full steering lock.

| Enma X | Raijin 01 |
|---|---|
| ![Orange Enma X with raised front fenders](docs/enma.jpg) | ![Raijin 01 with the tires tucked beneath the wheel arches](docs/raijin.jpg) |

Headlights follow the body as it turns, pitches and banks. Turn the wheels while parked and the beams stay on the same patch of road. The chase and hood cameras follow the slope on Shiro Pass and on parking ramps. With **Ultra Soft** shadows, hill crests, vehicles and walls can also block the beams. Deck, Ultra and Extreme all include that shadow pass.

| Climbing Shiro Pass | Descending toward Hikari |
|---|---|
| ![Low beams on the uphill road at night](docs/uphill.jpg) | ![The downhill road lit beneath the torii gates](docs/downhill.jpg) |

## Settings

![Pause with a dedicated Settings button](docs/pause.jpg)

Select **Settings** in Pause or the main menu, press **Y** while paused, or use **F2** on the road. Switch between Graphics, Display, Driving & Audio and Controls with **LB / RB** or **Q / E**. Choose Fast, Deck, High, Ultra or Extreme. You can click the tabs and arrows with a mouse. Changing an individual graphics option creates a Custom preset. You can switch presets and return to Custom without losing those changes.

| Default graphics on Deck | Extreme in Hikari |
|---|---|
| ![Settings on Deck](docs/settings.jpg) | ![Settings in a paused game](docs/setup.jpg) |

**Deck matches Extreme** at 150% render scale with 4K shadows, a 2.6 km view distance, 730 m of nearby detail, extra particles and live reflections. **Adaptive Quality is off by default.** Enable it under **Settings → Graphics** to reduce detail, shadows and then resolution during sustained slowdowns. High uses 100% scale and Ultra uses 125%. Check **Settings → Display → FPS Counter** on your hardware. Version 9.1 has yet to be benchmarked on a physical Steam Deck.

| Ultra | Extreme |
|---|---|
| ![Wet street in Sakura Quay on Ultra](docs/ultra.jpg) | ![Cars and cherry trees reflected on the same road in Extreme](docs/extreme.jpg) |

![Live reflections in Hikari City](docs/afterrain.jpg)

## One island map

Press **M** or **View** to open all 40 destinations. Move the cursor with the mouse, WASD or left stick. Arrow keys and the D-pad snap to nearby pins. Use the scroll wheel, Q / E or LB / RB to zoom. Left click, Enter or A sets a route. Pick an empty spot for a custom road waypoint. During a race or shift the same map displays your active route.

![Island map with every type of destination and a road route to Hikari Sky Park](docs/map.jpg)

## Public parking and stunts

On the map, press **G** or **X** to focus the parking entrances in turn. Blue P symbols mark the two rooftop garages. Violet P symbols lead underground. For a first visit, follow the route to **Hikari Sky Park** just west of the bridge in Hikari City.

Enter from the south. The **right side** takes you to P2 and P3 or down to B2 and B3. The **left side** takes you back to the street. On the middle floor, follow the matching arrows through the centre aisle to stay on the same route. On the third floor, cross the rear aisle to the yellow EXIT sign. After reaching the first floor, keep straight through the exit gate.

Continue restores your floor and ramp position. The lift lobbies and vending machines sit farther back to give buses and trucks room to turn.

Cars in the bays have weight and parking brakes. Hit one at an angle and it can slide or turn before rolling to a stop.

| Aobane on P2 | Parking bays at Hikari |
|---|---|
| ![Aobane far corner and harbour cranes](docs/aobane.jpg) | ![Pushable parked vehicles](docs/parked.jpg) |

| Entering Hikari Sky Park | The first ramp to P2 |
|---|---|
| ![Street entrance to three floors](docs/entrance.jpg) | ![Wayfinding arrows on the P2 ramp](docs/ramp.jpg) |
| **Returning from P3** | **Heading out from P1** |
| ![The yellow loop through P2](docs/returnramp.jpg) | ![The west gate opens onto the street](docs/westgate.jpg) |
| **Hikari department store** | **Kasumi inn** |
| ![Parking below the department store](docs/mall.jpg) | ![B1 to B3 below the inn](docs/inn.jpg) |

| Hikari Sky Park | Hikari Underpass |
|---|---|
| ![Rooftop deck among the towers](docs/rooftop.jpg) | ![Underground parking with fluorescent lights](docs/basement.jpg) |
| **Bay Launch** | **Breaking a poster** |
| ![A marked approach and striped jump ramp](docs/jump.jpg) | ![Debris flying from the first poster](docs/smash.jpg) |

Hit six ramps and two ground-level runs to smash all eight posters. Each pays ¥1,000 once and restores Focus. Crates break apart and return after you leave. Six gravel trails cross the countryside. Follow the tan lines on the map past cedar stands, maple trees, bamboo, rock outcrops and wildflower meadows.

![A gravel shortcut through Ume Valley](docs/country.jpg)

Roadside brush bends and scatters leaves. Front hedges, bamboo stems, green trees in Hikari and all cherry trunks are solid. A glancing hit pushes the car aside while a direct hit can stop it.

## Street duels and traffic

Drive with traffic in a non-work car in free roam with no active GPS route. A nearby driver may challenge you. Press **J / Y** to accept or **N / B** to decline. The race starts immediately with both cars in motion. Follow the checkpoints to the randomly selected finish. All invitations use Hard difficulty. A win pays ¥4,500, and second place earns nothing. Traffic stays on the road during duels.

![A driver invites you to a street duel](docs/invitation.jpg)

City lights alternate green, amber and red with a short all-red interval. Local drivers brake for red lights, wait for the crossing to open and queue behind a stopped player. Competing drivers race through the signals.

![Red signals at dusk in Hikari](docs/signal.jpg)

## Explore the island

![The coupe, cherry blossoms, wheel and distant volcano at sunrise](docs/sunrise.jpg)

Choose **Sunrise Drive** for the waterfront at dawn, or select **Sunrise Here** from Pause to keep your current spot. Look around with the right stick. Kasumi mixes tiled houses, timber balconies, stalls and a castle. Hikari has a lattice observation tower and stepped office blocks. Follow the eastern shore to Aobane's cargo cranes, or climb the pass to the summit observatory.

![The 12 places and a road route to Asahi Pier](docs/places.jpg)

Select a gold flower on the map, follow the mint route and drive through its gold stamp. Each first visit pays ¥700 and fully restores Focus. All 12 stamps stay on your saved profile.

| Asahi riverfront | Kasumi market |
|---|---|
| ![Turning wheel above Asahi Pier](docs/wheel.jpg) | ![Lanterns and food stalls beside the castle](docs/market.jpg) |
| **Farm roads** | **Hikari Tower** |
| ![Houses, street gardens and a vending machine](docs/homes.jpg) | ![Looking up at Hikari Tower at dusk](docs/tower.jpg) |

## Race for the podium

Route to a pink double chevron. When you reach the start, press **D-pad Up** on the controller or **G or Enter** on the keyboard. Choose difficulty, review the payouts and confirm. To jump straight to the entry screen from the map, highlight a race and press **Y** or **J**.

| Roadside start | Race entry |
|---|---|
| ![Start prompt in free roam](docs/roadstart.jpg) | ![Difficulty and podium prizes](docs/entry.jpg) |

![Six-car starting grid on the waterfront](docs/race.jpg)

There are nine checkpoint events including two city circuits and Island Loop. Five computer-controlled drivers steer, brake for bends and change pace with difficulty. You can ram rivals and nearby traffic. Mass, contact angle and the point of impact determine which car spins. Side contact scrubs off less speed than a direct hit. Sparks and suspension movement show the impact. The island map tracks personal bests and wins. Only the top three earn money.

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

Start with ¥6,500, a street coupe and all three work vehicles. The 15-vehicle roster includes a 4×4, muscle car, hot hatch, sports car, pickup, grand tourer, rally car, minivan, supercar, wagon and hypercar. Choose primary and secondary paint, livery, spoiler, trim and underglow. Buy up to three stages each for the engine, tires, brakes and nitrous. Purchases, earnings and records save locally.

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

Turn at over 31 km/h and tap **X** or **Space**. Use throttle and steering to sustain the slide. Countersteer or lift to regain grip. Tire marks, smoke and colored streaks follow the wheels. Pause shows your best drift score. On flat ground the starter coupe reaches about 199 km/h on grass, 228 km/h on gravel and 242 km/h on asphalt. Paved city blocks and the new cargo terminal have full grip.

Focus lasts about 8.7 seconds on a full charge and slows time to 23.5%. It tightens steering and helps you catch a slide. Drifting speeds up the recharge.

Time and weather change continuously. Street lamps, shopfronts and tree cover feed a light map built when the island loads. The day and night cycle blends that light with softer moving shadows, headlight beams, reflections on wet roads and glows around visible lamps. The Fast preset cuts back on these effects.

| Hikari after dark | Sakura Quay |
|---|---|
| ![Rain and headlights in Hikari City](docs/night.jpg) | ![Street lamps at the waterfront](docs/lanterns.jpg) |

## Build from source

Use a C++17 compiler and GNU Make on x86-64 Linux. The build links against SDL2 2.0.14 or newer, desktop OpenGL and zlib. It needs an OpenGL 3.3 core context. The game generates its geometry and vehicle sounds. Three original AI-generated instrumental tracks are packaged in assets/radio. The bundled [minimp3 decoder](vendor/minimp3.h) uses [CC0](vendor/LICENSE). The packed font atlas is included. See [font credits](assets/Fonts.txt).

```sh
make
./kaze-drive --windowed
```

| Command | What it checks or produces |
|---|---|
| `make test` | Stage-two Island Loop pace, sloped race gates, route arrows, rear paddles and unbinding, nitrous, traffic passes, blocked lanes, drift volume, bus doors, wheel wells, boat routes, shore recovery, street joins, weather, rain direction, all 15 vehicle meshes, collision response, menu inputs, all 40 map pins, nine drive-up race starts, wet bus turns, radio decoding, custom bindings and toggles, jobs, duels, queues, all 16 internal parking ramps in both directions, mid-ramp save migration, rewards, settings, resolution rollback and previous profiles |
| `make smoke` | Offscreen OpenGL checks for 133 scenes and menus, wet slopes, hill lighting, beam stability at full steering lock, 1,728 parking views, all solid trunks, hedges, pier and port drives, all presets, race gate visibility and drives through every parking level with scenery collisions, including a wet run in the bus. Requires SDL's offscreen driver and a working GL implementation. |
| `./kaze-drive --benchmark --windowed` | Three 1280 × 800 scripted rendering runs with fixed scenery settings, average fps and frame times. Add `--fast` or `--extreme` to compare presets. |
| `./kaze-drive --screenshots` | Writes the visual test scenes to PPM files in the current directory |
| `make artwork` | Refreshes the Steam screenshots, logo and icon from the game with offscreen OpenGL and ImageMagick. The existing artwork is included in normal builds. |
| `make package` | Builds the Linux archive in the build directory |
| `make windows` | Cross-compiles and packages the Windows x64 ZIP with the dependencies below |

### Build Windows x64 from Linux

Use Python 3 and the pinned Zig and SDL2 packages. The packaging script verifies the SDL2 wheel, links the executable and includes the runtime, notice, guide, Steam artwork, icon, music and font files.

```sh
python3 -m pip install --target build/zig ziglang==0.14.1
python3 -m pip download --only-binary=:all: --platform win_amd64 -d build pysdl2-dll==2.32.10
ZIG="$PWD/build/zig/ziglang/zig" make windows
```

For handheld verification, check the waterfront grid, Hikari in rain and Shiro Pass on real hardware. A sustained 60 fps requires frame times of about 16.67 ms or lower. The built-in counter shows a rolling average. Use the benchmark's worst-frame measurement to check for drops.

### SHA-256 checksums

```text
71f154cf74f3862fff015ce9e555e400c209f9871a3a0ac6e17f800143603e04  KazeDrive-Windows-x64.zip
19fbe80b4d65e09b3ddec4c6250e3d073b372a60124a621762097a369e5bb6ca  KazeDrive-linux-x86_64.tar.gz
```
