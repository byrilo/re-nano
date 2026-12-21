![Re:Nano](docs/nano/header.png)

**English** | [Русский](README.ru.md)

I made **Re:Nano** for my **FiiO SNOWSKY ECHO NANO**. I wanted to turn it on and hear the rest of the song, shuffle one album at a time and keep my favorites after an update. The cat came later.

**[Download 1.3.0](https://github.com/byrilo/re-nano/releases/download/v1.3.0/Re-Nano-1.3.0.zip)** · [Install](#installation) · [Daily Mix](#daily-mix) · [Nano Cat](#nano-cat) · [Recovery](#recovery)

The ZIP contains a patcher. You’ll need the official **FiiO 3.0.0** image. Version 3.1.0 won’t work as input.

## Installation

<img align="right" src="docs/nano/install.png" width="104" alt="Nano with a microSD card">

> For the ECHO NANO only. Installing custom firmware can leave the player unusable. Back up your files and prepare the recovery image before updating.

1. Extract the ZIP. Put [FiiO’s 3.0.0 image](https://fiio.com/newsinfo/1154991.html) next to `apply.py`. Keep the name `NANOV300.IMG`.
2. Run `py apply.py` on Windows or `python3 apply.py` on Linux or macOS. Use Python 3.8 or newer. Wait for **OK** next to both **Custom** and **Recovery**.
3. Turn the player off, remove the microSD card and connect USB. Copy **Custom/NANOV300.IMG** to the root of the player’s internal storage.
4. Eject the player safely, unplug it and restart. Wait for the update to finish. **About** shows **7.2.0**.
5. Put the card back in and run **Media Library → Media Library Refresh**.

## Listening

**Auto Resume** picks up where you stopped. To start in silence next time, pause for three seconds before powering off. To always start at the menu, turn off **Music Settings → Auto Resume**.

**Shuffle** in the main menu covers the whole card. For one album, open its folder, press Previous on the first track and confirm **Shuffle**. Pick a track in the file browser to play in order again.

**Idle Cat** is off by default. Enable it in **Music Settings → Idle Cat**. After five seconds on Now Playing, Nano peeks over the edge. Press a button to hide him. The usual screen timeout still applies.

<p align="center"><img src="docs/media/idle-cat.gif" width="384" alt="Nano"></p>

## Daily Mix

<img align="right" src="docs/nano/mix.png" width="104" alt="Nano with a record">

Open the record icon for **25 favorites and 25 random songs**, shuffled together without repeats. Hearts mark favorites. If one group runs short, the other fills the gaps. A smaller library plays in full.

The queue and your place are saved on the card. **MIX 3/15** means track three of fifteen. Back returns to that track.

With the first track selected, tap Previous to expand **New / Settings**.

- **New Mix** creates a fresh mix. You can also hold Next while browsing the list.
- **Mix Settings** lets you choose 1 to 100 tracks and how many should be favorites. Press Confirm, adjust the number with Previous or Next, press Confirm again, then choose **Save & Mix**.
- **Restore Favs** restores your favorites if the list is empty and the library order is unchanged. Confirm twice.

## Library and audio

Re:Nano compares full names when scanning, so similar names stay separate. Browse by track artist or album artist. Recent Albums uses folder creation dates, newest first.

<details>
<summary>Track order and numbered filenames</summary>

**Track order.** Open **Music Settings → Track Order**. The default, **Track No. / Date**, sorts tagged tracks by disc and track number first. For unnumbered tracks, the player checks filename prefixes, then file creation time on the card, oldest first. Ties keep card order.

Prefixes such as `01.` and `02 -` count when most files in the folder have consecutive numbers starting at 1, with no gaps or duplicates, up to 99. You can also choose File Name, Card Order or Date Added.

**Check your selection after upgrading.** The player keeps your previous setting. After changing it, run **Media Library → Media Library Refresh**. On FAT32, this order also applies in File Browser.

</details>

<details>
<summary>Gapless playback · CUE, FLAC and MP3</summary>

Turn on **Settings → Music Settings → Gapless Playback**. This feature is experimental.

| Format | Requirements |
| --- | --- |
| CUE | Play adjacent tracks from the same file through the media library. |
| FLAC | Both files must have the same sample rate, bit depth and channel count. |
| MP3 | 44.1 kHz stereo with a Xing or Info header and encoder delay and padding data. You may hear a click between tracks. |

Daily Mix, Shuffle, Repeat One, Play One and A–B repeat use the standard track transition.

<details>
<summary>Combine an MP3 album into one FLAC file with a CUE sheet</summary>

If you hear clicks between tracks, try the album conversion tool in the [source code](https://github.com/byrilo/re-nano/tree/v1.3.0). Install FFmpeg and pass the tracks in playback order.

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

**Nano Cat.** Select the cat in the main menu. Press Next to jump over chimneys and Previous to duck under birds. Press OK to pause, resume or retry. Hold OK to exit.

<p align="center"><img src="docs/media/nano-cat.gif" width="384" alt="Nano Cat"></p>

### How to unlock the visualizers

Reach the score in **one Nano Cat run**. The game announces new scenes when the run ends. Choose one in **Music Settings → Visualizer**. Resetting settings clears unlocks.

| Cat · available from the start | Tunnel · 25 points |
| :---: | :---: |
| ![Cat](docs/media/cat.png) | ![Tunnel](docs/media/tunnel.png) |
| **City · 50 points** | **Orbit · 100 points** |
| ![City](docs/media/city.png) | ![Orbit](docs/media/orbit.png) |

**Music visualizer.** From Now Playing, double-press Next to show the progress bar. Double-press Next again to see the selected scene.

## Recovery

<img align="right" src="docs/nano/recovery.png" width="104" alt="Nano with a wrench">

To return to stock firmware, repeat the installation using the file in **Recovery**. It contains the original FiiO 3.0.0 code with an updated image date. The player boots the newer image. Re:Nano 1.3.0 uses `20270130` and recovery uses `20270131`. To reinstall Re:Nano after recovery, [build an image with a later date](UPSTREAM.md#build-date).

<details>
<summary>Files on the microSD card</summary>

| Files | Purpose |
| --- | --- |
| `DMIXQUA.DAT`, `DMIXQUB.DAT` | Daily Mix queue, position and settings |
| `DMIXFVA.DAT`, `DMIXFVB.DAT` | Favorites backups |
| `NANOAUTO.DAT` | Auto-resume marker |
| `CFWLOG.TXT`, `CFWGAP.TXT` | Library refresh and playback transition logs |

</details>

## Acknowledgments

Thanks to Marek Pleskac for [the original firmware patches](https://github.com/maaraneasi/nanitecfw/tree/e16fe09) and the build tools that Re:Nano uses.

[Build from source](UPSTREAM.md) · [Release notes](https://github.com/byrilo/re-nano/releases) · [Known issues](UPSTREAM.md#known-issues) · [MIT license](LICENSE)
