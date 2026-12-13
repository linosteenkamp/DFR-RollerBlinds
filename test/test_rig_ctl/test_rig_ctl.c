#include <unity.h>
#include <string.h>
#include "../../src/rig_cmd.c"
#include "../../src/rig_record.c"
#include "../../src/tmc2209.c"
#include "../../src/skip_check.c"
#include "../../src/rig_ctl.c"
#include "fake_rig_ports.h"

void setUp(void) {}
void tearDown(void) {}

#define HARD_CAP 400000

static rig_t R;
static const rig_config_t CFG = {
    .start_us        = 500,
    .accel_steps     = 800,
    .min_interval_us = 40,
    .max_interval_us = 1000,
    .hard_cap        = HARD_CAP,
    .unit            = 1,
};

static void tick(void)
{
    rig_event_t e = { .type = RIG_EVT_TICK };
    rig_handle(&R, &e);
}

/* Start with the unit from NVS, but do not give a tick. */
static void boot_unit(uint8_t unit)
{
    fake_reset();
    rig_config_t c = CFG;
    c.unit = unit;
    rig_init(&R, &FAKE_PORTS, &c);
}

/* Start with unit 1, and give the first tick: the driver is ready. */
static void boot(void)
{
    boot_unit(1);
    tick();
    TEST_ASSERT_EQUAL(RIG_DRV_READY, R.drv);
    F.n = 0;
}

static void cmd_move(int32_t steps, uint32_t interval_us)
{
    rig_event_t e = { .type = RIG_EVT_CMD,
                      .cmd = { .type = RIG_CMD_MOVE, .steps = steps,
                               .interval_us = interval_us } };
    rig_handle(&R, &e);
}

static void cmd(rig_cmd_type_t t)
{
    rig_event_t e = { .type = RIG_EVT_CMD, .cmd = { .type = t } };
    rig_handle(&R, &e);
}

static void cmd_unit(uint8_t unit)
{
    rig_event_t e = { .type = RIG_EVT_CMD, .cmd = { .type = RIG_CMD_UNIT, .unit = unit } };
    rig_handle(&R, &e);
}

static void cmd_mode(bool spread)
{
    rig_event_t e = { .type = RIG_EVT_CMD, .cmd = { .type = RIG_CMD_MODE, .spread = spread } };
    rig_handle(&R, &e);
}

static void assert_reply(bool ok, const char *part)
{
    const frec_t *r = f_last_topic(RIG_TOPIC_REPLY);
    TEST_ASSERT_NOT_NULL(r);
    TEST_ASSERT_EQUAL(ok, r->rec.reply.ok);
    TEST_ASSERT_NOT_NULL_MESSAGE(strstr(r->rec.reply.text, part), r->rec.reply.text);
}

/* The index of the first record of w, or -1. */
static int f_first_index(fcall_t w)
{
    for (int i = 0; i < F.n; i++) if (F.rec[i].what == w) return i;
    return -1;
}

static void bad_cmd(const char *msg)
{
    rig_event_t e = { .type = RIG_EVT_BAD_CMD };
    strncpy(e.error, msg, sizeof e.error - 1);
    rig_handle(&R, &e);
}

static void done(int32_t steps, bool completed)
{
    rig_event_t e = { .type = RIG_EVT_MOTION_DONE,
                      .done = { .steps = steps, .completed = completed } };
    rig_handle(&R, &e);
}

static void assert_rejected(void)
{
    const frec_t *r = f_last_topic(RIG_TOPIC_REPLY);
    TEST_ASSERT_NOT_NULL(r);
    TEST_ASSERT_FALSE(r->rec.reply.ok);
    TEST_ASSERT_TRUE(strlen(r->rec.reply.text) > 0);
}

/* ======================= the command parser ======================= */

static rig_cmd_t P;
static char ERR[RIG_MSG_LEN];

static rig_parse_result_t parse(const char *line)
{
    memset(&P, 0xA5, sizeof P);
    memset(ERR, 0, sizeof ERR);
    return rig_cmd_parse(line, &P, ERR);
}

static void test_parse_move(void)
{
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("move 1000 150"));
    TEST_ASSERT_EQUAL(RIG_CMD_MOVE, P.type);
    TEST_ASSERT_EQUAL_INT32(1000, P.steps);
    TEST_ASSERT_EQUAL_UINT32(150, P.interval_us);
}

static void test_parse_move_negative_steps(void)
{
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("move -2400 300"));
    TEST_ASSERT_EQUAL_INT32(-2400, P.steps);
    TEST_ASSERT_EQUAL_UINT32(300, P.interval_us);
}

static void test_parse_ignores_extra_spaces_and_line_ends(void)
{
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("  move\t 24000   200 \r\n"));
    TEST_ASSERT_EQUAL_INT32(24000, P.steps);
    TEST_ASSERT_EQUAL_UINT32(200, P.interval_us);
}

static void test_parse_status_and_stop(void)
{
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("status"));
    TEST_ASSERT_EQUAL(RIG_CMD_STATUS, P.type);
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("stop\r"));
    TEST_ASSERT_EQUAL(RIG_CMD_STOP, P.type);
}

static void test_parse_empty_line(void)
{
    TEST_ASSERT_EQUAL(RIG_PARSE_EMPTY, parse(""));
    TEST_ASSERT_EQUAL(RIG_PARSE_EMPTY, parse("   \t\r\n"));
}

static void test_parse_unknown_command(void)
{
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("jump 3"));
    TEST_ASSERT_NOT_NULL(strstr(ERR, "unknown command"));
    TEST_ASSERT_NOT_NULL(strstr(ERR, "jump"));
}

static void test_parse_is_case_sensitive(void)
{
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("MOVE 1 200"));
    TEST_ASSERT_NOT_NULL(strstr(ERR, "unknown command"));
}

static void test_parse_move_wrong_argument_count(void)
{
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("move 100"));
    TEST_ASSERT_EQUAL_STRING("usage: move <steps> <interval_us>", ERR);
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("move"));
    TEST_ASSERT_EQUAL_STRING("usage: move <steps> <interval_us>", ERR);
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("move 100 150 7"));
    TEST_ASSERT_EQUAL_STRING("usage: move <steps> <interval_us>", ERR);
}

static void test_parse_move_steps_not_an_integer(void)
{
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("move abc 150"));
    TEST_ASSERT_NOT_NULL(strstr(ERR, "steps"));
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("move 12x 150"));
    TEST_ASSERT_NOT_NULL(strstr(ERR, "steps"));
}

static void test_parse_move_steps_out_of_int32(void)
{
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("move 99999999999 150"));
    TEST_ASSERT_NOT_NULL(strstr(ERR, "steps"));
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("move -99999999999 150"));
    TEST_ASSERT_NOT_NULL(strstr(ERR, "steps"));
}

static void test_parse_move_interval_not_a_positive_integer(void)
{
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("move 100 -5"));
    TEST_ASSERT_NOT_NULL(strstr(ERR, "interval_us"));
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("move 100 1.5"));
    TEST_ASSERT_NOT_NULL(strstr(ERR, "interval_us"));
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("move 100 0"));
    TEST_ASSERT_NOT_NULL(strstr(ERR, "interval_us"));
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("move 100 99999999999"));
    TEST_ASSERT_NOT_NULL(strstr(ERR, "interval_us"));
}

static void test_parse_status_and_stop_take_no_arguments(void)
{
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("status now"));
    TEST_ASSERT_EQUAL_STRING("usage: status", ERR);
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("stop 1"));
    TEST_ASSERT_EQUAL_STRING("usage: stop", ERR);
}

static void test_parse_long_line_is_safe(void)
{
    char line[300];
    memset(line, 'x', sizeof line - 1);
    line[sizeof line - 1] = '\0';
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse(line));
    TEST_ASSERT_TRUE(strlen(ERR) < RIG_MSG_LEN);
}

/* A valid command, with spaces after it to a length past the buffer,
 * must not parse as the command at the start of the line. */
static void test_parse_rejects_a_line_that_is_too_long(void)
{
    char line[200];
    memset(line, ' ', sizeof line - 1);
    line[sizeof line - 1] = '\0';
    memcpy(line, "move 100 150", 12);
    memcpy(line + sizeof line - 6, "extra", 5);
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse(line));
    TEST_ASSERT_EQUAL_STRING("the command is too long", ERR);
}

/* ======================= console line assembly ======================= */

static rig_line_t L;

/* Feed the bytes of s. Returns the number of completed lines. */
static int feed(const char *s)
{
    int done = 0;
    for (; *s; s++) if (rig_line_add(&L, *s)) done++;
    return done;
}

static void test_line_ends_at_cr_or_lf(void)
{
    rig_line_reset(&L);
    TEST_ASSERT_EQUAL_INT(1, feed("move 1 2\r"));
    TEST_ASSERT_EQUAL_STRING("move 1 2", L.buf);
    rig_line_reset(&L);
    TEST_ASSERT_EQUAL_INT(1, feed("status\n"));
    TEST_ASSERT_EQUAL_STRING("status", L.buf);
}

static void test_line_backspace_and_del_remove_the_last_byte(void)
{
    rig_line_reset(&L);
    TEST_ASSERT_EQUAL_INT(1, feed("move 24000 1\x7f" "100\n"));
    TEST_ASSERT_EQUAL_STRING("move 24000 100", L.buf);
    rig_line_reset(&L);
    TEST_ASSERT_EQUAL_INT(1, feed("mvo\b\bove 1 2\n"));
    TEST_ASSERT_EQUAL_STRING("move 1 2", L.buf);
}

static void test_line_backspace_on_an_empty_line_does_nothing(void)
{
    rig_line_reset(&L);
    TEST_ASSERT_EQUAL_INT(1, feed("\b\x7fstop\n"));
    TEST_ASSERT_EQUAL_STRING("stop", L.buf);
}

static void test_line_starts_again_after_each_end(void)
{
    rig_line_reset(&L);
    TEST_ASSERT_EQUAL_INT(1, feed("stop\n"));
    TEST_ASSERT_EQUAL_INT(1, feed("status\n"));
    TEST_ASSERT_EQUAL_STRING("status", L.buf);
}

/* A full line keeps its first bytes and drops the rest, so that the
 * parser rejects it as too long. Backspace still works. */
static void test_line_that_is_too_long_stays_too_long(void)
{
    rig_line_reset(&L);
    for (int i = 0; i < 300; i++) rig_line_add(&L, 'x');
    TEST_ASSERT_TRUE(rig_line_add(&L, '\n'));
    TEST_ASSERT_EQUAL_size_t(RIG_LINE_LEN - 1, strlen(L.buf));
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse(L.buf));
    TEST_ASSERT_EQUAL_STRING("the command is too long", ERR);
}

/* ======================= rig_ctl ======================= */

static void test_boot_is_idle_at_zero(void)
{
    boot();
    TEST_ASSERT_EQUAL(RIG_STATE_IDLE, R.state);
    cmd(RIG_CMD_STATUS);
    const frec_t *s = f_last_topic(RIG_TOPIC_STATUS);
    TEST_ASSERT_NOT_NULL(s);
    TEST_ASSERT_EQUAL(RIG_STATE_IDLE, s->rec.status.state);
    TEST_ASSERT_EQUAL_INT32(0, s->rec.status.position);
}

static void test_move_starts_motion_with_the_blind_ramp(void)
{
    boot();
    cmd_move(1000, 150);
    const frec_t *m = f_last(F_MOTION_START);
    TEST_ASSERT_NOT_NULL(m);
    TEST_ASSERT_EQUAL_INT32(0, m->from);
    TEST_ASSERT_EQUAL_INT32(1000, m->to);
    TEST_ASSERT_EQUAL_UINT32(150, m->prof.cruise_us);
    TEST_ASSERT_EQUAL_UINT32(500, m->prof.start_us);
    TEST_ASSERT_EQUAL_INT32(800, m->prof.accel_steps);
    TEST_ASSERT_EQUAL_INT32(HARD_CAP, m->hard_cap);
    TEST_ASSERT_EQUAL(RIG_STATE_MOVING, R.state);
}

static void test_move_publishes_moving_status_retained(void)
{
    boot();
    cmd_move(-500, 300);
    const frec_t *s = f_last_topic(RIG_TOPIC_STATUS);
    TEST_ASSERT_NOT_NULL(s);
    TEST_ASSERT_EQUAL(RIG_STATE_MOVING, s->rec.status.state);
    TEST_ASSERT_EQUAL_UINT8(1, s->qos);
    TEST_ASSERT_TRUE(s->retain);
    TEST_ASSERT_EQUAL_INT32(-500, f_last(F_MOTION_START)->to);
}

