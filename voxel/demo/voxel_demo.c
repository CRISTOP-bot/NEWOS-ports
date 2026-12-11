#include "voxel/classic_ui.h"
#include "voxel/compositor.h"
#include "voxel/input.h"
#include "voxel/app.h"
#include "voxel/keymap.h"

#include <stdint.h>
#include <stddef.h>

#define VIEW_W 640u
#define VIEW_H 480u
#define TASKBAR_H 30
#define TITLE_H 22
#define APP_COUNT VOXEL_APP_COUNT
static int doom_launch_requested = 0;
static int scale_to_panel = 0;      /* persisted in /fat/VOXEL.CFG as scale=1 */
#define POPUP_W VIEW_W
#define POPUP_H VIEW_H
#define MENU_W 188u
#define MENU_ITEMS 12u
#define MENU_H (MENU_ITEMS * 20u + 8u)
#define CURSOR_W 16u
#define CURSOR_H 24u
/* Nominal demo frame rate: the main loop sleeps 16 ms per frame (~60 FPS).
 * The Clock app is drawn once per demo frame, so its draw count tracks the
 * demo frame counter; it divides that count by this nominal rate as its
 * fallback elapsed-time source (apps/clock/clock.c CLOCK_NOMINAL_FPS must
 * match). */
#define DEMO_NOMINAL_FPS 60u

struct app_window {
    struct voxel_surface surface;
    uint32_t *pixels;
    uint32_t width, height;
    int32_t x, y, restore_x, restore_y, restore_w, restore_h;
    int visible, minimized, maximized;
    const char *title;
};

static uint32_t output_pixels[VIEW_W * VIEW_H];
static uint32_t desktop_pixels[VIEW_W * VIEW_H];
static uint32_t app_pixels[APP_COUNT][VIEW_W * (VIEW_H - TASKBAR_H)];
static struct voxel_app_context app_contexts[APP_COUNT];
static struct voxel_app_host app_host;
static struct voxel_theme_state theme = { VOXEL_UI_DESKTOP, VOXEL_UI_FACE, VOXEL_UI_NAVY, 0, 0 };
static uint32_t menu_pixels[POPUP_W * POPUP_H];
static uint32_t cursor_pixels[CURSOR_W * CURSOR_H];
static struct voxel_surface desktop, menu_surface, cursor;
static struct app_window apps[APP_COUNT];
static struct voxel_compositor compositor;
static struct voxel_framebuffer fb;
static int active_app=-1, menu_open=0;
static struct app_window *dragging=0;
static int32_t drag_dx,drag_dy;
static uint32_t previous_buttons=0;
static uint64_t previous_pointer_seq=0;
static int needs_full_frame=1;
static struct voxel_key_decoder keydecoder;
static const char no_fb[]="VOXEL: no supported NEWOS framebuffer; boot with Limine graphics.\n";
static const char no_space[]="VOXEL: unable to initialize classic desktop surfaces.\n";
static const char present_error[]="VOXEL: framebuffer presentation failed.\n";
static const char ready[]="VOXEL: classic desktop ready; mouse supports Start, windows, menus and title-bar dragging.\n";
static const char completed[]="VOXEL: classic desktop demo completed successfully.\n";

int voxel_editor_load(struct voxel_app_context *a, const char *path);
int voxel_imageview_open(struct voxel_app_context *a, const char *path);
static void raise_app(int id);

static int ends_with(const char *s, const char *suffix)
{
    unsigned n = 0, m = 0, i;
    while (s[n]) n++;
    while (suffix[m]) m++;
    if (m > n) return 0;
    for (i = 0; i < m; i++) {
        char a = s[n - m + i];
        char b = suffix[i];
        if (a >= 'A' && a <= 'Z') a = (char)(a + ('a' - 'A'));
        if (b >= 'A' && b <= 'Z') b = (char)(b + ('a' - 'A'));
        if (a != b) return 0;
    }
    return 1;
}

static int demo_open_image(void *u, const char *path)
{
    (void)u;
    if (!path || !path[0]) return -1;
    if (voxel_imageview_open(&app_contexts[VOXEL_APP_IMAGEVIEW], path) == 0) {
        raise_app(VOXEL_APP_IMAGEVIEW);
        return 0;
    }
    return -1;
}

