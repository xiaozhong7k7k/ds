/* ============================================================
 * D 关 W1-3（进阶）：Dijkstra 的堆优化版
 *
 * 【今天只练这个】
 *   基础版每轮用 for 扫描所有未确定的点，找出 dist 最小的 u，是 O(V^2)。
 *   这一版把「找最小」换成小根堆，堆里放 (dist, 顶点)：
 *     pop 出当前最小的一条记录 (d, u)；
 *     如果 d != dist[u]（或 u 已经确定），这是旧记录，跳过；
 *     否则用 u 的出边松弛，松弛成功就 push (新 dist, 邻点)。
 *   这里不做 decrease-key，所以同一个点可能进堆多次；旧记录靠弹出时
 *   和当前 dist[u] 比较来淘汰。这套做法常叫「懒删除」。
 *
 * 【结构体（延续王卓的 VNode / ArcNode）】
 *   - ALGraph 管整张图：顶点数组 + 顶点数 + 弧数。
 *     算法要用顶点总数，销毁要遍历顶点数组，所以放在一起。
 *   - VNode 管一个顶点：data 是自己的信息，firstarc 是所有出边的头。
 *     顶点编号就是顶点数组下标，取 u 的出边就是 vertices[u].firstarc。
 *   - ArcNode 管一条弧：adjvex 是终点，weight 是边权，nextarc 是同一起点
 *     的下一条弧。起点不用存——它在 vertices[u] 的链上，起点自然是 u。
 *   - 图 → 顶点 → 弧 分三层，遍历时一层只拿一层的东西。
 *   - 顶点数组用 malloc：顶点数 n 运行时才知道。arcnum 只是记账。
 *
 * 【堆的两个结构体为什么要这样定义】
 *   - HeapNode 管堆里的「一条记录」：dist 是当时的距离，v 是顶点编号。
 *     二者必须一起存：只存顶点的话，dist[v] 后来变小了，堆里旧顺序就错了。
 *   - MinHeap 管整个小根堆：a 是堆数组，n 是当前元素个数，cap 是容量。
 *     堆数组由 malloc 得到，因为大小由边的数量和运行时的图决定；
 *     堆里可能有同一顶点的多条记录，所以 n 可能大于顶点数。
 *   - 顶点编号在 HeapNode 的 v 里，和 ArcNode 的 adjvex 一样，都是
 *     顶点数组的下标；三者用的是同一套 0 .. n-1 编号。
 *
 * 【表示法】
 *   - 有向带权图；add_edge(g, u, v, w) 只存 u→v 一条弧。
 *   - 顶点编号 0 .. n-1；邻接表头插；允许重边、自环。
 *   - 不允许负权：add_edge 对 w < 0 返回 0。
 *   - 小根堆只按 dist 比较；dist 相同谁先出堆都行。
 *
 * 【下标 / 参数】
 *   - minheap_init(h, cap)：cap 必须大于 0；成功返回 1。
 *   - minheap_push(h, d, v)：把 (d, v) 压入；堆满返回 0。
 *   - minheap_pop(h, &d, &v)：弹出最小记录，写入 *d、*v；
 *     空堆返回 0。
 *   - minheap_free(h)：释放堆数组并清零；h 为 NULL 也安全。
 *   - dijkstra_heap(g, src, dist)：
 *       src 在 [0, n)，dist 由调用方分配，长度至少 n。
 *
 * 【返回值】
 *   dijkstra_heap 成功返回 1，并把 dist[0..n-1] 填好；
 *   不可达写 INF；g/dist 为 NULL、src 越界、分配失败返回 0。
 *   返回 1 只表示算完了，不表示每个点都可达。
 *
 * 【所有权】
 *   - 图归 algraph_destroy 释放。
 *   - dist 是调用方的，dijkstra_heap 不 free、不替换。
 *   - used 和 MinHeap 里的数组由 dijkstra_heap 自己申请，成功或失败
 *     返回前都必须释放；尤其别忘了失败分支也要 free 已经申请的东西。
 *
 * 【容量 / 旧记录】
 *   - 不做 decrease-key，所以松弛成功一次就 push 一条新记录，旧记录
 *     仍留在堆里，等它被 pop 出来时跳过。
 *   - 每条弧最多造成一次成功松弛，再加源点那一条，一共最多
 *     arcnum + 1 条记录；minheap_init 的 cap 给 g->arcnum + 1 一定够。
 *   - 不要把堆容量写成 n：堆里可能有超过 n 条记录。
 *
 * 【老坑预警】
 *   1. 堆里放的是 (距离, 点)，不是只有点。
 *   2. pop 出来的 u 不一定还有效：先跳过 used[u] 或 d != dist[u] 的记录。
 *   3. 只有松弛成功（nd < dist[v]）才 push，没变小不要 push。
 *   4. 源点也要先 push (0, src)，否则循环一开始就是空堆。
 *   5. 堆空之后，dist 仍是 INF 的点就是不可达，不要为它们补 0。
 *   6. 用 minheap_free 释放；别自己 free(a) 以后又交给函数。
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INF 0x3f3f3f3f

typedef struct ArcNode {
    int adjvex;                 /* 这条弧指向的顶点编号 */
    int weight;                 /* 这条弧的权值 */
    struct ArcNode *nextarc;    /* 同一个出发点下的下一条弧 */
} ArcNode;

