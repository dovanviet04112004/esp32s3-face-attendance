#include "app_tasks.h"

#include <inttypes.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

#include "ai_engine.h"
#include "app_boot.h"
#include "app_config.h"
#include "app_events.h"
#include "app_wiring.h"
#include "drv_audio.h"
#include "drv_camera.h"
#include "drv_lcd.h"
#include "drv_tof.h"
#include "drv_touch.h"
#include "esp_heap_caps.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "net_mqtt.h"
#include "net_ota.h"
#include "net_provision.h"
#include "net_wifi.h"
#include "storage_format.h"
#include "svc_attendance.h"
#include "svc_facedb.h"
#include "svc_sync.h"
#include "gen_payload.h"
#include "mbedtls/base64.h"
#include "svc_vision.h"
#include "svc_voice.h"
#include "sys_storage.h"
#include "sys_time.h"
#include "ui_kiosk.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "app_tasks";

// What frame the pipeline is holding, so its observer can stamp the boxes.
static int s_seen_width;
static int s_seen_height;
static _Atomic int64_t s_awake_at_ms;
static _Atomic uint32_t s_gate_mm;
static _Atomic int64_t s_roster_at_ms;   // esp_timer ms of the last roster op applied

// Nobody in front means no model runs at all, which is where most of the
// energy goes (KEHOACH 3 layer 5).
static const char *_Atomic s_awake_by = "boot";

static void stay_awake(const char *why)
{
    atomic_store(&s_awake_by, why);
    atomic_store(&s_awake_at_ms, esp_timer_get_time() / 1000);
}

// Elapsed time only, so the clock sntp steps must not be the one asked.
static int64_t asleep_for_ms(void)
{
    return esp_timer_get_time() / 1000 - atomic_load(&s_awake_at_ms);
}

typedef enum { REST_NONE, REST_ALL } rest_t;

#define CAM_TASK_CORE 0
#define CAM_TASK_PRIORITY 7
#define CAM_TASK_STACK_BYTES 4096
#define RATE_WINDOW_FRAMES 60
#define COVER_WAIT_MS 70
#define CAMERA_STALL_MS 1000
#define TOF_TASK_CORE 0
#define TOF_TASK_PRIORITY 6
#define TOF_TASK_STACK_BYTES 3072
#define TOF_POLL_MS 100
#define PRESENCE_WAIT_MS 50
#define SOUND_WAIT_MS 20
#define REST_ALL_MS 60000
#define REST_POLL_MS 40
#define SCREEN_DIM_PERCENT 0
#define TOF_SETTLE_POLLS 5
#define PRESENCE_HYSTERESIS_MM 60
#define PRESENCE_AWAY_SAMPLES 5
#define AI_TASK_CORE 1
#define AI_TASK_PRIORITY 5
#define AI_TASK_STACK_BYTES 8192
#define FRAME_WAIT_MS 2000
#define RESULT_WAIT_MS 100
#define ATTEND_TASK_CORE 0
#define ATTEND_TASK_PRIORITY 4
#define ATTEND_TASK_STACK_BYTES 4096
#define ATTEND_TICK_MS 200
#define SETTINGS_REFRESH_MS 3000
#define SYNC_TASK_CORE 0
#define SYNC_TASK_PRIORITY 2
#define SYNC_TASK_STACK_BYTES 5120
#define SYNC_POLL_MS 5000
#define SYNC_REPORT_BATCHES 8
#define HEARTBEAT_PAYLOAD_CAP 512 // every heartbeat field at its schema maximum
#define NVS_MODEL_VERSION "version"
#define EMBEDDING_VERSION_CAP 33
#define EVENT_PAYLOAD_CAP 384
#define CMD_SEEN_RING 8
#define SYNC_TICK_MS 250
#define OPEN_DOOR_DEFAULT_MS 3000
#define REBOOT_DRAIN_MS 400
#define WIFI_JOIN_WAIT_MS 12000
#define ENROLL_REPORT_CAP 1280            // a 31-byte name escaped to 186 still fits
#define ENROL_SAMPLES 3
#define ROSTER_OFFER_WAIT_MS 200
#define ROSTER_TAKE_WAIT_MS 3000          // past one table save, short of the ack wait
#define ROSTER_WIPE_WAIT_MS 2000
#define REPORTS_PER_DRAIN 6               // two sessions of ENROL_SAMPLES
#define EVENT_FAULT_GAP_MS 60000
#define EVENT_PERSON_GAP_MS 2000
#define CLOCK_WAIT_ONLINE_MS 600000       // ten minutes of broker link, KEHOACH 4.5
#define NET_TASK_CORE 0
#define OTA_TASK_CORE 0
#define OTA_TASK_PRIORITY 3
#define OTA_TASK_STACK_BYTES 8192
#define OTA_SETTLE_MS 30000
#define OTA_REBOOT_WAIT_MS 1500
#define TICKET_POLL_MS 1000
#define TICKET_RECHECK_MS 60000
#define RENEW_LOOK_MS 60000
#define VOICE_ROSTER_SETTLE_MS 30000      // KEHOACH 7.8: a burst of roster ops is one pass
#define VOICE_SYNC_EVERY_MS 3600000
#define VOICE_FIRST_PASS_MS 60000
#define CLOCK_PROBE_GRACE_MS 60000        // sntp answers well inside it where it can
#define CLOCK_PROBE_EVERY_MS 86400000     // the api's clock, read again daily
#define NET_TASK_PRIORITY 3
#define NET_TASK_STACK_BYTES 4096
#define JOIN_WAIT_MS 30000
#define SNTP_HOST_CAP 64
#define NVS_SNTP_HOST "sntp_host"
#define TOUCH_TASK_CORE 0
#define TOUCH_TASK_PRIORITY 5
#define TOUCH_TASK_STACK_BYTES 3072
#define TOUCH_POLL_MS 20
#define TOUCH_IDLE_WAIT_MS 1000
#define TOUCH_POINTS 1
#define TOUCH_FAILS_TO_RESET 5            // failed reads in a row that reset the controller
#define TOUCH_RESET_GAP_MS 2000
#define TOF_QUIET_RESET_MS 2000           // no sample for this long resets the sensor
#define UI_TASK_CORE 0
#define UI_TASK_PRIORITY 4
#define UI_TASK_STACK_BYTES 4096
#define UI_TICK_MS 20
#define UI_REST_TICK_MS 200
#define AUDIO_TASK_CORE 0
#define AUDIO_TASK_PRIORITY 6
#define AUDIO_TASK_STACK_BYTES 4096
#define WAV_HEADER_MIN 44
#define WAV_FMT_MIN 16                    // PCM fmt body: format, channels, rate, rates, align, bits
#define WAV_FORMAT_PCM 1
#define WAV_BITS 16
#define NAME_GAP_SAMPLES (DRV_AUDIO_SAMPLE_HZ * 60 / 1000)  // between "hello" and the name
#define HELLO_TAIL_SAMPLES (DRV_AUDIO_SAMPLE_HZ * 40 / 1000) // the last syllable dying away
#define NAME_LEAD_SAMPLES (DRV_AUDIO_SAMPLE_HZ * 10 / 1000)
#define QUIET_LEVEL 164                   // -40 dB under the clips' half-scale peak
#define NVS_OTA_TO "ota_to"

// ota_task sets it, then queues the report; sync_task reads it as it sends one.
static char s_ota_release[sizeof(((ota_manifest_t *)0)->release_id)];

// A screen that covers the panel and the enrolment screen both hold the kiosk
// open, and neither of them is a wake source (KEHOACH 5.4).
static rest_t rest_level(void)
{
    if (ui_kiosk_screen_covers() || ui_kiosk_enrolling() || ui_kiosk_update_covers()) {
        return REST_NONE;
    }
    return asleep_for_ms() > REST_ALL_MS ? REST_ALL : REST_NONE;
}

static void report_rate(int frames, int64_t elapsed_us)
{
    const int mfps = elapsed_us > 0 ? (int)((int64_t)frames * 1000000000 / elapsed_us) : 0;
    int level = 0, exposure_lines = 0, gain16 = 0;
    drv_camera_exposure_state(&level, &exposure_lines, &gain16);
    ESP_LOGI(TAG, "preview %d.%03d fps, blit %" PRIu32 " us, level %d, exposure %d lines, gain %d/16",
             mfps / 1000, mfps % 1000, drv_lcd_blit_us(), level, exposure_lines, gain16);
}

// A broken sensor repeats, a person does not: one fault every minute is enough
// to show it is stuck, while two spoof tries five seconds apart are two tries.
static int64_t event_gap_ms(int type)
{
    // Pressing Update again and failing again is a second failure, not a copy of the first (KEHOACH 7.7).
    if (type == DEVICE_EVENT_TYPE_OTA_FAILED || type == DEVICE_EVENT_TYPE_OTA_ROLLED_BACK) {
        return 0;
    }
    return type == DEVICE_EVENT_TYPE_SPOOF_DETECTED || type == DEVICE_EVENT_TYPE_UNKNOWN_FACE
               ? EVENT_PERSON_GAP_MS
               : EVENT_FAULT_GAP_MS;
}

// The valve sits with the producer so one stuck sensor never fills the queue.
static void note_event(const app_event_t *event)
{
    static int64_t last_ms[DEVICE_EVENT_TYPE_COUNT];
    const app_wiring_t *wiring = app_wiring();
    if (wiring == NULL || event->type < 0 || event->type >= DEVICE_EVENT_TYPE_COUNT) {
        return;
    }
    const int64_t now_ms = esp_timer_get_time() / 1000;
    if (last_ms[event->type] != 0 && now_ms - last_ms[event->type] < event_gap_ms(event->type)) {
        return;
    }
    last_ms[event->type] = now_ms;
    if (xQueueSend(wiring->events, event, 0) != pdTRUE) {
        ESP_LOGW(TAG, "event %d dropped, queue full", event->type);
    }
}

// A refused face is a fact the server wants, and the score that refused it is
// the only way to tell a photograph from a bad frame.
static void note_verdict(const svc_vision_result_t *result)
{
    app_event_t event = { 0 };
    if (result->kind == SVC_VISION_SPOOF) {
        event.type = DEVICE_EVENT_TYPE_SPOOF_DETECTED;
        event.severity = DEVICE_EVENT_SEVERITY_WARN;
        event.liveness = result->live_score;
        event.has_liveness = true;
        strlcpy(event.note, result->smooth ? "surface below the floor" : "liveness below the floor",
                sizeof(event.note));
    } else if (result->kind == SVC_VISION_UNKNOWN) {
        event.type = DEVICE_EVENT_TYPE_UNKNOWN_FACE;
        event.severity = DEVICE_EVENT_SEVERITY_INFO;
        strlcpy(event.note, "no template close enough", sizeof(event.note));
    } else {
        return;
    }
    note_event(&event);
}

static void note_fault(int type, esp_err_t err, const char *note)
{
    app_event_t event = { 0 };
    event.type = type;
    event.severity = DEVICE_EVENT_SEVERITY_ERROR;
    event.error_code = (int32_t)err;
    event.has_error = true;
    strlcpy(event.note, note, sizeof(event.note));
    note_event(&event);
}

// Same code for a dead ticket and a silent api, so ota_task asks api to tell them apart (KEHOACH 7.3).
static void on_broker_refused(void *ctx)
{
    (void)ctx;
    const app_wiring_t *wiring = app_wiring();
    if (wiring != NULL) {
        xEventGroupSetBits(wiring->flags, APP_EG_BROKER_REFUSED);
    }
}

static void on_broker_state(bool up, void *ctx)
{
    (void)ctx;
    const app_wiring_t *wiring = app_wiring();
    if (wiring == NULL) {
        return;
    }
    svc_attendance_set_link(up);
    if (up) {
        xEventGroupSetBits(wiring->flags, APP_EG_MQTT_OK);
    } else {
        xEventGroupClearBits(wiring->flags, APP_EG_MQTT_OK);
    }
}

static_assert(ROSTER_TAKE_WAIT_MS < CONFIG_SYNC_ACK_TIMEOUT_MS, "a full roster queue outwaits an ack");

// The table's model, which app_boot ties to the running one: a template of another
// model is refused rather than compared across models (KEHOACH 7.5).
static void embedding_version(char *out, size_t cap)
{
    uint8_t tag[STORAGE_MODEL_TAG_LEN];
    if (svc_facedb_model_tag(tag) != ESP_OK) {
        strlcpy(out, "none", cap);
        return;
    }
    snprintf(out, cap, "recog-%02x%02x%02x%02x%02x%02x%02x%02x", tag[0], tag[1], tag[2], tag[3],
             tag[4], tag[5], tag[6], tag[7]);
}

static uint32_t roster_version(void)
{
    uint32_t version = 0;
    sys_storage_get_u32(STORAGE_NS_DEVICE, STORAGE_KEY_ROSTER_VER, &version);
    return version;
}

// A server name runs to 64 characters and a record holds 31 bytes: the cut lands on a whole
// character and says so with an ellipsis, rather than leaving half a letter.
static void keep_name(char *out, size_t cap, const char *in)
{
    static const char kEllipsis[] = "\xE2\x80\xA6";
    const size_t len = strlen(in);
    if (len < cap) {
        memcpy(out, in, len + 1);
        return;
    }
    size_t end = cap - sizeof(kEllipsis);
    while (end > 0 && ((unsigned char)in[end] & 0xC0u) == 0x80u) {
        --end;
    }
    memcpy(out, in, end);
    memcpy(out + end, kEllipsis, sizeof(kEllipsis));
}

// Comparing across models is worse than refusing, and sync_task counts the refusal (KEHOACH 7.5).
static app_roster_refusal_t decode_embedding(const enroll_payload_t *wire, app_roster_t *op)
{
    char mine[EMBEDDING_VERSION_CAP] = { 0 };
    embedding_version(mine, sizeof(mine));
    if (strcmp(mine, wire->embedding_version) != 0) {
        return APP_ROSTER_OTHER_MODEL;
    }
    size_t got = 0;
    if (mbedtls_base64_decode((unsigned char *)op->embedding, sizeof(op->embedding), &got,
                              (const unsigned char *)wire->embedding,
                              strlen(wire->embedding)) != 0 ||
        got != sizeof(op->embedding)) {
        ESP_LOGW(TAG, "roster embedding is %u bytes, want %u", (unsigned)got,
                 (unsigned)sizeof(op->embedding));
        return APP_ROSTER_BAD_EMBEDDING;
    }
    return APP_ROSTER_USABLE;
}

static void take_roster_push(const char *payload, size_t len)
{
    cJSON *root = cJSON_ParseWithLength(payload, len);
    enroll_payload_t wire = { 0 };
    const bool understood = root != NULL && enroll_payload_from_json(root, &wire);
    cJSON_Delete(root);
    if (!understood) {
        ESP_LOGW(TAG, "roster push does not match the schema, dropped");
        return;
    }
    app_roster_t op = { 0 };
    op.op = wire.op;
    op.employee_id = wire.employee_id;
    op.template_idx = wire.template_idx;
    op.quality = wire.has_quality ? wire.quality : 0;
    op.scale = wire.scale;
    op.updated_at = wire.updated_at;
    op.roster_version = (uint32_t)wire.roster_version;
    op.has_roster_version = wire.has_roster_version;
    if (wire.has_full_name) {
        keep_name(op.name, sizeof(op.name), wire.full_name);
    }
    if (wire.op == ENROLL_PAYLOAD_OP_UPSERT) {
        op.refusal = (uint8_t)decode_embedding(&wire, &op);
    }
    const app_wiring_t *wiring = app_wiring();
    // The queue holds a whole resync, so waiting out sync_task beats a gap (KEHOACH 9.23).
    if (wiring == NULL ||
        xQueueSend(wiring->roster, &op, pdMS_TO_TICKS(ROSTER_TAKE_WAIT_MS)) != pdTRUE) {
        ESP_LOGE(TAG, "roster op for %" PRIu32 " dropped, queue full", op.employee_id);
    }
}

// Same rule as a command: the callback parses and hands over, because pulling a
// firmware image takes tens of seconds and this task carries the whole link.
static void take_ota_offer(const char *payload, size_t len)
{
    cJSON *root = cJSON_ParseWithLength(payload, len);
    ota_manifest_t offer = { 0 };
    const bool understood = root != NULL && ota_manifest_from_json(root, &offer);
    cJSON_Delete(root);
    if (!understood) {
        ESP_LOGW(TAG, "ota manifest does not match the schema, dropped");
        return;
    }
    const app_wiring_t *wiring = app_wiring();
    if (wiring == NULL || xQueueSend(wiring->ota, &offer, 0) != pdTRUE) {
        ESP_LOGW(TAG, "ota offer %s dropped, one is already in hand", offer.release_id);
    }
}

