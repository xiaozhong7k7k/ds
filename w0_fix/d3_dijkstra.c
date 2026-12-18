/* ============================================================
 * D 关 W1-3：Dijkstra 最短路径（第一版）
 *
 * 【这次练的】
 *   有向带权图，求源点 src 到每个点的最短距离。
 *   这一版只写基础版 dijkstra：每轮从还没确定的点里选出
 *   dist 最小的点，再用它的出边做松弛；先不用堆。
 *   注意：D 关的 Dijkstra 验收包含「会写堆优化版」。堆优化版
 *   等这一版全绿后再加，不一次全塞进这一版。
 *
 * 【结构体（延续王卓的 VNode / ArcNode，多一个 weight）】
 *   - ALGraph 管整张图：顶点数组、顶点数、弧数。
 *     算法要用到顶点总数，销毁要遍历顶点数组，所以它们放在一起。
 *   - VNode 管一个顶点：data 是顶点自己的信息，firstarc 是它
 *     所有出边的链表头。顶点编号就是顶点数组的下标。
 *   - ArcNode 管一条弧：adjvex 是终点、weight 是权值、nextarc
 *     是同一出发点下的下一条弧。起点不用存——它在
 *     vertices[u] 的链上，起点自然就是 u。
 *   - 图 → 顶点 → 弧 分三层，遍历时一层只拿一层的东西；
 *     三样全塞进一个结构体，顶点、边、头指针会搅在一起。
 *   - 顶点数组用 malloc：顶点数 n 是运行时才知道的，不能写死。
 *   - arcnum 只是记账，Dijkstra 实际用的是 vexnum 和每条弧链。
 *
 * 【为什么有 weight】
 *   Dijkstra 比较的是 dist[u] + w，不是边数；每条弧必须把
 *   自己的权值带在身上。没有 weight 就只剩 BFS 的层数意义。
 *
 * 【表示法】
 *   - 有向带权图；algraph_add_edge(g, u, v, w) 只存 u→v 一条弧。
 *   - 顶点编号 0 .. n-1，data 就是编号；数组下标 = 顶点编号 =
 *     adjvex 的取值。
 *   - 邻接表头插；允许重边、允许自环，重复的弧全部保留。
 *   - 不允许负权：add_edge 对 w < 0 返回 0；Dijkstra 只对
 *     非负权正确。
 *
 * 【下标 / 参数】
 *   - algraph_create(n)：n <= 0 返回 NULL。
 *   - algraph_add_edge(g, u, v, w)：u、v 必须在 [0, n) 内，
 *     w >= 0；成功返回 1。
 *   - dijkstra(g, src, dist)：
 *       src 在 [0, g->vexnum)；
 *       dist 由调用方分配，长度至少 g->vexnum。
 *
 * 【返回值】
 *   - dijkstra 成功返回 1，并把 dist[0 .. n-1] 填好；
 *     不可达的顶点写 INF（下面已定义）。
 *   - g == NULL、dist == NULL、src 越界都返回 0。
 *   - 返回 1 只表示“算完了”，不表示每个点都可达。
 *
 * 【所有权】
 *   - 图的所有 malloc 都归 algraph_destroy 释放（弧、顶点数组、图）。
 *   - dist 是调用方给的，dijkstra 不 free，也不换一个数组交回去。
 *   - dijkstra 内部如果 malloc 了 used 等数组，返回前自己 free。
 *
 * 【老坑预警】
 *   1. 负权不能用 Dijkstra；本文件的 add_edge 已经拒绝负权。
 *   2. 必须区分“已经确定”和“还没确定”；选过的点不能再次选。
 *   3. dist[src] 先置 0，其余置 INF；再按松弛更新，不能只填直连边。
 *   4. 松弛用 dist[u] + weight，别写成 dist[v] + weight。
 *   5. 用 INF 时别写 INF + w；本文件用 0x3f3f3f3f，避免常见溢出。
 *   6. 重边都要扫到、取更小的；不可达点保持 INF。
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

ALGraph *algraph_create(int n);
int      algraph_add_edge(ALGraph *g, int u, int v, int w);
int      dijkstra(const ALGraph *g, int src, int *dist);
void     algraph_destroy(ALGraph *g);

/* ==================== 已经写好，看懂就行 ==================== */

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

