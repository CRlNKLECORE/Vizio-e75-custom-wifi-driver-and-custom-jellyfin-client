#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <glob.h>
#include <time.h>
#include <linux/input.h>
#include <sys/ioctl.h>

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);

    glob_t devices;

    if (glob("/dev/input/event*", 0, NULL, &devices)) {
        puts("NO_EVDEV_DEVICES");
        return 0;
    }

    struct pollfd fds[64];
    const char *paths[64];

    unsigned count = 0;

    for (unsigned i = 0;
         i < devices.gl_pathc && count < 64;
         ++i) {

        int fd = open(
            devices.gl_pathv[i],
            O_RDONLY | O_NONBLOCK
        );

        if (fd < 0)
            continue;

        char name[256] = {0};

        ioctl(fd, EVIOCGNAME(sizeof(name)), name);

        printf("DEVICE=%s NAME=%s\n",
               devices.gl_pathv[i], name);

        paths[count] = devices.gl_pathv[i];

        fds[count].fd = fd;
        fds[count].events = POLLIN;

        ++count;
    }

    printf("INPUT_DEVICES=%u\n", count);

    puts("PRESS UP, BACK THREE TIMES, THEN DOWN");

    time_t deadline = time(NULL) + 20;

    while (time(NULL) < deadline) {

        if (poll(fds, count, 250) <= 0)
            continue;

        for (unsigned i = 0; i < count; ++i) {

            if (!(fds[i].revents & POLLIN))
                continue;

            struct input_event event;

            while (read(
                fds[i].fd,
                &event,
                sizeof(event)
            ) == sizeof(event)) {

                if (event.type == EV_KEY) {

                    printf(
                        "KEY DEVICE=%s CODE=%u "
                        "HEX=0x%x VALUE=%d\n",
                        paths[i],
                        event.code,
                        event.code,
                        event.value
                    );
                }
            }
        }
    }

    for (unsigned i = 0; i < count; ++i)
        close(fds[i].fd);

    globfree(&devices);

    puts("INPUT_CAPTURE_COMPLETE");

    return 0;
}
