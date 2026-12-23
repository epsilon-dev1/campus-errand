/* ==========================================================================
 * task.c —— 最大堆（优先队列）实现
 *
 * 上浮 Up  ：插入时用，新元素从数组末尾向上冒泡      —— O(log n)
 * 下沉 Down：取顶时用，末尾元素补到根后向下沉        —— O(log n)
 * 取堆顶   ：data[0] 即当前优先级最高的任务          —— O(1)
 * ========================================================================== */
#include "task.h"

/* 优先级分数：紧急度权重更高 */
int Priority(Task t) {
    return t.urgency * 100 + t.reward;
}

void InitHeap(TaskHeap *h) {
    h->size = 0;
}

int HeapEmpty(TaskHeap *h) {
    return h->size == 0;
}

int HeapFull(TaskHeap *h) {
    return h->size >= MAX_TASKS;
}

static void Swap(Task *a, Task *b) {
    Task t = *a; *a = *b; *b = t;
}

/* 上浮：与父节点 (i-1)/2 比较 */
static void Up(TaskHeap *h, int i) {
    while (i > 0) {
        int p = (i - 1) / 2;
        if (Priority(h->data[i]) > Priority(h->data[p])) {
            Swap(&h->data[i], &h->data[p]);
            i = p;
        } else break;
    }
}

/* 下沉：与较大的孩子 2i+1 / 2i+2 交换 */
static void Down(TaskHeap *h, int i) {
    while (1) {
        int l = 2 * i + 1, r = 2 * i + 2, best = i;
        if (l < h->size && Priority(h->data[l]) > Priority(h->data[best])) best = l;
        if (r < h->size && Priority(h->data[r]) > Priority(h->data[best])) best = r;
        if (best == i) break;
        Swap(&h->data[i], &h->data[best]);
        i = best;
    }
}

void HeapPush(TaskHeap *h, Task t) {
    if (h->size >= MAX_TASKS) return;   /* 满了由调用方提示 */
    h->data[h->size] = t;
    Up(h, h->size);
    h->size++;
}

int HeapPop(TaskHeap *h, Task *t) {
    if (h->size == 0) return 0;
    *t = h->data[0];
    h->data[0] = h->data[h->size - 1];
    h->size--;
    Down(h, 0);
    return 1;
}

const char *TaskTypeName(TaskType t) {
    switch (t) {
        case TASK_EXPRESS:  return "取快递";
        case TASK_FOOD:     return "带饭";
        case TASK_MEDICINE: return "买药";
        default:            return "其他";
    }
}
