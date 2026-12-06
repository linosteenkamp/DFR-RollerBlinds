/**
 * @file rig_net_cfg.c
 * @brief The serial-only network commands of the test rig (pure). Refer
 *        to rig_net_cfg.h.
 */
#include "rig_net_cfg.h"

#include <stdio.h>
#include <string.h>

#define NET_LINE_MAX 256   /* the longest line, with the NUL */
#define NET_WORDS    5     /* one more than the longest command, to find extras */

static bool net_is_sep(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

/* Divide buf into words, in the same memory. A word in double quotes can
 * contain spaces, and it can be empty. Returns the number of words (up to
 * NET_WORDS), or -1 for a quote with no end. */
static int net_split(char *buf, char *words[NET_WORDS])
{
    int n = 0;
    char *p = buf;
    while (n < NET_WORDS) {
        while (net_is_sep(*p)) p++;
        if (*p == '\0') break;
        if (*p == '"') {
            char *end = strchr(p + 1, '"');
            if (end == NULL) return -1;
            *end = '\0';
            words[n++] = p + 1;
            p = end + 1;
            if (*p != '\0' && !net_is_sep(*p)) return -1;   /* "ab"cd */
        } else {
            words[n++] = p;
            while (*p != '\0' && !net_is_sep(*p)) {
                if (*p == '"') return -1;                /* ab"cd */
                p++;
            }
            if (*p != '\0') *p++ = '\0';
        }
    }
    return n;
}

static rig_net_parse_t net_fail(char err[RIG_NET_ERR_LEN], const char *msg)
{
    snprintf(err, RIG_NET_ERR_LEN, "%s", msg);
    return RIG_NET_ERROR;
}

static bool net_starts_with(const char *s, const char *prefix)
{
    return strncmp(s, prefix, strlen(prefix)) == 0;
}

static bool net_all_hex(const char *s)
{
    for (; *s; s++) {
        char c = *s;
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')))
            return false;
    }
    return true;
}

rig_net_parse_t rig_net_parse(const char *line, rig_net_cfg_t *out,
                              char err[RIG_NET_ERR_LEN])
{
    err[0] = '\0';
    /* Find the first word without a change to the line. */
    const char *p = line;
    while (net_is_sep(*p)) p++;
    size_t w0 = 0;
    while (p[w0] != '\0' && !net_is_sep(p[w0])) w0++;
    bool is_wifi = w0 == 4 && strncmp(p, "wifi", 4) == 0;
    bool is_mqtt = w0 == 4 && strncmp(p, "mqtt", 4) == 0;
    bool is_net  = w0 == 3 && strncmp(p, "net", 3) == 0;
    if (!is_wifi && !is_mqtt && !is_net) return RIG_NET_NONE;

    char buf[NET_LINE_MAX];
    if (strlen(line) >= sizeof buf) return net_fail(err, "the command is too long");
    memcpy(buf, line, strlen(line) + 1);
    char *w[NET_WORDS];
    int n = net_split(buf, w);
    if (n < 0) return net_fail(err, "a double quote has no end, or is in a word");

    if (is_net) {
        if (n != 1) return net_fail(err, "usage: net");
        return RIG_NET_SHOW;
    }
    if (is_wifi) {
        if (n != 3) return net_fail(err, "usage: wifi <ssid> <password>");
        size_t s = strlen(w[1]), k = strlen(w[2]);
        if (s == 0 || s >= RIG_SSID_LEN) return net_fail(err, "wifi: the ssid must be 1 to 32 bytes");
        /* WPA2: 8 to 63 characters, or 64 hex digits. "" = an open network. */
        if (k != 0 && (k < 8 || k > 64 || (k == 64 && !net_all_hex(w[2]))))
            return net_fail(err, "wifi: the password must be 8 to 63 characters, 64 hex digits, or \"\"");
        memcpy(out->ssid, w[1], s + 1);
        memcpy(out->wifi_pass, w[2], k + 1);
        return RIG_NET_WIFI;
    }
    /* mqtt */
    if (n != 4) return net_fail(err, "usage: mqtt <uri> <user> <password>");
    size_t u = strlen(w[1]), us = strlen(w[2]), k = strlen(w[3]);
    if (!net_starts_with(w[1], "mqtt://") || u <= strlen("mqtt://"))
        return net_fail(err, "mqtt: the uri must start with mqtt://");
    if (u >= RIG_URI_LEN) return net_fail(err, "mqtt: the uri is too long");
    if (us >= RIG_USER_LEN) return net_fail(err, "mqtt: the user must be 32 bytes or less");
    if (k >= RIG_MQTT_PASS_LEN) return net_fail(err, "mqtt: the password must be 64 bytes or less");
    memcpy(out->uri, w[1], u + 1);
    memcpy(out->user, w[2], us + 1);
    memcpy(out->mqtt_pass, w[3], k + 1);
    return RIG_NET_MQTT;
}

int rig_net_describe(const rig_net_cfg_t *cfg, char *buf, size_t len)
{
    int n;
    if (cfg->ssid[0] == '\0') {
        n = snprintf(buf, len, "wifi not set");
    } else {
        n = snprintf(buf, len, "ssid '%s' (%s)", cfg->ssid,
                     cfg->wifi_pass[0] ? "password set" : "open network");
    }
    if (n < 0 || (size_t)n >= len) return -1;
    int m;
    if (cfg->uri[0] == '\0') {
        m = snprintf(buf + n, len - (size_t)n, ", mqtt not set");
    } else {
        m = snprintf(buf + n, len - (size_t)n, ", mqtt %s user '%s' (%s)", cfg->uri,
                     cfg->user, cfg->mqtt_pass[0] ? "password set" : "no password");
    }
    if (m < 0 || (size_t)m >= len - (size_t)n) return -1;
    return n + m;
}
