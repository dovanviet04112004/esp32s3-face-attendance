#include "svc_voice.h"

#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "cJSON.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "mbedtls/md.h"
#include "net_provision.h"
#include "sdkconfig.h"
#include "sys_storage.h"

static const char *TAG = "svc_voice";

#define LIST_PATH "/devices/me/voices"
#define CLIP_PATH_FMT LIST_PATH "/%" PRIu32
#define PATH_CAP 48
#define BODY_CAP (STORAGE_SOUND_CAP_BYTES + 1)  // a clip at the cap and the NUL a fetch adds
#define WANTED_MAX 256
#define HELD_MAX 128
#define SHA256_HEX_LEN (2 * STORAGE_SHA256_LEN)
#define HTTP_OK 200
#define HTTP_UNAUTHORIZED 401
#define PAUSE_MS 1000                      // IDLE0 runs between two TLS handshakes (KEHOACH 7.8)

typedef struct {
    uint32_t employee_id;
    uint32_t bytes;
    uint8_t sha256[STORAGE_SHA256_LEN];
    char hash[STORAGE_VOICE_HASH_CHARS + 1];
} wanted_t;

static uint8_t *s_body;
static wanted_t *s_wanted;
static storage_voice_t *s_held;

static bool buffers(void)
{
    if (s_body == NULL) {
        s_body = heap_caps_malloc(BODY_CAP, MALLOC_CAP_SPIRAM);
    }
    if (s_wanted == NULL) {
        s_wanted = heap_caps_calloc(WANTED_MAX, sizeof(*s_wanted), MALLOC_CAP_SPIRAM);
    }
    if (s_held == NULL) {
        s_held = heap_caps_calloc(HELD_MAX, sizeof(*s_held), MALLOC_CAP_SPIRAM);
    }
    return s_body != NULL && s_wanted != NULL && s_held != NULL;
}

static int hex_digit(char c)
{
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    return (c >= 'a' && c <= 'f') ? c - 'a' + 10 : -1;
}

static bool read_sha256(const char *hex, uint8_t *out)
{
    if (strlen(hex) != SHA256_HEX_LEN) {
        return false;
    }
    for (size_t i = 0; i < STORAGE_SHA256_LEN; ++i) {
        const int hi = hex_digit(hex[2 * i]);
        const int lo = hex_digit(hex[2 * i + 1]);
        if (hi < 0 || lo < 0) {
            return false;
        }
        out[i] = (uint8_t)(hi << 4 | lo);
    }
    return true;
}

static bool read_entry(const cJSON *item, wanted_t *out)
{
    const cJSON *id = cJSON_GetObjectItemCaseSensitive(item, "employeeId");
    const cJSON *sha = cJSON_GetObjectItemCaseSensitive(item, "sha256");
    const cJSON *bytes = cJSON_GetObjectItemCaseSensitive(item, "bytes");
    if (!cJSON_IsNumber(id) || id->valuedouble < 1 || id->valuedouble > UINT32_MAX ||
        !cJSON_IsNumber(bytes) || bytes->valuedouble < 1 ||
        bytes->valuedouble > STORAGE_SOUND_CAP_BYTES || !cJSON_IsString(sha) ||
        !read_sha256(sha->valuestring, out->sha256)) {
        return false;
    }
    out->employee_id = (uint32_t)id->valuedouble;
    out->bytes = (uint32_t)bytes->valuedouble;
    memcpy(out->hash, sha->valuestring, STORAGE_VOICE_HASH_CHARS);
    out->hash[STORAGE_VOICE_HASH_CHARS] = '\0';
    return true;
}

static bool read_list(size_t len, size_t *count)
{
    *count = 0;
    // A node per field: every one goes to PSRAM, internal RAM stays with the models (KEHOACH 6.3).
    heap_caps_malloc_extmem_enable(0);
    cJSON *root = cJSON_ParseWithLength((const char *)s_body, len);
    const bool listed = cJSON_IsArray(root);
    const cJSON *item = NULL;
    cJSON_ArrayForEach(item, root)
    {
        if (*count == WANTED_MAX) {
            ESP_LOGW(TAG, "list holds more than %d names, the rest wait", WANTED_MAX);
            break;
        }
        if (read_entry(item, &s_wanted[*count])) {
            ++*count;
        }
    }
    cJSON_Delete(root);
    heap_caps_malloc_extmem_enable(CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL);
    return listed;
}

