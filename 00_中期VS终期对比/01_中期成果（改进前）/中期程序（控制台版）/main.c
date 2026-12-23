/* ==========================================================================
 * 校园跑腿任务调度系统 —— 主程序
 *
 * 数据结构与算法（本课程设计的核心）：
 *   图（邻接矩阵）  存储校园 12 个地点与 19 条道路        graph.c
 *   Dijkstra        单源最短路，prev[] 回溯推荐路线        graph.c
 *   最大堆          任务优先级队列，堆顶即最该送的单        task.c
 *   顺序表（数组）  记录已完成任务与收入统计               main.c
 *
 * 本文件负责界面编排：所有配色 / 框线 / 对齐由 ui.c 提供。
 * ========================================================================== */
#include "graph.h"
#include "task.h"
#include "ui.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ------------------------------------------------------------------ 全局数据 */
static Graph    g;
static TaskHeap heap;
static int      next_task_id = 1;

static Task done_tasks[MAX_TASKS];   /* 顺序表：已完成任务 */
static int  done_count = 0;
static int  total_income = 0;

/* -------------------------------------------------------------- 排版小工具 */
static int row_used = 0;             /* 当前框内行已占用的显示宽度 */

#define OPEN()   do { ui_row_open(); row_used = 0; } while (0)
#define CLOSE()  do { ui_row_close(row_used); } while (0)

static void spaces(int n) { int i; for (i = 0; i < n; i++) fputc(' ', stdout); }

/* 补 n 个空格并计入行宽 */
static void PAD(int n) { if (n > 0) { spaces(n); row_used += n; } }

/* 以指定颜色输出文本，并累加显示宽度 */
static void E(const char *color, const char *text) { row_used += ui_emit(color, text); }

/* 格式化输出（自动处理中文宽度） */
static void F(const char *color, const char *fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    row_used += ui_emit(color, buf);
}

/* 把 src 右侧补空格到 cols 个显示列，结果写入 dst */
static void fitc(char *dst, size_t sz, const char *src, int cols) {
    size_t n = strlen(src);
    if (n >= sz) n = sz - 1;
    memcpy(dst, src, n);
    dst[n] = '\0';
    while (ui_width(dst) < cols && strlen(dst) + 4 < sz) strcat(dst, " ");
}

/* 居中打印一整行（带底色） */
static void CL(const char *color, const char *text) {
    int w = ui_width(text);
    int pad = (UI_W - w) / 2;
    if (pad < 0) pad = 0;
    spaces(pad);
    printf("%s%s" C_TEXT, color, text);
    ui_eol();
}

/* 框内空行 */
static void BOXBLANK(void) { OPEN(); PAD(UI_W - 3); CLOSE(); }

/* 进度条：value/maxv 映射到 width 格 */
static void BAR(int value, int maxv, int width, const char *color) {
    int n = (maxv > 0) ? (int)((long)value * width / maxv) : 0;
    int i;
    if (n > width) n = width;
    if (n < 1 && value > 0) n = 1;
    printf("%s", color);
    for (i = 0; i < n; i++) fputs("█", stdout);
    printf(C_DIM);
    for (i = n; i < width; i++) fputs("░", stdout);
    printf(C_TEXT);
    row_used += width;
}

/* 权重大小 -> 颜色（用于邻接矩阵热力图） */
static const char *weight_color(int w) {
    if (w <= 5) return C_OK;
    if (w <= 9) return C_ACC;
    return C_WARN;
}

