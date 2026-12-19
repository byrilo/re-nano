"""Compare MPEG trim windows with libmp3lame input lengths."""
import subprocess as sp
import sys
import tempfile
from pathlib import Path

def run(ffmpeg, check):
    with tempfile.TemporaryDirectory() as tmp:
        track = Path(tmp) / 'test.mp3'
        sources = []
        reference = bytearray()
        for rate in (22050, 32000, 44100, 48000):
            for ch in (1, 2):
                for quality in (['-b:a', '128k'], ['-q:a', '2']):
                    samples = rate + 137
                    sp.run([ffmpeg, '-v', 'error', '-y', '-f', 'lavfi', '-i',
                            f'sine=frequency=440:sample_rate={rate}', '-af',
                            f'atrim=end_sample={samples}', '-ac', str(ch),
                            '-c:a', 'libmp3lame', *quality, str(track)], check=True)
                    sp.run([check, str(track), str(samples)], check=True)
                    pcm = sp.check_output([ffmpeg, '-v', 'error', '-i', str(track),
                                           '-f', 's16le', '-'])
                    assert len(pcm) == samples * ch * 2
                    if rate == 44100 and ch == 2:
                        sources.append(Path(tmp) / f'{len(sources)}.mp3')
                        sources[-1].write_bytes(track.read_bytes())
                        reference.extend(pcm)
        dest = Path(tmp) / 'album'
        sp.run([sys.executable, 'tools/mp3_album.py', '--ffmpeg', ffmpeg,
                str(dest), *map(str, sources)], check=True)
        actual = sp.check_output([ffmpeg, '-v', 'error', '-i', str(dest / 'album.flac'),
                                  '-f', 's16le', '-'])
        assert actual == reference
        assert 'INDEX 01 00:01:00' in (dest / 'album.cue').read_text()
    print('16 MP3 fixtures and sample-exact CUE album passed')

if __name__ == '__main__':
    run(*sys.argv[1:])
