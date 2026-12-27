# SlimSonix: a slimmed-down Sonix for the Hidizs AP80 Pro Max

A music player for the **Hidizs AP80 Pro Max**: your own files, audiobooks,
YouTube Music and radio. SlimSonix is [Sonix AP80](https://github.com/Fos4ity/sonix-ap80),
the port of [Sonix Player](https://github.com/Tartarus6/sonix-player) to this
player, with the features its maintainer does not use taken out. What is left is
meant to work exactly as it does there: every sound effect, skin, font and icon
pack, Bluetooth, USB DAC mode, Wi-Fi transfer and SonixLink.

Sonix runs from the SD card and the original HiBy OS stays on the player:
when you switch it on, a small menu lets you pick Sonix or HiBy OS (or
[Rockbox](https://www.rockbox.org), if you have it).

**Only for the AP80 Pro Max.** Not for the AP80, AP80 Pro or AP80 Pro-X.

> [!CAUTION]
> **Use at your own risk.** This is a hobby project. It has **not been thoroughly
> tested**, and only on one player. Installing it, and above all flashing the boot
> menu, can damage your player or leave it unable to start. The author gives
> **no warranty** and is **not responsible for any damage** to your device, your
> data or anything else. If you are not comfortable with that, do not install it.

| Home | Rockbox DSP | AutoEQ targets | YouTube Music |
|:---:|:---:|:---:|:---:|
| ![Home screen](ap80/screenshots/home.png) | ![Rockbox DSP](ap80/screenshots/rockbox-dsp.png) | ![AutoEQ target list, targets from AutoEq and PEQdB](ap80/screenshots/autoeq-targets.png) | ![YouTube Music](ap80/screenshots/ytm.png) |

| Not a Thing skin | Not a Thing Light skin | Glass skin | Mosaic skin |
|:---:|:---:|:---:|:---:|
| ![Not a Thing skin](ap80/screenshots/nothing-home.png) | ![Not a Thing Light skin](ap80/screenshots/nothing-light.png) | ![Glass skin](ap80/screenshots/glass-home.png) | ![Mosaic skin with flat square tiles](ap80/screenshots/mosaic-tiles.png) |

| Icon packs and fonts | Whole skin | More accent colours |
|:---:|:---:|:---:|
| ![Phosphor icons, Comfortaa font](ap80/screenshots/phosphor.png) | ![Appearance page with the Not a Thing theme and the Whole skin switch](ap80/screenshots/whole-skin.png) | ![Accent colour card with all 36 colours](ap80/screenshots/more-colours.png) |

Screenshots come from the PC simulator at the AP80's resolution (360x640).

## What was taken out

| Gone | Instead |
|---|---|
| Tidal, Qobuz, Navidrome / Subsonic | YouTube Music and radio stay |
| Podcasts | none; the `Podcast` folder on the card is left alone and stays out of the music library |
| Audiobookshelf | local audiobooks stay; books it downloaded to `Audiobooks/Audiobookshelf/` play as local books, without syncing |
| Last.fm, ListenBrainz, Discover | listening statistics stay, on the player only |
| AirPlay and DLNA | Bluetooth receiver, SonixLink and Wi-Fi transfer stay |
| E-books, Game Boy, Flappy Bird | none |

SlimSonix uses the same folders on the card as Sonix AP80 (`sonix/` and `.local/`),
so settings, library, the YouTube Music sign-in and radio favourites carry over. It
does not delete what the removed features left on the card, so you can go back to
Sonix AP80. If you need one of these features, use Sonix AP80.

**The price of a separate version:** fixes made in Sonix or Sonix AP80 do not arrive
here by themselves. Each one is picked by hand, commit by commit, and the further the
code drifts apart, the more often that will conflict.

## Install

You need the player, its microSD card, a card reader and a computer. Download the
card package from the latest [SlimSonix release](https://github.com/trianayulianto/slimsonix/releases).
The boot menu file, if you need it, comes from the
[Sonix AP80 releases](https://github.com/Fos4ity/sonix-ap80/releases); SlimSonix does not change it.

**1. Put Sonix on the card.** Unzip `slimsonix-sdcard.zip` to the **root of the
SD card**. Then check: `sonix.sh` and the `sonix` folder must sit directly on the
card (for example `E:\sonix.sh`). Windows' *Extract All* and macOS first put
everything into a folder called `slimsonix-sdcard`; if that happened, move its
contents up to the card root. Your music and other files are not touched.

**2. Start it.** Which way depends on what your player shows when you switch it on:

| Your player starts with | Do this | Flashing? |
|---|---|---|
| a menu with ROCKBOX / TOOLS / HIBY PLAYER (you installed Rockbox) | In the menu choose **TOOLS > Run script > sonix.sh**. Done. Optionally do the next row too, to get a SONIX entry. | No |
| straight into HiBy OS (no menu) | Flash the boot menu, below. | Yes, once |

**Flashing the boot menu.** Charge the player. Keep a copy of your original
firmware file. Copy `ap80max-v12-sonix-patched.upt` to the root of the card and
**rename it to `ap80max.upt`**. In HiBy OS go to *System Settings > Firmware
Update > via SD Card > Update System Firmware > OK* and wait until it restarts.
The menu now shows SONIX. Rename or delete `ap80max.upt` on the card afterwards.

The file contains **HiBy firmware 1.2** plus the boot menu: whatever version your
player has now is replaced by 1.2. Your music and the card are not touched.

## Using it

Every time you switch the player on you get **10 seconds** to choose, then your
last choice starts again.

**Straight into Sonix.** Since 1.8 Sonix has a switch, *Settings > System > Boot
straight into Sonix*. With it on, the menu is skipped and Sonix starts at once.
To get the menu back, hold any button other than Power while the player starts
(or delete `sonix/boot_direct.txt` from the card on a computer). The switch needs
the boot menu from the 1.8 release or later; with an older one it is greyed out.

The menu only offers what is really on the card:

| Menu entry | Shown when the card has | |
|---|---|---|
| HIBY PLAYER | always | the original firmware |
| TOOLS | always | Rockbox's tools: Run script, Recovery, Restart... |
| SONIX | `sonix.sh` | starts `sonix/sonix_player` |
| ROCKBOX | `.rockbox/rockbox.ap80max` from a [Rockbox build](https://www.rockbox.org/wiki/HidizsPort) | |

The `.rockbox` folder in the SD card package holds only a short note, not Rockbox,
so it does not add the ROCKBOX entry. You do **not** need Rockbox to use Sonix.

Sonix keeps its things on the card, in the `sonix` folder: the program, its
settings, the YouTube Music sign-in and its log (`sonix_player.log`,
overwritten at every start). It does
not touch HiBy OS's settings. Only Wi-Fi networks are kept by the player's system
itself, so HiBy OS and Sonix share them. Remove the card, or the `sonix` folder,
and the player works as before, with HiBy OS from the menu.

**YouTube Music** works without an account: Wi-Fi is all it needs. What it shows
follows the language you pick in Sonix (English: US). Signing in (likes, your
playlists, and the account's play history) imports the session of a browser
signed in to music.youtube.com, see
[ap80/BUILD.md](ap80/BUILD.md#youtube-music-account).

**Updates** come straight from this repository's [Releases](https://github.com/trianayulianto/slimsonix/releases).
About half a minute after Sonix starts and Wi-Fi is connected, it asks GitHub once
whether a newer release is out and, if so, shows its notes with *Update* and *Later*.
You can also look yourself in *Settings > System > Update Sonix*, and switch the
automatic look off there. An update downloads the SD card package, checks its
SHA-256 against the one GitHub publishes, and replaces only the files in `sonix/`
and `sonix.sh` that changed. The old copies are moved, not deleted, into a folder
`sonix-zaloha-<old version>` on the card (*zaloha* is Czech for backup; the list of
moved files is `zmeny.txt`, *changes*), so you can put
any of them back. Your settings, sign-ins and anything else of yours in `sonix/`
are left alone. Then restart the player. The boot menu (the `.upt` firmware) is
never updated this way: that stays a manual step in HiBy OS.

## If something goes wrong

- **Sonix does not appear in the menu:** `sonix.sh` is not in the root of the card (see step 1).
- **HiBy OS stays on the menu picture:** switch off and on and pick HIBY PLAYER right
  away. The player has little memory and HiBy OS needs a large block of it.
- **The card does not show up on the computer** after you used *ADB start* in TOOLS:
  restart the player.
- **Sonix misbehaves:** right after it happens, leave Sonix and send `sonix/sonix_player.log`
  and `sonix/sonix_log.txt` from the card with your report. Both are overwritten
  at the next start.

### Going back

1. Delete `.rockbox/rb_bl_mode.txt` and `sonix/rb_bl_mode.txt` from the card (the
   last choice of this boot menu). An older menu does not know the SONIX entry: it
   would show TOOLS and wait for a key instead of starting a player.
2. Install the original firmware from [Hidizs](https://www.hidizs.net), or Rockbox's
   patched file, the same way as the boot menu above.
3. Delete `sonix.sh` and the `sonix` folder from the card if you no longer want them.

If the player shows nothing at all: put the original `ap80max.upt` in the root of
the card and switch the player on while holding **Power + Next**; this should start
the firmware update from the card. We have not needed this ourselves, so we cannot
confirm it.

## What you get

Everything SlimSonix does is described in [FEATURES.md](FEATURES.md). The original
[README](README.sonix.md) of Sonix Player is kept for its build notes; it describes the
full player for the HiBy R1 and R3 Pro II. On top of upstream Sonix you get:

- **Hidizs AP80 Pro Max support.** The 360x640 screen, and running from the SD card
  instead of from the firmware.
- **SONIX entry in the boot menu.** Rockbox, Tools, HiBy Player, Sonix.
- **Rockbox DSP.** Rockbox's sound effects inside Sonix: perceptual bass enhancement
  (PBE), bass and treble, auditory fatigue reduction and Haas surround.
  *Music > gear icon > Rockbox DSP.*
- **PEQdB targets for AutoEq.** Downloaded headphone corrections can be re-targeted
  from AutoEq's own target to any curve [PEQdB](https://peqdb.com/) lists in its studio:
  Diamond and Diamond β, PEQdB Ultra and HiFi, HiFiEndgame to MKV, Harman MoA 2025,
  IEF Preference 2025, JM-1, Moondrop VDSF, Knowles, KEMAR KB50xx, older Harman
  curves and plain diffuse field. *PEQ > gear icon > AutoEQ target.*
- **Bit-perfect in the control centre.** A button for the bit-perfect switch;
  add it in *Settings > Control centre*.
- **Skins.** Colour skins in the simple `.theme` format used by
  [Compas player](https://github.com/Starnished66/compas-player), with an
  optional accent colour. 27 are included: Mosaic, Mosaic Light, Not a Thing,
  Not a Thing Light, Glass and Glass Light made for this port, and 21 from
  Compas player (Arctic Glass, Game Boy, Terminal...). With the *Whole skin*
  switch on, Mosaic, Not a Thing and Glass change more than the colours: icons,
  font, Now Playing screen or control centre, depending on the skin.
  *Settings > Appearance.*
- **Accent colours.** 36 ready-made colours, plus hue and saturation sliders
  for any other. *Settings > Appearance > Accent colour.*
- **Fonts and icon packs.** 14 fonts and 8 icon packs to choose from, with previews.
- **YouTube Music.** Search, albums, artists, playlists and playback, with no
  account: Wi-Fi is all it needs. *Streaming mode* in its settings picks between
  Direct (the default: plays from memory, saves no audio on the card) and Cached
  (saves songs on the card and prepares the next ones). The catalogue follows the language you pick in
  Sonix (English: US). Signing in (likes, your playlists, and the account's play
  history) imports the session of a browser signed in to music.youtube.com, see
  [ap80/BUILD.md](ap80/BUILD.md#youtube-music-account).
- **Small fixes for the narrow screen**: scrolling labels, the top bar.
- **USB DAC mode** that plays from a Windows computer, with the equaliser and
  PEQ applied if you want.
- **Energy Saver**, smooth page animations, synced lyrics on every Now Playing
  screen, auto sleep timer.
- **Listening statistics**, star ratings and a full-screen Cover player.
- **Audiobooks** from any folder, with a chapter line and chapter buttons in
  every player.

## What changed in each version

### SlimSonix

Versions start again at 1.0.0 and releases are tagged `slim-v`.

**1.0.0**: Sonix AP80 2.1.2 plus the YouTube Music work done after it, without the
features listed in [What was taken out](#what-was-taken-out). Updates come from this
repository.

### Before SlimSonix: Sonix AP80 1.6 to 2.1.2

The history of the version SlimSonix was cut from, newest at the bottom. Entries about
features that are no longer here were left out; the full list, with a video of the
complete player, is in the [Sonix AP80 README](https://github.com/Fos4ity/sonix-ap80#readme).

New in 1.6, taken from other Sonix forks (see Credits):

- **True crossfade** between tracks, up to 12 seconds. *Music > Crossfade and gapless.*
- **Colour themes, any accent colour and wallpapers** from SonixOS HUE: ready-made
  palettes, hue and saturation sliders, a wallpaper from the card, and pages for how
  the player and the menus are drawn (layouts, cover double-tap, card style).
  *Appearance.* The skins, fonts and icon packs above are all still there.
- **Smaller things**: A-Z index in long lists, hold a button to seek, stop after the
  current track, hidden Wi-Fi networks, the browser remembers its folder, the date
  on the lock screen, a question before adding a track to a playlist twice, and a
  fix for clipping in MSEB's extended bass.

New in 1.7:

- **Rearrange the tiles.** Hold a tile for half a second and carry it to a new
  place, on the main menu, More, Wireless, Streaming, Audiobooks and Music. The
  order is remembered.
- **Appearance, tidied up.** Four groups: theme and colours, font and icons,
  interface, wallpaper and start screen. Colour themes and skins are one list
  now, stepped through with the arrows on the theme card or picked from
  *Theme selector*. Settings that used to be on two pages are on one.
- **Rockbox DSP in the control centre.** An optional button: tap switches the
  effects on and off, hold opens their page. *Settings > Control centre* is
  where buttons are added and removed, with a double tap on a row.
- **Icon packs filled in.** Every pack now covers every icon it should (the
  metronome in Not a Thing, for one), and *Monochrome menu
  icons* draws properly with every pack.
- **Fix**: the clock no longer shows twice after its position is changed.

New in 1.8:

- **Straight into Sonix.** *Settings > System > Boot straight into Sonix* skips
  the boot menu; hold any button other than Power at start to get the menu back.
  Needs the boot menu from this release.
- **Eighteen more AutoEQ targets** from PEQdB, picked from a list, and a
  **bit-perfect button** for the control centre.
- **Faster start.** An icon pack is decoded once and kept on the card, and the
  on-screen keyboards are built when first opened instead of all at startup.
- **Boot menu**: HiBy OS no longer hangs on a frozen picture when it is chosen
  after a long wait in the menu; the menu restarts the player into it instead.

New in 1.9:

- **From upstream Sonix 1.3.3**: the length of every track in the library lists
  (shown after the next full scan), Norwegian and Ukrainian (with a Ukrainian
  keyboard), and a Hebrew font.
- **Boot menu**: Sonix and Rockbox no longer go missing from the menu after a
  cold power-on with a slow SD card. The menu shows at once and adds them as
  soon as the card is ready.

Also in 1.9, more from other Sonix forks (see Credits):

- **Album grid.** Albums, artists and playlists as a grid of covers, two, three
  or four to a line. *Settings > Music > Library > Cover grid* (since 2.0.1).

  | Two to a line | Three to a line |
  |:---:|:---:|
  | ![Album grid, two covers to a line](ap80/screenshots/album-grid-2.png) | ![Album grid, three covers to a line](ap80/screenshots/album-grid-3.png) |

- **Playlists from the card.** Use the `.m3u` files in the `Playlists` folder on
  the card as your playlists, read only. *Music > gear icon > Library.*
- **Lyrics: text size and timing.** The *Aa* button on the lyrics page makes the
  words larger or smaller, and moves synced lyrics 0.1 or 0.5 s sooner or later
  for the track playing; the correction is remembered for that track.
- **Auto sleep timer.** Between two times of your choice (at night, say) the
  sleep timer starts by itself. *Settings > Auto sleep timer.*
- **Whole skin.** A switch under the theme row in *Settings > Appearance*. On, a
  theme changes the whole look: colours, font and icons. Not a Thing gets its own
  font and icons, the Sonix themes bring back the original Sonix look. Off, a
  theme only changes the colours. On a theme that has colours only (the colour
  themes and most skins) the switch is greyed out. It replaces the old
  preset switch for that skin.
- **Fix**: `.m4b` audiobooks from some programs showed 0:00 and did not play.

New in 2.0:

| Mosaic, text look | Mosaic, tiles | Not a Thing turntable | Dotted control centre |
|:---:|:---:|:---:|:---:|
| ![Mosaic skin, text look: the menu as large words](ap80/screenshots/mosaic-text-look.png) | ![Mosaic skin with flat square tiles](ap80/screenshots/mosaic-tiles.png) | ![Not a Thing skin, turntable player](ap80/screenshots/turntable.png) | ![Not a Thing skin, dotted control centre](ap80/screenshots/dotted-control-centre.png) |

- **Mosaic, a new skin of our own.** Black (or white in Mosaic Light), flat
  square colour tiles, its own icon pack and font. Worn as a whole skin it also
  offers a **text look**: the menus become large thin words with the page's
  items in a line under each, rows lose their cards, albums show as a grid with
  a letter tile before each letter, and the player gets a layer of controls you
  pull up from the bottom. *Settings > Appearance > Whole skin options.*
- **Not a Thing: three players and a dotted control centre.** The skin's Now
  Playing page can be the usual one, a **turntable** whose record turns with the
  music, or a **cassette** with turning reels. The control centre can be drawn
  in dots to match the skin's dot font. *Settings > Appearance > Whole skin
  options.*
- **Whole skin options** on a page of their own, and putting a whole skin on is
  quicker: one repaint instead of several.
- **Smooth animations.** Pages glide in and out, and the cover comes forward when
  you pause. Drawing on the AP80 is faster in general: the screen is now sent to
  the panel on its own thread, so motion and touch no longer wait for it.
  *Settings > Appearance > Smooth animations* (on by default).
- **Lyrics work the same on every Now Playing page**: the usual player, the text
  look and the turntable and cassette. Every line follows the *Aa* text size,
  tapping a synced line jumps there, other lyrics can be searched for, and a
  track without lyrics offers to download them.
- **Energy Saver.** Turns Wi-Fi and Bluetooth off while nothing uses them; sound
  is unchanged. *Settings > Power*, or a button you can add to the control centre.
- **SonixOS start screen**, a new start screen style with the Sonix logo, and the
  start screen no longer flickers.
- **Shorter notes** under the settings in all 14 languages, and no settings that
  appeared on two pages.
- **Fixes**: *Boot straight into Sonix* no longer gets stuck greyed out, and it
  waits while the computer has the card over USB; the text look's long names
  scroll instead of being cut off.

New in 2.0.1:

- **Cover grid for artists too.** *Settings > Music > Library > Cover grid*
  is now one choice: Off, Albums, Artists or Both, with the number of covers
  per line below it.
- **Rockbox DSP: Restore default settings** at the bottom of the page puts
  every slider back where it started.

New in 2.0.2:

- **Fix**: the control centre showed an extra button for an unfinished
  feature, which pushed the other buttons out of their places.

New in 2.0.3:

- **Fix**: the time bar on the playing screen could get stuck at 0:00, or
  keep jumping back towards 0:00 while the music played on, until Sonix was
  restarted. It happened when the player missed the moment a seek button on
  a headphone cable remote was let go.

New in 2.0.4:

- **Fix**: the previous and next buttons were the wrong way round. The
  button by the LED is now next (hold to fast-forward) and the one under the
  volume wheel is previous (hold to rewind). If you had already swapped them
  yourself in *Settings > Buttons*, your setting is kept as it is.
- **Easier screenshots**: hold previous + next together. Volume up + power
  still works too. Screenshots must be turned on in *Settings > Buttons*.

New in 2.0.5:

- **Fix: USB DAC mode stayed silent with a Windows computer.** The player
  showed up as a sound output, but its page kept waiting for the computer and
  nothing played. It plays now.
- **Fix: every track listed twice, and "next" stopping the music.** This could
  happen after the SD card was taken away from Sonix and given back while it
  was running (for example around USB DAC mode). It no longer happens, and a
  library that already has the doubles repairs itself the first time the
  update starts. Favourites, play counts and the queue are kept.
- **Fix: audiobooks** no longer crossfade like music.
- **Equaliser in USB DAC mode.** A switch on the USB DAC page applies the
  equaliser, PEQ and MSEB to what the computer plays, with buttons that open
  the equaliser and the PEQ. Not for DSD.
- **Auto power-off after 12, 24 or 48 hours**, next to the shorter times.
  *Settings > Power.*
- **Glass and Glass Light, two new skins.** Worn as a whole skin they bring a
  frosted glass Now Playing screen, a glass menu with thin line icons on a
  soft colour backdrop, and a glass control centre that shows all 16 buttons
  at once. Each of the three can be switched off in *Settings > Appearance >
  Whole skin options.*
- **Glass player with any skin.** *Settings > Music > Player style* has a
  fourth layout, Glass, that works with every theme.

New in 2.0.6:

- **Fix**: on the glass player and the glass control centre, a radio station
  that sends no track title showed the text "radio_title". It now reads
  "Radio", in your language.

New in 2.0.7:

- **36 ready-made accent colours.** *Settings > Appearance > Accent colour*
  now has a **More colours** button under the six circles. It opens 30 more
  colours (pinks, purples, blues, greens, yellows, oranges, earth tones and
  neutrals), so you can pick one with a single tap. The hue and saturation
  sliders are still there for any other colour.
- The Glass, Mosaic and Not a Thing skins have their own accent colour. While
  one of them is on, the accent colour card is faded and a short note says why.

New in 2.0.8:

- **Original player layouts are back.** *Settings > Music > Player style*
  offers Waveform and Alternative again, next to Standard, Square, Carousel
  and Glass.
- **Multi-disc albums are one album.** Albums named like "Album (CD1)" and
  "Album (CD2)", or kept in CD01 / CD02 folders, now show as one album with a
  heading for each disc. Your library is re-sorted once by itself, no rescan.
- **Find tags online.** On an album page tap the magnifier in the corner, or
  choose *Find tags online* in a track's menu. Sonix searches MusicBrainz,
  shows the albums it found and the new titles, and *Apply* fixes them. The
  fixes are kept in Sonix's library (`sonix/tag_fixes.txt`), so your music
  files are never changed; *Original tags* at the top of the results undoes
  them. Needs Wi-Fi.
- **Filter field in the lists.** Albums, artists and the other library lists
  have a field at the top: type a few letters to keep only the matching rows.
- **Natural sort**: "Track 2" now comes before "Track 10".
- **Standby time on a slider**, from 1 minute to 12 hours, plus a *Custom*
  field. *Settings > Power.*
- **YouTube Music plays sooner and more reliably.** A track starts while the
  rest is still downloading, tracks are no longer cut short or skipped, and
  Opus tracks no longer stop early. New: *Start mix* on a song (a radio of
  similar songs), and search finds official playlists.
- **Screensaver visualizer.** With the album cover as the screensaver you can
  add a moving spectrum, Neon or LED. *Settings > Screen > Screensaver >
  Visualizer.*
- **Bigger volume steps**: one press of a volume key can now change the
  volume by up to 10 percent (*Volume steps*).
- **Fix**: on the Music tiles page, swiping on the bottom strip scrolls the
  page first and opens Cover Flow only at the end of the page.
- **Screenshots only with the screen on**, so keys pressed together in a
  pocket no longer save black pictures to the card.

The YouTube Music, list filter, natural sort, standby slider and visualizer
work comes from other Sonix forks, by Triana Yulianto, CookieCaptainD and
mr-f0xx (see Credits). Your sign-ins, keys and settings are kept by the update.

New in 2.1:

- **Listening statistics.** A *Statistics* tile on the Music page: listening time
  and plays for the week, month, year and all time, a chart by day, a calendar
  of the year, and your top artists, albums and tracks. Everything is counted on
  the player; nothing is sent anywhere.
- **Star ratings.** Rate a track from 1 to 5 stars from its menu (*Rate*). A new
  *Top rated* playlist lists tracks with 4 or 5 stars, *All tracks* can be
  sorted by rating, and stars can be shown in the lists (*Music > Library >
  Show ratings*, off by default). Favourites are now a heart.
- **Cover layout.** A new Now Playing layout where the album cover fills the
  screen. Double tap plays or pauses; swipe up for a small control bar with
  shuffle, repeat, lyrics and, for books, chapters. *Settings > Music > Player style.*
- **Every player in one list.** *Player style* now lists all players, grouped:
  the Sonix layouts, the turntable and cassette from Not a Thing, Mosaic, Glass
  and the Cover layout. They can be used with any theme. With *Whole skin* on,
  choosing Not a Thing, Mosaic or Glass also brings that skin's own player; with
  it off, the layout you picked yourself comes back.
- **Audiobooks.**
  - The `Audiobooks` folder is created on the card if it is missing, and an
    empty list says where books go.
  - Any album folder can be turned into a book: select albums and tap the book
    button, or use *Album as audiobook* in a track's menu. Books are then hidden
    from Albums, All tracks and shuffle (switch: *Hide books from Music*).
  - A chapter line in the player ("Chapter 3/12", tap for the list) with
    previous and next chapter buttons; hold the on-screen arrows or use the
    player's side buttons to change chapter.
  - Long book and chapter names scroll.
  - Fix: MP3 books with extra space after the tags now resume where you left
    them instead of at 0:00.
- **Check for new music** without a full rescan: the small button beside the
  magnifier on the Music page, or pull down on that page (switch on in *Music >
  Scan options*). New folders on the card are now scanned by default.
- **Audio quality under the title**, off by default: a quality icon, the format,
  and 24/96 or 320 kbps. *Music > Library > Audio quality.*
- **Tags online**: if MusicBrainz finds the wrong album, *Search differently*
  lets you type the album and artist yourself.
- **Smoother playback on the built-in DAC.** The start of a track is no longer
  cut off, the DAC keeps running between tracks, and gapless playback is on by
  default.
- **More reliable with a difficult card.** If the card comes up read-only at
  power-on, Sonix waits for it and keeps your library and statistics in view
  instead of showing an empty library; a message tells you when changes cannot
  be saved. Sharing the card with a computer over USB no longer crashes Sonix.
- **Smaller things**: the power key wakes the screen as soon as it is pressed;
  an option to hide the back arrow in Now Playing; *Restore defaults* on the
  Appearance and Player style pages; only the two DAC filters the AP80's ES9219
  really has; date and time wheels fit
  the screen; a Norwegian keyboard; an FPS counter in Developer options; lyrics
  search skips empty junk results.
- **From upstream Sonix**: audio quality details, pull to check for new music,
  the Norwegian keyboard, more custom tags read from .m4a/.m4b files, and
  from Sonix 1.3.4 the series part tag for books, better shuffle and shorter
  Ukrainian power-menu labels.

The statistics come from the Rage-os fork, and the power key, back arrow and
star rating ideas from Compas player (see Credits). Your sign-ins, keys and
settings are kept by the update.

New in 2.1.1:

- **Fix: music no longer jumps back on its own with a wired headset remote.**
  Holding a remote button now seeks until you let go, and a hold that never
  ends (for example when the plug is pulled mid-press) is dropped instead of
  moving the music back by 20 seconds.
- **Fix: MP3 audiobooks with several chapters** get the right chapter start
  times (from upstream Sonix).
- **Fix: USB-C headphones keep the sound** when Bluetooth headphones disconnect,
  instead of the sound moving to the empty 3.5 mm jack (from upstream Sonix).
- **USB card sharing** is offered to a computer also when the card was put in
  after the player was switched on.
- **DAC filters**: upstream now names the two ES9219 filter shapes *Linear phase,
  fast roll-off* and *Hybrid, fast roll-off*. This build keeps the AP80's three
  stock menu choices and your saved selection. The last two use the same shape.

The USB card sharing and filter name fixes come from the Jaegerwood fork of
this port (see Credits). Your sign-ins, keys and settings are kept by the update.

New in 2.1.2:

- **SD card check.** *Settings > System > SD card* shows used and free space,
  the file system and whether the card was removed safely. *Check card* finds
  space lost after a power cut or a hard reset and frees it (music stops for
  about a minute; the repair needs 20 % battery or the charger). Errors the
  player cannot fix are left alone, with a hint to check the card on a computer.
- **Level meter** on Now Playing: bars, two dials or a 10-band spectrum under
  the cover. *Settings > Music > Player style > Level meter.*
- **Bluetooth fixes.** A paired car system is reconnected by itself, a stalled
  Bluetooth stream is restarted, and quick track changes over Bluetooth no
  longer skip or cut off the start of the song.
- **Fix: plugging in a USB cable could crash the player and damage the card.**
  The player now asks *Share the card?* each time and never hands the card to
  the computer while Sonix still uses it.
- **Album covers online.** *Find tags online* also shows the cover from the
  Cover Art Archive: *Apply* takes tags and cover, *Cover only* just the cover.
  It is saved as `cover.jpg` in the album folder (an old one is kept as
  `cover.old.jpg`).
- **More lyrics.** The lyrics search also asks NetEase Cloud Music and YouTube
  Music, shows where each result comes from, and lets you edit the title and
  artist and search again.
- **Power-off timer.** *Settings > Power > Power-off timer* switches the player
  off after 15 minutes to 3 hours, even while music plays. Auto power-off when
  idle has its own control-centre button.
- **Top genres** in Listening statistics.

The card check, level meter and spectrum come from Ribbon UI, and the
Bluetooth fixes from the edlf and mr-f0xx Sonix forks (see Credits). Your
sign-ins, keys and settings are kept by the update.

## How it works

```
power on
   └── boot menu (Rockbox bootloader + our patch)
         ├── ROCKBOX       Rockbox, from the SD card
         ├── TOOLS         Rockbox's tools screen
         ├── HIBY PLAYER   the original firmware
         └── SONIX         runs sonix.sh from the SD card  ← added by the AP80 port
```

This repository holds **source code, patches and scripts only**, no firmware.
The ready-made card package is on the [Releases](https://github.com/trianayulianto/slimsonix/releases)
page; you can also build everything yourself.

## Build it yourself

You need a Linux PC (or WSL on Windows) to build. Allow an hour or two the first
time, most of it is the compiler building itself.

**0. Install Rockbox first.** Follow the official
[Rockbox guide for the AP80 Pro Max](https://www.rockbox.org/wiki/HidizsPort). After
this you already have a boot menu with ROCKBOX, TOOLS and HIBY PLAYER.

**1. Build Sonix.**

```
git clone https://github.com/trianayulianto/slimsonix.git
cd slimsonix/sonix-player
make -j8 target
```

**2. Put it on the SD card.**

```
cd ..
./ap80/make_sdcard.sh
```

Copy the *contents* of `ap80/out/` to the root of the SD card. You get `sonix.sh`
and a `sonix` folder there. The same files, zipped, are in `ap80/slimsonix-sdcard.zip`.

**3. Try it, without flashing anything.** In the boot menu choose
**TOOLS > Run script > sonix.sh**. Sonix starts. If this is enough for you, stop here.

**4. Optional: add SONIX to the boot menu.** This is the only step that writes to the
player's firmware. Read [ap80/BUILD.md](ap80/BUILD.md), it is short:

```
# build the boot menu from Rockbox + our patch   -> bootloader.ap80max
# then put it into YOUR firmware file:
./ap80/make_upt.sh ap80max.upt bootloader.ap80max
```

Put the resulting file on the SD card as `ap80max.upt` and install it in HiBy OS:
*System Settings > Firmware Update > via SD Card*.

Going back is the same as for the ready-made files, see [Going back](#going-back).
Everything here is provided **as is, with no warranty**, as the GPL says.

## What is in this repository

| Where | What |
|---|---|
| `sonix-player/` | Sonix Player source with the AP80 changes, minus the removed features |
| `ap80/bootloader/` | Patch for the Rockbox boot menu, and a script to try a build without flashing |
| `ap80/make_upt.sh` | Puts the boot menu into a firmware file you supply |
| `ap80/make_sdcard.sh` | Collects everything that goes on the SD card |
| `ap80/sdcard/` | `sonix.sh` and the extra resources: fonts, icon packs, skins |
| `ap80/tools/` | Scripts that generated the Not a Thing icon tiles and the Doto font variant |
| `docs/`, `tools/`, `screenshots/`, `scripts/` | Notes, host tests and pictures, some of which came with the merged Sonix forks, and upstream's language check |
| `ap80/BUILD.md` | Build details |

Want to see what was removed? SlimSonix starts at commit `25ec9e4`, the last one it
shares with Sonix AP80: `git log 25ec9e4..main` lists what happened since. The port
itself is based on upstream Sonix 1.3.3 (commit `c54f8e4`):
`git diff c54f8e4 main -- sonix-player` gives every change against upstream.

## Online services and your privacy

Sonix works offline. Some features use the internet when you use them, and only
over Wi-Fi:

| Feature | Service | What is sent |
|---|---|---|
| Find tags online | [MusicBrainz](https://musicbrainz.org) | the album and artist name you look up |
| Download lyrics | [LRCLIB](https://lrclib.net), [NetEase Cloud Music](https://music.163.com) and YouTube Music | the title and artist of the track |
| Album covers in Find tags online | [Cover Art Archive](https://coverartarchive.org) | the MusicBrainz ID of the album you look up |
| YouTube Music | YouTube Music | your searches and what you play there; with your account if you sign in |
| Radio | [radio-browser.info](https://www.radio-browser.info) and the station | your station searches; the station sees that you listen |
| Updates | GitHub | a check for a new release of this repository |
| Automatic time zone | ip-api.com / geojs.io | only the request (like any web request, it shows your IP address) |

Listening statistics, ratings and your library stay on the card.

## Credits: what we borrowed and from whom

SlimSonix stands on other people's work. Thank you. "This port" below means Sonix AP80.
Some rows are for features SlimSonix no longer has (Navidrome / Subsonic,
Audiobookshelf, Last.fm, Discover); they stay as part of its history.

| What | From | Author(s) | Licence |
|---|---|---|---|
| The AP80 Pro Max port that SlimSonix is cut from | [Sonix AP80](https://github.com/Fos4ity/sonix-ap80) | Fos4ity | GPL v3 |
| The player itself | [Sonix Player](https://github.com/Tartarus6/sonix-player) | Tartarus6, started by Jepl4r / M4ttia | GPL v3 |
| Boot menu | Rockbox, [`bootloader/hibyos_linux.c`](https://github.com/Rockbox/rockbox/blob/master/bootloader/hibyos_linux.c) | Amaury Pouly, Marcin Bukat, Roman Stolyarov, Solomon Peachy | GPL v2 or later |
| AP80 Pro Max port of Rockbox | [Rockbox HidizsPort](https://www.rockbox.org/wiki/HidizsPort) | the Rockbox team | GPL v2 or later |
| Firmware repacking script | Rockbox, [`tools/r1_patcher/r1_patcher.sh`](https://github.com/Rockbox/rockbox/blob/master/tools/r1_patcher/r1_patcher.sh) | the Rockbox team | GPL v2 or later |
| Bass enhancement (PBE) | Rockbox, [`lib/rbcodec/dsp/pbe.c`](https://github.com/Rockbox/rockbox/blob/master/lib/rbcodec/dsp/pbe.c) | Chiwen Chang | GPL v2 or later |
| Auditory fatigue reduction | Rockbox, [`lib/rbcodec/dsp/afr.c`](https://github.com/Rockbox/rockbox/blob/master/lib/rbcodec/dsp/afr.c) | Chiwen Chang | GPL v2 or later |
| Haas surround | Rockbox, [`lib/rbcodec/dsp/surround.c`](https://github.com/Rockbox/rockbox/blob/master/lib/rbcodec/dsp/surround.c) | Chiwen Chang | GPL v2 or later |
| Bass / treble | Rockbox, [`lib/rbcodec/dsp/tone_controls.c`](https://github.com/Rockbox/rockbox/blob/master/lib/rbcodec/dsp/tone_controls.c) | Thom Johansen, Michael Sevakis | GPL v2 or later |
| Compiler toolchain | Rockbox, `rockboxdev.sh` (already used by Sonix) | the Rockbox team | GPL v2 or later |
| Crossfade, A-Z index, hold-to-seek, stop after track, hidden Wi-Fi, browser memory, lock screen date, duplicate prompt, MSEB fix, Navidrome / Subsonic | [CookieCaptainD/sonix-player](https://github.com/CookieCaptainD/sonix-player) | CookieCaptainD | GPL v3 |
| Theme presets, accent hue and saturation, wallpapers, player and menu style pages | [SonixOS HUE](https://github.com/Xkalin1990/SonixOS-HUE) | Xkalin1990 | GPL v3 |
| Audiobookshelf | [Sonix Audiobooks](https://github.com/yetisoldier/sonix-audiobooks) | yetisoldier | GPL v3 |
| Equaliser and PEQ in USB DAC mode, auto power-off after 12 / 24 / 48 hours | Sonix Player pull requests 141 and 167 | CookieCaptainD | GPL v3 |
| Glass Now Playing screen and glass control centre (fitted here to the AP80's screen and turned into a skin) | Sonix Player pull requests 159 and 160 | David Charles | GPL v3 |
| Album grid | [jgancedo/sonix-player](https://github.com/jgancedo/sonix-player) (`feature/album-grid`) | Jaime Gancedo | GPL v3 |
| Playlists from the card's Playlists folder | [cbec-dev/sonix-player](https://github.com/cbec-dev/sonix-player) (`sd-playlists`) | cbec-dev | GPL v3 |
| Last.fm QR sign-in, auto sleep timer | [CookieCaptainD/sonix-player](https://github.com/CookieCaptainD/sonix-player) (`feat/lastfm-token-auth`, `feat/issue-41-auto-sleep`) | CookieCaptainD | GPL v3 |
| Lyrics text size and per-track timing (idea, table, offset handling; rewritten here) | [mr-f0xx/sonix-player-tempotec-v1](https://github.com/mr-f0xx/sonix-player-tempotec-v1) | mr-f0xx | GPL v3 |
| YouTube Music: playback starts from a prebuffer while the rest downloads, tracks no longer cut short or skipped, Opus early-stop fix, Start mix and official playlist search | [trianayulianto/sonix-ap80](https://github.com/trianayulianto/sonix-ap80) (fork of this port) | Triana Yulianto | GPL v3 |
| YouTube Music: recovering from requests YouTube turns away (repeat on a new connection, a visitor id per client that is replaced when refused) | [MetrolistGroup/innertubex](https://github.com/MetrolistGroup/innertubex), [MorpheApp/morphe-patches](https://github.com/MorpheApp/morphe-patches) | Metrolist and Morphe contributors | GPL v3 |
| Search inside album and artist lists, natural sort ("Track 2" before "Track 10"), standby time on a slider (1 to 720 minutes) | [CookieCaptainD/sonix-player](https://github.com/CookieCaptainD/sonix-player) (`feat/search-filter-clean`, `feat/natural-sort-keys`, `fix/standby-custom-time-rebased`) | CookieCaptainD | GPL v3 |
| Screensaver spectrum visualizer (Neon and LED), larger volume key step | [mr-f0xx/sonix-player-tempotec-v1](https://github.com/mr-f0xx/sonix-player-tempotec-v1) | mr-f0xx | GPL v3 |
| Listening statistics (time and plays per week, month, year and all time, a chart by day, a calendar of the year, top artists, albums and tracks), fitted here to the AP80's screen | [hkhrithik007/Rage-os](https://github.com/hkhrithik007/Rage-os) (Sonix fork for the HiBy R1) | Hrithik Sharma (hkhrithik007) | GPL v3 |
| Audio quality details under the title, pull to check for new music | Sonix Player pull request 176 and the pull-to-check change | Ruben | GPL v3 |
| Norwegian keyboard | Sonix Player pull request 107 | davralin | GPL v3 |
| More custom tags read from .m4a/.m4b files | Sonix Player | Berlioz Ubiquitus | GPL v3 |
| Last.fm sign-in fixes | Sonix Player | Tartarus6, CookieCaptainD | GPL v3 |
| Series part tag for books, xorshift64* shuffle, shorter Ukrainian power-menu labels (from Sonix 1.3.4) | Sonix Player pull requests 78, 191 and 140 | ShawnTheBeachy, endgame47 (Marc Aarts), CookieCaptainD | GPL v3 |
| Similar artists, artist pictures and fan counts for Discover | [Deezer](https://developers.deezer.com) public API | Deezer | data from the service, no code |
| Album and track data for Find tags online | [MusicBrainz](https://musicbrainz.org) | the MusicBrainz community | CC0 data |
| Downloaded lyrics | [LRCLIB](https://lrclib.net) (already used by Sonix) | the LRCLIB community | data from the service |
| MP3 chapter count fix | Sonix Player pull request 114 | Ed Johnson-Williams | GPL v3 |
| USB-C headphones keep the sound after Bluetooth disconnects | Sonix Player pull request 201 | prasenjit-mitra | GPL v3 |
| USB card sharing for a card inserted after start-up, ES9219 filter names from the datasheet | [Jaegerwood/sonix-ap80](https://github.com/Jaegerwood/sonix-ap80) (fork of this port) | Rob Rogers (Jaegerwood) | GPL v3 |
| SD card check and repair (FAT32 and exFAT lost space), level meter, dials and spectrum on Now Playing | [Ribbon UI](https://github.com/Drane22/Ribbon-UI) (Sonix fork) | Drane22 | GPL v3 |
| Bluetooth: car reconnect, stalled stream recovery | [mr-f0xx/sonix-player-tempotec-v1](https://github.com/mr-f0xx/sonix-player-tempotec-v1) | mr-f0xx | GPL v3 |
| Bluetooth: no skipped or cut-off songs on quick track changes | [edlf/sonix-player](https://github.com/edlf/sonix-player) | edlf | GPL v3 |
| Album covers | [Cover Art Archive](https://coverartarchive.org) | the Internet Archive and MusicBrainz communities | covers from the service |
| More downloaded lyrics | NetEase Cloud Music, YouTube Music | their services | data from the service |
| `.m4b` files that showed 0:00 | [chrsgrhm/sonix-player](https://github.com/chrsgrhm/sonix-player) | Chris Graham | GPL v3 |
| Target curves for AutoEq (Diamond β, HiFiEndgame, PEQdB Ultra and the others in the list) | [PEQdB](https://peqdb.com/) studio; the curves' own authors are named there (Diamond: S. Chala, *An Optimized Headphone Target Response Curve*) | PEQdB and the authors of each curve | curve values only, as differences from AutoEq's target |
| AutoEq targets the differences are taken from | [AutoEq](https://github.com/jaakkopasanen/AutoEq) `targets/` | Jaakko Pasanen | curve values only |
| Headphone corrections | [AutoEq](https://github.com/jaakkopasanen/AutoEq) (already used by Sonix) | Jaakko Pasanen | MIT |
| Screen wakes when the power key goes down, Now Playing without the back arrow, star ratings with a by-rating order, screenshot keys only with the screen on (ideas; written anew here for Sonix) | [Compas player](https://github.com/Starnished66/compas-player) | Starnished66 and the Compas contributors | GPL v3 |
| Skin file format and 21 skins | [Compas player](https://github.com/Starnished66/compas-player) | Starnished66 and the Compas contributors | GPL v3 (format and `.theme` files, no code taken; see `themes/CREDITS.txt`) |
| Icons | [Lucide](https://lucide.dev), [Phosphor](https://phosphoricons.com), [Fluent UI System Icons](https://github.com/microsoft/fluentui-system-icons) (Mosaic pack) | their contributors | ISC, MIT, MIT |
| SonixOS start screen (logo mark and word) | [Sonix Player](https://github.com/Tartarus6/sonix-player) boot logo | the Sonix authors | GPL v3 |
| Fonts | Inter, Lexend, Nunito, Noto Sans, Source Sans 3, Atkinson Hyperlegible, Comfortaa, JetBrains Mono, Merriweather, Oswald, Quicksand, Space Grotesk, Doto; Open Sans (Mosaic font) | their designers | SIL OFL 1.1; Open Sans: Apache 2.0 (licence file next to each font) |

The Rockbox effects were rewritten from fixed point to floating point to fit Sonix's
audio path; the original copyright notices are kept in
[`sonix-player/src/system/audio/pbe.c`](sonix-player/src/system/audio/pbe.c).

Not affiliated with Hidizs, HiBy, Rockbox, Google or the Sonix authors.
All product names belong to their owners.

## Support

The AP80 Pro Max port is the work of Fos4ity. If it is useful to you, you can
[buy them a coffee](https://buymeacoffee.com/Fos4). It is entirely optional.

The player itself is the work of the Sonix authors. If you like Sonix, please
support them too: [Ko-fi of the original author](https://ko-fi.com/m4ttia59438),
and see the [upstream project](https://github.com/Tartarus6/sonix-player).

## Licence

GPL v3, the same as Sonix Player, see [LICENSE](LICENSE). The parts taken from
Rockbox are GPL v2 *or later*, which allows using them under v3. The boot menu
patch and `ap80/make_upt.sh` stay GPL v2 or later, like the Rockbox files they change.
