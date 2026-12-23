/* ==========================================================================
 * algo.c —— 终期新增算法模块的实现
 * ========================================================================== */
#include "algo.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ====================================================================== */
/* 1. 邻接表（CSR）                                                        */
/* ====================================================================== */

void AdjFromGraph(const Graph *g, AdjList *al) {
    int i, j, m = 0;
    memset(al, 0, sizeof(*al));
    al->n = g->node_count;

    for (i = 0; i < al->n; i++)
        for (j = 0; j < al->n; j++)
            if (i != j && g->adj[i][j] != INF) m++;
    al->m = m / 2;

    for (i = 0; i < al->n; i++) al->deg[i] = 0;
    for (i = 0; i < al->n; i++)
        for (j = 0; j < al->n; j++)
            if (i != j && g->adj[i][j] != INF) al->deg[i]++;

    al->off[0] = 0;
    for (i = 0; i < al->n; i++) al->off[i + 1] = al->off[i] + al->deg[i];

    {
        static int cur[MAX_V];
        for (i = 0; i < al->n; i++) cur[i] = al->off[i];
        for (i = 0; i < al->n; i++)
            for (j = 0; j < al->n; j++)
                if (i != j && g->adj[i][j] != INF) {
                    int p = cur[i]++;
                    al->to[p] = j;
                    al->wt[p] = g->adj[i][j];
                }
    }
}

void AdjFromEdges(AdjList *al, int n, const int *eu, const int *ev,
                  const int *ew, int m) {
    int i;
    static int cur[MAX_V];
    memset(al, 0, sizeof(*al));
    al->n = n;
    al->m = m;

    for (i = 0; i < n; i++) al->deg[i] = 0;
    for (i = 0; i < m; i++) { al->deg[eu[i]]++; al->deg[ev[i]]++; }

    al->off[0] = 0;
    for (i = 0; i < n; i++) al->off[i + 1] = al->off[i] + al->deg[i];
    for (i = 0; i < n; i++) cur[i] = al->off[i];

    for (i = 0; i < m; i++) {
        int a = eu[i], b = ev[i], w = ew[i];
        int p;
        p = cur[a]++; al->to[p] = b; al->wt[p] = w;
        p = cur[b]++; al->to[p] = a; al->wt[p] = w;
    }
}

/* ====================================================================== */
/* 2. 索引最小堆（pos[] 记录顶点位置，支持 decrease-key）                    */
/* ====================================================================== */

void ih_init(IndexHeap *h, int n) {
    int i;
    h->size = 0;
    for (i = 0; i < n; i++) { h->pos[i] = -1; h->key[i] = 0; h->ver[i] = 0; }
}

int ih_empty(const IndexHeap *h) { return h->size == 0; }

static void ih_swap(IndexHeap *h, int a, int b) {
    int k = h->key[a], v = h->ver[a];
    h->key[a] = h->key[b]; h->ver[a] = h->ver[b];
    h->key[b] = k; h->ver[b] = v;
    h->pos[h->ver[a]] = a;
    h->pos[h->ver[b]] = b;
}

static void ih_up(IndexHeap *h, int i) {
    while (i > 0) {
        int p = (i - 1) / 2;
        if (h->key[i] < h->key[p]) { ih_swap(h, i, p); i = p; }
        else break;
    }
}

static void ih_down(IndexHeap *h, int i) {
    for (;;) {
        int l = 2 * i + 1, r = 2 * i + 2, b = i;
        if (l < h->size && h->key[l] < h->key[b]) b = l;
        if (r < h->size && h->key[r] < h->key[b]) b = r;
        if (b == i) break;
        ih_swap(h, i, b);
        i = b;
    }
}

void ih_push(IndexHeap *h, int v, int key) {
    int i = h->size++;
    h->key[i] = key;
    h->ver[i] = v;
    h->pos[v] = i;
    ih_up(h, i);
}

void ih_decrease(IndexHeap *h, int v, int key) {
    int i = h->pos[v];
    if (i < 0) { ih_push(h, v, key); return; }
    if (key < h->key[i]) { h->key[i] = key; ih_up(h, i); }
}

int ih_pop(IndexHeap *h, int *key) {
    int v = h->ver[0];
    *key = h->key[0];
    h->pos[v] = -1;
    h->size--;
    if (h->size > 0) {
        h->key[0] = h->key[h->size];
        h->ver[0] = h->ver[h->size];
        h->pos[h->ver[0]] = 0;
        ih_down(h, 0);
    }
    return v;
}

