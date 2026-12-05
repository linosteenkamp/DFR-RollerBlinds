#ifndef TMC2209_H
#define TMC2209_H

/* The TMC2209 UART protocol and the register values of the test rig
 * (pure). The tmc_uart adapter sends the bytes. rig_ctl decides what to
 * write. Pure C with no ESP-IDF headers, for the host tests.
 *
 * Reference: TMC2209 datasheet, §4 (UART) and §5 (registers). */

#include <stdbool.h>
#include <stdint.h>

/* ---- registers ---- */
#define TMC_REG_GCONF      0x00   /* RW */
#define TMC_REG_GSTAT      0x01   /* R, write 1 to clear */
#define TMC_REG_IFCNT      0x02   /* R: counts the correct write datagrams */
#define TMC_REG_IHOLD_IRUN 0x10   /* W */
#define TMC_REG_TPOWERDOWN 0x11   /* W */
#define TMC_REG_TPWMTHRS   0x13   /* W */
#define TMC_REG_SG_RESULT  0x41   /* R */
#define TMC_REG_CHOPCONF   0x6C   /* RW */
#define TMC_REG_DRV_STATUS 0x6F   /* R */

/* GCONF bits */
#define TMC_GCONF_I_SCALE_ANALOG  (1u << 0)
#define TMC_GCONF_EN_SPREADCYCLE  (1u << 2)
#define TMC_GCONF_PDN_DISABLE     (1u << 6)
#define TMC_GCONF_MULTISTEP_FILT  (1u << 8)

/* GSTAT bits */
#define TMC_GSTAT_RESET   (1u << 0)   /* the registers were reset (VM or a power-on) */
#define TMC_GSTAT_DRV_ERR (1u << 1)   /* the driver shut down: ot or a short */
#define TMC_GSTAT_UV_CP   (1u << 2)
#define TMC_GSTAT_ALL     0x7u

/* CHOPCONF bits */
#define TMC_CHOPCONF_VSENSE (1u << 17)

/* DRV_STATUS bits */
#define TMC_DRV_OTPW  (1u << 0)
#define TMC_DRV_OT    (1u << 1)
#define TMC_DRV_S2GA  (1u << 2)
#define TMC_DRV_S2GB  (1u << 3)
#define TMC_DRV_S2VSA (1u << 4)
#define TMC_DRV_S2VSB (1u << 5)
#define TMC_DRV_OLA   (1u << 6)
#define TMC_DRV_OLB   (1u << 7)
#define TMC_DRV_SHORT (TMC_DRV_S2GA | TMC_DRV_S2GB | TMC_DRV_S2VSA | TMC_DRV_S2VSB)
#define TMC_DRV_OPEN  (TMC_DRV_OLA | TMC_DRV_OLB)

/* The reset value of TPOWERDOWN. The rig writes it, so that the value is
 * known after a reset of the driver. */
#define TMC_TPOWERDOWN_DEFAULT 20u

/* ---- datagrams ---- */
#define TMC_WRITE_LEN   8   /* a write datagram */
#define TMC_REQUEST_LEN 4   /* a read request */
#define TMC_REPLY_LEN   8   /* the reply to a read request */

/* The CRC8 of the datasheet (polynomial x^8 + x^2 + x + 1, LSB first). */
uint8_t tmc_crc8(const uint8_t *data, int len);

void tmc_write_datagram(uint8_t addr, uint8_t reg, uint32_t value,
                        uint8_t out[TMC_WRITE_LEN]);
void tmc_read_request(uint8_t addr, uint8_t reg, uint8_t out[TMC_REQUEST_LEN]);

/* Check a reply (sync, master address 0xFF, register, CRC). Returns false
 * when one of them is not correct. */
bool tmc_parse_reply(const uint8_t in[TMC_REPLY_LEN], uint8_t reg, uint32_t *value);

/* ---- register values ---- */
uint32_t tmc_gconf(bool spreadcycle);
uint32_t tmc_ihold_irun(uint8_t ihold, uint8_t irun, uint8_t iholddelay);

/* The CHOPCONF to write: the present value with vsense = 0. The other
 * fields (the chopper settings of the module) do not change. */
uint32_t tmc_chopconf(uint32_t present);

#endif /* TMC2209_H */
