#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../mp3/stream.h"

/* Usage: stream 01.MP3 02.MP3 (original and padded control). */
int main(int argc, char **argv)
{
    assert(argc == 3);
    FILE *src = fopen(argv[1], "rb"), *ref = fopen(argv[2], "rb");
    assert(src && ref);
    MpStream s = {0};
    fseek(src, 0, SEEK_END);
    s.size = ftell(src);
    rewind(src);
    unsigned char *b = malloc(s.size);
    assert(b && fread(b, 1, s.size, src) == s.size);
    s.offset = 95;
    memcpy(s.header, b + s.offset, sizeof s.header);
    assert(mp_patch(&s));
    assert(s.pcm.first == 2257 && s.pcm.end == 531594);
    unsigned char buf[8192];
    for (unsigned n = 1; n <= sizeof buf; n *= 2) {
        rewind(ref);
        unsigned pos = 0;
        for (;;) {
            unsigned got = s.size - pos < n ? s.size - pos : n;
            memcpy(buf, b + pos, got);
            unsigned count = mp_overlay(&s, buf, pos, got, n);
            pos += got;
            if (!count) break;
            assert(count <= n);
            for (unsigned i = 0; i < count; ++i) {
                int expected = fgetc(ref);
                /* The control has its own ID3 title and track number. */
                if (ftell(ref) <= s.offset) expected = b[ftell(ref) - 1];
                if (buf[i] != expected) {
                    fprintf(stderr, "n=%u at %ld got %d expected %d\n", n, ftell(ref)-1, buf[i], expected);
                    return 1;
                }
            }
        }
        assert(fgetc(ref) == EOF && s.extra == 626);
    }
    s.header[1] = 0;
    assert(!mp_patch(&s));
    free(b);
    fclose(src);
    fclose(ref);
    puts("MP3 stream matched control for 14 read sizes");
}
