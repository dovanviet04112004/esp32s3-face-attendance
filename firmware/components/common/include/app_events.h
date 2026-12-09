/** What tasks say to each other, in the one file every layer may include.
 *  @ctx any | non-blocking | the tables of KEHOACH 5.3 in C
 */
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** The edge tof_task reports when the distance crosses vision.present_mm. */
typedef enum {
    APP_PRESENCE_OFF = 0,
    APP_PRESENCE_ON = 1,
} app_presence_t;

/** What q_audio carries; nobody sends DENIED or SPOOF, as a refusal is never said aloud (KEHOACH 6.2.8). */
typedef enum {
    APP_SOUND_OK = 0,                     // the door opened: "thank you"
    APP_SOUND_DENIED,
    APP_SOUND_SPOOF,
    APP_SOUND_ENROLL,                     // the beep, played when "thank you" is missing
    APP_SOUND_LOOK_AHEAD,
    APP_SOUND_TURN_LEFT,
    APP_SOUND_TURN_RIGHT,
    APP_SOUND_SAVED,
    APP_SOUND_HELLO,                      // said ahead of a name, never alone
    APP_SOUND_ADDED,                      // the same, after a capture
    APP_SOUND_COUNT,
} app_sound_t;

/** One q_audio item: an OK or SAVED carrying an employee_id leads into the name (KEHOACH 7.8). */
typedef struct {
    app_sound_t sound;
    uint32_t employee_id;                 // 0: nobody to name
} app_sound_request_t;

/** What the screen says about whoever is standing there (KEHOACH 4.5.5h). */
typedef enum {
    APP_UI_IDLE = 0,
    APP_UI_SCANNING,
    APP_UI_GRANTED,
    APP_UI_DENIED,
    APP_UI_SPOOF,
    APP_UI_UNKNOWN,
    APP_UI_ALREADY,                       // answered this arrival already, nothing new to show
} app_ui_verdict_t;

// The pipeline and the Capture screen stop at the same count (KEHOACH 4.5.5h.2).
#define APP_ENROL_SPOOF_TRIES 3          // spoof refusals one enrol takes

// The bits of eg_system, one per question a task is allowed to ask.
#define APP_EG_WIFI_OK 0x01u
#define APP_EG_MQTT_OK 0x02u
#define APP_EG_TIME_OK 0x04u
#define APP_EG_DB_LOADED 0x08u
#define APP_EG_AI_READY 0x10u
#define APP_EG_OTA_RUNNING 0x20u
#define APP_EG_PRESENT 0x40u
#define APP_EG_NEED_TICKET 0x80u         // no login yet, ota_task registers
#define APP_EG_BROKER_REFUSED 0x100u     // CONNACK refused, ota_task asks api
#define APP_EG_RENEW_TICKET 0x200u       // ROTATE_TOKEN asked, ota_task renews now
#define APP_EG_SYNC_VOICES 0x400u        // SYNC_VOICES asked, ota_task syncs now

// What a task knows when something goes wrong: sync_task, which publishes it,
// adds the deviceId and the clock, so they are not in here (KEHOACH 5.3).
typedef struct {
    int type;                             // device_event_type_t
    int severity;                         // device_event_severity_t
    uint32_t employee_id;
    int32_t error_code;
    float liveness;
    char note[64];
    bool has_employee;
    bool has_error;
    bool has_liveness;
} app_event_t;

#ifdef __cplusplus
}
#endif
