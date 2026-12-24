# Kaze Drive | Driver guide

Choose **Start Driving** at the main menu to begin in Sakura Quay with a Kaze RS, ¥6,500 and access to three work vehicles. There is no compulsory tutorial. Head north over the Asahi bridge for Hikari City, turn west for Kasumi or follow the south shore to Aobane. Shiro Pass runs along the northern edge of the island.

## Launch on Windows

1. On a 64-bit Windows 10 or 11 PC, extract the full ZIP to a folder you can write to.
2. Open **KazeDrive** and run **KazeDrive.exe**. Keep the included SDL2.dll and assets folder beside the executable. This test build is unsigned.
3. Click a menu item or use the arrow keys and Enter. Right-click or press Esc to go back. A controller also works. The game requires an OpenGL 3.3 graphics driver.

## Launch on Steam Deck

1. Switch to Desktop Mode. Extract the entire Linux archive, for example into a Games folder in your home directory. Keep the executable and the assets folder together.
2. Run `kaze-drive` to play. If your extractor removed its execution permission, open its properties in Dolphin and enable **Is executable** in Permissions.
3. For Gaming Mode, add the executable to Steam as a non-Steam game. Leave forced compatibility tools off. Use a standard gamepad layout with analog triggers. Set the display to 1280 × 800.
4. Launch from Steam. Press Menu and open Controls for the in-game guide. To show your frame rate, press Menu, then Y, then RB. Turn on **FPS Counter** in Display.

The executable targets x86-64 Linux. It uses SDL2, desktop OpenGL 3.3, the GNU C++ runtime and zlib. It runs offline and launches fullscreen. To launch in a window, add `--windowed` to the launch options.

## Steam library art

Both downloads include a [Steam-Art folder](Steam-Art/README.txt) with actual game views and the menu artwork. In Steam’s desktop client, open the shortcut’s **Properties**, click its icon and select **icon.png** on Deck or **KazeDrive.ico** on Windows. The Windows executable also contains the icon.

On the game page, right-click the background. Use **Set Custom Background** with **hero.jpg** and **Set Custom Logo** with **logo.png**. On a library tile use **Manage → Set Custom Artwork**. Use **cover.jpg** for the tall tile and **banner.jpg** for the wide Recent Games tile.

## Choose a resolution

Open **Settings** from the main menu, press **Y** in Pause or use **F2** while driving. Switch to **Display** with RB or E and choose **Screen Mode & Resolution**. Use Left and Right on **Screen Mode** and **Resolution**. Fullscreen offers **Native** for a borderless desktop view and the modes reported by your monitor. Windowed offers common sizes up to your desktop resolution. Select **Apply**, then press Enter or A within 12 seconds to save. Esc or B restores the old settings. The preview also reverts automatically if you wait.

F11 switches modes for this session. To recover from a display problem, start with `KazeDrive.exe --windowed` on Windows or `./kaze-drive --windowed` on Linux and select Settings → Display again.

## Controls

These are the defaults. In **Settings → Controls**, choose a driving action, move left or right to the keyboard or controller column and press Enter or A. Then press the new key or button, pull a trigger or move a stick in one direction. Assigning an occupied control swaps the two actions. Press Esc or Menu to cancel a binding. You can also click a cell and use the mouse wheel to scroll.

To **unassign** a control, highlight its cell and press **X**, **Backspace** or **Delete** before starting capture, or click **Clear Binding**. The other column stays unchanged. After you start capture, X can itself be assigned. D-pad Right starts free. Press **Menu**, then **Y** to open Settings.

**L4, L5, R4 and R5** are bindable when the controller reports them separately. If pressing one during capture does nothing or gives you another gamepad button, enable the back grips in Steam Input and give each grip its own unused key, such as F6 through F9. Then capture each grip in the **keyboard** column in the game. This keeps the controller column available for your ordinary buttons.

**Focus Mode** and **Nitrous Mode** each have Hold and Toggle. With Toggle, press once to start and again to stop. An empty meter, pausing, a reset or falling into the water clears the toggle. **Restore All Controls** returns both input devices and both modes to their defaults. Use Save & Back to keep your changes.

Menu and map navigation, pause and fullscreen shortcuts stay fixed. The driver guide and driving prompts show the new bindings. The arrow-key and right Shift shortcuts are available while their matching actions retain the default bindings and the shortcut keys are free.

