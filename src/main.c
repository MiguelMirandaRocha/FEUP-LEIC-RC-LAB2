/* main.c: download ftp://[<user>:<password>@]<host>/<url-path>
 * Runs the FTP phases in order. The first phase that fails ends the program. */
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "ftp.h"
#include "url.h"

#define IP_SIZE 64           /* data connection IP, as text */
#define DATA_BUF_SIZE 8192   /* most bytes read by each recv() on the data connection */

/* Global so fail() can close whatever is open. -1 / NULL = not open. */
static int ctrl = -1, data = -1;   /* control and data sockets */
static FILE *out = NULL;           /* output file */
static const char *out_name = NULL;

/* Prints which phase failed, closes everything and deletes the partial file.
 * Returns 1, the exit code. */
static int fail(const char *phase, const char *reply) {
    if (reply && reply[0]) fprintf(stderr, "Error: %s failed (%s)\n", phase, reply);
    else fprintf(stderr, "Error: %s failed\n", phase);
    if (out) {
        fclose(out);
        remove(out_name);   /* do not leave a partial file */
    }
    if (data >= 0) close(data);
    if (ctrl >= 0) close(ctrl);
    return 1;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s ftp://[<user>:<password>@]<host>/<url-path>\n", argv[0]);
        return 1;
    }

    /* 1. URL */
    url_t url;
    if (parse_url(argv[1], &url) < 0) return fail("URL parsing", "invalid URL");
    printf("Host: %s | User: %s | Path: %s | File: %s\n",
           url.host, url.user, url.path, url.filename);

    char reply[REPLY_SIZE] = "", cmd[CMD_SIZE];
    int code;

    /* 2. Connection: the server speaks first (220 = ready) */
    if ((ctrl = connect_to(url.host, FTP_PORT)) < 0) return fail("connection", NULL);
    if (ftp_read_reply(ctrl, reply, sizeof(reply)) != 220) return fail("connection", reply);

    /* 3. Login: PASS only if USER gets 331; 230 = logged in */
    snprintf(cmd, sizeof(cmd), "USER %s", url.user);
    code = ftp_command(ctrl, cmd, reply, sizeof(reply));
    if (code == 331) {
        snprintf(cmd, sizeof(cmd), "PASS %s", url.password);
        code = ftp_command(ctrl, cmd, reply, sizeof(reply));
    }
    if (code != 230) return fail("login", reply);

    /* Binary mode, so the file's bytes arrive unchanged */
    if (ftp_command(ctrl, "TYPE I", reply, sizeof(reply)) != 200)
        return fail("binary mode (TYPE I)", reply);

    /* 4. Passive mode: 227 gives the IP and port of the data connection.
     *    Connect before RETR: the server may wait for this connection
     *    before it replies 150. */
    char ip[IP_SIZE];
    int port;
    if (ftp_command(ctrl, "PASV", reply, sizeof(reply)) != 227 ||
        parse_pasv(reply, ip, sizeof(ip), &port) < 0)
        return fail("passive mode", reply);
    if ((data = connect_to(ip, port)) < 0) return fail("data connection", NULL);

    /* 5. Get path: any 1xy reply (usually 150) means the transfer is starting */
    snprintf(cmd, sizeof(cmd), "RETR %s", url.path);
    code = ftp_command(ctrl, cmd, reply, sizeof(reply));
    if (code / 100 != 1) return fail("file retrieval (RETR)", reply);

    out_name = url.filename;
    if ((out = fopen(url.filename, "wb")) == NULL) {
        perror(url.filename);
        return fail("file creation", NULL);
    }

    /* recv() returns 0 when the server closes the data connection: end of file */
    char buf[DATA_BUF_SIZE];
    ssize_t n;
    long long total = 0;
    while ((n = recv(data, buf, sizeof(buf), 0)) > 0) {
        if (fwrite(buf, 1, n, out) != (size_t)n) return fail("file write", NULL);
        total += n;
    }
    if (n < 0) return fail("data transfer", NULL);
    close(data);
    data = -1;

    /* 226 (or 250) = transfer complete */
    code = ftp_read_reply(ctrl, reply, sizeof(reply));
    if (code != 226 && code != 250) return fail("transfer completion", reply);
    if (fclose(out) != 0) {   /* fclose writes the last buffered bytes, so it can fail */
        out = NULL;
        remove(out_name);
        return fail("file write", NULL);
    }
    out = NULL;

    /* 6. Quit */
    ftp_command(ctrl, "QUIT", reply, sizeof(reply));
    close(ctrl);

    printf("Success: saved '%s' (%lld bytes)\n", url.filename, total);
    return 0;
}
