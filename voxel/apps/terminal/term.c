#include "voxel/app.h"
#include "voxel/classic_ui.h"
#include "../common/virtual_keyboard.h"
#define TERM_TEXT 512u
struct term_state { char line[96]; char history[TERM_TEXT]; unsigned length; unsigned hist_len; char cwd[96]; };
static struct term_state*state(struct voxel_app_context*a){return(struct term_state*)a->state;}
static int streq(const char*a,const char*b){while(*b){if(*a++!=*b++) return 0;} return (*a==0||*a==' ');}
static void append(struct term_state*s,const char*p){unsigned i=0; while(p[i]&&s->hist_len+1<TERM_TEXT){s->history[s->hist_len++]=p[i++];} s->history[s->hist_len]=0;}
static void line_out(struct term_state*s,const char*p){append(s,p); append(s,"\n");}
static void prompt_refresh(struct term_state*s){(void)s;}
static const char*skip_ws(const char*p){while(*p==' ')p++; return p;}
static void cmd_ls(struct voxel_app_context*a,struct term_state*s,const char*arg){
    struct voxel_fs_entry entries[8]; int count=-1,i; char path[128]; const char*use=arg&&arg[0]?arg:s->cwd;
    unsigned n=0; while(use[n]&&n<127){path[n]=use[n];n++;} path[n]=0;
    if(a->host&&a->host->list_dir) count=a->host->list_dir(a->host->userdata,path,entries,8);
    if(count<0){line_out(s,"ls: cannot list path"); return;}
    if(count==0){line_out(s,"(empty)"); return;}
    for(i=0;i<count && i<8;i++){ char row[80]; unsigned j=0,k=0; const char*nm=entries[i].name;
        row[j++]=(entries[i].mode&VOXEL_FS_MODE_DIR)?'d':'-'; row[j++]=' ';
        while(nm[k] && j<78) row[j++]=nm[k++];
        row[j]=0;
        line_out(s,row);
    }
    if(count>8) line_out(s,"... (more entries)");
}
static void cmd_cat(struct voxel_app_context*a,struct term_state*s,const char*path){
    char buf[256]; uint32_t n=0; unsigned i;
    if(!path||!path[0]){line_out(s,"cat: missing path"); return;}
    if(!a->host||!a->host->read_file||a->host->read_file(a->host->userdata,path,buf,sizeof(buf)-1,&n)!=0){line_out(s,"cat: cannot read file"); return;}
    buf[n]=0; /* print line by line into history (truncate to fit) */
    for(i=0;i<n && s->hist_len+2<TERM_TEXT;i++){ if(buf[i]=='\r') continue; s->history[s->hist_len++]=buf[i]; }
    s->history[s->hist_len]=0; if(n>0 && buf[n-1]!='\n') line_out(s,"");
}
static void cmd_uptime(struct voxel_app_context*a,struct term_state*s){
    char buf[64]; uint32_t n=0; unsigned i=0;
    if(!a->host||!a->host->read_file||a->host->read_file(a->host->userdata,"/proc/uptime",buf,sizeof(buf)-1,&n)!=0){line_out(s,"uptime: unavailable"); return;}
    buf[n]=0; while(buf[i] && buf[i]!='\n' && buf[i]!=' ') i++; buf[i]=0;
    append(s,"uptime: "); line_out(s,buf[0]?buf:"?");
}
static void cmd_mem(struct voxel_app_context*a,struct term_state*s){
    char buf[160]; uint32_t n=0; unsigned i=0;
    if(!a->host||!a->host->read_file||a->host->read_file(a->host->userdata,"/proc/meminfo",buf,sizeof(buf)-1,&n)!=0){line_out(s,"mem: unavailable"); return;}
    buf[n]=0; /* print first line */
    while(buf[i] && buf[i]!='\n' && i<120) i++;
    buf[i]=0;
    line_out(s,buf);
}
void voxel_terminal_init(struct voxel_app_context*a){struct term_state*s=state(a); s->length=0;s->hist_len=0;s->line[0]=0;s->history[0]=0; s->cwd[0]='/'; s->cwd[1]=0;
    if(a->host&&a->host->getcwd) { char tmp[96]; if(a->host->getcwd(a->host->userdata,tmp,sizeof(tmp))==0 && tmp[0]){unsigned i=0; while(tmp[i]&&i<95){s->cwd[i]=tmp[i];i++;} s->cwd[i]=0;} }
    line_out(s,"NEWOS VOXEL console. Type 'help'."); }