/* -------------------------------------------------------------- 校园地图 */
static void BuildCampusMap(void) {
    InitGraph(&g);
    AddPlace(&g, "1号宿舍");
    AddPlace(&g, "2号宿舍");
    AddPlace(&g, "3号宿舍");
    AddPlace(&g, "第一食堂");
    AddPlace(&g, "第二食堂");
    AddPlace(&g, "快递中心");
    AddPlace(&g, "图书馆");
    AddPlace(&g, "教学楼A");
    AddPlace(&g, "教学楼B");
    AddPlace(&g, "校医院");
    AddPlace(&g, "北门");
    AddPlace(&g, "南门");

    /* 道路（步行分钟）—— 邻接矩阵对称赋值 */
    AddEdge(&g, 0, 3, 4);    /* 1号宿舍 - 第一食堂 */
    AddEdge(&g, 0, 5, 6);    /* 1号宿舍 - 快递中心 */
    AddEdge(&g, 1, 3, 3);
    AddEdge(&g, 1, 4, 5);
    AddEdge(&g, 1, 5, 7);
    AddEdge(&g, 2, 4, 4);
    AddEdge(&g, 2, 8, 6);
    AddEdge(&g, 3, 6, 5);    /* 第一食堂 - 图书馆 */
    AddEdge(&g, 3, 7, 4);
    AddEdge(&g, 4, 8, 5);
    AddEdge(&g, 4, 6, 7);
    AddEdge(&g, 5, 7, 8);
    AddEdge(&g, 5, 10, 10);  /* 快递中心 - 北门 */
    AddEdge(&g, 6, 7, 3);
    AddEdge(&g, 6, 9, 6);    /* 图书馆 - 校医院 */
    AddEdge(&g, 7, 8, 4);
    AddEdge(&g, 8, 11, 9);   /* 教学楼B - 南门 */
    AddEdge(&g, 9, 10, 7);
    AddEdge(&g, 10, 11, 12);
}

/* -------------------------------------------------------------- 启动画面 */
static void Splash(void) {
    ui_clear();
    ui_blank();
    ui_blank();
    CL(C_BORD, "════════════════════════════════════════════════════════");
    ui_blank();
    CL(C_TITLE, "校  园  跑  腿  任  务  调  度  系  统");
    ui_blank();
    CL(C_ACC, "C A M P U S   E R R A N D   T A S K   S C H E D U L E R");
    ui_blank();
    CL(C_BORD, "════════════════════════════════════════════════════════");
    ui_blank();
    CL(C_MUTED, "图 · 邻接矩阵       Dijkstra 最短路径       最大堆优先队列       顺序表统计");
    ui_blank();
    ui_blank();
    CL(C_MUTED, "《数据结构》课程设计   ·   C 语言实现   ·   不依赖任何第三方算法库");
    ui_blank();
    CL(C_DIM, "已载入校园地点 12 个 · 道路 19 条 · 任务容量 100 条");
    ui_blank();
}

/* -------------------------------------------------------------- 主菜单 */
static const char *MENU_KEY[6]  = { "[1]", "[2]", "[3]", "[4]", "[5]", "[6]" };
static const char *MENU_NAME[6] = {
    "校园地图与邻接矩阵", "发布跑腿任务", "待接任务优先级队列",
    "接单并规划路线",     "已完成任务与收入", "随机生成一批任务"
};

static void MainMenu(void) {
    int inner = UI_W - 3;
    int col = (inner - 3) / 2;
    int r, i, maxp = 0;

    ui_clear();
    ui_rule();

    /* 标题行 */
    ui_box_top();
    OPEN();
    PAD(2);
    E(C_TITLE, "校园跑腿任务调度系统");
    {
        time_t now = time(NULL);
        struct tm *lt = localtime(&now);
        char ts[32];
        snprintf(ts, sizeof(ts), "%04d-%02d-%02d  %02d:%02d",
                 lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday, lt->tm_hour, lt->tm_min);
        PAD(inner - 2 - 20 - (int)strlen(ts) - 2);
        E(C_MUTED, ts);
    }
    CLOSE();

    ui_box_title("主菜单");
    BOXBLANK();

    for (i = 0; i < heap.size; i++)
        if (Priority(heap.data[i]) > maxp) maxp = Priority(heap.data[i]);

    for (r = 0; r < 3; r++) {
        int l = r, rr = r + 3;
        int lw = 3 + 2 + ui_width(MENU_NAME[l]);
        int rw = 3 + 2 + ui_width(MENU_NAME[rr]);
        OPEN();
        PAD(2);
        E(C_ACC, MENU_KEY[l]);
        E(C_TEXT, "  ");
        E(C_KEY, MENU_NAME[l]);
        PAD(col - 2 - lw);
        E(C_ACC, MENU_KEY[rr]);
        E(C_TEXT, "  ");
        E(C_KEY, MENU_NAME[rr]);
        PAD(col - rw);
        CLOSE();
    }

    BOXBLANK();
    OPEN();
    PAD(2);
    E(C_ACC, "[0]");
    E(C_TEXT, "  ");
    E(C_MUTED, "退出系统");
    CLOSE();
    BOXBLANK();

    ui_box_sep();
    OPEN();
    PAD(2);
    E(C_MUTED, "待接任务 ");
    F(C_KEY, "%d", heap.size);
    E(C_MUTED, " 条");
    E(C_DIM, "   │   ");
    E(C_MUTED, "已完成 ");
    F(C_OK, "%d", done_count);
    E(C_MUTED, " 单");
    E(C_DIM, "   │   ");
    E(C_MUTED, "累计收入 ");
    F(C_WARN, "¥%d", total_income);
    E(C_DIM, "   │   ");
    E(C_MUTED, "堆顶优先级 ");
    F(C_ACC, "%d", maxp);
    CLOSE();
    ui_box_bottom();

    ui_blank();
}