/* ==================== 你要写的 1 个函数 ==================== */
static int find_min(int *dist,int n,int *used)
{
    // for(int i = 0; i < n; ++i){//找到第一个没进入S的
    //     if(dist[i] == INF){
    //         min = i;
    //         break;
    //     }
    // }
    int u = -1;//妙啊
    for(int i = 0; i < n; ++i){//找到所有没进入S的dist最小的
        if(used[i] == 0 && (u == -1 || dist[i] < dist[u])){//把起始点的特判和后续的寻找放到了同一个循环里，时间复杂度更小
                u = i;
        }
    }
    return u;
}

//步骤：1. 先判异  2. 创建used数组并初始化为0  3. 对dist数组进行初始化并把起点的距离定为0
//     4. 写find-min函数找到在S数组外的点中dist最小的，函数结束返回该点在图中的位置
//     5. for循环里第一步先接住返回值，然后将改点在used数组里改为1，表示已经进组
//     6. 再嵌套一个for循环，用来遍历该点的邻接链表，把每个邻接点的dist跟刚写入used数组里的点的dist加上它的权重比较大小
//        要是邻接点的dist小，就不动；要是后者小就改写邻接点的dist值
int dijkstra(const ALGraph *g, int src, int *dist)
{
   if(g == NULL || dist == NULL){return 0;}
   if(src < 0 || src >= g->vexnum){return 0;}

   int n = g->vexnum;
   int *used = calloc(n,sizeof(int));//used一开始都是0，used表示进入S的顶点
   if(used == NULL){return 0;}
   
    for(int i = 0; i < g->vexnum; ++i){//dist表示每个点的最小路径数组，初始都为无穷大，后面才统计为正常值
        dist[i] = INF;                 //都为无穷大主要是为了第一轮比较写入真实值
    }
    dist[src] = 0;

    for(int i = 0; i < n; ++i){
        int u = find_min(dist,n,used);
        if(u == -1){break;}

        used[u] = 1;

        for(ArcNode *e = g->vertices[u].firstarc; e != NULL; e = e->nextarc){
            // dist[e->adjvex] = e->weight;
            int v = e->adjvex;
            int nd = dist[u]+e->weight;//重点
            if(nd < dist[v]){
                dist[v] = nd;
            }
        }
    }

    free(used);
    return 1;
}

/* ==================== 测试（不要改） ==================== */

static int fails = 0;
#define CHECK(cond, msg) do { \
    if (cond) printf("  \xE2\x9C\x85 %s\n", msg); \
    else { printf("  \xE2\x9D\x8C %s\n", msg); fails++; } \
} while (0)

static void test_struct(void)
{
    printf("[1] 带权邻接表：建图 / 加边\n");
    CHECK(algraph_create(0) == NULL, "n=0 → NULL");
    CHECK(algraph_create(-2) == NULL, "n<0 → NULL");

    ALGraph *g = algraph_create(3);
    CHECK(g != NULL && g->vexnum == 3 && g->arcnum == 0, "n=3：空图");
    if (g == NULL) return;

    CHECK(algraph_add_edge(NULL, 0, 1, 5) == 0, "g==NULL → 0");
    CHECK(algraph_add_edge(g, -1, 0, 5) == 0, "u<0 → 0");
    CHECK(algraph_add_edge(g, 0, 3, 5) == 0, "v>=n → 0");
    CHECK(algraph_add_edge(g, 0, 1, 5) == 1, "0→1(5) 加成功");
    CHECK(g->arcnum == 1, "arcnum 变成 1");
    CHECK(algraph_add_edge(g, 0, 1, -1) == 0, "负权 → 0");
    CHECK(g->arcnum == 1, "负权不计入 arcnum");
    CHECK(g->vertices[0].firstarc != NULL &&
          g->vertices[0].firstarc->adjvex == 1 &&
          g->vertices[0].firstarc->weight == 5,
          "ArcNode 保存 adjvex 和 weight");
    algraph_destroy(g);
    algraph_destroy(NULL);
    CHECK(1, "destroy 0后传 NULL 也安全");
}

