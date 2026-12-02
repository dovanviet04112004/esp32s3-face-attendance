/** The eight PCF8574 lines, addressed one at a time.
 *  @ctx task | blocking | every call takes m_i2c
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Drive the eight lines to APP_IOEXP_BOOT_STATE and confirm the chip answers.
 *  @ctx task | blocking | call after bsp_board_init
 *  @ret ESP_OK | ESP_ERR_INVALID_RESPONSE when nothing acks at the address
 *       | ESP_ERR_INVALID_STATE on a second call | an i2c or bus lock error
 */
esp_err_t drv_ioexp_init(void);

/** Drive one line, leaving the other seven where the shadow says they are.
 *  @ctx task | blocking | takes m_i2c
 *  @param pin 0 to 7, named by the APP_IOEXP_P_* constants
 */
esp_err_t drv_ioexp_set(uint8_t pin, bool high);

/** Read the whole port, which is what the chip returns for any single line.
 *  @ctx task | blocking | takes m_i2c
 *  @param out receives the eight lines, bit 0 for P0
 */
esp_err_t drv_ioexp_read(uint8_t *out);

#ifdef __cplusplus
}
#endif