typedef struct VNode {
    int data;                   /* 顶点数据，这里就等于编号 */
    ArcNode *firstarc;          /* 第一条以它为起点的弧 */
} VNode;

typedef struct {
    VNode *vertices;            /* 顶点数组，malloc 了 vexnum 个 */
    int vexnum;                 /* 顶点数 */
    int arcnum;                 /* 已经加入的弧数 */
} ALGraph;

typedef struct {
    int dist;                   /* 入堆时的距离快照 */
    int v;                      /* 顶点编号 */
} HeapNode;

typedef struct {
    HeapNode *a;                /* 小根堆数组，malloc 了 cap 个 */
    int n;                      /* 当前堆里的记录数 */
    int cap;                    /* 容量 */
} MinHeap;

ALGraph *algraph_create(int n);
int      algraph_add_edge(ALGraph *g, int u, int v, int w);
void     algraph_destroy(ALGraph *g);

int     dijkstra_heap(const ALGraph *g, int src, int *dist);

/* ==================== 已经写好：图 ==================== */

ALGraph *algraph_create(int n)
{
    if (n <= 0) return NULL;

    ALGraph *g = malloc(sizeof(ALGraph));
    if (g == NULL) return NULL;

    g->vertices = calloc((size_t)n, sizeof(VNode));
    if (g->vertices == NULL) {
        free(g);
        return NULL;
    }

    g->vexnum = n;
    g->arcnum = 0;
    for (int i = 0; i < n; i++) {
        g->vertices[i].data = i;
        g->vertices[i].firstarc = NULL;
    }
    return g;
}

int algraph_add_edge(ALGraph *g, int u, int v, int w)
{
    if (g == NULL) return 0;
    if (u < 0 || u >= g->vexnum || v < 0 || v >= g->vexnum) return 0;
    if (w < 0) return 0;

    ArcNode *a = malloc(sizeof(ArcNode));
    if (a == NULL) return 0;

    a->adjvex = v;
    a->weight = w;
    a->nextarc = g->vertices[u].firstarc;
    g->vertices[u].firstarc = a;
    g->arcnum++;
    return 1;
}

void algraph_destroy(ALGraph *g)
{
    if (g == NULL) return;

    for (int i = 0; i < g->vexnum; i++) {
        ArcNode *a = g->vertices[i].firstarc;
        while (a != NULL) {
            ArcNode *next = a->nextarc;
            free(a);
            a = next;
        }
    }
    free(g->vertices);
    free(g);
}

/* ==================== 已经写好：小根堆 ==================== */

static void heap_swap(HeapNode *x, HeapNode *y)
{
    HeapNode t = *x;
    *x = *y;
    *y = t;
}

static void minheap_sift_up(MinHeap *h, int i)
{
    while (i > 0) {
        int p = (i - 1) / 2;
        if (h->a[i].dist >= h->a[p].dist) break;
        heap_swap(&h->a[i], &h->a[p]);
        i = p;
    }
}

