#include "voxel/app.h"
#include "voxel/classic_ui.h"

struct ttt_state { char board[9]; char turn; char winner; };
static struct ttt_state *st(struct voxel_app_context *a){ return (struct ttt_state*)a->state; }

static void reset(struct ttt_state *s){ int i; for(i=0;i<9;i++) s->board[i]=0; s->turn='X'; s->winner=0; }

static char check(struct ttt_state *s)
{
    static const int lines[8][3] = {{0,1,2},{3,4,5},{6,7,8},{0,3,6},{1,4,7},{2,5,8},{0,4,8},{2,4,6}};
    int i;
    for(i=0;i<8;i++){ char a=s->board[lines[i][0]],b=s->board[lines[i][1]],c=s->board[lines[i][2]]; if(a && a==b && b==c) return a; }
    for(i=0;i<9;i++) if(!s->board[i]) return 0;
    return 'D';
}

void voxel_ttt_init(struct voxel_app_context *a){ reset(st(a)); }

void voxel_ttt_draw(struct voxel_app_context *a)
{
    struct ttt_state *s = st(a);
    int r,c;
    voxel_surface_clear(a->surface, VOXEL_UI_FACE);
    voxel_ui_window_frame(a->surface, (struct voxel_ui_rect){2,2,(int32_t)a->surface->width-4,(int32_t)a->surface->height-4}, "Tic-Tac-Toe", 1);
    for(r=0;r<3;r++){
        for(c=0;c<3;c++){
            struct voxel_ui_rect b = { 30 + c*70, 44 + r*56, 64, 50 };
            char label[2] = { s->board[r*3+c] ? s->board[r*3+c] : ' ', 0 };
            voxel_ui_button(a->surface, b, label, 0);
        }
    }
    if (s->winner == 'D') voxel_ui_text(a->surface, 30, 220, "EMPATE. Pulsa RESET.", VOXEL_UI_TEXT);
    else if (s->winner) { char msg[24] = "GANA X. Pulsa RESET."; msg[5]=s->winner; voxel_ui_text(a->surface, 30, 220, msg, VOXEL_UI_TEXT); }
    else { char msg[24] = "Turno: X"; msg[7]=s->turn; voxel_ui_text(a->surface, 30, 220, msg, VOXEL_UI_TEXT); }
    voxel_ui_text(a->surface, 30, 236, "Juego de ventana VOXEL", 0x00808080u);
    voxel_ui_button(a->surface, (struct voxel_ui_rect){(int32_t)a->surface->width-90,(int32_t)a->surface->height-40,76,24}, "RESET", 0);
}

int voxel_ttt_pointer(struct voxel_app_context *a, int32_t x, int32_t y)
{
    struct ttt_state *s = st(a);
    int r,c;
    if (x >= (int32_t)a->surface->width-90 && x < (int32_t)a->surface->width-14 && y >= (int32_t)a->surface->height-40 && y < (int32_t)a->surface->height-16) { reset(s); return 1; }
    if (s->winner) return 0;
    for(r=0;r<3;r++) for(c=0;c<3;c++){
        int bx=30+c*70, by=44+r*56;
        if (x>=bx && x<bx+64 && y>=by && y<by+50) {
            int idx=r*3+c;
            if (s->board[idx]) return 1;
            s->board[idx]=s->turn;
            s->winner = check(s);
            if (!s->winner) s->turn = (s->turn=='X') ? 'O' : 'X';
            return 1;
        }
    }
    return 0;
}
