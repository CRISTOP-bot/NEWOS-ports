#include "voxel/app.h"
#include "voxel/classic_ui.h"
#include "../common/virtual_keyboard.h"
#define TERM_TEXT 384u
struct term_state { char line[96]; char history[TERM_TEXT]; unsigned length; unsigned hist_len; };
static struct term_state*state(struct voxel_app_context*a){return(struct term_state*)a->state;}
static int streq(const char*a,const char*b){while(*b){if(*a++!=*b++) return 0;} return (*a==0||*a==' ');}
static void append(struct term_state*s,const char*p){unsigned i=0; while(p[i]&&s->hist_len+1<TERM_TEXT){s->history[s->hist_len++]=p[i++];} s->history[s->hist_len]=0;}
static void line_out(struct term_state*s,const char*p){append(s,p); append(s,"\n");}
static const char*skip_ws(const char*p){while(*p==' ')p++; return p;}
static int is_windowed(const char*cmd)
{
    /* Solo apps que abren ventana propia. */
    return streq(cmd,"/bin/doom") || streq(cmd,"/bin/glxgears") || streq(cmd,"/bin/voxel") ||
           streq(cmd,"/bin/img") || streq(cmd,"/bin/vid");
}
void voxel_terminal_init(struct voxel_app_context*a){struct term_state*s=state(a); s->length=0;s->hist_len=0;s->line[0]=0;s->history[0]=0;
    line_out(s,"Lanzador de apps con ventana.");
    line_out(s,"Permitidas: /bin/doom /bin/glxgears");
    line_out(s,"            /bin/img /bin/vid /bin/voxel"); }
static void execute(struct voxel_app_context*a){struct term_state*s=state(a); const char*cmd=skip_ws(s->line);
    char prompt[120]; unsigned i=0,j=0; prompt[i++]='>'; prompt[i++]=' '; while(cmd[j] && i<118) prompt[i++]=cmd[j++]; prompt[i]=0; line_out(s,prompt);
    if(!cmd[0]){s->length=0;s->line[0]=0; return;}
    if(is_windowed(cmd)){
        if(a->host&&a->host->spawn&&a->host->spawn(a->host->userdata,cmd)==0) line_out(s,"Lanzado.");
        else line_out(s,"No se pudo lanzar.");
    } else {
        line_out(s,"Solo se pueden ejecutar apps con ventana.");
    }
    s->length=0; s->line[0]=0;
}
void voxel_terminal_draw(struct voxel_app_context*a){struct term_state*s=state(a);
    voxel_surface_clear(a->surface,0x00000000u);
    voxel_ui_window_frame(a->surface, (struct voxel_ui_rect){2,2,(int32_t)a->surface->width-4,(int32_t)a->surface->height-4}, "Lanzar app", 1);
    voxel_ui_bevel(a->surface,(struct voxel_ui_rect){10,36,(int32_t)a->surface->width-20,(int32_t)a->surface->height-142},1);
    voxel_ui_text(a->surface,16,44,s->history,0x00C0FFC0u);
    voxel_ui_text(a->surface,16,(int32_t)a->surface->height-130,">",0x00FFFFFFu);
    voxel_ui_text(a->surface,28,(int32_t)a->surface->height-130,s->line,0x00FFFFFFu);
    voxel_ui_text(a->surface,16,(int32_t)a->surface->height-148,"Solo apps con ventana (no comandos).",0x00808080u);
    voxel_ui_text(a->surface,16,(int32_t)a->surface->height-136,"Tip: usa Run para botones rapidos.",0x00808080u);
    voxel_vk_draw(a->surface,(int32_t)a->surface->height-108);
}
int voxel_terminal_key(struct voxel_app_context*a,uint32_t k){struct term_state*s=state(a);
    if(k==13||k==VOXEL_KEY_ENTER){execute(a);return 1;}
    if((k==8||k==VOXEL_KEY_BACKSPACE)&&s->length){s->line[--s->length]=0;return 1;}
    if(k>=32&&k<127&&s->length+1<sizeof(s->line)){s->line[s->length++]=(char)k;s->line[s->length]=0;return 1;}
    return 0;
}
int voxel_terminal_pointer(struct voxel_app_context*a,int32_t x,int32_t y){struct term_state*s=state(a);uint32_t key=0;unsigned len=s->length;
    if(y>=(int32_t)a->surface->height-108&&voxel_vk_pointer(a->surface,x,y,(int32_t)a->surface->height-108,s->line,sizeof(s->line),&len,&key)){s->length=len;if(key==13u||key==VOXEL_KEY_ENTER)execute(a);return 1;}
    return 0;
}
