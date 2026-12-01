#include "ui_kiosk.h"

#include <atomic>
#include <new>
#include <string.h>
#include <time.h>

#include "canvas.hpp"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "screens.hpp"
#include "strings.hpp"
#include "theme.hpp"

namespace {

const char *TAG = "ui_kiosk";

constexpr int kSlots = 2;
alignas(ui::Canvas) uint8_t s_canvas_store[2][sizeof(ui::Canvas)];
// How long a card survives with nobody behind it; the next person being served
// takes it down sooner, so it does not have to be generous.
constexpr int64_t kShowMs = 1500;
// A prompt nobody can finish reading is worse than the wrong prompt: svc_vision
// changes its mind per step, which is faster than an eye (KEHOACH 4.5.5h.1).
constexpr int64_t kStageDwellMs = 700;
constexpr int64_t kClockPollMs = 1000;
// A failure and the note after a new build both stand this long (KEHOACH 7.7).
constexpr int64_t kUpdateHoldMs = 10000;
constexpr int32_t kTouchUp = -1;
constexpr int32_t kTouchLost = -2;
// A new screen waits this long for a new press, so a double tap never acts on it.
constexpr int64_t kFreshPressMs = 250;
// About 5 mm on the 4" panel: a tap rolls less, a swipe further, so past it the press is a drag (KEHOACH 4.5.5h).
constexpr int kTapSlopPx = 28;

// One map per slot: cam_task reads the published one for a whole frame while
// ui_task paints the other (KEHOACH 4.5.5h).
ui::Canvas *s_canvas[kSlots];
drv_lcd_overlay_t s_slot[kSlots];
std::atomic<const drv_lcd_overlay_t *> s_shown{ nullptr };
std::atomic<int> s_held{ -1 };
std::atomic<bool> s_covers{ false };
int s_next;
uint32_t s_serial;
uint32_t s_sent;                          // serial of the last map published
std::atomic<uint32_t> s_on_glass{ 0 };    // serial cam_task last put on the panel
bool s_ready;
bool s_dirty = true;
bool s_band_dirty;                        // a drag moved only the rows its screen names
SemaphoreHandle_t s_published;

ui::Sight s_seen;
std::atomic<ui_kiosk_stage_t> s_wanted{ UI_KIOSK_STAGE_NO_FACE };
int64_t s_stage_held_ms;
// One writer, one reader, and the verdict is wider than a word (KEHOACH 5.3).
portMUX_TYPE s_offer_lock = portMUX_INITIALIZER_UNLOCKED;
ui_kiosk_verdict_t s_offer;
uint32_t s_offer_serial;
uint32_t s_taken_serial;
int64_t s_clear_in_ms;
std::atomic<int32_t> s_touch{ kTouchUp };
bool s_pressing;                          // touch_task alone: a finger is down
uint32_t s_presses;                       // touch_task alone: landings so far
int32_t s_touch_taken = kTouchUp;         // the last value of s_touch handed on
int32_t s_landed = kTouchUp;              // where the press in progress landed
int32_t s_last = kTouchUp;                // the latest point of that press
bool s_heard;                             // the current screen owns the press in progress
bool s_dragging;                          // the screen drags it rather than waiting for a tap
int64_t s_touched_ms;                     // the last touch, or the last screen change
bool s_wait_fresh;                        // presses until s_fresh_from_ms belong to another screen
int64_t s_fresh_from_ms;
std::atomic<uint32_t> s_refusals{ 0 };    // spoof refusals ai_task heard while enrolling
uint32_t s_refusals_taken;
int64_t s_clock_poll_ms;
int64_t s_minute_shown = -1;
// ota_task and attend_task write the update, ui_task alone turns it into a screen.
portMUX_TYPE s_update_lock = portMUX_INITIALIZER_UNLOCKED;
ui::Update s_update_offer;
uint32_t s_update_serial;
uint32_t s_update_taken;
std::atomic<uint8_t> s_update_state{ UI_KIOSK_UPDATE_NONE };
int64_t s_update_left_ms;
std::atomic<bool> s_enrolling{ false };
std::atomic<const char *> s_spoken_code{ "vi" };

// Another task's value reaches ui_task whole: edited and read under one spinlock, taken by serial (KEHOACH 5.3).
template <typename T>
class Mailbox {
public:
    // ui_task hears of an edit only when the value's bytes moved.
    template <typename Change>
    void edit(Change change) noexcept
    {
        portENTER_CRITICAL(&lock_);
        change(held_);
        const uint32_t print = fingerprint(held_);
        if (print != print_) {
            print_ = print;
            ++serial_;
        }
        portEXIT_CRITICAL(&lock_);
    }

