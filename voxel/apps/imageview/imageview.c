#include "voxel/app.h"
#include "voxel/classic_ui.h"

struct image_state {
    uint32_t pixels[64*48];
    uint32_t width, height, ready;
    char path[96];
    char status[32];
};

static struct image_state *st(struct voxel_app_context *a){ return (struct image_state*)a->state; }
static void setst(struct image_state *s,const char*m){ unsigned i=0; while(m[i]&&i<sizeof(s->status)-1){s->status[i]=m[i];i++;} s->status[i]=0; }
static void setpath(struct image_state *s,const char*m){ unsigned i=0; while(m && m[i]&&i<sizeof(s->path)-1){s->path[i]=m[i];i++;} s->path[i]=0; }
static void u32_to_str(char *out, unsigned cap, uint32_t v)
{
    char tmp[16]; unsigned n=0,i=0;
    if(!cap) return;
    if(v==0) tmp[n++]='0';
    while(v && n<sizeof(tmp)){ tmp[n++]=(char)('0'+(v%10)); v/=10; }
    while(n>0 && i+1<cap) out[i++]=tmp[--n];
    out[i]=0;
}

void voxel_imageview_init(struct voxel_app_context*a)
{
    struct image_state*s=st(a);
    s->width=s->height=s->ready=0; s->path[0]=0; setst(s,"SIN IMAGEN");
}

int voxel_imageview_load(struct voxel_app_context*a,const void*bytes,uint32_t length)
{
    struct image_state*s=st(a);
    if(voxel_bmp_decode(bytes,length,s->pixels,64u*48u,&s->width,&s->height)) { setst(s,"BMP NO SOPORTADO"); return -1; }
    s->ready=1; setst(s,"OK");
    return 0;
}

int voxel_imageview_open(struct voxel_app_context*a,const char*path)
{
    uint8_t bytes[64u*48u*4u+4096u];
    uint32_t n=0;
    struct image_state*s=st(a);
    if(!a->host||!a->host->read_file||!path){ setst(s,"ERROR OPEN"); return -1; }
    setpath(s,path);
    if(a->host->read_file(a->host->userdata,path,bytes,sizeof(bytes),&n)){ setst(s,"ERROR READ"); return -1; }
    return voxel_imageview_load(a,bytes,n);
}

int voxel_imageview_pointer(struct voxel_app_context*a,int32_t x,int32_t y)
{
    (void)a;(void)x;(void)y;return 0;
}

void voxel_imageview_draw(struct voxel_app_context*a)
{
    struct image_state*s=st(a);
    uint32_t y,x;
    char dims[32]; char wbuf[8], hbuf[8];
    voxel_surface_clear(a->surface,VOXEL_UI_FACE);
    voxel_ui_window_frame(a->surface, (struct voxel_ui_rect){2,2,(int32_t)a->surface->width-4,(int32_t)a->surface->height-4}, "Image Viewer", 1);
    voxel_ui_text(a->surface, 14, 34, s->path[0]?s->path:"(abre un .bmp desde Explorer)", VOXEL_UI_TEXT);
    if(!s->ready){
        voxel_ui_text(a->surface,14,56,s->status,VOXEL_UI_TEXT);
        voxel_ui_text(a->surface,14,76,"Formato: BMP 24/32-bit (max 64x48)",VOXEL_UI_TEXT);
        return;
    }
    u32_to_str(wbuf,sizeof(wbuf),s->width);
    u32_to_str(hbuf,sizeof(hbuf),s->height);
    /* dims: WxH */
    {
        unsigned i=0,j=0; while(wbuf[j]&&i<sizeof(dims)-1) dims[i++]=wbuf[j++]; if(i<sizeof(dims)-1) dims[i++]='x'; j=0; while(hbuf[j]&&i<sizeof(dims)-1) dims[i++]=hbuf[j++]; dims[i]=0;
    }
    voxel_ui_text(a->surface,14,52,dims,VOXEL_UI_TEXT);
    for(y=0;y<s->height;y++)
        for(x=0;x<s->width;x++)
            voxel_surface_put_pixel(a->surface,14+(int32_t)x,70+(int32_t)y,s->pixels[y*s->width+x]);
}
