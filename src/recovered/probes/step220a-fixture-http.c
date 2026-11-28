#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <netinet/in.h>
#include <fcntl.h>

static const char *fixture =
    "/data/jf-switchfin-213/fixtures/h264-aac-1080p.mp4";

static long size;

static int send_all(int fd, const void *data, size_t len)
{
    const char *p = data;

    while (len) {
        ssize_t n = send(fd, p, len, MSG_NOSIGNAL);

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
            return -1;

        p += n;
        len -= (size_t)n;
    }

    return 0;
}

static void serve(int fd)
{
    char request[8192];
    char method[16];
    char path[1024];
    char header[512];
    size_t used = 0;

    long start = 0;
    long end = size - 1;
    int status = 200;

    alarm(30);

    while (used < sizeof(request) - 1) {
        ssize_t n = recv(
            fd, request + used,
            sizeof(request) - used - 1, 0
        );

        if (n <= 0)
            return;

        used += (size_t)n;
        request[used] = 0;

        if (strstr(request, "\r\n\r\n"))
            break;
    }

    if (sscanf(request, "%15s %1023s",
               method, path) != 2)
        return;

    if (strcmp(path, "/fixture.mp4") ||
        (strcmp(method, "GET") &&
         strcmp(method, "HEAD"))) {

        const char *response =
            "HTTP/1.1 404 Not Found\r\n"
            "Content-Length: 0\r\n"
            "Connection: close\r\n\r\n";

        send_all(fd, response, strlen(response));
        return;
    }

    char *save = NULL;
    char *line = strtok_r(request, "\r\n", &save);

    while ((line = strtok_r(NULL, "\r\n", &save))) {
        if (strncasecmp(line, "Range:", 6))
            continue;

        char *r = line + 6;

        while (*r == ' ')
            ++r;

        if (strncmp(r, "bytes=", 6))
            goto invalid_range;

        r += 6;

        char *tail;

        if (*r == '-') {
            long suffix = strtol(r + 1, &tail, 10);

            if (suffix <= 0 || *tail)
                goto invalid_range;

            start = suffix >= size ? 0 : size - suffix;
        } else {
            start = strtol(r, &tail, 10);

            if (*tail != '-')
                goto invalid_range;

            ++tail;

            if (*tail) {
                end = strtol(tail, &tail, 10);

                if (*tail)
                    goto invalid_range;
            }
        }

        if (end >= size)
            end = size - 1;

        if (start < 0 || start >= size || end < start)
            goto invalid_range;

        status = 206;
        break;
    }

    long length = end - start + 1;

    if (status == 206) {
        snprintf(
            header, sizeof(header),
            "HTTP/1.1 206 Partial Content\r\n"
            "Content-Type: video/mp4\r\n"
            "Content-Length: %ld\r\n"
            "Content-Range: bytes %ld-%ld/%ld\r\n"
            "Accept-Ranges: bytes\r\n"
            "Connection: close\r\n\r\n",
            length, start, end, size
        );
    } else {
        snprintf(
            header, sizeof(header),
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: video/mp4\r\n"
            "Content-Length: %ld\r\n"
            "Accept-Ranges: bytes\r\n"
            "Connection: close\r\n\r\n",
            length
        );
    }

    if (send_all(fd, header, strlen(header)))
        return;

    long sent = 0;

    if (!strcmp(method, "GET")) {
        int input = open(fixture, O_RDONLY);

        if (input < 0)
            return;

        if (lseek(input, start, SEEK_SET) != start) {
            close(input);
            return;
        }

        char buf[32768];

        while (sent < length) {
            size_t want = (size_t)(length - sent);

            if (want > sizeof(buf))
                want = sizeof(buf);

            ssize_t n = read(input, buf, want);

            if (n <= 0)
                break;

            if (send_all(fd, buf, (size_t)n))
                break;

            sent += n;
        }

        close(input);
    }

    printf(
        "HTTP_METHOD=%s STATUS=%d "
        "START=%ld END=%ld BYTES_SENT=%ld\n",
        method, status, start, end, sent
    );

    return;

invalid_range:

    snprintf(
        header, sizeof(header),
        "HTTP/1.1 416 Range Not Satisfiable\r\n"
        "Content-Range: bytes */%ld\r\n"
        "Content-Length: 0\r\n"
        "Connection: close\r\n\r\n",
        size
    );

    send_all(fd, header, strlen(header));

    puts("HTTP_STATUS=416");
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);

    struct stat st;

    if (stat(fixture, &st) || st.st_size <= 0) {
        perror("fixture");
        return 1;
    }

    size = st.st_size;

    signal(SIGPIPE, SIG_IGN);
    signal(SIGCHLD, SIG_IGN);

    int listener = socket(AF_INET, SOCK_STREAM, 0);

    if (listener < 0)
        return 1;

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(18080),
        .sin_addr.s_addr = htonl(INADDR_LOOPBACK)
    };

    if (bind(listener, (struct sockaddr *)&addr,
             sizeof(addr)) ||
        listen(listener, 4)) {

        perror("HTTP bind/listen");
        return 1;
    }

    alarm(120);

    printf(
        "HTTP_READY=127.0.0.1:18080 FIXTURE_SIZE=%ld\n",
        size
    );

    for (;;) {
        int fd = accept(listener, NULL, NULL);

        if (fd < 0) {
            if (errno == EINTR)
                continue;

            break;
        }

        pid_t pid = fork();

        if (pid == 0) {
            close(listener);
            serve(fd);
            close(fd);
            _exit(0);
        }

        close(fd);
    }

    close(listener);
    return 0;
}