/* ====================================================================== */
/* 3. 三种最短路                                                           */
/* ====================================================================== */

/* 朴素 Dijkstra：O(n^2 + m)。每轮线性扫描选未定局的最小的点 */
int DijkstraNaive(const AdjList *al, int src, int dist[], int prev[]) {
    static int vis[MAX_V];
    int n = al->n, i, k, expanded = 0;

    for (i = 0; i < n; i++) { dist[i] = INF; prev[i] = -1; vis[i] = 0; }
    dist[src] = 0;

    for (k = 0; k < n; k++) {
        int u = -1, best = INF, e;
        for (i = 0; i < n; i++)
            if (!vis[i] && dist[i] < best) { best = dist[i]; u = i; }
        if (u < 0) break;
        vis[u] = 1;
        expanded++;
        for (e = al->off[u]; e < al->off[u + 1]; e++) {
            int v = al->to[e], nd = dist[u] + al->wt[e];
            if (!vis[v] && nd < dist[v]) { dist[v] = nd; prev[v] = u; }
        }
    }
    return expanded;
}

/* 堆优化 Dijkstra：索引堆把「选最小」从 O(n) 降到 O(log n) */
int DijkstraHeap(const AdjList *al, int src, int dist[], int prev[]) {
    static IndexHeap h;
    int n = al->n, i, expanded = 0;

    for (i = 0; i < n; i++) { dist[i] = INF; prev[i] = -1; }
    dist[src] = 0;
    ih_init(&h, n);
    ih_push(&h, src, 0);

    while (!ih_empty(&h)) {
        int du, u = ih_pop(&h, &du), e;
        if (du != dist[u]) continue;          /* 过期条目（理论上不会出现） */
        expanded++;
        for (e = al->off[u]; e < al->off[u + 1]; e++) {
            int v = al->to[e], nd = du + al->wt[e];
            if (nd < dist[v]) {
                dist[v] = nd;
                prev[v] = u;
                if (h.pos[v] < 0) ih_push(&h, v, nd);
                else              ih_decrease(&h, v, nd);
            }
        }
    }
    return expanded;
}

/* A*：按 f = g + h 出堆；h 可采纳且一致 => 首次出堆即最优 */
int AStar(const AdjList *al, int src, int dst, const int *hval,
          int dist[], int prev[]) {
    static IndexHeap h;
    int n = al->n, i, expanded = 0;

    for (i = 0; i < n; i++) { dist[i] = INF; prev[i] = -1; }
    dist[src] = 0;
    ih_init(&h, n);
    ih_push(&h, src, hval[src]);

    while (!ih_empty(&h)) {
        int f, u = ih_pop(&h, &f), e;
        (void)f;
        expanded++;
        if (u == dst) break;
        for (e = al->off[u]; e < al->off[u + 1]; e++) {
            int v = al->to[e], nd = dist[u] + al->wt[e];
            if (nd < dist[v]) {
                int nf = nd + hval[v];
                dist[v] = nd;
                prev[v] = u;
                if (h.pos[v] < 0) ih_push(&h, v, nf);
                else              ih_decrease(&h, v, nf);
            }
        }
    }
    return expanded;
}

/* 缩放系数 s = min(w / 欧氏距离)：保证 s*欧氏 <= w，即可采纳且一致 */
double HeuristicScale(const AdjList *al, const int *xs, const int *ys) {
    double s = 1e18;
    int u, e;
    for (u = 0; u < al->n; u++)
        for (e = al->off[u]; e < al->off[u + 1]; e++) {
            int v = al->to[e];
            double dx = (double)xs[u] - xs[v];
            double dy = (double)ys[u] - ys[v];
            double eu = sqrt(dx * dx + dy * dy);
            if (eu > 1e-6) {
                double r = (double)al->wt[e] / eu;
                if (r < s) s = r;
            }
        }
    if (s > 1e17) s = 0.0;         /* 所有点重合：退化为 Dijkstra */
    return s * 0.999;
}

void BuildHeuristic(const AdjList *al, const int *xs, const int *ys,
                    int dst, double scale, int hval[]) {
    int v;
    for (v = 0; v < al->n; v++) {
        double dx = (double)xs[v] - xs[dst];
        double dy = (double)ys[v] - ys[dst];
        double h = scale * sqrt(dx * dx + dy * dy);
        hval[v] = (int)h;          /* 向下取整，绝不高于真实距离 */
    }
    hval[dst] = 0;
}

