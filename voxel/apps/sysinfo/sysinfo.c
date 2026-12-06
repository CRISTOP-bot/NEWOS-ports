#include "voxel/app.h"
#include "voxel/classic_ui.h"

struct sysinfo_state { int loaded; char lines[8][64]; };
static struct sysinfo_state *st(struct voxel_app_context *a){ return (struct sysinfo_state*)a->state; }

static void copy_line(char *dst, unsigned cap, const char *src)
{
    unsigned i = 0;
    if (!cap) return;
    while (src[i] && src[i] != '\n' && src[i] != '\r' && i + 1 < cap) { dst[i] = src[i]; i++; }
    dst[i] = 0;
}

static void read_line(struct voxel_app_context *a, const char *path, char *dst, unsigned cap, const char *fallback)
{
    char buf[128]; uint32_t n = 0;
    if (a->host && a->host->read_file && a->host->read_file(a->host->userdata, path, buf, sizeof(buf)-1, &n) == 0) {
        buf[n] = 0;
        copy_line(dst, cap, buf);
        if (dst[0]) return;
    }
    copy_line(dst, cap, fallback);
}

static void load(struct voxel_app_context *a)
{
    struct sysinfo_state *s = st(a);
    read_line(a, "/proc/version", s->lines[0], sizeof(s->lines[0]), "NEWOS (version unavailable)");
    read_line(a, "/proc/uptime", s->lines[1], sizeof(s->lines[1]), "uptime unavailable");
    read_line(a, "/proc/meminfo", s->lines[2], sizeof(s->lines[2]), "meminfo unavailable");
    read_line(a, "/proc/stat", s->lines[3], sizeof(s->lines[3]), "stat unavailable");
    read_line(a, "/proc/cpuinfo", s->lines[4], sizeof(s->lines[4]), "cpuinfo unavailable");
    read_line(a, "/proc/cmdline", s->lines[5], sizeof(s->lines[5]), "cmdline unavailable");
    copy_line(s->lines[6], sizeof(s->lines[6]), "VOXEL desktop - NEWOS x86_64");
    copy_line(s->lines[7], sizeof(s->lines[7]), "Click REFRESH para actualizar");
    s->loaded = 1;
}

void voxel_sysinfo_init(struct voxel_app_context *a) { load(a); }

void voxel_sysinfo_draw(struct voxel_app_context *a)
{
    struct sysinfo_state *s = st(a);
    static const char *labels[6] = { "VERSION", "UPTIME", "MEM", "STAT", "CPU", "CMDLINE" };
    int i;
    if (!s->loaded) load(a);
    voxel_surface_clear(a->surface, VOXEL_UI_FACE);
    voxel_ui_window_frame(a->surface, (struct voxel_ui_rect){2,2,(int32_t)a->surface->width-4,(int32_t)a->surface->height-4}, "System Info", 1);
    for (i = 0; i < 6; i++) {
        voxel_ui_text(a->surface, 14, 40 + i*26, labels[i], VOXEL_UI_TEXT);
        voxel_ui_bevel(a->surface, (struct voxel_ui_rect){80, 36 + i*26, (int32_t)a->surface->width-96, 18}, 1);
        voxel_ui_text(a->surface, 86, 40 + i*26, s->lines[i], VOXEL_UI_TEXT);
    }
    voxel_ui_text(a->surface, 14, (int32_t)a->surface->height-54, s->lines[6], VOXEL_UI_TEXT);
    voxel_ui_button(a->surface, (struct voxel_ui_rect){(int32_t)a->surface->width-100, (int32_t)a->surface->height-40, 84, 24}, "REFRESH", 0);
}

int voxel_sysinfo_pointer(struct voxel_app_context *a, int32_t x, int32_t y)
{
    if (x >= (int32_t)a->surface->width-100 && x < (int32_t)a->surface->width-16 &&
        y >= (int32_t)a->surface->height-40 && y < (int32_t)a->surface->height-16) {
        load(a);
        return 1;
    }
    return 0;
}
