#ifndef URL_H
#define URL_H

#define URL_FIELD 512

typedef struct {
    char user[URL_FIELD];
    char password[URL_FIELD];
    char host[URL_FIELD];
    char path[URL_FIELD];
    char filename[URL_FIELD];
} url_t;

/* Parses ftp://[<user>:<password>@]<host>/<url-path> (RFC 1738).
 * Returns 0 on success, -1 on malformed URL. */
int parse_url(const char *str, url_t *url);

#endif