/* 在 cols 列内左对齐输出（超出按显示列截断），保证表格列不错位 */
static void cellc(const char *color, const char *text, int cols) {
    char buf[256];
    ui_clip(buf, sizeof(buf), text, cols);
    row_used += ui_emit(color, buf);
}

/* -------------------------------------------------------------- 校园地图页 */
static void ShowMap(void) {
    int n = g.node_count;
    int inner = UI_W - 3 - 2;          /* 3 = 左右边框+空格，2 = 行首缩进 */
    int colw = inner / 4;
    int i, j, sumdeg = 0;
    char nm[64], item[160];

    ui_clear();
    ui_rule();
    ui_box_top();
    OPEN();
    PAD(2);
    E(C_TITLE, "校园地图");
    PAD(3);
    E(C_MUTED, "图的邻接矩阵表示");
    CLOSE();

    /* ---- 地点清单（4 列 × 3 行） ---- */
    ui_box_title("校园地点清单");
    OPEN();
    PAD(2);
    E(C_MUTED, "地点清单");
    E(C_DIM, "　数字为该地点度数（相邻道路条数）");
    CLOSE();

    for (i = 0; i < 3; i++) {
        OPEN();
        PAD(2);
        for (j = 0; j < 4; j++) {
            int idx = i + j * 3;
            if (idx < n) {
                ui_clip(nm, sizeof(nm), g.places[idx].name, 8);
                snprintf(item, sizeof(item), "%2d %s 度%d", idx, nm, Degree(&g, idx));
                cellc(C_TEXT, item, colw);
            } else {
                cellc(C_TEXT, "", colw);
            }
        }
        CLOSE();
    }

    /* ---- 邻接矩阵 ---- */
    ui_box_title("邻接矩阵 · 单位：步行分钟");
    OPEN();
    PAD(2);
    E(C_MUTED, "行 = 起点地点编号，列 = 终点地点编号；对角线为 0，· 表示无直达道路");
    CLOSE();
    OPEN();
    PAD(2);
    E(C_MUTED, "    ");
    for (j = 0; j < n; j++) F(C_MUTED, "%3d", j);
    CLOSE();
    ui_box_sep();

    for (i = 0; i < n; i++) {
        OPEN();
        PAD(2);
        F(C_DIM, "%3d ", i);
        for (j = 0; j < n; j++) {
            if (i == j) {
                E(C_DIM, "  0");
            } else if (g.adj[i][j] == INF) {
                E(C_DIM, "  ·");
            } else {
                F(weight_color(g.adj[i][j]), "%3d", g.adj[i][j]);
            }
        }
        CLOSE();
    }

    for (i = 0; i < n; i++) sumdeg += Degree(&g, i);

    ui_box_sep();
    OPEN();
    PAD(2);
    E(C_OK, "■");
    E(C_MUTED, " 1-5 分钟");
    PAD(4);
    E(C_ACC, "■");
    E(C_MUTED, " 6-9 分钟");
    PAD(4);
    E(C_WARN, "■");
    E(C_MUTED, " 10 分钟以上");
    PAD(4);
    E(C_DIM, "·");
    E(C_MUTED, " 无直达道路");
    CLOSE();

    OPEN();
    PAD(2);
    E(C_MUTED, "地点 ");
    F(C_KEY, "%d", n);
    E(C_MUTED, " 个");
    E(C_DIM, "   │   ");
    E(C_MUTED, "道路 ");
    F(C_KEY, "%d", EdgeCount(&g));
    E(C_MUTED, " 条");
    E(C_DIM, "   │   ");
    E(C_MUTED, "总度数 ");
    F(C_KEY, "%d", sumdeg);
    E(C_MUTED, "（= 2 × 道路数）");
    CLOSE();
    ui_box_bottom();
    ui_blank();
}