static void test_motion_done_publishes_move_then_idle_status(void)
{
    boot();
    cmd_move(1000, 150);
    F.n = 0;
    done(1000, true);
    TEST_ASSERT_EQUAL(RIG_STATE_IDLE, R.state);
    TEST_ASSERT_EQUAL(2, f_count(F_PUBLISH));
    const int m = f_first_index(F_PUBLISH);   /* the move record, then the status */
    TEST_ASSERT_EQUAL(1, f_count(F_ENC_DISARM));
    TEST_ASSERT_EQUAL(RIG_TOPIC_MOVE, F.rec[m].rec.topic);
    TEST_ASSERT_EQUAL_UINT8(0, F.rec[m].qos);
    TEST_ASSERT_FALSE(F.rec[m].retain);
    TEST_ASSERT_EQUAL_INT32(0, F.rec[m].rec.move.from);
    TEST_ASSERT_EQUAL_INT32(1000, F.rec[m].rec.move.target);
    TEST_ASSERT_EQUAL_INT32(1000, F.rec[m].rec.move.end);
    TEST_ASSERT_EQUAL_UINT32(150, F.rec[m].rec.move.interval_us);
    TEST_ASSERT_TRUE(F.rec[m].rec.move.completed);
    const frec_t *st = f_last_topic(RIG_TOPIC_STATUS);   /* after the move record */
    TEST_ASSERT_TRUE(st > &F.rec[m]);
    TEST_ASSERT_EQUAL(RIG_STATE_IDLE, st->rec.status.state);
    TEST_ASSERT_EQUAL_INT32(1000, st->rec.status.position);
}

static void test_next_move_starts_from_the_final_position(void)
{
    boot();
    cmd_move(1000, 150);
    done(1000, true);
    cmd_move(-300, 200);
    const frec_t *m = f_last(F_MOTION_START);
    TEST_ASSERT_EQUAL_INT32(1000, m->from);
    TEST_ASSERT_EQUAL_INT32(700, m->to);
}

static void test_move_while_moving_is_rejected(void)
{
    boot();
    cmd_move(1000, 150);
    F.n = 0;
    cmd_move(500, 150);
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_START));
    assert_rejected();
    TEST_ASSERT_EQUAL(RIG_STATE_MOVING, R.state);
}

static void test_move_interval_limits(void)
{
    boot();
    cmd_move(100, 39);
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_START));
    assert_rejected();
    cmd_move(100, 1001);
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_START));
    assert_rejected();

    cmd_move(100, 40);
    TEST_ASSERT_EQUAL(1, f_count(F_MOTION_START));
    done(100, true);
    cmd_move(100, 1000);
    TEST_ASSERT_EQUAL(2, f_count(F_MOTION_START));
}

static void test_move_of_zero_steps_is_rejected(void)
{
    boot();
    cmd_move(0, 150);
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_START));
    assert_rejected();
    TEST_ASSERT_EQUAL(RIG_STATE_IDLE, R.state);
}

static void test_move_longer_than_the_hard_cap_is_rejected(void)
{
    boot();
    cmd_move(HARD_CAP + 1, 150);
    cmd_move(-(HARD_CAP + 1), 150);
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_START));
    assert_rejected();
    cmd_move(-HARD_CAP, 150);
    TEST_ASSERT_EQUAL(1, f_count(F_MOTION_START));
}

static void test_move_start_failure_stays_idle(void)
{
    boot();
    F.start_err = 0x103;   /* ESP_ERR_INVALID_STATE */
    cmd_move(1000, 150);
    TEST_ASSERT_EQUAL(1, f_count(F_MOTION_START));
    TEST_ASSERT_EQUAL(RIG_STATE_IDLE, R.state);
    TEST_ASSERT_EQUAL(0, f_count_topic(RIG_TOPIC_STATUS));
    assert_rejected();

    F.start_err = RIG_OK;
    cmd_move(1000, 150);
    TEST_ASSERT_EQUAL(RIG_STATE_MOVING, R.state);
    TEST_ASSERT_EQUAL_INT32(0, f_last(F_MOTION_START)->from);
}

static void test_status_while_moving_shows_the_live_position(void)
{
    boot();
    cmd_move(24000, 150);
    F.steps = 6123;
    F.n = 0;
    cmd(RIG_CMD_STATUS);
    TEST_ASSERT_EQUAL(1, f_count(F_PUBLISH));
    const frec_t *s = f_last_topic(RIG_TOPIC_STATUS);
    TEST_ASSERT_EQUAL(RIG_STATE_MOVING, s->rec.status.state);
    TEST_ASSERT_EQUAL_INT32(6123, s->rec.status.position);
}

static void test_stop_while_moving_requests_one_stop(void)
{
    boot();
    cmd_move(24000, 150);
    F.n = 0;
    cmd(RIG_CMD_STOP);
    cmd(RIG_CMD_STOP);
    TEST_ASSERT_EQUAL(1, f_count(F_MOTION_STOP));
    TEST_ASSERT_TRUE(f_last_topic(RIG_TOPIC_REPLY)->rec.reply.ok);
    TEST_ASSERT_EQUAL(RIG_STATE_MOVING, R.state);   /* until MOTION_DONE */

    done(9000, false);
    TEST_ASSERT_EQUAL(RIG_STATE_IDLE, R.state);
    const frec_t *m = f_last_topic(RIG_TOPIC_MOVE);
    TEST_ASSERT_FALSE(m->rec.move.completed);
    TEST_ASSERT_EQUAL_INT32(9000, m->rec.move.end);
    TEST_ASSERT_EQUAL_INT32(24000, m->rec.move.target);

    /* The stop latch is for one move only. */
    cmd_move(-1000, 150);
    cmd(RIG_CMD_STOP);
    TEST_ASSERT_EQUAL(2, f_count(F_MOTION_STOP));
}

static void test_stop_while_idle_does_nothing(void)
{
    boot();
    cmd(RIG_CMD_STOP);
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_STOP));
    TEST_ASSERT_TRUE(f_last_topic(RIG_TOPIC_REPLY)->rec.reply.ok);
}

static void test_bad_command_publishes_the_parser_message(void)
{
    boot();
    bad_cmd("usage: move <steps> <interval_us>");
    const frec_t *r = f_last_topic(RIG_TOPIC_REPLY);
    TEST_ASSERT_NOT_NULL(r);
    TEST_ASSERT_FALSE(r->rec.reply.ok);
    TEST_ASSERT_EQUAL_STRING("usage: move <steps> <interval_us>", r->rec.reply.text);
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_START));
}

static void test_publish_failure_does_not_change_a_decision(void)
{
    boot();
    F.publish_ok = false;
    cmd_move(1000, 150);
    TEST_ASSERT_EQUAL(RIG_STATE_MOVING, R.state);
    done(1000, true);
    TEST_ASSERT_EQUAL(RIG_STATE_IDLE, R.state);
    cmd_move(-1000, 150);
    TEST_ASSERT_EQUAL(2, f_count(F_MOTION_START));
    TEST_ASSERT_EQUAL_INT32(1000, f_last(F_MOTION_START)->from);
}

static void test_motion_done_when_idle_is_ignored(void)
{
    boot();
    done(5000, true);
    TEST_ASSERT_EQUAL(0, f_count(F_PUBLISH));
    cmd_move(100, 150);
    TEST_ASSERT_EQUAL_INT32(0, f_last(F_MOTION_START)->from);
}

static void test_move_that_overflows_the_position_is_rejected(void)
{
    boot();
    R.pos = INT32_MAX - 10;
    cmd_move(100, 150);
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_START));
    assert_rejected();
}

/* ======================= the parser: the #33 commands ======================= */

static void test_parse_unit(void)
{
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("unit 1"));
    TEST_ASSERT_EQUAL(RIG_CMD_UNIT, P.type);
    TEST_ASSERT_EQUAL_UINT8(1, P.unit);
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("unit 2\r"));
    TEST_ASSERT_EQUAL_UINT8(2, P.unit);
    /* rig_ctl checks the range; the parser accepts one digit 1..9. */
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("unit 3"));
    TEST_ASSERT_EQUAL_UINT8(3, P.unit);
}

static void test_parse_unit_wrong_arguments(void)
{
    const char *bad[] = { "unit", "unit 0", "unit 12", "unit x", "unit 1 2", "unit -1" };
    for (unsigned i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        TEST_ASSERT_EQUAL_MESSAGE(RIG_PARSE_ERROR, parse(bad[i]), bad[i]);
        TEST_ASSERT_EQUAL_STRING("usage: unit <1|2>", ERR);
    }
}

static void test_parse_release_continue_mode(void)
{
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("release"));
    TEST_ASSERT_EQUAL(RIG_CMD_RELEASE, P.type);
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("continue"));
    TEST_ASSERT_EQUAL(RIG_CMD_CONTINUE, P.type);
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("mode spread"));
    TEST_ASSERT_EQUAL(RIG_CMD_MODE, P.type);
    TEST_ASSERT_TRUE(P.spread);
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("mode stealth"));
    TEST_ASSERT_FALSE(P.spread);

    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("release now"));
    TEST_ASSERT_EQUAL_STRING("usage: release", ERR);
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("continue 1"));
    TEST_ASSERT_EQUAL_STRING("usage: continue", ERR);
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("mode"));
    TEST_ASSERT_EQUAL_STRING("usage: mode <stealth|spread>", ERR);
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("mode Spread"));
    TEST_ASSERT_EQUAL_STRING("usage: mode <stealth|spread>", ERR);
}

/* ======================= rig_ctl: the driver (#33) ======================= */

static void test_first_tick_writes_the_registers_of_unit_1(void)
{
    boot_unit(1);
    TEST_ASSERT_EQUAL(RIG_DRV_DOWN, R.drv);
    TEST_ASSERT_EQUAL(0, f_count(F_DRV_WRITE));   /* nothing before the tick */
    tick();
    TEST_ASSERT_EQUAL(RIG_DRV_READY, R.drv);
    TEST_ASSERT_EQUAL_HEX32(0x141, f_last_write(TMC_REG_GCONF));
    TEST_ASSERT_EQUAL_HEX32(0x00061F10, f_last_write(TMC_REG_IHOLD_IRUN));   /* IRUN 31 */
    TEST_ASSERT_EQUAL_HEX32(20, f_last_write(TMC_REG_TPOWERDOWN));
    TEST_ASSERT_EQUAL_HEX32(0, f_last_write(TMC_REG_TPWMTHRS));
    TEST_ASSERT_EQUAL_HEX32(0x10010053, f_last_write(TMC_REG_CHOPCONF));    /* vsense 0 */
    TEST_ASSERT_EQUAL_HEX32(0, F.regs[TMC_REG_GSTAT]);                     /* cleared */
    TEST_ASSERT_NOT_NULL(f_last_event("driver_ready"));
    TEST_ASSERT_EQUAL_UINT8(1, f_last_event("driver_ready")->rec.unit);
    const frec_t *s = f_last_topic(RIG_TOPIC_STATUS);
    TEST_ASSERT_NOT_NULL(s);
    TEST_ASSERT_EQUAL(RIG_DRV_READY, s->rec.status.driver);
    TEST_ASSERT_EQUAL_STRING("17HS4401", s->rec.status.motor);
    /* The driver stays disabled until the first move. */
    TEST_ASSERT_FALSE(s->rec.status.enabled);
}

static void test_unit_2_from_nvs_writes_irun_27(void)
{
    boot_unit(2);
    tick();
    TEST_ASSERT_EQUAL(RIG_DRV_READY, R.drv);
    TEST_ASSERT_EQUAL_HEX32(0x00061B10, f_last_write(TMC_REG_IHOLD_IRUN));
}

static void test_no_unit_does_not_configure_and_rejects_a_move(void)
{
    boot_unit(0);
    tick();
    tick();
    TEST_ASSERT_EQUAL(0, f_count(F_DRV_WRITE));
    TEST_ASSERT_EQUAL(RIG_DRV_DOWN, R.drv);
    cmd_move(1000, 150);
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_START));
    assert_reply(false, "unit 1 or unit 2");
}

static void test_an_unknown_unit_from_nvs_is_no_unit(void)
{
    boot_unit(7);
    TEST_ASSERT_EQUAL_UINT8(0, R.unit);
}

