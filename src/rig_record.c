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
    case RIG_TOPIC_BASELINE: n = snprintf(buf, len, "rig/%u/baseline", (unsigned)rec->unit); break;
    case RIG_TOPIC_BACKLASH: n = snprintf(buf, len, "rig/%u/backlash", (unsigned)rec->unit); break;
    case RIG_TOPIC_SUMMARY:  n = snprintf(buf, len, "rig/%u/summary", (unsigned)rec->unit); break;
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

const char *rig_fault_name(uint8_t kind)
{
    switch ((rig_fault_kind_t)kind) {
    case RIG_FLT_NONE:        return "none";
    case RIG_FLT_LOSS:        return "loss";
    case RIG_FLT_DRIVER:      return "driver_fault";
    case RIG_FLT_DRIVER_DOWN: return "driver_down";
    case RIG_FLT_LIMIT:       return "limit_fault";
    case RIG_FLT_INTERRUPTED: return "interrupted_run";
    case RIG_FLT_HOME:        return "home_failed";
    case RIG_FLT_PROCEDURE:   return "procedure_failed";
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

/* A weight in grams as a JSON number in kg with two decimals, for
 * example "0.75". */
static const char *kg_json(int32_t g, char out[16])
{
    int32_t h = (g < 0 ? -g : g) + 5;   /* hundredths of a kg, rounded */
    h /= 10;
    snprintf(out, 16, "%s%ld.%02ld", g < 0 ? "-" : "", (long)(h / 100), (long)(h % 100));
    return out;
}

/* The totals as JSON fields, with no braces. run_h has two decimals, revs
 * one decimal. */
static int totals_json(const rig_totals_t *t, char *buf, size_t len)
{
    uint32_t rh = (t->run_s + 18) / 36;   /* hundredths of an hour */
    uint64_t rv = t->steps / 2400;        /* tenths of a revolution */
    return snprintf(buf, len,
                    "\"starts\":%lu,\"reversals\":%lu,\"cycles\":%lu,\"revs\":%llu.%llu,"
                    "\"run_h\":%lu.%02lu,\"faults\":%lu",
                    (unsigned long)t->starts, (unsigned long)t->reversals,
                    (unsigned long)t->cycles, (unsigned long long)(rv / 10),
                    (unsigned long long)(rv % 10), (unsigned long)(rh / 100),
                    (unsigned long)(rh % 100), (unsigned long)t->faults);
}

int rig_record_json(const rig_record_t *rec, char *buf, size_t len)
{
    char t[12];
    char w[16];
    char tot[200];
    int n = -1;
    kg_json(rec->weight_g, w);
    switch (rec->topic) {
    case RIG_TOPIC_MOVE:
        n = snprintf(buf, len,
                     "{\"from\":%ld,\"target\":%ld,\"end\":%ld,"
                     "\"interval_us\":%lu,\"completed\":%s,\"temp_c\":%s,\"weight\":%s}",
                     (long)rec->move.from, (long)rec->move.target,
                     (long)rec->move.end, (unsigned long)rec->move.interval_us,
                     rec->move.completed ? "true" : "false",
                     temp_json(rec->move.temp_valid, rec->move.temp_c10, t), w);
        break;
    case RIG_TOPIC_STATUS: {
        char motor[RIG_NAME_LEN * 6];
        if (!json_escape(rec->status.motor, motor, sizeof motor)) break;
        if (totals_json(&rec->status.totals, tot, sizeof tot) >= (int)sizeof tot) break;
        n = snprintf(buf, len,
                     "{\"state\":\"%s\",\"position\":%ld,\"unit\":%u,"
                     "\"motor\":\"%s\",\"driver\":\"%s\",\"enabled\":%s,"
                     "\"mode\":\"%s\",\"home_required\":%s,"
                     "\"drv_status\":\"0x%08lx\",\"sg_result\":%lu,"
                     "\"limit\":\"%s\",\"limit_fault\":%s,\"homing\":%s,"
                     "\"temp_c\":%s,\"paused\":%s,\"angle\":%d,\"magnet\":\"%s\","
                     "\"tolerance\":%ld,\"weight\":%s,\"baseline_required\":%s,"
                     "\"procedure\":\"%s\",%s}",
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
                     (long)rec->status.tolerance, w,
                     rec->status.baseline_required ? "true" : "false",
                     rec->status.procedure ? rec->status.procedure : "none", tot);
        break;
    }
    case RIG_TOPIC_EVENT: {
        char name[RIG_NAME_LEN * 6];
        char text[RIG_MSG_LEN * 6];
        if (!json_escape(rec->event.name, name, sizeof name)) break;
        if (!json_escape(rec->event.text, text, sizeof text)) break;
        n = snprintf(buf, len,
                     "{\"event\":\"%s\",\"drv_status\":\"0x%08lx\",\"text\":\"%s\","
                     "\"weight\":%s}",
                     name, (unsigned long)rec->event.drv_status, text, w);
        break;
    }
    case RIG_TOPIC_LOSS:
        n = snprintf(buf, len,
                     "{\"position\":%ld,\"from\":%ld,\"target\":%ld,\"interval_us\":%lu,"
                     "\"loss\":%ld,\"angle\":%u,\"tolerance\":%ld,\"weight\":%s}",
                     (long)rec->loss.position, (long)rec->loss.from, (long)rec->loss.target,
                     (unsigned long)rec->loss.interval_us, (long)rec->loss.loss,
                     (unsigned)rec->loss.angle, (long)rec->loss.tolerance, w);
        break;
    case RIG_TOPIC_BASELINE:
        n = snprintf(buf, len,
                     "{\"cycles\":%u,\"interval_us\":%lu,\"peak\":%ld,\"tolerance\":%ld,"
                     "\"single_stall\":%s,\"weight\":%s}",
                     (unsigned)rec->baseline.cycles, (unsigned long)rec->baseline.interval_us,
                     (long)rec->baseline.peak, (long)rec->baseline.tolerance,
                     rec->baseline.single_stall ? "true" : "false", w);
        break;
    case RIG_TOPIC_BACKLASH: {
        int32_t rp = rec->backlash.ratio_pct;
        n = snprintf(buf, len,
                     "{\"values\":[%ld,%ld,%ld],\"mean\":%ld,\"spread\":%ld,"
                     "\"baseline\":%ld,\"ratio\":%ld.%02ld,\"pad_mm\":%ld,"
                     "\"load_on\":%s,\"saturated\":%s,\"weight\":%s}",
                     (long)rec->backlash.value[0], (long)rec->backlash.value[1],
                     (long)rec->backlash.value[2], (long)rec->backlash.mean,
                     (long)rec->backlash.spread, (long)rec->backlash.baseline,
                     (long)(rp / 100), (long)(rp % 100), (long)rec->backlash.pad_mm,
                     rec->backlash.load_on ? "true" : "false",
                     rec->backlash.saturated ? "true" : "false", w);
        break;
    }
    case RIG_TOPIC_SUMMARY: {
        if (totals_json(&rec->summary.totals, tot, sizeof tot) >= (int)sizeof tot) break;
        char lg[RIG_SUMMARY_PART * 64 + 4];
        size_t o = 0;
        lg[0] = '\0';
        bool ok = true;
        for (int i = 0; i < rec->summary.n && i < RIG_SUMMARY_PART; i++) {
            const rig_fault_t *f = &rec->summary.log[i];
            int k = snprintf(lg + o, sizeof lg - o, "%s{\"t\":%lu,\"k\":\"%s\",\"v\":%ld}",
                             i ? "," : "", (unsigned long)f->time, rig_fault_name(f->kind),
                             (long)f->value);
            if (k < 0 || (size_t)k >= sizeof lg - o) { ok = false; break; }
            o += (size_t)k;
        }
        if (!ok) break;
        n = snprintf(buf, len, "{\"part\":%u,\"parts\":%u,%s,\"log\":[%s],\"weight\":%s}",
                     (unsigned)rec->summary.part, (unsigned)rec->summary.parts, tot, lg, w);
        break;
    }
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
