#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <netdb.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#define DEFAULT_HOST "127.0.0.1"
#define DEFAULT_PORT 8765
#define BUFFER_SIZE 4096
#define TAPE_CHUNK_SIZE 16

static struct termios saved_termios;
static int terminal_changed = 0;

static void restore_terminal(void)
{
    if (terminal_changed) {
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, &saved_termios);
        terminal_changed = 0;
    }
}

static void usage(const char *program)
{
    fprintf(stderr,
        "Usage: %s [--host HOST] [--port PORT] [--baud RATE] "
        "[--legacy-newlines] [--no-uppercase] [--send FILE]\n"
        "Altair UART terminal over TCP.\n\n"
        "  --host HOST            Emulator address (default: %s)\n"
        "  --port PORT            TCP port (default: %d)\n"
        "  --baud RATE            Tape pacing in baud (default: 300; 0 = unlimited)\n"
        "  --legacy-newlines      Convert received CR to LF\n"
        "  --no-uppercase         Do not convert typed lowercase to uppercase\n"
        "  --send FILE            Send a raw file before interactive mode\n"
        "  -h, --help             Show this help\n\n"
        "Interactive keys: Enter sends CR, Ctrl+C sends byte 0x03, "
        "Backspace sends 0x08.\n",
        program, DEFAULT_HOST, DEFAULT_PORT);
}

static int connect_tcp(const char *host, const char *port)
{
    struct addrinfo hints;
    struct addrinfo *addresses = NULL;
    int socket_fd = -1;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    int error = getaddrinfo(host, port, &hints, &addresses);
    if (error != 0) {
        fprintf(stderr, "Cannot resolve %s: %s\n", host, gai_strerror(error));
        return -1;
    }

    for (struct addrinfo *it = addresses; it != NULL; it = it->ai_next) {
        socket_fd = socket(it->ai_family, it->ai_socktype, it->ai_protocol);
        if (socket_fd < 0)
            continue;

        if (connect(socket_fd, it->ai_addr, it->ai_addrlen) == 0)
            break;

        close(socket_fd);
        socket_fd = -1;
    }

    freeaddrinfo(addresses);
    if (socket_fd < 0)
        perror("connect");

    return socket_fd;
}

static int send_all(int fd, const uint8_t *data, size_t length)
{
    size_t sent = 0;

    while (sent < length) {
        ssize_t n = send(fd, data + sent, length - sent, MSG_NOSIGNAL);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0) {
            if (n < 0)
                perror("send");
            else
                fprintf(stderr, "Connection closed while sending.\n");
            return -1;
        }
        sent += (size_t)n;
    }

    return 0;
}

static int write_all(int fd, const uint8_t *data, size_t length)
{
    size_t written_total = 0;

    while (written_total < length) {
        ssize_t n = write(fd, data + written_total, length - written_total);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0) {
            if (n < 0)
                perror("write stdout");
            return -1;
        }
        written_total += (size_t)n;
    }

    return 0;
}

static void pace_bytes(size_t count, int baud)
{
    if (baud <= 0)
        return;

    /* Approximate 8N1 serial framing: ten transmitted bits per byte. */
    uint64_t nanoseconds = (uint64_t)count * 10000000000ULL / (unsigned)baud;
    struct timespec delay = {
        .tv_sec = (time_t)(nanoseconds / 1000000000ULL),
        .tv_nsec = (long)(nanoseconds % 1000000000ULL)
    };

    while (nanosleep(&delay, &delay) < 0 && errno == EINTR) {
    }
}

static int send_file(int socket_fd, const char *filename, int baud)
{
    FILE *file = fopen(filename, "rb");
    if (file == NULL) {
        perror(filename);
        return -1;
    }

    uint8_t buffer[TAPE_CHUNK_SIZE];
    size_t total = 0;
    int result = 0;

    for (;;) {
        size_t count = fread(buffer, 1, sizeof(buffer), file);
        if (count > 0) {
            if (send_all(socket_fd, buffer, count) < 0) {
                result = -1;
                break;
            }
            total += count;
            pace_bytes(count, baud);
        }

        if (count < sizeof(buffer)) {
            if (ferror(file)) {
                perror("read file");
                result = -1;
            }
            break;
        }
    }

    if (fclose(file) != 0) {
        perror("fclose");
        result = -1;
    }

    if (result == 0)
        fprintf(stderr, "Sent %zu raw bytes from %s.\n", total, filename);

    return result;
}