static void test_no_reply_keeps_the_driver_down_until_it_replies(void)
{
    boot_unit(1);
    F.no_reply = true;          /* no VM */
    tick();
    TEST_ASSERT_EQUAL(RIG_DRV_DOWN, R.drv);
    TEST_ASSERT_NULL(f_last_event("driver_down"));   /* it was never ready */
    cmd_move(1000, 150);
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_START));
    assert_reply(false, "not ready");

    F.no_reply = false;         /* VM comes on */
    tick();
    TEST_ASSERT_EQUAL(RIG_DRV_READY, R.drv);
    cmd_move(1000, 150);
    TEST_ASSERT_EQUAL(1, f_count(F_MOTION_START));
}

static void test_a_wrong_read_back_keeps_the_driver_down(void)
{
    boot_unit(1);
    F.gconf_xor = 0x4;          /* GCONF reads back with en_spreadcycle */
    tick();
    TEST_ASSERT_EQUAL(RIG_DRV_DOWN, R.drv);
    TEST_ASSERT_NOT_NULL(strstr(R.drv_msg, "0x00"));
    cmd_move(1000, 150);
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_START));
    assert_reply(false, "reg 0x00");
}

static void test_writes_that_ifcnt_does_not_count_keep_the_driver_down(void)
{
    boot_unit(1);
    F.lose_writes = true;       /* for example, a CRC error at the driver */
    tick();
    TEST_ASSERT_EQUAL(RIG_DRV_DOWN, R.drv);
    TEST_ASSERT_NOT_NULL(strstr(R.drv_msg, "IFCNT"));
}

/* ---- the hold rules ---- */

static void test_a_move_sets_hold_and_the_driver_stays_enabled(void)
{
    boot();
    cmd_move(1000, 150);
    int h = f_first_index(F_DRV_HOLD);
    TEST_ASSERT_TRUE(h >= 0);
    TEST_ASSERT_TRUE(F.rec[h].hold);
    TEST_ASSERT_TRUE(h < f_first_index(F_MOTION_START));   /* set before the move */
    done(1000, true);
    TEST_ASSERT_TRUE(F.hold);
    TEST_ASSERT_TRUE(R.enabled);
    TEST_ASSERT_TRUE(f_last_topic(RIG_TOPIC_STATUS)->rec.status.enabled);
}

static void test_a_stopped_move_keeps_the_hold(void)
{
    boot();
    cmd_move(24000, 150);
    cmd(RIG_CMD_STOP);
    done(5000, false);
    TEST_ASSERT_TRUE(F.hold);
    TEST_ASSERT_TRUE(R.enabled);
}

static void test_release_disables_the_driver(void)
{
    boot();
    cmd_move(1000, 150);
    done(1000, true);
    F.n = 0;
    cmd(RIG_CMD_RELEASE);
    TEST_ASSERT_EQUAL(1, f_count(F_DRV_HOLD));
    TEST_ASSERT_FALSE(F.hold);
    TEST_ASSERT_FALSE(R.enabled);
    assert_reply(true, "disabled");
    TEST_ASSERT_FALSE(f_last_topic(RIG_TOPIC_STATUS)->rec.status.enabled);

    /* The next move enables the driver and sets the hold again. */
    cmd_move(-1000, 150);
    TEST_ASSERT_TRUE(F.hold);
    TEST_ASSERT_TRUE(R.enabled);
}

static void test_release_while_moving_is_rejected(void)
{
    boot();
    cmd_move(1000, 150);
    F.n = 0;
    cmd(RIG_CMD_RELEASE);
    TEST_ASSERT_EQUAL(0, f_count(F_DRV_HOLD));
    assert_reply(false, "stop first");
}

/* ---- driver faults ---- */

static void test_overtemperature_in_a_move_stops_and_disables(void)
{
    boot();
    cmd_move(24000, 150);
    F.n = 0;
    F.regs[TMC_REG_DRV_STATUS] = TMC_DRV_OT;
    tick();
    TEST_ASSERT_EQUAL(RIG_DRV_FAULT, R.drv);
    TEST_ASSERT_EQUAL(1, f_count(F_MOTION_STOP));
    TEST_ASSERT_FALSE(F.hold);
    const frec_t *e = f_last_event("driver_fault");
    TEST_ASSERT_NOT_NULL(e);
    TEST_ASSERT_EQUAL_HEX32(TMC_DRV_OT, e->rec.event.drv_status);
    TEST_ASSERT_EQUAL_UINT8(QOS_EVENT, e->qos);

    done(9000, false);
    TEST_ASSERT_FALSE(R.enabled);
    TEST_ASSERT_EQUAL(RIG_DRV_FAULT, f_last_topic(RIG_TOPIC_STATUS)->rec.status.driver);

    /* No move and no new configuration until `continue`. */
    int writes = f_count(F_DRV_WRITE);
    tick();
    TEST_ASSERT_EQUAL(writes, f_count(F_DRV_WRITE));
    cmd_move(-1000, 150);
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_START));
    assert_reply(false, "continue");
}

static void test_a_short_while_idle_disables_the_driver(void)
{
    boot();
    cmd_move(1000, 150);
    done(1000, true);
    F.n = 0;
    F.regs[TMC_REG_DRV_STATUS] = TMC_DRV_S2GB;
    tick();
    TEST_ASSERT_EQUAL(RIG_DRV_FAULT, R.drv);
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_STOP));
    TEST_ASSERT_FALSE(F.hold);
    TEST_ASSERT_FALSE(R.enabled);
    TEST_ASSERT_NOT_NULL(f_last_event("driver_fault"));
}

static void test_drv_err_in_gstat_is_a_fault(void)
{
    boot();
    F.regs[TMC_REG_GSTAT] = TMC_GSTAT_DRV_ERR;
    tick();
    TEST_ASSERT_EQUAL(RIG_DRV_FAULT, R.drv);
}

static void test_open_load_is_a_fault_only_in_slow_motion_after_two_reads(void)
{
    boot();
    F.regs[TMC_REG_DRV_STATUS] = TMC_DRV_OLA;
    tick();                                   /* idle */
    tick();
    TEST_ASSERT_EQUAL(RIG_DRV_READY, R.drv);

    cmd_move(24000, 150);                     /* fast */
    tick();
    tick();
    tick();
    TEST_ASSERT_EQUAL(RIG_DRV_READY, R.drv);
    done(24000, true);

    cmd_move(-24000, RIG_OL_MIN_INTERVAL_US); /* slow */
    tick();
    TEST_ASSERT_EQUAL(RIG_DRV_READY, R.drv);
    F.regs[TMC_REG_DRV_STATUS] = 0;           /* one read without the flag */
    tick();
    F.regs[TMC_REG_DRV_STATUS] = TMC_DRV_OLB;
    tick();
    TEST_ASSERT_EQUAL(RIG_DRV_READY, R.drv);
    tick();                                   /* the second read in sequence */
    TEST_ASSERT_EQUAL(RIG_DRV_FAULT, R.drv);
    TEST_ASSERT_EQUAL(1, f_count(F_MOTION_STOP));
}

static void test_continue_clears_a_fault(void)
{
    boot();
    F.regs[TMC_REG_DRV_STATUS] = TMC_DRV_OT;
    tick();
    TEST_ASSERT_EQUAL(RIG_DRV_FAULT, R.drv);
    F.regs[TMC_REG_DRV_STATUS] = 0;
    F.n = 0;
    cmd(RIG_CMD_CONTINUE);
    TEST_ASSERT_EQUAL(RIG_DRV_READY, R.drv);
    TEST_ASSERT_TRUE(f_count(F_DRV_WRITE) > 0);   /* written again */
    assert_reply(true, "ready");
    cmd_move(1000, 150);
    TEST_ASSERT_EQUAL(1, f_count(F_MOTION_START));
}

static void test_continue_without_a_fault_does_nothing(void)
{
    boot();
    cmd(RIG_CMD_CONTINUE);
    TEST_ASSERT_EQUAL(0, f_count(F_DRV_WRITE));
    assert_reply(true, "no fault");
}

static void test_a_driver_reset_in_a_move_stops_and_writes_again(void)
{
    boot();
    cmd_move(24000, 150);
    F.n = 0;
    /* VM went off and on: the registers have their reset values. */
    F.regs[TMC_REG_GCONF] = 0;
    F.regs[TMC_REG_GSTAT] = TMC_GSTAT_RESET;
    tick();
    TEST_ASSERT_EQUAL(1, f_count(F_MOTION_STOP));
    TEST_ASSERT_EQUAL_HEX32(0x141, F.regs[TMC_REG_GCONF]);
    TEST_ASSERT_EQUAL(RIG_DRV_READY, R.drv);
}

static void test_three_failed_reads_put_the_driver_down(void)
{
    boot();
    cmd_move(24000, 150);
    F.n = 0;
    F.no_reply = true;
    tick();
    tick();
    TEST_ASSERT_EQUAL(RIG_DRV_READY, R.drv);
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_STOP));
    tick();
    TEST_ASSERT_EQUAL(RIG_DRV_DOWN, R.drv);
    TEST_ASSERT_EQUAL(1, f_count(F_MOTION_STOP));
    TEST_ASSERT_NOT_NULL(f_last_event("driver_down"));
}

static void test_a_good_read_resets_the_count_of_failed_reads(void)
{
    boot();
    F.no_reply = true;
    tick();
    tick();
    F.no_reply = false;
    tick();
    F.no_reply = true;
    tick();
    tick();
    TEST_ASSERT_EQUAL(RIG_DRV_READY, R.drv);
}

/* ---- the unit change ---- */

static void test_unit_change_saves_writes_irun_and_requires_home(void)
{
    boot();
    R.home_required = false;     /* as after a home step (ticket #35) */
    F.n = 0;
    cmd_unit(2);
    const frec_t *sv = f_last(F_SAVE_UNIT);
    TEST_ASSERT_NOT_NULL(sv);
    TEST_ASSERT_EQUAL_UINT8(2, sv->unit);
    TEST_ASSERT_EQUAL_HEX32(0x00061B10, f_last_write(TMC_REG_IHOLD_IRUN));
    TEST_ASSERT_EQUAL(RIG_DRV_READY, R.drv);
    TEST_ASSERT_TRUE(R.home_required);
    assert_reply(true, "unassigned");
    const frec_t *s = f_last_topic(RIG_TOPIC_STATUS);
    TEST_ASSERT_EQUAL_UINT8(2, s->rec.unit);
    TEST_ASSERT_EQUAL_STRING("unassigned", s->rec.status.motor);
    TEST_ASSERT_TRUE(s->rec.status.home_required);
}

static void test_unit_change_while_moving_is_rejected(void)
{
    boot();
    cmd_move(1000, 150);
    F.n = 0;
    cmd_unit(2);
    TEST_ASSERT_EQUAL(0, f_count(F_SAVE_UNIT));
    TEST_ASSERT_EQUAL_UINT8(1, R.unit);
    assert_reply(false, "stop first");
}

static void test_unit_out_of_range_is_rejected(void)
{
    boot();
    cmd_unit(3);
    TEST_ASSERT_EQUAL(0, f_count(F_SAVE_UNIT));
    TEST_ASSERT_EQUAL_UINT8(1, R.unit);
    assert_reply(false, "1 or 2");
}

static void test_unit_save_failure_keeps_the_unit(void)
{
    boot();
    F.save_err = 0x1105;         /* an NVS error */
    cmd_unit(2);
    TEST_ASSERT_EQUAL_UINT8(1, R.unit);
    TEST_ASSERT_EQUAL(0, f_count(F_DRV_WRITE));
    assert_reply(false, "NVS");
}

static void test_first_unit_on_a_new_board_configures_the_driver(void)
{
    boot_unit(0);
    cmd_unit(1);
    TEST_ASSERT_EQUAL(RIG_DRV_READY, R.drv);
    TEST_ASSERT_EQUAL_HEX32(0x00061F10, f_last_write(TMC_REG_IHOLD_IRUN));
}

static void test_unit_change_during_a_fault_keeps_the_fault(void)
{
    boot();
    F.regs[TMC_REG_DRV_STATUS] = TMC_DRV_OT;
    tick();
    F.n = 0;
    cmd_unit(2);
    TEST_ASSERT_EQUAL_UINT8(2, R.unit);
    TEST_ASSERT_EQUAL(RIG_DRV_FAULT, R.drv);
    TEST_ASSERT_EQUAL(0, f_count(F_DRV_WRITE));
}

/* ---- mode and status ---- */

