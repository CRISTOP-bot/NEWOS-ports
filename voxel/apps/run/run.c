#include "voxel/app.h"
#include "voxel/classic_ui.h"
#include "../common/virtual_keyboard.h"

struct run_state { char path[VOXEL_APP_PATH_MAX]; char msg[48]; };
static struct run_state *state(struct voxel_app_context *a) { return (struct run_state *)a->state; }
static int streq(const char*a,const char*b){while(*b){if(*a++!=*b++) return 0;} return (*a==0||*a==' ');}
static int is_windowed(const char*cmd)
{
    return streq(cmd,"/bin/doom") || streq(cmd,"/bin/glxgears") || streq(cmd,"/bin/voxel") ||
           streq(cmd,"/bin/img") || streq(cmd,"/bin/vid");
}
static void setmsg(struct run_state*s,const char*m){unsigned i=0; while(m[i]&&i<sizeof(s->msg)-1){s->msg[i]=m[i];i++;} s->msg[i]=0;}
static void setpath(struct run_state*s,const char*m){unsigned i=0; while(m[i]&&i<VOXEL_APP_PATH_MAX-1){s->path[i]=m[i];i++;} s->path[i]=0;}
int voxel_run_launch(struct voxel_app_context *a);
void voxel_run_init(struct voxel_app_context *a) { state(a)->path[0] = 0; setmsg(state(a),"Solo apps con ventana."); }
void voxel_run_draw(struct voxel_app_context *a)
{
    struct run_state *s = state(a);
    static const char *labels[5] = { "DOOM", "GLXGEARS", "IMG", "VID", "VOXEL" };
    int i;
    voxel_surface_clear(a->surface, VOXEL_UI_FACE);
    voxel_ui_window_frame(a->surface, (struct voxel_ui_rect){2,2,(int32_t)a->surface->width-4,(int32_t)a->surface->height-4}, "Run (windowed)", 1);
    voxel_ui_text(a->surface, 14, 34, "APPS CON VENTANA (permitidas):", VOXEL_UI_TEXT);
    for (i = 0; i < 5; i++) {
        voxel_ui_button(a->surface, (struct voxel_ui_rect){14 + i*58, 48, 54, 22}, labels[i], 0);
    }
    voxel_ui_text(a->surface, 14, 78, "RUTA:", VOXEL_UI_TEXT);
    voxel_ui_bevel(a->surface, (struct voxel_ui_rect){54,72,(int32_t)a->surface->width-68,22}, 1);
    voxel_ui_text(a->surface, 60, 78, s->path[0]?s->path:"(elige un boton o escribe)", s->path[0]?VOXEL_UI_TEXT:0x00808080u);
    voxel_ui_text(a->surface, 14, 100, s->msg, VOXEL_UI_TEXT);
    voxel_ui_text(a->surface, 14, 116, "No se ejecutan comandos de terminal.", 0x00808080u);
    voxel_vk_draw(a->surface, (int32_t)a->surface->height-100);
}
int voxel_run_key(struct voxel_app_context *a, uint32_t k)
{
    struct run_state *s=state(a); unsigned n=0;
    if(k==VOXEL_KEY_ENTER)return voxel_run_launch(a);
    while(s->path[n]&&n<VOXEL_APP_PATH_MAX-1)++n;
    if(k==VOXEL_KEY_BACKSPACE){if(n)s->path[n-1]=0;return 1;}
    if(k>=32&&k<127&&n<VOXEL_APP_PATH_MAX-1){s->path[n]=(char)k;s->path[n+1]=0;return 1;}
    return 0;
}
int voxel_run_launch(struct voxel_app_context *a)
{
    struct run_state *s=state(a);
    if(!s->path[0]){ setmsg(s,"Ruta vacia."); return -1; }
    if(!is_windowed(s->path)){ setmsg(s,"No permitido: solo apps con ventana."); return -1; }
    if(!a->host||!a->host->spawn) return -1;
    if(a->host->spawn(a->host->userdata,s->path)==0){ setmsg(s,"Lanzado."); return 0; }
    setmsg(s,"No se pudo lanzar.");
    return -1;
}
int voxel_run_pointer(struct voxel_app_context *a,int32_t x,int32_t y)
{
    struct run_state*s=state(a);uint32_t key=0;unsigned len=0;
    static const char *paths[5] = { "/bin/doom","/bin/glxgears","/bin/img","/bin/vid","/bin/voxel" };
    int i;
    for (i = 0; i < 5; i++) {
        int bx = 14 + i*58;
        if (x >= bx && x < bx+54 && y >= 48 && y < 70) { setpath(s, paths[i]); return voxel_run_launch(a); }
    }
    while(len<VOXEL_APP_PATH_MAX-1&&s->path[len])++len;
    if(y>=(int32_t)a->surface->height-100 && voxel_vk_pointer(a->surface,x,y,(int32_t)a->surface->height-100,s->path,sizeof(s->path),&len,&key)) {
        if(key==13u||key==VOXEL_KEY_ENTER)return voxel_run_launch(a);
        return 1;
    }
    return 0;
}