static int configure_terminal(void)
{
    if (!isatty(STDIN_FILENO))
        return 0;

    if (tcgetattr(STDIN_FILENO, &saved_termios) < 0) {
        perror("tcgetattr");
        return -1;
    }

    struct termios raw = saved_termios;
    raw.c_lflag &= (tcflag_t)~(ICANON | ECHO | IEXTEN | ISIG);
    raw.c_iflag &= (tcflag_t)~(IXON | ICRNL | INLCR | IGNCR);
    raw.c_oflag &= (tcflag_t)~OPOST;
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) < 0) {
        perror("tcsetattr");
        return -1;
    }

    terminal_changed = 1;
    if (atexit(restore_terminal) != 0) {
        restore_terminal();
        fprintf(stderr, "Could not register terminal cleanup.\n");
        return -1;
    }

    return 0;
}

int main(int argc, char **argv)
{
    const char *host = DEFAULT_HOST;
    const char *send_filename = NULL;
    char port_text[16];
    snprintf(port_text, sizeof(port_text), "%d", DEFAULT_PORT);

    int baud = 300;
    int legacy_newlines = 0;
    int uppercase_input = 1;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            usage(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "--legacy-newlines") == 0) {
            legacy_newlines = 1;
        } else if (strcmp(argv[i], "--no-uppercase") == 0) {
            uppercase_input = 0;
        } else if (strcmp(argv[i], "--host") == 0 ||
                   strcmp(argv[i], "--port") == 0 ||
                   strcmp(argv[i], "--baud") == 0 ||
                   strcmp(argv[i], "--send") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Missing value for %s\n", argv[i]);
                usage(argv[0]);
                return 2;
            }

            const char *option = argv[i++];
            const char *value = argv[i];

            if (strcmp(option, "--host") == 0) {
                host = value;
            } else if (strcmp(option, "--port") == 0) {
                char *end = NULL;
                long port = strtol(value, &end, 10);
                if (*value == '\0' || *end != '\0' || port < 1 || port > 65535) {
                    fprintf(stderr, "Invalid TCP port: %s\n", value);
                    return 2;
                }
                snprintf(port_text, sizeof(port_text), "%ld", port);
            } else if (strcmp(option, "--send") == 0) {
                send_filename = value;
            } else {
                char *end = NULL;
                long value_baud = strtol(value, &end, 10);
                if (*value == '\0' || *end != '\0' || value_baud < 0 || value_baud > 1000000) {
                    fprintf(stderr, "Invalid baud rate: %s\n", value);
                    return 2;
                }
                baud = (int)value_baud;
            }
        } else {
            fprintf(stderr, "Unknown argument: %s\n", argv[i]);
            usage(argv[0]);
            return 2;
        }
    }

    (void)signal(SIGPIPE, SIG_IGN);

    int socket_fd = connect_tcp(host, port_text);
    if (socket_fd < 0)
        return 1;

    fprintf(stderr, "Connected to %s:%s. Enter sends CR; Ctrl+C sends 0x03.\n",
            host, port_text);

    if (send_filename != NULL && send_file(socket_fd, send_filename, baud) < 0) {
        close(socket_fd);
        return 1;
    }

    if (configure_terminal() < 0) {
        close(socket_fd);
        return 1;
    }

    struct pollfd fds[2] = {
        {.fd = socket_fd, .events = POLLIN},
        {.fd = STDIN_FILENO, .events = POLLIN}
    };

    uint8_t buffer[BUFFER_SIZE];
    int result = 0;

    for (;;) {
        int ready = poll(fds, 2, -1);
        if (ready < 0) {
            if (errno == EINTR)
                continue;
            perror("poll");
            result = 1;
            break;
        }

        /* Read pending socket data before treating a hangup as final. */
        if (fds[0].revents & POLLIN) {
            ssize_t n = recv(socket_fd, buffer, sizeof(buffer), 0);
            if (n == 0) {
                fprintf(stderr, "\nEmulator disconnected.\n");
                break;
            }
            if (n < 0) {
                if (errno == EINTR || errno == EAGAIN)
                    continue;
                perror("recv");
                result = 1;
                break;
            }

            if (legacy_newlines) {
                for (ssize_t j = 0; j < n; ++j) {
                    if (buffer[j] == '\r')
                        buffer[j] = '\n';
                }
            }

            if (write_all(STDOUT_FILENO, buffer, (size_t)n) < 0) {
                result = 1;
                break;
            }
        }

        if (fds[0].revents & (POLLERR | POLLHUP | POLLNVAL)) {
            fprintf(stderr, "\nEmulator connection closed.\n");
            break;
        }

        if (fds[1].revents & (POLLERR | POLLHUP | POLLNVAL))
            break;

        if (fds[1].revents & POLLIN) {
            ssize_t n = read(STDIN_FILENO, buffer, sizeof(buffer));
            if (n == 0)
                break;
            if (n < 0) {
                if (errno == EINTR)
                    continue;
                perror("stdin");
                result = 1;
                break;
            }

            for (ssize_t j = 0; j < n; ++j) {
                uint8_t byte = buffer[j];

                if (byte == '\r' || byte == '\n') {
                    byte = '\r';
                } else if (byte == 0x7f) {
                    byte = 0x08; /* Map terminal DEL to the usual ASCII backspace. */
                } else if (uppercase_input && byte >= 'a' && byte <= 'z') {
                    byte = (uint8_t)(byte - 'a' + 'A');
                }

                if (send_all(socket_fd, &byte, 1) < 0) {
                    result = 1;
                    goto done;
                }
            }
        }
    }

