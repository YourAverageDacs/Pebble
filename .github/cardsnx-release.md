**Pebble** is a bubble-style HOME screen for modded Switch consoles (V1, V2 and Lite), built on [CardsNX](https://github.com/ad3333m/CardsNX) by ad3333m. Licensed GPL-3, as CardsNX is.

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
| A | Open |
| + | Options |
| X | Close the running software |
| L | Discord |
| R | Quick Settings |
| ZL / ZR | Previous / next category |
| Up / Down | Move, and scroll to the next screenful |
| Up from the top row | Music and Settings |

### Wallpapers
**Settings > Customisation > Background**: Pebble's moving wallpaper, or your own. Put files in `sdmc:/config/CardsNX/my-pictures` (also read: `config/CardsNX/backgrounds`, `switch/CardsNX/lockscreen`, `wallpapers`).
- Still: JPG, PNG, WEBP, BMP
- Live: GIF, up to 48 MB (shown at up to 640 px wide and 32 frames). MP4 and animated WEBP do not work.

**Settings > Customisation > Moving background** turns the movement of Pebble's wallpaper off.

### Lock screen
Your picture on a page in a dark frame, with the time and date and a lifted top-right corner. The page follows your finger, in any direction down or to the left, at your speed. Flick it or drag it far and it comes off; let go early or drag it back and it settles again. Any button also peels it. Then enter your password if you have one.

- **Settings > Lock screen > Lock screen** turns it on or off (on by default in Pebble).
- **Picture**: choose what's on the page.
- **Password**: 4 to 8 D-pad presses. Without one, peeling goes straight to HOME.
- **Unlock animation**: Bubble pop, Rain drop, Float up, Burst or Flip.
- **Try the lock screen** shows it right away.

### Status bar
**Settings > Customisation > Status bar** shows or hides the console's temperature (**Temperature in the bar**) and the SD card's free space (**Free space in the bar**).
