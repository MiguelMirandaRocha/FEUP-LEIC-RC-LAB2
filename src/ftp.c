/* ftp.c: TCP connections and the FTP control dialogue.
 * Prints each command sent ("> CMD") and each reply line received ("< reply"). */
#include "ftp.h"

#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define LINE_SIZE 1024   /* one reply line; longer lines are cut */

/* Opens a TCP connection to host:port. Returns the socket, or -1 on error. */
int connect_to(const char *host, int port) {
    struct hostent *h = gethostbyname(host);   /* also accepts a dotted IP */
    if (h == NULL) {
        fprintf(stderr, "gethostbyname(%s): %s\n", host, hstrerror(h_errno));
        return -1;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    memcpy(&addr.sin_addr, h->h_addr_list[0], sizeof(addr.sin_addr));

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket");
        return -1;
    }

    printf("Connecting to %s (%s) port %d\n", host, inet_ntoa(addr.sin_addr), port);
    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("connect");
        close(sock);
        return -1;
    }
    return sock;
}

/* Reads one line, without the CR/LF. Returns its length, or -1.
 * Reads one byte at a time so it never reads past the '\n':
 * TCP is a byte stream, so one bigger recv() could return part of the next line. */
static int read_line(int sock, char *line, size_t size) {
    size_t len = 0;
    char c;
    while (1) {
        ssize_t n = recv(sock, &c, 1, 0);
        if (n <= 0) return -1;   /* 0 = server closed, -1 = error */
        if (c == '\n') break;
        if (c != '\r' && len + 1 < size) line[len++] = c;
    }
    line[len] = '\0';
    return (int)len;
}

/* Returns 1 if line starts with a reply code (3 digits, the first one 1-5). */
static int is_code(const char *line) {
    return line[0] >= '1' && line[0] <= '5' &&
           line[1] >= '0' && line[1] <= '9' &&
           line[2] >= '0' && line[2] <= '9';
}

/* Reads a reply. Returns its code, or -1 (the reason goes into reply). */
int ftp_read_reply(int sock, char *reply, size_t size) {
    char line[LINE_SIZE];
    snprintf(reply, size, "connection closed by server");
    if (read_line(sock, line, sizeof(line)) < 0) return -1;
    if (!is_code(line)) {
        snprintf(reply, size, "invalid reply: %s", line);
        return -1;
    }
    printf("< %s\n", line);
    snprintf(reply, size, "%s", line);

    if (line[3] == '-') {
        /* Multi-line: starts with "xyz-", ends with a line "xyz " (same code) */
        char code[4];
        memcpy(code, line, 3);
        code[3] = '\0';
        do {
            if (read_line(sock, line, sizeof(line)) < 0) {
                snprintf(reply, size, "connection closed by server");
                return -1;
            }
            printf("< %s\n", line);
        } while (!(strncmp(line, code, 3) == 0 && (line[3] == ' ' || line[3] == '\0')));
        snprintf(reply, size, "%s", line);
    }

    int code;
    sscanf(reply, "%3d", &code);   /* "227 ..." -> 227 */
    return code;
}

/* Sends cmd followed by "\r\n". Returns 0, or -1 on error. */
int ftp_send_cmd(int sock, const char *cmd) {
    char buf[CMD_SIZE];
    int len = snprintf(buf, sizeof(buf), "%s\r\n", cmd);
    if (len < 0 || (size_t)len >= sizeof(buf)) return -1;

    /* The password is hidden on screen only: it is still sent in clear text */
    if (strncmp(cmd, "PASS ", 5) == 0) printf("> PASS ****\n");
    else printf("> %s\n", cmd);

    int sent = 0;
    while (sent < len) {   /* send() may send only part of the buffer */
        ssize_t n = send(sock, buf + sent, len - sent, 0);
        if (n <= 0) return -1;
        sent += n;
    }
    return 0;
}

/* Sends cmd and reads its reply. Returns the reply code, or -1. */
int ftp_command(int sock, const char *cmd, char *reply, size_t size) {
    if (ftp_send_cmd(sock, cmd) < 0) return -1;
    return ftp_read_reply(sock, reply, size);
}

/* Parses "227 Entering Passive Mode (h1,h2,h3,h4,p1,p2)".
 * IP = h1.h2.h3.h4 and port = p1*256 + p2, e.g. (...,178,181) -> 45749.
 * Returns 0, or -1 if the reply is malformed. */
int parse_pasv(const char *reply, char *ip, size_t ip_size, int *port) {
    const char *p = strchr(reply, '(');
    if (p == NULL) return -1;

    int h1, h2, h3, h4, p1, p2;
    if (sscanf(p, "(%d,%d,%d,%d,%d,%d)", &h1, &h2, &h3, &h4, &p1, &p2) != 6) return -1;
    int v[] = {h1, h2, h3, h4, p1, p2};
    for (int i = 0; i < 6; i++)
        if (v[i] < 0 || v[i] > 255) return -1;   /* each value is one byte */

    snprintf(ip, ip_size, "%d.%d.%d.%d", h1, h2, h3, h4);
    *port = p1 * 256 + p2;
    return 0;
}
