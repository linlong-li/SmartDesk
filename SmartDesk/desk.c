#define _DEFAULT_SOURCE
#include "desk.h"
#ifdef __linux__
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>

static int serial_open(const char *path) {
    int fd = open(path, O_RDONLY | O_NOCTTY);
    if (fd < 0) return -1;
    struct termios t;
    if (tcgetattr(fd, &t)) goto fail;
    cfmakeraw(&t);
    t.c_cflag &= ~(CSTOPB | CRTSCTS);
    t.c_cflag |= CLOCAL | CREAD;
    t.c_cc[VMIN] = 1;
    t.c_cc[VTIME] = 0;
    if (cfsetispeed(&t, B115200) || cfsetospeed(&t, B115200) ||
        tcsetattr(fd, TCSANOW, &t)) goto fail;
    return fd;
fail: {
    int err = errno;
    close(fd);
    errno = err;
    return -1;
}
}
#endif

/* Keep partial frames across reads. Discard oversized frames until LF. */
static void feed(unsigned char c) {
    static char line[64];
    static size_t n;
    static int bad;
    if (c != '\n') {
        if (!c || n == sizeof line - 1) bad = 1;
        else if (!bad) line[n++] = (char)c;
        return;
    }
    if (n && line[n-1] == '\r') --n;
    line[n] = 0;
    Sample s;
    if (!bad && decode(line, &s)) {
        printf("#%d  %.2f C  %.2f %%RH\n", s.seq, s.temp / 100.0, s.rh / 100.0);
        fflush(stdout);
    } else fprintf(stderr, "invalid frame\n");
    n = bad = 0;
}

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "--demo")) {
        char buf[64];
        for (int i = 0; i < 5; ++i) {
            int n = encode(buf, sizeof buf, (Sample){i, 2350 + i, 5620 - i});
            if (n < 0) return 1;
            fputs(buf, stdout);
        }
        return 0;
    }
#ifdef __linux__
    if (argc == 2) {
        int fd = serial_open(argv[1]);
        if (fd < 0) { perror(argv[1]); return 1; }
        unsigned char buf[128];
        for (;;) {
            ssize_t n = read(fd, buf, sizeof buf);
            if (n < 0 && errno == EINTR) continue;
            if (n <= 0) {
                if (n < 0) perror("read");
                else fprintf(stderr, "serial disconnected\n");
                close(fd);
                return 1;
            }
            for (ssize_t i = 0; i < n; ++i) feed(buf[i]);
        }
    }
#endif
    if (argc != 1) { fprintf(stderr, "usage: desk [--demo | linux-tty]\n"); return 2; }
    int c;
    while ((c = getchar()) != EOF) feed((unsigned char)c);
    return ferror(stdin) ? 1 : 0;
}