// Runs on the esp-mqtt task, which carries the whole link: parse here, act in sync_task.
static void on_broker_message(gen_topic_id_t topic, const char *payload, size_t len, void *ctx)
{
    (void)ctx;
    if (topic == GEN_TOPIC_ENROLL) {
        take_roster_push(payload, len);
        return;
    }
    if (topic == GEN_TOPIC_OTA) {
        take_ota_offer(payload, len);
        return;
    }
    if (topic != GEN_TOPIC_CMD) {
        ESP_LOGI(TAG, "topic %d, %u bytes, nothing consumes it yet", (int)topic, (unsigned)len);
        return;
    }
    cJSON *root = cJSON_ParseWithLength(payload, len);
    device_command_t cmd = { 0 };
    const bool understood = root != NULL && device_command_from_json(root, &cmd);
    cJSON_Delete(root);
    if (!understood) {
        ESP_LOGW(TAG, "command does not match the schema, dropped");
        return;
    }
    const app_wiring_t *wiring = app_wiring();
    if (wiring == NULL || xQueueSend(wiring->commands, &cmd, 0) != pdTRUE) {
        ESP_LOGE(TAG, "command %s dropped, queue full", cmd.cmd_id);
    }
}

static void start_broker(void)
{
    const net_mqtt_config_t broker = {
        .on_state = on_broker_state,
        .on_message = on_broker_message,
        .on_refused = on_broker_refused,
    };
    const esp_err_t link = net_mqtt_start(&broker);
    if (link != ESP_OK) {
        ESP_LOGW(TAG, "no broker: %s", esp_err_to_name(link));
    }
}

// A build that cannot state its own MAJOR.MINOR.PATCH cannot claim it meets a
// minimum, so an unparseable version fails the test (KEHOACH 6.2.2).
static bool fw_at_least(const char *wanted)
{
    const esp_app_desc_t *app = esp_app_get_description();
    unsigned mine[3] = { 0 };
    unsigned theirs[3] = { 0 };
    if (app == NULL || sscanf(app->version, "%u.%u.%u", &mine[0], &mine[1], &mine[2]) != 3 ||
        sscanf(wanted, "%u.%u.%u", &theirs[0], &theirs[1], &theirs[2]) != 3) {
        return false;
    }
    for (int i = 0; i < 3; ++i) {
        if (mine[i] != theirs[i]) {
            return mine[i] > theirs[i];
        }
    }
    return true;
}

// A key present but empty is the same as absent, so the fallback wins (KEHOACH 6.2.1).
static void sntp_host(char *out, size_t cap)
{
    if (sys_storage_get_str(STORAGE_NS_DEVICE, NVS_SNTP_HOST, out, cap) != ESP_OK ||
        out[0] == '\0') {
        strlcpy(out, CONFIG_APP_SNTP_DEFAULT_HOST, cap);
    }
}

// One shot: the clock needs a netif, so the wait belongs off app_main and the
// task leaves once the correction is under way.
static void net_task(void *arg)
{
    (void)arg;
    // A fresh kiosk gets its wifi from the installer on the screen, often long after boot (KEHOACH 7.3).
    for (bool told = false; net_wifi_wait_connected(JOIN_WAIT_MS) != ESP_OK; told = true) {
        if (!told) {
            ESP_LOGW(TAG, "no link in %d ms, clock stays on the rtc until one comes", JOIN_WAIT_MS);
        }
    }
    const app_wiring_t *wiring = app_wiring();
    xEventGroupSetBits(wiring->flags, APP_EG_WIFI_OK);
    // No login means no broker yet: ota_task fetches the ticket first (KEHOACH 7.3).
    if (net_mqtt_login() == NET_MQTT_LOGIN_NONE) {
        xEventGroupSetBits(wiring->flags, APP_EG_NEED_TICKET);
    } else {
        start_broker();
    }
    char host[SNTP_HOST_CAP] = { 0 };
    sntp_host(host, sizeof(host));
    const esp_err_t sync = sys_time_sync_start(host);
    ESP_LOGI(TAG, "sntp against %s: %s", host, esp_err_to_name(sync));
    vTaskDelete(NULL);
}

// Until OTA writes model/version the image's own digest is the honest answer:
// the header crc covers all three model hashes (KEHOACH 7.7).
static void model_version(char *out, size_t cap)
{
    if (sys_storage_get_str(STORAGE_NS_MODEL, NVS_MODEL_VERSION, out, cap) == ESP_OK &&
        out[0] != '\0') {
        return;
    }
    const storage_models_header_t *header = NULL;
    if (sys_storage_models_open(&header) == ESP_OK && header != NULL) {
        snprintf(out, cap, "img-%08" PRIx32, header->crc32);
        return;
    }
    strlcpy(out, "none", cap);
}

static void publish_heartbeat(void)
{
    heartbeat_t beat = { 0 };
    if (sys_storage_device_id(beat.device_id, sizeof(beat.device_id)) != ESP_OK) {
        return;
    }
    model_version(beat.model_version, sizeof(beat.model_version));
    const esp_app_desc_t *app = esp_app_get_description();
    strlcpy(beat.fw_version, app != NULL ? app->version : "", sizeof(beat.fw_version));
    beat.ts = sys_time_now_ms();
    beat.uptime_seconds = esp_timer_get_time() / 1000000;

    int rssi = 0;
    beat.has_rssi_dbm = net_wifi_rssi_dbm(&rssi) == ESP_OK;
    beat.rssi_dbm = rssi;
    beat.heap_free_bytes = (int64_t)heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    beat.heap_min_free_bytes = (int64_t)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL);
    beat.psram_free_bytes = (int64_t)heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    beat.has_heap_free_bytes = true;
    beat.has_heap_min_free_bytes = true;
    beat.has_psram_free_bytes = true;
    uint32_t pending = 0;
    beat.has_pending_uplink_count = sys_storage_attend_pending(&pending) == ESP_OK;
    beat.pending_uplink_count = pending;
    uint32_t slot = 0;
    beat.has_active_slot = sys_storage_get_u32(STORAGE_NS_MODEL, STORAGE_KEY_ACTIVE_SLOT, &slot) == ESP_OK;
    beat.active_slot = (uint8_t)slot;
    beat.boot_count = sys_storage_boot_count();
    beat.has_boot_count = true;
    beat.roster_version = roster_version();
    beat.has_roster_version = true;
    embedding_version(beat.embedding_version, sizeof(beat.embedding_version));
    beat.has_embedding_version = true;
    beat.on_trial = net_ota_on_trial();
    beat.has_on_trial = true;

    cJSON *root = heartbeat_to_json(&beat);
    if (root == NULL) {
        return;
    }
    // PSRAM, not the stack: sync_task's 5 KB has no measured room for half a kilobyte more.
    char *payload = heap_caps_malloc(HEARTBEAT_PAYLOAD_CAP, MALLOC_CAP_SPIRAM);
    const bool printed = payload != NULL && cJSON_PrintPreallocated(root, payload, HEARTBEAT_PAYLOAD_CAP, 0);
    cJSON_Delete(root);
    if (!printed) {
        ESP_LOGW(TAG, "heartbeat will not fit %d B", HEARTBEAT_PAYLOAD_CAP);
        heap_caps_free(payload);
        return;
    }
    // QoS 0 carries no ack, so this returns as soon as the packet is queued.
    net_mqtt_publish(GEN_TOPIC_HEARTBEAT, payload, strlen(payload), 0);
    heap_caps_free(payload);
}

static _Atomic uint32_t s_event_count;

static void send_event(const app_event_t *from, const char *cmd_id)
{
    device_event_t event = { 0 };
    if (sys_storage_device_id(event.device_id, sizeof(event.device_id)) != ESP_OK) {
        return;
    }
    // The shape of local_id, so no reboot or lost NVS reuses a number (KEHOACH 4.6).
    const uint32_t nth = atomic_fetch_add(&s_event_count, 1) + 1;
    event.seq = (int64_t)(((uint64_t)sys_storage_boot_count() << 32) | nth);
    event.has_seq = true;
    event.ts = sys_time_now_ms();
    event.type = (device_event_type_t)from->type;
    event.severity = (device_event_severity_t)from->severity;
    if (cmd_id != NULL && cmd_id[0] != '\0') {
        strlcpy(event.cmd_id, cmd_id, sizeof(event.cmd_id));
        event.has_cmd_id = true;
    }
    if (from->note[0] != '\0') {
        strlcpy(event.message, from->note, sizeof(event.message));
        event.has_message = true;
    }
    event.employee_id = from->employee_id;
    event.has_employee_id = from->has_employee;
    event.error_code = from->error_code;
    event.has_error_code = from->has_error;
    event.liveness_score = from->liveness;
    event.has_liveness_score = from->has_liveness;
    cJSON *root = device_event_to_json(&event);
    if (root == NULL) {
        return;
    }
    char payload[EVENT_PAYLOAD_CAP];
    const bool printed = cJSON_PrintPreallocated(root, payload, sizeof(payload), 0);
    cJSON_Delete(root);
    if (printed) {
        net_mqtt_publish(GEN_TOPIC_EVENT, payload, strlen(payload), CONFIG_SYNC_ACK_TIMEOUT_MS);
    }
}

static void publish_event(device_event_type_t type, device_event_severity_t severity,
                          const char *cmd_id, const char *message)
{
    app_event_t event = { 0 };
    event.type = type;
    event.severity = severity;
    if (message != NULL) {
        strlcpy(event.note, message, sizeof(event.note));
    }
    send_event(&event, cmd_id);
}

// Too big for a task stack and too cold for internal RAM; each field has one task (KEHOACH 6.4).
typedef struct {
    char report[ENROLL_REPORT_CAP];       // sync_task: an enrol report as JSON
    enroll_payload_t wire;                // sync_task: that report ahead of printing
    svc_facedb_unreported_t next;         // sync_task: the sample being reported
    app_roster_t handed;                  // ui_task: a capture on its way to sync_task
} scratch_t;
static scratch_t *s_scratch;

// The server owns identity, so a face captured here has to reach it or the
// person exists on one machine and nowhere else (KEHOACH 7.5).
static esp_err_t report_sample(const svc_facedb_unreported_t *sample)
{
    char *payload = s_scratch->report;
    enroll_payload_t *wire = &s_scratch->wire;
    memset(wire, 0, sizeof(*wire));
    wire->op = ENROLL_PAYLOAD_OP_UPSERT;
    wire->employee_id = sample->employee_id;
    wire->template_idx = sample->template_idx;
    wire->updated_at = sample->session_ms;
    wire->scale = sample->scale;
    wire->has_scale = true;
    wire->quality = sample->quality;
    wire->has_quality = true;
    if (sys_storage_device_id(wire->device_id, sizeof(wire->device_id)) == ESP_OK) {
        wire->has_device_id = true;
    }
    strlcpy(wire->full_name, sample->name, sizeof(wire->full_name));
    wire->has_full_name = true;
    embedding_version(wire->embedding_version, sizeof(wire->embedding_version));
    wire->has_embedding_version = true;
    size_t wrote = 0;
    if (mbedtls_base64_encode((unsigned char *)wire->embedding, sizeof(wire->embedding), &wrote,
                              (const unsigned char *)sample->embedding,
                              sizeof(sample->embedding)) != 0) {
        return ESP_ERR_INVALID_SIZE;
    }
    wire->has_embedding = true;
    cJSON *root = enroll_payload_to_json(wire);
    const bool printed = root != NULL && cJSON_PrintPreallocated(root, payload, sizeof(s_scratch->report), 0);
    cJSON_Delete(root);
    if (!printed) {
        ESP_LOGW(TAG, "enrol report will not fit %d B", ENROLL_REPORT_CAP);
        return ESP_ERR_INVALID_SIZE;
    }
    const esp_err_t sent = net_mqtt_publish(GEN_TOPIC_ENROLL_REPORT, payload, strlen(payload),
                                            CONFIG_SYNC_ACK_TIMEOUT_MS);
    ESP_LOGI(TAG, "reported %" PRIu32 " sample %u: %s", sample->employee_id,
             (unsigned)sample->template_idx, esp_err_to_name(sent));
    return sent;
}

static_assert(UI_KIOSK_PENDING_ROWS <= STORAGE_PENDING_CAP, "a page never runs past the list");

// The list and its NVS image at once, in PSRAM: 64 rows are 2.3 KB (KEHOACH 6.2.1).
static storage_pending_t *s_pending;
static bool s_roster_gapped;
static _Atomic uint8_t s_brightness_pct = 100;

static bool holds_face(uint32_t employee_id, uint16_t first_idx, uint16_t count)
{
    int8_t scratch[STORAGE_EMBED_DIM];
    float scale = 0.0f;
    for (uint16_t idx = first_idx; idx < first_idx + count; ++idx) {
        if (svc_facedb_template(employee_id, idx, scratch, sizeof(scratch), &scale, NULL) == ESP_OK) {
            return true;
        }
    }
    return false;
}

// Only sync_task reads and writes s_pending; the screen gets a copy (KEHOACH 4.5.5h).
static void offer_pending(void)
{
    ui_kiosk_pending_t shown[UI_KIOSK_PENDING_ROWS];
    const int total = (int)s_pending->count;
    int first = ui_kiosk_pending_first();
    // A list that shrank under the page lands the page on its last rows.
    if (first >= total) {
        first = total > UI_KIOSK_PENDING_ROWS ? total - UI_KIOSK_PENDING_ROWS : 0;
    }
    const int left = total - first;
    const int count = left < UI_KIOSK_PENDING_ROWS ? left : UI_KIOSK_PENDING_ROWS;
    for (int i = 0; i < count; ++i) {
        const int at = first + i;
        shown[i].employee_id = s_pending->row[at].employee_id;
        strlcpy(shown[i].name, s_pending->row[at].name, sizeof(shown[i].name));
        shown[i].retake = holds_face(shown[i].employee_id, 0, 2 * ENROL_SAMPLES);
    }
    ui_kiosk_set_pending(shown, count, first, total);
}

// Kept in NVS so a reboot while offline still knows whom to capture (KEHOACH 7.5).
static void save_pending(void)
{
    s_pending->magic = STORAGE_PENDING_MAGIC;
    const esp_err_t saved = sys_storage_set_blob(STORAGE_NS_DEVICE, STORAGE_KEY_PENDING, s_pending,
                                                 sizeof(*s_pending));
    if (saved != ESP_OK) {
        ESP_LOGW(TAG, "pending list not saved: %s", esp_err_to_name(saved));
    }
}

// A blob of another layout reads as no list; the next resync refills it (KEHOACH 6.2.1).
static void load_pending(void)
{
    if (sys_storage_get_blob(STORAGE_NS_DEVICE, STORAGE_KEY_PENDING, s_pending, sizeof(*s_pending)) !=
            ESP_OK ||
        s_pending->magic != STORAGE_PENDING_MAGIC || s_pending->count > STORAGE_PENDING_CAP) {
        memset(s_pending, 0, sizeof(*s_pending));
    }
    offer_pending();
}

static void report_unbuilt(const svc_facedb_unreported_t *sample, esp_err_t err)
{
    app_event_t event = { 0 };
    event.type = DEVICE_EVENT_TYPE_ROSTER_REJECTED;
    event.severity = DEVICE_EVENT_SEVERITY_ERROR;
    event.employee_id = sample->employee_id;
    event.has_employee = true;
    event.error_code = (int32_t)err;
    event.has_error = true;
    strlcpy(event.note, "enrol report would not build", sizeof(event.note));
    note_event(&event);
}

static void drain_reports(void)
{
    svc_facedb_unreported_t *next = &s_scratch->next;
    bool moved = false;
    for (int sent = 0; sent < REPORTS_PER_DRAIN && net_mqtt_is_up(); ++sent) {
        if (svc_facedb_next_unreported(next) != ESP_OK) {
            break;
        }
        const esp_err_t said = report_sample(next);
        // The sample keeps its flag: only the broker's ack may clear it (KEHOACH 7.5).
        if (said == ESP_ERR_INVALID_SIZE) {
            report_unbuilt(next, said);
        }
        if (said != ESP_OK) {
            break;
        }
        svc_facedb_mark_reported(next->employee_id, next->template_idx, next->session_ms);
        svc_facedb_keep_session(next->employee_id, next->session_ms);
        moved = true;
    }
    if (moved) {
        const esp_err_t saved = svc_facedb_persist();
        if (saved != ESP_OK) {
            note_fault(DEVICE_EVENT_TYPE_STORAGE_FAULT, saved, "face table would not save");
        }
    }
}

static bool assign_pending(const app_roster_t *op)
{
    for (int i = 0; i < s_pending->count; ++i) {
        if (s_pending->row[i].employee_id == op->employee_id) {
            strlcpy(s_pending->row[i].name, op->name, sizeof(s_pending->row[i].name));
            offer_pending();
            return true;
        }
    }
    if (s_pending->count >= STORAGE_PENDING_CAP) {
        return false;
    }
    storage_pending_row_t *row = &s_pending->row[s_pending->count];
    row->employee_id = op->employee_id;
    strlcpy(row->name, op->name, sizeof(row->name));
    ++s_pending->count;
    save_pending();
    offer_pending();
    return true;
}

