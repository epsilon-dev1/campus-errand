#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
校园跑腿任务调度系统 · Web 服务版（终期部署形态）
====================================================
只依赖 Python 3 标准库，不需要 pip 安装任何东西。

    启动：python server.py            (默认 8080 端口)
          python server.py 9000      (指定端口)
    访问：http://本机IP:8080          局域网内任何手机 / 平板 / 电脑都能打开

与 C 语言控制台版共享同一套数据结构与算法（图、Dijkstra、A*、最大堆、
2-opt 顺路规划、顺序表统计），把「单机控制台」升级为「局域网 / 云服务器
上的 HTTP 服务 + 浏览器前端」，这是终期在部署形态上的改进。
"""
import json
import math
import os
import random
import sys
import threading
import time
import webbrowser
import heapq
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse, parse_qs

HERE = os.path.dirname(os.path.abspath(__file__))
DATA_FILE = os.path.join(HERE, "errand_web.json")

# ---------------------------------------------------------------- 校园路网 --
PLACES = [
    ("1号宿舍", 15, 5), ("2号宿舍", 25, -10), ("3号宿舍", 55, 15),
    ("第一食堂", 45, 15), ("第二食堂", 35, 50), ("快递中心", 0, 60),
    ("图书馆", 25, 75), ("教学楼A", 60, 55), ("教学楼B", 80, 80),
    ("校医院", 25, 135), ("北门", 0, 160), ("南门", 85, 170),
]
EDGES = [
    (0, 3, 4), (0, 5, 6), (1, 3, 3), (1, 4, 5), (1, 5, 7),
    (2, 4, 4), (2, 8, 6), (3, 6, 5), (3, 7, 4), (4, 8, 5),
    (4, 6, 7), (5, 7, 8), (5, 10, 10), (6, 7, 3), (6, 9, 6),
    (7, 8, 4), (8, 11, 9), (9, 10, 7), (10, 11, 12),
]
N = len(PLACES)
INF = 999999
TYPES = ["取快递", "带饭", "买药", "其他"]
PUBLISHERS = ["小李", "小王", "小张", "小刘", "小陈", "小赵"]


def build_adj():
    adj = [[] for _ in range(N)]
    for u, v, w in EDGES:
        adj[u].append((v, w))
        adj[v].append((u, w))
    return adj


ADJ = build_adj()


def floyd():
    d = [[0 if i == j else INF for j in range(N)] for i in range(N)]
    for u, v, w in EDGES:
        d[u][v] = d[v][u] = w
    for k in range(N):
        for i in range(N):
            for j in range(N):
                if d[i][k] + d[k][j] < d[i][j]:
                    d[i][j] = d[i][k] + d[k][j]
    return d


DIST = floyd()


def dijkstra(src):
    dist = [INF] * N
    prev = [-1] * N
    dist[src] = 0
    pq = [(0, src)]
    while pq:
        du, u = heapq.heappop(pq)
        if du != dist[u]:
            continue
        for v, w in ADJ[u]:
            nd = du + w
            if nd < dist[v]:
                dist[v] = nd
                prev[v] = u
                heapq.heappush(pq, (nd, v))
    return dist, prev


def path_of(prev, src, dst):
    if prev[dst] == -1 and src != dst:
        return []
    out, cur = [], dst
    while cur != -1:
        out.append(cur)
        if cur == src:
            break
        cur = prev[cur]
    return out[::-1]


# A*：启发值 = s * 欧氏距离，s 取全图 min(w / 欧氏距离)，保证可采纳且一致
def heuristic_scale():
    s = 1e18
    for u, v, w in EDGES:
        dx = PLACES[u][1] - PLACES[v][1]
        dy = PLACES[u][2] - PLACES[v][2]
        e = math.hypot(dx, dy)
        if e > 1e-6:
            s = min(s, w / e)
    return s * 0.999


HSCALE = heuristic_scale()


def astar(src, dst):
    h = [int(HSCALE * math.hypot(PLACES[v][1] - PLACES[dst][1],
                                 PLACES[v][2] - PLACES[dst][2])) for v in range(N)]
    dist = [INF] * N
    prev = [-1] * N
    dist[src] = 0
    pq = [(h[src], 0, src)]
    expanded = 0
    while pq:
        f, g, u = heapq.heappop(pq)
        if g != dist[u]:
            continue
        expanded += 1
        if u == dst:
            break
        for v, w in ADJ[u]:
            nd = g + w
            if nd < dist[v]:
                dist[v] = nd
                prev[v] = u
                heapq.heappush(pq, (nd + h[v], nd, v))
    return dist, prev, expanded


# ---------------------------------------------------------------- 任务状态 --
class State:
    def __init__(self):
        self.tasks = []      # 待接任务（最大堆语义：按优先级取堆顶）
        self.done = []       # 顺序表：已完成
        self.income = 0
        self.next_id = 1
        self.accepted = {}   # 接单后某单的状态（演示用）

    def priority(self, t):
        return t["urgency"] * 100 + t["reward"]

    def sorted_pending(self):
        return sorted(self.tasks, key=lambda t: (-self.priority(t), t["id"]))

    def order(self, uid):
        for t in self.tasks:
            if t["id"] == uid:
                return t
        return None


ST = State()


def save_state():
    with open(DATA_FILE, "w", encoding="utf-8") as f:
        json.dump({"tasks": ST.tasks, "done": ST.done, "income": ST.income,
                   "next_id": ST.next_id}, f, ensure_ascii=False)


def load_state():
    if not os.path.exists(DATA_FILE):
        return
    try:
        with open(DATA_FILE, encoding="utf-8") as f:
            d = json.load(f)
        ST.tasks = d.get("tasks", [])
        ST.done = d.get("done", [])
        ST.income = d.get("income", 0)
        ST.next_id = d.get("next_id", 1)
    except Exception:
        pass


def rand_task():
    f = random.randrange(N)
    t = random.randrange(N - 1)
    if t >= f:
        t += 1
    return {
        "id": ST.next_id,
        "publisher": random.choice(PUBLISHERS),
        "type": random.randrange(4),
        "from": f, "to": t,
        "reward": 2 + random.randrange(10),
        "urgency": 1 + random.randrange(5),
        "deadline": 20 + random.randrange(70),
    }


# ------------------------------------------------------- 多单顺路规划 2-opt --
def route_cost(start, tasks, order):
    pos, t, late, over = start, 0, 0, 0
    for i in order:
        tk = tasks[i]
        t += DIST[pos][tk["from"]] + DIST[tk["from"]][tk["to"]]
        pos = tk["to"]
        if t > tk["deadline"]:
            late += 1
            over += t - tk["deadline"]
    return t + 2 * over, t, late, over


def plan(start, tasks):
    n = len(tasks)
    used = [False] * n
    order, cur, t = [], start, 0
    for _ in range(n):
        best, bs = -1, INF
        for i, tk in enumerate(tasks):
            if used[i]:
                continue
            go = DIST[cur][tk["from"]] + DIST[tk["from"]][tk["to"]]
            arrive = t + go
            score = go + max(0, arrive - tk["deadline"]) * 2
            if score < bs:
                bs, best = score, i
        used[best] = True
        order.append(best)
        t += DIST[cur][tasks[best]["from"]] + DIST[tasks[best]["from"]][tasks[best]["to"]]
        cur = tasks[best]["to"]

    gcost, _, _, _ = route_cost(start, tasks, order)
    cost, tt, lc, ov = gcost, 0, 0, 0
    for _ in range(100):
        improved = False
        for i in range(n - 1):
            for j in range(i + 1, n):
                cand = order[:i] + order[i:j + 1][::-1] + order[j + 1:]
                c2, t2, l2, o2 = route_cost(start, tasks, cand)
                if c2 < cost:
                    order, cost, tt, lc, ov = cand, c2, t2, l2, o2
                    improved = True
        if not improved:
            break
    cost, tt, lc, ov = route_cost(start, tasks, order)
    base = sum(DIST[start][tk["from"]] + DIST[tk["from"]][tk["to"]] + DIST[tk["to"]][start]
               for tk in tasks)
    return {"order": order, "total_time": tt, "baseline": base, "saved": base - tt,
            "late": lc, "over": ov, "cost": cost, "greedy_cost": gcost}


# -------------------------------------------------------------- 基准测试 ----
def bench():
    """与 C 版同一套生成规则：随机坐标 + 距离成比例的边权，m = 4n。"""
    rows = []
    for n in (12, 100, 500, 2000):
        xs = [random.randrange(1000) for _ in range(n)]
        ys = [random.randrange(1000) for _ in range(n)]
        eu, ev, ew = [], [], []
        for i in range(1, n):
            p = random.randrange(i)
            w = int(math.hypot(xs[i] - xs[p], ys[i] - ys[p]) * 0.05) + 1 + random.randrange(3)
            eu.append(i); ev.append(p); ew.append(w)
        while len(eu) < 4 * n:
            u, v = random.randrange(n), random.randrange(n)
            if u == v:
                continue
            w = int(math.hypot(xs[u] - xs[v], ys[u] - ys[v]) * 0.05) + 1 + random.randrange(3)
            eu.append(u); ev.append(v); ew.append(w)
        adj = [[] for _ in range(n)]
        for u, v, w in zip(eu, ev, ew):
            adj[u].append((v, w)); adj[v].append((u, w))

        t0 = time.perf_counter()
        # 朴素 O(n^2)
        dist = [INF] * n; vis = [False] * n; dist[0] = 0; exp_naive = 0
        for _ in range(n):
            u, b = -1, INF
            for i in range(n):
                if not vis[i] and dist[i] < b:
                    b, u = dist[i], i
            if u < 0:
                break
            vis[u] = True; exp_naive += 1
            for v, w in adj[u]:
                if not vis[v] and dist[u] + w < dist[v]:
                    dist[v] = dist[u] + w
        t1 = time.perf_counter()

        # 堆优化
        dist2 = [INF] * n; dist2[0] = 0; exp_heap = 0
        pq = [(0, 0)]
        while pq:
            du, u = heapq.heappop(pq)
            if du != dist2[u]:
                continue
            exp_heap += 1
            for v, w in adj[u]:
                if du + w < dist2[v]:
                    dist2[v] = du + w
                    heapq.heappush(pq, (du + w, v))
        t2 = time.perf_counter()

        # A*
        dst = n - 1
        s = 1e18
        for u, v, w in zip(eu, ev, ew):
            e = math.hypot(xs[u] - xs[v], ys[u] - ys[v])
            if e > 1e-6:
                s = min(s, w / e)
        s *= 0.999
        h = [int(s * math.hypot(xs[v] - xs[dst], ys[v] - ys[dst])) for v in range(n)]
        d3 = [INF] * n; d3[0] = 0; exp_astar = 0
        pq = [(h[0], 0, 0)]
        while pq:
            f, g, u = heapq.heappop(pq)
            if g != d3[u]:
                continue
            exp_astar += 1
            if u == dst:
                break
            for v, w in adj[u]:
                if g + w < d3[v]:
                    d3[v] = g + w
                    heapq.heappush(pq, (g + w + h[v], g + w, v))
        t3 = time.perf_counter()
        rows.append({
            "n": n, "m": len(eu),
            "t_naive": round((t1 - t0) * 1000, 2),
            "t_heap": round((t2 - t1) * 1000, 2),
            "t_astar": round((t3 - t2) * 1000, 2),
            "e_naive": exp_naive, "e_heap": exp_heap, "e_astar": exp_astar,
            "ok": dist[dst] == dist2[dst] == d3[dst],
        })
    return rows


# ------------------------------------------------------------------- HTTP --
class Handler(BaseHTTPRequestHandler):
    server_version = "CampusErrand/2.0"

    def log_message(self, fmt, *args):
        sys.stderr.write("%s %s\n" % (self.address_string(), fmt % args))

    def _send(self, code, body, ctype="application/json; charset=utf-8"):
        if isinstance(body, (dict, list)):
            body = json.dumps(body, ensure_ascii=False).encode("utf-8")
        elif isinstance(body, str):
            body = body.encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def _body(self):
        ln = int(self.headers.get("Content-Length") or 0)
        if not ln:
            return {}
        try:
            return json.loads(self.rfile.read(ln).decode("utf-8"))
        except Exception:
            return {}

    def do_GET(self):
        u = urlparse(self.path)
        if u.path in ("/", "/index.html"):
            with open(os.path.join(HERE, "index.html"), encoding="utf-8") as f:
                return self._send(200, f.read(), "text/html; charset=utf-8")
        if u.path == "/api/state":
            return self._send(200, self.state_payload())
        if u.path == "/api/route":
            q = parse_qs(u.query)
            a, b = int(q.get("from", ["0"])[0]), int(q.get("to", ["0"])[0])
            d, p = dijkstra(a)
            _, _, exp = astar(a, b)
            path = path_of(p, a, b)
            return self._send(200, {"from": a, "to": b, "dist": d[b], "path": path,
                                    "expanded_astar": exp})
        if u.path == "/api/bench":
            return self._send(200, {"rows": bench()})
        return self._send(404, {"error": "not found"})

    def do_POST(self):
        u = urlparse(self.path)
        b = self._body()

        if u.path == "/api/random":
            n = max(1, min(50, int(b.get("n", 10))))
            added = []
            for _ in range(n):
                t = rand_task()
                ST.next_id += 1
                ST.tasks.append(t)
                added.append(t)
            save_state()
            return self._send(200, {"added": len(added), **self.state_payload()})

        if u.path == "/api/publish":
            t = {
                "id": ST.next_id,
                "publisher": str(b.get("publisher", "匿名"))[:8] or "匿名",
                "type": int(b.get("type", 0)) % 4,
                "from": int(b.get("from", 0)) % N,
                "to": int(b.get("to", 1)) % N,
                "reward": max(1, min(99, int(b.get("reward", 5)))),
                "urgency": max(1, min(5, int(b.get("urgency", 3)))),
                "deadline": max(5, min(180, int(b.get("deadline", 30)))),
            }
            if t["from"] == t["to"]:
                t["to"] = (t["to"] + 1) % N
            ST.next_id += 1
            ST.tasks.append(t)
            save_state()
            return self._send(200, {"task": t, **self.state_payload()})

        if u.path == "/api/accept":
            uid = int(b.get("id", -1))
            d0, p0 = dijkstra(int(b.get("start", 0)))
            tk = ST.order(uid)
            if not tk:
                return self._send(404, {"error": "任务不存在"})
            # 用 A* 再做一次，对比扩展节点数
            d1, p1, exp = astar(int(b.get("start", 0)), tk["from"])
            path = path_of(p1, int(b.get("start", 0)), tk["from"])
            ST.tasks.remove(tk)
            tk2 = dict(tk)
            tk2["arrived"] = d1[tk["from"]] + DIST[tk["from"]][tk["to"]]
            ST.done.append(tk2)
            ST.income += tk["reward"]
            save_state()
            return self._send(200, {"task": tk2, "path": path,
                                    "pickup": d1[tk["from"]], "total": tk2["arrived"],
                                    "expanded_astar": exp,
                                    **self.state_payload()})

        if u.path == "/api/plan":
            start = int(b.get("start", 0)) % N
            k = max(1, min(8, int(b.get("k", 4))))
            tasks = ST.sorted_pending()[:k]
            if not tasks:
                return self._send(400, {"error": "待接队列为空"})
            r = plan(start, tasks)
            legs = []
            pos, t = start, 0
            for idx in r["order"]:
                tk = tasks[idx]
                t += DIST[pos][tk["from"]] + DIST[tk["from"]][tk["to"]]
                legs.append({
                    "task": tk, "arrive": t,
                    "slack": tk["deadline"] - t,
                    "leg": path_of(dijkstra(pos)[1], pos, tk["from"]) + path_of(dijkstra(tk["from"])[1], tk["from"], tk["to"])[1:],
                    "dist": DIST[pos][tk["from"]] + DIST[tk["from"]][tk["to"]],
                })
                pos = tk["to"]
            r["legs"] = legs
            r["start"] = start
            return self._send(200, r)

        if u.path == "/api/reset":
            ST.tasks, ST.done, ST.income, ST.next_id = [], [], 0, 1
            save_state()
            return self._send(200, self.state_payload())

        return self._send(404, {"error": "not found"})

    def state_payload(self):
        pend = ST.sorted_pending()
        return {
            "places": [{"id": i, "name": p[0], "x": p[1], "y": p[2]} for i, p in enumerate(PLACES)],
            "edges": [{"u": u, "v": v, "w": w} for u, v, w in EDGES],
            "tasks": [dict(t, priority=ST.priority(t)) for t in pend],
            "done": ST.done,
            "types": TYPES,
            "income": ST.income,
            "heapTop": ST.priority(pend[0]) if pend else 0,
            "next_id": ST.next_id,
        }


def main():
    port = 8080
    for a in sys.argv[1:]:
        if a.isdigit():
            port = int(a)
    open_browser = "--open" in sys.argv
    load_state()
    srv = ThreadingHTTPServer(("0.0.0.0", port), Handler)
    print("校园跑腿任务调度系统 · Web 服务版")
    print("  本机访问： http://127.0.0.1:%d" % port)
    print("  局域网访问：http://<本机IP>:%d" % port)
    print("  Ctrl+C 停止")
    if open_browser:
        threading.Timer(0.6, lambda: webbrowser.open("http://127.0.0.1:%d/" % port)).start()
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        print("\n已停止")


if __name__ == "__main__":
    main()