/* -------------------------------------------------------------- 待接任务页 */
static void ShowTasks(void) {
    TaskHeap tmp;
    Task t;
    int i = 0, maxp = 0, shown = 0;
    int routew = UI_W - 3 - 47;        /* 固定列共占 47 列，其余给“路线” */
    const int LIMIT = 11;

    if (routew < 18) routew = 18;

    ui_clear();
    ui_rule();
    ui_box_top();
    OPEN();
    PAD(2);
    E(C_TITLE, "待接任务优先级队列");
    PAD(3);
    E(C_MUTED, "最大堆 · 按优先级降序");
    CLOSE();

    if (heap.size == 0) {
        ui_box_sep();
        BOXBLANK();
        OPEN(); PAD(2); E(C_MUTED, "当前没有待接任务。可以按 [2] 发布，或用 [6] 随机生成一批。"); CLOSE();
        BOXBLANK();
        ui_box_bottom();
        ui_blank();
        return;
    }

    for (i = 0; i < heap.size; i++)
        if (Priority(heap.data[i]) > maxp) maxp = Priority(heap.data[i]);

    OPEN();
    PAD(2);
    E(C_MUTED, "堆内 ");
    F(C_KEY, "%d", heap.size);
    E(C_MUTED, " 条");
    E(C_DIM, "   │   ");
    E(C_MUTED, "堆顶优先级 ");
    F(C_ACC, "%d", maxp);
    E(C_DIM, "   │   ");
    E(C_MUTED, "数组容量 ");
    F(C_KEY, "%d", MAX_TASKS);
    CLOSE();
    ui_box_sep();

    /* 表头（各列宽度固定，避免中文宽度差异导致错位） */
    OPEN();
    PAD(2);
    cellc(C_MUTED, "序", 4);
    cellc(C_MUTED, "优先级", 10);
    cellc(C_MUTED, "分值", 5);
    cellc(C_MUTED, "紧急", 5);
    cellc(C_MUTED, "类型", 7);
    cellc(C_MUTED, "路线", routew);
    cellc(C_MUTED, "赏金", 7);
    cellc(C_MUTED, "时限", 7);
    CLOSE();
    ui_box_sep();

    tmp = heap;                        /* 复制一份，避免破坏原堆 */
    while (!HeapEmpty(&tmp) && shown < LIMIT) {
        char rt[64], b1[32];
        HeapPop(&tmp, &t);
        snprintf(rt, sizeof(rt), "%s → %s",
                 g.places[t.from_node].name, g.places[t.to_node].name);

        OPEN();
        PAD(2);
        snprintf(b1, sizeof(b1), "%d", shown + 1);
        cellc(shown == 0 ? C_OK : C_MUTED, b1, 4);
        BAR(Priority(t), maxp, 8, shown == 0 ? C_OK : C_ACC);
        PAD(2);
        snprintf(b1, sizeof(b1), "%d", Priority(t));
        cellc(shown == 0 ? C_KEY : C_TEXT, b1, 5);
        snprintf(b1, sizeof(b1), "%d/5", t.urgency);
        cellc(t.urgency >= 4 ? C_ERR : C_TEXT, b1, 5);
        cellc(C_TEXT, TaskTypeName(t.type), 7);
        cellc(shown == 0 ? C_KEY : C_TEXT, rt, routew);
        snprintf(b1, sizeof(b1), "¥%d", t.reward);
        cellc(C_WARN, b1, 7);
        snprintf(b1, sizeof(b1), "%d 分", t.deadline);
        cellc(C_MUTED, b1, 7);
        CLOSE();
        shown++;
    }

    if (heap.size > LIMIT) {
        OPEN();
        PAD(2);
        F(C_MUTED, "…… 还有 %d 条未显示", heap.size - LIMIT);
        CLOSE();
    }

    ui_box_sep();
    OPEN();
    PAD(2);
    E(C_MUTED, "优先级 = 紧急度 × 100 + 赏金；上表等价于连续取堆顶，可验证堆序正确性。");
    CLOSE();
    ui_box_bottom();
    ui_blank();
}