static void minheap_sift_down(MinHeap *h, int i)
{
    for (;;) {
        int l = 2 * i + 1;
        int r = 2 * i + 2;
        int m = i;

        if (l < h->n && h->a[l].dist < h->a[m].dist) m = l;
        if (r < h->n && h->a[r].dist < h->a[m].dist) m = r;
        if (m == i) break;

        heap_swap(&h->a[i], &h->a[m]);
        i = m;
    }
}

int minheap_init(MinHeap *h, int cap)
{
    if (h == NULL || cap <= 0) return 0;

    h->a = malloc((size_t)cap * sizeof(HeapNode));
    if (h->a == NULL) {
        h->n = 0;
        h->cap = 0;
        return 0;
    }
    h->n = 0;
    h->cap = cap;
    return 1;
}

int minheap_push(MinHeap *h, int d, int v)//插入用sift_up
{
    if (h == NULL || h->a == NULL || h->n >= h->cap) return 0;

    int i = h->n;
    h->a[i].dist = d;
    h->a[i].v = v;
    h->n++;
    minheap_sift_up(h, i);
    return 1;
}

int minheap_pop(MinHeap *h, int *d, int *v)//弹出用sift_down
{
    if (h == NULL || h->a == NULL || d == NULL || v == NULL) return 0;
    if (h->n <= 0) return 0;

    *d = h->a[0].dist;
    *v = h->a[0].v;
    h->n--;
    if (h->n > 0) {
        h->a[0] = h->a[h->n];
        minheap_sift_down(h, 0);
    }
    return 1;
}

void minheap_free(MinHeap *h)
{
    if (h == NULL) return;
    free(h->a);
    h->a = NULL;
    h->n = 0;
    h->cap = 0;
}

/* ==================== 你要写的 1 个函数 ==================== */

int dijkstra_heap(const ALGraph *g, int src, int *dist)
{
    if(g == NULL || src < 0 || src >= g->vexnum || dist == NULL){return 0;}

    int *used = calloc(g->vexnum,sizeof(int));
    if(used == NULL){return 0;}

    MinHeap *H = malloc(sizeof(MinHeap));
    if(H == NULL){free(used); return 0;}
    if(!minheap_init(H,(g->arcnum+1))){free(used); free(H); return 0;}

    // H->a = calloc(H->cap,sizeof(HeapNode));
    // if(H->a == NULL){free(H); free(used); return 0;}

    for(int i = 0; i < g->vexnum; ++i){
        dist[i] = INF;
    }
    dist[src] = 0;

    minheap_push(H,0,src);

    int d, u;
    while (minheap_pop(H, &d, &u)) {
        if (used[u] || d != dist[u]) continue;
        used[u] = 1;

        for (ArcNode *e = g->vertices[u].firstarc; e != NULL; e = e->nextarc) {
            int v = e->adjvex;
            int nd = dist[u] + e->weight;
            if (nd < dist[v]) {
                dist[v] = nd;
                minheap_push(H, nd, v);
            }
        }
    }

    free(used);
    free(H->a);
    free(H);
    return 1;
}

/* ==================== 测试（不要改） ==================== */

static int fails = 0;
#define CHECK(cond, msg) do { \
    if (cond) printf("  \xE2\x9C\x85 %s\n", msg); \
    else { printf("  \xE2\x9D\x8C %s\n", msg); fails++; } \
} while (0)

static void test_heap(void)
{
    printf("[1] 小根堆底层：按 dist 比较的 pair\n");
    MinHeap h;
    CHECK(minheap_init(&h, 4) == 1, "init(cap=4) 成功");
    CHECK(minheap_push(&h, 5, 5) == 1, "push (5,5)");
    CHECK(minheap_push(&h, 2, 2) == 1, "push (2,2)");
    CHECK(minheap_push(&h, 2, 1) == 1, "push (2,1)");
    CHECK(minheap_push(&h, 7, 7) == 1, "push (7,7)");
    CHECK(minheap_push(&h, 1, 9) == 0, "堆满：push 返回 0");

    int d = -1, v = -1;
    CHECK(minheap_pop(&h, &d, &v) == 1 && d == 2, "pop 出 2");
    CHECK(minheap_pop(&h, &d, &v) == 1 && d == 2, "pop 出 2");
    CHECK(minheap_pop(&h, &d, &v) == 1 && d == 5 && v == 5, "pop (5,5)");
    CHECK(minheap_pop(&h, &d, &v) == 1 && d == 7 && v == 7, "pop (7,7)");
    CHECK(minheap_pop(&h, &d, &v) == 0, "空堆 pop 返回 0");
    minheap_free(&h);
}