static void test_mode_spread_writes_gconf(void)
{
    boot();
    cmd_mode(true);
    TEST_ASSERT_EQUAL_HEX32(0x145, F.regs[TMC_REG_GCONF]);
    TEST_ASSERT_EQUAL(RIG_DRV_READY, R.drv);
    assert_reply(true, "SpreadCycle");
    TEST_ASSERT_TRUE(f_last_topic(RIG_TOPIC_STATUS)->rec.status.spread);
    cmd_mode(false);
    TEST_ASSERT_EQUAL_HEX32(0x141, F.regs[TMC_REG_GCONF]);
}

static void test_mode_while_moving_is_rejected(void)
{
    boot();
    cmd_move(1000, 150);
    F.n = 0;
    cmd_mode(true);
    TEST_ASSERT_EQUAL(0, f_count(F_DRV_WRITE));
    assert_reply(false, "stop first");
}

static void test_status_shows_drv_status_and_sg_result(void)
{
    boot();
    F.regs[TMC_REG_DRV_STATUS] = 0x80000000u;   /* stst */
    F.regs[TMC_REG_SG_RESULT]  = 123;
    cmd(RIG_CMD_STATUS);
    const frec_t *s = f_last_topic(RIG_TOPIC_STATUS);
    TEST_ASSERT_EQUAL_HEX32(0x80000000u, s->rec.status.drv_status);
    TEST_ASSERT_EQUAL_UINT32(123, s->rec.status.sg_result);
    TEST_ASSERT_EQUAL_UINT8(1, s->rec.unit);
}

static void test_boot_requires_a_home_step(void)
{
    boot();
    TEST_ASSERT_TRUE(R.home_required);
}

static void test_a_move_record_has_the_unit(void)
{
    boot_unit(2);
    tick();
    cmd_move(1000, 150);
    done(1000, true);
    TEST_ASSERT_EQUAL_UINT8(2, f_last_topic(RIG_TOPIC_MOVE)->rec.unit);
}

/* ======================= rig_record ======================= */

static char J[1024];

static void test_record_topics(void)
{
    rig_record_t r = { .unit = 2 };
    r.topic = RIG_TOPIC_MOVE;
    TEST_ASSERT_EQUAL_INT(10, rig_record_topic(&r, J, sizeof J));
    TEST_ASSERT_EQUAL_STRING("rig/2/move", J);
    r.topic = RIG_TOPIC_EVENT;
    rig_record_topic(&r, J, sizeof J);
    TEST_ASSERT_EQUAL_STRING("rig/2/event", J);
    r.topic = RIG_TOPIC_STATUS;
    rig_record_topic(&r, J, sizeof J);
    TEST_ASSERT_EQUAL_STRING("rig/status", J);
    r.topic = RIG_TOPIC_REPLY;
    rig_record_topic(&r, J, sizeof J);
    TEST_ASSERT_EQUAL_STRING("rig/reply", J);
    char small[5];
    r.topic = RIG_TOPIC_MOVE;
    TEST_ASSERT_EQUAL_INT(-1, rig_record_topic(&r, small, sizeof small));
    TEST_ASSERT_EQUAL_CHAR('\0', small[0]);
}

static void test_record_event_json(void)
{
    rig_record_t r = { .topic = RIG_TOPIC_EVENT, .unit = 1, .weight_g = 754,
                       .event = { .name = "driver_fault", .drv_status = 0x2,
                                  .text = "overtemperature (ot)" } };
    TEST_ASSERT_TRUE(rig_record_json(&r, J, sizeof J) > 0);
    TEST_ASSERT_EQUAL_STRING(
        "{\"event\":\"driver_fault\",\"drv_status\":\"0x00000002\","
        "\"text\":\"overtemperature (ot)\",\"weight\":0.75}", J);
}

static void test_record_move_json(void)
{
    rig_record_t r = { .topic = RIG_TOPIC_MOVE,
                       .move = { .from = 0, .target = -1000, .end = -998,
                                 .interval_us = 150, .completed = false } };
    TEST_ASSERT_TRUE(rig_record_json(&r, J, sizeof J) > 0);
    TEST_ASSERT_EQUAL_STRING(
        "{\"from\":0,\"target\":-1000,\"end\":-998,\"interval_us\":150,\"completed\":false,"
        "\"temp_c\":null,\"weight\":0.00}", J);
    r.move.temp_valid = true;
    r.move.temp_c10 = -5;
    TEST_ASSERT_TRUE(rig_record_json(&r, J, sizeof J) > 0);
    TEST_ASSERT_NOT_NULL(strstr(J, "\"temp_c\":-0.5,"));
}

static void test_record_status_json(void)
{
    rig_record_t r = { .topic = RIG_TOPIC_STATUS, .unit = 1,
                       .status = { .state = RIG_STATE_MOVING, .position = 6123,
                                   .motor = "17HS4401", .driver = RIG_DRV_READY,
                                   .enabled = true, .spread = false,
                                   .home_required = true,
                                   .drv_status = 0x80000000u, .sg_result = 42,
                                   .temp_valid = true, .temp_c10 = 234,
                                   .paused = true, .angle = 3071,
                                   .magnet = RIG_MAG_OK, .tolerance = 64,
                                   .baseline_required = true, .procedure = "baseline",
                                   .totals = { .starts = 12, .reversals = 5, .cycles = 0,
                                               .faults = 2, .run_s = 5400,
                                               .steps = 60000 } } };
    r.weight_g = 4000;
    TEST_ASSERT_TRUE(rig_record_json(&r, J, sizeof J) > 0);
    TEST_ASSERT_EQUAL_STRING(
        "{\"state\":\"moving\",\"position\":6123,\"unit\":1,\"motor\":\"17HS4401\","
        "\"driver\":\"ready\",\"enabled\":true,\"mode\":\"stealth\","
        "\"home_required\":true,\"drv_status\":\"0x80000000\",\"sg_result\":42,"
        "\"limit\":\"closed\",\"limit_fault\":false,\"homing\":false,"
        "\"temp_c\":23.4,\"paused\":true,\"angle\":3071,\"magnet\":\"ok\","
        "\"tolerance\":64,\"weight\":4.00,\"baseline_required\":true,"
        "\"procedure\":\"baseline\",\"starts\":12,\"reversals\":5,\"cycles\":0,"
        "\"revs\":2.5,\"run_h\":1.50,\"faults\":2}", J);
}

static void test_record_reply_json_escapes_the_text(void)
{
    rig_record_t r = { .topic = RIG_TOPIC_REPLY, .reply = { .ok = false } };
    strcpy(r.reply.text, "unknown command 'a\"b\\c'");
    TEST_ASSERT_TRUE(rig_record_json(&r, J, sizeof J) > 0);
    TEST_ASSERT_EQUAL_STRING(
        "{\"ok\":false,\"text\":\"unknown command 'a\\\"b\\\\c'\"}", J);
}

static void test_record_json_buffer_too_small(void)
{
    rig_record_t r = { .topic = RIG_TOPIC_STATUS,
                       .status = { .state = RIG_STATE_IDLE, .position = 0 } };
    char small[10];
    TEST_ASSERT_EQUAL_INT(-1, rig_record_json(&r, small, sizeof small));
    TEST_ASSERT_EQUAL_CHAR('\0', small[0]);
}

/* ===================== the limit switch and home ===================== */

static void limit(bool open)
{
    rig_event_t e = { .type = RIG_EVT_LIMIT, .limit = { .open = open } };
    rig_handle(&R, &e);
}

static void test_parse_home(void)
{
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("home"));
    TEST_ASSERT_EQUAL(RIG_CMD_HOME, P.type);
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("home 3"));
    TEST_ASSERT_EQUAL_STRING("usage: home", ERR);
}

static void test_limit_open_in_a_move_halts_and_holds(void)
{
    boot();
    cmd_move(24000, 300);
    F.n = 0;
    limit(true);
    TEST_ASSERT_EQUAL(1, f_count(F_MOTION_HALT));
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_STOP));
    TEST_ASSERT_EQUAL(0, f_count(F_DRV_HOLD));        /* the driver holds */
    TEST_ASSERT_NOT_NULL(f_last_event("limit_fault"));
    TEST_ASSERT_TRUE(R.limit_fault);
    const frec_t *s = f_last_topic(RIG_TOPIC_STATUS);
    TEST_ASSERT_TRUE(s->rec.status.limit_open);
    TEST_ASSERT_TRUE(s->rec.status.limit_fault);
    done(3000, false);
    TEST_ASSERT_EQUAL(RIG_STATE_IDLE, R.state);
    TEST_ASSERT_TRUE(R.enabled);
}

static void test_limit_open_at_idle_is_a_fault(void)
{
    boot();
    limit(true);                                      /* a broken wire */
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_HALT));
    TEST_ASSERT_NOT_NULL(f_last_event("limit_fault"));
    TEST_ASSERT_TRUE(R.limit_fault);
}

static void test_limit_closed_at_boot_is_not_a_fault(void)
{
    boot();
    limit(false);
    TEST_ASSERT_NULL(f_last_event("limit_fault"));
    TEST_ASSERT_FALSE(R.limit_fault);
}

static void test_limit_open_permits_only_a_move_down(void)
{
    boot();
    limit(true);
    F.n = 0;
    cmd_move(100, 300);
    assert_reply(false, "only a move down");
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_START));
    cmd_move(-100, 300);
    TEST_ASSERT_EQUAL(1, f_count(F_MOTION_START));
}

static void test_continue_clears_the_limit_fault_only_when_closed(void)
{
    boot();
    limit(true);
    cmd(RIG_CMD_CONTINUE);
    assert_reply(false, "still open");
    TEST_ASSERT_TRUE(R.limit_fault);
    limit(false);
    cmd_move(100, 300);
    assert_reply(false, "limit fault");               /* latched until continue */
    cmd(RIG_CMD_CONTINUE);
    assert_reply(true, "limit fault is clear");
    TEST_ASSERT_FALSE(R.limit_fault);
    F.n = 0;
    cmd_move(100, 300);
    TEST_ASSERT_EQUAL(1, f_count(F_MOTION_START));
}

static void test_home_lifts_backs_off_and_sets_zero(void)
{
    boot();
    limit(false);
    R.pos = 5000;
    F.n = 0;
    cmd(RIG_CMD_HOME);
    assert_reply(true, "lifting");
    const frec_t *m = f_last(F_MOTION_START);
    TEST_ASSERT_EQUAL_INT32(5000, m->from);
    TEST_ASSERT_EQUAL_INT32(5000 + RIG_UP * HARD_CAP, m->to);
    TEST_ASSERT_EQUAL_UINT32(RIG_HOME_LIFT_US, m->prof.cruise_us);
    TEST_ASSERT_TRUE(f_last_topic(RIG_TOPIC_STATUS)->rec.status.homing);

    limit(true);                                      /* the switch opens */
    TEST_ASSERT_EQUAL(1, f_count(F_MOTION_HALT));
    TEST_ASSERT_NULL(f_last_event("limit_fault"));
    TEST_ASSERT_FALSE(R.limit_fault);

    done(9000, false);                                /* BACKOFF starts */
    m = f_last(F_MOTION_START);
    TEST_ASSERT_EQUAL_INT32(9000, m->from);
    TEST_ASSERT_EQUAL_INT32(9000 - RIG_UP * RIG_HOME_BACKOFF_MAX, m->to);
    TEST_ASSERT_EQUAL_UINT32(RIG_HOME_SLOW_US, m->prof.cruise_us);

    F.steps = 8800;
    limit(false);                                     /* the switch closes */
    TEST_ASSERT_EQUAL(2, f_count(F_MOTION_HALT));

    done(8799, false);                                /* MARGIN starts */
    TEST_ASSERT_EQUAL_INT32(-1, R.pos);
    m = f_last(F_MOTION_START);
    TEST_ASSERT_EQUAL_INT32(-1, m->from);
    TEST_ASSERT_EQUAL_INT32(-1 - RIG_UP * RIG_HOME_MARGIN_STEPS, m->to);

    done(-1 - RIG_UP * RIG_HOME_MARGIN_STEPS, true);
    TEST_ASSERT_NOT_NULL(f_last_event("home_done"));
    TEST_ASSERT_FALSE(R.home_required);
    TEST_ASSERT_EQUAL(RIG_HOME_NONE, R.home);
    TEST_ASSERT_EQUAL(RIG_STATE_IDLE, R.state);
    TEST_ASSERT_FALSE(f_last_topic(RIG_TOPIC_STATUS)->rec.status.homing);
}