/* -------------------------------------------------------------- 发布任务 */
static void PublishTask(void) {
    Task t;
    int type = 0, from = 0, to = 0, reward = 0, urgency = 0, dl = 0;
    int dist[MAX_NODES], prev[MAX_NODES];
    char who[20];
    int idx;

    if (HeapFull(&heap)) {
        ui_err("任务队列已满（容量 100 条），请先接单或退出。");
        return;
    }

    ui_clear();
    ui_rule();
    ui_box_top();
    OPEN(); PAD(2); E(C_TITLE, "发布跑腿任务"); PAD(3); E(C_MUTED, "依次填写，直接回车使用默认值"); CLOSE();
    ui_box_title("任务信息");
    BOXBLANK();

    if (!ui_box_ask_text("发布人", who, sizeof(who))) return;

    ui_box_label("任务类型：0 取快递     1 带饭     2 买药     3 其他");
    if (!ui_box_ask_int("类型编号", 0, 3, 0, &type)) return;

    BOXBLANK();
    ui_box_label("地点编号参考（也可直接看菜单 [1] 的校园地图）：");
    for (idx = 0; idx + 1 < g.node_count; idx += 2) {
        char nm[64], a[96], b[96];
        fitc(nm, sizeof(nm), g.places[idx].name, 8);
        snprintf(a, sizeof(a), "%2d  %s", idx, nm);
        fitc(nm, sizeof(nm), g.places[idx + 1].name, 8);
        snprintf(b, sizeof(b), "%2d  %s", idx + 1, nm);
        OPEN();
        PAD(4);
        F(C_MUTED, "%s", a);
        PAD(26 - ui_width(a));
        F(C_MUTED, "%s", b);
        CLOSE();
    }
    BOXBLANK();
    ui_box_sep();

    if (!ui_box_ask_int("起点编号", 0, g.node_count - 1, 0, &from)) return;
    if (!ui_box_ask_int("终点编号", 0, g.node_count - 1, 1, &to)) return;
    if (from == to) { ui_err("起点与终点不能相同。"); return; }
    if (!ui_box_ask_int("赏金(元)", 1, 99, 5, &reward)) return;
    if (!ui_box_ask_int("紧急度", 1, 5, 3, &urgency)) return;
    if (!ui_box_ask_int("期望送达(分)", 1, 120, 30, &dl)) return;

    t.id = next_task_id++;
    strncpy(t.publisher, who, sizeof(t.publisher) - 1);
    t.publisher[sizeof(t.publisher) - 1] = '\0';
    t.type = (TaskType)type;
    t.from_node = from;
    t.to_node = to;
    t.reward = reward;
    t.urgency = urgency;
    t.deadline = dl;
    t.is_done = 0;
    t.accepted = 0;

    HeapPush(&heap, t);

    /* 用一次 Dijkstra 预先判断时限是否合理，作为即时反馈 */
    {
        Dijkstra(&g, from, dist, prev);
        ui_box_sep();
        OPEN();
        PAD(2);
        E(C_OK, "√ ");
        E(C_TEXT, "任务已发布");
        E(C_DIM, "   │   ");
        F(C_KEY, "#%d", t.id);
        E(C_DIM, "   │   ");
        E(C_MUTED, "优先级 ");
        F(C_ACC, "%d", Priority(t));
        CLOSE();
        OPEN();
        PAD(2);
        E(C_MUTED, "最短送达时间 ");
        F(C_KEY, "%d", dist[to]);
        E(C_MUTED, " 分钟　期望 ");
        F(C_KEY, "%d", dl);
        E(C_MUTED, " 分钟");
        E(C_DIM, "   │   ");
        if (dist[to] <= dl) E(C_OK, "时限充裕 √");
        else E(C_ERR, "该时限偏紧，接单时会超时 ×");
        CLOSE();
        ui_box_bottom();
    }
}

