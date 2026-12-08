/**
 * @file rig_cmd.c
 * @brief The command parser of the test rig (pure): one line of text to a
 *        rig_cmd_t. It checks only the syntax. rig_ctl checks the ranges.
 */
#include "rig_cmd.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_WORDS 4    /* one more than the longest command, to find extras */
#define CMD_LINE_MAX 96   /* the longest line, with the NUL; longer lines are rejected */

static bool is_sep(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

/* Divide buf into words, in the same memory. Returns the number of
 * words, up to MAX_WORDS. */
static int split(char *buf, char *words[MAX_WORDS])
{
    int n = 0;
    char *p = buf;
    while (*p != '\0' && n < MAX_WORDS) {
        while (is_sep(*p)) p++;
        if (*p == '\0') break;
        words[n++] = p;
        while (*p != '\0' && !is_sep(*p)) p++;
        if (*p != '\0') *p++ = '\0';
    }
    return n;
}

static bool parse_i32(const char *s, int32_t *out)
{
    char *end;
    errno = 0;
    long long v = strtoll(s, &end, 10);
    if (end == s || *end != '\0' || errno != 0) return false;
    if (v < INT32_MIN || v > INT32_MAX) return false;
    *out = (int32_t)v;
    return true;
}

/* A positive decimal integer, with no sign. */
static bool parse_u32_positive(const char *s, uint32_t *out)
{
    if (*s < '0' || *s > '9') return false;
    char *end;
    errno = 0;
    unsigned long long v = strtoull(s, &end, 10);
    if (*end != '\0' || errno != 0) return false;
    if (v == 0 || v > UINT32_MAX) return false;
    *out = (uint32_t)v;
    return true;
}

/* A weight in kg with up to three decimals, for example "4", "0.75" or
 * "1.125", to grams. No sign. */
static bool parse_kg(const char *s, int32_t *grams)
{
    int64_t whole = 0, frac = 0;
    int nd = 0, nf = 0;
    const char *p = s;
    for (; *p >= '0' && *p <= '9'; p++) {
        if (++nd > 6) return false;
        whole = whole * 10 + (*p - '0');
    }
    if (*p == '.') {
        for (p++; *p >= '0' && *p <= '9'; p++) {
            if (++nf > 3) return false;
            frac = frac * 10 + (*p - '0');
        }
        if (nf == 0) return false;
    }
    if (*p != '\0' || nd == 0) return false;
    for (int i = nf; i < 3; i++) frac *= 10;
    *grams = (int32_t)(whole * 1000 + frac);
    return true;
}

static rig_parse_result_t fail(char err[RIG_MSG_LEN], const char *msg)
{
    snprintf(err, RIG_MSG_LEN, "%s", msg);
    return RIG_PARSE_ERROR;
}

rig_parse_result_t rig_cmd_parse(const char *line, rig_cmd_t *out,
                                 char err[RIG_MSG_LEN])
{
    err[0] = '\0';
    char buf[CMD_LINE_MAX];
    if (strlen(line) >= sizeof buf) return fail(err, "the command is too long");
    memcpy(buf, line, strlen(line) + 1);
    char *w[MAX_WORDS];
    int n = split(buf, w);

    if (n == 0) return RIG_PARSE_EMPTY;

    if (strcmp(w[0], "move") == 0) {
        if (n != 3) return fail(err, "usage: move <steps> <interval_us>");
        rig_cmd_t c = { .type = RIG_CMD_MOVE };
        if (!parse_i32(w[1], &c.steps))
            return fail(err, "move: steps must be an integer");
        if (!parse_u32_positive(w[2], &c.interval_us))
            return fail(err, "move: interval_us must be a positive integer");
        *out = c;
        return RIG_PARSE_OK;
    }
    if (strcmp(w[0], "stop") == 0) {
        if (n != 1) return fail(err, "usage: stop");
        *out = (rig_cmd_t){ .type = RIG_CMD_STOP };
        return RIG_PARSE_OK;
    }
    if (strcmp(w[0], "status") == 0) {
        if (n != 1) return fail(err, "usage: status");
        *out = (rig_cmd_t){ .type = RIG_CMD_STATUS };
        return RIG_PARSE_OK;
    }
    if (strcmp(w[0], "unit") == 0) {
        if (n != 2 || w[1][0] < '1' || w[1][0] > '9' || w[1][1] != '\0')
            return fail(err, "usage: unit <1|2>");
        *out = (rig_cmd_t){ .type = RIG_CMD_UNIT, .unit = (uint8_t)(w[1][0] - '0') };
        return RIG_PARSE_OK;
    }
    if (strcmp(w[0], "release") == 0) {
        if (n != 1) return fail(err, "usage: release");
        *out = (rig_cmd_t){ .type = RIG_CMD_RELEASE };
        return RIG_PARSE_OK;
    }
    if (strcmp(w[0], "continue") == 0) {
        if (n != 1) return fail(err, "usage: continue");
        *out = (rig_cmd_t){ .type = RIG_CMD_CONTINUE };
        return RIG_PARSE_OK;
    }
    if (strcmp(w[0], "mode") == 0) {
        if (n != 2 || (strcmp(w[1], "stealth") != 0 && strcmp(w[1], "spread") != 0))
            return fail(err, "usage: mode <stealth|spread>");
        *out = (rig_cmd_t){ .type = RIG_CMD_MODE, .spread = strcmp(w[1], "spread") == 0 };
        return RIG_PARSE_OK;
    }
    if (strcmp(w[0], "temp") == 0) {
        rig_cmd_t c = { .type = RIG_CMD_TEMP };
        if (n != 3 || !parse_i32(w[1], &c.pause_c) || !parse_i32(w[2], &c.resume_c))
            return fail(err, "usage: temp <pause_c> <resume_c>");
        *out = c;
        return RIG_PARSE_OK;
    }
    if (strcmp(w[0], "tolerance") == 0) {
        rig_cmd_t c = { .type = RIG_CMD_TOLERANCE };
        if (n != 2 || !parse_i32(w[1], &c.steps))
            return fail(err, "usage: tolerance <microsteps>");
        *out = c;
        return RIG_PARSE_OK;
    }
    if (strcmp(w[0], "home") == 0) {
        if (n != 1) return fail(err, "usage: home");
        *out = (rig_cmd_t){ .type = RIG_CMD_HOME };
        return RIG_PARSE_OK;
    }
    if (strcmp(w[0], "weight") == 0) {
        rig_cmd_t c = { .type = RIG_CMD_WEIGHT };
        if (n != 2 || !parse_kg(w[1], &c.steps))
            return fail(err, "usage: weight <kg>, for example weight 4 or weight 0.75");
        *out = c;
        return RIG_PARSE_OK;
    }
    if (strcmp(w[0], "pad") == 0) {
        rig_cmd_t c = { .type = RIG_CMD_PAD };
        if (n != 2 || !parse_i32(w[1], &c.steps)) return fail(err, "usage: pad <mm>");
        *out = c;
        return RIG_PARSE_OK;
    }
    if (strcmp(w[0], "baseline") == 0) {
        if (n != 1) return fail(err, "usage: baseline");
        *out = (rig_cmd_t){ .type = RIG_CMD_BASELINE };
        return RIG_PARSE_OK;
    }
    if (strcmp(w[0], "backlash") == 0) {
        if (n != 1) return fail(err, "usage: backlash");
        *out = (rig_cmd_t){ .type = RIG_CMD_BACKLASH };
        return RIG_PARSE_OK;
    }
    if (strcmp(w[0], "summary") == 0) {
        if (n != 1) return fail(err, "usage: summary");
        *out = (rig_cmd_t){ .type = RIG_CMD_SUMMARY };
        return RIG_PARSE_OK;
    }
    /* The serial console parses these before it calls this function
     * (rig_net_cfg.h). Thus they arrive here only from MQTT. */
    if (strcmp(w[0], "wifi") == 0 || strcmp(w[0], "mqtt") == 0 || strcmp(w[0], "net") == 0) {
        snprintf(err, RIG_MSG_LEN, "%s: use the serial console for this command", w[0]);
        return RIG_PARSE_ERROR;
    }
    snprintf(err, RIG_MSG_LEN, "unknown command '%.16s' (the commands are in RIG_GUIDE.md)", w[0]);
    return RIG_PARSE_ERROR;
}

void rig_line_reset(rig_line_t *l)
{
    l->n = 0;
    l->done = false;
    l->buf[0] = '\0';
}

bool rig_line_add(rig_line_t *l, char c)
{
    if (l->done) rig_line_reset(l);
    if (c == '\r' || c == '\n') {
        l->done = true;
        return true;
    }
    if (c == '\b' || c == 0x7f) {
        if (l->n > 0) l->n--;
    } else if (l->n < sizeof l->buf - 1) {
        l->buf[l->n++] = c;
    }
    l->buf[l->n] = '\0';
    return false;
}
