/** The only component allowed to touch NVS, LittleFS and the flash partitions.
 *  @ctx task | blocking | every path below is under the LittleFS mount | a caller that
 *       writes needs its stack in internal RAM, since flash writes turn the cache off
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"
#include "gen_topics.h"
#include "storage_format.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Open NVS, mount LittleFS, and empty the scratch directory.
 *  @ctx task | blocking | call once from app_main
 *  @ret ESP_OK | ESP_ERR_INVALID_STATE if already up | ESP_ERR_NOT_FOUND
 */
esp_err_t sys_storage_init(void);

// The seven groups of KEHOACH 6.2.1, one NVS namespace each.
#define STORAGE_NS_WIFI "wifi"
#define STORAGE_NS_DEVICE "device"
#define STORAGE_NS_MODEL "model"
#define STORAGE_NS_SYS "sys"
#define STORAGE_NS_UI "ui"
#define STORAGE_NS_VISION "vision"
#define STORAGE_NS_ATTEND "attend"

#define STORAGE_KEY_WIFI_PASS "pass"       // in STORAGE_NS_WIFI
#define STORAGE_KEY_MQTT_PASS "mqtt_pass"  // in STORAGE_NS_DEVICE, a bench password

// The ticket keys of KEHOACH 7.3: net_provision writes them, net_mqtt reads.
#define STORAGE_KEY_TICKET "jwt"
#define STORAGE_KEY_TICKET_EXP "jwt_exp"  // u32, the ticket's own exp claim
#define STORAGE_KEY_ROSTER_VER "roster_ver"  // u32, the roster cursor of KEHOACH 7.5
#define STORAGE_KEY_PENDING "pending"     // blob storage_pending_t
#define STORAGE_KEY_ENROLL_OUT "enroll_out"  // left by kiosk-side removal, erased at boot
#define STORAGE_KEY_ACTIVE_SLOT "active_slot"  // in STORAGE_NS_MODEL
#define STORAGE_KEY_PRESENT_MM "present_mm"    // in STORAGE_NS_VISION
#define STORAGE_KEY_FACE_MIN_PX "face_min_px"  // in STORAGE_NS_VISION, frame pixels
#define STORAGE_KEY_DEDUP_MIN "dedup_min"      // in STORAGE_NS_ATTEND, minutes
#define STORAGE_KEY_BRIGHTNESS "brightness"    // in STORAGE_NS_UI, percent
#define STORAGE_KEY_VOLUME "volume"            // in STORAGE_NS_UI, percent
#define STORAGE_KEY_LANG "lang"                // in STORAGE_NS_UI, "vi" or "en"

// The A/B model latch and the values it takes (KEHOACH 6.2.1).
#define STORAGE_KEY_LAST_OTA "last_ota_result"  // in STORAGE_NS_SYS
#define STORAGE_OTA_MODELS_ON_TRIAL 1u
#define STORAGE_OTA_MODELS_KEPT 2u
#define STORAGE_OTA_MODELS_UNDONE 3u

/** Read one unsigned setting from a namespace of KEHOACH 6.2.1.
 *  @ctx task | blocking | takes m_littlefs (KEHOACH 5.3)
 *  @param ns one of the STORAGE_NS_* names
 *  @ret ESP_OK | ESP_ERR_NVS_NOT_FOUND, leaving the destination untouched
 */
esp_err_t sys_storage_get_u32(const char *ns, const char *key, uint32_t *value);

/** Write one unsigned setting and commit it.
 *  @ctx task | blocking | takes m_littlefs
 */
esp_err_t sys_storage_set_u32(const char *ns, const char *key, uint32_t value);

/** Read a blob whose exact size and layout storage_format.h declares.
 *  @ctx task | blocking | takes m_littlefs
 *  @ret ESP_OK | ESP_ERR_NVS_NOT_FOUND | ESP_ERR_INVALID_SIZE when the stored size differs
 */
esp_err_t sys_storage_get_blob(const char *ns, const char *key, void *out, size_t len);

/** Write a blob of the size storage_format.h declares, and commit it.
 *  @ctx task | blocking | takes m_littlefs | internal-RAM stack: it writes NVS
 */
esp_err_t sys_storage_set_blob(const char *ns, const char *key, const void *data, size_t len);

/** Read one string setting, always leaving a terminator inside cap.
 *  @ctx task | blocking | takes m_littlefs
 *  @ret ESP_OK | ESP_ERR_NVS_NOT_FOUND | ESP_ERR_NVS_INVALID_LENGTH when cap is short
 */
esp_err_t sys_storage_get_str(const char *ns, const char *key, char *out, size_t cap);

/** Write one string setting and commit it.
 *  @ctx task | blocking | takes m_littlefs
 */
esp_err_t sys_storage_set_str(const char *ns, const char *key, const char *value);