done:
    restore_terminal();
    close(socket_fd);
    return result;
}


/* #define _POSIX_C_SOURCE 200809L */
/*  */
/* #include <arpa/inet.h> */
/* #include <errno.h> */
/* #include <fcntl.h> */
/* #include <netdb.h> */
/* #include <poll.h> */
/* #include <signal.h> */
/* #include <stdint.h> */
/* #include <stdio.h> */
/* #include <stdlib.h> */
/* #include <string.h> */
/* #include <sys/socket.h> */
/* #include <termios.h> */
/* #include <time.h> */
/* #include <unistd.h> */
/*  */
/* #define DEFAULT_HOST "127.0.0.1" */
/* #define DEFAULT_PORT 8765 */
/*  */
/* static struct termios saved_termios; */
/* static int terminal_changed; */
/*  */
/* static void restore_terminal(void) { */
/*     if (terminal_changed) { */
/*         tcsetattr(STDIN_FILENO, TCSAFLUSH, &saved_termios); */
/*         terminal_changed = 0; */
/*     } */
/* } */
/*  */
/* static void usage(const char *program) { */
/*     fprintf(stderr, */
/*         "Usage: %s [--host HOST] [--port PORT] [--baud RATE] [--legacy-newlines] [--send FILE]\n" */
/*         "Altair UART terminal; Enter sends CR, Ctrl+C sends byte 0x03.\n" */
/*         "--send FILE sends raw bytes before interactive mode; baud 0 disables pacing.\n", */
/*         program); */
/* } */
/*  */
/* static int connect_tcp(const char *host, const char *port) { */
/*     struct addrinfo hints; */
/*     struct addrinfo *addresses = NULL; */
/*     memset(&hints, 0, sizeof(hints)); */
/*     hints.ai_family = AF_UNSPEC; */
/*     hints.ai_socktype = SOCK_STREAM; */
/*     int error = getaddrinfo(host, port, &hints, &addresses); */
/*     if (error != 0) { */
/*         fprintf(stderr, "Cannot resolve %s: %s\n", host, gai_strerror(error)); */
/*         return -1; */
/*     } */
/*     int socket_fd = -1; */
/*     for (struct addrinfo *it = addresses; it != NULL; it = it->ai_next) { */
/*         socket_fd = socket(it->ai_family, it->ai_socktype, it->ai_protocol); */
/*         if (socket_fd < 0) continue; */
/*         if (connect(socket_fd, it->ai_addr, it->ai_addrlen) == 0) break; */
/*         close(socket_fd); */
/*         socket_fd = -1; */
/*     } */
/*     freeaddrinfo(addresses); */
/*     if (socket_fd < 0) perror("connect"); */
/*     return socket_fd; */
/* } */
/*  */
/* static int send_all(int fd, const uint8_t *data, size_t length) { */
/*     size_t sent = 0; */
/*     while (sent < length) { */
/*         ssize_t n = send(fd, data + sent, length - sent, MSG_NOSIGNAL); */
/*         if (n < 0 && errno == EINTR) continue; */
/*         if (n <= 0) { */
/*             if (n < 0) perror("send"); */
/*             else fprintf(stderr, "Connection closed while sending.\n"); */
/*             return -1; */
/*         } */
/*         sent += (size_t)n; */
/*     } */
/*     return 0; */
/* } */
/*  */
/* static void pace_bytes(size_t count, int baud) { */
/*     if (baud <= 0) return; */
/*     /\* Ten serial bits per byte, matching the GUI client's approximate pacing. *\/ */
/*     uint64_t nanoseconds = (uint64_t)count * 10000000000ULL / (unsigned)baud; */
/*     struct timespec delay = { */
/*         .tv_sec = (time_t)(nanoseconds / 1000000000ULL), */
/*         .tv_nsec = (long)(nanoseconds % 1000000000ULL) */
/*     }; */
/*     while (nanosleep(&delay, &delay) < 0 && errno == EINTR) {} */
/* } */
/*  */
/* static int send_file(int socket_fd, const char *filename, int baud) { */
/*     FILE *file = fopen(filename, "rb"); */
/*     if (file == NULL) { */
/*         perror(filename); */
/*         return -1; */
/*     } */
/*     uint8_t buffer[16]; */
/*     size_t total = 0; */
/*     for (;;) { */
/*         size_t count = fread(buffer, 1, sizeof(buffer), file); */
/*         if (count != 0) { */
/*             if (send_all(socket_fd, buffer, count) < 0) { */
/*                 fclose(file); */
/*                 return -1; */
/*             } */
/*             total += count; */
/*             pace_bytes(count, baud); */
/*         } */
/*         if (count < sizeof(buffer)) { */
/*             if (ferror(file)) { */
/*                 perror("read file"); */
/*                 fclose(file); */
/*                 return -1; */
/*             } */
/*             break; */
/*         } */
/*     } */
/*     fclose(file); */
/*     fprintf(stderr, "Sent %zu raw bytes from %s.\n", total, filename); */
/*     return 0; */
/* } */
/*  */
/* int main(int argc, char **argv) { */
/*     const char *host = DEFAULT_HOST; */
/*     const char *send_filename = NULL; */
/*     char port_text[16]; */
/*     snprintf(port_text, sizeof(port_text), "%d", DEFAULT_PORT); */
/*     int baud = 300; */
/*     int legacy_newlines = 0; */
/*  */
/*     for (int i = 1; i < argc; ++i) { */
/*         if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) { */
/*             usage(argv[0]); */
/*             return 0; */
/*         } else if (strcmp(argv[i], "--legacy-newlines") == 0) { */
/*             legacy_newlines = 1; */
/*         } else if ((strcmp(argv[i], "--host") == 0 || strcmp(argv[i], "--port") == 0 || */
/*                     strcmp(argv[i], "--baud") == 0 || strcmp(argv[i], "--send") == 0) && i + 1 < argc) { */
/*             const char *option = argv[i++]; */
/*             if (strcmp(option, "--host") == 0) host = argv[i]; */
/*             else if (strcmp(option, "--port") == 0) snprintf(port_text, sizeof(port_text), "%s", argv[i]); */
/*             else if (strcmp(option, "--send") == 0) send_filename = argv[i]; */
/*             else { */
/*                 char *end = NULL; */
/*                 long value = strtol(argv[i], &end, 10); */
/*                 if (*argv[i] == '\0' || *end != '\0' || value < 0 || value > 1000000) { */
/*                     fprintf(stderr, "Invalid baud rate: %s\n", argv[i]); */
/*                     return 2; */
/*                 } */
/*                 baud = (int)value; */
/*             } */
/*         } else { */
/*             usage(argv[0]); */
/*             return 2; */
/*         } */
/*     } */
/*  */
/*     signal(SIGPIPE, SIG_IGN); */
/*     int socket_fd = connect_tcp(host, port_text); */
/*     if (socket_fd < 0) return 1; */
/*     fprintf(stderr, "Connected to %s:%s. Enter sends CR; Ctrl+C sends 0x03.\n", host, port_text); */
/*  */
/*     if (send_filename != NULL && send_file(socket_fd, send_filename, baud) < 0) { */
/*         close(socket_fd); */
/*         return 1; */
/*     } */
/*  */
/*     if (isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &saved_termios) == 0) { */
/*         struct termios raw = saved_termios; */
/*         raw.c_lflag &= (tcflag_t)~(ICANON | ECHO | IEXTEN | ISIG); */
/*         raw.c_iflag &= (tcflag_t)~(IXON | ICRNL | INLCR | IGNCR); */
/*         raw.c_oflag &= (tcflag_t)~OPOST; */
/*         raw.c_cc[VMIN] = 1; */
/*         raw.c_cc[VTIME] = 0; */
/*         if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) < 0) { */
/*             perror("tcsetattr"); */
/*             close(socket_fd); */
/*             return 1; */
/*         } */
/*         terminal_changed = 1; */
/*         atexit(restore_terminal); */
/*     } */
/*  */
/*     struct pollfd fds[2] = { */
/*         {.fd = socket_fd, .events = POLLIN}, */
/*         {.fd = STDIN_FILENO, .events = POLLIN} */
/*     }; */
/*     uint8_t buffer[4096]; */
/*     int result = 0; */
/*     for (;;) { */
/*         int ready = poll(fds, 2, -1); */
/*         if (ready < 0) { */
/*             if (errno == EINTR) continue; */
/*             perror("poll"); */
/*             result = 1; */
/*             break; */
/*         } */
/*         if (fds[0].revents & (POLLERR | POLLHUP | POLLNVAL)) { */
/*             fprintf(stderr, "\nEmulator disconnected.\n"); */
/*             break; */
/*         } */
/*         if (fds[0].revents & POLLIN) { */
/*             ssize_t n = recv(socket_fd, buffer, sizeof(buffer), 0); */
/*             if (n == 0) { */
/*                 fprintf(stderr, "\nEmulator disconnected.\n"); */
/*                 break; */
/*             } */
/*             if (n < 0) { */
/*                 if (errno == EINTR || errno == EAGAIN) continue; */
/*                 perror("recv"); */
/*                 result = 1; */
/*                 break; */
/*             } */
/*             if (legacy_newlines) { */
/*                 for (ssize_t j = 0; j < n; ++j) { */
/*                     if (buffer[j] == '\r') buffer[j] = '\n'; */
/*                 } */
/*             } */
/*             size_t offset = 0; */
/*             while (offset < (size_t)n) { */
/*                 ssize_t written = write(STDOUT_FILENO, buffer + offset, (size_t)n - offset); */
/*                 if (written < 0 && errno == EINTR) continue; */
/*                 if (written <= 0) break; */
/*                 offset += (size_t)written; */
/*             } */
/*         } */
/*         if (fds[1].revents & (POLLERR | POLLHUP | POLLNVAL)) break; */
/*         if (fds[1].revents & POLLIN) { */
/*             ssize_t n = read(STDIN_FILENO, buffer, sizeof(buffer)); */
/*             if (n == 0) break; */
/*             if (n < 0) { */
/*                 if (errno == EINTR) continue; */
/*                 perror("stdin"); */
/*                 result = 1; */
/*                 break; */
/*             } */
/*             for (ssize_t j = 0; j < n; ++j) { */
/*                 uint8_t byte = buffer[j]; */
/*                 if (byte == '\r' || byte == '\n') byte = '\r'; */
/*                 else if (byte >= 'a' && byte <= 'z') byte = (uint8_t)(byte - 'a' + 'A'); */
/*                 if (send_all(socket_fd, &byte, 1) < 0) { */
/*                     result = 1; */
/*                     goto done; */
/*                 } */
/*             } */
/*         } */
/*     } */
/*  */
/* done: */
/*     restore_terminal(); */
/*     close(socket_fd); */
/*     return result; */
/* } */