static void demo_open_path(void *u, const char *path)
{
    (void)u;
    if (!path || !path[0]) return;
    if (ends_with(path, ".bmp")) {
        if (demo_open_image(u, path) == 0) return;
    }
    if (voxel_editor_load(&app_contexts[VOXEL_APP_EDITOR], path) == 0) {
        raise_app(VOXEL_APP_EDITOR);
        return;
    }
    /* fallback: try image */
    (void)demo_open_image(u, path);
}

static long os_write(const char *text,size_t length)
{
    long result;
    __asm__ __volatile__("int $0x80":"=a"(result):"a"((long)VOXEL_SYS_WRITE),"D"((long)1),"S"((long)(uintptr_t)text),"d"((long)length):"memory");
    return result;
}

static uint32_t parse_frame_limit(int argc,char **argv)
{
    int i;
    for(i=1;i+1<argc;++i) {
        const char *p=argv[i];
        if(p[0]=='-'&&p[1]=='-'&&p[2]=='f'&&p[3]=='r'&&p[4]=='a'&&p[5]=='m'&&p[6]=='e'&&p[7]=='s'&&p[8]=='\0') {
            uint32_t value=0;
            p=argv[i+1];
            if(!*p) return 0;
            for(;*p>='0'&&*p<='9';++p) {
                uint32_t digit=(uint32_t)(*p-'0');
                if(value>(UINT32_MAX-digit)/10u) return UINT32_MAX;
                value=value*10u+digit;
            }
            return *p?0:value;
        }
    }
    return 0;
}