/** Drop one key so it reads as absent rather than as an empty value.
 *  @ctx task | blocking | takes m_littlefs
 *  @ret ESP_OK | ESP_ERR_NVS_NOT_FOUND when no such key exists
 */
esp_err_t sys_storage_erase_key(const char *ns, const char *key);

/** The high half of every attendance local_id: above any count kept here or held by the server.
 *  @ctx any | non-blocking | one more per init, more when sys_storage_lift_boot_count moves it
 */
uint32_t sys_storage_boot_count(void);

/** Count on from above a boot number the server holds, unless this boot is that one or later.
 *  @ctx task | blocking | takes m_littlefs | writes NVS and LittleFS only when it lifts
 *  @param highest the highestBoot of the registration answer (KEHOACH 7.3)
 *  @ret ESP_OK, also when the count stays | ESP_ERR_INVALID_STATE until init
 *       | ESP_ERR_INVALID_ARG at UINT32_MAX
 */
esp_err_t sys_storage_lift_boot_count(uint32_t highest);

#define STORAGE_DEVICE_ID_CAP (GEN_TOPIC_DEVICE_ID_MAX + 1)

/** The identity every record and every topic of this kiosk carries.
 *  @ctx task | blocking | takes m_littlefs | device/serial wins over the eFuse
 *  @param cap at least STORAGE_DEVICE_ID_CAP
 *  @ret ESP_OK | ESP_ERR_INVALID_SIZE | ESP_FAIL when the eFuse read fails
 */
esp_err_t sys_storage_device_id(char *out, size_t cap);

/** Replace a file so a power cut leaves either the old bytes or the new ones.
 *  @ctx task | blocking | takes m_littlefs | writes through a temporary
 *  @ret ESP_OK | ESP_FAIL when the rename chain did not complete
 */
esp_err_t sys_storage_write_atomic(const char *path, const void *data, size_t len);

/** Read a whole file into a caller's buffer.
 *  @ctx task | blocking | takes m_littlefs
 *  @param out_len receives the byte count, which may be shorter than cap
 *  @ret ESP_OK | ESP_ERR_NOT_FOUND | ESP_ERR_INVALID_SIZE when cap is too small
 */
esp_err_t sys_storage_read(const char *path, void *buf, size_t cap, size_t *out_len);

/** Read a record file, falling back to its backup when the header is damaged.
 *  @ctx task | blocking | takes m_littlefs (KEHOACH 6.2.6)
 *  @param used_backup set true when the primary copy failed its check
 *  @ret ESP_OK | ESP_ERR_NOT_FOUND when neither copy exists | ESP_ERR_INVALID_CRC when one exists
 *       and fails its check | ESP_ERR_INVALID_SIZE when it outgrows cap | ESP_FAIL on a short read
 */
esp_err_t sys_storage_read_checked(const char *path, uint32_t magic, void *buf, size_t cap,
                                   size_t *out_len, bool *used_backup);

/** The checksum every header and record on flash carries.
 *  @ctx any | non-blocking | callers fill their own header with this
 */
uint32_t sys_storage_crc32(const void *data, size_t len);

/** Append one record and push it to flash immediately.
 *  @ctx task | blocking ~10-20 ms | takes m_littlefs (KEHOACH 6.2.6)
 */
esp_err_t sys_storage_append(const char *path, const void *record, size_t len);

/** Append one attendance record, rotating the log at 256 KB (KEHOACH 6.2.5).
 *  @ctx task | blocking ~10-20 ms | takes m_littlefs
 *  @ret ESP_OK | ESP_ERR_NO_MEM once every log file name is spent
 */
esp_err_t sys_storage_attend_append(const storage_attend_record_t *record);

/** How far the uplink has got, or the start of the log when nothing has synced.
 *  @ctx task | blocking | takes m_littlefs
 */
esp_err_t sys_storage_attend_cursor_get(storage_cursor_t *out);

/** Move the cursor and drop the log files it has left behind.
 *  @ctx task | blocking | takes m_littlefs | only an acked record moves it
 *  @ret ESP_OK | ESP_ERR_INVALID_ARG when the offset misses the record grid
 */
esp_err_t sys_storage_attend_cursor_set(const storage_cursor_t *cursor);

/** How many records the cursor has not passed yet.
 *  @ctx task | blocking | takes m_littlefs | one stat per log file, no reads
 */
esp_err_t sys_storage_attend_pending(uint32_t *out);

/** Read the record a cursor points at and hand back the cursor after it.
 *  @ctx task | blocking | takes m_littlefs
 *  @param next untouched unless a record is returned
 *  @ret ESP_OK | ESP_ERR_NOT_FOUND when the log holds nothing past this point
 *       | the read error of a record that would not come off flash, nothing skipped
 */
esp_err_t sys_storage_attend_read(const storage_cursor_t *at, storage_attend_record_t *out,
                                  storage_cursor_t *next);

