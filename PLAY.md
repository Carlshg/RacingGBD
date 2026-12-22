# Kaze Drive | Driver guide

Start in Sakura Quay with a Kaze RS, ¥6,500 and access to three work vehicles. There is no compulsory tutorial. Head north over the Asahi bridge for Hikari City, turn west for Kasumi or follow the south shore to Aobane. Shiro Pass runs along the northern edge of the island.

## Launch on Steam Deck

1. Switch to Desktop Mode. Extract the entire Linux archive, for example into a Games folder in your home directory. Keep the executable and the assets folder together.
2. Run `kaze-drive` to play. If your extractor removed its execution permission, open its properties in Dolphin and enable **Is executable** in Permissions.
3. For Gaming Mode, add the executable to Steam as a non-Steam game. Leave forced compatibility tools off. Use a standard gamepad layout with analog triggers. Set the display to 1280 × 800.
4. Launch from Steam. Press Menu and open Controls for the in-game guide. For frame rates, enable FPS Counter in the same pause menu.

The executable targets x86-64 Linux. It uses SDL2, desktop OpenGL 3.3, the GNU C++ runtime and zlib. It runs offline and launches fullscreen. To launch in a window, add `--windowed` to the launch options.

## Controls

| Action | Steam Deck or gamepad | Keyboard |
|---|---|---|
| Accelerate | RT | W or Up |
| Brake, then reverse | LT | S or Down |
| Steer | Left stick | A and D or Left and Right |
| Handbrake | A | Space |
| Focus, hold to use | RB | Either Shift |
| Look around | Right stick | Q and E |
| Change view | Click right stick | C |
| Reset to road | LB | R |
| Enter nearby garage or open garage map | X | G |
| Race map | View | M |
| Start work | Y | J |
| Pause and settings | Menu | Esc |
| Select row or event | D-pad Up and Down | Up and Down |
| Change item or difficulty | D-pad Left and Right | Left and Right |
| Accept | A | Enter |
| Back | B | Esc |
| Fullscreen toggle | Launch option | F11 |

Tap the handbrake as you turn, then release it to bring the rear tires back into line. Hold Focus to slow the world to 34% speed and tighten the steering. The meter refills after a short cooldown. Sliding speeds up recharge. Rain reduces grip, and the vehicle classes have different levels of off-road traction.

## Racing

Open the race map anywhere in free roam. If you're beside pink start flags, the map selects the nearby race. Choose one of eight events and a difficulty. Confirm to travel to the grid. Race five rivals through all the mint gates in order. The gold dot on the minimap marks the next gate. A race reset returns you to the last gate with a two-second time penalty.

| Finish | Easy | Normal | Hard |
|---|---:|---:|---:|
| 1st | ¥6,000 | ¥9,000 | ¥13,500 |
| 2nd | ¥3,600 | ¥5,400 | ¥8,100 |
| 3rd | ¥1,800 | ¥2,700 | ¥4,050 |
| 4th through 6th | ¥0 | ¥0 | ¥0 |

After the finish, choose Race Again or Free Roam. Pause and select Abandon Event to leave an unfinished race or job. The race map keeps your best times and marks races you have won.

## Earning money on the road

Select one of the three work vehicles in the garage and confirm Drive. Press Y or J to travel to the start of its shift. Stop in each gold ring for 1.25 seconds. The route indicator points to the next turn or stop. Release both triggers once stopped so you don't reverse out of the ring.

| Vehicle | Job and pay |
|---|---|
| Hoshi Cab | Pick up a passenger and drive to the destination. The fare starts at ¥5,000 and falls with travel time to a minimum of ¥1,250. The clock starts on pickup. Later fares rotate through the three cities. |
| Aoi Liner | Drive a six-stop bus line. Each passenger pays ¥300 when they get off. Deliver all 29 for ¥8,700. |
| Eco Haul | Load six bins, then deliver the whole load to the dump. The dump pays ¥850 per bin, totaling ¥5,100. |

## Finding a garage

Look for mint G signs on the roadside and minimap. There are seven garages at Sakura Quay, Hikari West, Shiro Pass, Kasumi, Ume Valley, Nagisa Coast and Aobane.

- In free roam, press X or G near a garage to enter. Away from the garages, this button opens the garage map.
- You can also open the race map with View or M, then use X or G to switch between the two maps.
- Choose a garage with the D-pad or arrow keys. Press A or Enter to set a route. Follow the mint arrows and the line on the minimap. The route recalculates if you go off course. Selecting the same route again clears it.
- Press Y or J on the garage map to fast-travel into the selected garage for free. When you exit, you'll be parked outside that location. All seven locations share your collection and balance.

## Building a car

Enter any garage in free roam. Use the first row to browse all 15 vehicles, then move down to preview paint, livery, spoiler, trim and underglow. The right stick or Q and E rotates the view. Engine stages improve acceleration and top speed, tires improve grip, and brakes increase stopping power. Upgrades are permanent per car.

The total includes the car if unowned, any finish changes and all new upgrade stages. Confirm Buy & Drive to spend the displayed amount. Back cancels the preview. Changing a cosmetic again costs money. Purchased vehicles remain available and you can switch between them for free.

## Saving and performance

Progress saves locally after purchases, payments, race results and settings changes. Your balance, vehicles, builds, selected car, completed job counts and records persist. You restart in free roam at the quay. A shift or race in progress is not resumed.

The save is normally in `~/.local/share/KazeDrive/KazeDrive/driver.bin`, with SDL following XDG_DATA_HOME if set. Back up the file before deleting a profile.

Deck is the default graphics preset. It adjusts scenery range and shadows when the measured frame rate stays below target. Fast disables dynamic shadows and reduces view distance. Far prioritizes scenery detail. Use `--fast` for a lower-load launch. Pause lets you change time and weather in free roam, adjust the sound or turn on the optional synthesized soundtrack.

Run `./kaze-drive --benchmark --windowed` in a terminal to measure three 1280 × 800 rendering runs. It prints average fps, 99th-percentile frame time and worst frame time. At 60 fps each frame has about 16.67 ms. The benchmark uses scripted camera positions without adaptive reductions and does not change saves. Check sustained gameplay on the actual device as well.
