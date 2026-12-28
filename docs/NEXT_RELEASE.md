# Next release: what has changed since 1.1.1

The running list for the next release post. Add a line here when something is merged into `main`. At release time, copy
everything between the two lines marked **POST** into [RELEASE_NOTES.md](RELEASE_NOTES.md) under `# GT4 R-Spec <version>`, then
empty this file for the version after it. The [notes for us](#notes-for-us-not-for-the-post) at the end stay out of the post.

Covers `v1.1.1` to `bb20fabc` (2026-12-27). The version is not set yet; the modding guide's new parts were written for **1.2.0**.

---

<!-- POST: start -->

**GT4 SpecII Revisited is now GT4 R-Spec.** It is the same game with a new name, logo and icon. Your saves, settings and mods stay where they are.

## ⚠️ ONLINE PLAY REQUIRES THIS VERSION

**EVERYONE YOU RACE ONLINE MUST UPDATE. VERSION 1.1.1 AND ALL OLDER VERSIONS CANNOT RACE WITH THIS ONE. OFFLINE PLAY IS NOT AFFECTED.**

Cars' movement is now sent more exactly between players, which older versions cannot read.

Finish any suspended race before you update: a suspended race only resumes in the version that saved it.

## Highlights

- **R-Spec's own menus now look like Gran Turismo 4's**, and the menus fill a wide screen
- **A new online lobby** in the game's own style
- **Spectator mode:** watch online races in the game, or start watching from the website
- **Replays of online races**, to watch again and save
- **Mod cars can do much more:** liveries you pick like paint, body kits at the dealer, their own sounds, their own parts, combined turbo, supercharger and NA tuning, and exhaust smoke

## GT4 R-Spec changes

### New menus in Gran Turismo 4's own style
- **R-Spec Menu and Settings** (the old GT4R menu) are now pages of the game's own menus, with its pictures, fonts, sounds and page changes. Controls, Saved games, Quick race, Event creator, Car database and Save editor have the new look too
- **Menus fill a wide screen:** the lobby, the leaderboard and the GT Mode map use the full width, and the other pages' backgrounds reach the edges. Text and buttons keep their normal shape. To go back, set **Settings > Display > Game menus** to 4:3
- **R-Spec button:** a small button at the top left of the title and the GT Mode map, with a PlayStation or Xbox icon to match your controller
- **Go Back and Exit Game:** the green button in the R-Spec Menu takes you back to the title or the GT Mode map you came from, and a new red one closes the game
- **Title screen:** Leaderboards, R-Spec Settings and Resume Race are in the title's own list
- **Suspend & Exit** is in the pause menu itself
- **Questions and notices** use the game's own dialog box
- **On-screen keyboard:** the game's own name entry keyboard, for a controller, mouse or finger
- Online Battle, Leaderboards, Resume Race and Suspend & Exit are translated into Spanish, French, Italian and German

### New online lobby
- The whole lobby is rebuilt in the game's own style: the first page, the lobby list, the room, the course list, the rules, the car picker and the chat
- **Online Battle** is also on Arcade's Mode Selection page
- The public lobby list clears itself when it stops getting updates, instead of showing lobbies that closed long ago
- Choosing a lobby that has just closed takes you back to a fresh list and says so, instead of "The host refused: no session with that code"
- Your own camera, gauge and transmission sound settings are used online, and Spec II's driving aids work there

### Spectator mode
- **Watch online races**, even ones already under way: choose a race marked as watchable in **Internet Lobbies**, then **Watch**
- L1 / R1 change the car, and Cross switches between the TV cameras and a chase view
- **From the website:** gtmods.site shows which races can be watched, with a Watch button that opens the game. Other sites can do the same with the public lobby API
- Up to 32 people can watch a race. They take no place in it, and guests send nothing extra
- **Hosts choose:** the **Spectators** option in the lobby is on by default. Only lobbies made through the relay server can be watched, not local network ones

### Replays of online races
- **Watch your last online race again** with every car as you saw it, then the results: press Triangle on the results page, or choose your own name in the lobby and **Watch the last race's replay**. The lobby carries on while you watch, and a race you are ready for closes the replay and takes you to the grid
- **Save it:** press Square on the results at the replay's end, or choose **Save the last race's replay** in the lobby. Saved races are in the **Replay Theater** and play offline. A replay takes about 155 KB per car for each minute
- If a mod car from the race is no longer installed, the car it was made from stands in for it
- Replays you saved before still play. **Version 1.1.1 and older cannot open replays of online races**
- Only the race's players get a replay, not spectators. To turn recording off, set `record_replays = off` under `[online]` in `config.ini`

### Online leaderboard
- A new page in the game's own style, with the website's filters: track, class, drivetrain, car, and stock or tuned
- Open it from the title or from its own place on the GT Mode map
- It now loads for players who use a VPN

### Mod cars: liveries and body kits
- **Liveries you pick like paint:** when you buy a mod car in GT Mode, its liveries are listed on the color page after its paints. The car keeps the livery in your garage, races, replays and photos
- **Livery color chips** show the livery's own colors, up to four
- **Body kits at the dealer:** a car with kits is listed once, and L2 / R2, a click or a tap chooses the kit. The car on show, price, figures and colors change with it
- A repaint at GT Auto takes the livery off. Liveries are not offered in Arcade or Quick race, and other players online see the paint under it

### Mod cars: sounds
- **Every mod car can have its own sounds** without changing any other car: engine, exhaust (also a different one per muffler), turbo whistle, blow-off valve, gear whine and backfire
- The sounds travel with the car online, so other players hear them too
- **Sound pack tool:** `tools/soundpack.py` makes engine and exhaust sounds from WAV recordings, with a guide in [MODDING.md](https://github.com/sxdot/GT4-SpecII-Revisited/blob/main/docs/MODDING.md#sound-packs)

### Mod cars: parts and tuning
- **Mod cars choose their own parts:** which ones they come with, which ones the tune shop sells and what those cost. Before, a mod car always had its donor car's parts
- Parts can also come from a second donor car
- **NA tuning, a turbo and a supercharger together:** a mod car can come with all three, and their power gains multiply

### Tuning: power parts add up
- **NA tuning, a turbo and a supercharger now work together** on every car that can buy more than one of them, disc cars and mod cars alike. Before, fitting one took the others off, so the car only had the power of the last one
- The tune shop shows the power of the whole combination before you buy. Take any of them off again on the car's settings page
- Cars you already own keep the parts they have on. Fit the others again on the settings page

### Mod cars: exhaust smoke
- **Smoke from the exhaust,** such as a diesel's black smoke. Mod makers choose the color, thickness, size and how much there is at idle
- Smoke can follow the revs, for example none at low revs and full smoke from 3,400 rpm

### Valencia in GT Mode
- **GT Mode's World Circuits now have Valencia** (Circuit Ricardo Tormo), after Sarthe II, for practice, photo drive and the event synthesizer. It is also in the Event creator and Quick race. Arcade and online already had it

### Mod courses in more places
- **Mod courses are on Arcade's course pages and in GT Mode's course halls**, beside the game's own, for races, practice, free run and photo drive. Before, only Quick race and the Event creator had them
- **Mod courses online:** the host can choose one in the lobby. Courses under 32 MB are sent to players who do not have them, before the race. Larger ones must be downloaded beforehand, and the lobby says who still needs them
- Having mod courses installed no longer keeps your laps on the game's own courses off the leaderboard
- **Courses can bring their own photo, logo, map and small picture.** The game makes any that are missing
- Mod makers choose the page a course is on, write its description, and can add a reverse direction

### Disc images
More patched versions of Spec II v1.10 now start, offline and online. All are made from the **USA** Gran Turismo 4 Online Public Beta:

1. Spec II v1.10
2. with the PSP cars patch v1.0.1
3. with the NTSC-J intro and combined music patch
4. with PSP cars and the music patch
5. with the LM Restoration patch V2.4
6. with LM Restoration and the music patch
7. with PSP cars and LM Restoration
8. with PSP cars, LM Restoration and the music patch

**Every other image is still refused.** The checksums are in the [README](https://github.com/sxdot/GT4-SpecII-Revisited/blob/main/README.md). They can all meet in the same lobbies, but a car that a patch adds or changes can only race when every player's disc has the same one.

### Gran Turismo 7 style race display
- **New option, off by default:** **Settings > Display > Race display** changes the race display to the style of Gran Turismo 7, with a leaderboard of names and live gaps. License tests, B-spec, replays and two-player races keep the original display

### Races of more than six cars
- **The start list shows the whole field:** the page before a race used to stop at six cars, however many were racing. It now opens around your own place, and Up / Down, L1 / R1, the mouse wheel or a tap go through the rest
- Arcade's race page shows every car's power in your own unit. The other cars' used to be PS under an HP heading
- Custom races keep the opponents you chose when you raise their number

### Fixes
- Garage cars show the same horsepower in GT Mode's garage, the online lobby and its car picker. An S2000 LM of 545 HP was shown as 553 HP or 544 HP
- The Mercedes-Benz classics dealer no longer stops with an error at a car without a description
- A race can be suspended with more than 256 mods installed, and in GT Mode with a Spec II save
- The car database no longer ends the game over a tune shop list it cannot read
- Paint chips with full red show their own color. Some yellows were drawn green

## Changes from GT4 Revisited (upstream)

### Driving and controls
- **Mouse steering** in races, with the mouse buttons as gas and brake if you like (Settings > Controls)
- **Rumble strength** slider for each player
- Xbox trigger rumble follows the trigger strength setting
- The handbrake is released when the computer takes over after the finish

### Races and replays
- **Quick races and custom races without opponents**
- **Pit stops show in replays**, Dive Replay included, and the pit crew moves as in the original game
- **The original game's wheel blur**
- Races fade in, and replays fade out
- B-spec standing starts open on your car, then cut to the course cameras
- Cameras and race settings changed in the pre-race Options are used in the race
- Cars stay sunlit above the tunnel at Mid-Field Raceway
- Shadows are back on the race display's text and on the car in the gap display

### Menus
- **Zoom in on cars** with the mouse wheel or a pinch
- 3D resolution shows its size in pixels
- Japanese song titles show correctly
- Resume and Delete on the suspended race page can be tapped

### Mods
- **Shader mods:** change colors, add glow or fog and more. They show on garage and showroom cars too
- **Different wheels front and rear**, or one for each corner, and a mod car's own tire pictures
- **Prize car roulette:** a mod event with two to four prize cars picks one as Gran Turismo 3 does
- Mod events can have a title and description in each language, and rally events keep their difficulty level
- Mod makers can have their own brochure pictures at the dealer
- `driver = left` or `right` chooses the side a mod car's driver sits on
- Quick race can draw Arcade's opponents on mod courses with a rolling start
- Faster start with large texture packs that are turned off, and larger sky pictures are accepted

### Graphics, Android and stability
- **Android thermal control:** lowers the frame rate as the phone warms up, never below 60 fps, and raises it again as it cools (Settings > Display, Automatic by default)
- **Frame rate target:** 30, 60, 90 or 120 fps, or Unlimited (Settings > Display)
- **Faster menus:** the menus do less work for each picture
- **Android disc picker:** your disc choice is kept if Android restarts the game while Files is open
- Fixed a crash at the start of a race with OpenGL ES on Mesa drivers
- Fixed tire spray with Vulkan, and lighting on Android and Quest
- Fixed brake lamps on mod cars, and wheel highlights that glowed too much, with modern lighting

**Thanks** to FLA-FLAN for the Gran Turismo 7 style display, and to Matthew Pulsipher and the GT4 Revisited contributors, among them MrGarapablo, Alexun78, gtpdz, vlad-artyomov, Alejandro-Suarez and armagan.

<!-- POST: end -->

---

## Notes for us, not for the post

### Not in `main` yet: add to the post only once merged

| Branch | What it would add |
|---|---|
| `car-select-layer` | PR 78's car select layer, made for the lobby's older pages: it would have to be redone for the new ones. Its start list and horsepower fixes are in the post |
| `gt3-physics-option` | an option to race with Gran Turismo 3's physics |
| `gt3-course-roads` | Gran Turismo 3 courses from a mod |
| `android-armv7-gles` | 32-bit Android (on hold, never run on a device) |

### To do before publishing

- [ ] Set the version in `CMakeLists.txt` (still 1.1.1)
- [x] (27 December) Update the live relay (arch-build) to the one built from `main`: without it races of this version cannot be watched. It interrupts open lobbies, so only on sx's word
- [ ] Set the relays' `latest` and `min_online` to the new version
- [ ] Check that the Watch button on gtmods.site opens a race with the release build

### Little or not tested

- **Windows, Android, macOS and iOS:** the new menus, lobby, spectating and online replays were only tried on Linux
- **Online:** real internet races with the new version, more than two players in replays and spectating, and a full race with a mod car's own sounds
- **Touch and controllers:** the new keyboard, menus and lobby with a finger or a real pad
- **From upstream:** mouse steering, rumble strength, pit stops in replays and the prize roulette were built but not played here
- **iOS:** the 1.1.1 app has not been confirmed on a device; issue 86 reports that an iPhone cannot read the disc image