static void test_graph(void)
{
    printf("[2] 带权邻接表：建图 / 加边\n");
    CHECK(algraph_create(0) == NULL, "n=0 → NULL");
    CHECK(algraph_create(-2) == NULL, "n<0 → NULL");

    ALGraph *g = algraph_create(2);
    CHECK(g != NULL && g->vexnum == 2 && g->arcnum == 0, "n=2：空图");
    if (g == NULL) return;

    CHECK(algraph_add_edge(g, 0, 2, 1) == 0, "v>=n → 0");
    CHECK(algraph_add_edge(g, 0, 1, -1) == 0, "负权 → 0");
    CHECK(algraph_add_edge(g, 0, 1, 5) == 1, "0→1(5) 加成功");
    CHECK(g->arcnum == 1, "arcnum 变成 1");
    algraph_destroy(g);
    algraph_destroy(NULL);
    CHECK(1, "destroy(NULL) 安全");
}

static void test_basic(void)
{
    printf("[3] 基础图\n");
    ALGraph *g = algraph_create(5);
    if (g == NULL) { CHECK(0, "create 失败"); return; }
    algraph_add_edge(g, 0, 1, 2);
    algraph_add_edge(g, 0, 2, 8);
    algraph_add_edge(g, 1, 2, 1);
    algraph_add_edge(g, 1, 3, 7);
    algraph_add_edge(g, 2, 3, 3);
    algraph_add_edge(g, 2, 4, 6);
    algraph_add_edge(g, 3, 4, 2);

    int dist[5] = {-1, -1, -1, -1, -1};
    CHECK(dijkstra_heap(g, 0, dist) == 1, "返回 1");
    CHECK(dist[0] == 0 && dist[1] == 2 && dist[2] == 3 &&
          dist[3] == 6 && dist[4] == 8,
          "dist = 0 2 3 6 8");
    algraph_destroy(g);
}

static void test_many_entries(void)
{
    printf("[4] 旧记录 / 堆容量：可能超过顶点数\n");
    ALGraph *g = algraph_create(6);
    if (g == NULL) { CHECK(0, "create 失败"); return; }
    algraph_add_edge(g, 0, 1, 1);
    algraph_add_edge(g, 0, 2, 100);
    algraph_add_edge(g, 0, 3, 100);
    algraph_add_edge(g, 0, 4, 100);
    algraph_add_edge(g, 0, 5, 100);
    algraph_add_edge(g, 1, 2, 1);
    algraph_add_edge(g, 1, 3, 2);
    algraph_add_edge(g, 1, 4, 3);
    algraph_add_edge(g, 1, 5, 4);
    algraph_add_edge(g, 2, 5, 1);

    int dist[6] = {-1, -1, -1, -1, -1, -1};
    CHECK(dijkstra_heap(g, 0, dist) == 1, "返回 1");
    CHECK(dist[0] == 0 && dist[1] == 1 && dist[2] == 2 &&
          dist[3] == 3 && dist[4] == 4 && dist[5] == 3,
          "dist = 0 1 2 3 4 3（0→1→2→5 更短）");
    algraph_destroy(g);
}

static void test_source_and_cycle(void)
{
    printf("[5] 源点不是 0，且图里有环\n");
    ALGraph *g = algraph_create(4);
    if (g == NULL) { CHECK(0, "create 失败"); return; }
    algraph_add_edge(g, 0, 2, 5);
    algraph_add_edge(g, 2, 3, 1);
    algraph_add_edge(g, 1, 0, 2);
    algraph_add_edge(g, 1, 3, 100);
    algraph_add_edge(g, 2, 1, 4);

    int dist[4] = {-1, -1, -1, -1};
    CHECK(dijkstra_heap(g, 1, dist) == 1, "src=1 返回 1");
    CHECK(dist[0] == 2 && dist[1] == 0 && dist[2] == 7 && dist[3] == 8,
          "dist = 2 0 7 8");
    algraph_destroy(g);
}