/* -------------------------------------------------------------- 接单 */
static void AcceptTask(void) {
    Task t;
    int dist[MAX_NODES], prev[MAX_NODES], path[MAX_NODES];
    int pn, i, ok;

    if (HeapEmpty(&heap)) {
        ui_clear();
        ui_rule();
        ui_box_top();
        ui_box_title("接单并规划路线");
        BOXBLANK();
        OPEN(); PAD(2); E(C_MUTED, "当前没有可接的任务。先用 [2] 发布，或用 [6] 随机生成一批。"); CLOSE();
        BOXBLANK();
        ui_box_bottom();
        ui_blank();
        return;
    }

    HeapPop(&heap, &t);
    Dijkstra(&g, t.from_node, dist, prev);
    pn = BuildPath(&g, prev, t.from_node, t.to_node, path);

    ui_clear();
    ui_rule();
    ui_box_top();
    OPEN(); PAD(2); E(C_TITLE, "接单并规划路线"); PAD(3); E(C_MUTED, "Dijkstra 单源最短路 + prev[] 回溯"); CLOSE();

    /* 任务卡片 */
    OPEN();
    PAD(2);
    E(C_MUTED, "任务 ");
    F(C_KEY, "#%d", t.id);
    E(C_DIM, "   │   ");
    E(C_MUTED, "类型 ");
    F(C_ACC, "%s", TaskTypeName(t.type));
    E(C_DIM, "   │   ");
    E(C_MUTED, "发布人 ");
    F(C_TEXT, "%s", t.publisher);
    CLOSE();
    OPEN();
    PAD(2);
    E(C_MUTED, "赏金 ");
    F(C_WARN, "¥%d", t.reward);
    E(C_DIM, "   │   ");
    E(C_MUTED, "紧急度 ");
    F(t.urgency >= 4 ? C_ERR : C_TEXT, "%d/5", t.urgency);
    E(C_DIM, "   │   ");
    E(C_MUTED, "期望送达 ");
    F(C_TEXT, "%d", t.deadline);
    E(C_MUTED, " 分钟");
    CLOSE();

    ui_box_sep();

    if (pn == 0) {
        BOXBLANK();
        OPEN();
        PAD(2);
        E(C_ERR, "× 两地之间不存在通路，无法配送。");
        CLOSE();
        BOXBLANK();
        ui_box_bottom();
        return;
    }

    /* 路径 */
    OPEN();
    PAD(2);
    E(C_MUTED, "推荐路线");
    E(C_DIM, "（共经过 ");
    F(C_KEY, "%d", pn);
    E(C_DIM, " 个地点）");
    CLOSE();
    BOXBLANK();

    OPEN();
    PAD(4);
    for (i = 0; i < pn; i++) {
        const char *name = g.places[path[i]].name;
        if (i == 0) {
            E(C_KEY, name);
        } else {
            char seg[48];
            int w = g.adj[path[i - 1]][path[i]];
            int segw;
            snprintf(seg, sizeof(seg), " ──%dmin──→ ", w);
            segw = ui_width(seg) + ui_width(name);
            if (row_used + segw > UI_W - 6) {     /* 超宽自动换行 */
                CLOSE();
                OPEN();
                PAD(6);
                E(C_DIM, "└ ");
            }
            E(C_ACC, seg);
            E(i == pn - 1 ? C_OK : C_KEY, name);
        }
    }
    CLOSE();
    BOXBLANK();

    ui_box_sep();
    ok = (dist[t.to_node] <= t.deadline);
    OPEN();
    PAD(2);
    E(C_MUTED, "总步行时间 ");
    F(C_KEY, "%d", dist[t.to_node]);
    E(C_MUTED, " 分钟");
    E(C_DIM, "   │   ");
    E(C_MUTED, "期望 ");
    F(C_TEXT, "%d", t.deadline);
    E(C_MUTED, " 分钟");
    E(C_DIM, "   │   ");
    if (ok) {
        E(C_OK, "预计准时送达 √");
    } else {
        E(C_ERR, "预计超时 × 超出 ");
        F(C_ERR, "%d", dist[t.to_node] - t.deadline);
        E(C_ERR, " 分钟");
    }
    CLOSE();

    t.accepted = 1;
    t.is_done = 1;
    done_tasks[done_count++] = t;      /* 顺序表尾插 O(1) */
    total_income += t.reward;

    OPEN();
    PAD(2);
    E(C_MUTED, "收入 ");
    F(C_OK, "+¥%d", t.reward);
    E(C_DIM, "   │   ");
    E(C_MUTED, "已完成 ");
    F(C_KEY, "%d", done_count);
    E(C_MUTED, " 单");
    E(C_DIM, "   │   ");
    E(C_MUTED, "累计 ");
    F(C_WARN, "¥%d", total_income);
    CLOSE();
    ui_box_bottom();
    ui_blank();
}

