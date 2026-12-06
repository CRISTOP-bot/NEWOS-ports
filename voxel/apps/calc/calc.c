#include "voxel/app.h"
#include "voxel/classic_ui.h"

struct calc_state {
    long value;
    long accum;
    char op;
    char entering;
    char display[24];
    char error;
};

static struct calc_state *st(struct voxel_app_context *a) { return (struct calc_state *)a->state; }

static void show_value(struct calc_state *s)
{
    long v = s->value;
    unsigned i = 0;
    char tmp[24];
    unsigned n = 0;
    if (v < 0) { s->display[i++] = '-'; v = -v; }
    if (v == 0) tmp[n++] = '0';
    while (v > 0 && n < sizeof(tmp)) { tmp[n++] = (char)('0' + (v % 10)); v /= 10; }
    while (n > 0 && i + 1 < sizeof(s->display)) s->display[i++] = tmp[--n];
    s->display[i] = 0;
}

void voxel_calc_init(struct voxel_app_context *a)
{
    struct calc_state *s = st(a);
    s->value = 0; s->accum = 0; s->op = 0; s->entering = 0; s->error = 0;
    s->display[0] = '0'; s->display[1] = 0;
}

static void apply(struct calc_state *s)
{
    if (s->op == '+') s->accum = s->accum + s->value;
    else if (s->op == '-') s->accum = s->accum - s->value;
    else if (s->op == '*') s->accum = s->accum * s->value;
    else if (s->op == '/') {
        if (s->value == 0) { s->error = 1; return; }
        s->accum = s->accum / s->value;
    } else s->accum = s->value;
    s->value = s->accum;
}

static void press_digit(struct calc_state *s, int d)
{
    if (s->error) return;
    if (!s->entering) { s->value = 0; s->entering = 1; }
    if (s->value > 214748364) return;
    s->value = s->value * 10 + d;
    show_value(s);
}

static void press_op(struct calc_state *s, char op)
{
    if (s->error) return;
    if (s->entering && s->op) { apply(s); if (s->error) return; show_value(s); }
    else if (s->entering) { s->accum = s->value; }
    s->op = op;
    s->entering = 0;
}

static void press_eq(struct calc_state *s)
{
    if (s->error) return;
    if (s->op) { apply(s); s->op = 0; s->entering = 0; if (!s->error) show_value(s); }
}

static void press_clear(struct calc_state *s)
{
    s->value = 0; s->accum = 0; s->op = 0; s->entering = 0; s->error = 0;
    s->display[0] = '0'; s->display[1] = 0;
}

void voxel_calc_draw(struct voxel_app_context *a)
{
    struct calc_state *s = st(a);
    static const char *rows[4][4] = {
        {"7","8","9","/"},
        {"4","5","6","*"},
        {"1","2","3","-"},
        {"C","0","=","+"}
    };
    int r,c;
    char opbuf[2] = {0,0};
    voxel_surface_clear(a->surface, VOXEL_UI_FACE);
    voxel_ui_window_frame(a->surface, (struct voxel_ui_rect){2,2,(int32_t)a->surface->width-4,(int32_t)a->surface->height-4}, "Calculator", 1);
    voxel_ui_bevel(a->surface, (struct voxel_ui_rect){12,34,(int32_t)a->surface->width-24,30}, 1);
    opbuf[0] = s->op ? s->op : ' ';
    voxel_ui_text(a->surface, 16, 42, opbuf, VOXEL_UI_TEXT);
    voxel_ui_text(a->surface, 32, 42, s->error ? "ERROR" : s->display, VOXEL_UI_TEXT);
    for (r = 0; r < 4; r++) {
        for (c = 0; c < 4; c++) {
            struct voxel_ui_rect b = { 12 + c*52, 72 + r*34, 46, 28 };
            voxel_ui_button(a->surface, b, rows[r][c], 0);
        }
    }
    voxel_ui_text(a->surface, 12, (int32_t)a->surface->height-28, "C limpia  Enter =  teclado OK", VOXEL_UI_TEXT);
}

int voxel_calc_pointer(struct voxel_app_context *a, int32_t x, int32_t y)
{
    struct calc_state *s = st(a);
    static const char map[4][4] = {
        {'7','8','9','/'},
        {'4','5','6','*'},
        {'1','2','3','-'},
        {'C','0','=','+'}
    };
    int r,c;
    for (r = 0; r < 4; r++) {
        for (c = 0; c < 4; c++) {
            int bx = 12 + c*52;
            int by = 72 + r*34;
            if (x >= bx && x < bx+46 && y >= by && y < by+28) {
                char k = map[r][c];
                if (k >= '0' && k <= '9') press_digit(s, k - '0');
                else if (k == 'C') press_clear(s);
                else if (k == '=') press_eq(s);
                else press_op(s, k);
                return 1;
            }
        }
    }
    return 0;
}

int voxel_calc_key(struct voxel_app_context *a, uint32_t k)
{
    struct calc_state *s = st(a);
    if (k >= '0' && k <= '9') { press_digit(s, (int)(k - '0')); return 1; }
    if (k == '+' || k == '-' || k == '*' || k == '/') { press_op(s, (char)k); return 1; }
    if (k == '=' || k == VOXEL_KEY_ENTER || k == 13) { press_eq(s); return 1; }
    if (k == 'c' || k == 'C' || k == 27) { press_clear(s); return 1; }
    if (k == VOXEL_KEY_BACKSPACE) { press_clear(s); return 1; }
    return 0;
}