void FloydWarshall(const Graph *g, int d[MAX_NODES][MAX_NODES]) {
    int n = g->node_count, i, j, k;
    for (i = 0; i < n; i++)
        for (j = 0; j < n; j++)
            d[i][j] = g->adj[i][j];
    for (k = 0; k < n; k++)
        for (i = 0; i < n; i++)
            for (j = 0; j < n; j++) {
                int nd = d[i][k] + d[k][j];
                if (nd < d[i][j]) d[i][j] = nd;
            }
}

/* ====================================================================== */
/* 4. 多单顺路规划：贪心 + 2-opt                                            */
/* ====================================================================== */

int RouteCost(const Graph *g, const int d[MAX_NODES][MAX_NODES], int start,
              const Task *tasks, int n, const int *order,
              int *total_time, int *late_count, int *over_time) {
    int i, pos = start, t = 0, late = 0, over = 0;
    (void)g;
    for (i = 0; i < n; i++) {
        const Task *k = &tasks[order[i]];
        if (d[pos][k->from_node] >= INF || d[k->from_node][k->to_node] >= INF)
            return INF;
        t += d[pos][k->from_node];
        t += d[k->from_node][k->to_node];
        pos = k->to_node;
        if (t > k->deadline) { late++; over += t - k->deadline; }
    }
    if (total_time) *total_time = t;
    if (late_count) *late_count = late;
    if (over_time)  *over_time  = over;
    return t + 2 * over;          /* 超时 1 分钟等价于多走 2 分钟 */
}

static int pick_next(const int d[MAX_NODES][MAX_NODES], int cur, int t,
                     const Task *tasks, int n, const int *used) {
    int best = -1, bestScore = INF, i;
    for (i = 0; i < n; i++) {
        int go, arrive, score, extra;
        if (used[i]) continue;
        go = d[cur][tasks[i].from_node] + d[tasks[i].from_node][tasks[i].to_node];
        arrive = t + go;
        extra = (arrive > tasks[i].deadline) ? (arrive - tasks[i].deadline) * 2 : 0;
        score = go + extra;
        if (score < bestScore) { bestScore = score; best = i; }
    }
    return best;
}

void PlanRoute(const Graph *g, int start, const Task *tasks, int n, RoutePlan *out) {
    int d[MAX_NODES][MAX_NODES];
    int used[MAX_TASKS], order[MAX_TASKS], pos_order[MAX_TASKS];
    int i, j, cur, t, cost, base = 0, improved, pass;
    int tt, lc, ov;

    FloydWarshall(g, d);
    memset(out, 0, sizeof(*out));
    memset(used, 0, sizeof(used));

    /* ---- 构造：每步选「走的路 + 超时罚分」最小的下一单 ---- */
    cur = start; t = 0;
    for (i = 0; i < n; i++) {
        int k = pick_next(d, cur, t, tasks, n, used);
        used[k] = 1;
        order[i] = k;
        t += d[cur][tasks[k].from_node] + d[tasks[k].from_node][tasks[k].to_node];
        cur = tasks[k].to_node;
    }
    cost = RouteCost(g, d, start, tasks, n, order, &tt, &lc, &ov);
    out->greedy_cost = cost;
    out->greedy_time = tt;

    /* ---- 2-opt 局部搜索：翻转区间 [i..j]，目标值下降则保留 ---- */
    for (pass = 0; pass < 100; pass++) {
        improved = 0;
        for (i = 0; i < n - 1; i++)
            for (j = i + 1; j < n; j++) {
                int k, c2, tt2, lc2, ov2;
                for (k = i; k <= j; k++) pos_order[k] = order[k];
                for (k = i; k <= j; k++) order[k] = pos_order[i + j - k];
                c2 = RouteCost(g, d, start, tasks, n, order, &tt2, &lc2, &ov2);
                if (c2 < cost) {
                    cost = c2; tt = tt2; lc = lc2; ov = ov2;
                    improved = 1;
                } else {
                    for (k = i; k <= j; k++) pos_order[k] = order[k];
                    for (k = i; k <= j; k++) order[k] = pos_order[i + j - k];
                }
            }
        if (!improved) break;
    }

    /* ---- 基线：每单都从起点单独往返 ---- */
    for (i = 0; i < n; i++) {
        const Task *k = &tasks[i];
        base += d[start][k->from_node] + d[k->from_node][k->to_node]
              + d[k->to_node][start];
    }

    out->count = n;
    for (i = 0; i < n; i++) out->order[i] = order[i];
    out->total_time = tt;
    out->baseline = base;
    out->saved = base - tt;
    out->late_count = lc;
    out->over_time = ov;
    out->cost = cost;
}