static const wanted_t *wanted_of(uint32_t employee_id, size_t count)
{
    for (size_t i = 0; i < count; ++i) {
        if (s_wanted[i].employee_id == employee_id) {
            return &s_wanted[i];
        }
    }
    return NULL;
}

static const storage_voice_t *held_of(uint32_t employee_id, size_t count)
{
    for (size_t i = 0; i < count; ++i) {
        if (s_held[i].employee_id == employee_id) {
            return &s_held[i];
        }
    }
    return NULL;
}

// ESP_FAIL means the link went, which ends the pass; any other refusal costs one name.
static esp_err_t take_clip(const wanted_t *want)
{
    char path[PATH_CAP];
    snprintf(path, sizeof(path), CLIP_PATH_FMT, want->employee_id);
    size_t len = 0;
    int status = 0;
    const esp_err_t got = net_provision_fetch(path, s_body, BODY_CAP, &len, &status);
    vTaskDelay(pdMS_TO_TICKS(PAUSE_MS));
    if (got != ESP_OK && got != ESP_ERR_INVALID_SIZE) {
        return ESP_FAIL;
    }
    if (status == HTTP_UNAUTHORIZED) {
        return ESP_ERR_INVALID_STATE;
    }
    uint8_t digest[STORAGE_SHA256_LEN];
    if (got != ESP_OK || status != HTTP_OK || len != want->bytes ||
        mbedtls_md(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), s_body, len, digest) != 0 ||
        memcmp(digest, want->sha256, sizeof(digest)) != 0) {
        ESP_LOGW(TAG, "clip of %" PRIu32 " refused: status %d, %u bytes", want->employee_id,
                 status, (unsigned)len);
        return ESP_ERR_INVALID_RESPONSE;
    }
    const esp_err_t kept = sys_storage_voice_put(want->employee_id, want->hash, s_body, len);
    if (kept == ESP_ERR_NO_MEM) {
        ESP_LOGW(TAG, "voice/ is full, %" PRIu32 " keeps the thank-you", want->employee_id);
    }
    return kept;
}

esp_err_t svc_voice_sync(void)
{
    if (!buffers()) {
        return ESP_ERR_NO_MEM;
    }
    size_t len = 0;
    int status = 0;
    const esp_err_t asked = net_provision_fetch(LIST_PATH, s_body, BODY_CAP, &len, &status);
    vTaskDelay(pdMS_TO_TICKS(PAUSE_MS));
    if (asked == ESP_ERR_NOT_FOUND) {
        return asked;
    }
    if (asked == ESP_OK && status == HTTP_UNAUTHORIZED) {
        return ESP_ERR_INVALID_STATE;
    }
    size_t wanted = 0;
    if (asked != ESP_OK || status != HTTP_OK || !read_list(len, &wanted)) {
        ESP_LOGW(TAG, "list: %s, status %d", esp_err_to_name(asked), status);
        return ESP_FAIL;
    }
    size_t held = 0;
    const esp_err_t listed = sys_storage_voice_list(s_held, HELD_MAX, &held);
    if (listed != ESP_OK) {
        return listed;
    }
    held = held < HELD_MAX ? held : HELD_MAX;
    size_t dropped = 0;
    for (size_t i = 0; i < held; ++i) {
        const wanted_t *want = wanted_of(s_held[i].employee_id, wanted);
        const bool stale = want == NULL || strcmp(want->hash, s_held[i].hash) != 0;
        if (stale && sys_storage_voice_drop(s_held[i].employee_id) == ESP_OK) {
            ++dropped;
        }
    }
    size_t kept = 0;
    size_t fetched = 0;
    size_t missed = 0;
    for (size_t i = 0; i < wanted; ++i) {
        const storage_voice_t *have = held_of(s_wanted[i].employee_id, held);
        if (have != NULL && strcmp(have->hash, s_wanted[i].hash) == 0) {
            ++kept;
            continue;
        }
        const esp_err_t took = take_clip(&s_wanted[i]);
        if (took == ESP_ERR_INVALID_STATE || took == ESP_FAIL) {
            ESP_LOGW(TAG, "pass stopped at %" PRIu32 ": %s", s_wanted[i].employee_id,
                     esp_err_to_name(took));
            return took;
        }
        if (took == ESP_OK) {
            ++fetched;
        } else {
            ++missed;
        }
    }
    ESP_LOGI(TAG, "%u listed: %u kept, %u fetched, %u dropped, %u missed", (unsigned)wanted,
             (unsigned)kept, (unsigned)fetched, (unsigned)dropped, (unsigned)missed);
    return ESP_OK;
}