/** One spoken name under STORAGE_VOICE_DIR (KEHOACH 7.8). */
typedef struct {
    uint32_t employee_id;
    char hash[STORAGE_VOICE_HASH_CHARS + 1];  // leading hex of its sha256
    uint32_t bytes;
} storage_voice_t;

/** List the name clips on flash.
 *  @ctx task | blocking | takes m_littlefs
 *  @param count receives how many there are, which may be more than cap holds
 */
esp_err_t sys_storage_voice_list(storage_voice_t *out, size_t cap, size_t *count);

/** Keep a person's name clip in place of any older one of theirs.
 *  @ctx task | blocking | takes m_littlefs | hash is STORAGE_VOICE_HASH_CHARS lower-case hex
 *  @ret ESP_OK | ESP_ERR_NO_MEM past STORAGE_VOICE_CAP_BYTES | ESP_ERR_INVALID_ARG | ESP_FAIL
 */
esp_err_t sys_storage_voice_put(uint32_t employee_id, const char *hash, const void *wav, size_t len);

/** Drop a person's name clip; a person with none is not an error.
 *  @ctx task | blocking | takes m_littlefs
 */
esp_err_t sys_storage_voice_drop(uint32_t employee_id);

/** Read a person's name clip into a caller's buffer.
 *  @ctx task | blocking | takes m_littlefs
 *  @ret ESP_OK | ESP_ERR_NOT_FOUND | ESP_ERR_INVALID_SIZE when cap is too small
 */
esp_err_t sys_storage_voice_read(uint32_t employee_id, void *buf, size_t cap, size_t *out_len);

/** Map the models partition and hand back its header.
 *  @ctx task | blocking | the mapping lives until reboot
 *  @ret ESP_OK | ESP_ERR_NOT_FOUND when the partition holds no image
 *       | ESP_ERR_INVALID_CRC on a damaged header or an unknown format_ver
 */
esp_err_t sys_storage_models_open(const storage_models_header_t **header);

/** Which of the two model partitions this boot mapped (KEHOACH 6.2.2), the same after an
 *  activate or a revert that only names the next boot's.
 *  @ctx task | non-blocking once mapped, until then an NVS read under m_littlefs | 0 until a
 *       staged image has taken over
 */
uint8_t sys_storage_models_slot(void);

/** How much a staged image may take, so a caller can refuse one on arithmetic.
 *  @ctx task | as sys_storage_models_slot | 0 when the spare partition is missing
 */
size_t sys_storage_models_slot_bytes(void);

/** Erase the slot this boot is not using and open it for a fresh image.
 *  @ctx task | blocking, erasing the slot takes seconds | one stage at a time
 *  @ret ESP_OK | ESP_ERR_INVALID_SIZE past the slot | ESP_ERR_INVALID_STATE
 */
esp_err_t sys_storage_models_stage_begin(size_t size_bytes);

/** Append to the staged slot.
 *  @ctx task | blocking | ESP_ERR_INVALID_SIZE past the staged length
 */
esp_err_t sys_storage_models_stage_write(const void *data, size_t len);

/** Close the staged slot and read its header back off the flash.
 *  @ctx task | blocking | the slot stays inactive either way
 *  @ret ESP_OK | ESP_ERR_INVALID_SIZE when short | ESP_ERR_INVALID_CRC
 */
esp_err_t sys_storage_models_stage_end(void);

/** Give up on a stage, leaving the running slot untouched.
 *  @ctx task | non-blocking
 */
esp_err_t sys_storage_models_stage_abort(void);

/** Point the next boot at the staged slot.
 *  @ctx task | blocking | takes effect on reboot, nothing is remapped here
 */
esp_err_t sys_storage_models_activate(void);

/** Whether a slot holds a whole models image, read off the flash without mapping it.
 *  @ctx task | blocking
 *  @ret ESP_OK | ESP_ERR_NOT_FOUND for no such slot or no image | ESP_ERR_INVALID_CRC
 */
esp_err_t sys_storage_models_check(uint8_t slot);

/** Put the previous slot back, for a boot that could not load what it found.
 *  @ctx task | blocking | takes effect on the next boot (KEHOACH 6.2.2)
 */
esp_err_t sys_storage_models_revert(void);

/** Find one model inside the mapped partition by its packed name.
 *  @ctx any | non-blocking | valid only after sys_storage_models_open
 *  @param arena_hint_bytes the arena this model runs in, 0 when unmeasured; may be NULL
 *  @ret ESP_OK | ESP_ERR_NOT_FOUND when no entry carries that name
 *       | ESP_ERR_INVALID_SIZE when the entry lies outside the image or is neither .tflite nor .espdl
 */
esp_err_t sys_storage_model_find(const char *name, const void **data, size_t *size,
                                 uint32_t *arena_hint_bytes);

#ifdef __cplusplus
}
#endif