/* -------------------------------------------------------------- 已完成 */
static void ShowDone(void) {
    int i, mx = 0;
    int routew = UI_W - 3 - 47 - 2;   /* 3 = 边框开销，2 = 行首缩进 */
    if (routew < 18) routew = 18;

    ui_clear();
    ui_rule();
    ui_box_top();
    OPEN(); PAD(2); E(C_TITLE, "已完成任务与收入统计"); PAD(3); E(C_MUTED, "顺序表记录"); CLOSE();

    if (done_count == 0) {
        ui_box_sep();
        BOXBLANK();
        OPEN(); PAD(2); E(C_MUTED, "还没有完成任何任务。按 [4] 接单后这里会自动统计。"); CLOSE();
        BOXBLANK();
        ui_box_bottom();
        ui_blank();
        return;
    }

    ui_box_sep();
    OPEN();
    PAD(2);
    cellc(C_MUTED, "单号", 7);
    cellc(C_MUTED, "发布人", 10);
    cellc(C_MUTED, "类型", 8);
    cellc(C_MUTED, "路线", routew);
    cellc(C_MUTED, "赏金", 8);
    cellc(C_MUTED, "紧急", 6);
    cellc(C_MUTED, "耗时", 8);
    CLOSE();
    ui_box_sep();

    for (i = 0; i < done_count && i < 12; i++) {
        Task *t = &done_tasks[i];
        int dist[MAX_NODES], prev[MAX_NODES];
        char rt[64], b1[32];
        Dijkstra(&g, t->from_node, dist, prev);
        snprintf(rt, sizeof(rt), "%s → %s",
                 g.places[t->from_node].name, g.places[t->to_node].name);
        if (t->reward > mx) mx = t->reward;

        OPEN();
        PAD(2);
        snprintf(b1, sizeof(b1), "#%d", t->id);
        cellc(C_MUTED, b1, 7);
        cellc(C_TEXT, t->publisher, 10);
        cellc(C_TEXT, TaskTypeName(t->type), 8);
        cellc(C_TEXT, rt, routew);
        snprintf(b1, sizeof(b1), "¥%d", t->reward);
        cellc(C_WARN, b1, 8);
        snprintf(b1, sizeof(b1), "%d/5", t->urgency);
        cellc(t->urgency >= 4 ? C_ERR : C_TEXT, b1, 6);
        snprintf(b1, sizeof(b1), "%d 分", dist[t->to_node]);
        cellc(C_MUTED, b1, 8);
        CLOSE();
    }

    if (done_count > 12) {
        OPEN(); PAD(2); F(C_MUTED, "…… 另有 %d 单未显示", done_count - 12); CLOSE();
    }

    ui_box_sep();
    OPEN();
    PAD(2);
    E(C_MUTED, "合计 ");
    F(C_KEY, "%d", done_count);
    E(C_MUTED, " 单");
    E(C_DIM, "   │   ");
    E(C_MUTED, "累计收入 ");
    F(C_OK, "¥%d", total_income);
    E(C_DIM, "   │   ");
    E(C_MUTED, "平均单价 ");
    F(C_KEY, "¥%.1f", done_count ? (double)total_income / done_count : 0.0);
    E(C_DIM, "   │   ");
    E(C_MUTED, "最高单 ");
    F(C_WARN, "¥%d", mx);
    CLOSE();
    ui_box_bottom();
    ui_blank();
}

