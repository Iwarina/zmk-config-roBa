#include <zephyr/kernel.h>
#include <zmk/endpoints.h>
#include <zmk/hog.h>

// Match the 15 ms connection interval observed on Windows during calls.
#define MOTION_PERIOD_MS 15

typedef struct zmk_hid_mouse_report_body mouse_report;
extern int __real_zmk_hog_send_mouse_report(mouse_report *report);

static K_MUTEX_DEFINE(lock);
static mouse_report pending;
static struct zmk_endpoint_instance target;
static int64_t next_send;

static bool has_motion(void) { return pending.d_x || pending.d_y; }

static void check_target(void) {
    struct zmk_endpoint_instance current = zmk_endpoint_get_selected();
    if (!zmk_endpoint_instance_eq(current, target)) {
        target = current;
        pending = (mouse_report){0};
        next_send = 0;
    }
}

static int flush(void) {
    if (!has_motion()) {
        return 0;
    }
    int rc = __real_zmk_hog_send_mouse_report(&pending);
    // Never replay an old movement with new button state on a queue error.
    pending.d_x = pending.d_y = 0;
    next_send = k_uptime_get() + MOTION_PERIOD_MS;
    return rc;
}

static void on_deadline(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(deadline, on_deadline);

// Keep the original deadline even if more motion arrives. A stale timer after
// a click must not flush a newer frame early.
static int send_or_schedule(void) {
    if (!has_motion()) {
        return 0;
    }
    int64_t remaining = next_send - k_uptime_get();
    if (remaining <= 0 || k_work_schedule(&deadline, K_MSEC(remaining)) < 0) {
        return flush();
    }
    return 0;
}

static void on_deadline(struct k_work *work) {
    k_mutex_lock(&lock, K_FOREVER);
    check_target();
    send_or_schedule();
    k_mutex_unlock(&lock);
}

static bool fits(int32_t value) { return value >= INT16_MIN && value <= INT16_MAX; }

int __wrap_zmk_hog_send_mouse_report(mouse_report *body) {
    mouse_report report = *body;
    k_mutex_lock(&lock, K_FOREVER);
    check_target();
    int rc;
    if (report.buttons != pending.buttons || report.d_scroll_x || report.d_scroll_y) {
        // Keep drag motion on the correct side of a button transition.
        flush();
        pending.buttons = report.buttons;
        rc = __real_zmk_hog_send_mouse_report(&report);
    } else {
        if (!fits(pending.d_x + report.d_x) || !fits(pending.d_y + report.d_y)) {
            flush();
        }
        pending.d_x += report.d_x;
        pending.d_y += report.d_y;
        rc = send_or_schedule();
    }
    k_mutex_unlock(&lock);
    return rc;
}
