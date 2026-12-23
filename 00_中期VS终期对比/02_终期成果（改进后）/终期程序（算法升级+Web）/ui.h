/* ==========================================================================
 * ui.h —— 终端界面工具层（真彩色 / 圆角框线 / 中文宽度对齐 / 进度条）
 *
 * 本文件只负责“怎么好看地显示”，不含任何业务逻辑与数据结构操作。
 * 全部颜色使用 24 位 ANSI 转义序列，需要 Windows 10+ 的控制台支持。
 * 相关开关在 ui_init() 里通过 SetConsoleMode 打开。
 * ========================================================================== */
#ifndef CAMPUS_UI_H
#define CAMPUS_UI_H

/* ---- 颜色：只设前景色，不重置，方便同一行内分段着色 ---- */
#define BG        "\033[48;2;9;18;32m"      /* 全局深蓝底色 */
#define C_TITLE   "\033[1;38;2;130;196;255m" /* 主标题：亮蓝加粗 */
#define C_ACC     "\033[38;2;88;170;255m"    /* 强调：蓝 */
#define C_TEXT    "\033[38;2;212;224;240m"   /* 正文：浅灰蓝 */
#define C_MUTED   "\033[38;2;112;132;158m"   /* 次要：灰 */
#define C_OK      "\033[38;2;92;214;142m"    /* 成功/正常：绿 */
#define C_WARN    "\033[38;2;255;202;84m"    /* 提醒：黄 */
#define C_ERR     "\033[38;2;255;110;100m"   /* 危险/超时：红 */
#define C_KEY     "\033[1;38;2;255;255;255m" /* 关键数据：白加粗 */
#define C_BORD    "\033[38;2;62;98;152m"     /* 框线：暗蓝 */
#define C_DIM     "\033[38;2;74;92;116m"     /* 很淡 */

#define BOLD      "\033[1m"

/* ---- 全局布局 ---- */
extern int UI_W;   /* 内容区宽度（不由外部直接改，ui_init 计算） */
extern int UI_ROWS;   /* 控制台行数 */

/* ---- 初始化 ---- */
void ui_init(void);     /* 启用 VT 与 UTF-8，读取窗口尺寸 */
void ui_clear(void);    /* 清屏并用底色铺满 */
void ui_repaint(void);  /* 只回光标到左上，不重画 */

/* ---- 显示宽度计算（中日韩字符按 2 列计） ---- */
int  ui_width(const char *s);
/* 按显示列截断并右补空格到 cols 列，写入 dst（用于表格单元格对齐） */
void ui_clip(char *dst, unsigned long sz, const char *src, int cols);
/* 把 s 右侧补空格到 cols 显示宽度后打印 */
void ui_pad_r(const char *s, int cols);
/* 把 s 左侧补空格到 cols 显示宽度后打印（右对齐） */
void ui_pad_l(const char *s, int cols);
/* 在 cols 宽度内居中打印 */
void ui_pad_c(const char *s, int cols);

/* ---- 行内分段着色：返回打印文本的显示宽度，便于累加 ---- */
int  ui_emit(const char *color, const char *text);

/* ---- 画框 ---- */
void ui_box_top(void);      /* ╭────╮ */
void ui_box_bottom(void);   /* ╰────╯ */
void ui_box_sep(void);      /* ├────┤ */
void ui_box_title(const char *title);  /* ├─ 标题 ────┤ */
void ui_rule(void);         /* ══════ 全宽双线 */
void ui_row_open(void);     /* │  左内边距 */
void ui_row_close(int used);/* 补空到框宽 + │ */

/* ---- 杂项 ---- */
void ui_eol(void);                       /* \033[K + 换行（保持底色） */
void ui_blank(void);                     /* 空行（保持底色） */
void ui_wait(const char *tip);           /* 暂停，按回车继续 */
int  ui_ask_int(const char *label, int lo, int hi, int dflt, int *out);
int  ui_ask_text(const char *label, char *buf, int size);
void ui_err(const char *msg);            /* 红色错误提示 */

/* ---- 框内输入行：画出 │ 标签 → ______ │ 并把光标放回输入位置 ----
 * 用于所有“在方框里填写信息”的场景，保证右边框不会断掉。 */
void ui_box_prompt(const char *label, int labelw);
int  ui_box_ask_int(const char *label, int lo, int hi, int dflt, int *out);
int  ui_box_ask_text(const char *label, char *buf, int size);
/* 框内普通文字行（自动加左右边框） */
void ui_box_text(const char *color, const char *text);
void ui_box_label(const char *text);     /* 生成数量等说明行 */

#endif /* CAMPUS_UI_H */