static void test_edges(void)
{
    printf("[6] 单点 / 不可达 / 0 权 / 重边 / 自环 / 有向\n");

    ALGraph *g = algraph_create(1);
    int one[1] = {-1};
    CHECK(g != NULL && dijkstra_heap(g, 0, one) == 1 && one[0] == 0,
          "单点：dist[0] = 0");
    algraph_destroy(g);

    g = algraph_create(2);
    int d2[2] = {-1, -1};
    CHECK(dijkstra_heap(g, 0, d2) == 1 && d2[0] == 0 && d2[1] == INF,
          "2 点无边：另一个点保持 INF");
    algraph_destroy(g);

    g = algraph_create(3);
    if (g == NULL) { CHECK(0, "create 失败"); return; }
    algraph_add_edge(g, 0, 1, 0);
    algraph_add_edge(g, 1, 2, 0);
    algraph_add_edge(g, 0, 2, 5);
    int d3[3] = {-1, -1, -1};
    CHECK(dijkstra_heap(g, 0, d3) == 1 &&
          d3[0] == 0 && d3[1] == 0 && d3[2] == 0,
          "0 权边继续松弛");
    algraph_destroy(g);

    g = algraph_create(2);
    if (g == NULL) { CHECK(0, "create 失败"); return; }
    algraph_add_edge(g, 0, 1, 9);
    algraph_add_edge(g, 0, 1, 4);
    algraph_add_edge(g, 0, 0, 3);
    int d4[2] = {-1, -1};
    CHECK(dijkstra_heap(g, 0, d4) == 1 &&
          d4[0] == 0 && d4[1] == 4,
          "重边取 4，自环不改变 dist");
    algraph_destroy(g);

    g = algraph_create(2);
    if (g == NULL) { CHECK(0, "create 失败"); return; }
    algraph_add_edge(g, 0, 1, 5);
    int d5[2] = {-1, -1};
    CHECK(dijkstra_heap(g, 1, d5) == 1 &&
          d5[0] == INF && d5[1] == 0,
          "有向图：1 不能反向走到 0");
    algraph_destroy(g);
}

static void test_invalid(void)
{
    printf("[7] 非法参数\n");
    ALGraph *g = algraph_create(3);
    if (g == NULL) { CHECK(0, "create 失败"); return; }
    int dist[3] = {0, 0, 0};

    CHECK(dijkstra_heap(NULL, 0, dist) == 0, "g==NULL → 0");
    CHECK(dijkstra_heap(g, -1, dist) == 0, "src<0 → 0");
    CHECK(dijkstra_heap(g, 3, dist) == 0, "src>=n → 0");
    CHECK(dijkstra_heap(g, 0, NULL) == 0, "dist==NULL → 0");
    algraph_destroy(g);
}

static void test_big(void)
{
    printf("[8] 1000 个点的链\n");
    ALGraph *g = algraph_create(1000);
    if (g == NULL) { CHECK(0, "create 失败"); return; }
    for (int i = 0; i < 999; i++) algraph_add_edge(g, i, i + 1, 1);

    static int dist[1000];
    int ret = dijkstra_heap(g, 0, dist);
    CHECK(ret == 1, "返回 1");
    int ok = (ret == 1);
    for (int i = 0; i < 1000 && ok; i++) {
        if (dist[i] != i) ok = 0;
    }
    CHECK(ok, "dist[i] == i");
    algraph_destroy(g);
}

int main(void)
{
    printf("=== D 关 W1-3（进阶）：Dijkstra 堆优化 ===\n\n");
    test_heap();
    printf("\n");
    test_graph();
    printf("\n");
    test_basic();
    printf("\n");
    test_many_entries();
    printf("\n");
    test_source_and_cycle();
    printf("\n");
    test_edges();
    printf("\n");
    test_invalid();
    printf("\n");
    test_big();
    printf("\n");
    if (fails == 0) printf("\xE2\x9C\x85 全部通过\n");
    else printf("\xE2\x9D\x8C 失败 %d 条\n", fails);
    return fails ? 1 : 0;
}