    template <typename Use>
    bool take(Use use) noexcept
    {
        portENTER_CRITICAL(&lock_);
        const bool fresh = serial_ != taken_;
        if (fresh) {
            use(static_cast<const T &>(held_));
            taken_ = serial_;
        }
        portEXIT_CRITICAL(&lock_);
        return fresh;
    }

private:
    static uint32_t fingerprint(const T &value) noexcept
    {
        const uint8_t *byte = reinterpret_cast<const uint8_t *>(&value);
        uint32_t print = 2166136261u;
        for (size_t i = 0; i < sizeof(T); ++i) {
            print = (print ^ byte[i]) * 16777619u;
        }
        return print;
    }

    portMUX_TYPE lock_ = portMUX_INITIALIZER_UNLOCKED;
    T held_ = {};
    uint32_t print_ = 0;
    uint32_t serial_ = 0;
    uint32_t taken_ = 0;
};

struct PendingPage {
    int count;
    int first;
    int total;
    ui_kiosk_pending_t row[UI_KIOSK_PENDING_ROWS];
};

struct Glimpse {
    uint32_t track;
    float yaw;
    uint32_t samples;
    bool face;
};

// The count makes a repeated SET_CONFIG land too, over a slider the user moved since.
struct Levels {
    uint32_t asked;
    uint8_t brightness_pct;
    uint8_t volume_pct;
};

struct Spoken {
    uint32_t asked;
    ui::Lang lang;
};

Mailbox<ui::Facts> s_facts_box;
Mailbox<ui_kiosk_net_t> s_net_box;
Mailbox<ui::Ticket> s_ticket_box;
Mailbox<PendingPage> s_pending_box;
Mailbox<Glimpse> s_glimpse_box;
Mailbox<Levels> s_levels_box;
Mailbox<Spoken> s_spoken_box;

bool covering(ui_kiosk_update_t state)
{
    return state != UI_KIOSK_UPDATE_NONE && state != UI_KIOSK_UPDATE_DONE;
}

int64_t now_ms()
{
    return esp_timer_get_time() / 1000;
}

int touch_x(int32_t at)
{
    return (at >> 12) & 0xFFF;
}

int touch_y(int32_t at)
{
    return at & 0xFFF;
}

int press_of(int32_t at)
{
    return (at >> 24) & 0x7F;
}

void hand_touch(int32_t at, bool down)
{
    const int x = at < 0 ? -1 : touch_x(at);
    const int y = at < 0 ? -1 : touch_y(at);
    s_dirty = ui::manager().current()->on_touch(x, y, down) || s_dirty;
}

bool slid(int32_t from, int32_t to)
{
    const int dx = touch_x(to) - touch_x(from);
    const int dy = touch_y(to) - touch_y(from);
    return dx * dx + dy * dy > kTapSlopPx * kTapSlopPx;
}

void land(int32_t at)
{
    s_landed = at;
    s_last = at;
    s_dragging = false;
    s_heard = !s_wait_fresh || now_ms() >= s_fresh_from_ms;
    if (s_heard) {
        s_wait_fresh = false;
        hand_touch(at, true);
    }
}

void slide(int32_t at)
{
    s_last = at;
    if (!s_heard) {
        return;
    }
    ui::Screen *screen = ui::manager().current();
    if (screen->drags()) {
        s_dragging = true;
        s_band_dirty = screen->on_drag(touch_x(at), touch_y(at)) || s_band_dirty;
        return;
    }
    // A slide on a screen that drags nothing ends the press there: whatever it held stays unfired.
    if (slid(s_landed, at)) {
        s_heard = false;
        hand_touch(kTouchUp, false);
    }
}

// A tap lifts where it landed, a drag where it ended; a press the controller lost ends off the glass.
void lift(bool lost)
{
    const int32_t at = s_dragging ? s_last : s_landed;
    const bool heard = s_heard && s_landed >= 0;
    s_landed = kTouchUp;
    s_last = kTouchUp;
    s_heard = false;
    s_dragging = false;
    if (heard) {
        hand_touch(lost ? kTouchUp : at, false);
    }
}

// One landing, then a tap or a drag: no screen sees a lift aimed where a swipe stopped (KEHOACH 4.5.5h).
void take_touch()
{
    const int32_t now = s_touch.load(std::memory_order_acquire);
    if (now == s_touch_taken) {
        return;
    }
    s_touch_taken = now;
    s_touched_ms = now_ms();
    // A lift and the next landing inside one tick leave only the new point (KEHOACH 5.3).
    if (now >= 0 && s_landed >= 0 && press_of(now) != press_of(s_landed)) {
        lift(false);
    }
    if (now >= 0 && s_landed < 0) {
        land(now);
    } else if (now >= 0) {
        slide(now);
    } else {
        lift(now == kTouchLost);
    }
}

// The whole panel is one map, but only the rectangle a screen touched is worth
// sending: the rest is zero and would cost a scan of 153 KB every frame.
void publish(ui::Canvas &from)
{
    const bool opaque = ui::manager().current()->opaque();
    // Every painted cell goes out: diffing against the glass draws the screen in pieces once the two drift.
    from.offer_painted();
    drv_lcd_overlay_t *target = &s_slot[s_next];
    memset(target, 0, sizeof(*target));
    ui::Canvas::Region region[DRV_LCD_OVERLAY_MASKS];
    const int kept = from.regions(region, DRV_LCD_OVERLAY_MASKS);
    for (int i = 0; i < kept; ++i) {
        drv_lcd_mask_t *mask = &target->mask[i];
        mask->x = region[i].x;
        mask->y = region[i].y;
        mask->w = region[i].w;
        mask->h = region[i].h;
        mask->stride = APP_LCD_H_RES;
        mask->cover = from.cells() + (size_t)region[i].y * APP_LCD_H_RES + region[i].x;
        mask->palette = ui::theme::palette();
    }
    target->masks = (uint8_t)kept;
    target->opaque = opaque;
    s_covers.store(target->opaque, std::memory_order_release);
    target->serial = ++s_serial;
    s_shown.store(target, std::memory_order_release);
    s_sent = target->serial;
    xSemaphoreGive(s_published);
}

// Every screen paints the clock, and a repaint needs a reason, so the minute
// rolling over is one.
void mind_the_clock(int64_t dt_ms)
{
    s_clock_poll_ms += dt_ms;
    if (s_clock_poll_ms < kClockPollMs) {
        return;
    }
    s_clock_poll_ms = 0;
    const int64_t minute = (int64_t)time(nullptr) / 60;
    if (minute != s_minute_shown) {
        s_minute_shown = minute;
        s_dirty = true;
    }
}

void settle_stage(int64_t dt_ms)
{
    s_stage_held_ms += dt_ms;
    const ui_kiosk_stage_t wanted = s_wanted.load(std::memory_order_acquire);
    if (wanted == s_seen.stage) {
        return;
    }
    // Losing the face is news at once; every other change waits its turn.
    if (wanted != UI_KIOSK_STAGE_NO_FACE && s_stage_held_ms < kStageDwellMs) {
        return;
    }
    s_seen.stage = wanted;
    s_stage_held_ms = 0;
    s_dirty = true;
}

void take_verdict(int64_t dt_ms)
{
    s_clear_in_ms -= s_clear_in_ms > 0 ? dt_ms : 0;
    portENTER_CRITICAL(&s_offer_lock);
    const uint32_t serial = s_offer_serial;
    const ui_kiosk_verdict_t offer = s_offer;
    portEXIT_CRITICAL(&s_offer_lock);
    if (serial != s_taken_serial) {
        s_taken_serial = serial;
        if (offer.verdict == APP_UI_ALREADY) {
            // Nothing new to say, only which face the quiet guide belongs to (KEHOACH 4.5.5f).
            s_seen.verdict_track = offer.track;
            if (s_seen.verdict != APP_UI_GRANTED) {
                s_seen.verdict = APP_UI_ALREADY;
                s_clear_in_ms = kShowMs;
            }
            s_dirty = true;
        } else if (offer.verdict > APP_UI_SCANNING) {
            // The same verdict on the same face is held, not blanked and flashed back (KEHOACH 4.5.5h.1).
            const bool holding =
                s_seen.verdict == offer.verdict && s_seen.verdict_track == offer.track;
            s_clear_in_ms = kShowMs;
            if (!holding) {
                s_seen.verdict = offer.verdict;
                s_seen.verdict_track = offer.track;
                s_seen.employee_id = offer.employee_id;
                strlcpy(s_seen.name, offer.name, sizeof(s_seen.name));
                s_dirty = true;
            }
        } else if (offer.verdict == APP_UI_SCANNING) {
            // The machine has taken up somebody new, and nothing said so far is theirs.
            s_clear_in_ms = -1;
            s_seen.verdict = APP_UI_IDLE;
            s_seen.verdict_track = 0;
            s_dirty = true;
        }
    }
    // The countdown steps by whole ticks, so it can pass zero without landing on it.
    if (s_clear_in_ms <= 0 && s_seen.verdict > APP_UI_SCANNING) {
        s_clear_in_ms = -1;
        s_seen.verdict = APP_UI_IDLE;
        s_dirty = true;
    }
}

void take_mail()
{
    const ui::ScreenId at = ui::manager().at();
    if (s_facts_box.take([](const ui::Facts &held) { ui::facts() = held; }) && at == ui::ScreenId::Device) {
        s_dirty = true;
    }
    if (s_net_box.take([](const ui_kiosk_net_t &held) { ui::net() = held; })) {
        s_dirty = true;
    }
    if (s_ticket_box.take([](const ui::Ticket &held) { ui::ticket() = held; })) {
        s_dirty = true;
    }
    const bool paged = s_pending_box.take([](const PendingPage &held) {
        ui::Pending &shown = ui::pending();
        shown.count = held.count;
        shown.first = held.first;
        shown.total = held.total;
        memcpy(shown.row, held.row, sizeof(shown.row));
    });
    if (paged && at == ui::ScreenId::Enrol) {
        s_dirty = true;
    }
    Glimpse glimpse = {};
    if (s_glimpse_box.take([&glimpse](const Glimpse &held) { glimpse = held; })) {
        s_seen.track = glimpse.track;
        s_seen.yaw = glimpse.yaw;
        s_seen.samples = glimpse.samples;
        s_dirty = s_dirty || glimpse.face != s_seen.face;
        s_seen.face = glimpse.face;
    }
    Levels levels = {};
    if (s_levels_box.take([&levels](const Levels &held) { levels = held; })) {
        ui::brightness().percent = levels.brightness_pct;
        ui::volume().percent = levels.volume_pct;
        s_dirty = true;
    }
    Spoken spoken = {};
    if (s_spoken_box.take([&spoken](const Spoken &held) { spoken = held; })) {
        ui::set_language(spoken.lang);
        s_dirty = true;
    }
}

// The Update screen takes the panel from whatever is up and gives it back to the scan screen.
void take_update(int64_t dt_ms)
{
    portENTER_CRITICAL(&s_update_lock);
    const uint32_t serial = s_update_serial;
    const ui::Update offer = s_update_offer;
    portEXIT_CRITICAL(&s_update_lock);
    ui::Update &held = ui::update();
    if (serial != s_update_taken) {
        s_update_taken = serial;
        const bool held_open = held.capture_dropped && covering(held.state);
        held = offer;
        held.capture_dropped = held_open;
        s_update_left_ms = kUpdateHoldMs;
        s_dirty = true;
    }
    if (held.state == UI_KIOSK_UPDATE_FAILED || held.state == UI_KIOSK_UPDATE_DONE) {
        s_update_left_ms -= dt_ms;
        const uint8_t left_s = (uint8_t)((s_update_left_ms + 999) / 1000);
        if (s_update_left_ms <= 0) {
            held.state = UI_KIOSK_UPDATE_NONE;
            s_dirty = true;
        } else if (left_s != held.resume_s) {
            held.resume_s = left_s;
            s_dirty = true;
        }
    }
    s_update_state.store((uint8_t)held.state, std::memory_order_release);
    const bool covers = covering(held.state);
    const ui::ScreenId at = ui::manager().at();
    if (covers && at != ui::ScreenId::Update) {
        held.capture_dropped = at == ui::ScreenId::Capture;
        ui::manager().go(ui::ScreenId::Update);
        s_dirty = true;
    } else if (!covers && at == ui::ScreenId::Update) {
        held.capture_dropped = false;
        ui::manager().go(ui::ScreenId::Scan);
        s_dirty = true;
    }
}

}  // namespace

