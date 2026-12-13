#include <unity.h>
#include <string.h>
#include "../../src/rig_net_cfg.c"
#include "../../src/rig_cmd.c"

void setUp(void) {}
void tearDown(void) {}

static rig_net_cfg_t C;
static char ERR[RIG_NET_ERR_LEN];

static rig_net_parse_t parse(const char *line)
{
    memset(&C, 0, sizeof C);
    return rig_net_parse(line, &C, ERR);
}

static void test_other_commands_are_not_network_commands(void)
{
    TEST_ASSERT_EQUAL(RIG_NET_NONE, parse("move 100 200"));
    TEST_ASSERT_EQUAL(RIG_NET_NONE, parse("status"));
    TEST_ASSERT_EQUAL(RIG_NET_NONE, parse(""));
    TEST_ASSERT_EQUAL(RIG_NET_NONE, parse("wifis a b"));
    TEST_ASSERT_EQUAL(RIG_NET_NONE, parse("network"));
    /* An unknown command with a quote goes to the main parser unchanged. */
    TEST_ASSERT_EQUAL(RIG_NET_NONE, parse("x \"y"));
}

static void test_wifi_sets_the_ssid_and_password(void)
{
    TEST_ASSERT_EQUAL(RIG_NET_WIFI, parse("wifi home secret12\r\n"));
    TEST_ASSERT_EQUAL_STRING("home", C.ssid);
    TEST_ASSERT_EQUAL_STRING("secret12", C.wifi_pass);
    TEST_ASSERT_EQUAL_STRING("", C.uri);           /* the other fields stay */
}

static void test_wifi_words_in_quotes_can_have_spaces(void)
{
    TEST_ASSERT_EQUAL(RIG_NET_WIFI, parse("  wifi \"My Home\" \"pass word 1\""));
    TEST_ASSERT_EQUAL_STRING("My Home", C.ssid);
    TEST_ASSERT_EQUAL_STRING("pass word 1", C.wifi_pass);
}

static void test_wifi_open_network(void)
{
    TEST_ASSERT_EQUAL(RIG_NET_WIFI, parse("wifi cafe \"\""));
    TEST_ASSERT_EQUAL_STRING("", C.wifi_pass);
}

static void test_wifi_rejects_bad_values(void)
{
    TEST_ASSERT_EQUAL(RIG_NET_ERROR, parse("wifi home"));
    TEST_ASSERT_EQUAL_STRING("usage: wifi <ssid> <password>", ERR);
    TEST_ASSERT_EQUAL(RIG_NET_ERROR, parse("wifi home a b"));
    TEST_ASSERT_EQUAL(RIG_NET_ERROR, parse("wifi \"\" secret12"));
    TEST_ASSERT_EQUAL(RIG_NET_ERROR, parse("wifi 123456789012345678901234567890123 secret12"));
    TEST_ASSERT_EQUAL(RIG_NET_ERROR, parse("wifi home short"));
    TEST_ASSERT_EQUAL(RIG_NET_ERROR,
        parse("wifi home 0123456789012345678901234567890123456789012345678901234567890123x"));
    /* 64 characters must be hex digits. */
    TEST_ASSERT_EQUAL(RIG_NET_ERROR,
        parse("wifi home g123456789012345678901234567890123456789012345678901234567890123"));
    TEST_ASSERT_EQUAL(RIG_NET_WIFI,
        parse("wifi home a123456789012345678901234567890123456789012345678901234567890123"));
}

static void test_quotes_that_do_not_close_are_rejected(void)
{
    TEST_ASSERT_EQUAL(RIG_NET_ERROR, parse("wifi \"home secret12"));
    TEST_ASSERT_EQUAL(RIG_NET_ERROR, parse("wifi ho\"me secret12"));
    TEST_ASSERT_EQUAL(RIG_NET_ERROR, parse("wifi \"home\"x secret12"));
}

static void test_mqtt_sets_the_broker(void)
{
    TEST_ASSERT_EQUAL(RIG_NET_MQTT, parse("mqtt mqtt://192.168.1.3:1883 rig Abc123xyz"));
    TEST_ASSERT_EQUAL_STRING("mqtt://192.168.1.3:1883", C.uri);
    TEST_ASSERT_EQUAL_STRING("rig", C.user);
    TEST_ASSERT_EQUAL_STRING("Abc123xyz", C.mqtt_pass);
    TEST_ASSERT_EQUAL_STRING("", C.ssid);
}

