#include <unity.h>
#include "../../src/tmc2209.c"

void setUp(void) {}
void tearDown(void) {}

/* A read request of IOIN (0x06) at address 0 is 05 00 06 6F. This is the
 * example that the TMC2209 community uses to check a CRC. */
static void test_crc_of_a_known_read_request(void)
{
    uint8_t req[TMC_REQUEST_LEN];
    tmc_read_request(0, 0x06, req);
    const uint8_t want[] = { 0x05, 0x00, 0x06, 0x6F };
    TEST_ASSERT_EQUAL_HEX8_ARRAY(want, req, 4);
}

static void test_write_datagram_layout(void)
{
    uint8_t d[TMC_WRITE_LEN];
    tmc_write_datagram(0, TMC_REG_GCONF, 0x141, d);
    const uint8_t want[] = { 0x05, 0x00, 0x80, 0x00, 0x00, 0x01, 0x41, 0x78 };
    TEST_ASSERT_EQUAL_HEX8_ARRAY(want, d, 8);
}

static void test_write_datagram_of_ihold_irun(void)
{
    uint8_t d[TMC_WRITE_LEN];
    tmc_write_datagram(0, TMC_REG_IHOLD_IRUN, tmc_ihold_irun(16, 31, 6), d);
    const uint8_t want[] = { 0x05, 0x00, 0x90, 0x00, 0x06, 0x1F, 0x10, 0x11 };
    TEST_ASSERT_EQUAL_HEX8_ARRAY(want, d, 8);
}

static void test_parse_a_correct_reply(void)
{
    const uint8_t rep[] = { 0x05, 0xFF, 0x6F, 0x80, 0x00, 0x00, 0x12, 0x2F };
    uint32_t v = 0;
    TEST_ASSERT_TRUE(tmc_parse_reply(rep, TMC_REG_DRV_STATUS, &v));
    TEST_ASSERT_EQUAL_HEX32(0x80000012, v);
}

static void test_parse_rejects_a_wrong_reply(void)
{
    uint32_t v = 0x55;
    uint8_t rep[] = { 0x05, 0xFF, 0x6F, 0x80, 0x00, 0x00, 0x12, 0x2F };
    rep[7] ^= 1;                                       /* CRC */
    TEST_ASSERT_FALSE(tmc_parse_reply(rep, TMC_REG_DRV_STATUS, &v));
    rep[7] ^= 1;
    TEST_ASSERT_FALSE(tmc_parse_reply(rep, TMC_REG_GCONF, &v));   /* register */
    rep[1] = 0x00;                                     /* master address */
    TEST_ASSERT_FALSE(tmc_parse_reply(rep, TMC_REG_DRV_STATUS, &v));
    rep[1] = 0xFF;
    rep[0] = 0x00;                                     /* sync */
    TEST_ASSERT_FALSE(tmc_parse_reply(rep, TMC_REG_DRV_STATUS, &v));
    TEST_ASSERT_EQUAL_HEX32(0x55, v);                  /* not changed */
}

static void test_gconf_values(void)
{
    /* I_scale_analog, pdn_disable, multistep_filt; mstep_reg_select = 0 */
    TEST_ASSERT_EQUAL_HEX32(0x141, tmc_gconf(false));
    TEST_ASSERT_EQUAL_HEX32(0x145, tmc_gconf(true));
}

static void test_ihold_irun_fields(void)
{
    TEST_ASSERT_EQUAL_HEX32(0x00061F10, tmc_ihold_irun(16, 31, 6));
    TEST_ASSERT_EQUAL_HEX32(0x00061B10, tmc_ihold_irun(16, 27, 6));
    /* Each field is cut to its width. */
    TEST_ASSERT_EQUAL_HEX32(0x000F1F1F, tmc_ihold_irun(0xFF, 0xFF, 0xFF));
}

static void test_chopconf_clears_only_vsense(void)
{
    /* 0x10010053: TOFF 3, HSTRT 5, TBL 2, intpol. Bit 17 is vsense. */
    TEST_ASSERT_EQUAL_HEX32(0x10010053, tmc_chopconf(0x10010053 | (1u << 17)));
    TEST_ASSERT_EQUAL_HEX32(0x10010053, tmc_chopconf(0x10010053));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_crc_of_a_known_read_request);
    RUN_TEST(test_write_datagram_layout);
    RUN_TEST(test_write_datagram_of_ihold_irun);
    RUN_TEST(test_parse_a_correct_reply);
    RUN_TEST(test_parse_rejects_a_wrong_reply);
    RUN_TEST(test_gconf_values);
    RUN_TEST(test_ihold_irun_fields);
    RUN_TEST(test_chopconf_clears_only_vsense);
    return UNITY_END();
}