/* ====================================================================== */
/* 5. 持久化                                                               */
/* ====================================================================== */

static void write_task(FILE *fp, const Task *t) {
    fprintf(fp, "T %d %s %d %d %d %d %d %d %d %d\n",
            t->id, t->publisher, (int)t->type, t->from_node, t->to_node,
            t->reward, t->urgency, t->deadline, t->is_done, t->accepted);
}

int SaveState(const char *path, const TaskHeap *h,
              const Task *done, int done_count,
              int total_income, int next_id) {
    FILE *fp = fopen(path, "w");
    int i;
    if (!fp) return 0;
    fprintf(fp, "ERRAND_V2\n");
    fprintf(fp, "STATE %d %d %d %d\n", h->size, done_count, total_income, next_id);
    fprintf(fp, "HEAP %d\n", h->size);
    for (i = 0; i < h->size; i++) write_task(fp, &h->data[i]);
    fprintf(fp, "DONE %d\n", done_count);
    for (i = 0; i < done_count; i++) write_task(fp, &done[i]);
    fclose(fp);
    return 1;
}

static int read_task(FILE *fp, Task *t) {
    char tag[32];
    int typ;
    int r = fscanf(fp, "%31s %d %31s %d %d %d %d %d %d %d %d", tag,
                   &t->id, t->publisher, &typ,
                   &t->from_node, &t->to_node, &t->reward, &t->urgency,
                   &t->deadline, &t->is_done, &t->accepted);
    if (r != 11 || strcmp(tag, "T") != 0) return 0;
    t->type = (TaskType)typ;
    return 1;
}

int LoadState(const char *path, TaskHeap *h,
              Task *done, int *done_count,
              int *total_income, int *next_id) {
    FILE *fp = fopen(path, "r");
    char tag[32], buf[32];
    int hs, ds, inc, nid, i;
    Task t;

    if (!fp) return 0;
    if (fscanf(fp, "%31s", tag) != 1 || strcmp(tag, "ERRAND_V2") != 0) {
        fclose(fp); return 0;
    }
    if (fscanf(fp, "%31s %d %d %d %d", buf, &hs, &ds, &inc, &nid) != 5) {
        fclose(fp); return 0;
    }

    h->size = 0;
    if (fscanf(fp, "%31s %d", buf, &hs) != 2) { fclose(fp); return 0; }
    for (i = 0; i < hs && i < MAX_TASKS; i++) {
        if (!read_task(fp, &t)) { fclose(fp); return 0; }
        HeapPush(h, t);
    }
    if (fscanf(fp, "%31s %d", buf, &ds) != 2) { fclose(fp); return 0; }
    for (i = 0; i < ds && i < MAX_TASKS; i++) {
        if (!read_task(fp, &t)) { fclose(fp); return 0; }
        done[i] = t;
    }
    fclose(fp);

    *done_count = (ds > MAX_TASKS) ? MAX_TASKS : ds;
    *total_income = inc;
    *next_id = nid;
    return 1;
}

/* ====================================================================== */
/* 6. 基准测试                                                             */
/* ====================================================================== */

static long long now_ms(void) {
    return (long long)(clock() * 1000 / CLOCKS_PER_SEC);
}

