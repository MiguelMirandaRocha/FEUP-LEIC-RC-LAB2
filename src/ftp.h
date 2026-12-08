/* ftp.h: TCP connections and the FTP control dialogue (commands and replies). */
#ifndef FTP_H
#define FTP_H

#include <stddef.h>

#define FTP_PORT 21        /* FTP control port */
#define REPLY_SIZE 1024    /* one reply (its last line); lines are cut at 1024 anyway */
#define CMD_SIZE 1100      /* one command line, "\r\n" included */

/* Resolves host with gethostbyname() and opens a TCP connection.
 * Returns the socket descriptor, or -1 on error. */
int connect_to(const char *host, int port);

/* Reads a full (possibly multi-line) reply. Returns the reply code,
 * or -1 if the connection closed or failed. The text goes into reply. */
int ftp_read_reply(int sock, char *reply, size_t size);

/* Sends "<cmd>\r\n". Returns 0 on success, -1 on error. */
int ftp_send_cmd(int sock, const char *cmd);

/* Sends cmd and reads the reply. Returns the reply code or -1. */
int ftp_command(int sock, const char *cmd, char *reply, size_t size);

/* Parses a 227 reply into ip (dotted string) and port. Returns 0 or -1. */
int parse_pasv(const char *reply, char *ip, size_t ip_size, int *port);

#endif
