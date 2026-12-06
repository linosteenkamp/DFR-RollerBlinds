#ifndef RIG_NET_CFG_H
#define RIG_NET_CFG_H

/* The network settings of the test rig, and the serial-only commands that
 * set them (pure, for the host tests). The serial console gives each line
 * to rig_net_parse() before rig_cmd_parse(). These commands never go to
 * the dispatcher queue, so a password is never in a queue item or in a
 * record. The commands:
 *
 *   wifi <ssid> <password>       the Wi-Fi network ("" = an open network)
 *   mqtt <uri> <user> <password> the broker, for example mqtt://192.168.1.3:1883
 *   net                          show the network state (no passwords)
 *
 * A word can be in double quotes, for a space in it. A word cannot
 * contain a double quote. The rig uses new settings at the next boot. */

#include <stdbool.h>
#include <stddef.h>

#define RIG_SSID_LEN      33   /* 32 bytes and the NUL */
#define RIG_WIFI_PASS_LEN 65   /* 64 bytes (64 hex digits) and the NUL */
#define RIG_URI_LEN       96
#define RIG_USER_LEN      33
#define RIG_MQTT_PASS_LEN 65

typedef struct {
    char ssid[RIG_SSID_LEN];
    char wifi_pass[RIG_WIFI_PASS_LEN];
    char uri[RIG_URI_LEN];
    char user[RIG_USER_LEN];
    char mqtt_pass[RIG_MQTT_PASS_LEN];
} rig_net_cfg_t;

typedef enum {
    RIG_NET_NONE,   /* not a network command: give the line to rig_cmd_parse */
    RIG_NET_WIFI,   /* out->ssid and out->wifi_pass are set */
    RIG_NET_MQTT,   /* out->uri, out->user and out->mqtt_pass are set */
    RIG_NET_SHOW,   /* net */
    RIG_NET_ERROR,  /* err has a message; it never contains a password */
} rig_net_parse_t;

#define RIG_NET_ERR_LEN 96

/* Parse one console line. *out is changed only for RIG_NET_WIFI and
 * RIG_NET_MQTT, and then only the fields of that command. */
rig_net_parse_t rig_net_parse(const char *line, rig_net_cfg_t *out,
                              char err[RIG_NET_ERR_LEN]);

/* Write the settings as text, for example
 * "ssid 'home' (password set), mqtt mqtt://192.168.1.3:1883 user 'rig' (password set)".
 * The text never contains a password. Returns the length, or -1 when buf
 * is too small. */
int rig_net_describe(const rig_net_cfg_t *cfg, char *buf, size_t len);

#endif /* RIG_NET_CFG_H */