| Action | Steam Deck or gamepad | Keyboard |
|---|---|---|
| Accelerate | RT | W or Up |
| Brake, then reverse | LT | S or Down |
| Steer | Left stick | A and D or Left and Right |
| Hold nitrous after fitting a kit | A | Left Ctrl |
| Handbrake or tap to drift | X | Space |
| Focus, hold to use | RB | Either Shift |
| Look left, right, up and down | Right stick | Q, E, I and K |
| Change view | Click right stick | C |
| Reset to road | LB | R |
| Enter a garage or open its location on the island map | D-pad Up | G |
| Open or close the island map | View | M |
| Move the map cursor | Left stick | Mouse or WASD |
| Snap to the next pin in a direction | D-pad | Arrow keys |
| Cycle parking locations on the map opened with View or M | X | G |
| Zoom out or in | LB or RB | Mouse wheel or Q and E |
| Pan when zoomed | Right stick | Drag with middle mouse button |
| Recenter map | Click left stick | R |
| Set or clear a route | A | Left click or Enter |
| Fast travel to garage or quick race at selected pin | Y | J |
| Enter a race at its roadside start | D-pad Up | G or Enter |
| Switch Settings tabs | LB or RB | Q and E |
| Accept a street duel | Y | J |
| Decline a street duel | B | N |
| Quick save | Click left stick | F5 |
| Change radio station | D-pad Left | T |
| Start work | Y | J |
| Pause | Menu | Esc |
| Open Settings while playing | Menu, then Y | F2 or Esc, then Settings |
| Driver guide on the road | D-pad Down | F1 |
| Select row or event | D-pad or left stick Up and Down | Up and Down |
| Change item or difficulty | D-pad Left and Right | Left and Right |
| Accept | A | Enter |
| Back | B | Esc |
| Fullscreen toggle | Launch option | F11 |

## Nitrous

At any mint G tuning garage, highlight **Nitrous** below Brakes, choose a stage and confirm **Buy & Drive**. Each kit belongs to one vehicle, including work vehicles. The blue Nitrous meter below Focus appears once the kit is installed.

| Stage | Price to add this stage | Total from stock | Full tank |
|---|---|---|---|
| 1 | ¥1,800 | ¥1,800 | 2.5 seconds |
| 2 | ¥3,600 | ¥5,400 | 3.5 seconds |
| 3 | ¥5,400 | ¥10,800 | 4.5 seconds |

By default, hold **A or Left Ctrl** on a clear straight for extra acceleration and a higher speed limit. Release the button to save the rest of the tank. The tank refills while moving forward after a short delay. Drift to refill faster. The foot brake, handbrake, reverse and jumps interrupt the boost. Starting a grid race gives you a full tank. Road resets keep your current fuel.

## Grip, drift and Focus

For a clean corner, brake before the turn and ease onto the throttle as you straighten the wheel. Steering gets less sensitive at high speed. Rain reduces grip. The starter coupe reaches about 199 km/h on flat grass and 228 km/h on gravel, compared with 242 km/h on asphalt. Rough ground adds rolling resistance as speed rises. The 4×4 and rally car retain more of their road speed. City blocks, garage aprons and the container terminal count as paved.

To drift, enter a bend above 31 km/h, steer and **tap X or Space**. Leave the throttle on and keep some steering input to hold the slide. You can also tap the brake while accelerating into a bend. Countersteer, straighten the wheel or lift to recover grip. The brush strokes and tire marks follow the rear wheels. Chain slides less than 1.35 seconds apart to build a score. Pause shows your best. Tire noise changes with speed, slip, rain and road surface. Set **Settings → Driving & Audio → Drift Sound** to zero to mute the slide without muting the engine or radio.

By default, hold RB or Shift to use Focus. A full meter lasts about 8.7 seconds. The world runs at 23.5% speed and you get extra steering control. You can enter a drift with Focus active or activate Focus mid-slide. Release the button to recharge. Drifting helps recharge it faster.

At a garage, select **Drift Art** to preview Neon Ink, Sakura petals, Lightning, Embers or Clean. A change costs ¥350 per car. Clean keeps tire marks. Light Glow adds colored light under drift effects and nitrous jets. Live wet reflections show them on rain-soaked roads.

## Contact on the road and off it

A sideswipe can move you across a lane while preserving much of your forward speed. A hit near a bumper can spin a car. Keep steering through the contact and ease off the throttle if the rear steps out. Buses and refuse trucks are much harder to push than hatchbacks. Parked cars can be nudged out of a bay and their brakes will slow them down again.

Low roadside brush bends and slows you slightly. Home hedges, bamboo stems and tree trunks are solid, including the green street trees in Hikari. A glancing impact can deflect your car around the trunk, and a head-on hit can stop you.

## Night driving

