#include "voxel/app.h"
#include "voxel/classic_ui.h"
#include "../common/virtual_keyboard.h"

struct notes_state { char path[64]; char text[384]; unsigned len; char status[24]; };
static struct notes_state *st(struct voxel_app_context *a){ return (struct notes_state*)a->state; }
static void setst(struct notes_state *s,const char*m){ unsigned i=0; while(m[i]&&i<sizeof(s->status)-1){s->status[i]=m[i];i++;} s->status[i]=0; }
static void setpath(struct notes_state *s,const char*m){ unsigned i=0; while(m[i]&&i<sizeof(s->path)-1){s->path[i]=m[i];i++;} s->path[i]=0; }

void voxel_notes_init(struct voxel_app_context *a)
{
    struct notes_state *s = st(a);
    setpath(s, "/fat/NOTES.TXT");
    s->text[0]=0; s->len=0; setst(s, "NUEVA");
}

static void do_load(struct voxel_app_context *a)
{
    struct notes_state *s = st(a); uint32_t n=0; unsigned i;
    if (!a->host || !a->host->read_file || a->host->read_file(a->host->userdata, s->path, s->text, sizeof(s->text)-1, &n) != 0) { setst(s, "ERROR LOAD"); return; }
    s->text[n]=0; s->len=n; for(i=0;i<n;i++) if(!s->text[i]) s->text[i]='?'; setst(s, "CARGADO");
}
static void do_save(struct voxel_app_context *a)
{
    struct notes_state *s = st(a);
    if (!a->host || !a->host->write_file || a->host->write_file(a->host->userdata, s->path, s->text, s->len) != 0) { setst(s, "ERROR SAVE"); return; }
    setst(s, "GUARDADO");
}

void voxel_notes_draw(struct voxel_app_context *a)
{
    struct notes_state *s = st(a);
    voxel_surface_clear(a->surface, VOXEL_UI_FACE);
    voxel_ui_window_frame(a->surface, (struct voxel_ui_rect){2,2,(int32_t)a->surface->width-4,(int32_t)a->surface->height-4}, "Notes", 1);
    voxel_ui_button(a->surface,(struct voxel_ui_rect){12,30,54,18},"SAVE",0);
    voxel_ui_button(a->surface,(struct voxel_ui_rect){72,30,54,18},"LOAD",0);
    voxel_ui_button(a->surface,(struct voxel_ui_rect){132,30,54,18},"CLR",0);
    voxel_ui_text(a->surface, 194, 34, s->path, VOXEL_UI_TEXT);
    voxel_ui_text(a->surface, (int32_t)a->surface->width-90, 34, s->status, VOXEL_UI_TEXT);
    voxel_ui_bevel(a->surface,(struct voxel_ui_rect){10,54,(int32_t)a->surface->width-20,(int32_t)a->surface->height-160},1);
    voxel_ui_text(a->surface,16,62,s->text[0]?s->text:"(escribe aqui...)", s->text[0]?VOXEL_UI_TEXT:0x00808080u);
    voxel_ui_text(a->surface, 14, (int32_t)a->surface->height-118, "SAVE/LOAD: /fat/NOTES.TXT", VOXEL_UI_TEXT);
    voxel_vk_draw(a->surface,(int32_t)a->surface->height-100);
}

int voxel_notes_key(struct voxel_app_context *a, uint32_t k)
{
    struct notes_state *s = st(a);
    if ((k==8u||k==VOXEL_KEY_BACKSPACE) && s->len) { s->text[--s->len]=0; return 1; }
    if ((k==13u||k==VOXEL_KEY_ENTER) && s->len+1 < sizeof(s->text)) { s->text[s->len++]='\n'; s->text[s->len]=0; return 1; }
    if (k>=32 && k<127 && s->len+1 < sizeof(s->text)) { s->text[s->len++]=(char)k; s->text[s->len]=0; return 1; }
    return 0;
}

int voxel_notes_pointer(struct voxel_app_context *a, int32_t x, int32_t y)
{
    struct notes_state *s = st(a); uint32_t key=0; unsigned len=s->len;
    if (y>=30 && y<48 && x>=12 && x<66) { do_save(a); return 1; }
    if (y>=30 && y<48 && x>=72 && x<126) { do_load(a); return 1; }
    if (y>=30 && y<48 && x>=132 && x<186) { s->text[0]=0; s->len=0; setst(s,"LIMPIO"); return 1; }
    if (y>=(int32_t)a->surface->height-100 && voxel_vk_pointer(a->surface,x,y,(int32_t)a->surface->height-100,s->text,sizeof(s->text),&len,&key)) { s->len=len; return 1; }
    return 0;
}
