/**
 * @file rig_record.c
 * @brief The topic and the JSON text of a rig record (pure). The publish
 *        adapters use it. rig_ctl does not.
 */
#include "rig_record.h"

#include <stdio.h>

int rig_record_topic(const rig_record_t *rec, char *buf, size_t len)
{
    int n = -1;
    switch (rec->topic) {
    case RIG_TOPIC_MOVE:   n = snprintf(buf, len, "rig/%u/move", (unsigned)rec->unit);  break;
    case RIG_TOPIC_EVENT:  n = snprintf(buf, len, "rig/%u/event", (unsigned)rec->unit); break;
    case RIG_TOPIC_STATUS: n = snprintf(buf, len, "rig/status"); break;
    case RIG_TOPIC_REPLY:  n = snprintf(buf, len, "rig/reply");  break;
    case RIG_TOPIC_LOSS:   n = snprintf(buf, len, "rig/%u/loss", (unsigned)rec->unit); break;
    }
    if (n < 0 || (size_t)n >= len) {
        if (len > 0) buf[0] = '\0';
        return -1;
    }
    return n;
}

const char *rig_drv_name(rig_drv_t drv)
{
    switch (drv) {
    case RIG_DRV_DOWN:  return "down";
    case RIG_DRV_READY: return "ready";
    case RIG_DRV_FAULT: return "fault";
    }
    return "unknown";
}

const char *rig_magnet_name(rig_magnet_t m)
{
    switch (m) {
    case RIG_MAG_NO_REPLY: return "no_reply";
    case RIG_MAG_NONE:     return "none";
    case RIG_MAG_WEAK:     return "weak";
    case RIG_MAG_STRONG:   return "strong";
    case RIG_MAG_OK:       return "ok";
    }
    return "unknown";
}

const char *rig_state_name(rig_state_t state)
{
    switch (state) {
    case RIG_STATE_IDLE:   return "idle";
    case RIG_STATE_MOVING: return "moving";
    }
    return "unknown";
}

/* Copy s into out as the body of a JSON string. Returns false when out is
 * too small. */
static bool json_escape(const char *s, char *out, size_t len)
{
    size_t o = 0;
    for (; *s != '\0'; s++) {
        unsigned char c = (unsigned char)*s;
        char tmp[7];
        int n;
        if (c == '"' || c == '\\') n = snprintf(tmp, sizeof tmp, "\\%c", c);
        else if (c < 0x20)         n = snprintf(tmp, sizeof tmp, "\\u%04x", c);
        else                       n = snprintf(tmp, sizeof tmp, "%c", c);
        if (o + (size_t)n >= len) return false;
        for (int i = 0; i < n; i++) out[o++] = tmp[i];
    }
    out[o] = '\0';
    return true;
}

/* A temperature in 0.1 °C as a JSON number with one decimal, or null. */
static const char *temp_json(bool valid, int16_t c10, char out[12])
{
    if (!valid) return "null";
    int v = c10 < 0 ? -c10 : c10;
    snprintf(out, 12, "%s%d.%d", c10 < 0 ? "-" : "", v / 10, v % 10);
    return out;
}

int rig_record_json(const rig_record_t *rec, char *buf, size_t len)
{
    char t[12];
    int n = -1;
    switch (rec->topic) {
    case RIG_TOPIC_MOVE:
        n = snprintf(buf, len,
                     "{\"from\":%ld,\"target\":%ld,\"end\":%ld,"
                     "\"interval_us\":%lu,\"completed\":%s,\"temp_c\":%s}",
                     (long)rec->move.from, (long)rec->move.target,
                     (long)rec->move.end, (unsigned long)rec->move.interval_us,
                     rec->move.completed ? "true" : "false",
                     temp_json(rec->move.temp_valid, rec->move.temp_c10, t));
        break;
    case RIG_TOPIC_STATUS: {
        char motor[RIG_NAME_LEN * 6];
        if (!json_escape(rec->status.motor, motor, sizeof motor)) break;
        n = snprintf(buf, len,
                     "{\"state\":\"%s\",\"position\":%ld,\"unit\":%u,"
                     "\"motor\":\"%s\",\"driver\":\"%s\",\"enabled\":%s,"
                     "\"mode\":\"%s\",\"home_required\":%s,"
                     "\"drv_status\":\"0x%08lx\",\"sg_result\":%lu,"
                     "\"limit\":\"%s\",\"limit_fault\":%s,\"homing\":%s,"
                     "\"temp_c\":%s,\"paused\":%s,\"angle\":%d,\"magnet\":\"%s\","
                     "\"tolerance\":%ld}",
                     rig_state_name(rec->status.state),
                     (long)rec->status.position, (unsigned)rec->unit, motor,
                     rig_drv_name(rec->status.driver),
                     rec->status.enabled ? "true" : "false",
                     rec->status.spread ? "spread" : "stealth",
                     rec->status.home_required ? "true" : "false",
                     (unsigned long)rec->status.drv_status,
                     (unsigned long)rec->status.sg_result,
                     rec->status.limit_open ? "open" : "closed",
                     rec->status.limit_fault ? "true" : "false",
                     rec->status.homing ? "true" : "false",
                     temp_json(rec->status.temp_valid, rec->status.temp_c10, t),
                     rec->status.paused ? "true" : "false",
                     (int)rec->status.angle, rig_magnet_name(rec->status.magnet),
                     (long)rec->status.tolerance);
        break;
    }
    case RIG_TOPIC_EVENT: {
        char name[RIG_NAME_LEN * 6];
        char text[RIG_MSG_LEN * 6];
        if (!json_escape(rec->event.name, name, sizeof name)) break;
        if (!json_escape(rec->event.text, text, sizeof text)) break;
        n = snprintf(buf, len,
                     "{\"event\":\"%s\",\"drv_status\":\"0x%08lx\",\"text\":\"%s\"}",
                     name, (unsigned long)rec->event.drv_status, text);
        break;
    }
    case RIG_TOPIC_LOSS:
        n = snprintf(buf, len,
                     "{\"position\":%ld,\"from\":%ld,\"target\":%ld,\"interval_us\":%lu,"
                     "\"loss\":%ld,\"angle\":%u,\"tolerance\":%ld}",
                     (long)rec->loss.position, (long)rec->loss.from, (long)rec->loss.target,
                     (unsigned long)rec->loss.interval_us, (long)rec->loss.loss,
                     (unsigned)rec->loss.angle, (long)rec->loss.tolerance);
        break;
    case RIG_TOPIC_REPLY: {
        char text[RIG_MSG_LEN * 6];   /* each byte can become \u00XX */
        if (!json_escape(rec->reply.text, text, sizeof text)) break;
        n = snprintf(buf, len, "{\"ok\":%s,\"text\":\"%s\"}",
                     rec->reply.ok ? "true" : "false", text);
        break;
    }
    }
    if (n < 0 || (size_t)n >= len) {
        if (len > 0) buf[0] = '\0';
        return -1;
    }
    return n;
}