The headlights come on automatically. The beams follow your car's nose as you climb or descend. You can turn the wheels at a stop and the light stays put. For a night drive, head up Shiro Pass and switch between the chase and hood cameras with **R3** or **C**.

The **Deck**, **Ultra** and **Extreme** presets use **Ultra Soft** shadows. Vehicles, hill crests and walls can block your headlights.

## Weather and water

In free roam, open **Pause → Weather** and press left or right to choose Clear, Cloudy, Rain, Storm or Fog. The cycle continues from there. Storm brings gusts, heavier rain, lightning and delayed thunder. When the rain clears, the road stays wet for a while. Slow down in fog and use the minimap to anticipate bends.

Head east from Sakura Quay to watch the ferry and sailboats. You can drive into the harbour, river or sea. After the splash, the game returns you to a clear spot about ten metres inland, facing away from the water. A bridge stays drivable all the way across. If you go over the side, you return to the same bridge facing along the road. Traffic is checked again after the splash. At Aobane Docks, drive west through the yellow port gate. Follow the marked truck lane past the freight shed and container stacks to the Kaze Maru. Watch the cranes move loads over the quay.

**Asahi Pier** is just south of the bridge between Hikari and Sakura Quay. Turn east under the illuminated sign and follow the lights along the pier. Drive past the stalls or under the banked coaster to see the swing carousel. The rides are animated scenery.

Recovery costs no money. Your current shift or race continues, including the timer. Saving during the fall records a dry position in free roam.

## Using the island map

Press **View** on a controller or **M** on the keyboard. All 40 locations share one map. Pink chevrons mark the nine race starts, mint G symbols mark the seven tuning garages, blue and violet P symbols mark four public car parks, gold flowers mark the twelve landmarks, and orange ramps mark eight stunts. A small tick marks a win, collected stamp or broken poster.

Move the cursor over a symbol to preview the road route and distance. Select it with A, Enter or a left click. Pick the same symbol again to clear the route. Selecting empty space creates a waypoint on the nearest road. Follow the mint arrows on the pavement, or gold arrows during jobs. They turn at junctions and reroute when you miss a turn. Use the right stick to look around once you resume driving. During a race or job you can open the same map to inspect the route. Your objective stays active and A or Enter resumes the drive.

Drive through the gold stamp at each place in free roam. Each of the 12 stamps pays ¥700 once, refills Focus and stays marked as visited. Try the Asahi Pier at dusk, the old ferry from the western bridge or the lantern stalls below Kasumi Castle. Your pause menu shows the total collected.

**Sunrise Drive** on the main menu starts you at Sakura Quay facing the volcano. **Sunrise Here** in Pause sets dawn at your current location. Time and weather keep cycling as you drive.

## Parking, jumps and gravel trails

Open the map with **View or M** and tap **X or G** to focus a parking entrance. Repeat to visit the other pins. Choose **Hikari Sky Park** or **Aobane Rooftop** for an open roof. **Hikari Underpass** is beneath a department store and **Kasumi Basement** is under an inn. Each site has three floors. Look for the P signs among Hikari’s shopfronts, the orange steelwork at Aobane and the tiled gateway at Kasumi. The mint G garages handle customization.

For the closest rooftop from Sakura Quay, drive north across the bridge, turn left at the first junction and follow the blue P signs to Hikari Sky Park. Enter through the south gate. In free roam the minimap switches to a north-up floor plan. The white arrow shows your position and heading.

- **Mint leads to the next level.** Turn right as you enter, then left onto the ramp along the east wall. On level 2, turn left at the landing, left into the centre aisle and left again to reach the next ramp.
- **Yellow leads out.** Cross the rear aisle to the opposite wall and take the west ramp. From level 3, follow the yellow loop on level 2 to the next west ramp. On level 1, continue straight through the separate exit to the street.

The same markings work underground. Mint takes you deeper, and yellow brings you back up. You can back off a ramp if you miss a turn.

For a first jump, select **Bay Launch**. Turn toward the striped ramp at the end of the route, line up between the marker posts and hold the accelerator. Six sites have a jump and two have a ground-level poster. Each poster you smash in free roam pays ¥1,000 once and restores Focus. Your poster count stays on the island map. Wooden crates at the jumps and in parking areas break apart and reset after you leave.

The thin tan lines on the map are six gravel trails. Follow the green TRAIL signs off the asphalt. The wheel tracks give more grip than the surrounding grass.

## Traffic and street duels

