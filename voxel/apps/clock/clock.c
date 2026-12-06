#include "voxel/app.h"
#include "voxel/classic_ui.h"

struct clock_state { char uptime[32]; char mem[48]; char ticks[16]; unsigned frames; };
static struct clock_state *st(struct voxel_app_context *a){ return (struct clock_state*)a->state; }

static void copy_line(char *dst, unsigned cap, const char *src)
{
    unsigned i = 0; if (!cap) return;
    while (src[i] && src[i] != '\n' && src[i] != '\r' && i + 1 < cap) { dst[i] = src[i]; i++; }
    dst[i] = 0;
}

static void read_first_line(struct voxel_app_context *a, const char *path, char *dst, unsigned cap, const char *fallback)
{
    char buf[128]; uint32_t n = 0;
    if (a->host && a->host->read_file && a->host->read_file(a->host->userdata, path, buf, sizeof(buf)-1, &n) == 0) {
        buf[n] = 0; copy_line(dst, cap, buf); if (dst[0]) return;
    }
    copy_line(dst, cap, fallback);
}

static void refresh(struct voxel_app_context *a)
{
    struct clock_state *s = st(a);
    char raw[48];
    unsigned sec = 0, i = 0;
    read_first_line(a, "/proc/uptime", raw, sizeof(raw), "0");
    while (raw[i] >= '0' && raw[i] <= '9') { sec = sec * 10 + (unsigned)(raw[i] - '0'); i++; }
    /* format H:MM:SS uptime */
    {
        unsigned h = sec / 3600u;
        unsigned m = (sec % 3600u) / 60u;
        unsigned ss = sec % 60u;
        char *o = s->uptime;
        /* simple decimal */
        if (h >= 100) { *o++ = (char)('0' + (h/100)%10); }
        if (h >= 10) { *o++ = (char)('0' + (h/10)%10); }
        *o++ = (char)('0' + (h%10)); *o++ = ':';
        *o++ = (char)('0' + (m/10)); *o++ = (char)('0' + (m%10)); *o++ = ':';
        *o++ = (char)('0' + (ss/10)); *o++ = (char)('0' + (ss%10)); *o = 0;
    }
    read_first_line(a, "/proc/meminfo", s->mem, sizeof(s->mem), "meminfo unavailable");
}

void voxel_clock_init(struct voxel_app_context *a)
{
    struct clock_state *s = st(a);
    s->uptime[0]=0; s->mem[0]=0; s->ticks[0]=0; s->frames=0;
    refresh(a);
}

void voxel_clock_draw(struct voxel_app_context *a)
{
    struct clock_state *s = st(a);
    /* refresh every draw call; demo redraws periodically */
    if ((s->frames++ % 30u) == 0u) refresh(a);
    voxel_surface_clear(a->surface, VOXEL_UI_FACE);
    voxel_ui_window_frame(a->surface, (struct voxel_ui_rect){2,2,(int32_t)a->surface->width-4,(int32_t)a->surface->height-4}, "Clock", 1);
    voxel_ui_text(a->surface, 20, 44, "UPTIME (HH:MM:SS)", VOXEL_UI_TEXT);
    voxel_ui_bevel(a->surface, (struct voxel_ui_rect){18,60,(int32_t)a->surface->width-36,44}, 1);
    voxel_ui_text(a->surface, 30, 74, s->uptime[0] ? s->uptime : "--:--:--", VOXEL_UI_TEXT);
    voxel_ui_text(a->surface, 20, 120, "MEMORIA", VOXEL_UI_TEXT);
    voxel_ui_bevel(a->surface, (struct voxel_ui_rect){18,136,(int32_t)a->surface->width-36,28}, 1);
    voxel_ui_text(a->surface, 24, 144, s->mem, VOXEL_UI_TEXT);
    voxel_ui_text(a->surface, 20, 180, "Fuente: /proc/uptime /proc/meminfo", VOXEL_UI_TEXT);
    voxel_ui_text(a->surface, 20, 196, "Actualiza al dibujar / REFRESH", VOXEL_UI_TEXT);
    voxel_ui_button(a->surface, (struct voxel_ui_rect){(int32_t)a->surface->width-100, (int32_t)a->surface->height-40, 84, 24}, "REFRESH", 0);
}

int voxel_clock_pointer(struct voxel_app_context *a, int32_t x, int32_t y)
{
    if (x >= (int32_t)a->surface->width-100 && x < (int32_t)a->surface->width-16 &&
        y >= (int32_t)a->surface->height-40 && y < (int32_t)a->surface->height-16) {
        refresh(a);
        return 1;
    }
    return 0;
}