/* 生成随机图：坐标随机分布，边权 ∝ 欧氏距离 + 少量抖动（贴近真实路网） */
static void gen_graph(int n, int *eu, int *ev, int *ew, int *m_out,
                      int *xs, int *ys) {
    int i, m = 0;
    for (i = 0; i < n; i++) {
        xs[i] = rand() % 1000;
        ys[i] = rand() % 1000;
    }
    /* 随机生成树保证连通 */
    for (i = 1; i < n; i++) {
        int p = rand() % i;
        double dx = (double)xs[i] - xs[p], dy = (double)ys[i] - ys[p];
        int w = (int)(sqrt(dx * dx + dy * dy) * 0.05) + 1 + rand() % 3;
        eu[m] = i; ev[m] = p; ew[m] = w; m++;
    }
    /* 再随机加边到 4n 条 */
    while (m < 4 * n && m < MAX_E) {
        int u = rand() % n, v = rand() % n;
        double dx, dy;
        int w;
        if (u == v) continue;
        dx = (double)xs[u] - xs[v]; dy = (double)ys[u] - ys[v];
        w = (int)(sqrt(dx * dx + dy * dy) * 0.05) + 1 + rand() % 3;
        eu[m] = u; ev[m] = v; ew[m] = w; m++;
    }
    *m_out = m;
}

int Benchmark(const int *sizes, int nsz, int rep, BenchRow rows[]) {
    static int eu[MAX_E], ev[MAX_E], ew[MAX_E];
    static int xs[MAX_V], ys[MAX_V], hval[MAX_V];
    static int dist[MAX_V], prev[MAX_V], dist2[MAX_V], prev2[MAX_V];
    static AdjList al;
    int s;

    for (s = 0; s < nsz; s++) {
        int n = sizes[s], m = 0, i, r, dst = n - 1, expand_ok = 1;
        double sum_n = 0, sum_h = 0, sum_a = 0;
        long long e_naive = 0, e_heap = 0, e_astar = 0;
        long long c_naive = 0, c_heap = 0, c_astar = 0;

        gen_graph(n, eu, ev, ew, &m, xs, ys);
        AdjFromEdges(&al, n, eu, ev, ew, m);

        for (r = 0; r < rep; r++) {
            long long t0, t1; int iters;

            /* 朴素 Dijkstra */
            t0 = now_ms(); iters = 0;
            do {
                e_naive += DijkstraNaive(&al, 0, dist, prev);
                iters++; c_naive++;
                t1 = now_ms();
            } while (t1 - t0 < 30 && iters < 50000);
            sum_n += (double)(t1 - t0) / iters;

            /* 堆优化 Dijkstra */
            t0 = now_ms(); iters = 0;
            do {
                e_heap += DijkstraHeap(&al, 0, dist2, prev2);
                iters++; c_heap++;
                t1 = now_ms();
            } while (t1 - t0 < 30 && iters < 50000);
            sum_h += (double)(t1 - t0) / iters;

            if (dist2[dst] != dist[dst]) expand_ok = 0;

            /* A*：先用缩放的欧氏距离作启发值 */
            {
                double sc = HeuristicScale(&al, xs, ys);
                BuildHeuristic(&al, xs, ys, dst, sc, hval);
            }
            t0 = now_ms(); iters = 0;
            do {
                e_astar += AStar(&al, 0, dst, hval, dist2, prev2);
                iters++; c_astar++;
                t1 = now_ms();
            } while (t1 - t0 < 30 && iters < 50000);
            sum_a += (double)(t1 - t0) / iters;
            if (dist2[dst] != dist[dst]) expand_ok = 0;   /* A* 与朴素结果对拍 */
        }

        rows[s].n = n;
        rows[s].m = m;
        rows[s].t_naive = sum_n / rep;
        rows[s].t_heap  = sum_h / rep;
        rows[s].t_astar = sum_a / rep;
        rows[s].e_naive = (int)(c_naive ? e_naive / c_naive : 0);
        rows[s].e_heap  = (int)(c_heap  ? e_heap  / c_heap  : 0);
        rows[s].e_astar = (int)(c_astar ? e_astar / c_astar : 0);
        rows[s].ok = expand_ok;   /* 三种实现结果必须一致 */
        (void)i;
    }
    return nsz;
}

int SaveBenchCSV(const char *path, const BenchRow *rows, int n) {
    FILE *fp = fopen(path, "w");
    int i;
    if (!fp) return 0;
    fprintf(fp, "n,m,t_naive_ms,t_heap_ms,t_astar_ms,e_naive,e_heap,e_astar\n");
    for (i = 0; i < n; i++) {
        fprintf(fp, "%d,%d,%.4f,%.4f,%.4f,%d,%d,%d\n",
                rows[i].n, rows[i].m, rows[i].t_naive, rows[i].t_heap,
                rows[i].t_astar, rows[i].e_naive, rows[i].e_heap, rows[i].e_astar);
    }
    fclose(fp);
    return n;
}