City lights cycle through green, amber and red. Both directions stop briefly before the cross street opens. Nearby traffic slows for queues and for a stopped car ahead. Buses slow earlier for turns. Drivers check the outgoing lane before entering a junction and take turns at conflicting crossings. If two cars get stuck against one another, they try to back clear. After a prolonged deadlock the blocked driver can rejoin in a gap further back on the same road. Race opponents compete through the junctions.

Drive a non-work car in free roam without a GPS route. When you're moving with traffic, a nearby driver may flash a **Race Me?** invitation. Press **Y or J** to race, **B or N** to decline, or let the invitation expire. Accepting starts a rolling one-on-one race with that same driver. You keep your speed and position. Follow the gates to a randomly chosen finish along the road. Traffic stays on the course. Your rival checks for gaps, attempts passes, brakes behind a queue and can back out of a jam. Look for blue exhaust flames when the rival uses nitrous.

Street duels are always **Hard**. Win for **¥4,500**. Second place earns nothing. Duels leave your selected race difficulty unchanged. Pause and choose Abandon Event to leave early.

## Racing

For the longest race, choose **Island Loop** on the east road north of Aobane. Its single 15.36 km lap covers the northern pass, the outer western road, Kasumi, the southern coast and Aobane. The map highlights the selected course in pink and the drive to its start in mint.

Drive to a pink double-chevron start. Press **D-pad Up** on the controller or **G or Enter** on the keyboard when the Enter Race prompt appears. Choose a difficulty with Left or Right and confirm with A or Enter. Back cancels without starting. For a shortcut, select a race on the island map and press Y or J to open the same entry screen.

The entry screen shows your car’s rated top speed, the five rivals’ speed range and their nitrous stage. The grid adapts to your engine, brakes, tire grip and nitrous. Easy rivals leave their boost off. Hard rivals brake later and can use a limited power increase to recover lost ground.

Race five rivals through the mint gates in order. The gate posts follow the slope of the road. The checkered finish banner appears at the final checkpoint of an accepted race. Rivals brake for corners and can be pushed off line in collisions. The gold dot on the minimap marks the next gate. A race reset returns you to the last gate with a two-second penalty.

| Finish | Easy | Normal | Hard |
|---|---:|---:|---:|
| 1st | ¥6,000 | ¥9,000 | ¥13,500 |
| 2nd | ¥3,600 | ¥5,400 | ¥8,100 |
| 3rd | ¥1,800 | ¥2,700 | ¥4,050 |
| 4th through 6th | ¥0 | ¥0 | ¥0 |

When you finish, keep driving. The brief slow-motion finish flows into free roam. The results panel shows times for drivers who finished and the distances other rivals had left when you crossed. Press Y or J to replay, B or Esc to hide the panel, or let it fade away. Pause and select Abandon Event to leave an unfinished race or job. The island map keeps your best times and marks races you have won.

## Earning money on the road

Select one of the three work vehicles in the garage and confirm Drive. Tap Y or J to accept a shift from your current position. Your vehicle keeps its heading and speed. Follow the gold road arrows to the first stop. The route updates after each stop and recalculates if you miss a turn. Stop in each gold ring for 1.25 seconds. The route indicator points to the next turn or stop. Release both triggers once stopped so you don't reverse out of the ring.

| Vehicle | Job and pay |
|---|---|
| Hoshi Cab | Pick up a passenger and drive to the destination. The fare starts at ¥5,000 and falls with travel time to a minimum of ¥1,250. The clock starts on pickup. Later fares rotate through the three cities. |
| Aoi Liner | Drive a six-stop bus line. Each passenger pays ¥300 when they get off. Deliver all 29 for ¥8,700. |
| Eco Haul | Load six bins, then deliver the whole load to the dump. The dump pays ¥850 per bin, totaling ¥5,100. |

## Finding a garage

Look for mint G signs on the roadside and minimap. There are seven garages at Sakura Quay, Hikari West, Shiro Pass, Kasumi, Ume Valley, Nagisa Coast and Aobane.

- In free roam, press D-pad Up or G near a garage to enter. Away from garages and races this opens the island map focused on the nearest garage. Use B or Esc to close the map.
- Select a mint G pin on the map. Press A or Enter for directions. The route recalculates if you go off course.
- Press Y or J with a mint G selected to fast-travel there for free. When you exit, you'll be parked outside that location. All seven garages share your collection and balance.

## Building a car

Enter any garage in free roam. Use the first row to browse all 15 vehicles, then move down to preview paint, livery, spoiler, trim and underglow. The right stick or Q and E rotates the view. Engine stages improve acceleration and top speed, tires improve grip, and brakes increase stopping power. Upgrades are permanent per car.