esp_err_t ui_kiosk_init(void)
{
    if (s_ready) {
        return ESP_ERR_INVALID_STATE;
    }
    s_published = xSemaphoreCreateBinary();
    if (s_published == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    for (int i = 0; i < kSlots; ++i) {
        uint8_t *cells = static_cast<uint8_t *>(
            heap_caps_malloc((size_t)APP_LCD_H_RES * APP_LCD_V_RES, MALLOC_CAP_SPIRAM));
        if (cells == nullptr) {
            return ESP_ERR_NO_MEM;
        }
        s_canvas[i] = new (s_canvas_store[i]) ui::Canvas(cells, APP_LCD_H_RES, APP_LCD_V_RES);
        s_canvas[i]->wipe();
    }
    ui::manager().attach(ui::ScreenId::Scan, ui::scan_screen());
    ui::manager().attach(ui::ScreenId::Menu, ui::menu_screen());
    ui::manager().attach(ui::ScreenId::Enrol, ui::enrol_screen());
    ui::manager().attach(ui::ScreenId::Capture, ui::capture_screen());
    ui::manager().attach(ui::ScreenId::People, ui::people_screen());
    ui::manager().attach(ui::ScreenId::Settings, ui::settings_screen());
    ui::manager().attach(ui::ScreenId::Wifi, ui::wifi_screen());
    ui::manager().attach(ui::ScreenId::Device, ui::device_screen());
    ui::manager().attach(ui::ScreenId::Update, ui::update_screen());
    memset(s_slot, 0, sizeof(s_slot));
    memset(&s_seen, 0, sizeof(s_seen));
    s_ready = true;
    ui_kiosk_tick(0);
    ESP_LOGI(TAG, "screens up on a %dx%d map", APP_LCD_H_RES, APP_LCD_V_RES);
    return ESP_OK;
}

void ui_kiosk_on_faces(const float *boxes, int count, int frame_width, int frame_height,
                       float yaw, uint32_t track)
{
    // The tracked face leads the list (KEHOACH 4.5.5d); the guide serves that person, not others in shot.
    (void)frame_width;
    (void)frame_height;
    (void)boxes;
    const bool face = count > 0;
    // Capture reads the turn every tick, so it lands whether or not the box moved.
    s_glimpse_box.edit([&](Glimpse &held) {
        held.track = track;
        held.yaw = face ? yaw : 0.0f;
        ++held.samples;
        held.face = face;
    });
}

void ui_kiosk_on_stage(ui_kiosk_stage_t stage)
{
    s_wanted.store(stage, std::memory_order_release);
}

void ui_kiosk_on_verdict(const ui_kiosk_verdict_t *verdict)
{
    if (verdict == nullptr) {
        return;
    }
    portENTER_CRITICAL(&s_offer_lock);
    s_offer = *verdict;
    ++s_offer_serial;
    portEXIT_CRITICAL(&s_offer_lock);
}

void ui_kiosk_on_touch(bool down, int x, int y)
{
    if (!s_ready) {
        return;
    }
    if (down && !s_pressing) {
        ++s_presses;
    }
    s_pressing = down;
    // y in bits 0-11, x in 12-23, the landing's number in 24-30 (KEHOACH 5.3).
    const uint32_t at = (s_presses & 0x7Fu) << 24 | ((uint32_t)x & 0xFFFu) << 12 | ((uint32_t)y & 0xFFFu);
    s_touch.store(down ? (int32_t)at : kTouchUp, std::memory_order_release);
}

void ui_kiosk_on_touch_lost(void)
{
    if (s_ready) {
        s_pressing = false;
        s_touch.store(kTouchLost, std::memory_order_release);
    }
}

namespace {

// The screens an operator opens; a capture counts once it has failed or finished (KEHOACH 5.4).
bool left_open(ui::ScreenId at)
{
    switch (at) {
        case ui::ScreenId::Menu:
        case ui::ScreenId::Enrol:
        case ui::ScreenId::People:
        case ui::ScreenId::Settings:
        case ui::ScreenId::Wifi:
        case ui::ScreenId::Device:
            return true;
        case ui::ScreenId::Capture:
            return !ui::enrol_wanted();
        default:
            return false;
    }
}

}  // namespace

void ui_kiosk_tick(uint32_t dt_ms)
{
    if (!s_ready) {
        return;
    }
    // Every screen clock counts the time that passed, not the tick asked for (KEHOACH 5.4).
    static int64_t last_ms = 0;
    const int64_t now = now_ms();
    if (last_ms != 0) {
        dt_ms = (uint32_t)(now - last_ms);
    }
    last_ms = now;
    const ui::ScreenId was_on = ui::manager().at();
    take_touch();
    if (left_open(was_on) && now - s_touched_ms >= (int64_t)CONFIG_UI_ADMIN_IDLE_S * 1000) {
        ui::manager().go(ui::ScreenId::Scan);
        s_dirty = true;
    }
    for (const uint32_t heard = s_refusals.load(std::memory_order_acquire); s_refusals_taken != heard;
         ++s_refusals_taken) {
        ui::enrol_refused();
        s_dirty = true;
    }
    mind_the_clock(dt_ms);
    settle_stage(dt_ms);
    take_verdict(dt_ms);
    take_update(dt_ms);
    take_mail();
    s_dirty = ui::manager().current()->tick(dt_ms, s_seen) || s_dirty;
    if (ui::manager().at() != was_on) {
        s_wait_fresh = true;
        s_fresh_from_ms = now_ms() + kFreshPressMs;
        s_touched_ms = now_ms();
        // A press still on the glass belongs to the screen just left.
        s_heard = false;
    }
    s_enrolling.store(ui::manager().at() == ui::ScreenId::Capture, std::memory_order_release);
    s_spoken_code.store(ui::language_code(ui::language()), std::memory_order_release);
    if (!s_dirty && !s_band_dirty) {
        return;
    }
    // The next map is a delta against this one, so publishing over an untaken map drops what it alone carried.
    if (s_sent != 0 && s_on_glass.load(std::memory_order_acquire) != s_sent) {
        return;
    }
    const drv_lcd_overlay_t *glass = s_shown.load(std::memory_order_acquire);
    const int reading = s_held.load(std::memory_order_acquire);
    int free_slot = -1;
    for (int i = 0; i < kSlots; ++i) {
        if (&s_slot[i] != glass && i != reading) {
            free_slot = i;
            break;
        }
    }
    // Painting the slot on the glass or the one being read splits a frame across two overlays: wait a tick.
    if (free_slot < 0) {
        return;
    }
    ui::Screen *screen = ui::manager().current();
    int y1 = 0;
    int y2 = APP_LCD_V_RES;
    // Video repaints the whole panel each frame, so only a covering screen keeps rows a map leaves out.
    if (s_dirty || !screen->opaque() || !screen->band(&y1, &y2)) {
        y1 = 0;
        y2 = APP_LCD_V_RES;
    }
    s_dirty = false;
    s_band_dirty = false;
    s_next = free_slot;
    ui::Canvas &canvas = *s_canvas[s_next];
    // drv_lcd grounds each strip it writes whole, so a band takes whole strips (KEHOACH 4.5.5h).
    canvas.clip_rows(y1 / DRV_LCD_STRIP_ROWS * DRV_LCD_STRIP_ROWS,
                     (y2 + DRV_LCD_STRIP_ROWS - 1) / DRV_LCD_STRIP_ROWS * DRV_LCD_STRIP_ROWS);
    canvas.clear();
    screen->paint(canvas, s_seen);
    publish(canvas);
}

bool ui_kiosk_take_enrol(uint32_t *employee_id, uint16_t *template_idx, char *name, size_t cap,
                         float *yaw_min, float *yaw_max)
{
    if (!s_ready || !ui::enrol_request().waiting) {
        return false;
    }
    *employee_id = ui::enrol_request().employee_id;
    *template_idx = ui::enrol_request().template_idx;
    strlcpy(name, ui::enrol_request().name, cap);
    *yaw_min = ui::enrol_request().yaw_min;
    *yaw_max = ui::enrol_request().yaw_max;
    ui::enrol_request().waiting = false;
    return true;
}

bool ui_kiosk_take_people_request(void)
{
    return s_ready && ui::people().wanted.exchange(false);
}

void ui_kiosk_refresh_people(void)
{
    if (s_ready) {
        ui::people().wanted = true;
    }
}

void ui_kiosk_set_people(const ui_kiosk_person_t *people, int count, int first, int total)
{
    if (!s_ready) {
        return;
    }
    ui::people().count = count < UI_KIOSK_PEOPLE_ROWS ? count : UI_KIOSK_PEOPLE_ROWS;
    memcpy(ui::people().row, people, sizeof(ui_kiosk_person_t) * ui::people().count);
    ui::people().first = first;
    ui::people().total = total;
    s_dirty = true;
}

int ui_kiosk_people_first(void)
{
    return s_ready ? ui::people().asked : 0;
}

bool ui_kiosk_take_wifi_scan(void)
{
    return s_ready && ui::wifi_take_scan();
}

void ui_kiosk_set_networks(const ui_kiosk_ap_t *found, int count)
{
    if (s_ready) {
        ui::wifi_stage_networks(found, count);
    }
}

bool ui_kiosk_take_wifi_join(char *ssid, size_t ssid_cap, char *pass, size_t pass_cap,
                             bool *stored)
{
    if (!s_ready || ssid == nullptr || pass == nullptr) {
        return false;
    }
    ui::JoinRequest join;
    if (!ui::wifi_take_join(&join)) {
        return false;
    }
    strlcpy(ssid, join.ssid, ssid_cap);
    strlcpy(pass, join.pass, pass_cap);
    if (stored != nullptr) {
        *stored = join.stored;
    }
    return true;
}

void ui_kiosk_wifi_joined(ui_kiosk_wifi_result_t result)
{
    if (s_ready) {
        ui::wifi_stage_joined(result);
    }
}

bool ui_kiosk_take_wifi_info_request(char *ssid, size_t cap)
{
    return s_ready && ssid != nullptr && ui::wifi_take_info_request(ssid, cap);
}

void ui_kiosk_set_wifi_info(const ui_kiosk_wifi_info_t *info)
{
    if (s_ready && info != nullptr) {
        ui::wifi_stage_info(*info);
    }
}

bool ui_kiosk_take_wifi_saved_request(void)
{
    return s_ready && ui::wifi_take_saved_request();
}

void ui_kiosk_set_wifi_saved(const char (*names)[UI_KIOSK_SSID_CAP], int count)
{
    if (s_ready && names != nullptr) {
        ui::wifi_stage_saved(names, count);
    }
}

bool ui_kiosk_take_wifi_forget(char *ssid, size_t cap)
{
    return s_ready && ssid != nullptr && ui::wifi_take_forget(ssid, cap);
}

void ui_kiosk_wifi_forgotten(bool forgotten)
{
    if (s_ready) {
        ui::wifi_stage_forgotten(forgotten);
    }
}

bool ui_kiosk_enrolling(void)
{
    return s_enrolling.load(std::memory_order_acquire);
}

bool ui_kiosk_enrol_complete(void)
{
    return s_ready && ui::enrol_complete();
}

void ui_kiosk_enrol_kept(void)
{
    if (s_ready) {
        ui::enrol_kept();
        s_dirty = true;
    }
}

void ui_kiosk_enrol_refused(void)
{
    if (s_ready) {
        s_refusals.fetch_add(1, std::memory_order_release);
    }
}

void ui_kiosk_enrol_blocked(ui_kiosk_enrol_block_t why)
{
    if (!s_ready) {
        return;
    }
    const ui::StrId line = why == UI_KIOSK_ENROL_NO_LIVENESS ? ui::StrId::CaptureNoLiveness
                           : why == UI_KIOSK_ENROL_NO_ID     ? ui::StrId::CaptureNoId
                                                             : ui::StrId::CaptureNotReady;
    ui::enrol_blocked(ui::text(line));
    s_dirty = true;
}

bool ui_kiosk_enrol_wanted(void)
{
    return s_ready && ui::enrol_wanted();
}

ui_kiosk_cue_t ui_kiosk_capture_cue(void)
{
    return s_ready ? ui::capture_cue() : UI_KIOSK_CUE_NONE;
}

const char *ui_kiosk_language(void)
{
    return s_spoken_code.load(std::memory_order_acquire);
}

void ui_kiosk_set_facts(const ui_kiosk_fact_t *facts, int count)
{
    if (!s_ready || facts == NULL) {
        return;
    }
    const int kept = count < 0 ? 0 : (count < UI_KIOSK_FACTS ? count : UI_KIOSK_FACTS);
    s_facts_box.edit([&](ui::Facts &held) {
        memset(&held, 0, sizeof(held));
        held.count = kept;
        for (int i = 0; i < kept; ++i) {
            held.row[i].kind = facts[i].kind;
            strlcpy(held.row[i].value, facts[i].value, sizeof(held.row[i].value));
        }
    });
}

void ui_kiosk_set_recognition(bool on)
{
    if (s_ready && ui::recognition() != on) {
        ui::recognition() = on;
        s_dirty = true;
    }
}

void ui_kiosk_set_net(const ui_kiosk_net_t *net)
{
    if (!s_ready || net == NULL) {
        return;
    }
    s_net_box.edit([&](ui_kiosk_net_t &held) {
        // The fan draws bands, so a signal that stays inside one is not worth a repaint.
        const bool same_band = held.joined && net->joined &&
                               ui::signal_level(held.rssi_dbm) == ui::signal_level(net->rssi_dbm);
        const int rssi_dbm = same_band ? held.rssi_dbm : net->rssi_dbm;
        memset(&held, 0, sizeof(held));
        held.joined = net->joined;
        strlcpy(held.ssid, net->ssid, sizeof(held.ssid));
        held.rssi_dbm = rssi_dbm;
        held.broker = net->broker;
        held.clock_trusted = net->clock_trusted;
    });
}

void ui_kiosk_set_ticket(ui_kiosk_ticket_t state, const char *device_id, const char *claim)
{
    if (!s_ready) {
        return;
    }
    s_ticket_box.edit([&](ui::Ticket &held) {
        held.state = state;
        if (device_id != nullptr) {
            strlcpy(held.device_id, device_id, sizeof(held.device_id));
        }
        if (claim != nullptr) {
            strlcpy(held.claim, claim, sizeof(held.claim));
        }
    });
}

void ui_kiosk_set_update(ui_kiosk_update_t state, uint8_t percent, const char *version,
                         ui_kiosk_update_why_t why)
{
    if (!s_ready) {
        return;
    }
    portENTER_CRITICAL(&s_update_lock);
    const bool same = s_update_offer.state == state && s_update_offer.percent == percent &&
                      s_update_offer.why == why &&
                      (version == nullptr || strcmp(s_update_offer.version, version) == 0);
    if (!same) {
        s_update_offer.state = state;
        s_update_offer.percent = percent;
        s_update_offer.why = why;
        if (version != nullptr) {
            strlcpy(s_update_offer.version, version, sizeof(s_update_offer.version));
        }
        ++s_update_serial;
    }
    portEXIT_CRITICAL(&s_update_lock);
    if (covering(state)) {
        s_update_state.store((uint8_t)state, std::memory_order_release);
    }
}

void ui_kiosk_update_progress(ui_kiosk_update_t phase, uint8_t percent)
{
    if (!s_ready) {
        return;
    }
    portENTER_CRITICAL(&s_update_lock);
    const ui_kiosk_update_t held = s_update_offer.state;
    const bool moving = held == UI_KIOSK_UPDATE_CONNECTING || held == UI_KIOSK_UPDATE_FETCHING ||
                        held == UI_KIOSK_UPDATE_CHECKING;
    if (moving && (held != phase || s_update_offer.percent != percent)) {
        s_update_offer.state = phase;
        s_update_offer.percent = percent;
        ++s_update_serial;
    }
    portEXIT_CRITICAL(&s_update_lock);
}

bool ui_kiosk_update_covers(void)
{
    return covering((ui_kiosk_update_t)s_update_state.load(std::memory_order_acquire));
}

void ui_kiosk_set_levels(uint8_t brightness_pct, uint8_t volume_pct)
{
    if (!s_ready) {
        return;
    }
    s_levels_box.edit([&](Levels &held) {
        ++held.asked;
        held.brightness_pct = brightness_pct;
        held.volume_pct = volume_pct;
    });
}

void ui_kiosk_set_language(const char *code)
{
    const ui::Lang lang = ui::language_of(code);
    s_spoken_box.edit([&](Spoken &held) {
        ++held.asked;
        held.lang = lang;
    });
}

bool ui_kiosk_take_language(const char **code)
{
    if (!s_ready || code == NULL || !ui::language_changed()) {
        return false;
    }
    *code = ui::language_code(ui::language());
    ui::language_changed() = false;
    return true;
}

bool ui_kiosk_take_level(ui_kiosk_level_t *which, uint8_t *percent, bool *settled)
{
    if (!s_ready || which == NULL || percent == NULL || settled == NULL) {
        return false;
    }
    ui::Level *level = NULL;
    if (ui::brightness().changed) {
        level = &ui::brightness();
        *which = UI_KIOSK_LEVEL_BRIGHTNESS;
    } else if (ui::volume().changed) {
        level = &ui::volume();
        *which = UI_KIOSK_LEVEL_VOLUME;
    } else {
        return false;
    }
    *percent = level->percent;
    *settled = level->settled;
    level->changed = false;
    level->settled = false;
    return true;
}

void ui_kiosk_set_pending(const ui_kiosk_pending_t *rows, int count, int first, int total)
{
    if (!s_ready) {
        return;
    }
    const int kept = rows == NULL || count < 0 ? 0 : (count < UI_KIOSK_PENDING_ROWS ? count : UI_KIOSK_PENDING_ROWS);
    s_pending_box.edit([&](PendingPage &held) {
        memset(&held, 0, sizeof(held));
        held.count = kept;
        held.first = first > 0 ? first : 0;
        held.total = total > 0 ? total : 0;
        for (int i = 0; i < kept; ++i) {
            held.row[i].employee_id = rows[i].employee_id;
            strlcpy(held.row[i].name, rows[i].name, sizeof(held.row[i].name));
            held.row[i].retake = rows[i].retake;
        }
    });
}

int ui_kiosk_pending_first(void)
{
    return s_ready ? ui::pending().asked.load() : 0;
}

bool ui_kiosk_take_pending_request(void)
{
    return s_ready && ui::pending().wanted.exchange(false);
}

void ui_kiosk_shown(uint32_t serial)
{
    s_on_glass.store(serial, std::memory_order_release);
}

bool ui_kiosk_take_vision_reset(bool *stuck)
{
    if (!s_ready || ui::vision_reset() == ui::Restart::No) {
        return false;
    }
    if (stuck != nullptr) {
        *stuck = ui::vision_reset() == ui::Restart::Stuck;
    }
    ui::vision_reset() = ui::Restart::No;
    // Nothing the last look decided survives, so the person in front is judged on the first fresh sight.
    s_seen.face = false;
    s_seen.stage = UI_KIOSK_STAGE_NO_FACE;
    s_seen.verdict = APP_UI_IDLE;
    s_seen.verdict_track = 0;
    s_wanted = UI_KIOSK_STAGE_NO_FACE;
    s_dirty = true;
    return true;
}

uint16_t ui_kiosk_ground_rgb565(void)
{
    return ui::theme::palette()[DRV_LCD_GROUND];
}

bool ui_kiosk_screen_covers(void)
{
    return s_covers.load(std::memory_order_acquire);
}

const drv_lcd_overlay_t *ui_kiosk_hold(void)
{
    const drv_lcd_overlay_t *glass = s_shown.load(std::memory_order_acquire);
    for (int i = 0; i < kSlots; ++i) {
        if (glass == &s_slot[i]) {
            s_held.store(i, std::memory_order_release);
            return glass;
        }
    }
    s_held.store(-1, std::memory_order_release);
    return glass;
}

void ui_kiosk_release(void)
{
    s_held.store(-1, std::memory_order_release);
}

void ui_kiosk_guide(int16_t out[4])
{
    ui::guide_box(out);
}

bool ui_kiosk_wait_publish(uint32_t timeout_ms)
{
    if (s_published == nullptr) {
        vTaskDelay(pdMS_TO_TICKS(timeout_ms));
        return false;
    }
    return xSemaphoreTake(s_published, pdMS_TO_TICKS(timeout_ms)) == pdTRUE;
}