static void test_basic(void)
{
    printf("[2] 基础图：多跳路径比直连长\n");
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
    CHECK(dijkstra(g, 0, dist) == 1, "返回 1");
    CHECK(dist[0] == 0 && dist[1] == 2 && dist[2] == 3 &&
          dist[3] == 6 && dist[4] == 8,
          "dist = 0 2 3 6 8");
    algraph_destroy(g);
}

static void test_source_and_cycle(void)
{
    printf("[3] 源点不是 0，且图里有环\n");
    ALGraph *g = algraph_create(4);
    if (g == NULL) { CHECK(0, "create 失败"); return; }
    algraph_add_edge(g, 0, 2, 5);
    algraph_add_edge(g, 2, 3, 1);
    algraph_add_edge(g, 1, 0, 2);
    algraph_add_edge(g, 1, 3, 100);
    algraph_add_edge(g, 2, 1, 4);

    int dist[4] = {-1, -1, -1, -1};
    CHECK(dijkstra(g, 1, dist) == 1, "src=1 返回 1");
    CHECK(dist[0] == 2 && dist[1] == 0 && dist[2] == 7 && dist[3] == 8,
          "dist = 2 0 7 8（1→3 走 1→0→2→3 更短）");
    algraph_destroy(g);
}

static void test_parallel_selfloop(void)
{
    printf("[4] 重边 / 自环\n");
    ALGraph *g = algraph_create(2);
    if (g == NULL) { CHECK(0, "create 失败"); return; }
    algraph_add_edge(g, 0, 1, 9);
    algraph_add_edge(g, 0, 1, 4);
    algraph_add_edge(g, 0, 0, 3);

    int dist[2] = {-1, -1};
    CHECK(dijkstra(g, 0, dist) == 1 &&
          dist[0] == 0 && dist[1] == 4,
          "重边取 4，自环不改变 dist");
    algraph_destroy(g);
}

static void test_edges(void)
{
    printf("[5] 单点 / 不可达 / 0 权\n");

    ALGraph *g = algraph_create(1);
    int one[1] = {-1};
    CHECK(g != NULL && dijkstra(g, 0, one) == 1 && one[0] == 0,
          "单点：dist[0] = 0");
    algraph_destroy(g);

    g = algraph_create(2);
    int d2[2] = {-1, -1};
    CHECK(dijkstra(g, 0, d2) == 1 && d2[0] == 0 && d2[1] == INF,
          "2 点无边：另一个点保持 INF");
    algraph_destroy(g);

    g = algraph_create(3);
    if (g == NULL) { CHECK(0, "create 失败"); return; }
    algraph_add_edge(g, 0, 1, 0);
    algraph_add_edge(g, 1, 2, 0);
    algraph_add_edge(g, 0, 2, 5);
    int d3[3] = {-1, -1, -1};
    CHECK(dijkstra(g, 0, d3) == 1 &&
          d3[0] == 0 && d3[1] == 0 && d3[2] == 0,
          "0 权边也能继续松弛");
    algraph_destroy(g);
}

static void test_invalid(void)
{
    printf("[6] 非法参数\n");
    ALGraph *g = algraph_create(3);
    if (g == NULL) { CHECK(0, "create 失败"); return; }
    int dist[3] = {0, 0, 0};

    CHECK(dijkstra(NULL, 0, dist) == 0, "g==NULL → 0");
    CHECK(dijkstra(g, -1, dist) == 0, "src<0 → 0");
    CHECK(dijkstra(g, 3, dist) == 0, "src>=n → 0");
    CHECK(dijkstra(g, 0, NULL) == 0, "dist==NULL → 0");
    algraph_destroy(g);
}

static void test_big(void)
{
    printf("[7] 1000 个点的链\n");
    ALGraph *g = algraph_create(1000);
    if (g == NULL) { CHECK(0, "create 失败"); return; }
    for (int i = 0; i < 999; i++) algraph_add_edge(g, i, i + 1, 1);

    static int dist[1000];
    int ret = dijkstra(g, 0, dist);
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
    printf("=== D 关 W1-3：Dijkstra 最短路径（第一版）===\n\n");
    test_struct();
    printf("\n");
    test_basic();
    printf("\n");
    test_source_and_cycle();
    printf("\n");
    test_parallel_selfloop();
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
