#include "voxel/app.h"
#include "voxel/classic_ui.h"

/*
 * Clock: small windowed app showing elapsed time as HH:MM:SS.
 *
 * Time source (same pattern as the demo taskbar uptime and System Info):
 * the integer seconds in /proc/uptime, read through the app host's
 * read_file callback. Fallback when /proc/uptime is unavailable (e.g.
 * host tests with no read_file): the app's draw count, which tracks the
 * demo frame counter (the demo draws every app once per frame), taken at
 * a documented nominal 60 FPS. The demo loop paces frames
 * with a 16 ms sleep (see demo/voxel_demo.c), which targets ~60 FPS,
 * so the fallback is approximate: seconds = draw_frames / 60.
 */
#define CLOCK_NOMINAL_FPS 60u
#define CLOCK_REFRESH_FRAMES 30u

struct clock_state {
    char time[16];        /* "HH:MM:SS" */
    char source[40];      /* where the elapsed seconds came from */
    char frames_text[24]; /* decimal draw-frame count */
    unsigned frames;      /* draw calls seen (fallback clock) */
    unsigned elapsed;     /* seconds shown */
};

static struct clock_state *st(struct voxel_app_context *a)
{
    return (struct clock_state *)a->state;
}

/* Append v in decimal, zero-padded to at least two digits. */
static char *append_padded(char *o, unsigned v)
{
    char tmp[10];
    unsigned n = 0;
    unsigned digits = 1;
    unsigned t = v;
    while (t >= 10) { t /= 10; digits++; }
    if (digits < 2) digits = 2;
    while (v > 0) { tmp[n++] = (char)('0' + (v % 10u)); v /= 10u; }
    while (n < digits) tmp[n++] = '0';
    while (n > 0) *o++ = tmp[--n];
    return o;
}

/* Append v in decimal. */
static char *append_decimal(char *o, unsigned v)
{
    char tmp[10];
    unsigned n = 0;
    if (v == 0) { *o++ = '0'; return o; }
    while (v > 0) { tmp[n++] = (char)('0' + (v % 10u)); v /= 10u; }
    while (n > 0) *o++ = tmp[--n];
    return o;
}

static void format_hhmmss(char *dst, unsigned cap, unsigned sec)
{
    char *o;
    if (!cap) return;
    o = dst;
    o = append_padded(o, sec / 3600u);
    *o++ = ':';
    o = append_padded(o, (sec % 3600u) / 60u);
    *o++ = ':';
    o = append_padded(o, sec % 60u);
    if ((unsigned)(o - dst) >= cap) o = dst + (cap - 1);
    *o = 0;
}

static void copy_text(char *dst, unsigned cap, const char *src)
{
    unsigned i = 0;
    if (!cap) return;
    while (src[i] && i + 1 < cap) { dst[i] = src[i]; i++; }
    dst[i] = 0;
}

/* Read integer seconds from /proc/uptime ("SECONDS.IDLE ..."); 1 on hit. */
static int read_uptime_seconds(struct voxel_app_context *a, unsigned *out)
{
    char buf[48];
    uint32_t n = 0;
    unsigned sec = 0;
    unsigned i = 0;
    if (!a->host || !a->host->read_file) return 0;
    if (a->host->read_file(a->host->userdata, "/proc/uptime",
                           buf, sizeof(buf) - 1, &n) != 0)
        return 0;
    if (n >= sizeof(buf)) n = (uint32_t)(sizeof(buf) - 1);
    buf[n] = 0;
    if (buf[0] < '0' || buf[0] > '9') return 0;
    while (buf[i] >= '0' && buf[i] <= '9') {
        if (sec > (UINT32_MAX - 9u) / 10u) break;
        sec = sec * 10u + (unsigned)(buf[i] - '0');
        i++;
    }
    *out = sec;
    return 1;
}

static void refresh(struct voxel_app_context *a)
{
    struct clock_state *s = st(a);
    unsigned sec = 0;
    char *o;

    if (read_uptime_seconds(a, &sec)) {
        s->elapsed = sec;
        copy_text(s->source, sizeof(s->source), "Source: /proc/uptime");
    } else {
        /* Fallback only: nominal-FPS frame counter (see header comment). */
        s->elapsed = s->frames / CLOCK_NOMINAL_FPS;
        copy_text(s->source, sizeof(s->source),
                  "Source: frame counter (60 FPS nominal)");
    }
    format_hhmmss(s->time, sizeof(s->time), s->elapsed);

    copy_text(s->frames_text, sizeof(s->frames_text), "Frames: ");
    o = s->frames_text;
    while (*o) o++;
    o = append_decimal(o, s->frames);
    if ((unsigned)(o - s->frames_text) >= sizeof(s->frames_text))
        o = s->frames_text + (sizeof(s->frames_text) - 1);
    *o = 0;
}

void voxel_clock_init(struct voxel_app_context *a)
{
    struct clock_state *s = st(a);
    s->frames = 0;
    s->elapsed = 0;
    s->time[0] = 0;
    s->source[0] = 0;
    s->frames_text[0] = 0;
    refresh(a);
}

void voxel_clock_draw(struct voxel_app_context *a)
{
    struct clock_state *s = st(a);
    /* The demo repaints every frame, so refresh the /proc read roughly
     * twice a second of loop iterations instead of on every draw. */
    if ((s->frames++ % CLOCK_REFRESH_FRAMES) == 0u) refresh(a);
    voxel_surface_clear(a->surface, VOXEL_UI_FACE);
    voxel_ui_window_frame(a->surface, (struct voxel_ui_rect){2, 2, (int32_t)a->surface->width - 4, (int32_t)a->surface->height - 4}, "Clock", 1);
    voxel_ui_text(a->surface, 20, 44, "ELAPSED (HH:MM:SS)", VOXEL_UI_TEXT);
    voxel_ui_bevel(a->surface, (struct voxel_ui_rect){18, 60, (int32_t)a->surface->width - 36, 44}, 1);
    voxel_ui_text(a->surface, 30, 74, s->time[0] ? s->time : "00:00:00", VOXEL_UI_TEXT);
    voxel_ui_text(a->surface, 20, 124, s->frames_text, VOXEL_UI_TEXT);
    voxel_ui_text(a->surface, 20, 142, s->source, VOXEL_UI_TEXT);
    voxel_ui_button(a->surface, (struct voxel_ui_rect){(int32_t)a->surface->width - 100, (int32_t)a->surface->height - 40, 84, 24}, "REFRESH", 0);
}

int voxel_clock_pointer(struct voxel_app_context *a, int32_t x, int32_t y)
{
    if (x >= (int32_t)a->surface->width - 100 && x < (int32_t)a->surface->width - 16 &&
        y >= (int32_t)a->surface->height - 40 && y < (int32_t)a->surface->height - 16) {
        refresh(a);
        return 1;
    }
    return 0;
}