static void revoke_pending(uint32_t employee_id)
{
    for (int i = 0; i < s_pending->count; ++i) {
        if (s_pending->row[i].employee_id != employee_id) {
            continue;
        }
        const int last = s_pending->count - 1;
        s_pending->row[i] = s_pending->row[last];
        memset(&s_pending->row[last], 0, sizeof(s_pending->row[last]));
        --s_pending->count;
        save_pending();
        offer_pending();
        return;
    }
}

static void revoke_all_pending(void)
{
    memset(s_pending, 0, sizeof(*s_pending));
    save_pending();
    offer_pending();
}

typedef enum {
    ROSTER_APPLIED,                       // done, the version moves on
    ROSTER_SPENT,                         // refused for good, the version still moves on
    ROSTER_FAILED,                        // not done: the version holds and the kiosk stops
} roster_outcome_t;

static void roster_refused(const app_roster_t *op, int severity, esp_err_t err, const char *note)
{
    app_event_t event = { 0 };
    event.type = DEVICE_EVENT_TYPE_ROSTER_REJECTED;
    event.severity = severity;
    event.employee_id = op->employee_id;
    event.has_employee = true;
    event.error_code = (int32_t)err;
    event.has_error = true;
    strlcpy(event.note, note, sizeof(event.note));
    note_event(&event);
}

static void refuse_upsert(const app_roster_t *op)
{
    char note[sizeof(((app_event_t *)0)->note)] = "embedding of the wrong size";
    esp_err_t why = ESP_ERR_INVALID_SIZE;
    if (op->refusal == APP_ROSTER_OTHER_MODEL) {
        char mine[EMBEDDING_VERSION_CAP] = { 0 };
        embedding_version(mine, sizeof(mine));
        snprintf(note, sizeof(note), "kiosk embeds %s", mine);
        why = ESP_ERR_INVALID_VERSION;
    }
    roster_refused(op, DEVICE_EVENT_SEVERITY_WARN, why, note);
}

static esp_err_t already_gone(esp_err_t err)
{
    return err == ESP_ERR_NOT_FOUND ? ESP_OK : err;
}

// A refusal no resend can cure still counts, or every heartbeat replays the whole
// roster onto flash (KEHOACH 7.5).
static roster_outcome_t apply_roster(const app_roster_t *op)
{
    esp_err_t done = ESP_OK;
    switch (op->op) {
    case ENROLL_PAYLOAD_OP_UPSERT:
        if (op->refusal != APP_ROSTER_USABLE) {
            refuse_upsert(op);
            return ROSTER_SPENT;
        }
        done = svc_facedb_enroll_pushed(op->employee_id, op->template_idx, op->quality,
                                        op->embedding, op->scale, op->name);
        if (done == ESP_ERR_INVALID_STATE) {
            ESP_LOGW(TAG, "push for %" PRIu32 " sample %u spares a capture not yet reported",
                     op->employee_id, (unsigned)op->template_idx);
            return ROSTER_SPENT;
        }
        // This door holds the face now, so it stops asking for one (KEHOACH 9.23 rule 7).
        if (done == ESP_OK) {
            revoke_pending(op->employee_id);
        }
        break;
    case ENROLL_PAYLOAD_OP_DELETE_EMPLOYEE:
        done = already_gone(svc_facedb_remove(op->employee_id));
        // A revoked person waits for a capture at no door (KEHOACH 9.19).
        revoke_pending(op->employee_id);
        break;
    case ENROLL_PAYLOAD_OP_ASSIGN:
        if (!assign_pending(op)) {
            roster_refused(op, DEVICE_EVENT_SEVERITY_WARN, ESP_ERR_NO_MEM, "pending list full");
            return ROSTER_SPENT;
        }
        break;
    case ENROLL_PAYLOAD_OP_REVOKE:
        revoke_pending(op->employee_id);
        break;
    case ENROLL_PAYLOAD_OP_DELETE:
        done = already_gone(svc_facedb_remove_template(op->employee_id, op->template_idx));
        break;
    case ENROLL_PAYLOAD_OP_REPLACE_ALL:
        // The upserts that refill the table follow; the kiosk matches nobody until they land (KEHOACH 7.5).
        revoke_all_pending();
        done = svc_facedb_clear(op->source != APP_ROSTER_PURGE);
        break;
    default:
        roster_refused(op, DEVICE_EVENT_SEVERITY_WARN, ESP_ERR_NOT_SUPPORTED, "unknown roster op");
        return ROSTER_SPENT;
    }
    if (done == ESP_ERR_NO_MEM) {
        roster_refused(op, DEVICE_EVENT_SEVERITY_ERROR, done, "face table full");
        return ROSTER_SPENT;
    }
    if (done != ESP_OK) {
        roster_refused(op, DEVICE_EVENT_SEVERITY_ERROR, done, esp_err_to_name(done));
        return ROSTER_FAILED;
    }
    ESP_LOGI(TAG, "roster %s employee %" PRIu32,
             enroll_payload_op_str((enroll_payload_op_t)op->op), op->employee_id);
    return ROSTER_APPLIED;
}

typedef enum {
    ROSTER_TAKE,
    ROSTER_STALE,                         // at or under the version held: a repeat
    ROSTER_GAP,                           // one in between never arrived
} roster_gate_t;

// Only the next number applies, and after a gap nothing counted does until a
// REPLACE_ALL restates the roster at whatever number it carries (KEHOACH 9.23).
static roster_gate_t roster_gate(const app_roster_t *op, uint32_t held, bool gapped)
{
    if (!op->has_roster_version || op->op == ENROLL_PAYLOAD_OP_REPLACE_ALL) {
        return ROSTER_TAKE;
    }
    if (op->roster_version <= held) {
        return ROSTER_STALE;
    }
    return gapped || op->roster_version != held + 1 ? ROSTER_GAP : ROSTER_TAKE;
}

static void note_gap(const app_roster_t *op, uint32_t held)
{
    char note[sizeof(((app_event_t *)0)->note)];
    snprintf(note, sizeof(note), "gap: %" PRIu32 " after %" PRIu32, op->roster_version, held);
    ESP_LOGW(TAG, "roster %s, holding until a REPLACE_ALL", note);
    roster_refused(op, DEVICE_EVENT_SEVERITY_WARN, ESP_ERR_INVALID_STATE, note);
}

// A kiosk joining a fleet takes the whole roster as a run of upserts, so the
// table is written once for the batch rather than once per person.
static void take_roster(const app_wiring_t *wiring)
{
    app_roster_t op;
    const uint32_t started_at = roster_version();
    uint32_t held = started_at;
    bool changed = false;
    while (xQueueReceive(wiring->roster, &op, 0) == pdTRUE) {
        if (op.source == APP_ROSTER_CAPTURED) {
            revoke_pending(op.employee_id);
            continue;
        }
        const roster_gate_t gate = roster_gate(&op, held, s_roster_gapped);
        if (gate == ROSTER_STALE) {
            ESP_LOGW(TAG, "roster push at version %" PRIu32 " trails %" PRIu32 ", dropped",
                     op.roster_version, held);
            continue;
        }
        if (gate == ROSTER_GAP) {
            if (!s_roster_gapped) {
                note_gap(&op, held);
            }
            s_roster_gapped = true;
            continue;
        }
        const roster_outcome_t outcome = apply_roster(&op);
        if (outcome == ROSTER_FAILED) {
            s_roster_gapped = true;
            continue;
        }
        changed = changed || (outcome == ROSTER_APPLIED && op.op != ENROLL_PAYLOAD_OP_ASSIGN &&
                              op.op != ENROLL_PAYLOAD_OP_REVOKE);
        if (outcome == ROSTER_APPLIED) {
            atomic_store(&s_roster_at_ms, esp_timer_get_time() / 1000);
        }
        if (!op.has_roster_version) {
            continue;
        }
        held = op.roster_version;
        if (op.op == ENROLL_PAYLOAD_OP_REPLACE_ALL) {
            s_roster_gapped = false;
        }
    }
    if (changed) {
        ui_kiosk_refresh_people();
        const esp_err_t saved = svc_facedb_persist();
        if (saved != ESP_OK) {
            note_fault(DEVICE_EVENT_TYPE_STORAGE_FAULT, saved, "face table would not save");
            s_roster_gapped = true;
            return;
        }
    }
    // The cursor follows the table: a power cut costs a push, never a claimed version (KEHOACH 7.5).
    if (held != started_at) {
        sys_storage_set_u32(STORAGE_NS_DEVICE, STORAGE_KEY_ROSTER_VER, held);
        ESP_LOGI(TAG, "roster saved, now at version %" PRIu32, held);
    }
}

// Phone order: the network in use, then the saved ones, then the rest by signal (KEHOACH 7.6).
static int network_rank(const net_wifi_ap_t *ap, const char *here)
{
    return strcmp(ap->ssid, here) == 0 ? 0 : (ap->saved ? 1 : 2);
}

static bool heard_name(const net_wifi_ap_t *heard, size_t count, const char *ssid)
{
    for (size_t i = 0; i < count; ++i) {
        if (strcmp(heard[i].ssid, ssid) == 0) {
            return true;
        }
    }
    return false;
}

static void offer_networks(void)
{
    static net_wifi_ap_t heard[UI_KIOSK_WIFI_ROWS];
    size_t count = net_wifi_scan(heard, UI_KIOSK_WIFI_ROWS);
    net_wifi_info_t on = { 0 };
    // A sweep keeps only the strongest records, which can leave out the network in use.
    if (count > 0 && net_wifi_info(&on) == ESP_OK && !heard_name(heard, count, on.ssid)) {
        const size_t at = count < UI_KIOSK_WIFI_ROWS ? count++ : count - 1;
        strlcpy(heard[at].ssid, on.ssid, sizeof(heard[at].ssid));
        heard[at].rssi_dbm = on.rssi_dbm;
        heard[at].open = on.security == NET_WIFI_SECURITY_OPEN;
        heard[at].saved = true;
    }
    const char *here = on.ssid;
    // Two shapes on purpose: the screen has no business knowing the radio.
    ui_kiosk_ap_t shown[UI_KIOSK_WIFI_ROWS];
    size_t kept = 0;
    for (int rank = 0; rank <= 2; ++rank) {
        for (size_t i = 0; i < count; ++i) {
            if (network_rank(&heard[i], here) != rank) {
                continue;
            }
            strlcpy(shown[kept].ssid, heard[i].ssid, sizeof(shown[kept].ssid));
            shown[kept].rssi_dbm = heard[i].rssi_dbm;
            shown[kept].open = heard[i].open;
            shown[kept].saved = heard[i].saved;
            ++kept;
        }
    }
    ui_kiosk_set_networks(shown, (int)kept);
}

static ui_kiosk_wifi_result_t join_result(esp_err_t joined, net_wifi_fail_t why)
{
    if (joined == ESP_OK) {
        return UI_KIOSK_WIFI_JOINED;
    }
    switch (why) {
    case NET_WIFI_FAIL_PASSWORD: return UI_KIOSK_WIFI_WRONG_PASSWORD;
    case NET_WIFI_FAIL_NOT_FOUND: return UI_KIOSK_WIFI_NOT_FOUND;
    case NET_WIFI_FAIL_TIMEOUT: return UI_KIOSK_WIFI_TIMED_OUT;
    default: return UI_KIOSK_WIFI_FAILED;
    }
}

static ui_kiosk_wifi_sec_t security_shown(net_wifi_security_t security)
{
    switch (security) {
    case NET_WIFI_SECURITY_OPEN: return UI_KIOSK_WIFI_SEC_OPEN;
    case NET_WIFI_SECURITY_WEP: return UI_KIOSK_WIFI_SEC_WEP;
    case NET_WIFI_SECURITY_WPA: return UI_KIOSK_WIFI_SEC_WPA;
    case NET_WIFI_SECURITY_WPA2: return UI_KIOSK_WIFI_SEC_WPA2;
    case NET_WIFI_SECURITY_WPA3: return UI_KIOSK_WIFI_SEC_WPA3;
    default: return UI_KIOSK_WIFI_SEC_OTHER;
    }
}

static void describe_network(const char *ssid)
{
    ui_kiosk_wifi_info_t shown = { 0 };
    strlcpy(shown.ssid, ssid, sizeof(shown.ssid));
    net_wifi_info_t info = { 0 };
    if (net_wifi_info(&info) == ESP_OK && strcmp(info.ssid, ssid) == 0) {
        shown.here = true;
        shown.rssi_dbm = info.rssi_dbm;
        strlcpy(shown.ip, info.ip, sizeof(shown.ip));
        shown.security = security_shown(info.security);
    }
    ui_kiosk_set_wifi_info(&shown);
}

static void offer_saved(void)
{
    char names[UI_KIOSK_WIFI_SAVED_ROWS][NET_WIFI_SSID_CAP];
    const size_t count = net_wifi_saved(names, UI_KIOSK_WIFI_SAVED_ROWS);
    ui_kiosk_set_wifi_saved((const char (*)[UI_KIOSK_SSID_CAP])names, (int)count);
}

// Sweeping the channels blocks for seconds and drops the link while it runs,
// so it belongs on the lowest-priority task rather than the one that repaints.
static void take_wifi(void)
{
    if (ui_kiosk_take_wifi_scan()) {
        offer_networks();
    }
    char ssid[NET_WIFI_SSID_CAP] = { 0 };
    if (ui_kiosk_take_wifi_info_request(ssid, sizeof(ssid))) {
        describe_network(ssid);
    }
    if (ui_kiosk_take_wifi_saved_request()) {
        offer_saved();
    }
    if (ui_kiosk_take_wifi_forget(ssid, sizeof(ssid))) {
        const esp_err_t gone = net_wifi_forget(ssid);
        ESP_LOGW(TAG, "forget %s: %s", ssid, esp_err_to_name(gone));
        ui_kiosk_wifi_forgotten(gone == ESP_OK);
        offer_saved();
    }
    char pass[NET_WIFI_PASS_CAP] = { 0 };
    bool stored = false;
    if (!ui_kiosk_take_wifi_join(ssid, sizeof(ssid), pass, sizeof(pass), &stored)) {
        return;
    }
    net_wifi_fail_t why = NET_WIFI_FAIL_NONE;
    const esp_err_t joined = net_wifi_join(ssid, stored ? NULL : pass, WIFI_JOIN_WAIT_MS, &why);
    ESP_LOGI(TAG, "join %s: %s (why %d)", ssid, esp_err_to_name(joined), (int)why);
    ui_kiosk_wifi_joined(join_result(joined, why));
}

// A kiosk has something to say at boot while the broker answers seconds later,
// so an event queues until the link is there to carry it.
static void take_events(const app_wiring_t *wiring)
{
    if (!net_mqtt_is_up()) {
        return;
    }
    app_event_t event;
    while (xQueueReceive(wiring->events, &event, 0) == pdTRUE) {
        send_event(&event, event.type == DEVICE_EVENT_TYPE_OTA_FAILED ? s_ota_release : NULL);
    }
}

// A command the kiosk cannot run yet is refused by name: the server learns it
// arrived and why it stopped, which silence never tells it.
static const char *unsupported(device_command_action_t action)
{
    switch (action) {
    case DEVICE_COMMAND_ACTION_RELOAD_FACEDB: return "svc_facedb loads once at boot";
    case DEVICE_COMMAND_ACTION_CLEAR_LOGS: return "no log erase api yet";
    default: return NULL;
    }
}

static bool within(bool present, int64_t value, int64_t lo, int64_t hi)
{
    return !present || (value >= lo && value <= hi);
}

// Every field is checked against the contract ahead of any write, so a refused
// command changes nothing on the kiosk (KEHOACH 4.6).
static bool config_fits(const device_command_config_t *c)
{
    return within(c->has_brightness, c->brightness, DEVICE_COMMAND_CONFIG_BRIGHTNESS_MIN,
                  DEVICE_COMMAND_CONFIG_BRIGHTNESS_MAX) &&
           within(c->has_volume, c->volume, DEVICE_COMMAND_CONFIG_VOLUME_MIN,
                  DEVICE_COMMAND_CONFIG_VOLUME_MAX) &&
           within(c->has_dedup_window_minutes, c->dedup_window_minutes,
                  DEVICE_COMMAND_CONFIG_DEDUP_WINDOW_MINUTES_MIN,
                  DEVICE_COMMAND_CONFIG_DEDUP_WINDOW_MINUTES_MAX) &&
           within(c->has_face_min_px, c->face_min_px, DEVICE_COMMAND_CONFIG_FACE_MIN_PX_MIN,
                  DEVICE_COMMAND_CONFIG_FACE_MIN_PX_MAX) &&
           within(c->has_wake_distance_cm, c->wake_distance_cm,
                  DEVICE_COMMAND_CONFIG_WAKE_DISTANCE_CM_MIN,
                  DEVICE_COMMAND_CONFIG_WAKE_DISTANCE_CM_MAX);
}