/* -------------------------------------------------------------- 随机任务 */
static void RandomTasks(void) {
    int n = 10, i, maxp = 0;
    const char *names[6] = { "小李", "小王", "小张", "小刘", "小陈", "小赵" };
    int before = heap.size;

    ui_clear();
    ui_rule();
    ui_box_top();
    OPEN(); PAD(2); E(C_TITLE, "随机生成一批任务"); PAD(3); E(C_MUTED, "用于压力测试堆的排序能力"); CLOSE();
    ui_box_sep();
    BOXBLANK();
    ui_box_label("生成数量：1 ~ 50 条（直接回车 = 10）");
    if (!ui_box_ask_int("数量", 1, 50, 10, &n)) return;

    for (i = 0; i < n; i++) {
        Task t;
        if (HeapFull(&heap)) break;
        t.id = next_task_id++;
        strncpy(t.publisher, names[rand() % 6], sizeof(t.publisher) - 1);
        t.publisher[sizeof(t.publisher) - 1] = '\0';
        t.type = (TaskType)(rand() % 4);
        t.from_node = rand() % g.node_count;
        do { t.to_node = rand() % g.node_count; } while (t.to_node == t.from_node);
        t.reward = 2 + rand() % 10;
        t.urgency = 1 + rand() % 5;
        t.deadline = 10 + rand() % 40;
        t.is_done = 0;
        t.accepted = 0;
        HeapPush(&heap, t);
    }

    for (i = 0; i < heap.size; i++)
        if (Priority(heap.data[i]) > maxp) maxp = Priority(heap.data[i]);

    BOXBLANK();
    ui_box_sep();
    OPEN();
    PAD(2);
    E(C_OK, "√");
    E(C_TEXT, " 已生成随机任务 ");
    F(C_KEY, "%d", heap.size - before);
    E(C_MUTED, " 条");
    CLOSE();
    OPEN();
    PAD(2);
    E(C_MUTED, "堆规模 ");
    F(C_KEY, "%d", heap.size);
    E(C_MUTED, " 条");
    E(C_DIM, "   │   ");
    E(C_MUTED, "新的堆顶优先级 ");
    F(C_ACC, "%d", maxp);
    E(C_DIM, "   │   ");
    E(C_MUTED, "每次插入仅需 O(log n) 次比较");
    CLOSE();
    ui_box_bottom();
    ui_blank();
}

/* -------------------------------------------------------------- 退出画面 */
static void Farewell(void) {
    ui_clear();
    ui_blank();
    ui_blank();
    CL(C_BORD, "════════════════════════════════════════════════════════");
    ui_blank();
    CL(C_TITLE, "本 次 会 话 结 束");
    ui_blank();
    {
        char buf[128];
        snprintf(buf, sizeof(buf), "完成订单 %d 单　·　累计收入 ¥%d　·　待接任务 %d 条",
                 done_count, total_income, heap.size);
        CL(C_ACC, buf);
    }
    ui_blank();
    CL(C_BORD, "════════════════════════════════════════════════════════");
    ui_blank();
    CL(C_MUTED, "数据结构课程设计　·　图 · Dijkstra · 最大堆 · 顺序表");
    ui_blank();
}

/* -------------------------------------------------------------- 主流程 */
int main(void) {
    int choice = 0;

    ui_init();
    Splash();
    ui_wait("按回车进入系统");

    BuildCampusMap();
    InitHeap(&heap);
    srand((unsigned)time(NULL));

    for (;;) {
        MainMenu();
        if (!ui_ask_int("请选择 [0-6]", 0, 6, -1, &choice)) break;
        if (choice < 0) break;                 /* 直接回车 = 退出 */
        if (choice == 0) break;

        switch (choice) {
            case 1: ShowMap();      break;
            case 2: PublishTask();  break;
            case 3: ShowTasks();    break;
            case 4: AcceptTask();   break;
            case 5: ShowDone();     break;
            case 6: RandomTasks();  break;
            default: break;
        }
        ui_wait("按回车返回主菜单");
    }

    Farewell();
    return 0;
}
