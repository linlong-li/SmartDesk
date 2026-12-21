#ifndef DESK_H
#define DESK_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

typedef struct { int seq, temp, rh; } Sample;

static inline int valid(Sample s) {
    return s.seq >= 0 && s.seq <= 65535 && s.temp >= -4000 &&
           s.temp <= 12500 && s.rh >= 0 && s.rh <= 10000;
}

/* STM32: transmit exactly the returned byte count, excluding NUL. */
static inline int encode(char *buf, size_t cap, Sample s) {
    if (!valid(s)) return -1;
    int n = snprintf(buf, cap, "ENV,%d,%d,%d\n", s.seq, s.temp, s.rh);
    return n >= 0 && (size_t)n < cap ? n : -1;
}

static inline int decode(const char *p, Sample *out) {
    if (strncmp(p, "ENV,", 4)) return 0;
    p += 4;
    int v[3];
    for (int i = 0; i < 3; ++i) {
        const char *digit = p + (i == 1 && *p == '-');
        if (*digit < '0' || *digit > '9') return 0;
        char *end;
        errno = 0;
        long x = strtol(p, &end, 10);
        if (errno || x < -4000 || x > 65535 || *end != (i == 2 ? 0 : ',')) return 0;
        v[i] = (int)x;
        p = end + 1;
    }
    Sample s = {v[0], v[1], v[2]};
    if (!valid(s)) return 0;
    *out = s;
    return 1;
}
#endif
