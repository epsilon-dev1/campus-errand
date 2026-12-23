/* ==========================================================================
 * ui.c —— 终端界面工具层实现
 * ========================================================================== */
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#endif

int UI_W = 100;   /* 内容宽度 */
int UI_ROWS = 34;    /* 控制台行数 */

/* ---------------------------------------------------------------- 基础工具 */

static void rep(const char *s, int n) {
    int i;
    for (i = 0; i < n; i++) fputs(s, stdout);
}

/* 取 UTF-8 字符字节数 */
static int u8_bytes(unsigned char c) {
    if (c < 0x80) return 1;
    if ((c & 0xE0) == 0xC0) return 2;
    if ((c & 0xF0) == 0xE0) return 3;
    if ((c & 0xF8) == 0xF0) return 4;
    return 1;
}

/* 解码出一个码点，并前移 *pp */
static unsigned int u8_next(const char **pp) {
    const unsigned char *p = (const unsigned char *)*pp;
    int n = u8_bytes(*p);
    unsigned int cp = 0;
    int i;
    if (n == 1) { cp = *p; }
    else if (n == 2) { cp = ((p[0] & 0x1F) << 6) | (p[1] & 0x3F); }
    else if (n == 3) { cp = ((p[0] & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F); }
    else { cp = ((p[0] & 0x07) << 18) | ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F); }
    *pp += n;
    return cp;
}

/* 该码点在终端里是否占 2 列 */
static int cp_wide(unsigned int cp) {
    if (cp >= 0x1100 && cp <= 0x115F) return 1;   /* 韩文字母 */
    if (cp >= 0x2E80 && cp <= 0x303E) return 1;   /* 部首、标点 */
    if (cp >= 0x3041 && cp <= 0x33FF) return 1;   /* 假名、注音、CJK 符号 */
    if (cp >= 0x3400 && cp <= 0x4DBF) return 1;   /* CJK 扩展 A */
    if (cp >= 0x4E00 && cp <= 0x9FFF) return 1;   /* CJK 基本区 */
    if (cp >= 0xA000 && cp <= 0xA4CF) return 1;   /* 彝文 */
    if (cp >= 0xAC00 && cp <= 0xD7A3) return 1;   /* 谚文音节 */
    if (cp >= 0xF900 && cp <= 0xFAFF) return 1;   /* CJK 兼容 */
    if (cp >= 0xFE30 && cp <= 0xFE6F) return 1;   /* CJK 兼容形式 */
    if (cp >= 0xFF00 && cp <= 0xFF60) return 1;   /* 全角形式 */
    if (cp >= 0xFFE0 && cp <= 0xFFE6) return 1;   /* 全角符号 */
    if (cp >= 0x20000 && cp <= 0x3FFFD) return 1; /* CJK 扩展 B 及以上 */
    return 0;
}

int ui_width(const char *s) {
    int w = 0;
    while (*s) w += 1 + cp_wide(u8_next(&s));
    return w;
}

void ui_clip(char *dst, unsigned long sz, const char *src, int cols) {
    unsigned long k = 0;
    int w = 0;
    while (*src && k + 8 < sz) {
        const char *p = src;
        int cw;
        int n;
        unsigned int cp = u8_next(&p);
        (void)cp;
        cw = 1 + cp_wide(cp);
        if (w + cw > cols) break;
        n = (int)(p - src);
        memcpy(dst + k, src, (size_t)n);
        k += (unsigned long)n;
        src = p;
        w += cw;
    }
    dst[k] = '\0';
    while (w < cols && k + 2 < sz) { dst[k++] = ' '; w++; }
    dst[k] = '\0';
}

void ui_pad_r(const char *s, int cols) {
    int w = ui_width(s);
    fputs(s, stdout);
    if (w < cols) rep(" ", cols - w);
}

void ui_pad_l(const char *s, int cols) {
    int w = ui_width(s);
    if (w < cols) rep(" ", cols - w);
    fputs(s, stdout);
}

void ui_pad_c(const char *s, int cols) {
    int w = ui_width(s);
    int left = (w < cols) ? (cols - w) / 2 : 0;
    if (left > 0) rep(" ", left);
    fputs(s, stdout);
}

