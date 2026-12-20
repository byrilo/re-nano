# Re:Nano custom firmware for FiiO SNOWSKY ECHO NANO

**English** | [Русский](README.ru.md)

Custom firmware for the **FiiO SNOWSKY ECHO NANO**, based on FiiO 3.0.0. Pick up where you left off when you turn the player back on. Shuffle one album, shuffle the entire card, or mix your favorites with random tracks.

[Download Re:Nano 1.1.0](https://github.com/byrilo/re-nano/releases/download/v1.1.0/Re-Nano-1.1.0.zip) · [Installation](#installation) · [Build from source](UPSTREAM.md) · [Recovery](#recovery)

| ![Startup](docs/media/startup.gif) | ![Shutdown](docs/media/shutdown.gif) |
| :---: | :---: |

### Development build after 1.1.0

The 36-frame startup animation is on the left and the static shutdown screen on the right. This build uses `20270121` for Custom and `20270122` for Recovery.

Choose **Music Settings → Track Order**, then refresh the library. File Browser uses the index on FAT32 after a library refresh. Albums and indexed folders use disc and track numbers by default. For missing tags, matching filename prefixes (01., 02., etc.) take priority over dates when they form a continuous sequence from 1 to 99 or less on most files. Remaining songs follow in order of file creation time on the card, oldest first. Equal timestamps keep scan order. Other options are File Name, Card Order and Date Added. Copying files may change their creation times.

Score 25 points in one Nano Cat run to unlock Tunnel, 50 for City or 100 for Orbit. New unlocks appear after the game. Choose a scene under **Music Settings → Visualizer**. Cat is available from the start. Resetting all settings clears unlocks.

## What changes compared with stock firmware?

| Feature | Stock FiiO 3.0.0 | Re:Nano |
| --- | --- | --- |
| Auto-resume | Open Now Playing to resume. | Turn the player off during playback and it resumes within a second of where you stopped. To start in silence, pause and wait three seconds before switching off. |
| Shuffle | Change the playback mode to shuffle. | Shuffle from the main menu plays the whole card in random order. Shuffle inside a folder stays in that folder. Select a song in Folder Navigation to return to sequential playback. |
| Daily Mix | No automatic mix of favorites and random songs. | The record icon opens a mix with no duplicate tracks. The player saves the queue and your place on the microSD card. |
| Favorites | No backup on the card. | The player backs up your favorites to the card whenever the list is nonempty. You can restore them after a firmware update. |
| Media library | Groups names by their first four characters. | Refreshes are faster. The player compares full names so albums, artists and genres that start with the same letters stay separate. |
| Recent Albums | No sorting by folder creation date. | Albums appear newest first, sorted by folder creation date. |
| Artists and Album Artists | Artists groups tracks by album artist. | Browse by individual track artist or by album artist. |
| Gapless playback | Playback pauses between tracks. | Works with CUE, FLAC and some MP3 files. See the format requirements below. |
| Unsupported files | Displays an error message. | The player skips them without a pop-up and stops after ten consecutive failures. |
| Settings | Updates reset playback settings. | Play mode and Folder Jumping Song survive firmware updates. |
| Power saving | Higher CPU clock speeds during playback. | The CPU runs at a lower clock speed during playback and can sleep between events even with the screen on. |

## Nano Cat and the music visualizer

Click either emulator screenshot to see the animation.

| Nano Cat | Music visualizer |
| :---: | :---: |
| [![Cat jumping over a chimney](docs/media/nano-cat.png)](docs/media/nano-cat.gif) | [![Cat in headphones between two level meters](docs/media/nano-scene.png)](docs/media/nano-scene.gif) |

**Nano Cat.** Select the cat in the main menu. Press Next to jump over chimneys and Previous to duck under birds. Press OK to pause, resume or retry. Hold OK to exit.

**Music visualizer.** From Now Playing, double-press Next to show the progress bar. Double-press Next again to see the cat. The bars on each side respond to the music.

## Controls

**Auto Resume.** Under **Settings → Music Settings → Auto Resume**, choose **Disabled** to start at the main menu. The default is **Enabled**. The setting survives updates to builds that support it.

**Shuffle an album.** Open a music folder. The first track is already selected. Tap Previous to highlight Shuffle, then press Confirm. Tap Next to return to the first track.

**Create a Daily Mix.** The default mix includes 25 favorites and 25 random songs. A heart marks each favorite. If either group runs short, the player fills the remaining slots from the other group. If your library is smaller than the mix, it includes every track.

With the first track selected, tap Previous to expand **New / Settings**.

- **New Mix** creates a fresh mix. You can also hold Next while browsing the list.
- **Mix Settings** lets you choose 1 to 100 tracks and how many should be favorites. Press Confirm, adjust the number with Previous or Next, press Confirm again, then choose **Save & Mix**.
- **Restore Favs** restores your favorites if the list is empty and the library order is unchanged. Confirm twice.

## Gapless playback

Turn on **Settings → Music Settings → Gapless Playback**. This feature is experimental.

| Format | Requirements |
| --- | --- |
| CUE | Play adjacent tracks from the same file through the media library. |
| FLAC | Both files must have the same sample rate, bit depth and channel count. |
| MP3 | 44.1 kHz stereo with a Xing or Info header and encoder delay and padding data. You may hear a click between tracks. |

Daily Mix, Shuffle, Repeat One, Play One and A–B repeat use the standard track transition.

<details>
<summary>Combine an MP3 album into one FLAC file with a CUE sheet</summary>

If you hear clicks between tracks, try the album conversion tool in the [source code](https://github.com/byrilo/re-nano/tree/v1.1.0). Install FFmpeg and pass the tracks in playback order.

```sh
python tools/mp3_album.py Album 01.mp3 02.mp3 03.mp3
```

Copy the Album folder to the card and refresh the media library.

</details>

## Installation

> For the ECHO NANO only. Installing custom firmware can leave the player unusable. Back up your files and prepare the recovery image before updating.

1. Extract **Re-Nano-1.1.0.zip** from the [release page](https://github.com/byrilo/re-nano/releases/tag/v1.1.0). Download the [official ECHO NANO V3.0.0 firmware](https://fiio.com/newsinfo/1154991.html) and place `NANOV300.IMG` next to `apply.py`.
2. From that folder, run `py apply.py` on Windows or `python3 apply.py` on Linux and macOS. You need Python 3.8 or later. Wait for two lines starting with `OK`.
3. Turn off the player, remove the microSD card and connect the player to your computer. Copy `NANOV300.IMG` from **Custom** to the root of the player's internal storage. Keep the filename unchanged.
4. Safely eject the player, unplug USB and restart it. Wait for the update to finish. **About** shows the base version **7.2.0**.
5. Reinsert the card and run **Media Library → Media Library Refresh**.

## Recovery

To return to stock firmware, repeat the installation using the file in **Recovery**. It contains the original FiiO 3.0.0 code with an updated image date. The player boots the newer image. Re:Nano 1.1.0 uses `20270111` and recovery uses `20270112`. To reinstall Re:Nano after recovery, [build an image with a later date](UPSTREAM.md#build-date).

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

[Known issues](UPSTREAM.md#known-issues) · [MIT license](LICENSE)