static void test_home_at_the_switch_starts_with_the_move_down(void)
{
    boot();
    limit(true);                                      /* after a limit fault */
    F.n = 0;
    cmd(RIG_CMD_HOME);
    assert_reply(true, "lowering");
    TEST_ASSERT_EQUAL_INT32(-RIG_UP * RIG_HOME_BACKOFF_MAX, f_last(F_MOTION_START)->to);
    F.steps = -300;
    limit(false);
    done(-301, false);
    TEST_ASSERT_EQUAL_INT32(-1, R.pos);
    done(-1 - RIG_UP * RIG_HOME_MARGIN_STEPS, true);
    TEST_ASSERT_NOT_NULL(f_last_event("home_done"));
    TEST_ASSERT_FALSE(R.limit_fault);                 /* the home step clears it */
    TEST_ASSERT_FALSE(R.home_required);
}

static void test_home_fails_when_the_switch_does_not_open(void)
{
    boot();
    limit(false);
    cmd(RIG_CMD_HOME);
    done(HARD_CAP, true);                             /* the full lift, no switch */
    TEST_ASSERT_NOT_NULL(f_last_event("home_failed"));
    TEST_ASSERT_TRUE(R.home_required);
    TEST_ASSERT_EQUAL(RIG_HOME_NONE, R.home);
    TEST_ASSERT_EQUAL(RIG_STATE_IDLE, R.state);
}

static void test_home_fails_when_the_switch_does_not_close(void)
{
    boot();
    limit(true);
    cmd(RIG_CMD_HOME);
    done(-RIG_UP * RIG_HOME_BACKOFF_MAX, true);
    const frec_t *e = f_last_event("home_failed");
    TEST_ASSERT_NOT_NULL(e);
    TEST_ASSERT_NOT_NULL(strstr(e->rec.event.text, "did not close"));
    TEST_ASSERT_TRUE(R.home_required);
}

static void test_stop_ends_the_home_step(void)
{
    boot();
    limit(false);
    cmd(RIG_CMD_HOME);
    cmd(RIG_CMD_STOP);
    assert_reply(true, "home step stops");
    F.n = 0;
    done(2000, false);
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_START));    /* no next phase */
    TEST_ASSERT_NOT_NULL(f_last_event("home_failed"));
    TEST_ASSERT_TRUE(R.home_required);
}

static void test_limit_open_in_the_margin_is_a_fault(void)
{
    boot();
    limit(true);
    cmd(RIG_CMD_HOME);
    F.steps = -300;
    limit(false);
    done(-301, false);                                /* MARGIN */
    F.n = 0;
    limit(true);
    TEST_ASSERT_EQUAL(1, f_count(F_MOTION_HALT));
    TEST_ASSERT_NOT_NULL(f_last_event("limit_fault"));
    done(-200, false);
    TEST_ASSERT_NOT_NULL(f_last_event("home_failed"));
    TEST_ASSERT_TRUE(R.home_required);
}

static void test_home_needs_a_ready_driver_and_idle(void)
{
    boot_unit(1);                                     /* no tick: driver down */
    cmd(RIG_CMD_HOME);
    assert_reply(false, "not ready");
    boot();
    cmd_move(1000, 300);
    cmd(RIG_CMD_HOME);
    assert_reply(false, "busy");
}

static void test_a_driver_fault_ends_the_home_step(void)
{
    boot();
    limit(false);
    cmd(RIG_CMD_HOME);
    F.regs[TMC_REG_DRV_STATUS] = TMC_DRV_OT;
    tick();
    TEST_ASSERT_EQUAL(RIG_DRV_FAULT, R.drv);
    done(1500, false);
    TEST_ASSERT_NOT_NULL(f_last_event("home_failed"));
    TEST_ASSERT_EQUAL(RIG_HOME_NONE, R.home);
}

/* ================== the temperature and otpw pause ================== */

static void temp(int16_t c10)
{
    rig_event_t e = { .type = RIG_EVT_TEMP, .temp = { .valid = true, .c10 = c10 } };
    rig_handle(&R, &e);
}

static void temp_fail(void)
{
    rig_event_t e = { .type = RIG_EVT_TEMP, .temp = { .valid = false } };
    rig_handle(&R, &e);
}

static void cmd_temp(int32_t pause_c, int32_t resume_c)
{
    rig_event_t e = { .type = RIG_EVT_CMD,
                      .cmd = { .type = RIG_CMD_TEMP, .pause_c = pause_c, .resume_c = resume_c } };
    rig_handle(&R, &e);
}

static void test_parse_temp(void)
{
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("temp 30 28"));
    TEST_ASSERT_EQUAL(RIG_CMD_TEMP, P.type);
    TEST_ASSERT_EQUAL_INT32(30, P.pause_c);
    TEST_ASSERT_EQUAL_INT32(28, P.resume_c);
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("temp 30"));
    TEST_ASSERT_EQUAL_STRING("usage: temp <pause_c> <resume_c>", ERR);
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("temp a 28"));
}

static void test_status_shows_the_temperature(void)
{
    boot();
    temp(234);
    cmd(RIG_CMD_STATUS);
    const frec_t *s = f_last_topic(RIG_TOPIC_STATUS);
    TEST_ASSERT_TRUE(s->rec.status.temp_valid);
    TEST_ASSERT_EQUAL_INT16(234, s->rec.status.temp_c10);
    TEST_ASSERT_FALSE(s->rec.status.paused);
}

static void test_hot_pauses_at_65_and_continues_below_55(void)
{
    boot();
    temp(649);
    TEST_ASSERT_FALSE(R.paused);
    temp(650);
    TEST_ASSERT_TRUE(R.paused);
    TEST_ASSERT_NOT_NULL(f_last_event("pause"));
    cmd_move(100, 300);
    assert_reply(false, "paused");
    cmd(RIG_CMD_HOME);
    assert_reply(false, "paused");
    temp(600);                                        /* between: still paused */
    TEST_ASSERT_TRUE(R.paused);
    F.n = 0;
    temp(549);
    TEST_ASSERT_FALSE(R.paused);
    TEST_ASSERT_NOT_NULL(f_last_event("resume"));
    cmd_move(100, 300);
    TEST_ASSERT_EQUAL(1, f_count(F_MOTION_START));
}

static void test_a_pause_lets_the_current_move_finish(void)
{
    boot();
    temp(300);
    cmd_move(24000, 300);
    F.n = 0;
    temp(700);
    TEST_ASSERT_TRUE(R.paused);
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_STOP));
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_HALT));
    TEST_ASSERT_EQUAL(RIG_STATE_MOVING, R.state);
    done(24000, true);
    TEST_ASSERT_TRUE(f_last_topic(RIG_TOPIC_MOVE)->rec.move.completed);
    TEST_ASSERT_EQUAL_INT16(700, f_last_topic(RIG_TOPIC_MOVE)->rec.move.temp_c10);
    TEST_ASSERT_TRUE(R.enabled);                      /* it holds at IHOLD */
    cmd_move(100, 300);
    assert_reply(false, "paused");
}

static void test_otpw_pauses_and_continues(void)
{
    boot();
    temp(300);
    F.regs[TMC_REG_DRV_STATUS] = TMC_DRV_OTPW;
    tick();
    TEST_ASSERT_TRUE(R.paused);
    const frec_t *e = f_last_event("pause");
    TEST_ASSERT_NOT_NULL(e);
    TEST_ASSERT_NOT_NULL(strstr(e->rec.event.text, "otpw"));
    TEST_ASSERT_EQUAL(RIG_DRV_READY, R.drv);          /* not a fault */
    F.regs[TMC_REG_DRV_STATUS] = 0;
    temp(300);
    tick();
    TEST_ASSERT_FALSE(R.paused);
    TEST_ASSERT_NOT_NULL(f_last_event("resume"));
}

static void test_no_temperature_for_10_s_pauses(void)
{
    boot();
    temp(300);
    for (int i = 0; i < RIG_TEMP_TIMEOUT_S - 1; i++) { temp_fail(); tick(); }
    TEST_ASSERT_FALSE(R.paused);
    tick();
    TEST_ASSERT_TRUE(R.paused);
    TEST_ASSERT_NOT_NULL(strstr(f_last_event("pause")->rec.event.text, "no temperature"));
    TEST_ASSERT_FALSE(f_last_topic(RIG_TOPIC_STATUS)->rec.status.temp_valid);
    temp(310);
    TEST_ASSERT_FALSE(R.paused);
}

static void test_85_c_at_power_on_is_not_a_reading(void)
{
    boot();
    temp(850);
    TEST_ASSERT_FALSE(R.temp_valid);
    TEST_ASSERT_FALSE(R.paused);
}

static void test_temp_command_sets_the_limits(void)
{
    boot();
    temp(295);
    cmd_temp(30, 28);
    assert_reply(true, "pause at 30");
    TEST_ASSERT_FALSE(R.paused);
    temp(300);
    TEST_ASSERT_TRUE(R.paused);
    temp(285);
    TEST_ASSERT_TRUE(R.paused);
    temp(279);
    TEST_ASSERT_FALSE(R.paused);
    cmd_temp(30, 30);
    assert_reply(false, "resume_c < pause_c");
    cmd_temp(120, 50);
    assert_rejected();
}

static void test_temp_command_applies_at_once(void)
{
    boot();
    temp(400);
    cmd_temp(35, 30);                                 /* 40 C is above the new limit */
    TEST_ASSERT_TRUE(R.paused);
}

/* ===================== the lost-step check (#34) ===================== */

static void loss(int32_t diff, int32_t steps)
{
    rig_event_t e = { .type = RIG_EVT_LOSS, .loss = { .diff = diff, .steps = steps, .raw = 77 } };
    rig_handle(&R, &e);
}

static void cmd_tolerance(int32_t tol)
{
    rig_event_t e = { .type = RIG_EVT_CMD, .cmd = { .type = RIG_CMD_TOLERANCE, .steps = tol } };
    rig_handle(&R, &e);
}

/* Boot with a run state in NVS, then give the first tick. */
static void boot_with_run(bool moving, bool homed, int32_t pos, uint16_t raw)
{
    fake_reset();
    rig_config_t c = CFG;
    c.run_valid = true;
    c.run = (rig_run_t){ .moving = moving, .homed = homed, .pos = pos, .raw = raw };
    rig_init(&R, &FAKE_PORTS, &c);
}

static void test_parse_tolerance(void)
{
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("tolerance 40"));
    TEST_ASSERT_EQUAL(RIG_CMD_TOLERANCE, P.type);
    TEST_ASSERT_EQUAL_INT32(40, P.steps);
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("tolerance"));
    TEST_ASSERT_EQUAL_STRING("usage: tolerance <microsteps>", ERR);
}

static void test_a_move_arms_the_check_and_the_end_disarms_it(void)
{
    boot();
    cmd_move(24000, 300);
    TEST_ASSERT_EQUAL(1, f_count(F_ENC_ARM));
    TEST_ASSERT_EQUAL_INT32(RIG_TOL_DEFAULT, f_last(F_ENC_ARM)->tol);
    done(24000, true);
    TEST_ASSERT_EQUAL(1, f_count(F_ENC_DISARM));
}

static void test_a_loss_halts_holds_and_records(void)
{
    boot();
    R.home_required = false;
    cmd_move(24000, 150);
    F.n = 0;
    loss(-133, 9000);
    TEST_ASSERT_EQUAL(1, f_count(F_MOTION_HALT));
    TEST_ASSERT_EQUAL(0, f_count(F_DRV_HOLD));        /* the driver holds */
    const frec_t *l = f_last_topic(RIG_TOPIC_LOSS);
    TEST_ASSERT_NOT_NULL(l);
    TEST_ASSERT_EQUAL_UINT8(1, l->qos);
    TEST_ASSERT_EQUAL_INT32(-133, l->rec.loss.loss);
    TEST_ASSERT_EQUAL_INT32(9000, l->rec.loss.position);
    TEST_ASSERT_EQUAL_INT32(24000, l->rec.loss.target);
    TEST_ASSERT_EQUAL_UINT32(150, l->rec.loss.interval_us);
    TEST_ASSERT_EQUAL_UINT16(77, l->rec.loss.angle);
    TEST_ASSERT_TRUE(R.home_required);
    loss(-400, 9001);                                 /* one record for each move */
    TEST_ASSERT_EQUAL(1, f_count_topic(RIG_TOPIC_LOSS));
    done(9010, false);
    TEST_ASSERT_TRUE(R.enabled);
}

static void test_a_loss_at_idle_is_ignored(void)
{
    boot();
    loss(-400, 0);
    TEST_ASSERT_EQUAL(0, f_count_topic(RIG_TOPIC_LOSS));
    TEST_ASSERT_EQUAL(0, f_count(F_MOTION_HALT));
}

