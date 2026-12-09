/** Every binary layout that reaches flash, in the one file allowed to hold them.
 *  @ctx any | non-blocking | a 1:1 translation of KEHOACH 6.2
 */
#pragma once

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define STORAGE_MODELS_MAGIC 0x534C444Du  // 'MDLS'
#define STORAGE_MODELS_VER 2u
#define STORAGE_MODELS_VER_OLDEST 2u      // v1 carries no thresholds
#define STORAGE_MODEL_COUNT 3
#define STORAGE_MODEL_NAME_LEN 16
#define STORAGE_SHA256_LEN 32
#define STORAGE_MODEL_ALIGN 16            // esp-nn reads the weights aligned
#define STORAGE_MODEL_MAGIC_LEN 4
#define STORAGE_MODEL_TFLITE_MAGIC "TFL3" // FlatBuffer identifier of a .tflite
#define STORAGE_MODEL_TFLITE_AT 4         // past the root table offset
#define STORAGE_MODEL_ESPDL_MAGIC "EDL2"  // head of an .espdl graph
#define STORAGE_MODEL_ESPDL_AT 0

#define STORAGE_FACES_PATH "/lfs/db/faces.bin"  // KEHOACH 6.2.3
#define STORAGE_ATTEND_DIR "/lfs/log"             // KEHOACH 6.2.5
#define STORAGE_ATTEND_FMT "/lfs/log/attend.%03u"  // 000 to 999
#define STORAGE_ATTEND_FILES 1000u
#define STORAGE_CURSOR_PATH "/lfs/log/cursor.bin"
#define STORAGE_BOOT_PATH "/lfs/log/boot.bin"
#define STORAGE_ASSETS_MOUNT "/assets"    // KEHOACH 6.2.8, never written at run time
#define STORAGE_SOUND_OK_PATH STORAGE_ASSETS_MOUNT "/snd/ok.wav"
#define STORAGE_SOUND_VOICE_FMT STORAGE_ASSETS_MOUNT "/snd/%s/%s.wav"  // language, clip
#define STORAGE_SOUND_CAP_BYTES (128 * 1024) // largest clip file audio_task buffers
#define STORAGE_SOUND_POOL_BYTES (320 * 1024) // ok.wav plus one language's clips
#define STORAGE_VOICE_DIR "/lfs/voice"     // KEHOACH 7.8: <employeeId>_<hash>.wav
#define STORAGE_VOICE_HASH_CHARS 16        // leading hex of the clip's sha256
#define STORAGE_VOICE_CAP_BYTES (1024 * 1024) // every name clip together
#define STORAGE_VOICE_SENTENCE_BYTES (192 * 1024) // "hello", a pause and a name
#define STORAGE_FACES_MAGIC 0x31424446u   // 'FDB1'
#define STORAGE_FACES_VER 3u
#define STORAGE_FACES_VER_UNTAGGED 2u     // same records, no model tag in the header
#define STORAGE_MODEL_TAG_LEN 8           // leading bytes of the recog entry's sha256
#define STORAGE_NAME_CAP 32
#define STORAGE_FACE_MAGIC 0x45434146u    // 'FACE'
#define STORAGE_FACE_FLAG_ACTIVE 0x01u
#define STORAGE_FACE_FLAG_DELETED 0x02u
#define STORAGE_FACE_FLAG_UNREPORTED 0x04u  // captured here, not yet acked by the broker
#define STORAGE_EMBED_DIM 512

#define STORAGE_ATTEND_MAGIC 0x31474C41u  // 'ALG1'
#define STORAGE_ATTEND_VER 1u
#define STORAGE_ATTEND_REC_MAGIC 0x44545441u  // 'ATTD'
#define STORAGE_ATTEND_ROTATE_BYTES (256 * 1024)
#define STORAGE_CURSOR_MAGIC 0x31554341u  // 'ACU1'
#define STORAGE_CURSOR_VER 1u
#define STORAGE_BOOT_MAGIC 0x31544F42u    // 'BOT1'
#define STORAGE_BOOT_VER 1u
#define STORAGE_ATTEND_FLAG_DOOR 0x01u    // the door opened for this punch
#define STORAGE_ATTEND_FLAG_OFFLINE 0x02u // stamped with no broker link
#define STORAGE_ATTEND_FLAG_NO_NTP 0x04u  // ts came from a clock never NTP set
#define STORAGE_ATTEND_DIR_IN 0u
#define STORAGE_ATTEND_DIR_OUT 1u
#define STORAGE_ATTEND_SCORE_ONE 256      // Q8.8: a score of 1.0

