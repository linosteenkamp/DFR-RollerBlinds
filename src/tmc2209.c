/**
 * @file tmc2209.c
 * @brief The TMC2209 UART datagrams and the register values (pure).
 */
#include "tmc2209.h"

#define TMC_SYNC        0x05
#define TMC_MASTER_ADDR 0xFF
#define TMC_WRITE_BIT   0x80

uint8_t tmc_crc8(const uint8_t *data, int len)
{
    uint8_t crc = 0;
    for (int i = 0; i < len; i++) {
        uint8_t b = data[i];
        for (int j = 0; j < 8; j++) {
            if (((crc >> 7) ^ (b & 0x01)) != 0) crc = (uint8_t)((crc << 1) ^ 0x07);
            else                                crc = (uint8_t)(crc << 1);
            b >>= 1;
        }
    }
    return crc;
}

void tmc_write_datagram(uint8_t addr, uint8_t reg, uint32_t value,
                        uint8_t out[TMC_WRITE_LEN])
{
    out[0] = TMC_SYNC;
    out[1] = addr;
    out[2] = (uint8_t)(reg | TMC_WRITE_BIT);
    out[3] = (uint8_t)(value >> 24);
    out[4] = (uint8_t)(value >> 16);
    out[5] = (uint8_t)(value >> 8);
    out[6] = (uint8_t)value;
    out[7] = tmc_crc8(out, 7);
}

void tmc_read_request(uint8_t addr, uint8_t reg, uint8_t out[TMC_REQUEST_LEN])
{
    out[0] = TMC_SYNC;
    out[1] = addr;
    out[2] = (uint8_t)(reg & 0x7F);
    out[3] = tmc_crc8(out, 3);
}

bool tmc_parse_reply(const uint8_t in[TMC_REPLY_LEN], uint8_t reg, uint32_t *value)
{
    if ((in[0] & 0x0F) != TMC_SYNC) return false;
    if (in[1] != TMC_MASTER_ADDR) return false;
    if (in[2] != (reg & 0x7F)) return false;
    if (in[7] != tmc_crc8(in, 7)) return false;
    *value = ((uint32_t)in[3] << 24) | ((uint32_t)in[4] << 16) |
             ((uint32_t)in[5] << 8) | (uint32_t)in[6];
    return true;
}

uint32_t tmc_gconf(bool spreadcycle)
{
    /* I_scale_analog = 1: Vref sets the current scale (1.92 V on the rig).
     * pdn_disable = 1: PDN_UART is the UART only.
     * mstep_reg_select = 0: MS1 and MS2 set 1/8 microstep.
     * multistep_filt = 1: the reset value. */
    uint32_t v = TMC_GCONF_I_SCALE_ANALOG | TMC_GCONF_PDN_DISABLE |
                 TMC_GCONF_MULTISTEP_FILT;
    if (spreadcycle) v |= TMC_GCONF_EN_SPREADCYCLE;
    return v;
}

uint32_t tmc_ihold_irun(uint8_t ihold, uint8_t irun, uint8_t iholddelay)
{
    return ((uint32_t)(ihold & 0x1F)) |
           ((uint32_t)(irun & 0x1F) << 8) |
           ((uint32_t)(iholddelay & 0x0F) << 16);
}

uint32_t tmc_chopconf(uint32_t present)
{
    return present & ~TMC_CHOPCONF_VSENSE;
}