static esp_err_t set_config(const device_command_config_t *c, char *note, size_t cap)
{
    if (!config_fits(c)) {
        strlcpy(note, "a field lies outside the contract's range", cap);
        return ESP_ERR_INVALID_ARG;
    }
    esp_err_t err = ESP_OK;
    uint32_t volume = 0;
    sys_storage_get_u32(STORAGE_NS_UI, STORAGE_KEY_VOLUME, &volume);
    if (c->has_brightness) {
        const uint8_t lamp = c->brightness < CONFIG_UI_MIN_BRIGHTNESS ? CONFIG_UI_MIN_BRIGHTNESS : c->brightness;
        atomic_store(&s_brightness_pct, lamp);
        // A resting panel takes the new level as it wakes.
        if (rest_level() != REST_ALL) {
            drv_lcd_backlight(lamp);
        }
        err = err != ESP_OK ? err : sys_storage_set_u32(STORAGE_NS_UI, STORAGE_KEY_BRIGHTNESS, lamp);
    }
    if (c->has_volume) {
        volume = c->volume;
        drv_audio_set_volume(c->volume);
        err = err != ESP_OK ? err : sys_storage_set_u32(STORAGE_NS_UI, STORAGE_KEY_VOLUME, volume);
    }
    if (c->has_brightness || c->has_volume) {
        ui_kiosk_set_levels(atomic_load(&s_brightness_pct), (uint8_t)volume);
    }
    if (c->has_lang) {
        const char *code = device_command_config_lang_str(c->lang);
        ui_kiosk_set_language(code);
        err = err != ESP_OK ? err : sys_storage_set_str(STORAGE_NS_UI, STORAGE_KEY_LANG, code);
    }
    if (c->has_dedup_window_minutes) {
        svc_attendance_policy_t policy = { 0 };
        err = err != ESP_OK ? err : svc_attendance_policy(&policy);
        policy.dedup_min = c->dedup_window_minutes;
        err = err != ESP_OK ? err : svc_attendance_set_policy(&policy);
        err = err != ESP_OK ? err
                            : sys_storage_set_u32(STORAGE_NS_ATTEND, STORAGE_KEY_DEDUP_MIN, policy.dedup_min);
    }
    if (c->has_face_min_px) {
        err = err != ESP_OK ? err : svc_vision_set_face_min_px(c->face_min_px);
        err = err != ESP_OK ? err : sys_storage_set_u32(STORAGE_NS_VISION, STORAGE_KEY_FACE_MIN_PX, c->face_min_px);
    }
    if (c->has_wake_distance_cm) {
        const uint32_t gate_mm = (uint32_t)c->wake_distance_cm * 10u;
        atomic_store(&s_gate_mm, gate_mm);
        err = err != ESP_OK ? err : sys_storage_set_u32(STORAGE_NS_VISION, STORAGE_KEY_PRESENT_MM, gate_mm);
    }
    svc_attendance_policy_t now = { 0 };
    svc_attendance_policy(&now);
    char lang[8] = "vi";
    sys_storage_get_str(STORAGE_NS_UI, STORAGE_KEY_LANG, lang, sizeof(lang));
    snprintf(note, cap, "light %u vol %" PRIu32 " %s dedup %" PRIu32 " face %d wake %" PRIu32,
             (unsigned)atomic_load(&s_brightness_pct), volume, lang, now.dedup_min, svc_vision_face_min_px(),
             atomic_load(&s_gate_mm) / 10);
    return err;
}

// The trial mark goes down first, the slot flips second: a slot armed unmarked is kept unjudged (KEHOACH 6.2.1).
static esp_err_t arm_spare_models(void)
{
    const esp_err_t marked = sys_storage_set_u32(STORAGE_NS_SYS, STORAGE_KEY_LAST_OTA, STORAGE_OTA_MODELS_ON_TRIAL);
    return marked != ESP_OK ? marked : sys_storage_models_activate();
}

// The other slot boots on trial as an OTA'd one does, so a pack that will not load sends it back (KEHOACH 6.2.2).
static esp_err_t set_active_slot(const device_command_t *cmd, char *note, size_t cap)
{
    const uint8_t running = sys_storage_models_slot();
    if (!cmd->has_active_slot || cmd->active_slot == running) {
        snprintf(note, cap, "slot %u is the one running", (unsigned)running);
        return ESP_ERR_INVALID_ARG;
    }
    const esp_err_t held = sys_storage_models_check(cmd->active_slot);
    if (held != ESP_OK) {
        snprintf(note, cap, "slot %u holds no whole image", (unsigned)cmd->active_slot);
        return held;
    }
    const esp_err_t err = arm_spare_models();
    snprintf(note, cap, "slot %u on trial, rebooting", (unsigned)cmd->active_slot);
    return err;
}

static void run_command(const device_command_t *cmd, svc_door_t door)
{
    const char *refusal = unsupported(cmd->action);
    if (refusal != NULL) {
        publish_event(DEVICE_EVENT_TYPE_COMMAND_REJECTED, DEVICE_EVENT_SEVERITY_WARN,
                      cmd->cmd_id, refusal);
        return;
    }
    char note[64] = { 0 };
    esp_err_t done = ESP_OK;
    switch (cmd->action) {
    case DEVICE_COMMAND_ACTION_OPEN_DOOR: {
        const uint32_t hold_ms = cmd->has_open_ms ? (uint32_t)cmd->open_ms : OPEN_DOOR_DEFAULT_MS;
        done = svc_door_open(door, hold_ms);
        snprintf(note, sizeof(note), "door held %" PRIu32 " ms", hold_ms);
        break;
    }
    case DEVICE_COMMAND_ACTION_SYNC_TIME: {
        char host[SNTP_HOST_CAP] = { 0 };
        sntp_host(host, sizeof(host));
        done = sys_time_sync_start(host);
        strlcpy(note, "sntp asked again", sizeof(note));
        break;
    }
    case DEVICE_COMMAND_ACTION_DIAGNOSTICS:
        publish_heartbeat();
        strlcpy(note, "heartbeat published", sizeof(note));
        break;
    case DEVICE_COMMAND_ACTION_ROTATE_TOKEN: {
        // A bench password set in NVS has no ticket to trade.
        const app_wiring_t *wiring = app_wiring();
        const bool ticketed = wiring != NULL && net_mqtt_login() == NET_MQTT_LOGIN_TICKET;
        done = ticketed ? ESP_OK : ESP_ERR_INVALID_STATE;
        if (ticketed) {
            xEventGroupSetBits(wiring->flags, APP_EG_RENEW_TICKET);
        }
        strlcpy(note, ticketed ? "ticket renewal queued" : "bench password holds no ticket", sizeof(note));
        break;
    }
    case DEVICE_COMMAND_ACTION_SYNC_VOICES: {
        const app_wiring_t *wiring = app_wiring();
        done = wiring != NULL ? ESP_OK : ESP_ERR_INVALID_STATE;
        if (wiring != NULL) {
            xEventGroupSetBits(wiring->flags, APP_EG_SYNC_VOICES);
        }
        strlcpy(note, "voice sync queued", sizeof(note));
        break;
    }
    case DEVICE_COMMAND_ACTION_REBOOT:
        publish_event(DEVICE_EVENT_TYPE_COMMAND_DONE, DEVICE_EVENT_SEVERITY_WARN, cmd->cmd_id,
                      "rebooting");
        // The result needs the radio, which esp_restart takes away.
        vTaskDelay(pdMS_TO_TICKS(REBOOT_DRAIN_MS));
        esp_restart();
        return;
    case DEVICE_COMMAND_ACTION_SET_CONFIG:
        done = cmd->has_config ? set_config(&cmd->config, note, sizeof(note)) : ESP_ERR_INVALID_ARG;
        break;
    case DEVICE_COMMAND_ACTION_SET_ACTIVE_SLOT:
        done = set_active_slot(cmd, note, sizeof(note));
        if (done == ESP_OK) {
            publish_event(DEVICE_EVENT_TYPE_COMMAND_DONE, DEVICE_EVENT_SEVERITY_WARN, cmd->cmd_id, note);
            vTaskDelay(pdMS_TO_TICKS(REBOOT_DRAIN_MS));
            esp_restart();
            return;
        }
        break;
    default:
        done = ESP_ERR_NOT_SUPPORTED;
        break;
    }
    if (done != ESP_OK && note[0] == '\0') {
        snprintf(note, sizeof(note), "%s", esp_err_to_name(done));
    }
    publish_event(done == ESP_OK ? DEVICE_EVENT_TYPE_COMMAND_DONE
                                 : DEVICE_EVENT_TYPE_COMMAND_REJECTED,
                  done == ESP_OK ? DEVICE_EVENT_SEVERITY_INFO : DEVICE_EVENT_SEVERITY_ERROR,
                  cmd->cmd_id, note);
}

// QoS 1 may deliver the same command twice, so a repeat is ordinary traffic
// rather than an attack, and the second copy is simply not run again.
static bool already_ran(const char *cmd_id)
{
    static char seen[CMD_SEEN_RING][sizeof(((device_command_t *)0)->cmd_id)];
    static size_t at;
    for (size_t i = 0; i < CMD_SEEN_RING; ++i) {
        if (strcmp(seen[i], cmd_id) == 0) {
            return true;
        }
    }
    strlcpy(seen[at], cmd_id, sizeof(seen[at]));
    at = (at + 1) % CMD_SEEN_RING;
    return false;
}

static void take_commands(const app_wiring_t *wiring, svc_door_t door)
{
    device_command_t cmd;
    while (xQueueReceive(wiring->commands, &cmd, 0) == pdTRUE) {
        if (already_ran(cmd.cmd_id)) {
            ESP_LOGI(TAG, "command %s seen before, not run again", cmd.cmd_id);
            continue;
        }
        // A deadline means nothing on a clock no NTP has ever set.
        const bool clock_trusted = sys_time_source() == SYS_TIME_SOURCE_RTC_NTP;
        if (cmd.has_expires_at && clock_trusted && sys_time_now_ms() > cmd.expires_at) {
            publish_event(DEVICE_EVENT_TYPE_COMMAND_REJECTED, DEVICE_EVENT_SEVERITY_WARN,
                          cmd.cmd_id, "expired before it was read");
            continue;
        }
        ESP_LOGI(TAG, "command %s: %s", cmd.cmd_id, device_command_action_str(cmd.action));
        run_command(&cmd, door);
    }
}

// Ten minutes on the broker with no clock at all is told once, and this boot's
// unclocked stamps then leave as they are rather than wait on (KEHOACH 4.5).
static bool clock_may_come(int64_t now_ms)
{
    static int64_t online_ms;
    static int64_t seen_ms;
    static bool given_up;
    const int64_t step_ms = seen_ms != 0 ? now_ms - seen_ms : 0;
    seen_ms = now_ms;
    if (given_up || sys_time_source() != SYS_TIME_SOURCE_NONE) {
        return !given_up;
    }
    if (net_mqtt_is_up()) {
        online_ms += step_ms;
    }
    if (online_ms < CLOCK_WAIT_ONLINE_MS) {
        return true;
    }
    given_up = true;
    app_event_t event = { 0 };
    event.type = DEVICE_EVENT_TYPE_TIME_UNSYNCED;
    event.severity = DEVICE_EVENT_SEVERITY_WARN;
    strlcpy(event.note, "ten minutes online with no clock", sizeof(event.note));
    note_event(&event);
    ESP_LOGW(TAG, "no clock after %d ms online, unclocked stamps leave as they are",
             CLOCK_WAIT_ONLINE_MS);
    return false;
}

// A fresh image is on trial until it signs for the slot, and "it booted" is too
// weak a claim: a broken model image boots fine and then recognises nobody.
static void settle_this_build(const app_wiring_t *wiring, int64_t up_ms)
{
    static bool signed_off;
    if (signed_off || !net_ota_on_trial() || up_ms < OTA_SETTLE_MS) {
        return;
    }
    if ((xEventGroupGetBits(wiring->flags) & APP_EG_AI_READY) == 0) {
        return;
    }
    signed_off = net_ota_mark_valid() == ESP_OK;
    // Only a kept build writes the table in its own format (KEHOACH 6.2.4).
    if (signed_off) {
        sys_storage_erase_key(STORAGE_NS_SYS, NVS_OTA_TO);
        ESP_LOGI(TAG, "build kept, face table saved: %s", esp_err_to_name(svc_facedb_persist()));
    }
}

// Booting under the version asked for is a finished update; any other means the bootloader went back.
static void report_update_outcome(void)
{
    char wanted[sizeof(((ota_manifest_t *)0)->version)] = { 0 };
    if (sys_storage_get_str(STORAGE_NS_SYS, NVS_OTA_TO, wanted, sizeof(wanted)) == ESP_OK &&
        wanted[0] != '\0') {
        const esp_app_desc_t *app = esp_app_get_description();
        if (app != NULL && strcmp(app->version, wanted) == 0) {
            ui_kiosk_set_update(UI_KIOSK_UPDATE_DONE, 100, wanted, UI_KIOSK_UPDATE_WHY_OTHER);
        } else {
            sys_storage_erase_key(STORAGE_NS_SYS, NVS_OTA_TO);
            app_event_t back = { 0 };
            back.type = DEVICE_EVENT_TYPE_OTA_ROLLED_BACK;
            back.severity = DEVICE_EVENT_SEVERITY_ERROR;
            snprintf(back.note, sizeof(back.note), "%.32s rolled back", wanted);
            note_event(&back);
        }
    }
    uint32_t models = 0;
    if (sys_storage_get_u32(STORAGE_NS_SYS, STORAGE_KEY_LAST_OTA, &models) == ESP_OK &&
        models == STORAGE_OTA_MODELS_UNDONE) {
        sys_storage_set_u32(STORAGE_NS_SYS, STORAGE_KEY_LAST_OTA, 0);
        app_event_t back = { 0 };
        back.type = DEVICE_EVENT_TYPE_OTA_ROLLED_BACK;
        back.severity = DEVICE_EVENT_SEVERITY_ERROR;
        strlcpy(back.note, "the models pack went back to the slot before it", sizeof(back.note));
        note_event(&back);
    }
}

static void sync_task(void *arg)
{
    const app_wiring_t *wiring = arg;
    const esp_err_t ready = svc_sync_init();
    if (ready != ESP_OK) {
        ESP_LOGE(TAG, "uplink will not start: %s", esp_err_to_name(ready));
        vTaskDelete(NULL);
        return;
    }
    svc_door_t door = svc_door_servo();
    load_pending();
    // Firmware that removed people at the kiosk kept its requests here; none of them is sent (KEHOACH 6.2.1).
    sys_storage_erase_key(STORAGE_NS_DEVICE, STORAGE_KEY_ENROLL_OUT);
    app_event_t booted = { 0 };
    booted.type = DEVICE_EVENT_TYPE_BOOTED;
    booted.severity = DEVICE_EVENT_SEVERITY_INFO;
    const char *last = app_boot_last_step();
    snprintf(booted.note, sizeof(booted.note), "boot %" PRIu32 ", reset by %s%s%s", sys_storage_boot_count(),
             app_boot_reset_cause(), last != NULL ? ", last step " : "", last != NULL ? last : "");
    note_event(&booted);
    const esp_err_t models = app_boot_models_error();
    if (models != ESP_OK) {
        note_fault(DEVICE_EVENT_TYPE_MODEL_LOAD_FAILED, models, "models would not load");
    }
    const esp_err_t table = app_boot_table_error();
    if (table != ESP_OK) {
        note_fault(DEVICE_EVENT_TYPE_STORAGE_FAULT, table, "face table lost, roster asked again");
    }
    const esp_err_t amplifier = app_boot_audio_error();
    if (amplifier != ESP_OK) {
        note_fault(DEVICE_EVENT_TYPE_AUDIO_FAULT, amplifier, "amplifier would not start");
    }
    report_update_outcome();
    esp_err_t said = ESP_FAIL;
    uint32_t batches = 0;
    int64_t beat_ms = 0;
    int64_t drain_ms = 0;
    bool more = false;
    bool nudged = false;
    for (;;) {
        if (!more) {
            storage_attend_record_t nudge;
            // The short tick is for commands; the log, whose drain opens the flash cursor, waits for the long one.
            nudged = xQueueReceive(wiring->uplink, &nudge, pdMS_TO_TICKS(SYNC_TICK_MS)) == pdTRUE;
        }
        settle_this_build(wiring, esp_timer_get_time() / 1000);
        take_wifi();
        if (ui_kiosk_take_pending_request()) {
            offer_pending();
        }
        take_commands(wiring, door);
        take_roster(wiring);
        take_events(wiring);
        const int64_t now_ms = esp_timer_get_time() / 1000;
        const bool wait_for_clock = clock_may_come(now_ms);
        if (net_mqtt_is_up() && now_ms - beat_ms >= GEN_TOPIC_HEARTBEAT_INTERVAL_S * 1000) {
            beat_ms = now_ms;
            publish_heartbeat();
        }
        if (!more && !nudged && now_ms - drain_ms < SYNC_POLL_MS) {
            continue;
        }
        drain_ms = now_ms;
        drain_reports();
        const esp_err_t drained = svc_sync_drain(wait_for_clock);
        more = drained == ESP_ERR_NOT_FINISHED;
        if (drained != ESP_OK && !more && drained != ESP_ERR_INVALID_STATE &&
            drained != ESP_ERR_TIMEOUT && drained != ESP_ERR_NO_MEM) {
            note_fault(DEVICE_EVENT_TYPE_STORAGE_FAULT, drained, "attendance log unreadable");
        }
        // A backlog is when progress is worth watching, so a long drain reports as it goes.
        if (drained != said || ++batches % SYNC_REPORT_BATCHES == 0) {
            said = drained;
            const svc_sync_stats_t stats = svc_sync_stats();
            ESP_LOGI(TAG, "uplink %s: %" PRIu32 " acked, %" PRIu32 " stalled, %" PRIu32 " resent",
                     esp_err_to_name(drained), stats.acked, stats.stalled, stats.orphans);
        }
        // The log lock has to be free between batches or attend_task waits.
        vTaskDelay(1);
    }
}

