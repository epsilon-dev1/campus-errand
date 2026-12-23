/* ==========================================================================
 * graph.c —— 图的邻接矩阵实现与 Dijkstra 最短路径
 *
 * 说明：本文件只负责“数据结构与算法”，所有界面输出都交给 ui.c / main.c。
 *       因此原先的 PrintMap / PrintPath 已移除，改为提供 BuildPath()
 *       把路径交给上层渲染（便于用彩色时间轴展示）。
 * ========================================================================== */
#include "graph.h"

#include <string.h>

/* 初始化：对角线为 0，其余为 INF（无道路） */
void InitGraph(Graph *g) {
    int i, j;
    g->node_count = 0;
    for (i = 0; i < MAX_NODES; i++)
        for (j = 0; j < MAX_NODES; j++)
            g->adj[i][j] = (i == j) ? 0 : INF;
}

/* 新增地点，返回其编号；已满返回 -1 */
int AddPlace(Graph *g, const char *name) {
    int id;
    if (g->node_count >= MAX_NODES) return -1;
    id = g->node_count++;
    g->places[id].id = id;
    strncpy(g->places[id].name, name, 29);
    g->places[id].name[29] = '\0';
    return id;
}

/* 加一条无向边：邻接矩阵必须对称 */
void AddEdge(Graph *g, int u, int v, int weight) {
    if (u < 0 || v < 0 || u >= g->node_count || v >= g->node_count) return;
    if (weight <= 0) return;
    g->adj[u][v] = weight;
    g->adj[v][u] = weight;
}

/* 标准 Dijkstra，时间 O(n^2)，空间 O(n)
 * 三步：①未访问中选 dist 最小者 u  ②visited[u]=1 定局  ③对 u 的出边松弛 */
void Dijkstra(Graph *g, int start, int dist[], int prev[]) {
    int visited[MAX_NODES];
    int i, j, k;
    for (i = 0; i < MAX_NODES; i++) visited[i] = 0;
    for (i = 0; i < g->node_count; i++) {
        dist[i] = INF;
        prev[i] = -1;
    }
    dist[start] = 0;

    for (k = 0; k < g->node_count; k++) {
        int u = -1, min = INF;
        for (j = 0; j < g->node_count; j++)                 /* ① 选点 */
            if (!visited[j] && dist[j] < min) { min = dist[j]; u = j; }
        if (u == -1) break;                                 /* 剩余节点不可达 */
        visited[u] = 1;                                     /* ② 定局 */

        for (j = 0; j < g->node_count; j++) {               /* ③ 松弛 */
            if (!visited[j] && g->adj[u][j] != INF) {
                if (dist[u] + g->adj[u][j] < dist[j]) {
                    dist[j] = dist[u] + g->adj[u][j];
                    prev[j] = u;
                }
            }
        }
    }
}

/* 由前驱数组回溯路径：prev[end] -> ... -> start，再反转 */
int BuildPath(Graph *g, int prev[], int start, int end, int path[]) {
    int stack[MAX_NODES];
    int top = 0, n = 0, cur = end;
    (void)g;
    if (start == end) { path[0] = start; return 1; }
    if (prev[end] == -1) return 0;                 /* 不可达 */
    while (cur != -1 && top < MAX_NODES) {
        stack[top++] = cur;
        if (cur == start) break;
        cur = prev[cur];
    }
    if (top == 0 || stack[top - 1] != start) return 0;
    while (top > 0) path[n++] = stack[--top];
    return n;
}

int FindPlaceByName(Graph *g, const char *name) {
    int i;
    for (i = 0; i < g->node_count; i++)
        if (strcmp(g->places[i].name, name) == 0) return i;
    return -1;
}

int Degree(Graph *g, int v) {
    int j, d = 0;
    for (j = 0; j < g->node_count; j++)
        if (j != v && g->adj[v][j] != INF) d++;
    return d;
}

int EdgeCount(Graph *g) {
    int i, j, c = 0;
    for (i = 0; i < g->node_count; i++)
        for (j = i + 1; j < g->node_count; j++)
            if (g->adj[i][j] != INF) c++;
    return c;
}
