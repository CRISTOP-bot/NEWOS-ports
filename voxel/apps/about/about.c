#include "voxel/app.h"
#include "voxel/classic_ui.h"

static int loaded = 0;
static char ver[96];
static char up[48];
static char mem[64];

static void copy_line(char *dst, unsigned cap, const char *src)
{
    unsigned i = 0;
    if (!cap) return;
    while (src[i] && src[i] != '\n' && i + 1 < cap) { dst[i] = src[i]; i++; }
    dst[i] = 0;
}

static void load_info(struct voxel_app_context *a)
{
    char buf[128]; uint32_t n = 0;
    ver[0]=0; up[0]=0; mem[0]=0;
    if (a->host && a->host->read_file && a->host->read_file(a->host->userdata, "/proc/version", buf, sizeof(buf)-1, &n) == 0) { buf[n]=0; copy_line(ver, sizeof(ver), buf); }
    if (!ver[0]) copy_line(ver, sizeof(ver), "NEWOS (x86_64)");
    n=0; if (a->host && a->host->read_file && a->host->read_file(a->host->userdata, "/proc/uptime", buf, sizeof(buf)-1, &n) == 0) { buf[n]=0; copy_line(up, sizeof(up), buf); }
    if (!up[0]) copy_line(up, sizeof(up), "unavailable");
    n=0; if (a->host && a->host->read_file && a->host->read_file(a->host->userdata, "/proc/meminfo", buf, sizeof(buf)-1, &n) == 0) { buf[n]=0; copy_line(mem, sizeof(mem), buf); }
    if (!mem[0]) copy_line(mem, sizeof(mem), "unavailable");
    loaded = 1;
}

void voxel_about_draw(struct voxel_app_context *a)
{
    if (!loaded) load_info(a);
    voxel_surface_clear(a->surface, VOXEL_UI_FACE);
    voxel_ui_window_frame(a->surface, (struct voxel_ui_rect){2,2,(int32_t)a->surface->width-4,(int32_t)a->surface->height-4}, "About VOXEL", 1);
    voxel_ui_icon(a->surface, 16, 44, 0, "VOXEL", 0);
    voxel_ui_text(a->surface, 90, 48, "VOXEL CLASSIC DESKTOP", VOXEL_UI_TEXT);
    voxel_ui_text(a->surface, 90, 64, ver, VOXEL_UI_TEXT);
    voxel_ui_bevel(a->surface, (struct voxel_ui_rect){16, 92, (int32_t)a->surface->width-32, 1}, 1);
    voxel_ui_text(a->surface, 16, 104, "MIT licensed - NEWOS native", VOXEL_UI_TEXT);
    voxel_ui_text(a->surface, 16, 120, "Software compositor + classic UI", VOXEL_UI_TEXT);
    voxel_ui_text(a->surface, 16, 140, "UPTIME (s):", VOXEL_UI_TEXT);
    voxel_ui_text(a->surface, 110, 140, up, VOXEL_UI_TEXT);
    voxel_ui_text(a->surface, 16, 156, "MEMORY:", VOXEL_UI_TEXT);
    voxel_ui_text(a->surface, 80, 156, mem, VOXEL_UI_TEXT);
    voxel_ui_text(a->surface, 16, 176, "Apps: Explorer Editor Notes Calc", VOXEL_UI_TEXT);
    voxel_ui_text(a->surface, 16, 192, "Clock Sysinfo Hex Image Run TTT", VOXEL_UI_TEXT);
    voxel_ui_text(a->surface, 16, 212, "Todo corre dentro de VOXEL (ventanas).", 0x00808080u);
    voxel_ui_button(a->surface, (struct voxel_ui_rect){(int32_t)a->surface->width-86, (int32_t)a->surface->height-34, 72, 22}, "OK", 0);
}