// Depth 1 and the newest frame wins, so the frame it displaces has to be handed
// back here or it never returns to the pool (KEHOACH 5.3).
static void offer_to_ai(QueueHandle_t frames, camera_fb_t *frame)
{
    camera_fb_t *displaced = NULL;
    if (xQueueReceive(frames, &displaced, 0) == pdTRUE) {
        drv_camera_release(displaced);
    }
    if (xQueueSend(frames, &frame, 0) != pdTRUE) {
        drv_camera_release(frame);
    }
}

// A screen that covers the panel has nothing new to say on most frames, and
// repainting it anyway costs the same gather a live preview does.
static esp_err_t show(const drv_lcd_overlay_t *overlay, const camera_fb_t *frame,
                      uint32_t *drawn_serial)
{
    if (overlay == NULL) {
        return drv_lcd_blit_frame(frame->buf, frame->width, frame->height, NULL);
    }
    if (!overlay->opaque) {
        *drawn_serial = 0;
        const esp_err_t drawn =
            drv_lcd_blit_frame(frame->buf, frame->width, frame->height, overlay);
        ui_kiosk_shown(overlay->serial);
        return drawn;
    }
    if (overlay->serial == *drawn_serial) {
        return ESP_OK;
    }
    const esp_err_t drawn = drv_lcd_paint(overlay, ui_kiosk_ground_rgb565());
    *drawn_serial = overlay->serial;
    ui_kiosk_shown(overlay->serial);
    return drawn;
}

static void cam_task(void *arg)
{
    const app_wiring_t *wiring = arg;
    int64_t window_started = esp_timer_get_time();
    int frames = 0;
    uint32_t drawn_serial = 0;
    esp_err_t last_blit = ESP_OK;
    bool resting = false;
    bool relight = false;
    bool updating = false;
    bool stalled = false;
    int64_t framed_at = esp_timer_get_time();

    for (;;) {
        const drv_lcd_overlay_t *overlay = ui_kiosk_hold();
        const bool wanted = rest_level() == REST_ALL;
        if (wanted != resting) {
            resting = wanted;
            if (resting) {
                drv_lcd_backlight(SCREEN_DIM_PERCENT);
                drv_lcd_sleep(true);
                drv_camera_rest(true);
            } else {
                drv_camera_rest(false);
                drv_lcd_sleep(false);
                drawn_serial = 0;
                // Panel memory still holds the old scene, so the lamp waits.
                relight = true;
                // Restarted here, or the rate window spans the nap and prints a frame rate the kiosk never ran at.
                window_started = esp_timer_get_time();
                frames = 0;
                framed_at = window_started;
            }
            ESP_LOGI(TAG, "panel and sensor %s, %lld ms since %s", resting ? "asleep" : "awake",
                     (long long)asleep_for_ms(), atomic_load(&s_awake_by));
        }
        if (resting) {
            ui_kiosk_release();
            vTaskDelay(pdMS_TO_TICKS(REST_POLL_MS));
            continue;
        }
        // The download needs core 0 more than the preview does, and nobody punches meanwhile (KEHOACH 7.7).
        if (ui_kiosk_update_covers() != updating) {
            updating = !updating;
            drv_camera_rest(updating);
            framed_at = esp_timer_get_time();
        }
        if (updating) {
            const esp_err_t painted =
                overlay != NULL && overlay->opaque ? show(overlay, NULL, &drawn_serial) : ESP_OK;
            // A map the sleeping panel never took blocks the next publish, which is the Update screen.
            if (overlay != NULL && !overlay->opaque) {
                ui_kiosk_shown(overlay->serial);
            }
            ui_kiosk_release();
            if (relight && painted == ESP_OK && drawn_serial != 0) {
                relight = false;
                drv_lcd_backlight(atomic_load(&s_brightness_pct));
            }
            ui_kiosk_wait_publish(COVER_WAIT_MS);
            continue;
        }
        // A silent sensor must not freeze the screens: they go on the ground until frames return.
        if (stalled) {
            if (overlay != NULL && overlay->serial != drawn_serial) {
                last_blit = drv_lcd_paint(overlay, ui_kiosk_ground_rgb565());
                drawn_serial = overlay->serial;
                ui_kiosk_shown(overlay->serial);
            }
            ui_kiosk_release();
            if (relight && last_blit == ESP_OK && drawn_serial != 0) {
                relight = false;
                drv_lcd_backlight(atomic_load(&s_brightness_pct));
            }
            if (!drv_camera_has_frame()) {
                ui_kiosk_wait_publish(COVER_WAIT_MS);
                continue;
            }
            stalled = false;
            drawn_serial = 0;
            framed_at = esp_timer_get_time();
            ESP_LOGW(TAG, "camera sends frames again");
            continue;
        }
        // A covering screen has no video to wait for, so it is drawn on publish (KEHOACH 4.5.5h).
        if (overlay != NULL && overlay->opaque) {
            const esp_err_t painted = show(overlay, NULL, &drawn_serial);
            ui_kiosk_release();
            if (painted != last_blit) {
                ESP_LOGE(TAG, "paint %s", esp_err_to_name(painted));
                last_blit = painted;
            }
            if (ui_kiosk_wait_publish(COVER_WAIT_MS)) {
                continue;
            }
            overlay = ui_kiosk_hold();
        }
        camera_fb_t *frame = drv_camera_grab();
        if (frame == NULL) {
            ui_kiosk_release();
            const int64_t silent_ms = (esp_timer_get_time() - framed_at) / 1000;
            if (silent_ms >= CAMERA_STALL_MS) {
                stalled = true;
                drawn_serial = 0;
                ESP_LOGE(TAG, "no frame for %lld ms: screens go on without video", (long long)silent_ms);
            }
            // Spinning at this priority starves idle and trips the watchdog, so a dry pool costs one tick.
            vTaskDelay(1);
            continue;
        }
        framed_at = esp_timer_get_time();
        drv_camera_expose(frame);
        const esp_err_t err = show(overlay, frame, &drawn_serial);
        ui_kiosk_release();
        offer_to_ai(wiring->frames, frame);
        if (relight && err == ESP_OK) {
            relight = false;
            drv_lcd_backlight(atomic_load(&s_brightness_pct));
        }
        if (err != last_blit) {
            ESP_LOGE(TAG, "blit %s", esp_err_to_name(err));
            last_blit = err;
        }
        if (++frames >= RATE_WINDOW_FRAMES) {
            report_rate(frames, esp_timer_get_time() - window_started);
            window_started = esp_timer_get_time();
            frames = 0;
        }
    }
}

// Only svc_vision knows which gate a face failed, and a screen that guesses will
// claim work the pipeline is not doing (KEHOACH 4.5.5h.1).
static ui_kiosk_stage_t stage_of(svc_vision_kind_t kind)
{
    switch (kind) {
        case SVC_VISION_NO_FACE:
            return UI_KIOSK_STAGE_NO_FACE;
        case SVC_VISION_FACE_SMALL:
            return UI_KIOSK_STAGE_TOO_FAR;
        case SVC_VISION_FACE_OUT_OF_FRAME:
            return UI_KIOSK_STAGE_TOO_CLOSE;
        case SVC_VISION_FACE_OFF_GUIDE:
            return UI_KIOSK_STAGE_OFF_GUIDE;
        case SVC_VISION_FACE_SETTLED:
            return UI_KIOSK_STAGE_SETTLED;
        default:
            return UI_KIOSK_STAGE_WORKING;
    }
}

// svc_vision calls this the moment detect has run, which is what keeps the box
// on the glass half a second fresher than the whole step (KEHOACH 4.5.5d).
static void on_seen(const svc_vision_box_t *boxes, uint8_t count, uint32_t track,
                    svc_vision_kind_t stage, void *ctx)
{
    (void)ctx;
    ui_kiosk_on_faces(&boxes[0].box[0], count, s_seen_width, s_seen_height,
                      count > 0 ? boxes[0].yaw : 0.0f, track);
    ui_kiosk_on_stage(stage_of(stage));
}

static void ai_task(void *arg)
{
    const app_wiring_t *wiring = arg;
    svc_vision_on_seen(on_seen, NULL);
    const esp_err_t watched = esp_task_wdt_add(NULL);
    ESP_LOGI(TAG, "ai on core %d, watchdog %s", AI_TASK_CORE, esp_err_to_name(watched));
    bool had_face = false;
    bool working = true;

    for (;;) {
        // An operator screen holds the kiosk for its operator: nobody is checked in under it (KEHOACH 5.4).
        const char *off = rest_level() == REST_ALL ? "resting"
                          : ui_kiosk_update_covers() ? "updating"
                          : ui_kiosk_screen_covers() ? "under an operator screen" : NULL;
        if (off != NULL) {
            esp_task_wdt_reset();
            camera_fb_t *stale = NULL;
            // Holding one of four buffers for a minute starves the sensor.
            while (xQueueReceive(wiring->frames, &stale, 0) == pdTRUE) {
                drv_camera_release(stale);
            }
            if (working) {
                working = false;
                had_face = false;
                s_seen_width = 0;
                ui_kiosk_on_faces(NULL, 0, 0, 0, 0.0f, 0);
                ui_kiosk_on_stage(UI_KIOSK_STAGE_NO_FACE);
                ESP_LOGI(TAG, "models off, %s, %lld ms since %s", off, (long long)asleep_for_ms(),
                         atomic_load(&s_awake_by));
            }
            vTaskDelay(pdMS_TO_TICKS(REST_POLL_MS));
            continue;
        }
        if (!working) {
            working = true;
            ESP_LOGI(TAG, "models awake");
        }
        camera_fb_t *frame = NULL;
        // A dry queue is the camera's fault: the wdt is fed so the panic names the stalled task (KEHOACH 5.1).
        if (xQueueReceive(wiring->frames, &frame, pdMS_TO_TICKS(FRAME_WAIT_MS)) != pdTRUE) {
            esp_task_wdt_reset();
            ESP_LOGE(TAG, "no frame in %d ms", FRAME_WAIT_MS);
            note_fault(DEVICE_EVENT_TYPE_CAMERA_FAULT, ESP_ERR_TIMEOUT, "no frame from the sensor");
            continue;
        }
        svc_vision_result_t result = { 0 };
        s_seen_width = frame->width;
        s_seen_height = frame->height;
        const esp_err_t err = svc_vision_step(frame, &result);
        if ((result.faces > 0) != had_face) {
            had_face = result.faces > 0;
            ESP_LOGI(TAG, "face %s, %u seen", had_face ? "in" : "out", (unsigned)result.faces);
        }
        drv_camera_release(frame);
        esp_task_wdt_reset();
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "vision step %s", esp_err_to_name(err));
        } else if (result.kind != SVC_VISION_NONE) {
            ESP_LOGI(TAG, "verdict %d, face %dx%d px at %d,%d yaw %+.2f, live %.3f, surface %.3f, match %.3f, id %u",
                     (int)result.kind,
                     (int)(result.primary.box[2] - result.primary.box[0]),
                     (int)(result.primary.box[3] - result.primary.box[1]),
                     (int)result.primary.box[0], (int)result.primary.box[1], result.primary.yaw,
                     result.live_score, result.surface_score, result.match_score, (unsigned)result.employee_id);
            if (ui_kiosk_enrolling()) {
                // A refused sample must still reach the glass, or the screen waits mute (KEHOACH 4.5.5h.2).
                if (result.kind == SVC_VISION_SPOOF) {
                    ui_kiosk_enrol_refused();
                }
            // The step that kept a sample matched that very sample, which is no check-in.
            } else if (!result.enrol_kept) {
                note_verdict(&result);
                // A dropped MATCH is an attendance nobody ever records (KEHOACH 5.3).
                if (xQueueSend(wiring->results, &result, pdMS_TO_TICKS(RESULT_WAIT_MS)) != pdTRUE) {
                    ESP_LOGE(TAG, "result %d dropped, attend queue full", (int)result.kind);
                }
            }
        }
        // Only IDLE1 feeds its own watchdog slot, so it needs a turn (KEHOACH 5.1).
        vTaskDelay(1);
    }
}

// ui_kiosk owns every control on the glass; this task only says where the finger went.
static void touch_task(void *arg)
{
    (void)arg;
    bool held = false;
    bool gap = false;                     // a read failed with a finger down
    bool waking = false;                  // the press that lit a dark panel
    int failed = 0;
    int64_t reset_ms = 0;
    for (;;) {
        // A held finger is read on a clock, so a lift the controller never flags still lands.
        if (held) {
            vTaskDelay(pdMS_TO_TICKS(TOUCH_POLL_MS));
        } else {
            drv_touch_wait(TOUCH_IDLE_WAIT_MS);
        }
        drv_touch_point_t points[TOUCH_POINTS];
        uint8_t count = 0;
        // A failed read says nothing about the finger: reporting a lift types a key twice.
        if (drv_touch_read(points, TOUCH_POINTS, &count) != ESP_OK) {
            gap = gap || held;
            // A controller that stops answering stays that way until RST resets it.
            const int64_t now_ms = esp_timer_get_time() / 1000;
            if (++failed >= TOUCH_FAILS_TO_RESET && now_ms - reset_ms > TOUCH_RESET_GAP_MS) {
                failed = 0;
                reset_ms = now_ms;
                ESP_LOGW(TAG, "touch controller reset: %s", esp_err_to_name(drv_touch_restart()));
            }
            continue;
        }
        failed = 0;
        const bool pressed = count > 0;
        // Nobody saw where a press on a dark panel landed, so it only wakes it (KEHOACH 5.4).
        waking = waking || (pressed && !held && rest_level() == REST_ALL);
        held = pressed;
        if (pressed) {
            stay_awake("touch");
        }
        if (waking) {
            waking = pressed;
            gap = false;
            continue;
        }
        // A press that spanned failed reads may have lifted at any point in them.
        if (gap && !pressed) {
            gap = false;
            ui_kiosk_on_touch_lost();
            continue;
        }
        gap = false;
        if (!pressed) {
            ui_kiosk_on_touch(false, 0, 0);
            continue;
        }
        ui_kiosk_on_touch(true, points[0].x, points[0].y);
    }
}

// Main is the one layer that can see all of these, and none of them costs a
// flash read, so the page stays cheap to refresh (KEHOACH 4.5.5h.4).
static void say(ui_kiosk_fact_t *fact, ui_kiosk_fact_kind_t kind, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    fact->kind = kind;
    vsnprintf(fact->value, sizeof(fact->value), fmt, args);
    va_end(args);
}