The total includes the car if unowned, any finish changes and all new upgrade stages. Confirm Buy & Drive to spend the displayed amount. Back cancels the preview. Changing a cosmetic again costs money. Purchased vehicles remain available and you can switch between them for free.

## Saving and performance

Use **Save Game** in Pause, click the left stick or press F5. The game also saves automatically about every 45 seconds of driving, when you quit, and after purchases, payments, stamps, results and settings changes. **Continue** restores your free-roam position, heading, car, camera, time and weather. It keeps your wallet, builds, job counts, stamps and records. An unfinished race or shift returns you to the last saved free-roam position.

Version 10 imports saves from versions 1 through 9.1. The previous D-pad Right shortcut for Settings is cleared on import. You can reassign it in Controls. If you saved on the old ramp between levels 2 and 3, Continue puts you at the same height on the new route, facing the same destination. Earlier builds cannot read the new KZ09 format. Keep a backup of driver.bin if you plan to switch versions. The game also keeps a .bak file of the previous readable save.

On Windows the save is normally in `%APPDATA%\KazeDrive\KazeDrive\driver.bin`. On Linux the default is `~/.local/share/KazeDrive/KazeDrive/driver.bin`, with SDL following XDG_DATA_HOME if set. To transfer progress manually, close the game on both machines, back up any existing saves and copy driver.bin into the target save folder. Screen settings carry over too. Use Native when changing monitors.

## Graphics and controls

Open **Settings** in the main menu or Pause. In a race or job the timer stops while the menu is open. Use **LB / RB** or **Q / E** to change tabs. Move up and down to select a row. Change it with Left and Right. You can also click a tab, click a value or turn the mouse wheel. **Save & Back** returns to the previous screen. Race difficulty is locked while an event is active.

**Deck** is the default and now matches **Extreme**. Adaptive Quality starts off. To opt in, go to **Settings → Graphics → Adaptive Quality** and switch it on. This creates a Custom preset. Existing Custom values are preserved when you load a save.

For a performance check, set Weather to Storm in Pause and drive past the lit buildings in Hikari City. To reduce the load manually, change **Wet Reflections** from Live to High or lower Render Scale to 125%.

| Preset | Rendering |
|---|---|
| Fast | 80% scale, 630 m view distance, dynamic shadows and light halos off |
| Deck | 150% scale, 2,600 m range, 730 m scenery detail, Ultra Soft shadows, live reflections and extra particles |
| High | 100% scale, 1,510 m range, more detail, stronger light glow, reflections and particles |
| Ultra | 125% scale, 2,000 m range and a 4,096 × 4,096 shadow map |
| Extreme | 150% scale, 2,600 m range, 730 m scenery detail, live wet-road reflections and extra particles |
| Custom | Adjust any graphics row to copy the active preset into Custom. Switching to a preset and back preserves your custom values. |

Render scale changes the 3D scene from 70% to 175%. The HUD stays at display resolution. Higher scales need more GPU time. Use Display for resolution, field of view, impact shake and the FPS counter. Driving & Audio includes stick response, volume, radio, race difficulty, drift audio, the Spotify browser shortcut and the control guide.

Use `--fast` for a lower-load launch. Add `--extreme` to the benchmark command to measure the highest preset. Pause lets you change time and weather in free roam.

Run `./kaze-drive --benchmark --windowed` in a terminal to measure three 1280 × 800 rendering runs. It prints average fps, 99th-percentile frame time and worst frame time. At 60 fps each frame has about 16.67 ms. The benchmark uses scripted camera positions without adaptive reductions and does not change saves. Check sustained gameplay on the actual device as well.

## Radio and Spotify

Press **D-pad Left or T** to change stations. Each station has one 90-second stereo instrumental that loops and resumes where you left off during the session. Select Off to hear just the driving sounds.

| Station | Track | Style |
|---|---|---|
| Pass FM | Redline Ascent | Eurobeat |
| Coast FM | Bayside Drive | City pop |
| Night FM | After Midnight | Drift phonk |

The three tracks were generated for Kaze Drive with OpenAI Sound, then normalized, faded at the ends and encoded for the game. The MP3 decoder is [minimp3](https://github.com/lieff/minimp3), distributed under CC0.

**Settings → Driving & Audio → Open Spotify** asks your system browser to open the Spotify web player and switches the game radio off when the request succeeds. Sign in, start a playlist and return to the game. Spotify handles your account and playback externally. Kaze Drive never sees your credentials. If Gaming Mode cannot launch the browser, open Spotify separately in Desktop Mode and set Radio to Off. Engine, tire and weather sounds still play.
