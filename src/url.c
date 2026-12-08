/* url.c: splits an ftp:// URL into user, password, host, path and file name. */
#include "url.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

/* Copies n chars of src into dst (size URL_FIELD), decoding %XX escapes.
 * Returns 0, or -1 if an escape is malformed or the result does not fit. */
static int decode(char *dst, const char *src, size_t n) {
    size_t j = 0;
    for (size_t i = 0; i < n; i++) {
        if (j + 1 >= URL_FIELD) return -1;
        if (src[i] == '%') {
            /* "%XX" = the byte with hex value XX, e.g. "%20" = ' ' */
            if (i + 2 >= n) return -1;
            if (!isxdigit((unsigned char)src[i + 1]) || !isxdigit((unsigned char)src[i + 2]))
                return -1;
            char hex[3] = {src[i + 1], src[i + 2], '\0'};
            unsigned int c;
            sscanf(hex, "%x", &c);
            dst[j++] = (char)c;
            i += 2;
        } else {
            dst[j++] = src[i];
        }
    }
    dst[j] = '\0';
    return 0;
}

/* Fills url from str. Returns 0, or -1 if the URL is malformed. */
int parse_url(const char *str, url_t *url) {
    const char *prefix = "ftp://";
    memset(url, 0, sizeof(*url));

    if (strncmp(str, prefix, strlen(prefix)) != 0) return -1;
    const char *auth = str + strlen(prefix);

    const char *slash = strchr(auth, '/');
    if (slash == NULL) return -1;                     /* no path */

    /* user:password@ part, if present, before the first '/' */
    const char *at = memchr(auth, '@', slash - auth);
    const char *host = auth;
    if (at != NULL) {
        const char *colon = memchr(auth, ':', at - auth);
        if (colon == NULL) return -1;                 /* needs user:password */
        if (decode(url->user, auth, colon - auth) < 0) return -1;
        if (decode(url->password, colon + 1, at - colon - 1) < 0) return -1;
        if (url->user[0] == '\0') return -1;
        host = at + 1;
    } else {
        strcpy(url->user, "anonymous");               /* anonymous FTP by convention */
        strcpy(url->password, "anonymous");
    }

    size_t host_len = slash - host;
    if (host_len == 0 || host_len >= URL_FIELD) return -1;
    memcpy(url->host, host, host_len);
    url->host[host_len] = '\0';

    if (decode(url->path, slash + 1, strlen(slash + 1)) < 0) return -1;

    const char *name = strrchr(url->path, '/');
    name = name ? name + 1 : url->path;
    if (name[0] == '\0') return -1;                   /* empty path or ends in '/' */
    strcpy(url->filename, name);
    return 0;
}