static void show_facts(void)
{
    ui_kiosk_fact_t fact[UI_KIOSK_FACTS];
    const esp_app_desc_t *app = esp_app_get_description();
    char device_id[STORAGE_DEVICE_ID_CAP] = { 0 };
    sys_storage_device_id(device_id, sizeof(device_id));
    int n = 0;
    say(&fact[n++], UI_KIOSK_FACT_VERSION, "%s", app != NULL ? app->version : "?");
    say(&fact[n++], UI_KIOSK_FACT_DEVICE_ID, "%s", device_id);
    say(&fact[n++], UI_KIOSK_FACT_ENROLLED, "%u", (unsigned)svc_facedb_count());
    say(&fact[n++], UI_KIOSK_FACT_RECORDS, "%" PRIu32, svc_attendance_records());
    say(&fact[n++], UI_KIOSK_FACT_WIFI_DROPS, "%" PRIu32, net_wifi_disconnects());
    say(&fact[n++], UI_KIOSK_FACT_WAKE_WITHIN, "%" PRIu32 " cm", atomic_load(&s_gate_mm) / 10);
    if ((xEventGroupGetBits(app_wiring()->flags) & APP_EG_AI_READY) != 0) {
        say(&fact[n++], UI_KIOSK_FACT_MIN_FACE, "%d px", svc_vision_face_min_px());
    } else {
        const esp_err_t models = app_boot_models_error();
        say(&fact[n++], UI_KIOSK_FACT_RECOGNITION, "%s", models != ESP_OK ? esp_err_to_name(models) : "-");
    }
    say(&fact[n++], UI_KIOSK_FACT_RAM_FREE, "%u KB",
        (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) / 1024));
    ui_kiosk_set_facts(fact, n);
}

static void show_net(void)
{
    ui_kiosk_net_t net = { 0 };
    net.joined = net_wifi_is_connected();
    if (net.joined) {
        net_wifi_ssid(net.ssid, sizeof(net.ssid));
        net_wifi_rssi_dbm(&net.rssi_dbm);
    }
    net.broker = net_mqtt_is_up();
    net.clock_trusted = sys_time_trusted();
    ui_kiosk_set_net(&net);
}

// The lamp and the amplifier answer every touch so the operator sees what they
// are turning; NVS hears only the touch that ends the drag (KEHOACH 4.5.5h.4).
static void take_levels(void)
{
    ui_kiosk_level_t which = UI_KIOSK_LEVEL_BRIGHTNESS;
    uint8_t percent = 0;
    bool settled = false;
    while (ui_kiosk_take_level(&which, &percent, &settled)) {
        const bool lamp = which == UI_KIOSK_LEVEL_BRIGHTNESS;
        if (lamp) {
            atomic_store(&s_brightness_pct, percent);
            drv_lcd_backlight(percent);
        } else {
            drv_audio_set_volume(percent);
        }
        if (settled) {
            sys_storage_set_u32(STORAGE_NS_UI, lamp ? STORAGE_KEY_BRIGHTNESS : STORAGE_KEY_VOLUME, percent);
        }
    }
}

// The picker runs on ui_task, so the one NVS write lands off the paint path.
static void take_language(void)
{
    const char *picked = NULL;
    if (ui_kiosk_take_language(&picked)) {
        sys_storage_set_str(STORAGE_NS_UI, STORAGE_KEY_LANG, picked);
    }
}

static void show_people(void)
{
    svc_facedb_person_t table[UI_KIOSK_PEOPLE_ROWS];
    ui_kiosk_person_t rows[UI_KIOSK_PEOPLE_ROWS];
    size_t total = 0;
    size_t first = (size_t)ui_kiosk_people_first();
    size_t found = svc_facedb_people(table, UI_KIOSK_PEOPLE_ROWS, first, &total);
    // A table that shrank under the page lands the page on its last rows.
    if (found == 0 && first > 0 && total > 0) {
        first = total > UI_KIOSK_PEOPLE_ROWS ? total - UI_KIOSK_PEOPLE_ROWS : 0;
        found = svc_facedb_people(table, UI_KIOSK_PEOPLE_ROWS, first, &total);
    }
    for (size_t i = 0; i < found; ++i) {
        rows[i].employee_id = table[i].employee_id;
        rows[i].templates = table[i].templates;
        memcpy(rows[i].name, table[i].name, sizeof(rows[i].name));
    }
    ui_kiosk_set_people(rows, (int)found, (int)first, (int)total);
}

// The pending list belongs to sync_task, which also holds the broker link.
static void hand_roster(const app_wiring_t *wiring, app_roster_source_t source, int op,
                        uint32_t employee_id, const char *name)
{
    app_roster_t *handed = &s_scratch->handed;
    memset(handed, 0, sizeof(*handed));
    handed->source = (uint8_t)source;
    handed->op = op;
    handed->employee_id = employee_id;
    strlcpy(handed->name, name != NULL ? name : "", sizeof(handed->name));
    if (xQueueSend(wiring->roster, handed, pdMS_TO_TICKS(ROSTER_OFFER_WAIT_MS)) != pdTRUE) {
        note_fault(DEVICE_EVENT_TYPE_STORAGE_FAULT, ESP_ERR_TIMEOUT, "roster request dropped");
    }
}

// An image that fails silently is one nobody can account for, so the reason
// leaves the kiosk while the kiosk is still the one running.
static void ota_refused(const ota_manifest_t *offer, const char *why)
{
    strlcpy(s_ota_release, offer->release_id, sizeof(s_ota_release));
    app_event_t event = { 0 };
    event.type = DEVICE_EVENT_TYPE_OTA_FAILED;
    event.severity = DEVICE_EVENT_SEVERITY_ERROR;
    strlcpy(event.note, why, sizeof(event.note));
    note_event(&event);
    ESP_LOGE(TAG, "ota %s refused: %s", offer->release_id, why);
}

static ui_kiosk_update_why_t why_shown(net_ota_fault_t fault)
{
    switch (fault) {
    case NET_OTA_FAULT_NETWORK: return UI_KIOSK_UPDATE_WHY_NETWORK;
    case NET_OTA_FAULT_DIGEST: return UI_KIOSK_UPDATE_WHY_DIGEST;
    case NET_OTA_FAULT_REFUSED: return UI_KIOSK_UPDATE_WHY_REFUSED;
    case NET_OTA_FAULT_TOO_BIG: return UI_KIOSK_UPDATE_WHY_TOO_BIG;
    default: return UI_KIOSK_UPDATE_WHY_OTHER;
    }
}

static ui_kiosk_update_t update_phase(void)
{
    switch (net_ota_phase()) {
    case NET_OTA_PHASE_FETCHING: return UI_KIOSK_UPDATE_FETCHING;
    case NET_OTA_PHASE_CHECKING: return UI_KIOSK_UPDATE_CHECKING;
    default: return UI_KIOSK_UPDATE_CONNECTING;
    }
}

static ui_kiosk_ticket_t ticket_shown(net_provision_answer_t answer)
{
    switch (answer) {
    case NET_PROVISION_WAITING: return UI_KIOSK_TICKET_WAITING;
    case NET_PROVISION_REFUSED: return UI_KIOSK_TICKET_REFUSED;
    case NET_PROVISION_DISABLED: return UI_KIOSK_TICKET_NO_TOKEN;
    default: return UI_KIOSK_TICKET_OFFLINE;
    }
}

// A 202 is a live server waiting on a person, so it sets the pace; only errors back off (KEHOACH 7.3).
static uint32_t ticket_pause_ms(net_provision_answer_t answer, uint32_t poll_s, uint32_t *failures)
{
    if (answer == NET_PROVISION_WAITING && poll_s > 0) {
        *failures = 0;
        return net_provision_poll_ms(poll_s, esp_random());
    }
    // Only a person or a new image fixes a refused batch, so those ask at the ceiling.
    const bool hopeless = answer == NET_PROVISION_REFUSED || answer == NET_PROVISION_DISABLED;
    return net_provision_wait_ms(hopeless ? UINT32_MAX : (*failures)++, esp_random());
}