static void execute(struct voxel_app_context*a){struct term_state*s=state(a); const char*cmd=skip_ws(s->line); const char*arg;
    char prompt[120]; unsigned i=0,j=0; prompt[i++]='>'; prompt[i++]=' '; while(cmd[j] && i<118) prompt[i++]=cmd[j++]; prompt[i]=0; line_out(s,prompt);
    if(!cmd[0]){s->length=0;s->line[0]=0; return;}
    /* split arg */
    arg=cmd; while(*arg && *arg!=' ') arg++; while(*arg==' ') arg++;
    if(streq(cmd,"help")){ line_out(s,"Commands: help cls ver uname pwd ls cat echo uptime mem"); line_out(s,"Run executable: /bin/name"); }
    else if(streq(cmd,"cls")||streq(cmd,"clear")){ s->history[0]=0; s->hist_len=0; }
    else if(streq(cmd,"ver")||streq(cmd,"version")){ char b[128]; uint32_t n=0; if(a->host&&a->host->read_file&&a->host->read_file(a->host->userdata,"/proc/version",b,sizeof(b)-1,&n)==0){ b[n]=0; line_out(s,b);} else line_out(s,"NEWOS x86_64"); }
    else if(streq(cmd,"uname")){ line_out(s,"NEWOS x86_64"); }
    else if(streq(cmd,"pwd")){ line_out(s,s->cwd); }
    else if(streq(cmd,"echo")){ line_out(s,arg); }
    else if(streq(cmd,"ls")){ cmd_ls(a,s,arg); }
    else if(streq(cmd,"cat")){ cmd_cat(a,s,arg); }
    else if(streq(cmd,"uptime")){ cmd_uptime(a,s); }
    else if(streq(cmd,"mem")){ cmd_mem(a,s); }
    else if(cmd[0]=='/'){
        if(a->host&&a->host->spawn&&a->host->spawn(a->host->userdata,cmd)==0) line_out(s,"Launched (output on NEWOS console).");
        else line_out(s,"launch failed");
    } else {
        line_out(s,"unknown command (try 'help')");
    }
    s->length=0; s->line[0]=0; prompt_refresh(s);
}
void voxel_terminal_draw(struct voxel_app_context*a){struct term_state*s=state(a);
    voxel_surface_clear(a->surface,0x00000000u);
    voxel_ui_window_frame(a->surface, (struct voxel_ui_rect){2,2,(int32_t)a->surface->width-4,(int32_t)a->surface->height-4}, "NEWOS Console", 1);
    voxel_ui_bevel(a->surface,(struct voxel_ui_rect){10,36,(int32_t)a->surface->width-20,(int32_t)a->surface->height-142},1);
    voxel_ui_text(a->surface,16,44,s->history,0x00C0FFC0u);
    voxel_ui_text(a->surface,16,(int32_t)a->surface->height-130,">",0x00FFFFFFu);
    voxel_ui_text(a->surface,28,(int32_t)a->surface->height-130,s->line,0x00FFFFFFu);
    voxel_ui_text(a->surface,16,(int32_t)a->surface->height-148,"help|ls|cat|pwd|uptime|mem|ver|clear|/bin/...",0x00808080u);
    voxel_vk_draw(a->surface,(int32_t)a->surface->height-108);
}
int voxel_terminal_key(struct voxel_app_context*a,uint32_t k){struct term_state*s=state(a);
    if(k==13||k==VOXEL_KEY_ENTER){execute(a);return 1;}
    if((k==8||k==VOXEL_KEY_BACKSPACE)&&s->length){s->line[--s->length]=0;return 1;}
    if(k>=32&&k<127&&s->length+1<sizeof(s->line)){s->line[s->length++]=(char)k;s->line[s->length]=0;return 1;}
    return 0;
}
int voxel_terminal_pointer(struct voxel_app_context*a,int32_t x,int32_t y){struct term_state*s=state(a);uint32_t key=0;unsigned len=s->length;
    if(y>=(int32_t)a->surface->height-108&&voxel_vk_pointer(a->surface,x,y,(int32_t)a->surface->height-108,s->line,sizeof(s->line),&len,&key)){s->length=len;if(key==13)execute(a);return 1;}
    return 0;
}