int ui_emit(const char *color, const char *text) {
    printf("%s%s" C_TEXT, color, text);
    return ui_width(text);
}

/* ---------------------------------------------------------------- 初始化 */

void ui_init(void) {
    const char *envw;
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &mode)) {
        SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
    SetConsoleOutputCP(65001);   /* UTF-8 输出 */
    SetConsoleCP(65001);         /* UTF-8 输入（中文姓名） */

    {
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        if (GetConsoleScreenBufferInfo(h, &csbi)) {
            int w = csbi.srWindow.Right - csbi.srWindow.Left + 1;
            int rows = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
            if (rows > 4) UI_ROWS = rows;
            if (w > 4) UI_W = w - 4;
        }
    }
#endif
    envw = getenv("CAMPUS_UI_WIDTH");
    if (envw != NULL) {
        int v = atoi(envw);
        if (v >= 60 && v <= 160) UI_W = v;
    }
    if (UI_W < 72) UI_W = 72;     /* 最低可用宽度 */
    if (UI_W > 104) UI_W = 104;   /* 上限，避免一行过长 */
    setvbuf(stdout, NULL, _IOFBF, 1 << 16);
    printf(BG);                   /* 底色只设一次 */
}

void ui_clear(void) {
    int i;
    printf("\033[2J\033[H" BG);
    for (i = 0; i < UI_ROWS - 1; i++) printf("\033[K\n");
    printf("\033[H");
}

void ui_repaint(void) { printf("\033[H"); }

void ui_eol(void)  { printf("\033[K\n"); }
void ui_blank(void){ printf("\033[K\n"); }

/* ---------------------------------------------------------------- 画框 */

static void indent_center(void) {
    /* 预留：如需整体居中，可在这里加左侧留白。当前左对齐更易读。 */
}

void ui_box_top(void)    { printf(C_BORD "╭"); rep("─", UI_W - 2); printf("╮"); ui_eol(); }
void ui_box_bottom(void) { printf(C_BORD "╰"); rep("─", UI_W - 2); printf("╯"); ui_eol(); }
void ui_box_sep(void)    { printf(C_BORD "├"); rep("─", UI_W - 2); printf("┤"); ui_eol(); }

void ui_box_title(const char *title) {
    int used;
    int tw = ui_width(title);
    printf(C_BORD "├── " C_ACC BOLD);
    fputs(title, stdout);
    printf(C_BORD " ");
    used = 4 + tw + 1;
    if (used < UI_W - 1) rep("─", UI_W - 1 - used);
    printf("┤");
    ui_eol();
}

void ui_rule(void) {
    printf(C_BORD);
    rep("═", UI_W);
    ui_eol();
}

void ui_row_open(void) {
    indent_center();
    printf(C_BORD "│" C_TEXT " ");
}

void ui_row_close(int used) {
    int pad = UI_W - 2 - 1 - used;
    if (pad > 0) rep(" ", pad);
    printf(C_BORD "│");
    ui_eol();
}

/* ---------------------------------------------------------------- 输入 */

static int  prompt_row = -1;   /* 输入行所在行号，用于读完后判断是否需要补换行 */
static void ui_after_input(void);
static void mark_prompt_row(void);

void ui_wait(const char *tip) {
    char buf[64];
    printf(C_MUTED "\n  " C_DIM "%s" C_MUTED "  → " C_TEXT, tip);
    printf("\033[K");
    fflush(stdout);
    mark_prompt_row();
    if (fgets(buf, sizeof(buf), stdin) == NULL) { ui_after_input(); return; }
    ui_after_input();
}

static int read_line(char *buf, int size) {
    if (fgets(buf, size, stdin) == NULL) { buf[0] = '\0'; ui_after_input(); return 0; }
    {
        size_t n = strlen(buf);
        while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = '\0';
    }
    ui_after_input();
    return 1;
}

/* 交互输入时，用户按下的回车会被终端回显为一个换行；但从管道读输入时没有回显，
 * 光标会停在原来的行上，把后面的内容覆盖掉。这里检测并补一个换行。 */
static int stdin_is_console(void) {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    return (h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &mode)) ? 1 : 0;
#else
    return 1;
#endif
}

static void ui_after_input(void) {
    if (!stdin_is_console()) fputc('\n', stdout);
    prompt_row = -1;
}