// Blocks until a person approves the kiosk; attendance queues offline meanwhile (KEHOACH 7.3).
static void fetch_ticket(const app_wiring_t *wiring)
{
    char id[STORAGE_DEVICE_ID_CAP] = { 0 };
    sys_storage_device_id(id, sizeof(id));
    for (uint32_t failures = 0;;) {
        uint32_t poll_s = 0;
        const net_provision_answer_t answer = net_provision_register(&poll_s);
        if (answer == NET_PROVISION_GRANTED) {
            break;
        }
        // Read after the ask: a spent code has just been replaced (KEHOACH 7.3).
        char claim[8] = { 0 };
        if (answer == NET_PROVISION_WAITING) {
            net_provision_claim(claim, sizeof(claim));
        }
        ui_kiosk_set_ticket(ticket_shown(answer), id, claim);
        const uint32_t pause_ms = ticket_pause_ms(answer, poll_s, &failures);
        if (answer == NET_PROVISION_UNREACHABLE && !net_wifi_is_connected()) {
            // No link at all: ask the moment it returns, not at the end of the backoff.
            const esp_err_t link = net_wifi_wait_connected(pause_ms);
            failures = link == ESP_OK ? 0 : failures;
            if (link != ESP_ERR_INVALID_STATE) {
                continue;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(pause_ms));
    }
    ESP_LOGI(TAG, "ticket collected, dialling the broker");
    ui_kiosk_set_ticket(UI_KIOSK_TICKET_HELD, NULL, "");
    xEventGroupClearBits(wiring->flags, APP_EG_NEED_TICKET);
    start_broker();
}

// A dead ticket takes the face table with it: the server holds every template,
// and the heartbeat after re-approval reports version 0 to be sent all of them (KEHOACH 7.3).
static void ticket_died(const app_wiring_t *wiring)
{
    static const app_roster_t wipe = {
        .op = ENROLL_PAYLOAD_OP_REPLACE_ALL,
        .roster_version = 0,
        .has_roster_version = true,
        .source = APP_ROSTER_PURGE,
    };
    net_provision_forget();
    if (xQueueSend(wiring->roster, &wipe, pdMS_TO_TICKS(ROSTER_WIPE_WAIT_MS)) != pdTRUE) {
        note_fault(DEVICE_EVENT_TYPE_STORAGE_FAULT, ESP_ERR_TIMEOUT, "face table wipe not queued");
    }
    xEventGroupClearBits(wiring->flags, APP_EG_RENEW_TICKET);
    xEventGroupSetBits(wiring->flags, APP_EG_NEED_TICKET);
}

static void recheck_ticket(const app_wiring_t *wiring, int64_t *checked_ms)
{
    xEventGroupClearBits(wiring->flags, APP_EG_BROKER_REFUSED);
    const int64_t now_ms = esp_timer_get_time() / 1000;
    if (net_mqtt_login() != NET_MQTT_LOGIN_TICKET ||
        (*checked_ms != 0 && now_ms - *checked_ms < TICKET_RECHECK_MS)) {
        return;
    }
    *checked_ms = now_ms;
    net_mqtt_stop();
    if (net_provision_check() == NET_PROVISION_REFUSED) {
        ESP_LOGW(TAG, "api says the ticket is dead, wiping faces and registering again");
        ticket_died(wiring);
        return;
    }
    start_broker();
}

typedef struct {
    int64_t next_ms;                      // esp_timer ms of the next look or try
    uint32_t failures;
} renewal_t;

typedef struct {
    bool linked;                          // the broker link at the last look
    bool owed;                            // the link came up since the last pass
    int64_t last_ms;
} voice_pass_t;

// Four wake-ups of KEHOACH 7.8; a pass only compares two lists, so a spare one costs a GET.
static bool voice_sync_due(EventBits_t flags, voice_pass_t *pass, int64_t now_ms)
{
    const bool linked = (flags & APP_EG_MQTT_OK) != 0;
    pass->owed = pass->owed || (linked && !pass->linked);
    pass->linked = linked;
    // A build on trial signs for its slot first: a reset mid-pass would send it back (KEHOACH 7.8).
    if (!linked || net_mqtt_login() != NET_MQTT_LOGIN_TICKET || now_ms < VOICE_FIRST_PASS_MS ||
        net_ota_on_trial()) {
        return false;
    }
    if ((flags & APP_EG_SYNC_VOICES) != 0 || pass->owed) {
        return true;
    }
    const int64_t roster_ms = atomic_load(&s_roster_at_ms);
    if (roster_ms > pass->last_ms && now_ms - roster_ms >= VOICE_ROSTER_SETTLE_MS) {
        return true;
    }
    return now_ms - pass->last_ms >= VOICE_SYNC_EVERY_MS;
}

static void sync_voices(const app_wiring_t *wiring, voice_pass_t *pass, int64_t now_ms)
{
    xEventGroupClearBits(wiring->flags, APP_EG_SYNC_VOICES);
    pass->owed = false;
    pass->last_ms = now_ms;
    // At its own priority a TLS handshake's software ECC starves IDLE0 past the watchdog (KEHOACH 7.8).
    const UBaseType_t own = uxTaskPriorityGet(NULL);
    vTaskPrioritySet(NULL, tskIDLE_PRIORITY);
    const esp_err_t synced = svc_voice_sync();
    vTaskPrioritySet(NULL, own);
    if (synced != ESP_OK) {
        ESP_LOGW(TAG, "voice sync: %s", esp_err_to_name(synced));
    }
}

// With no NTP the check call's Date is the clock the ticket is read by, so a
// kiosk behind a firewall still renews ahead of day 90 (KEHOACH 7.3).
static bool clock_probe_due(EventBits_t flags, renewal_t *probe, int64_t now_ms)
{
    if ((flags & APP_EG_WIFI_OK) == 0 || sys_time_source() == SYS_TIME_SOURCE_RTC_NTP ||
        net_mqtt_login() != NET_MQTT_LOGIN_TICKET) {
        return false;
    }
    if (probe->next_ms == 0) {
        probe->next_ms = now_ms + CLOCK_PROBE_GRACE_MS;
    }
    return now_ms >= probe->next_ms;
}

static void probe_clock(const app_wiring_t *wiring, renewal_t *probe, int64_t now_ms)
{
    net_mqtt_stop();
    const net_provision_answer_t answer = net_provision_check();
    if (answer == NET_PROVISION_REFUSED) {
        ESP_LOGW(TAG, "api says the ticket is dead, wiping faces and registering again");
        ticket_died(wiring);
        return;
    }
    // An api that answered with no usable Date will not grow one in a few minutes.
    const bool retry = !sys_time_trusted() && answer == NET_PROVISION_UNREACHABLE;
    const uint32_t attempt = probe->failures;
    probe->failures = retry ? probe->failures + 1 : 0;
    probe->next_ms =
        now_ms + (retry ? net_provision_wait_ms(attempt, esp_random()) : CLOCK_PROBE_EVERY_MS);
    ESP_LOGI(TAG, "clock asked of the api: source %d, next in %lld s", (int)sys_time_source(),
             (long long)(probe->next_ms - now_ms) / 1000);
    start_broker();
}

// The exp is the ticket's own, so only a clock NTP or the api vouches for may judge it (KEHOACH 7.3).
static bool renewal_due(const app_wiring_t *wiring, EventBits_t flags, renewal_t *renewal,
                        int64_t now_ms)
{
    const bool asked = (flags & APP_EG_RENEW_TICKET) != 0;
    if (now_ms < renewal->next_ms || (!asked && !sys_time_trusted())) {
        return false;
    }
    uint32_t exp_s = 0;
    const bool due = asked || (net_provision_held_exp(&exp_s) == ESP_OK &&
                               net_provision_renew_due(exp_s, sys_time_now_ms()));
    if (due && net_mqtt_login() == NET_MQTT_LOGIN_TICKET) {
        return true;
    }
    xEventGroupClearBits(wiring->flags, APP_EG_RENEW_TICKET);
    renewal->next_ms = now_ms + RENEW_LOOK_MS;
    return false;
}

static void renew_ticket(const app_wiring_t *wiring, renewal_t *renewal, int64_t now_ms)
{
    net_mqtt_stop();
    const net_provision_answer_t answer = net_provision_renew();
    if (answer == NET_PROVISION_REFUSED) {
        ESP_LOGW(TAG, "api refused the renewal, wiping faces and registering again");
        ticket_died(wiring);
        return;
    }
    const bool renewed = answer == NET_PROVISION_GRANTED;
    if (renewed) {
        ESP_LOGI(TAG, "ticket renewed, dialling the broker with it");
        xEventGroupClearBits(wiring->flags, APP_EG_RENEW_TICKET);
    }
    // A fresh ticket is weeks from due; the ceiling only keeps a bad exp from looping.
    const uint32_t attempt = renewed ? UINT32_MAX : renewal->failures;
    renewal->failures = renewed ? 0 : renewal->failures + 1;
    renewal->next_ms = now_ms + net_provision_wait_ms(attempt, esp_random());
    start_broker();
}

// The broker link is dropped for every HTTPS exchange: a second TLS session does
// not fit beside it, and a firmware install ends in a reboot anyway (KEHOACH 5.2).
static void ota_task(void *arg)
{
    const app_wiring_t *wiring = arg;
    int64_t checked_ms = 0;
    renewal_t renewal = { 0 };
    renewal_t probe = { 0 };
    voice_pass_t voices = { 0 };
    for (;;) {
        const EventBits_t flags = xEventGroupGetBits(wiring->flags);
        if (flags & APP_EG_NEED_TICKET) {
            fetch_ticket(wiring);
            continue;
        }
        if (flags & APP_EG_BROKER_REFUSED) {
            recheck_ticket(wiring, &checked_ms);
        }
        const int64_t now_ms = esp_timer_get_time() / 1000;
        if (clock_probe_due(flags, &probe, now_ms)) {
            probe_clock(wiring, &probe, now_ms);
            continue;
        }
        if (renewal_due(wiring, flags, &renewal, now_ms)) {
            renew_ticket(wiring, &renewal, now_ms);
            continue;
        }
        if (voice_sync_due(flags, &voices, now_ms)) {
            sync_voices(wiring, &voices, now_ms);
            continue;
        }
        ota_manifest_t offer;
        if (xQueueReceive(wiring->ota, &offer, pdMS_TO_TICKS(TICKET_POLL_MS)) != pdTRUE) {
            continue;
        }
        const bool models = offer.target == OTA_MANIFEST_TARGET_MODELS;
        // An offer refused ahead of the first byte leaves the panel to check-ins (KEHOACH 7.7).
        if (!models && offer.target != OTA_MANIFEST_TARGET_FIRMWARE) {
            ota_refused(&offer, "ASSETS has no path yet");
            continue;
        }
        if (offer.has_min_fw_version && !fw_at_least(offer.min_fw_version)) {
            ota_refused(&offer, "this build is older than the image asks for");
            continue;
        }
        // Rebooting to try models would also reboot a firmware nobody confirmed yet (KEHOACH 7.7).
        if (models && net_ota_on_trial()) {
            ota_refused(&offer, "FIRMWARE_ON_TRIAL");
            continue;
        }
        const net_ota_image_t image = {
            .url = offer.url,
            .sha256 = offer.sha256,
            .size_bytes = (size_t)offer.size_bytes,
            .origin = CONFIG_NET_PROVISION_API_URL,
        };
        char why[NET_OTA_WHY_CAP] = { 0 };
        // Vetted while the link is up, so a manifest refused on arithmetic costs no broker connection.
        if (net_ota_check(&image, models, why, sizeof(why)) != ESP_OK) {
            ota_refused(&offer, why);
            continue;
        }
        ESP_LOGW(TAG, "ota %s: %s, %lld bytes", offer.release_id, offer.version,
                 (long long)offer.size_bytes);
        ui_kiosk_set_update(UI_KIOSK_UPDATE_CONNECTING, 0, offer.version, UI_KIOSK_UPDATE_WHY_OTHER);
        xEventGroupSetBits(wiring->flags, APP_EG_OTA_RUNNING);
        net_mqtt_stop();
        esp_err_t took = models ? net_ota_models(&image, why, sizeof(why))
                                : net_ota_firmware(&image, why, sizeof(why));
        if (took == ESP_OK && models) {
            took = arm_spare_models();
            if (took != ESP_OK) {
                strlcpy(why, "the slot would not arm", sizeof(why));
            }
        }
        xEventGroupClearBits(wiring->flags, APP_EG_OTA_RUNNING);
        if (took != ESP_OK) {
            ESP_LOGE(TAG, "ota %s failed: %s (%s)", offer.release_id, why,
                     esp_err_to_name(took));
            // The link comes back so the failure can be reported at all.
            start_broker();
            ui_kiosk_set_update(UI_KIOSK_UPDATE_FAILED, 0, offer.version, why_shown(net_ota_fault()));
            ota_refused(&offer, why);
            continue;
        }
        if (!models) {
            // The next boot reads it back: this version means done, any other a rollback (KEHOACH 7.7).
            sys_storage_set_str(STORAGE_NS_SYS, NVS_OTA_TO, offer.version);
        }
        ESP_LOGW(TAG, "ota %s armed, rebooting into it", offer.release_id);
        // The dark seconds of the reboot look like a fault unless the panel says why first.
        ui_kiosk_set_update(UI_KIOSK_UPDATE_RESTARTING, 100, NULL, UI_KIOSK_UPDATE_WHY_OTHER);
        vTaskDelay(pdMS_TO_TICKS(OTA_REBOOT_WAIT_MS));
        esp_restart();
    }
}

// A session is named by when it began; with no wall clock the boot clock still keeps two apart.
static int64_t session_start_ms(void)
{
    const int64_t wall_ms = sys_time_now_ms();
    return wall_ms > 0 ? wall_ms : esp_timer_get_time() / 1000 + 1;
}

static void speak_of(const app_wiring_t *wiring, app_sound_t sound, uint32_t employee_id)
{
    const app_sound_request_t ask = { .sound = sound, .employee_id = employee_id };
    if (xQueueSend(wiring->sounds, &ask, 0) != pdTRUE) {
        ESP_LOGW(TAG, "voice %d dropped, audio queue full", (int)sound);
    }
}

static void speak(const app_wiring_t *wiring, app_sound_t sound)
{
    speak_of(wiring, sound, 0);
}

// Each prompt is said once a sample; a fresh capture or a refusal clears the record (KEHOACH 6.2.8).
static void say_cue(const app_wiring_t *wiring, ui_kiosk_cue_t cue, ui_kiosk_cue_t *said)
{
    static const app_sound_t kSound[] = {
        [UI_KIOSK_CUE_LOOK_AHEAD] = APP_SOUND_LOOK_AHEAD,
        [UI_KIOSK_CUE_TURN_LEFT] = APP_SOUND_TURN_LEFT,
        [UI_KIOSK_CUE_TURN_RIGHT] = APP_SOUND_TURN_RIGHT,
    };
    if (cue == UI_KIOSK_CUE_NONE) {
        *said = UI_KIOSK_CUE_NONE;
        return;
    }
    if (cue == *said) {
        return;
    }
    *said = cue;
    speak(wiring, kSound[cue]);
}

static void drop_bank(uint32_t employee_id, uint16_t bank)
{
    for (uint16_t idx = bank; idx < bank + ENROL_SAMPLES; ++idx) {
        svc_facedb_remove_template(employee_id, idx);
    }
}

// The screens ask for a face and svc_vision answers with the next one it
// embeds, so the enrol flow needs no camera path of its own (KEHOACH 4.5.5h).
static void ui_task(void *arg)
{
    const app_wiring_t *wiring = arg;
    bool armed = false;
    bool enrolling = false;
    uint32_t new_employee = 0;
    char new_name[STORAGE_NAME_CAP] = { 0 };
    // A retake fills the bank the person is not using, so the old one matches until it is done (KEHOACH 7.5).
    uint16_t bank = 0;
    int64_t session_ms = 0;
    uint32_t ticket = 0;
    uint32_t owed_employee = 0;           // a bank to drop once the step in flight is over
    uint16_t owed_bank = 0;
    ui_kiosk_cue_t said = UI_KIOSK_CUE_NONE;
    // A wake relights the panel at this level, so it starts as the one NVS holds.
    atomic_store(&s_brightness_pct, app_boot_brightness_pct());

    for (;;) {
        const uint32_t tick_ms =
            rest_level() == REST_ALL ? UI_REST_TICK_MS : UI_TICK_MS;
        vTaskDelay(pdMS_TO_TICKS(tick_ms));
        ui_kiosk_tick(tick_ms);
        say_cue(wiring, ui_kiosk_capture_cue(), &said);
        const bool now_enrolling = ui_kiosk_enrolling();
        // A capture that failed or closed takes back the face it asked for (KEHOACH 4.5.5h.2).
        if (armed && !ui_kiosk_enrol_wanted()) {
            armed = false;
            ticket = svc_vision_enrol_cancel();
        }
        if (enrolling && !now_enrolling) {
            // The enrolled track already matched, and a matched track is never verified again (KEHOACH 4.5.5d).
            svc_vision_reset();
            // Leaving early drops this session's samples and leaves any older ones matching.
            if (new_employee != 0 && !ui_kiosk_enrol_complete()) {
                owed_employee = new_employee;
                owed_bank = bank;
            }
            new_employee = 0;
            new_name[0] = '\0';
        }
        enrolling = now_enrolling;
        // The step running at the cancel can still keep one sample, so the bank goes after it.
        if (owed_employee != 0 && svc_vision_settled(ticket)) {
            drop_bank(owed_employee, owed_bank);
            ESP_LOGW(TAG, "enrol %" PRIu32 " left unfinished, dropped: %s", owed_employee,
                     esp_err_to_name(svc_facedb_persist()));
            owed_employee = 0;
        }
        if (armed && !svc_vision_enrol_pending()) {
            armed = false;
            ui_kiosk_enrol_kept();
            if (ui_kiosk_enrol_complete()) {
                const int64_t started_us = esp_timer_get_time();
                svc_facedb_seal_session(new_employee, bank, ENROL_SAMPLES, session_ms);
                svc_facedb_keep_session(new_employee, session_ms);
                const esp_err_t saved = svc_facedb_persist();
                ESP_LOGI(TAG, "enrol %" PRIu32 " saved in %lld ms: %s", new_employee,
                         (long long)((esp_timer_get_time() - started_us) / 1000),
                         esp_err_to_name(saved));
                if (saved == ESP_OK) {
                    speak_of(wiring, APP_SOUND_SAVED, new_employee);
                    hand_roster(wiring, APP_ROSTER_CAPTURED, ENROLL_PAYLOAD_OP_UPSERT, new_employee,
                                new_name);
                }
            }
        }
        // A menu return is routine; a face outliving every verdict it is owed means a model stopped answering.
        bool stuck = false;
        if (ui_kiosk_take_vision_reset(&stuck)) {
            svc_vision_reset();
            if (stuck) {
                ESP_LOGW(TAG, "vision restarted: a face outlived every verdict it is owed");
            }
        }
        take_levels();
        take_language();
        if (ui_kiosk_take_people_request()) {
            show_people();
        }
        uint32_t employee_id = 0;
        uint16_t template_idx = 0;
        char name[STORAGE_NAME_CAP] = { 0 };
        float yaw_min = 0.0f;
        float yaw_max = 0.0f;
        // A new session waits for the old bank to go, or it would read that bank as a held face.
        if (owed_employee != 0 ||
            !ui_kiosk_take_enrol(&employee_id, &template_idx, name, sizeof(name), &yaw_min, &yaw_max)) {
            continue;
        }
        svc_attendance_policy_t policy = { 0 };
        // Without liveness a template is a spoof wearing a name; the door's bit decides here too (KEHOACH 4.5.5h.2).
        if (ai_engine_spoof_input_bytes() == 0 &&
            (svc_attendance_policy(&policy) != ESP_OK || !policy.allow_no_spoof)) {
            ESP_LOGE(TAG, "enrol refused for %s: no spoof branch and the policy forbids it", name);
            ui_kiosk_enrol_blocked(UI_KIOSK_ENROL_NO_LIVENESS);
            continue;
        }
        // The id is the one the server assigned; a kiosk mints none (KEHOACH 7.5).
        if (employee_id == 0) {
            ESP_LOGE(TAG, "enrol refused for %s: the server assigned no id", name);
            ui_kiosk_enrol_blocked(UI_KIOSK_ENROL_NO_ID);
            continue;
        }
        if (new_employee != employee_id) {
            bank = holds_face(employee_id, 0, ENROL_SAMPLES) ? ENROL_SAMPLES : 0;
            session_ms = session_start_ms();
        }
        new_employee = employee_id;
        strlcpy(new_name, name, sizeof(new_name));
        const uint16_t slot = (uint16_t)(bank + template_idx);
        const esp_err_t asked = svc_vision_enrol_next(employee_id, slot, name, yaw_min, yaw_max);
        armed = asked == ESP_OK;
        ESP_LOGI(TAG, "enrol %u sample %u for %s: %s", (unsigned)employee_id, (unsigned)slot, name,
                 esp_err_to_name(asked));
        if (!armed) {
            ui_kiosk_enrol_blocked(UI_KIOSK_ENROL_NOT_READY);
        }
    }
}

// drv_audio plays 16 kHz 16-bit mono PCM as it stands, so any other clip is no clip (KEHOACH 6.2.8).
static bool plays_as_is(const uint8_t *fmt)
{
    uint16_t format = 0;
    uint16_t channels = 0;
    uint32_t rate = 0;
    uint16_t bits = 0;
    memcpy(&format, fmt, sizeof(format));
    memcpy(&channels, fmt + 2, sizeof(channels));
    memcpy(&rate, fmt + 4, sizeof(rate));
    memcpy(&bits, fmt + 14, sizeof(bits));
    return format == WAV_FORMAT_PCM && channels == 1 && rate == DRV_AUDIO_SAMPLE_HZ && bits == WAV_BITS;
}

// The clip is read once and kept: a grant must not wait on a file, and the
// header is walked rather than assumed because a wav carries optional chunks.
static size_t pcm_of(const uint8_t *wav, size_t len, const int16_t **pcm)
{
    if (len < WAV_HEADER_MIN || memcmp(wav, "RIFF", 4) != 0 || memcmp(wav + 8, "WAVE", 4) != 0) {
        return 0;
    }
    bool plays = false;
    size_t at = 12;
    while (at + 8 <= len) {
        uint32_t size = 0;
        memcpy(&size, wav + at + 4, sizeof(size));
        const uint8_t *body = wav + at + 8;
        const size_t have = len - (at + 8);
        if (memcmp(wav + at, "fmt ", 4) == 0) {
            plays = size >= WAV_FMT_MIN && have >= WAV_FMT_MIN && plays_as_is(body);
        } else if (memcmp(wav + at, "data", 4) == 0) {
            *pcm = (const int16_t *)body;
            return plays ? (size < have ? size : have) / sizeof(int16_t) : 0;
        }
        // A chunk claiming more than the file holds ends the walk; adding it would wrap the cursor.
        if (size > have) {
            return 0;
        }
        at += 8 + size + (size & 1u);
    }
    return 0;
}

typedef struct {
    const int16_t *pcm;
    size_t samples;
} clip_t;

static const char *const kVoice[APP_SOUND_COUNT] = {
    [APP_SOUND_OK] = "thanks",
    [APP_SOUND_LOOK_AHEAD] = "look_ahead",
    [APP_SOUND_TURN_LEFT] = "turn_left",
    [APP_SOUND_TURN_RIGHT] = "turn_right",
    [APP_SOUND_SAVED] = "saved",
    [APP_SOUND_HELLO] = "hello",
    [APP_SOUND_ADDED] = "added",
};

// Each clip starts 4-aligned in the pool, as drv_audio reads its samples as int16_t.
static size_t pool_clip(const char *path, uint8_t *pool, size_t *used, const int16_t **pcm)
{
    const size_t room = STORAGE_SOUND_POOL_BYTES - *used;
    size_t len = 0;
    if (sys_storage_read(path, pool + *used, room < STORAGE_SOUND_CAP_BYTES ? room : STORAGE_SOUND_CAP_BYTES,
                         &len) != ESP_OK) {
        return 0;
    }
    const size_t samples = pcm_of(pool + *used, len, pcm);
    if (samples > 0) {
        *used += (len + 3u) & ~(size_t)3u;
    }
    return samples;
}

// A kiosk whose assets predate the voice still sounds at the door (KEHOACH 6.2.8).
static void load_clips(const char *lang, uint8_t *pool, clip_t *clips)
{
    char path[48];
    size_t used = 0;
    memset(clips, 0, sizeof(clip_t) * APP_SOUND_COUNT);
    clips[APP_SOUND_ENROLL].samples = pool_clip(STORAGE_SOUND_OK_PATH, pool, &used, &clips[APP_SOUND_ENROLL].pcm);
    for (int s = 0; s < APP_SOUND_COUNT; ++s) {
        if (kVoice[s] != NULL) {
            snprintf(path, sizeof(path), STORAGE_SOUND_VOICE_FMT, lang, kVoice[s]);
            clips[s].samples = pool_clip(path, pool, &used, &clips[s].pcm);
        }
    }
    if (clips[APP_SOUND_OK].samples == 0) {
        clips[APP_SOUND_OK] = clips[APP_SOUND_ENROLL];
    }
    ESP_LOGI(TAG, "audio: %s clips in %u of %u bytes", lang, (unsigned)used, (unsigned)STORAGE_SOUND_POOL_BYTES);
}

static_assert(STORAGE_VOICE_SENTENCE_BYTES > STORAGE_SOUND_CAP_BYTES, "a name clip fits the sentence");

// The name file lands at the tail, its samples slide down behind "hello" and the gap,
// so one buffer holds the whole sentence and the amp wakes once (KEHOACH 7.8).
static size_t voiced_end(const int16_t *pcm, size_t samples)
{
    while (samples > 0 && abs(pcm[samples - 1]) < QUIET_LEVEL) {
        --samples;
    }
    return samples;
}

static size_t voiced_start(const int16_t *pcm, size_t samples)
{
    size_t at = 0;
    while (at < samples && abs(pcm[at]) < QUIET_LEVEL) {
        ++at;
    }
    return at;
}

// The name file lands at the tail, its samples slide down behind "hello" and the gap,
// so one buffer holds the whole sentence and the amp wakes once (KEHOACH 7.8).
static size_t sentence_of(const clip_t *head, uint32_t employee_id, uint8_t *sentence,
                          const int16_t **pcm)
{
    const size_t said = voiced_end(head->pcm, head->samples);
    const size_t kept = said + HELLO_TAIL_SAMPLES < head->samples ? said + HELLO_TAIL_SAMPLES : head->samples;
    const size_t lead = kept + NAME_GAP_SAMPLES;
    uint8_t *file = sentence + STORAGE_VOICE_SENTENCE_BYTES - STORAGE_SOUND_CAP_BYTES;
    size_t len = 0;
    const int16_t *name = NULL;
    if (said == 0 || lead * sizeof(int16_t) > (size_t)(file - sentence) ||
        sys_storage_voice_read(employee_id, file, STORAGE_SOUND_CAP_BYTES, &len) != ESP_OK) {
        return 0;
    }
    size_t named = pcm_of(file, len, &name);
    const size_t start = voiced_start(name, named);
    const size_t from = start > NAME_LEAD_SAMPLES ? start - NAME_LEAD_SAMPLES : 0;
    if (named <= from) {
        return 0;
    }
    named -= from;
    int16_t *out = (int16_t *)sentence;
    memcpy(out, head->pcm, kept * sizeof(int16_t));
    memset(out + kept, 0, NAME_GAP_SAMPLES * sizeof(int16_t));
    memmove(out + lead, name + from, named * sizeof(int16_t));
    *pcm = out;
    return lead + named;
}

static void audio_task(void *arg)
{
    const app_wiring_t *wiring = arg;
    uint8_t *pool = heap_caps_malloc(STORAGE_SOUND_POOL_BYTES, MALLOC_CAP_SPIRAM);
    uint8_t *sentence = heap_caps_malloc(STORAGE_VOICE_SENTENCE_BYTES, MALLOC_CAP_SPIRAM);
    clip_t clips[APP_SOUND_COUNT] = { 0 };
    const char *loaded = ui_kiosk_language();
    if (pool != NULL) {
        load_clips(loaded, pool, clips);
    }
    if (clips[APP_SOUND_OK].samples == 0) {
        ESP_LOGW(TAG, "audio: no clip for the door, pool %s", pool == NULL ? "not allocated" : "empty");
        note_fault(DEVICE_EVENT_TYPE_AUDIO_FAULT, pool == NULL ? ESP_ERR_NO_MEM : ESP_ERR_NOT_FOUND,
                   "no playable clip");
    }

    for (;;) {
        app_sound_request_t ask = { 0 };
        if (xQueueReceive(wiring->sounds, &ask, portMAX_DELAY) != pdTRUE ||
            (unsigned)ask.sound >= APP_SOUND_COUNT) {
            continue;
        }
        const char *lang = ui_kiosk_language();
        if (pool != NULL && strcmp(lang, loaded) != 0) {
            loaded = lang;
            load_clips(loaded, pool, clips);
        }
        const int16_t *pcm = clips[ask.sound].pcm;
        size_t samples = clips[ask.sound].samples;
        const app_sound_t head = ask.sound == APP_SOUND_OK      ? APP_SOUND_HELLO
                                 : ask.sound == APP_SOUND_SAVED ? APP_SOUND_ADDED
                                                                : APP_SOUND_COUNT;
        if (head != APP_SOUND_COUNT && ask.employee_id != 0 && sentence != NULL) {
            const int16_t *said = NULL;
            const size_t named = sentence_of(&clips[head], ask.employee_id, sentence, &said);
            if (named > 0) {
                pcm = said;
                samples = named;
            }
        }
        if (samples == 0) {
            continue;
        }
        const esp_err_t played = drv_audio_play_pcm(pcm, samples);
        if (played != ESP_OK) {
            ESP_LOGE(TAG, "audio play %s", esp_err_to_name(played));
            note_fault(DEVICE_EVENT_TYPE_AUDIO_FAULT, played, "clip did not play");
        }
    }
}

static uint32_t presence_gate_mm(void)
{
    uint32_t gate_mm = 0;
    const esp_err_t stored = sys_storage_get_u32(STORAGE_NS_VISION, STORAGE_KEY_PRESENT_MM, &gate_mm);
    if (stored != ESP_OK || gate_mm == 0) {
        gate_mm = CONFIG_VISION_SEED_PRESENT_MM;
        ESP_LOGW(TAG, "no presence gate in nvs, seeding %" PRIu32 " mm", gate_mm);
    }
    return gate_mm;
}

static void tof_task(void *arg)
{
    const app_wiring_t *wiring = arg;
    SemaphoreHandle_t ready = drv_tof_ready_signal();
    atomic_store(&s_gate_mm, presence_gate_mm());
    bool present = false;
    int settling = TOF_SETTLE_POLLS;
    int away = PRESENCE_AWAY_SAMPLES;
    int64_t heard_ms = esp_timer_get_time() / 1000;

    for (;;) {
        if (ready != NULL) {
            xSemaphoreTake(ready, pdMS_TO_TICKS(TOF_POLL_MS));
        } else {
            vTaskDelay(pdMS_TO_TICKS(TOF_POLL_MS));
        }
        uint16_t distance_mm = 0;
        bool status_ok = false;
        const esp_err_t ranged = drv_tof_read_mm(&distance_mm, &status_ok);
        const int64_t now_ms = esp_timer_get_time() / 1000;
        // Timed, not counted: a noisy ready line wakes this loop far more often than it ranges.
        if (ranged == ESP_ERR_TIMEOUT && now_ms - heard_ms > TOF_QUIET_RESET_MS) {
            heard_ms = now_ms;
            settling = TOF_SETTLE_POLLS;
            const esp_err_t back = drv_tof_restart();
            note_fault(DEVICE_EVENT_TYPE_TOF_FAULT, back == ESP_OK ? ESP_ERR_TIMEOUT : back,
                       "sensor went quiet, reset");
        }
        if (ranged == ESP_OK) {
            heard_ms = now_ms;
        }
        if (ranged != ESP_OK) {
            // A timeout is the gap between measurements; a broken sensor must not be what puts the kiosk to sleep.
            if (ranged != ESP_ERR_TIMEOUT) {
                stay_awake("tof broken");
                note_fault(DEVICE_EVENT_TYPE_TOF_FAULT, ranged, "range read failed");
            }
            continue;
        }
        // The first rangings carry nothing: one read 59 mm into an empty room (E7-T7).
        if (settling > 0) {
            --settling;
            continue;
        }
        // An empty field reads 65535 mm with a clear status (E7-T7), so a bad status counts as nobody there.
        const uint32_t reading_mm = status_ok ? distance_mm : UINT16_MAX;
        // SET_CONFIG may move the gate while the sensor runs (KEHOACH 4.6).
        const uint32_t gate_mm = atomic_load(&s_gate_mm);
        const uint32_t edge_mm = present ? gate_mm + PRESENCE_HYSTERESIS_MM : gate_mm;
        // One bad status does not say nobody is there, so absence must hold for a run of samples (KEHOACH 5.4).
        if (reading_mm <= edge_mm) {
            away = 0;
        } else if (away < PRESENCE_AWAY_SAMPLES) {
            ++away;
        }
        const bool now = away < PRESENCE_AWAY_SAMPLES;
        if (now) {
            stay_awake("tof near");
        }
        if (now == present) {
            continue;
        }
        present = now;
        const app_presence_t edge = present ? APP_PRESENCE_ON : APP_PRESENCE_OFF;
        // A lost edge strands the machine in one state, so it cannot be silent.
        if (xQueueSend(wiring->presence, &edge, pdMS_TO_TICKS(PRESENCE_WAIT_MS)) != pdTRUE) {
            ESP_LOGE(TAG, "presence %s dropped, queue full", present ? "on" : "off");
        }
        if (present) {
            xEventGroupSetBits(wiring->flags, APP_EG_PRESENT);
        } else {
            xEventGroupClearBits(wiring->flags, APP_EG_PRESENT);
        }
        ESP_LOGI(TAG, "presence %s at %" PRIu32 " mm, gate %" PRIu32 " mm",
                 present ? "on" : "off", reading_mm, edge_mm);
    }
}

static app_ui_verdict_t refusal_of(svc_vision_kind_t kind)
{
    switch (kind) {
        case SVC_VISION_SPOOF:
            return APP_UI_SPOOF;
        case SVC_VISION_UNKNOWN:
            return APP_UI_UNKNOWN;
        // A match the liveness policy refused is the one refusal with no word of its own.
        default:
            return APP_UI_DENIED;
    }
}

// The kiosk speaks for a grant and never for a refusal: a refusal is already
// on the glass, and a sound would announce it to the room (KEHOACH 6.2.8).
static void announce(const app_wiring_t *wiring, uint32_t employee_id)
{
    const app_sound_request_t ask = { .sound = APP_SOUND_OK, .employee_id = employee_id };
    if (xQueueSend(wiring->sounds, &ask, pdMS_TO_TICKS(SOUND_WAIT_MS)) != pdTRUE) {
        ESP_LOGW(TAG, "grant sound dropped, audio queue full");
    }
}

// Every answer about a face reaches the glass, tagged with its track (KEHOACH 4.5.5h.1).
static void tell(const app_wiring_t *wiring, const svc_vision_result_t *result,
                 svc_attendance_said_t said)
{
    ui_kiosk_verdict_t shown = { .track = result->track };
    if (said == SVC_ATTENDANCE_SAID_REFUSED) {
        shown.verdict = refusal_of(result->kind);
    } else if (said == SVC_ATTENDANCE_SAID_GRANTED) {
        shown.verdict = APP_UI_GRANTED;
        shown.employee_id = result->employee_id;
        memcpy(shown.name, result->name, sizeof(shown.name));
    } else if (said == SVC_ATTENDANCE_SAID_ALREADY) {
        // Quiet on purpose, but the green guide has to follow the new track (KEHOACH 4.5.5f).
        shown.verdict = APP_UI_ALREADY;
    } else {
        return;
    }
    ESP_LOGI(TAG, "told track %" PRIu32 " verdict %d on vision %d, employee %" PRIu32,
             result->track, (int)shown.verdict, (int)result->kind, result->employee_id);
    ui_kiosk_on_verdict(&shown);
    if (said == SVC_ATTENDANCE_SAID_GRANTED) {
        announce(wiring, result->employee_id);
    }
}

// A full queue costs a resend at most, since flash already holds every record
// that reaches here (KEHOACH 5.3, 6.2.6).
static void offer_uplink(const app_wiring_t *wiring)
{
    static bool said_full;
    storage_attend_record_t record;
    if (svc_attendance_last_record(&record) != ESP_OK) {
        return;
    }
    const bool sent = xQueueSend(wiring->uplink, &record, 0) == pdTRUE;
    if (!sent && !said_full) {
        ESP_LOGW(TAG, "uplink queue full from record %" PRIu32 " on, flash keeps them",
                 svc_attendance_records());
    }
    said_full = !sent;
}

static void attend_task(void *arg)
{
    const app_wiring_t *wiring = arg;
    svc_attendance_state_t last_state = svc_attendance_state();
    uint32_t records = svc_attendance_records();

    for (;;) {
        app_presence_t edge = APP_PRESENCE_OFF;
        while (xQueueReceive(wiring->presence, &edge, 0) == pdTRUE) {
            svc_attendance_on_presence(edge == APP_PRESENCE_ON);
        }
        svc_vision_result_t result;
        // Intervals run on esp_timer: the wall clock steps when a source lands (KEHOACH 4.5).
        if (xQueueReceive(wiring->results, &result, pdMS_TO_TICKS(ATTEND_TICK_MS)) == pdTRUE &&
            !ui_kiosk_screen_covers()) {
            svc_attendance_said_t said = SVC_ATTENDANCE_SAID_NOTHING;
            const esp_err_t taken = svc_attendance_on_vision(&result, esp_timer_get_time() / 1000, &said);
            if (taken != ESP_OK && taken != ESP_ERR_INVALID_STATE) {
                note_fault(DEVICE_EVENT_TYPE_STORAGE_FAULT, taken, "punch not written");
            }
            tell(wiring, &result, said);
        }
        const int64_t now_ms = esp_timer_get_time() / 1000;
        svc_attendance_tick(now_ms);

        {
            static int64_t settings_at_ms;
            // Nobody can read a sleeping panel, and the page walks the heap.
            const bool readable = rest_level() != REST_ALL;
            if (readable && now_ms - settings_at_ms > SETTINGS_REFRESH_MS) {
                settings_at_ms = now_ms;
                show_facts();
                show_net();
            }
        }
        if ((xEventGroupGetBits(wiring->flags) & APP_EG_OTA_RUNNING) != 0) {
            ui_kiosk_update_progress(update_phase(), net_ota_percent());
        }
        const svc_attendance_state_t state = svc_attendance_state();
        if (state != last_state) {
            ESP_LOGI(TAG, "attendance state %d to %d", (int)last_state, (int)state);
            last_state = state;
            // Detecting is the machine taking up somebody new (KEHOACH 4.5.5h.1).
            if (state == SVC_ATTENDANCE_DETECTING) {
                const ui_kiosk_verdict_t scanning = { .verdict = APP_UI_SCANNING };
                ui_kiosk_on_verdict(&scanning);
            }
        }
        if (svc_attendance_records() != records) {
            records = svc_attendance_records();
            offer_uplink(wiring);
        }
    }
}

typedef struct {
    TaskFunction_t entry;
    const char *name;
    uint32_t stack_bytes;
    UBaseType_t priority;
    BaseType_t core;
    EventBits_t needs;
} app_task_spec_t;

static const app_task_spec_t kTasks[] = {
    { cam_task, "cam", CAM_TASK_STACK_BYTES, CAM_TASK_PRIORITY, CAM_TASK_CORE, 0 },
    { tof_task, "tof", TOF_TASK_STACK_BYTES, TOF_TASK_PRIORITY, TOF_TASK_CORE, 0 },
    { ai_task, "ai", AI_TASK_STACK_BYTES, AI_TASK_PRIORITY, AI_TASK_CORE, APP_EG_AI_READY },
    { touch_task, "touch", TOUCH_TASK_STACK_BYTES, TOUCH_TASK_PRIORITY, TOUCH_TASK_CORE, 0 },
    { ui_task, "ui", UI_TASK_STACK_BYTES, UI_TASK_PRIORITY, UI_TASK_CORE, 0 },
    { audio_task, "audio", AUDIO_TASK_STACK_BYTES, AUDIO_TASK_PRIORITY, AUDIO_TASK_CORE, 0 },
    { attend_task, "attend", ATTEND_TASK_STACK_BYTES, ATTEND_TASK_PRIORITY, ATTEND_TASK_CORE, 0 },
    { net_task, "net", NET_TASK_STACK_BYTES, NET_TASK_PRIORITY, NET_TASK_CORE, 0 },
    { sync_task, "sync", SYNC_TASK_STACK_BYTES, SYNC_TASK_PRIORITY, SYNC_TASK_CORE, 0 },
    { ota_task, "ota", OTA_TASK_STACK_BYTES, OTA_TASK_PRIORITY, OTA_TASK_CORE, 0 },
};

#define TASK_COUNT (sizeof(kTasks) / sizeof(kTasks[0]))

esp_err_t app_tasks_start(void)
{
    const app_wiring_t *wiring = app_wiring();
    if (wiring == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    stay_awake("boot");
    s_pending = heap_caps_calloc(1, sizeof(*s_pending), MALLOC_CAP_SPIRAM);
    s_scratch = heap_caps_calloc(1, sizeof(*s_scratch), MALLOC_CAP_SPIRAM);
    if (s_pending == NULL || s_scratch == NULL) {
        return ESP_ERR_NO_MEM;
    }
    // Core 1 stays clear for ai_task, whose model runs hold a core and would stall whatever shares it (KEHOACH 5.1).
    const EventBits_t up = xEventGroupGetBits(wiring->flags);
    ui_kiosk_set_recognition((up & APP_EG_AI_READY) != 0);
    for (size_t i = 0; i < TASK_COUNT; ++i) {
        const app_task_spec_t *spec = &kTasks[i];
        if ((up & spec->needs) != spec->needs) {
            ESP_LOGW(TAG, "%s stays down: flags %02X, needs %02X", spec->name, (unsigned)up,
                     (unsigned)spec->needs);
            continue;
        }
        const BaseType_t started = xTaskCreatePinnedToCore(
            spec->entry, spec->name, spec->stack_bytes, (void *)wiring, spec->priority, NULL,
            spec->core);
        if (started != pdPASS) {
            ESP_LOGE(TAG, "%s will not start", spec->name);
            return ESP_ERR_NO_MEM;
        }
    }
    return ESP_OK;
}