static void test_a_loss_ends_the_home_step(void)
{
    boot();
    limit(false);
    cmd(RIG_CMD_HOME);
    loss(-400, 5000);
    done(5001, false);
    TEST_ASSERT_NOT_NULL(f_last_event("home_failed"));
    TEST_ASSERT_TRUE(R.home_required);
}

static void test_tolerance_command_saves_and_arms_the_next_move(void)
{
    boot();
    cmd_tolerance(40);
    assert_reply(true, "40 microsteps");
    TEST_ASSERT_EQUAL_UINT8(1, f_last(F_SAVE_TOL)->unit);
    TEST_ASSERT_EQUAL_INT32(40, f_last(F_SAVE_TOL)->tol);
    TEST_ASSERT_EQUAL_INT32(40, f_last_topic(RIG_TOPIC_STATUS)->rec.status.tolerance);
    cmd_move(100, 300);
    TEST_ASSERT_EQUAL_INT32(40, f_last(F_ENC_ARM)->tol);
}

static void test_tolerance_command_rejects_bad_values(void)
{
    boot();
    cmd_tolerance(RIG_TOL_MIN - 1);
    assert_rejected();
    cmd_tolerance(RIG_TOL_MAX + 1);
    assert_rejected();
    F.save_err = 0x1105;
    cmd_tolerance(50);
    assert_reply(false, "NVS");
    TEST_ASSERT_EQUAL_INT32(RIG_TOL_DEFAULT, R.tol[0]);
    boot_unit(0);
    cmd_tolerance(50);
    assert_reply(false, "no unit");
}

static void test_each_unit_has_its_tolerance(void)
{
    fake_reset();
    rig_config_t c = CFG;
    c.tolerance[0] = 30;
    c.tolerance[1] = 90;
    rig_init(&R, &FAKE_PORTS, &c);
    tick();
    cmd_move(100, 300);
    TEST_ASSERT_EQUAL_INT32(30, f_last(F_ENC_ARM)->tol);
    done(100, true);
    cmd_unit(2);
    tick();
    cmd_move(100, 300);
    TEST_ASSERT_EQUAL_INT32(90, f_last(F_ENC_ARM)->tol);
}

static void test_the_run_state_is_saved_at_the_start_and_the_end(void)
{
    boot();
    R.home_required = false;
    F.enc_raw = 2345;
    cmd_move(24000, 300);
    const frec_t *s = f_last(F_SAVE_RUN);
    TEST_ASSERT_TRUE(s->run.moving);
    done(24000, true);
    s = f_last(F_SAVE_RUN);
    TEST_ASSERT_FALSE(s->run.moving);
    TEST_ASSERT_TRUE(s->run.homed);
    TEST_ASSERT_EQUAL_INT32(24000, s->run.pos);
    TEST_ASSERT_EQUAL_UINT16(2345, s->run.raw);
}

static void test_an_end_with_no_magnet_saves_an_unknown_position(void)
{
    boot();
    R.home_required = false;
    cmd_move(100, 300);
    F.enc_mag = RIG_MAG_WEAK;
    done(100, true);
    TEST_ASSERT_FALSE(f_last(F_SAVE_RUN)->run.homed);
}

static void test_boot_restores_the_position_when_the_angle_agrees(void)
{
    boot_with_run(false, true, -52000, 1000);
    F.enc_raw = 1002;                                  /* 2 counts: noise */
    tick();
    TEST_ASSERT_NOT_NULL(f_last_event("run_restored"));
    TEST_ASSERT_FALSE(R.home_required);
    TEST_ASSERT_EQUAL_INT32(-52000, R.pos);
}

static void test_boot_finds_a_turn_while_off(void)
{
    boot_with_run(false, true, -52000, 1000);
    F.enc_raw = 1100;                                  /* 100 counts = 586 microsteps */
    tick();
    const frec_t *e = f_last_event("interrupted_run");
    TEST_ASSERT_NOT_NULL(e);
    TEST_ASSERT_NOT_NULL(strstr(e->rec.event.text, "turned"));
    TEST_ASSERT_TRUE(R.home_required);
    TEST_ASSERT_EQUAL_INT32(0, R.pos);
}

static void test_boot_finds_a_move_that_did_not_end(void)
{
    boot_with_run(true, true, 0, 1000);
    tick();
    TEST_ASSERT_NOT_NULL(f_last_event("interrupted_run"));
    TEST_ASSERT_TRUE(R.home_required);
}

static void test_boot_waits_for_the_first_angle(void)
{
    boot_with_run(false, true, 500, 1000);
    F.enc_ok = false;
    tick();
    TEST_ASSERT_NULL(f_last_event("run_restored"));
    TEST_ASSERT_TRUE(R.home_required);
    F.enc_ok = true;
    tick();
    TEST_ASSERT_NOT_NULL(f_last_event("run_restored"));
}

static void test_boot_with_no_home_needs_a_home_step(void)
{
    boot_with_run(false, false, 500, 1000);
    tick();
    TEST_ASSERT_NULL(f_last_event("run_restored"));
    TEST_ASSERT_NULL(f_last_event("interrupted_run"));
    TEST_ASSERT_TRUE(R.home_required);
}

static void test_a_unit_change_saves_an_unknown_position(void)
{
    boot();
    R.home_required = false;
    cmd_unit(2);
    TEST_ASSERT_FALSE(f_last(F_SAVE_RUN)->run.homed);
}

static void test_status_shows_the_angle_and_the_magnet(void)
{
    boot();
    F.enc_raw = 3071;
    F.enc_mag = RIG_MAG_STRONG;
    cmd(RIG_CMD_STATUS);
    const frec_t *s = f_last_topic(RIG_TOPIC_STATUS);
    TEST_ASSERT_EQUAL_INT16(3071, s->rec.status.angle);
    TEST_ASSERT_EQUAL(RIG_MAG_STRONG, s->rec.status.magnet);
    F.enc_ok = false;
    cmd(RIG_CMD_STATUS);
    TEST_ASSERT_EQUAL_INT16(-1, f_last_topic(RIG_TOPIC_STATUS)->rec.status.angle);
}

static void test_record_loss_json(void)
{
    rig_record_t r = { .topic = RIG_TOPIC_LOSS, .unit = 1,
                       .loss = { .position = 9000, .from = 0, .target = 24000,
                                 .interval_us = 150, .loss = -133, .angle = 77,
                                 .tolerance = 64 } };
    TEST_ASSERT_TRUE(rig_record_topic(&r, J, sizeof J) > 0);
    TEST_ASSERT_EQUAL_STRING("rig/1/loss", J);
    TEST_ASSERT_TRUE(rig_record_json(&r, J, sizeof J) > 0);
    TEST_ASSERT_EQUAL_STRING("{\"position\":9000,\"from\":0,\"target\":24000,\"interval_us\":150,"
                             "\"loss\":-133,\"angle\":77,\"tolerance\":64,\"weight\":0.00}", J);
}

/* ======================= #38: weight, summary, baseline, backlash ======================= */

static void cmd_num(rig_cmd_type_t t, int32_t v)
{
    rig_event_t e = { .type = RIG_EVT_CMD, .cmd = { .type = t, .steps = v } };
    rig_handle(&R, &e);
}

/* Boot, unit 1, driver ready, and homed at position -2400. */
static void boot_homed(void)
{
    boot();
    R.home_required = false;     /* as after a home step (ticket #35) */
    R.pos = -2400;
    F.n = 0;
}

/* End the current move at its target, with this peak from the sampler. */
static void finish(int32_t peak)
{
    const frec_t *m = f_last(F_MOTION_START);
    TEST_ASSERT_NOT_NULL(m);
    F.peak = peak;
    done(m->to, true);
}

static void test_parse_weight_pad_and_the_procedures(void)
{
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("weight 4"));
    TEST_ASSERT_EQUAL(RIG_CMD_WEIGHT, P.type);
    TEST_ASSERT_EQUAL_INT32(4000, P.steps);
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("weight 0.75"));
    TEST_ASSERT_EQUAL_INT32(750, P.steps);
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("weight 1.125"));
    TEST_ASSERT_EQUAL_INT32(1125, P.steps);
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("weight -1"));
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("weight 1.2345"));
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("weight 1."));
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("weight .5"));
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("weight 4kg"));
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("weight"));
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("pad 1600"));
    TEST_ASSERT_EQUAL(RIG_CMD_PAD, P.type);
    TEST_ASSERT_EQUAL_INT32(1600, P.steps);
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("pad"));
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("baseline"));
    TEST_ASSERT_EQUAL(RIG_CMD_BASELINE, P.type);
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("backlash"));
    TEST_ASSERT_EQUAL(RIG_CMD_BACKLASH, P.type);
    TEST_ASSERT_EQUAL(RIG_PARSE_OK, parse("summary"));
    TEST_ASSERT_EQUAL(RIG_CMD_SUMMARY, P.type);
    TEST_ASSERT_EQUAL(RIG_PARSE_ERROR, parse("summary 1"));
}

static void test_weight_is_saved_and_each_record_carries_it(void)
{
    boot();
    cmd_num(RIG_CMD_WEIGHT, 4000);
    assert_reply(true, "4000 g");
    TEST_ASSERT_EQUAL_INT32(4000, f_last(F_SAVE_WEIGHT)->num);
    TEST_ASSERT_EQUAL_INT32(4000, f_last_topic(RIG_TOPIC_STATUS)->rec.weight_g);
    cmd_move(1000, 300);
    done(1000, true);
    TEST_ASSERT_EQUAL_INT32(4000, f_last_topic(RIG_TOPIC_MOVE)->rec.weight_g);
    cmd_num(RIG_CMD_WEIGHT, RIG_WEIGHT_MAX_G + 1);
    assert_reply(false, "weight");
    TEST_ASSERT_EQUAL_INT32(4000, R.weight_g);
    /* The weight comes back from NVS at boot. */
    fake_reset();
    rig_config_t c = CFG;
    c.weight_g = 750;
    rig_init(&R, &FAKE_PORTS, &c);
    cmd(RIG_CMD_STATUS);
    TEST_ASSERT_EQUAL_INT32(750, f_last_topic(RIG_TOPIC_STATUS)->rec.weight_g);
}

static void test_pad_is_saved_and_checked(void)
{
    boot();
    TEST_ASSERT_EQUAL_INT32(RIG_PAD_DEFAULT_MM, R.pad_mm);
    cmd_num(RIG_CMD_PAD, 1200);
    assert_reply(true, "1200 mm");
    TEST_ASSERT_EQUAL_INT32(1200, f_last(F_SAVE_PAD)->num);
    cmd_num(RIG_CMD_PAD, RIG_PAD_MAX_MM + 1);
    assert_reply(false, "pad");
    TEST_ASSERT_EQUAL_INT32(1200, R.pad_mm);
}

static void test_the_summary_counts_starts_reversals_steps_and_time(void)
{
    boot();
    cmd_move(24000, 300);
    tick(); tick();               /* 2 s in motion */
    done(24000, true);
    tick();                       /* idle: no time */
    cmd_move(12000, 300);         /* the same direction: no reversal */
    done(36000, true);
    cmd_move(-6000, 300);         /* a reversal */
    done(30000, true);
    const rig_totals_t *t = &R.ud[0].totals;
    TEST_ASSERT_EQUAL_UINT32(3, t->starts);
    TEST_ASSERT_EQUAL_UINT32(1, t->reversals);
    TEST_ASSERT_EQUAL_UINT64(42000, t->steps);
    TEST_ASSERT_EQUAL_UINT32(2, t->run_s);
    /* The status shows the totals of the unit. */
    cmd(RIG_CMD_STATUS);
    TEST_ASSERT_EQUAL_UINT32(3, f_last_topic(RIG_TOPIC_STATUS)->rec.status.totals.starts);
    TEST_ASSERT_TRUE(f_last_topic(RIG_TOPIC_STATUS)->rec.status.baseline_required);
}

static void test_the_summary_is_saved_after_600_s_of_motion(void)
{
    boot();
    cmd_move(24000, 300);
    rig_event_t te = { .type = RIG_EVT_TEMP, .temp = { .valid = true, .c10 = 250 } };
    for (int i = 0; i < RIG_SUM_SAVE_S - 1; i++) { rig_handle(&R, &te); tick(); }
    done(24000, true);
    TEST_ASSERT_EQUAL_INT(0, f_count(F_SAVE_UD));
    cmd_move(-24000, 300);
    tick();
    done(0, true);
    TEST_ASSERT_EQUAL_INT(1, f_count(F_SAVE_UD));
    TEST_ASSERT_EQUAL_UINT8(1, f_last(F_SAVE_UD)->unit);
    TEST_ASSERT_EQUAL_UINT32(RIG_SUM_SAVE_S, f_last(F_SAVE_UD)->ud.totals.run_s);
    TEST_ASSERT_EQUAL_UINT32(RIG_UNIT_DATA_VERSION, f_last(F_SAVE_UD)->ud.version);
}