/* 在当前光标行号做记录 */
static void mark_prompt_row(void) {
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (GetConsoleScreenBufferInfo(h, &csbi)) prompt_row = csbi.dwCursorPosition.Y;
    else prompt_row = -1;
#else
    prompt_row = -1;
#endif
}

/* ---- 框内输入行 ---- */
void ui_box_prompt(const char *label, int labelw) {
    int col = 1;
    printf(C_BORD "│" C_TEXT " ");
    col += 1;
    rep(" ", 2);
    col += 2;
    ui_pad_r(label, labelw);
    col += labelw;
    printf(C_ACC "→ " C_KEY);
    col += 2;
    {
        int fill = UI_W - col - 1;
        if (fill < 0) fill = 0;
        rep(" ", fill);
        printf(C_BORD "│");
    }
    printf("\033[%dG", col + 1);   /* 光标回到输入起点（1-based 列号） */
    fflush(stdout);
    mark_prompt_row();
}

static void box_err(const char *msg) {
    printf(C_ERR "  × " C_TEXT "%s" C_MUTED, msg);
    {
        int used = 4 + ui_width(msg);
        int pad = UI_W - 2 - 1 - used;
        if (pad > 0) rep(" ", pad);
    }
    printf(C_BORD "│");
    ui_eol();
}

void ui_box_text(const char *color, const char *text) {
    ui_row_open();
    {
        int used = ui_emit(color, text);
        ui_row_close(used);
    }
}

void ui_box_label(const char *text) {
    ui_row_open();
    {
        int used = ui_emit(C_MUTED, "  ");
        used += ui_emit(C_TEXT, text);
        ui_row_close(used);
    }
}

int ui_box_ask_int(const char *label, int lo, int hi, int dflt, int *out) {
    char buf[64];
    while (1) {
        int v;
        char *end;
        ui_box_prompt(label, 14);
        if (!read_line(buf, sizeof(buf))) return 0;
        if (buf[0] == '\0') { *out = dflt; return 1; }
        v = (int)strtol(buf, &end, 10);
        if (*end == '\0' && v >= lo && v <= hi) { *out = v; return 1; }
        {
            char m[128];
            snprintf(m, sizeof(m), "请输入 %d ~ %d 之间的整数（回车取默认值 %d）", lo, hi, dflt);
            box_err(m);
        }
    }
}

int ui_box_ask_text(const char *label, char *buf, int size) {
    ui_box_prompt(label, 14);
    if (!read_line(buf, size)) return 0;
    if (buf[0] == '\0') strcpy(buf, "匿名同学");
    return 1;
}

void ui_err(const char *msg) {
    printf(C_ERR "  × " C_TEXT "%s" C_MUTED, msg);
    ui_eol();
}

int ui_ask_int(const char *label, int lo, int hi, int dflt, int *out) {
    char buf[64];
    while (1) {
        int v;
        char *end;
        printf(C_TEXT "  ");
        ui_pad_r(label, 14);
        printf(C_ACC "→ " C_KEY);
        printf("\033[K");
        fflush(stdout);
        mark_prompt_row();
        if (!read_line(buf, sizeof(buf))) return 0;      /* EOF */
        if (buf[0] == '\0') { *out = dflt; return 1; }   /* 回车取默认 */
        v = (int)strtol(buf, &end, 10);
        if (*end == '\0' && v >= lo && v <= hi) { *out = v; return 1; }
        if (dflt >= lo && dflt <= hi)
            printf(C_ERR "  × 请输入 %d ~ %d 之间的整数（直接回车取默认值 %d）" C_MUTED, lo, hi, dflt);
        else
            printf(C_ERR "  × 请输入 %d ~ %d 之间的整数" C_MUTED, lo, hi);
        ui_eol();
    }
}

int ui_ask_text(const char *label, char *buf, int size) {
    printf(C_TEXT "  ");
    ui_pad_r(label, 14);
    printf(C_ACC "→ " C_KEY);
    printf("\033[K");
    fflush(stdout);
    mark_prompt_row();
    if (!read_line(buf, size)) return 0;
    if (buf[0] == '\0') strcpy(buf, "匿名同学");
    return 1;
}