/** One model inside the packed image, found by name rather than by position.
 */
typedef struct __attribute__((packed)) {
    char name[STORAGE_MODEL_NAME_LEN];
    uint32_t offset;
    uint32_t size;
    uint8_t sha256[STORAGE_SHA256_LEN];
    uint16_t in_h;
    uint16_t in_w;
    uint32_t arena_hint;
} storage_model_entry_t;

/** Head of the models partition, read once and then used as a lookup table.
 */
typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint32_t format_ver;
    uint32_t count;
    uint32_t built_at;
    storage_model_entry_t entry[STORAGE_MODEL_COUNT];
    uint16_t threshold_permille[STORAGE_MODEL_COUNT]; // entry i's; 0 in v1
    uint8_t reserved[38];
    uint32_t crc32;
} storage_models_header_t;

/** True when a models entry is a .tflite FlatBuffer; the payload names its runtime (KEHOACH 6.2.2).
 *  @ctx any | non-blocking
 */
static inline bool storage_model_is_tflite(const uint8_t *payload, size_t size)
{
    return size >= STORAGE_MODEL_TFLITE_AT + STORAGE_MODEL_MAGIC_LEN &&
           memcmp(payload + STORAGE_MODEL_TFLITE_AT, STORAGE_MODEL_TFLITE_MAGIC, STORAGE_MODEL_MAGIC_LEN) == 0;
}

/** True when a models entry is an .espdl graph (KEHOACH 6.2.2).
 *  @ctx any | non-blocking
 */
static inline bool storage_model_is_espdl(const uint8_t *payload, size_t size)
{
    return size >= STORAGE_MODEL_ESPDL_AT + STORAGE_MODEL_MAGIC_LEN &&
           memcmp(payload + STORAGE_MODEL_ESPDL_AT, STORAGE_MODEL_ESPDL_MAGIC, STORAGE_MODEL_MAGIC_LEN) == 0;
}

/** Head of a record file. The attendance log reuses it with its own magic.
 */
typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint16_t format_ver;
    uint16_t record_size;
    uint32_t record_count;
    int64_t updated_at_ms;
    uint8_t model_tag[STORAGE_MODEL_TAG_LEN];  // faces.bin: whose embeddings; a log: 0
    uint32_t crc32;
} storage_file_header_t;

/** One enrolled template. Deleting a person sets a flag rather than moving
 *  records, so an offset stays valid for the life of the file (KEHOACH 6.2.4).
 */
typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint32_t employee_id;
    uint16_t template_idx;
    uint8_t quality;                      // 0-255, picks between duplicates
    uint8_t flags;                        // bit0 active, bit1 deleted, bit2 unreported
    float scale;                          // dequant for the int8 embedding
    int8_t embedding[STORAGE_EMBED_DIM];
    int64_t updated_at_ms;
    char name[STORAGE_NAME_CAP];          // UTF-8, terminated; empty shows the id
    uint8_t reserved[4];
    uint32_t crc32;
} storage_face_record_t;

/** One attendance event. Each is synced as it lands, so a power cut costs at
 *  most the record being written (KEHOACH 6.2.6).
 */
typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint64_t local_id;                    // boot_count << 32 | seq, never repeats
    uint32_t employee_id;
    int64_t ts_ms;
    uint8_t direction;                    // 0 in, 1 out
    uint16_t match_score;                 // Q8.8
    uint16_t liveness_score;              // Q8.8
    uint8_t flags;                        // bit0 door opened, bit1 offline, bit2 no ntp
    uint16_t model_version;
    uint8_t reserved[12];
    uint32_t crc32;
} storage_attend_record_t;

#define STORAGE_PENDING_MAGIC 0x32444E50u    // 'PND2'
#define STORAGE_PENDING_CAP 64
#define STORAGE_WIFI_SAVED_MAGIC 0x31534657u // 'WFS1'
#define STORAGE_WIFI_SAVED_CAP 5
#define STORAGE_WIFI_SSID_CAP 33
#define STORAGE_WIFI_PASS_CAP 65