static void test_a_fault_goes_in_the_log_and_is_saved_at_once(void)
{
    boot();
    F.now = 1765190000;
    cmd_move(24000, 150);
    rig_event_t e = { .type = RIG_EVT_LOSS, .loss = { .diff = -134, .steps = 9000, .raw = 7 } };
    rig_handle(&R, &e);
    const rig_unit_data_t *d = &R.ud[0];
    TEST_ASSERT_EQUAL_UINT32(1, d->totals.faults);
    TEST_ASSERT_EQUAL_UINT8(1, d->log_count);
    TEST_ASSERT_EQUAL_UINT8(RIG_FLT_LOSS, d->log[0].kind);
    TEST_ASSERT_EQUAL_INT32(-134, d->log[0].value);
    TEST_ASSERT_EQUAL_UINT32(1765190000, d->log[0].time);
    TEST_ASSERT_EQUAL_INT(1, f_count(F_SAVE_UD));
}

static void test_the_fault_log_keeps_the_last_32(void)
{
    boot();
    for (int i = 0; i < RIG_FAULT_LOG + 5; i++) {
        cmd_move(1000, 300);
        rig_event_t e = { .type = RIG_EVT_LOSS, .loss = { .diff = 200 + i } };
        rig_handle(&R, &e);
        done(R.pos + 500, false);
    }
    const rig_unit_data_t *d = &R.ud[0];
    TEST_ASSERT_EQUAL_UINT32(RIG_FAULT_LOG + 5, d->totals.faults);
    TEST_ASSERT_EQUAL_UINT8(RIG_FAULT_LOG, d->log_count);
    /* summary: 4 parts, the oldest kept entry first. */
    F.n = 0;
    cmd(RIG_CMD_SUMMARY);
    TEST_ASSERT_EQUAL_INT(4, f_count_topic(RIG_TOPIC_SUMMARY));
    const frec_t *first = NULL;
    for (int i = 0; i < F.n; i++)
        if (F.rec[i].what == F_PUBLISH && F.rec[i].rec.topic == RIG_TOPIC_SUMMARY) { first = &F.rec[i]; break; }
    TEST_ASSERT_EQUAL_UINT8(1, first->rec.summary.part);
    TEST_ASSERT_EQUAL_UINT8(4, first->rec.summary.parts);
    TEST_ASSERT_EQUAL_UINT8(8, first->rec.summary.n);
    TEST_ASSERT_EQUAL_INT32(205, first->rec.summary.log[0].value);
    const frec_t *last = f_last_topic(RIG_TOPIC_SUMMARY);
    TEST_ASSERT_EQUAL_INT32(200 + RIG_FAULT_LOG + 4, last->rec.summary.log[7].value);
    assert_reply(true, "4 part");
}

static void test_the_two_units_have_separate_summaries(void)
{
    boot();
    cmd_move(24000, 300);
    done(24000, true);
    cmd_unit(2);
    TEST_ASSERT_EQUAL_UINT8(1, f_last(F_SAVE_UD)->unit);   /* unit 1 saved at the change */
    tick();                                                /* the driver for unit 2 */
    cmd_move(-6000, 300);
    done(18000, true);
    TEST_ASSERT_EQUAL_UINT32(1, R.ud[0].totals.starts);
    TEST_ASSERT_EQUAL_UINT32(1, R.ud[1].totals.starts);
    TEST_ASSERT_EQUAL_UINT32(0, R.ud[1].totals.reversals);
    TEST_ASSERT_EQUAL_UINT64(6000, R.ud[1].totals.steps);
}

static void test_a_summary_with_no_faults_is_one_part(void)
{
    boot();
    cmd(RIG_CMD_SUMMARY);
    TEST_ASSERT_EQUAL_INT(1, f_count_topic(RIG_TOPIC_SUMMARY));
    TEST_ASSERT_EQUAL_UINT8(0, f_last_topic(RIG_TOPIC_SUMMARY)->rec.summary.n);
    rig_record_t r = f_last_topic(RIG_TOPIC_SUMMARY)->rec;
    TEST_ASSERT_TRUE(rig_record_json(&r, J, sizeof J) > 0);
    TEST_ASSERT_NOT_NULL(strstr(J, "\"part\":1,\"parts\":1,"));
    TEST_ASSERT_NOT_NULL(strstr(J, "\"log\":[]"));
}

static void test_baseline_needs_a_home_step(void)
{
    boot();
    cmd(RIG_CMD_BASELINE);
    assert_reply(false, "home");
    TEST_ASSERT_EQUAL_INT(0, f_count(F_MOTION_START));
}

static void test_baseline_sets_the_tolerance_from_the_largest_difference(void)
{
    boot_homed();
    cmd(RIG_CMD_BASELINE);
    assert_reply(true, "baseline");
    const int32_t peaks[6] = { 6, 12, 18, 6, 12, 6 };
    for (int i = 0; i < 6; i++) {
        const frec_t *m = f_last(F_MOTION_START);
        TEST_ASSERT_EQUAL_INT32(i % 2 ? -2400 : -2400 - RIG_BASE_SWING, m->to);
        TEST_ASSERT_EQUAL_UINT32(RIG_PROC_US, m->prof.cruise_us);
        TEST_ASSERT_EQUAL_INT32(RIG_PROC_TOL, f_last(F_ENC_ARM)->tol);
        finish(peaks[i]);
    }
    TEST_ASSERT_EQUAL_INT(6, f_count(F_MOTION_START));
    TEST_ASSERT_EQUAL(RIG_PROC_NONE, R.proc);
    const frec_t *b = f_last_topic(RIG_TOPIC_BASELINE);
    TEST_ASSERT_NOT_NULL(b);
    TEST_ASSERT_EQUAL_INT32(18, b->rec.baseline.peak);
    TEST_ASSERT_EQUAL_INT32(18 + 12, b->rec.baseline.tolerance);   /* + 2 counts */
    TEST_ASSERT_FALSE(b->rec.baseline.single_stall);   /* 32 - 18 = 14 is not more than 30 */
    TEST_ASSERT_EQUAL_INT32(30, f_last(F_SAVE_TOL)->tol);
    TEST_ASSERT_EQUAL_INT32(30, R.tol[0]);
    TEST_ASSERT_TRUE(R.ud[0].has_baseline);
    TEST_ASSERT_TRUE(f_last(F_SAVE_UD)->ud.has_baseline);
    /* The next move uses the new tolerance. */
    cmd_move(1000, 300);
    TEST_ASSERT_EQUAL_INT32(30, f_last(F_ENC_ARM)->tol);
}

static void test_baseline_with_small_differences_finds_a_single_stall(void)
{
    boot_homed();
    cmd(RIG_CMD_BASELINE);
    for (int i = 0; i < 6; i++) finish(6);
    const frec_t *b = f_last_topic(RIG_TOPIC_BASELINE);
    TEST_ASSERT_EQUAL_INT32(18, b->rec.baseline.tolerance);
    TEST_ASSERT_TRUE(b->rec.baseline.single_stall);    /* 32 - 6 = 26 > 18 */
}

static void test_a_loss_in_the_baseline_ends_it(void)
{
    boot_homed();
    cmd(RIG_CMD_BASELINE);
    finish(6);
    rig_event_t e = { .type = RIG_EVT_LOSS, .loss = { .diff = 300 } };
    rig_handle(&R, &e);
    done(-30000, false);
    TEST_ASSERT_EQUAL(RIG_PROC_NONE, R.proc);
    TEST_ASSERT_NOT_NULL(f_last_event("baseline_failed"));
    TEST_ASSERT_NULL(f_last_topic(RIG_TOPIC_BASELINE));
    TEST_ASSERT_EQUAL_INT32(RIG_TOL_DEFAULT, R.tol[0]);
    TEST_ASSERT_FALSE(R.ud[0].has_baseline);
    TEST_ASSERT_EQUAL_INT(2, f_count(F_MOTION_START));
}

static void test_stop_ends_the_baseline(void)
{
    boot_homed();
    cmd(RIG_CMD_BASELINE);
    cmd(RIG_CMD_STOP);
    done(-20000, false);
    TEST_ASSERT_EQUAL(RIG_PROC_NONE, R.proc);
    TEST_ASSERT_NOT_NULL(f_last_event("baseline_failed"));
    TEST_ASSERT_EQUAL_INT(1, f_count(F_MOTION_START));
}

/* Run the backlash procedure with these 6 measurement peaks. */
static void run_backlash(const int32_t peaks[6])
{
    cmd(RIG_CMD_BACKLASH);
    assert_reply(true, "backlash");
    finish(40);                                     /* the lowering */
    for (int i = 0; i < 6; i++) finish(peaks[i]);   /* the measurement moves */
    finish(40);                                     /* the lift */
}

static void test_backlash_lowers_to_the_pad_measures_and_winds_up(void)
{
    boot_homed();
    cmd(RIG_CMD_BACKLASH);
    const frec_t *m = f_last(F_MOTION_START);
    /* 1600 + 10 mm of cord on a 34 mm diameter: 1610000 * 24000 / 106814. */
    TEST_ASSERT_EQUAL_INT32(-361750, m->to);
    TEST_ASSERT_EQUAL_INT32(RIG_PROC_TOL, f_last(F_ENC_ARM)->tol);
    finish(40);
    int32_t base = -361750;
    for (int i = 0; i < 6; i++) {
        m = f_last(F_MOTION_START);
        int32_t want = base + (i % 2 == 0 ? RIG_UP : -RIG_UP) * RIG_BL_SWING;
        TEST_ASSERT_EQUAL_INT32(want, m->to);
        TEST_ASSERT_EQUAL_UINT32(RIG_BL_US, m->prof.cruise_us);
        TEST_ASSERT_EQUAL_INT32(RIG_TOL_MAX, f_last(F_ENC_ARM)->tol);   /* no loss check */
        base = want;
        finish(i < 2 ? 50 : (i < 4 ? 56 : 62));
    }
    m = f_last(F_MOTION_START);
    TEST_ASSERT_EQUAL_INT32(-2400, m->to);          /* back up to the start */
    TEST_ASSERT_EQUAL_INT32(RIG_PROC_TOL, f_last(F_ENC_ARM)->tol);
    finish(40);
    const frec_t *b = f_last_topic(RIG_TOPIC_BACKLASH);
    TEST_ASSERT_NOT_NULL(b);
    TEST_ASSERT_EQUAL_INT32(50, b->rec.backlash.value[0]);
    TEST_ASSERT_EQUAL_INT32(56, b->rec.backlash.value[1]);
    TEST_ASSERT_EQUAL_INT32(62, b->rec.backlash.value[2]);
    TEST_ASSERT_EQUAL_INT32(56, b->rec.backlash.mean);
    TEST_ASSERT_EQUAL_INT32(12, b->rec.backlash.spread);
    TEST_ASSERT_EQUAL_INT32(56, b->rec.backlash.baseline);   /* the first one */
    TEST_ASSERT_EQUAL_INT32(100, b->rec.backlash.ratio_pct);
    TEST_ASSERT_FALSE(b->rec.backlash.load_on);
    TEST_ASSERT_EQUAL(RIG_PROC_NONE, R.proc);
    TEST_ASSERT_TRUE(f_last(F_SAVE_UD)->ud.has_backlash);
}

static void test_the_second_backlash_compares_with_the_first(void)
{
    boot_homed();
    const int32_t a[6] = { 50, 50, 50, 50, 50, 50 };
    run_backlash(a);
    const int32_t b[6] = { 75, 75, 75, 75, 75, 75 };
    run_backlash(b);
    const frec_t *r = f_last_topic(RIG_TOPIC_BACKLASH);
    TEST_ASSERT_EQUAL_INT32(75, r->rec.backlash.mean);
    TEST_ASSERT_EQUAL_INT32(50, r->rec.backlash.baseline);
    TEST_ASSERT_EQUAL_INT32(150, r->rec.backlash.ratio_pct);
    rig_record_t rec = r->rec;
    TEST_ASSERT_TRUE(rig_record_json(&rec, J, sizeof J) > 0);
    TEST_ASSERT_NOT_NULL(strstr(J, "\"values\":[75,75,75],\"mean\":75,\"spread\":0,"
                                   "\"baseline\":50,\"ratio\":1.50,\"pad_mm\":1600,"));
}

