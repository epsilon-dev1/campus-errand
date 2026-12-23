/* ==========================================================================
 * algo.h —— 终期新增的算法模块
 *
 *   1. 邻接表（CSR 压缩稀疏行）        空间 O(n+m)，取代邻接矩阵的 O(n^2)
 *   2. 索引最小堆（支持 decrease-key）  Dijkstra 的 O((n+m) log n) 实现
 *   3. 三种最短路对照：朴素 Dijkstra / 堆优化 Dijkstra / A*
 *   4. Floyd-Warshall 全源最短路        预计算后任意两点距离 O(1) 查询
 *   5. 多单顺路规划：贪心最近邻 + 2-opt  带截止时间的目标函数
 *   6. 任务表持久化（存盘 / 读盘）
 *   7. 基准测试：随机图上的耗时与扩展节点数对比
 * ========================================================================== */
#ifndef ALGO_H
#define ALGO_H

#include "graph.h"
#include "task.h"

#define MAX_V 2000          /* 基准测试最大顶点数 */
#define MAX_E 8000          /* 基准测试最大无向边数 */
#define MAXM  (MAX_E * 2)   /* 有向弧数 = 2m */

/* --------------------------------------------------- 1. 邻接表（CSR） --- */
typedef struct {
    int n;                    /* 顶点数 */
    int m;                    /* 无向边数 */
    int off[MAX_V + 1];       /* off[v] .. off[v+1]-1 为 v 的出边 */
    int to[MAXM];             /* 弧头 */
    int wt[MAXM];             /* 弧权（分钟） */
    int deg[MAX_V];           /* 顶点度数 */
} AdjList;

/* 由邻接矩阵构造邻接表（真实校园路网，n <= MAX_NODES） */
void AdjFromGraph(const Graph *g, AdjList *al);

/* 由边表构造邻接表（随机图基准测试用） */
void AdjFromEdges(AdjList *al, int n, const int *eu, const int *ev,
                  const int *ew, int m);

/* ------------------------------------------- 2. 索引最小堆 decrease-key --- */
typedef struct {
    int key[MAX_V];           /* 堆中元素的比较值（到源点的距离） */
    int ver[MAX_V];           /* 顶点编号 */
    int pos[MAX_V];           /* 顶点 -> 堆下标，-1 表示不在堆中 */
    int size;
} IndexHeap;

void ih_init(IndexHeap *h, int n);
int  ih_empty(const IndexHeap *h);
void ih_push(IndexHeap *h, int v, int key);
void ih_decrease(IndexHeap *h, int v, int key);   /* 只降不升：上浮 */
int  ih_pop(IndexHeap *h, int *key);

/* ----------------------------------------------------- 3. 最短路对照 --- */
/* 朴素 Dijkstra：每轮线性扫描 dist[] 选最小点   O(n^2 + m)，返回扩展节点数 */
int DijkstraNaive(const AdjList *al, int src, int dist[], int prev[]);

/* 堆优化 Dijkstra：索引堆维护候选集            O((n+m) log n) */
int DijkstraHeap(const AdjList *al, int src, int dist[], int prev[]);

/* A*：h[v] 为可采纳（不高估）的启发值，返回扩展节点数 */
int AStar(const AdjList *al, int src, int dst, const int *hval,
          int dist[], int prev[]);

/* 由坐标构造启发值：h(v) = s * 欧氏距离(v, dst)，
 * s 取全图 min(w/欧氏距离) 保证可采纳且一致（一致 => 闭表不必重开） */
double HeuristicScale(const AdjList *al, const int *xs, const int *ys);
void   BuildHeuristic(const AdjList *al, const int *xs, const int *ys,
                      int dst, double scale, int hval[]);

/* Floyd-Warshall 全源最短路（真实校园 12 点，O(n^3) 预计算，查询 O(1)） */
void FloydWarshall(const Graph *g, int d[MAX_NODES][MAX_NODES]);

/* ------------------------------------------------- 4. 多单顺路规划 --- */
typedef struct {
    int order[MAX_TASKS];     /* 任务访问顺序（存的是传入数组的下标） */
    int count;
    int total_time;           /* 顺路一趟的总行走时间（分钟） */
    int baseline;             /* 基线：每单各自往返的总时间 */
    int saved;                /* 节省的分钟 */
    int greedy_time;          /* 仅贪心构造（未做 2-opt）时的总耗时 */
    int late_count;           /* 超过截止时间的单数 */
    int over_time;            /* 累计超时分钟 */
    int cost;                 /* 目标值 = total_time + 2 * over_time（越小越好） */
    int greedy_cost;          /* 贪心构造的目标值，用于说明 2-opt 的收益 */
} RoutePlan;

/* start: 跑腿员当前所在节点；tasks[0..n-1]: 待送任务（n <= 12 便于现场演示） */
void PlanRoute(const Graph *g, int start, const Task *tasks, int n, RoutePlan *out);

/* 给定访问顺序的目标值（贪心构造与 2-opt 共用） */
int RouteCost(const Graph *g, const int d[MAX_NODES][MAX_NODES], int start,
              const Task *tasks, int n, const int *order,
              int *total_time, int *late_count, int *over_time);

/* ------------------------------------------------------- 5. 持久化 --- */
#define DATA_FILE "errand_data.txt"

int SaveState(const char *path, const TaskHeap *h,
              const Task *done, int done_count,
              int total_income, int next_id);
int LoadState(const char *path, TaskHeap *h,
              Task *done, int *done_count,
              int *total_income, int *next_id);

/* ------------------------------------------------------ 6. 基准测试 --- */
typedef struct {
    int    n, m;
    double t_naive, t_heap, t_astar;   /* 平均耗时（毫秒） */
    int    e_naive, e_heap, e_astar;   /* 扩展节点数 */
    int    ok;                         /* 三种实现结果一致 */
} BenchRow;

/* sizes[0..nsz-1] 为顶点数；每个规模重复 rep 次取平均 */
int Benchmark(const int *sizes, int nsz, int rep, BenchRow rows[]);

/* 保存基准结果到 CSV，返回写入行数 */
int SaveBenchCSV(const char *path, const BenchRow *rows, int n);

#endif /* ALGO_H */