static uint32_t shade(uint32_t c, int delta)
{
    int r = (int)((c >> 16) & 0xff) + delta;
    int g = (int)((c >> 8) & 0xff) + delta;
    int b = (int)(c & 0xff) + delta;
    if (r < 0) r = 0;
    if (r > 255) r = 255;
    if (g < 0) g = 0;
    if (g > 255) g = 255;
    if (b < 0) b = 0;
    if (b > 255) b = 255;
    return 0xff000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

static void draw_wallpaper(struct voxel_surface *s)
{
    uint32_t y, x;
    uint32_t base = theme.desktop ? theme.desktop : VOXEL_UI_DESKTOP;
    uint32_t alt = shade(base, -10);
    if (!s || !s->pixels) return;
    for (y = 0; y < s->height; ++y) {
        for (x = 0; x < s->width; ++x) {
            uint32_t c = (((x ^ y) & 1u) == 0u) ? base : alt;
            s->pixels[(size_t)y * s->stride_pixels + x] = c;
        }
    }
}

static char uptime_text[16] = "UP --";

static void update_uptime(void)
{
    char buf[48];
    uint32_t n = 0;
    unsigned i = 0, j = 0;
    /* /proc/uptime: "SECONDS ..." */
    if (!app_host.read_file) return;
    if (app_host.read_file(app_host.userdata, "/proc/uptime", buf, sizeof(buf)-1, &n) != 0) return;
    buf[n] = 0;
    while (buf[i] && buf[i] != '.' && buf[i] != ' ' && i < 10) i++;
    /* format as UP <secs>s */
    uptime_text[j++] = 'U'; uptime_text[j++] = 'P'; uptime_text[j++] = ' ';
    {
        unsigned k = 0;
        for (k = 0; k < i && j < sizeof(uptime_text)-2; k++) uptime_text[j++] = buf[k];
    }
    uptime_text[j++] = 's';
    uptime_text[j] = 0;
}

static void draw_desktop(void)
{
    (void)voxel_surface_init(&desktop,VIEW_W,VIEW_H,VIEW_W,VOXEL_XRGB8888,desktop_pixels,VIEW_W*VIEW_H);
    draw_wallpaper(&desktop);
    voxel_ui_icon(&desktop,12,14,0,"Explorer",0);
    voxel_ui_icon(&desktop,12,66,1,"Editor",0);
    voxel_ui_icon(&desktop,12,118,0,"Notes",0);
    voxel_ui_icon(&desktop,12,170,2,"Settings",0);
    voxel_ui_icon(&desktop,12,222,0,"Calculator",0);
    voxel_ui_icon(&desktop,12,274,3,"System Info",0);
    voxel_ui_icon(&desktop,12,326,0,"Clock",0);
    voxel_ui_text(&desktop, VIEW_W - 160, VIEW_H - TASKBAR_H - 18, "NEWOS - VOXEL DESKTOP", 0x00D8F0F0u);
    /* Pixel-art desktop bitmap accent: intentionally flat, not a gradient. */
    voxel_ui_taskbar(&desktop,VIEW_W,VIEW_H,menu_open);
    /* tray overlay: uptime */
    voxel_ui_text(&desktop, (int32_t)VIEW_W - 82, (int32_t)VIEW_H - TASKBAR_H + 10, uptime_text, VOXEL_UI_TEXT);
    /* active app name hint */
    if (active_app >= 0 && active_app < APP_COUNT) {
        const struct voxel_app_descriptor *d = voxel_app_get((enum voxel_app_id)active_app);
        if (d && d->title) voxel_ui_text(&desktop, 82, (int32_t)VIEW_H - TASKBAR_H + 10, d->title, VOXEL_UI_TEXT);
    }
}







static void paint_app(int id)
{
    if(id>=0&&id<APP_COUNT) voxel_app_draw(&app_contexts[id],(enum voxel_app_id)id);
}

static uint32_t layer_for_surface(const struct voxel_surface *surface)
{
    size_t i;
    for(i=0;i<compositor.layer_count;++i)
        if(compositor.layers[i].surface==surface) return (uint32_t)i;
    return UINT32_MAX;
}

static void raise_app(int id)
{
    uint32_t index;
    if(id<0||id>=APP_COUNT) return;
    apps[id].visible=1; apps[id].minimized=0; active_app=id;
    index=layer_for_surface(&apps[id].surface);
    if(index!=UINT32_MAX) (void)voxel_compositor_raise(&compositor,index);
    /* Keep cursor above all application windows. */
    index=layer_for_surface(&cursor);
    if(index!=UINT32_MAX) (void)voxel_compositor_raise(&compositor,index);
}

static void set_visible(struct app_window *a,int visible)
{
    uint32_t i=layer_for_surface(&a->surface);
    a->visible=visible;
    if(i!=UINT32_MAX) voxel_compositor_set_visible(&compositor,i,visible);
}

static const enum voxel_app_id menu_apps[MENU_ITEMS] = {
    VOXEL_APP_EXPLORER,
    VOXEL_APP_EDITOR,
    VOXEL_APP_NOTES,
    VOXEL_APP_IMAGEVIEW,
    VOXEL_APP_HEXVIEW,
    VOXEL_APP_CALC,
    VOXEL_APP_CLOCK,
    VOXEL_APP_SYSINFO,
    VOXEL_APP_TTT,
    VOXEL_APP_SETTINGS,
    VOXEL_APP_RUN,
    VOXEL_APP_ABOUT
};
static const char *const menu_labels[MENU_ITEMS] = {
    "Explorer",
    "Editor",
    "Notes",
    "Image Viewer",
    "Hex Viewer",
    "Calculator",
    "Clock",
    "System Info",
    "Tic-Tac-Toe",
    "Settings",
    "Run (windowed)",
    "About VOXEL"
};

static void draw_popup(void)
{
    voxel_surface_clear(&menu_surface,0);
    if(menu_open) {
        voxel_ui_menu(&menu_surface,(struct voxel_ui_rect){0,(int32_t)VIEW_H-TASKBAR_H-(int32_t)MENU_H+1,188,(int32_t)MENU_H},menu_labels,(int)MENU_ITEMS,-1);
    }
}

/* Classic two-tone arrow. 'X' = black outline, 'W' = white fill,
 * '.' = transparent. The tip is at (0,0), i.e. the pointer's hotspot. */
static const char *const cursor_arrow[24] = {
    "X...............",
    "XX..............",
    "XWX.............",
    "XWWX............",
    "XWWWX...........",
    "XWWWWX..........",
    "XWWWWWX.........",
    "XWWWWWWX........",
    "XWWWWWWWX.......",
    "XWWWWWWWWX......",
    "XWWWWWWWWWX.....",
    "XWWWWWWWWWWX....",
    "XWWWWWWWWWWWX...",
    "XWWWWWWWWWWWWX..",
    "XWWWWWWWWWWWWWX.",
    "XWWWWWWWWWWWWWWX",
    "XWWWWXXWWWWW....",
    "XWWX..XWWX......",
    "XWX....XWX......",
    "XX......XX......",
    "X...............",
    "................",
    "................",
    "................"
};

static void draw_pointer(void)
{
    uint32_t y, x;
    voxel_surface_clear(&cursor,0x00000000u);
    /* Redrawn only when the layer moves; the mask is constant, but the
     * surface is rebuilt here so the compositor always sees opaque pixels. */
    for(y=0;y<CURSOR_H;++y) {
        for(x=0;x<CURSOR_W;++x) {
            char c=cursor_arrow[y][x];
            if(c=='X') (void)voxel_surface_put_pixel(&cursor,(int32_t)x,(int32_t)y,0xff000000u);
            else if(c=='W') (void)voxel_surface_put_pixel(&cursor,(int32_t)x,(int32_t)y,0xffffffffu);
        }
    }
}

static int point_in(int32_t x,int32_t y,int32_t rx,int32_t ry,int32_t rw,int32_t rh)
{
    return x>=rx&&y>=ry&&x<rx+rw&&y<ry+rh;
}

static int app_at(int32_t x,int32_t y)
{
    int i;
    /* compositor order is back-to-front; inspect front-to-back. */
    size_t layer;
    for(layer=compositor.layer_count;layer>1;--layer) {
        const struct voxel_layer *l=&compositor.layers[layer-1];
        for(i=0;i<APP_COUNT;++i) if(l->surface==&apps[i].surface&&l->visible&&apps[i].visible&&!apps[i].minimized&&
            point_in(x,y,apps[i].x,apps[i].y,(int32_t)apps[i].width,(int32_t)apps[i].height)) return i;
    }
    return -1;
}

static void draw_task_buttons(void)
{
    int i;
    for(i=0;i<APP_COUNT;++i) {
        int32_t x=76+(i%4)*140;
        const struct voxel_app_descriptor *d=voxel_app_get((enum voxel_app_id)i);
        struct voxel_ui_rect r={x,(int32_t)VIEW_H-TASKBAR_H+3,136,TASKBAR_H-6};
        if(apps[i].visible&&d) voxel_ui_button(&desktop,r,d->title,active_app==i&&!apps[i].minimized);
    }
}

static void pointer_click(int32_t x,int32_t y,uint32_t buttons)
{
    int id;
    if(y>=(int32_t)VIEW_H-TASKBAR_H) {
        if(x<70) { menu_open=!menu_open; return; }
        if(x>=76) {
            int slot=(x-76)/140;
            if(slot>=0&&slot<APP_COUNT&&apps[slot].visible) {
                if(active_app==slot&&!apps[slot].minimized) {
                    apps[slot].minimized=1; set_visible(&apps[slot],0); active_app=-1;
                } else raise_app(slot);
            }
        }
        return;
    }
    if(menu_open) {
        int menu_y=(int32_t)VIEW_H-TASKBAR_H-(int32_t)MENU_H+1;
        if(point_in(x,y,0,menu_y,(int32_t)MENU_W,(int32_t)MENU_H)) {
            int item=(y-menu_y-4)/20;
            menu_open=0;
            if(item>=0 && item<(int)MENU_ITEMS) raise_app(menu_apps[item]);
            return;
        }
        menu_open=0;
    }
    id=app_at(x,y);
    if(id>=0) {
        struct app_window *a=&apps[id];
        int32_t lx=x-a->x,ly=y-a->y;
        raise_app(id);
        if(ly>=7&&ly<7+TITLE_H) {
            /* Frame inset + titlebar inset put the close button at width-24. */
            int close_x=(int32_t)a->width-25;
            if(lx>=close_x&&lx<close_x+14) {
                set_visible(a,0); a->minimized=0; active_app=-1; dragging=0; return;
            }
            if(lx>=close_x-16&&lx<close_x-2) {
                if(!a->maximized) {
                    a->restore_x=a->x; a->restore_y=a->y;
                    a->restore_w=(int32_t)a->width; a->restore_h=(int32_t)a->height;
                    a->x=0;a->y=0;a->width=VIEW_W;a->height=VIEW_H-TASKBAR_H;a->maximized=1;
                    (void)voxel_surface_init(&a->surface,a->width,a->height,a->width,VOXEL_XRGB8888,a->pixels,VIEW_W*(VIEW_H-TASKBAR_H));
                } else {
                    a->x=a->restore_x;a->y=a->restore_y;a->width=(uint32_t)a->restore_w;a->height=(uint32_t)a->restore_h;a->maximized=0;
                    (void)voxel_surface_init(&a->surface,a->width,a->height,a->width,VOXEL_XRGB8888,a->pixels,VIEW_W*(VIEW_H-TASKBAR_H));
                }
                paint_app(id); return;
            }
            if(lx>=close_x-32&&lx<close_x-18) {
                a->minimized=1;set_visible(a,0);active_app=-1;dragging=0;return;
            }
            if(buttons&1u) { dragging=a;drag_dx=lx;drag_dy=ly; }
        } else {
            (void)voxel_app_pointer(&app_contexts[id],(enum voxel_app_id)id,lx,ly);
        }
        return;
    }
    if(x<72&&y<374) {
        if(y<62) raise_app(VOXEL_APP_EXPLORER);
        else if(y<114) raise_app(VOXEL_APP_EDITOR);
        else if(y<166) raise_app(VOXEL_APP_NOTES);
        else if(y<218) raise_app(VOXEL_APP_SETTINGS);
        else if(y<270) raise_app(VOXEL_APP_CALC);
        else if(y<322) raise_app(VOXEL_APP_SYSINFO);
        else raise_app(VOXEL_APP_CLOCK);
    }
}

int main(int argc,char **argv)
{
    uint32_t frame_limit=parse_frame_limit(argc,argv),frame=0;
    uint32_t origin_x,origin_y;
    struct voxel_pointer pointer;
    struct voxel_rect full={0,0,VIEW_W,VIEW_H};
    if(voxel_framebuffer_open(&fb)!=0||fb.info.width<VIEW_W||fb.info.height<VIEW_H) {
        (void)os_write(no_fb,sizeof(no_fb)-1u);return 1;
    }
    if(voxel_surface_init(&desktop,VIEW_W,VIEW_H,VIEW_W,VOXEL_XRGB8888,desktop_pixels,VIEW_W*VIEW_H)||
       voxel_surface_init(&menu_surface,POPUP_W,POPUP_H,POPUP_W,VOXEL_ARGB8888,menu_pixels,POPUP_W*POPUP_H)||
       voxel_surface_init(&cursor,CURSOR_W,CURSOR_H,CURSOR_W,VOXEL_ARGB8888,cursor_pixels,CURSOR_W*CURSOR_H)||
       voxel_compositor_init(&compositor,VIEW_W,VIEW_H,VIEW_W,output_pixels,VIEW_W*VIEW_H)) {
        (void)os_write(no_space,sizeof(no_space)-1u);return 1;
    }
    voxel_newos_app_host_init(&app_host);
    app_host.theme=&theme;
    app_host.open_path = demo_open_path;
    app_host.open_image = demo_open_image;
    voxel_ui_set_palette(&theme);   /* widgets follow the persisted theme */
    update_uptime();
    for(int i=0;i<APP_COUNT;++i) {
        const struct voxel_app_descriptor *d=voxel_app_get((enum voxel_app_id)i);
        uint32_t w=(i==VOXEL_APP_EXPLORER?380u:320u),h=(i==VOXEL_APP_EXPLORER?300u:240u);
        apps[i]=(struct app_window){.pixels=app_pixels[i],.width=w,.height=h,.x=35+(i%3)*46,.y=35+(i%3)*38,.visible=(i==VOXEL_APP_EXPLORER||i==VOXEL_APP_SETTINGS),.title=d?d->title:"Application"};
        if(voxel_surface_init(&apps[i].surface,w,h,VIEW_W,VOXEL_XRGB8888,app_pixels[i],VIEW_W*(VIEW_H-TASKBAR_H))) {
            (void)os_write(no_space,sizeof(no_space)-1u);return 1;
        }
        voxel_app_init(&app_contexts[i],(enum voxel_app_id)i,&apps[i].surface,&app_host);
    }
    draw_desktop();draw_pointer();for(int i=0;i<APP_COUNT;++i)paint_app(i);draw_popup();
    if(voxel_compositor_add(&compositor,&desktop,0,0,0)) {
        (void)os_write(no_space,sizeof(no_space)-1u);return 1;
    }
    for(int i=0;i<APP_COUNT;++i) {
        if(voxel_compositor_add(&compositor,&apps[i].surface,apps[i].x,apps[i].y,0)) {
            (void)os_write(no_space,sizeof(no_space)-1u);return 1;
        }
    }
    if(voxel_compositor_add(&compositor,&menu_surface,0,0,0)||voxel_compositor_add(&compositor,&cursor,0,0,0)) {
        (void)os_write(no_space,sizeof(no_space)-1u);return 1;
    }
    for(int i=0;i<APP_COUNT;++i) {
        voxel_compositor_set_visible(&compositor,(uint32_t)(i+1),apps[i].visible);
        if(apps[i].visible) (void)voxel_compositor_raise(&compositor,(uint32_t)(i+1));
    }
    /* Hide the menu by surface, never by a hard-coded layer index: raising
     * visible apps above reorders the array before the menu/cursor are added. */
    {
        uint32_t mi=layer_for_surface(&menu_surface);
        if(mi!=UINT32_MAX) voxel_compositor_set_visible(&compositor,mi,0);
    }
    active_app=VOXEL_APP_EXPLORER;
    {
        uint32_t cursor_layer=layer_for_surface(&cursor);
        if(cursor_layer!=UINT32_MAX) {
            compositor.layers[cursor_layer].x=(int32_t)(VIEW_W/2);
            compositor.layers[cursor_layer].y=(int32_t)(VIEW_H/2);
            (void)voxel_compositor_raise(&compositor,cursor_layer);
        }
    }
    /* Optional fullscreen mode: default is the original centered 1:1 view,
     * because scaling can distort the pointer and make the window feel huge.
     * Settings writes `scale=1` to /fat/VOXEL.CFG to opt in. */
    {
        char cfg[64];
        uint32_t n=0, i;
        scale_to_panel=0;
        if(app_host.read_file)
            (void)app_host.read_file(app_host.userdata,"/fat/VOXEL.CFG",cfg,
                                     sizeof(cfg),&n);
        for(i=0;i+7u<n;i++)
            if(cfg[i]=='s'&&cfg[i+1]=='c'&&cfg[i+2]=='a'&&cfg[i+3]=='l'&&
               cfg[i+4]=='e'&&cfg[i+5]=='='&&cfg[i+6]=='1')
                scale_to_panel=1;
    }
    if(scale_to_panel){ origin_x=0u;origin_y=0u; }
    else {
        origin_x=(uint32_t)((fb.info.width-VIEW_W)/2u);
        origin_y=(uint32_t)((fb.info.height-VIEW_H)/2u);
    }
    voxel_key_decoder_init(&keydecoder);
    (void)voxel_console_gui_claim();
    (void)voxel_keyboard_grab();
    (void)os_write(ready,sizeof(ready)-1u);
    while(frame_limit==0||frame<frame_limit) {
        int full_redraw=needs_full_frame;
        int changed=full_redraw;
        if(voxel_pointer_poll(&pointer)==0) {
            int64_t px=pointer.x<0?0:pointer.x,py=pointer.y<0?0:pointer.y;
            int32_t mx,my;
            if(scale_to_panel){
                mx=(int32_t)(((uint64_t)px*VIEW_W)/fb.info.width);
                my=(int32_t)(((uint64_t)py*VIEW_H)/fb.info.height);
            } else {
                mx=(int32_t)(px-(int64_t)origin_x);
                my=(int32_t)(py-(int64_t)origin_y);
            }
            if (mx < 0) mx = 0;
            if (my < 0) my = 0;
            if (mx >= (int32_t)VIEW_W) mx = (int32_t)VIEW_W - 1;
            if (my >= (int32_t)VIEW_H) my = (int32_t)VIEW_H - 1;
            uint32_t ci=layer_for_surface(&cursor);
            int pressed=(pointer.buttons&1u)&&!(previous_buttons&1u);
            if(ci==UINT32_MAX)return 1;
            if(pointer.sequence!=previous_pointer_seq) {
                int32_t ox=compositor.layers[ci].x,oy=compositor.layers[ci].y;
                if(ox!=mx||oy!=my) {
                    voxel_compositor_damage(&compositor,(struct voxel_rect){ox,oy,CURSOR_W,CURSOR_H});
                    voxel_compositor_damage(&compositor,(struct voxel_rect){mx,my,CURSOR_W,CURSOR_H});
                    changed=1;
                }
                previous_pointer_seq=pointer.sequence;
            }
            compositor.layers[ci].x=mx;compositor.layers[ci].y=my;(void)voxel_compositor_raise(&compositor,ci);
            if(pressed) { pointer_click(mx,my,pointer.buttons); full_redraw=1;changed=1; }
            if(!(pointer.buttons&1u)) dragging=0;
            if(dragging&&!dragging->maximized) {
                full_redraw=1;changed=1;
                dragging->x=mx-drag_dx;dragging->y=my-drag_dy;
                if(dragging->x<0)dragging->x=0;
                if(dragging->y<0)dragging->y=0;
                if(dragging->x+(int32_t)dragging->width>(int32_t)VIEW_W)
                    dragging->x=(int32_t)VIEW_W-(int32_t)dragging->width;
                if(dragging->y+(int32_t)dragging->height>(int32_t)VIEW_H-TASKBAR_H)
                    dragging->y=(int32_t)VIEW_H-TASKBAR_H-(int32_t)dragging->height;
            }
            previous_buttons=pointer.buttons;
        }
        if((frame % DEMO_NOMINAL_FPS) == 0u) { update_uptime(); full_redraw = 1; changed = 1; }
        draw_desktop();draw_task_buttons();draw_popup();draw_pointer();
        for(int i=0;i<APP_COUNT;++i) paint_app(i);
        for(int i=0;i<APP_COUNT;++i) {
            uint32_t li=layer_for_surface(&apps[i].surface);
            if(li!=UINT32_MAX) {
                compositor.layers[li].x=apps[i].x;compositor.layers[li].y=apps[i].y;
                voxel_compositor_set_visible(&compositor,li,apps[i].visible&&!apps[i].minimized);
            }
        }
        {
            uint32_t mi=layer_for_surface(&menu_surface),ci;
            if(mi!=UINT32_MAX) {
                compositor.layers[mi].y=0;
                voxel_compositor_set_visible(&compositor,mi,menu_open);
                (void)voxel_compositor_raise(&compositor,mi);
            }
            /* raise() above shifts indices, so look the cursor up again.
             * Setting visibility with the stale index hid the cursor. */
            ci=layer_for_surface(&cursor);
            if(ci!=UINT32_MAX){voxel_compositor_set_visible(&compositor,ci,1);(void)voxel_compositor_raise(&compositor,ci);}
        }
        {
            char keys[64];
            int kn=voxel_keyboard_read(keys,64);
            for(int ki=0;ki<kn;++ki) {
                uint32_t key=voxel_key_decode(&keydecoder,(unsigned char)keys[ki]);
                int consumed=0;
                if(!key) continue;              /* incomplete escape sequence */
                if(active_app>=0)
                    consumed=voxel_app_key(&app_contexts[active_app],
                                           (enum voxel_app_id)active_app,key);
                if(consumed) { full_redraw=1;changed=1; }
                /* Only an unconsumed Escape leaves the desktop. Plain 'q'
                 * must not quit the session from apps/file manager. */
                else if(key==VOXEL_KEY_ESCAPE) frame_limit=frame?frame:1;
            }
        }
        if(doom_launch_requested) { full_redraw=1;changed=1; }
        if(full_redraw) voxel_compositor_damage(&compositor,full);
        /* Idle frames skip both compose() and the fbwrite loop entirely.
         * Cursor-only motion recomposes just the old and new 16x24 rects. */
        if(changed) {
            if(voxel_compositor_present_dirty(&compositor,&fb,origin_x,origin_y)!=0) {
                (void)os_write(present_error,sizeof(present_error)-1u);return 1;
            }
            needs_full_frame=0;
        }
        if(doom_launch_requested){ (void)os_write(completed,sizeof(completed)-1u); return 0; }
        ++frame;if(voxel_sleep_ms(16u)<0)return 1;
    }
    (void)voxel_keyboard_release();
    (void)voxel_console_gui_release();
    if(frame_limit)(void)os_write(completed,sizeof(completed)-1u);
    return 0;
}