/** One person this kiosk is to capture, as the server named them (KEHOACH 7.5).
 */
typedef struct __attribute__((packed)) {
    uint32_t employee_id;
    char name[STORAGE_NAME_CAP];          // UTF-8, terminated
} storage_pending_row_t;

/** NVS device/pending: who waits for a capture here, kept across a reboot offline (KEHOACH 6.2.1).
 */
typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint8_t count;
    uint8_t reserved[3];
    storage_pending_row_t row[STORAGE_PENDING_CAP];
} storage_pending_t;

/** One network this kiosk has joined: its name and passphrase, empty for an open one. */
typedef struct __attribute__((packed)) {
    char ssid[STORAGE_WIFI_SSID_CAP];     // UTF-8, terminated
    char pass[STORAGE_WIFI_PASS_CAP];     // terminated, empty when open
} storage_wifi_net_t;

/** NVS wifi/saved: the networks to rejoin, most recently joined first (KEHOACH 6.2.1, 7.6).
 */
typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint8_t count;
    uint8_t reserved[3];
    storage_wifi_net_t net[STORAGE_WIFI_SAVED_CAP];
} storage_wifi_saved_t;

/** How far the uplink has got through the log. Only an acked record moves it,
 *  so a power cut costs a resend and never a record (KEHOACH 6.2.5).
 */
typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint16_t format_ver;
    uint16_t file_index;                  // which attend.NNN
    uint32_t offset;                      // next byte in it, 32 + k * 48
    uint32_t crc32;
} storage_cursor_t;

/** The second copy of NVS sys/boot_count: a wiped NVS cannot start local_ids over (KEHOACH 6.2.5).
 */
typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint16_t format_ver;
    uint16_t reserved;
    uint32_t boot_count;                  // high half of every local_id made now
    uint32_t crc32;
} storage_boot_t;

// The compiler holds these numbers, so a field added without a version bump
// breaks the build rather than writing records the next firmware cannot read.
static_assert(sizeof(storage_model_entry_t) == 64, "model entry must match KEHOACH 6.2.2");
static_assert(sizeof(storage_models_header_t) == 256, "models header must match KEHOACH 6.2.2");
static_assert(offsetof(storage_models_header_t, entry) == 0x10, "model entry offset drifted");
static_assert(offsetof(storage_models_header_t, threshold_permille) == 0xD0, "threshold offset drifted");
static_assert(offsetof(storage_models_header_t, crc32) == 0xFC, "models crc offset drifted");

static_assert(sizeof(storage_file_header_t) == 32, "file header must match KEHOACH 6.2.4");
static_assert(offsetof(storage_file_header_t, model_tag) == 20, "file header tag offset drifted");
static_assert(offsetof(storage_file_header_t, crc32) == 28, "file header crc offset drifted");

static_assert(sizeof(storage_face_record_t) == 576, "face record must match KEHOACH 6.2.4");
static_assert(offsetof(storage_face_record_t, embedding) == 16, "embedding offset drifted");
static_assert(offsetof(storage_face_record_t, crc32) == 572, "face crc offset drifted");

static_assert(sizeof(storage_pending_row_t) == 36, "pending row must match KEHOACH 6.2.1");
static_assert(sizeof(storage_pending_t) == 2312, "pending blob must match KEHOACH 6.2.1");
static_assert(sizeof(storage_wifi_net_t) == 98, "saved network must match KEHOACH 6.2.1");
static_assert(sizeof(storage_wifi_saved_t) == 498, "saved networks blob must match KEHOACH 6.2.1");

static_assert(sizeof(storage_attend_record_t) == 48, "attend record must match KEHOACH 6.2.5");
static_assert(offsetof(storage_attend_record_t, ts_ms) == 16, "attend ts offset drifted");
static_assert(offsetof(storage_attend_record_t, crc32) == 44, "attend crc offset drifted");

static_assert(sizeof(storage_cursor_t) == 16, "cursor must match KEHOACH 6.2.5");
static_assert(offsetof(storage_cursor_t, offset) == 8, "cursor offset field drifted");

static_assert(sizeof(storage_boot_t) == 16, "boot record must match KEHOACH 6.2.5");
static_assert(offsetof(storage_boot_t, boot_count) == 8, "boot count offset drifted");