static void test_a_backlash_near_zero_warns_that_the_load_can_hang(void)
{
    boot_homed();
    const int32_t p[6] = { 6, 0, 6, 0, 0, 6 };
    run_backlash(p);
    const frec_t *r = f_last_topic(RIG_TOPIC_BACKLASH);
    TEST_ASSERT_TRUE(r->rec.backlash.load_on);
    TEST_ASSERT_FALSE(R.ud[0].has_backlash);   /* not a baseline */
    TEST_ASSERT_EQUAL_INT32(0, r->rec.backlash.baseline);
}

static void test_a_backlash_at_the_swing_is_saturated(void)
{
    boot_homed();
    const int32_t p[6] = { 50, 50, RIG_BL_SWING, 50, 50, 50 };
    run_backlash(p);
    TEST_ASSERT_TRUE(f_last_topic(RIG_TOPIC_BACKLASH)->rec.backlash.saturated);
    TEST_ASSERT_FALSE(R.ud[0].has_backlash);
}

static void test_a_move_with_no_angle_ends_a_procedure(void)
{
    boot_homed();
    cmd(RIG_CMD_BACKLASH);
    finish(-1);
    TEST_ASSERT_EQUAL(RIG_PROC_NONE, R.proc);
    const frec_t *e = f_last_event("backlash_failed");
    TEST_ASSERT_NOT_NULL(e);
    TEST_ASSERT_NOT_NULL(strstr(e->rec.event.text, "AS5600"));
    TEST_ASSERT_EQUAL_UINT8(RIG_FLT_PROCEDURE, R.ud[0].log[0].kind);
}

static void test_a_procedure_blocks_other_moves_and_shows_in_the_status(void)
{
    boot_homed();
    cmd(RIG_CMD_BASELINE);
    TEST_ASSERT_EQUAL_STRING("baseline", f_last_topic(RIG_TOPIC_STATUS)->rec.status.procedure);
    cmd_move(1000, 300);
    assert_reply(false, "busy");
    cmd(RIG_CMD_BACKLASH);
    assert_reply(false, "busy");
}

static void test_the_unit_data_comes_back_from_nvs(void)
{
    fake_reset();
    rig_config_t c = CFG;
    c.data[0].has_baseline = true;
    c.data[0].totals.starts = 77;
    c.data[0].totals.run_s = 1000;
    rig_init(&R, &FAKE_PORTS, &c);
    tick();
    cmd(RIG_CMD_STATUS);
    const frec_t *s = f_last_topic(RIG_TOPIC_STATUS);
    TEST_ASSERT_FALSE(s->rec.status.baseline_required);
    TEST_ASSERT_EQUAL_UINT32(77, s->rec.status.totals.starts);
    /* 1000 s at boot is not 600 s since the last save. */
    cmd_move(1000, 300);
    tick();
    done(1000, true);
    TEST_ASSERT_EQUAL_INT(0, f_count(F_SAVE_UD));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_parse_move);
    RUN_TEST(test_parse_move_negative_steps);
    RUN_TEST(test_parse_ignores_extra_spaces_and_line_ends);
    RUN_TEST(test_parse_status_and_stop);
    RUN_TEST(test_parse_empty_line);
    RUN_TEST(test_parse_unknown_command);
    RUN_TEST(test_parse_is_case_sensitive);
    RUN_TEST(test_parse_move_wrong_argument_count);
    RUN_TEST(test_parse_move_steps_not_an_integer);
    RUN_TEST(test_parse_move_steps_out_of_int32);
    RUN_TEST(test_parse_move_interval_not_a_positive_integer);
    RUN_TEST(test_parse_status_and_stop_take_no_arguments);
    RUN_TEST(test_parse_long_line_is_safe);
    RUN_TEST(test_parse_rejects_a_line_that_is_too_long);
    RUN_TEST(test_line_ends_at_cr_or_lf);
    RUN_TEST(test_line_backspace_and_del_remove_the_last_byte);
    RUN_TEST(test_line_backspace_on_an_empty_line_does_nothing);
    RUN_TEST(test_line_starts_again_after_each_end);
    RUN_TEST(test_line_that_is_too_long_stays_too_long);

    RUN_TEST(test_boot_is_idle_at_zero);
    RUN_TEST(test_move_starts_motion_with_the_blind_ramp);
    RUN_TEST(test_move_publishes_moving_status_retained);
    RUN_TEST(test_motion_done_publishes_move_then_idle_status);
    RUN_TEST(test_next_move_starts_from_the_final_position);
    RUN_TEST(test_move_while_moving_is_rejected);
    RUN_TEST(test_move_interval_limits);
    RUN_TEST(test_move_of_zero_steps_is_rejected);
    RUN_TEST(test_move_longer_than_the_hard_cap_is_rejected);
    RUN_TEST(test_move_start_failure_stays_idle);
    RUN_TEST(test_status_while_moving_shows_the_live_position);
    RUN_TEST(test_stop_while_moving_requests_one_stop);
    RUN_TEST(test_stop_while_idle_does_nothing);
    RUN_TEST(test_bad_command_publishes_the_parser_message);
    RUN_TEST(test_publish_failure_does_not_change_a_decision);
    RUN_TEST(test_motion_done_when_idle_is_ignored);
    RUN_TEST(test_move_that_overflows_the_position_is_rejected);

    RUN_TEST(test_parse_unit);
    RUN_TEST(test_parse_unit_wrong_arguments);
    RUN_TEST(test_parse_release_continue_mode);

    RUN_TEST(test_first_tick_writes_the_registers_of_unit_1);
    RUN_TEST(test_unit_2_from_nvs_writes_irun_27);
    RUN_TEST(test_no_unit_does_not_configure_and_rejects_a_move);
    RUN_TEST(test_an_unknown_unit_from_nvs_is_no_unit);
    RUN_TEST(test_no_reply_keeps_the_driver_down_until_it_replies);
    RUN_TEST(test_a_wrong_read_back_keeps_the_driver_down);
    RUN_TEST(test_writes_that_ifcnt_does_not_count_keep_the_driver_down);
    RUN_TEST(test_a_move_sets_hold_and_the_driver_stays_enabled);
    RUN_TEST(test_a_stopped_move_keeps_the_hold);
    RUN_TEST(test_release_disables_the_driver);
    RUN_TEST(test_release_while_moving_is_rejected);
    RUN_TEST(test_overtemperature_in_a_move_stops_and_disables);
    RUN_TEST(test_a_short_while_idle_disables_the_driver);
    RUN_TEST(test_drv_err_in_gstat_is_a_fault);
    RUN_TEST(test_open_load_is_a_fault_only_in_slow_motion_after_two_reads);
    RUN_TEST(test_continue_clears_a_fault);
    RUN_TEST(test_continue_without_a_fault_does_nothing);
    RUN_TEST(test_a_driver_reset_in_a_move_stops_and_writes_again);
    RUN_TEST(test_three_failed_reads_put_the_driver_down);
    RUN_TEST(test_a_good_read_resets_the_count_of_failed_reads);
    RUN_TEST(test_unit_change_saves_writes_irun_and_requires_home);
    RUN_TEST(test_unit_change_while_moving_is_rejected);
    RUN_TEST(test_unit_out_of_range_is_rejected);
    RUN_TEST(test_unit_save_failure_keeps_the_unit);
    RUN_TEST(test_first_unit_on_a_new_board_configures_the_driver);
    RUN_TEST(test_unit_change_during_a_fault_keeps_the_fault);
    RUN_TEST(test_mode_spread_writes_gconf);
    RUN_TEST(test_mode_while_moving_is_rejected);
    RUN_TEST(test_status_shows_drv_status_and_sg_result);
    RUN_TEST(test_boot_requires_a_home_step);
    RUN_TEST(test_a_move_record_has_the_unit);

    RUN_TEST(test_record_topics);
    RUN_TEST(test_record_event_json);
    RUN_TEST(test_record_move_json);
    RUN_TEST(test_record_status_json);
    RUN_TEST(test_record_reply_json_escapes_the_text);
    RUN_TEST(test_record_json_buffer_too_small);
    RUN_TEST(test_parse_home);
    RUN_TEST(test_limit_open_in_a_move_halts_and_holds);
    RUN_TEST(test_limit_open_at_idle_is_a_fault);
    RUN_TEST(test_limit_closed_at_boot_is_not_a_fault);
    RUN_TEST(test_limit_open_permits_only_a_move_down);
    RUN_TEST(test_continue_clears_the_limit_fault_only_when_closed);
    RUN_TEST(test_home_lifts_backs_off_and_sets_zero);
    RUN_TEST(test_home_at_the_switch_starts_with_the_move_down);
    RUN_TEST(test_home_fails_when_the_switch_does_not_open);
    RUN_TEST(test_home_fails_when_the_switch_does_not_close);
    RUN_TEST(test_stop_ends_the_home_step);
    RUN_TEST(test_limit_open_in_the_margin_is_a_fault);
    RUN_TEST(test_home_needs_a_ready_driver_and_idle);
    RUN_TEST(test_a_driver_fault_ends_the_home_step);
    RUN_TEST(test_parse_temp);
    RUN_TEST(test_status_shows_the_temperature);
    RUN_TEST(test_hot_pauses_at_65_and_continues_below_55);
    RUN_TEST(test_a_pause_lets_the_current_move_finish);
    RUN_TEST(test_otpw_pauses_and_continues);
    RUN_TEST(test_no_temperature_for_10_s_pauses);
    RUN_TEST(test_85_c_at_power_on_is_not_a_reading);
    RUN_TEST(test_temp_command_sets_the_limits);
    RUN_TEST(test_temp_command_applies_at_once);
    RUN_TEST(test_parse_tolerance);
    RUN_TEST(test_a_move_arms_the_check_and_the_end_disarms_it);
    RUN_TEST(test_a_loss_halts_holds_and_records);
    RUN_TEST(test_a_loss_at_idle_is_ignored);
    RUN_TEST(test_a_loss_ends_the_home_step);
    RUN_TEST(test_tolerance_command_saves_and_arms_the_next_move);
    RUN_TEST(test_tolerance_command_rejects_bad_values);
    RUN_TEST(test_each_unit_has_its_tolerance);
    RUN_TEST(test_the_run_state_is_saved_at_the_start_and_the_end);
    RUN_TEST(test_an_end_with_no_magnet_saves_an_unknown_position);
    RUN_TEST(test_boot_restores_the_position_when_the_angle_agrees);
    RUN_TEST(test_boot_finds_a_turn_while_off);
    RUN_TEST(test_boot_finds_a_move_that_did_not_end);
    RUN_TEST(test_boot_waits_for_the_first_angle);
    RUN_TEST(test_boot_with_no_home_needs_a_home_step);
    RUN_TEST(test_a_unit_change_saves_an_unknown_position);
    RUN_TEST(test_status_shows_the_angle_and_the_magnet);
    RUN_TEST(test_record_loss_json);
    RUN_TEST(test_parse_weight_pad_and_the_procedures);
    RUN_TEST(test_weight_is_saved_and_each_record_carries_it);
    RUN_TEST(test_pad_is_saved_and_checked);
    RUN_TEST(test_the_summary_counts_starts_reversals_steps_and_time);
    RUN_TEST(test_the_summary_is_saved_after_600_s_of_motion);
    RUN_TEST(test_a_fault_goes_in_the_log_and_is_saved_at_once);
    RUN_TEST(test_the_fault_log_keeps_the_last_32);
    RUN_TEST(test_the_two_units_have_separate_summaries);
    RUN_TEST(test_a_summary_with_no_faults_is_one_part);
    RUN_TEST(test_baseline_needs_a_home_step);
    RUN_TEST(test_baseline_sets_the_tolerance_from_the_largest_difference);
    RUN_TEST(test_baseline_with_small_differences_finds_a_single_stall);
    RUN_TEST(test_a_loss_in_the_baseline_ends_it);
    RUN_TEST(test_stop_ends_the_baseline);
    RUN_TEST(test_backlash_lowers_to_the_pad_measures_and_winds_up);
    RUN_TEST(test_the_second_backlash_compares_with_the_first);
    RUN_TEST(test_a_backlash_near_zero_warns_that_the_load_can_hang);
    RUN_TEST(test_a_backlash_at_the_swing_is_saturated);
    RUN_TEST(test_a_move_with_no_angle_ends_a_procedure);
    RUN_TEST(test_a_procedure_blocks_other_moves_and_shows_in_the_status);
    RUN_TEST(test_the_unit_data_comes_back_from_nvs);
    return UNITY_END();
}
