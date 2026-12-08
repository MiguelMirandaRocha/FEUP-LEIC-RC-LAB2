/* url.h: parsing of the ftp:// URL given on the command line. */
#ifndef URL_H
#define URL_H

#define URL_FIELD 512   /* size of each field, including the '\0' */

typedef struct {
    char user[URL_FIELD];       /* "anonymous" if the URL has no user */
    char password[URL_FIELD];   /* "anonymous" if the URL has no user */
    char host[URL_FIELD];       /* host name or dotted IP */
    char path[URL_FIELD];       /* path after the host, without the leading '/' */
    char filename[URL_FIELD];   /* last component of path: the output file name */
} url_t;

/* Parses ftp://[<user>:<password>@]<host>/<url-path> (RFC 1738).
 * Returns 0 on success, -1 on malformed URL. */
int parse_url(const char *str, url_t *url);

#endif