static void test_mqtt_rejects_bad_values(void)
{
    TEST_ASSERT_EQUAL(RIG_NET_ERROR, parse("mqtt mqtt://h rig"));
    TEST_ASSERT_EQUAL_STRING("usage: mqtt <uri> <user> <password>", ERR);
    TEST_ASSERT_EQUAL(RIG_NET_ERROR, parse("mqtt http://h rig pw"));
    TEST_ASSERT_EQUAL(RIG_NET_ERROR, parse("mqtt mqtts://h rig pw"));   /* no TLS */
    TEST_ASSERT_EQUAL(RIG_NET_ERROR, parse("mqtt mqtt:// rig pw"));
    TEST_ASSERT_EQUAL(RIG_NET_ERROR,
        parse("mqtt mqtt://h 123456789012345678901234567890123 pw"));
}

static void test_net_has_no_arguments(void)
{
    TEST_ASSERT_EQUAL(RIG_NET_SHOW, parse("net"));
    TEST_ASSERT_EQUAL(RIG_NET_ERROR, parse("net x"));
}

/* The error texts and the description never contain a password. */
static void test_no_text_contains_a_password(void)
{
    const char *bad[] = {
        "wifi home secretPW1 extra",
        "wifi \"\" secretPW1",
        "mqtt http://h rig secretPW1",
        "mqtt mqtt://h 123456789012345678901234567890123 secretPW1",
    };
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        TEST_ASSERT_EQUAL(RIG_NET_ERROR, parse(bad[i]));
        TEST_ASSERT_NULL(strstr(ERR, "secretPW1"));
    }

    rig_net_cfg_t c = { 0 };
    strcpy(c.ssid, "home");
    strcpy(c.wifi_pass, "wifiPW123");
    strcpy(c.uri, "mqtt://192.168.1.3:1883");
    strcpy(c.user, "rig");
    strcpy(c.mqtt_pass, "mqttPW456");
    char d[200];
    TEST_ASSERT_GREATER_THAN(0, rig_net_describe(&c, d, sizeof d));
    TEST_ASSERT_EQUAL_STRING(
        "ssid 'home' (password set), mqtt mqtt://192.168.1.3:1883 user 'rig' (password set)", d);
    TEST_ASSERT_NULL(strstr(d, "wifiPW123"));
    TEST_ASSERT_NULL(strstr(d, "mqttPW456"));
}

static void test_describe_when_nothing_is_set(void)
{
    rig_net_cfg_t c = { 0 };
    char d[64];
    TEST_ASSERT_GREATER_THAN(0, rig_net_describe(&c, d, sizeof d));
    TEST_ASSERT_EQUAL_STRING("wifi not set, mqtt not set", d);
    TEST_ASSERT_EQUAL_INT(-1, rig_net_describe(&c, d, 10));
}

/* From MQTT, the main parser rejects the serial-only commands. */
static void test_main_parser_rejects_network_commands(void)
{
    rig_cmd_t cmd;
    char err[RIG_MSG_LEN];
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, rig_cmd_parse("wifi home secretPW1", &cmd, err));
    TEST_ASSERT_EQUAL_STRING("wifi: use the serial console for this command", err);
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, rig_cmd_parse("mqtt mqtt://h rig secretPW1", &cmd, err));
    TEST_ASSERT_NULL(strstr(err, "secretPW1"));
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, rig_cmd_parse("net", &cmd, err));
}

/* A long mqtt line fits in the console line buffer. */
static void test_console_line_holds_a_long_mqtt_command(void)
{
    char line[220];
    memset(line, 0, sizeof line);
    strcpy(line, "mqtt mqtt://");
    memset(line + strlen(line), 'h', 80);               /* uri of 92 bytes */
    strcat(line, " 12345678901234567890123456789012 ");  /* user of 32 */
    memset(line + strlen(line), 'p', 64);                /* password of 64 */
    rig_line_t l;
    rig_line_reset(&l);
    for (const char *p = line; *p; p++) rig_line_add(&l, *p);
    TEST_ASSERT_TRUE(rig_line_add(&l, '\n'));
    TEST_ASSERT_EQUAL_STRING(line, l.buf);
    TEST_ASSERT_EQUAL(RIG_NET_MQTT, parse(l.buf));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_other_commands_are_not_network_commands);
    RUN_TEST(test_wifi_sets_the_ssid_and_password);
    RUN_TEST(test_wifi_words_in_quotes_can_have_spaces);
    RUN_TEST(test_wifi_open_network);
    RUN_TEST(test_wifi_rejects_bad_values);
    RUN_TEST(test_quotes_that_do_not_close_are_rejected);
    RUN_TEST(test_mqtt_sets_the_broker);
    RUN_TEST(test_mqtt_rejects_bad_values);
    RUN_TEST(test_net_has_no_arguments);
    RUN_TEST(test_no_text_contains_a_password);
    RUN_TEST(test_describe_when_nothing_is_set);
    RUN_TEST(test_main_parser_rejects_network_commands);
    RUN_TEST(test_console_line_holds_a_long_mqtt_command);
    return UNITY_END();
}
