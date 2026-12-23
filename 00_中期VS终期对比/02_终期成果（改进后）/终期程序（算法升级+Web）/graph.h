/* ==========================================================================
 * graph.h —— 校园路网：图的邻接矩阵表示 + Dijkstra 最短路径
 * ========================================================================== */
#ifndef GRAPH_H
#define GRAPH_H

#define MAX_NODES 20
#define INF 999999

/* 校园地点 */
typedef struct {
    int  id;
    char name[30];
} Place;

/* 邻接矩阵图 */
typedef struct {
    int   adj[MAX_NODES][MAX_NODES];  /* 边权（步行分钟），INF 表示无直达道路 */
    int   node_count;
    Place places[MAX_NODES];
} Graph;

void InitGraph(Graph *g);
int  AddPlace(Graph *g, const char *name);
void AddEdge(Graph *g, int u, int v, int weight);

/* 单源最短路：dist[] 存最短时间，prev[] 存前驱（用于回溯路径） */
void Dijkstra(Graph *g, int start, int dist[], int prev[]);

/* 由 prev[] 回溯出 start→end 的完整路径，返回途经节点数；不可达返回 0 */
int  BuildPath(Graph *g, int prev[], int start, int end, int path[]);

/* 按名字查地点编号，找不到返回 -1 */
int  FindPlaceByName(Graph *g, const char *name);

/* 节点度数：与该地点直接相连的道路条数 */
int  Degree(Graph *g, int v);

/* 道路总条数（无向边按 1 条计） */
int  EdgeCount(Graph *g);

#endif /* GRAPH_H */
