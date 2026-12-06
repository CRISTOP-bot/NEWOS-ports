#include "voxel/app.h"
#include "voxel/classic_ui.h"

struct hex_state {
    char path[96];
    uint8_t buf[256];
    uint32_t n;
    uint32_t offset;
    char status[24];
};

static struct hex_state *st(struct voxel_app_context *a){ return (struct hex_state*)a->state; }
static void setst(struct hex_state *s,const char*m){ unsigned i=0; while(m[i]&&i<sizeof(s->status)-1){s->status[i]=m[i];i++;} s->status[i]=0; }
static void setpath(struct hex_state *s,const char*m){ unsigned i=0; while(m && m[i]&&i<sizeof(s->path)-1){s->path[i]=m[i];i++;} s->path[i]=0; }

static void load(struct voxel_app_context *a)
{
    struct hex_state *s = st(a);
    s->n = 0;
    if (!a->host || !a->host->read_file) { setst(s, "NO HOST"); return; }
    if (!s->path[0]) setpath(s, "/bin/hello");
    if (a->host->read_file(a->host->userdata, s->path, s->buf, sizeof(s->buf), &s->n) != 0) { setst(s, "ERROR READ"); s->n=0; return; }
    {
        char msg[24]; unsigned i=0; uint32_t v=s->n; char tmp[12]; unsigned tn=0;
        msg[i++]='O'; msg[i++]='K'; msg[i++]=' ';
        if(v==0) tmp[tn++]='0';
        while(v && tn<sizeof(tmp)){ tmp[tn++]=(char)('0'+(v%10)); v/=10; }
        while(tn>0 && i+1<sizeof(msg)) msg[i++]=tmp[--tn];
        msg[i++]='B'; msg[i]=0;
        setst(s,msg);
    }
}

void voxel_hexview_init(struct voxel_app_context *a)
{
    struct hex_state *s = st(a);
    setpath(s, "/bin/hello"); s->n=0; s->offset=0; setst(s, "LISTO");
    load(a);
}

static void hex2(char *o, uint8_t v){ static const char*d="0123456789ABCDEF"; o[0]=d[(v>>4)&0xF]; o[1]=d[v&0xF]; }

void voxel_hexview_draw(struct voxel_app_context *a)
{
    struct hex_state *s = st(a);
    uint32_t row, i;
    voxel_surface_clear(a->surface, VOXEL_UI_FACE);
    voxel_ui_window_frame(a->surface, (struct voxel_ui_rect){2,2,(int32_t)a->surface->width-4,(int32_t)a->surface->height-4}, "Hex Viewer", 1);
    char off[24]; unsigned oi=0; uint32_t v=s->offset; char tmp[12]; unsigned tn=0;
    off[oi++]='o'; off[oi++]='f'; off[oi++]='f'; off[oi++]=':'; off[oi++]='0'; off[oi++]='x';
    if(v==0) tmp[tn++]='0';
    while(v && tn<sizeof(tmp)){ static const char*h="0123456789ABCDEF"; tmp[tn++]=h[v&0xF]; v>>=4; }
    while(tn>0 && oi+1<sizeof(off)) off[oi++]=tmp[--tn];
    off[oi]=0;
    voxel_ui_text(a->surface, 14, 34, s->path, VOXEL_UI_TEXT);
    voxel_ui_text(a->surface, (int32_t)a->surface->width-140, 34, off, VOXEL_UI_TEXT);
    voxel_ui_text(a->surface, (int32_t)a->surface->width-60, 34, s->status, VOXEL_UI_TEXT);
    voxel_ui_button(a->surface,(struct voxel_ui_rect){14,50,50,18},"/bin",0);
    voxel_ui_button(a->surface,(struct voxel_ui_rect){70,50,50,18},"etc",0);
    voxel_ui_button(a->surface,(struct voxel_ui_rect){126,50,50,18},"NEXT",0);
    voxel_ui_button(a->surface,(struct voxel_ui_rect){182,50,50,18},"PREV",0);
    for (row=0; row<8; row++) {
        uint32_t base = s->offset + row*8;
        char line[64];
        unsigned p=0;
        for(i=0;i<8 && p+3 < sizeof(line);i++){
            uint32_t idx = base+i;
            if (idx < s->n) { hex2(&line[p], s->buf[idx]); p+=2; line[p++]=' '; }
            else { line[p++]='.'; line[p++]='.'; line[p++]=' '; }
        }
        line[p++]=' ';
        for(i=0;i<8 && p+1 < sizeof(line);i++){
            uint32_t idx = base+i;
            char c = (idx < s->n) ? (char)s->buf[idx] : ' ';
            if (c < 32 || c > 126) c = '.';
            line[p++] = c;
        }
        line[p]=0;
        voxel_ui_text(a->surface, 14, 78 + (int32_t)row*16, line, VOXEL_UI_TEXT);
    }
}

int voxel_hexview_pointer(struct voxel_app_context *a, int32_t x, int32_t y)
{
    struct hex_state *s = st(a);
    if (y>=50 && y<68 && x>=14 && x<64) { setpath(s, "/bin/hello"); s->offset=0; load(a); return 1; }
    if (y>=50 && y<68 && x>=70 && x<120) { setpath(s, "/etc/os-release"); s->offset=0; load(a); return 1; }
    if (y>=50 && y<68 && x>=126 && x<176) { if (s->offset + 64 < s->n) s->offset += 64; return 1; }
    if (y>=50 && y<68 && x>=182 && x<232) { if (s->offset >= 64) s->offset -= 64; else s->offset = 0; return 1; }
    return 0;
}
