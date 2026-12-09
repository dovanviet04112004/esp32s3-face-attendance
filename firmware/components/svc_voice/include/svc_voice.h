/** Spoken names: the clips this kiosk keeps, in step with the api's list (KEHOACH 7.8).
 *  @ctx task | runs on ota_task, the one task that holds an HTTPS session (KEHOACH 5.2)
 */
#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Fetch the clips the api lists and this kiosk lacks, and drop the ones off its list.
 *  @ctx task | blocking, one HTTPS round trip plus one per clip fetched | takes m_littlefs
 *  @ret ESP_OK | ESP_ERR_NOT_FOUND no ticket held | ESP_ERR_INVALID_STATE the api refused it
 *       | ESP_FAIL the api did not answer or the list would not read | ESP_ERR_NO_MEM
 */
esp_err_t svc_voice_sync(void);

#ifdef __cplusplus
}
#endif
