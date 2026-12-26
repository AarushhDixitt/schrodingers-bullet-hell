# Tachyon Edition: versions

The newest one is on top. The same list is in the game: title page, Revision history.

## 1.7, "Look again" (27 December 2026)

**New**
- An app for Mac, `SBH_TachyonEdition.dmg`: macOS 11 or newer, on Apple's own chips and on Intel. It isn't registered with Apple, so the first time it has to be allowed in System Settings, Privacy & Security. The announcer uses the Mac's own voices.
- The launcher has a button, "Check for updates", at the bottom left. It looks on GitHub for new versions whenever you want, and says when it last looked. F5 does the same.

## 1.6, "Look inside" (27 December 2026)

**New**
- The game runs in a browser: [aarushhdixitt.github.io/schrodingers-bullet-hell/SBH_TachyonEdition/play/](https://aarushhdixitt.github.io/schrodingers-bullet-hell/SBH_TachyonEdition/play/). That is the way to play Tachyon Edition on an iPhone, iPad or Mac. It can go on the Home Screen, starts without a connection after the first time, and keeps its own progress.
- The launcher has a link to the source code on GitHub, at the bottom right.

**Changed**
- The title page on a computer is laid out like a real paper: the contents down the left, the abstract in the middle, Figure 1 on the right and a little dimmer. The button to open the box is coloured. Phones keep their layout and get the new button. Same as in Cloud Edition.
- On a phone held sideways, the pause page has one column when there is nothing to list. Same as in Cloud Edition.
- The launcher looks for a version's download in a way that GitHub's file server always answers.

**Fixed**
- Links in the References and the Credits did nothing when clicked.
- On a phone held sideways, the lines under the abstract could slide behind the button.

## 1.5, "In your pocket" (26 December 2026)

**New**
- An Android app: `SBH_TachyonEdition.apk`. It is the same game, for Android 8 and newer. It plays by touch or with a controller, upright and sideways, and keeps clear of the camera and the round corners.
- On a phone the game buzzes, photos go to the gallery, and the announcer uses the phone's own voices. The back button closes a page or pauses the run. When you leave the app, the run is paused and saved.

**Changed**
- Superdeterminism: the coherence panel shows what your next hit needs. A badge says SAFE or NEEDS 4+, and the numbers of cats that survive are lit. Your own number is always in the row, also when a hit has left you with 3 or 6. The texts by the cats are gone. Same as in Cloud Edition.

**Fixed**
- Controllers didn't vibrate.
- Rounded shapes could have a small light line in them, for example the coherence bar.
- Thin lines were blurred after the window moved to a screen with another zoom.

## 1.4, "A darker box" (26 December 2026)

**Changed, all of it in the launcher**
- The older versions are in a darker box with its own scroll bar, so there is room for many more. What's new and the copies of your progress are in the same kind of box.
- The settings button is a cog now. It looked like a sun.

The game itself is the same as 1.3.

## 1.3, "The launcher" (26 December 2026)

**New**
- A small window opens first: the launcher. PLAY starts the newest version.
- It looks for new versions on GitHub each time it opens. One click installs them, and your progress stays. In its settings you can let it do that by itself.
- "Submission history" lists the older versions. Each can be installed next to the others, played and removed again. Each has its own progress; only an update takes your progress along. Cloud Edition is there too and opens in the browser.
- It shows today's daily, your best result and what's new. "Play it" goes straight into the daily.
- It copies your progress whenever you want, and can bring a copy back.
- It finds damaged files and fetches them again.
- "Skip this window" starts the game straight away. Hold Shift while it starts to see the launcher again.

**Changed**
- The download is called `SBH_TachyonEdition-Launcher.exe` now. It puts the launcher and the game on the PC, so installing still needs no internet. It turns an older installation into the new kind by itself.
- The game is the same as 1.2. The zip still holds only the game, without the launcher.

## 1.2, "Everything fits" (26 December 2026)

**New**
- The pictures in the lab notes are taped to the page in eleven different ways, the same as in Cloud Edition.

**Changed**
- A long name in the lab notes gets smaller instead of pushing its picture off the page.
- In a narrow window the logbook and the table of controls are written in short lines, so that nothing runs off the side.
- Names and countdowns in the arena move in when they would be cut off at the edge of the screen.
- The open tab always scrolls into view.

**Fixed**
- The top of the neutrino's name was missing in its picture.
- The pages of the lab notes kept their old writing size when the window changed.
- The last line of the title page could be too long.

## 1.1, "A way out" (26 December 2026)

**New**
- Minimise and close buttons on the title page.
- A card on the title page that says which edition this is.
- The box opens when the game starts, with its two cats.
- Quitting a run takes one click.
- A button that asks for a second press turns red while it waits.
- Save codes are really in code now, the same in both editions. Old ones no longer load.
- Its own revision history.

**Changed**
- Out of a wormhole, bullets are faint and harmless for 0.2 s, your cats can't be hit for 0.2 s, and you can go in again after 0.5 s.

**Fixed**
- Touching an enemy counted as a bullet.
- A kill could lower a Dutch book multiplier above 16.
- The smaller cat of the easy difficulties didn't count for lasers.
- A finished research programme could count twice.
- Enemies jumped back with some laws at ħ = 1.
- Doppler switched the cosmic expansion off.
- Uncertainty was weaker on fast screens.
- A word in the menus could suddenly turn huge.

## 1.0, "Tachyon Edition" (26 December 2026)

The first finished version, rewritten from nothing in C++ and built on Carbon Lattice. It has everything version 6 of Cloud
Edition has: 40 waves, ten bosses, Endless, Boss rush, the daily, the Research programme, the cabinet, the lab notes and all
the music. It comes with an installer.

## Test versions before 1.0

- **0.9, "Fast":** checked against Cloud Edition number by number, and much faster. F3 shows a speed graph, and a quality setting helps slower computers.
- **0.8, "Every page":** the first one you could play from the title page to the last box, with every menu.
