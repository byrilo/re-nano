#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../mp3/pcm.h"

int main(int argc, char **argv)
{
    assert(argc == 3);
    FILE *f = fopen(argv[1], "rb");
    assert(f);
    unsigned char buf[512];
    assert(fread(buf, 1, 10, f) == 10);
    unsigned off = 0;
    if (buf[0] == 'I' && buf[1] == 'D' && buf[2] == '3')
        off = 10 + (buf[6]<<21) + (buf[7]<<14) + (buf[8]<<7) + buf[9];
    assert(!fseek(f, off, SEEK_SET));
    unsigned n = fread(buf, 1, sizeof buf, f);
    fclose(f);
    Mp3Range r;
    assert(mp3_range(buf, n, 529, &r));
    assert(!mp3_range(buf, 12, 529, &r));
    for (unsigned block = 1; block <= 4608; block += 73) {
        unsigned next = r.first;
        for (unsigned pos = 0; pos <= r.end + 4608; pos += block) {
            unsigned skip;
            unsigned take = mp3_window(r, pos, block, &skip);
            assert(skip + take <= block);
            if (take) {
                assert(pos + skip == next);
                next += take;
            }
        }
        assert(next == r.end);
    }
    assert(r.end - r.first == strtoul(argv[2], NULL, 10));
    buf[1] = 0;
    assert(!mp3_range(buf, n, 529, &r));
}
