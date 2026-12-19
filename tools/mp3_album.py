"""Prepare one uninterrupted FLAC with CUE indexes from ordered MP3 files."""
import argparse
import re
import shutil
import subprocess as sp
import tempfile
from pathlib import Path


def decode(ffmpeg, path, output):
    args = [ffmpeg, '-nostdin', '-v', 'error', '-xerror', '-i', str(path),
            '-map', '0:a:0', '-ar', '44100', '-ac', '2', '-f', 's16le', '-']
    with sp.Popen(args, stdout=sp.PIPE) as source:
        size = 0
        while chunk := source.stdout.read(65536):
            output.write(chunk)
            size += len(chunk)
        if source.wait() or not size or size % 4:
            raise ValueError(f'Cannot decode {path}')
    return size // 4


def album(ffmpeg, files, dest):
    if not 2 <= len(files) <= 99:
        raise ValueError('Expected 2 to 99 tracks')
    if dest.exists():
        raise FileExistsError(dest)
    with tempfile.TemporaryDirectory(dir=dest.parent) as tmp:
        folder = Path(tmp)
        cue = ['FILE "album.flac" WAVE']
        frames = 0
        previous = -1
        args = [ffmpeg, '-nostdin', '-v', 'error', '-f', 's16le', '-ar', '44100',
                '-ac', '2', '-i', '-', '-c:a', 'flac', str(folder / 'album.flac')]
        with sp.Popen(args, stdin=sp.PIPE) as encoder:
            with encoder.stdin:
                for i, path in enumerate(files, 1):
                    index = (frames + 294) // 588
                    if index <= previous or index >= 100 * 60 * 75:
                        raise ValueError('Track boundary outside CUE limits')
                    previous = index
                    seconds, sub = divmod(index, 75)
                    title = re.sub(r'["\x00-\x1f]', '_', path.stem)
                    cue.extend([f'  TRACK {i:02} AUDIO', f'    TITLE "{title}"',
                                f'    INDEX 01 {seconds//60:02}:{seconds%60:02}:{sub:02}'])
                    frames += decode(ffmpeg, path, encoder.stdin)
            if encoder.wait():
                raise RuntimeError('FLAC encoder stopped')
        (folder / 'album.cue').write_text('\n'.join(cue) + '\n', encoding='utf-8')
        dest.mkdir()
        for name in ('album.flac', 'album.cue'):
            shutil.move(folder / name, dest / name)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('destination', type=Path)
    parser.add_argument('tracks', nargs='+', type=Path, help='MP3 files in playback order')
    parser.add_argument('--ffmpeg', default='ffmpeg')
    args = parser.parse_args()
    album(args.ffmpeg, args.tracks, args.destination)
