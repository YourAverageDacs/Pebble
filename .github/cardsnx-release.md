**PebblesNX** (Pebble) is a bubble-style HOME screen for modded Switch consoles (V1, V2 and Lite), built on [CardsNX](https://github.com/ad3333m/CardsNX) by ad3333m. Licensed GPL-3, as CardsNX is.

### Install
You need a Switch running Atmosphère.

1. Back up your SD card, or at least its `atmosphere`, `switch` and `config` folders.
2. Download **HomeNX-full.zip** from the [latest release](https://github.com/YourAverageDacs/Pebble/releases/tag/latest).
3. Turn the console fully off and put the SD card in a computer.
4. Extract the zip to the root of the SD card, merging folders and replacing files.
5. Put the card back and boot your CFW as usual. Pebble is your HOME menu.

If HOME looks different (you used CardsNX before), choose **Settings > Customisation > Style > Pebble**.

**Black screen?** Delete `atmosphere/contents/0100000000001000` from the SD card. The normal HOME menu comes back.

### Controls
| Button | Does |
|---|---|
| A | Open a game's start screen (A again: Start) |
| + | Options |
| X | Close the running software |
| L | Discord (can be turned off in Settings > Quick Tabs) |
| R | Quick Settings (can be turned off too) |
| ZL / ZR | Previous / next category |
| Up / Down | Move, and scroll to the next screenful |
| Up from the top row | Music and Settings (Classic bar: your user bubble) |
| Right, past the last bubble of a row | Recents Tab |

### Start screen and Recents Tab
Opening a game shows its page first: your picture, a gear for the game's options, and **Start**. **+** also opens the options, **B** goes back.

With the **Recents Tab** on, games you opened wait to the right of HOME, newest first, turning in depth as you scroll. A home icon and dots at the top show where you are. Move with Left / Right on either stick or the D-pad, or swipe. **Peel** a page away (drag its top-right corner, or press **Y**) to remove it. Peeling a running game closes it.

- **Pictures**: gear > Pictures > **Start screen picture** (the peelable page) or **Start button picture**. Both come from SteamGridDB or your `my-pictures` folder.
- **Start** shows the game's title picture (+ > Title picture) when it has one, unless you chose a Start button picture.
- **Settings > Pebble Settings > Recents indicator**: on HOME, dots at the bottom, an arrow at the right, or nothing.
- **Settings > Pebble Settings > Recents Tab** and **Start screen** turn each on or off.

### Pebble Settings
With the Pebble style, **Settings > Pebble Settings** holds everything Pebble's: the **Settings and Music theme** (Dark frosted or Aero), **Wobble effect** (Off, Low, Medium, High), **Rumble**, **Frame rate** (60 or 30 fps), the status bar (**Pebble** or **Classic**), battery percentage, Recents Tab, the start screen, game art on the page, the start screen's black bar, the unlock animation and the lock screen's border.

**Quick Tabs**, in the same place, turns L and R on or off and picks the Quick Settings theme (**Default** or **Aero**).

The **Classic** status bar holds the home and recents indicator, the clock, the battery and a bubble with who's playing (tap it, or press **Up** from the top row and **A**, to change user). **Settings** and **Music** are cards on the **Nintendo** page; change categories with **ZL / ZR**; notifications open with **-**.

With **Game art on the page** off, the start page is peelable suede, in the game card's colour or your own (**Pick a suede colour**: a HEX code, or hue, saturation and brightness).

Styles are now **Default** and **Pebble**.

### Wallpapers
**Settings > Customisation > Background**: Pebble's moving wallpaper, or your own. Put files in `sdmc:/config/CardsNX/my-pictures` (also read: `config/CardsNX/backgrounds`, `switch/CardsNX/lockscreen`, `wallpapers`).
- Still: JPG, PNG, WEBP, BMP
- Live: GIF, up to 48 MB (shown at up to 640 px wide and 32 frames). MP4 and animated WEBP do not work.

**Settings > Pebble Settings > Moving wallpaper** turns the movement of Pebble's wallpaper off.

### Lock screen
Your picture on a page in a dark frame, with the time and date and a lifted top-right corner. The page follows your finger, in any direction down or to the left, at your speed. Flick it or drag it far and it comes off; let go early or drag it back and it settles again. Any button also peels it. Then enter your password if you have one.

- **Settings > Lock screen > Lock screen** turns it on or off (on by default in Pebble).
- **Picture**: choose what's on the page.
- **Border**: Dark, Blend with picture, or Stretch picture.
- **Password**: 4 to 8 D-pad presses. Without one, peeling goes straight to HOME.
- **Unlock animation**: Classic (new, the default), Bubble pop, Rain drop, Float up, Burst or Flip.
- **Try the lock screen** shows it right away.

### Sounds
Pebble has its own sounds, built in. To replace one, put a WAV with its name in `switch/CardsNX/sounds/pebble/`: navigation, activation, confirm, launch_game, show_modal, hide_modal, tab_transition, toggle_on, toggle_off, peel, unlock. **Settings** still turns sounds off or changes their volume.

### Status bar
**Settings > Pebble Settings** shows or hides the console's temperature (**Temperature in the bar**) and the SD card's free space (**Free space in the bar**).
