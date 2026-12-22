![Re:Nano](docs/nano/header.png)

**English** | [Русский](README.ru.md)

Re:Nano is custom firmware for the FiiO SNOWSKY ECHO NANO.

**[Download 1.4.0](https://github.com/byrilo/re-nano/releases/download/v1.4.0/Re-Nano-1.4.0.zip)** · [Install](#installation) · [Daily Mix](#daily-mix) · [Nano Cat](#nano-cat) · [Recovery](#recovery)

The download is a patcher. It needs the original 3.0.0 image and won’t accept 3.1.0.

## Installation

<img align="right" src="docs/nano/install.png" width="104" alt="Nano with a microSD card">

> For the ECHO NANO only. Installing custom firmware can leave the player unusable. Back up your files and prepare the recovery image before updating.

1. Extract the ZIP. Put [FiiO’s 3.0.0 image](https://fiio.com/newsinfo/1154991.html) next to `apply.py`. Keep the name `NANOV300.IMG`.
2. Run `py apply.py` on Windows or `python3 apply.py` on Linux or macOS. Use Python 3.8 or newer. Wait for OK next to both Custom and Recovery.
3. Turn the player off, remove the microSD card and connect USB. Copy Custom/NANOV300.IMG to the root of the player’s internal storage.
4. Eject the player safely, unplug it and restart. Wait for the update to finish. About shows 7.2.0.
5. Put the card back in and run Media Library → Media Library Refresh.

## Listening

If you turn the player off during a song, it resumes from the same spot when you turn it back on. To skip auto-resume once, pause and wait three seconds before switching off. To disable it, go to Music Settings → Auto Resume.

Shuffle in the main menu plays songs from the whole card. To shuffle just one album, open its folder, press Previous on the first track and select Shuffle. Selecting a track in the file browser restores the normal order.

Music Settings → Idle Cat turns on the screensaver. The cat appears after five seconds without input on Now Playing. Any button dismisses it. The screen still turns off at the usual time.

<p align="center"><img src="docs/media/idle-cat.gif" width="384" alt="Nano"></p>

## Folders and M3U playlists

Open **Media Library → M3U Playlist**, choose a `.m3u` file, then pick a song. Only folders and playlists appear here. You can add a playlist without rescanning if its songs are already in the active library.

In File Browser, press Back during playback to return to the album folder. If a playlist is missing there, open it through M3U Playlist.

Track Order applies to the drive you indexed. You can browse the other drive without rescanning. Switching drives pauses playback.

When you open TF Card, the player offers to refresh the library if the index is empty, marked out of date or belongs to internal storage. If you decline, it won’t ask again until you leave the browser.

## Daily Mix

<img align="right" src="docs/nano/mix.png" width="104" alt="Nano with a record">

Select the record in the main menu. By default, Daily Mix shuffles 25 favorites with 25 other songs picked at random. A heart marks each favorite. If you have no favorites, all 50 songs are random. A song can only appear once, so smaller libraries get shorter mixes.

The player saves the queue and your position on the card. Press Back during playback to return to the current song in the list.

To make a new mix, hold Next in the list. For more options, highlight the first track and press Previous to open New / Settings.

In Mix Settings, choose the length (1–100 tracks) and how many favorites to include. Press OK to edit a number, adjust it with Previous or Next, then press OK again. Choose Save & Mix to apply the changes.

If your favorites disappeared after an update, choose Restore Favs and confirm twice. This works only if the list is empty and the library order hasn’t changed.

## Library and audio

The library compares full album names, so albums that share the first four letters stay separate. You can browse by track artist or album artist. Recent Albums lists the newest folders first.

<details>
<summary>Track order and numbered filenames</summary>

Open Music Settings → Track Order. The default, Track No. / Date, sorts tagged tracks by disc and track number first. For unnumbered tracks, the player checks filename prefixes, then file creation time on the card, oldest first. Ties keep card order.

Prefixes such as `01.` and `02 -` count when most files in the folder have consecutive numbers starting at 1, with no gaps or duplicates, up to 99. You can also choose File Name, Card Order or Date Added.

The player keeps your previous setting after an update. After changing the order, run Media Library → Media Library Refresh. On FAT32 cards the file browser uses this order too.

</details>

<details>
<summary>Gapless playback · CUE, FLAC and MP3</summary>

Turn on Settings → Music Settings → Gapless Playback. This feature is experimental.

| Format | Requirements |
| --- | --- |
| CUE | Play adjacent tracks from the same file through the media library. |
| FLAC | Both files must have the same sample rate, bit depth and channel count. |
| MP3 | 44.1 kHz stereo with a Xing or Info header and encoder delay and padding data. You may hear a click between tracks. |

Daily Mix, Shuffle, Repeat One, Play One and A–B repeat use the standard track transition.

<details>
<summary>Combine an MP3 album into one FLAC file with a CUE sheet</summary>

If you hear clicks between tracks, try the album conversion tool in the [source code](https://github.com/byrilo/re-nano/tree/v1.4.0). Install FFmpeg and pass the tracks in playback order.

```sh
python tools/mp3_album.py Album 01.mp3 02.mp3 03.mp3
```

Copy the Album folder to the card and refresh the media library.

</details>

</details>

<details>
<summary>Other changes from FiiO 3.0.0</summary>

- The player backs up nonempty favorites lists to the card.
- Unsupported files are skipped silently. Playback stops after ten failures in a row.
- Play mode and Folder Jumping Song survive updates.
- The CPU runs at a lower clock speed during playback and can sleep between events.
- [Startup](docs/media/startup.gif) and [shutdown](docs/media/shutdown.gif) use Re:Nano artwork.

</details>

## Nano Cat

Select the cat in the main menu. Next jumps over a chimney. Previous ducks under a bird. Press OK to pause or resume, or to try again after a crash. Hold OK to exit.

Collisions follow the pixels you see on screen. Day and night alternate every 20 seconds. The game speeds up after about 14 and 34 seconds, each time starting with the next obstacle.

<p align="center"><img src="docs/media/nano-cat.gif" width="384" alt="Nano Cat"></p>

### How to unlock the visualizers

Points only count within a single run. When the game ends, it tells you which scenes you unlocked. Pick one in Music Settings → Visualizer. Resetting the player settings locks the extra scenes again.

| Cat · available from the start | Tunnel · 25 points |
| :---: | :---: |
| ![Cat](docs/media/cat.png) | ![Tunnel](docs/media/tunnel.png) |
| **City · 50 points** | **Orbit · 100 points** |
| ![City](docs/media/city.png) | ![Orbit](docs/media/orbit.png) |

On Now Playing, double-press Next to see the progress bar. Double-press it again to see the visualizer.

## Recovery

<img align="right" src="docs/nano/recovery.png" width="104" alt="Nano with a wrench">

To go back to FiiO 3.0.0, follow the installation steps with `Recovery/NANOV300.IMG`. The player installs the newer image by date. Recovery uses `20270209`, one day after Re:Nano 1.4.0 (`20270208`). To reinstall Re:Nano afterwards, [build an image with a later date](UPSTREAM.md#build-date).

<details>
<summary>Files on the microSD card</summary>

| Files | Purpose |
| --- | --- |
| `DMIXQUA.DAT`, `DMIXQUB.DAT` | Daily Mix queue, position and settings |
| `DMIXFVA.DAT`, `DMIXFVB.DAT` | Favorites backups |
| `NANOAUTO.DAT` | Auto-resume marker |
| `CFWLOG.TXT` | Library refresh log. Only diagnostic builds write `CFWGAP.TXT`. |

</details>

## Acknowledgments

Thanks to Marek Pleskac for [the original firmware patches](https://github.com/maaraneasi/nanitecfw/tree/e16fe09) and the build tools that Re:Nano uses.

[Build from source](UPSTREAM.md) · [Release notes](https://github.com/byrilo/re-nano/releases) · [Known issues](UPSTREAM.md#known-issues) · [MIT license](LICENSE)
