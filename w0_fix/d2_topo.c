/* ============================================================
 * D 关 W1-2：拓扑排序（Kahn 算法）
 *
 * 【今天练的】
 *   拓扑排序只对**有向图**（AOV 网）有意义：给出一张有向图的
 *   一个线性顺序，使每条弧 u→v 里 u 都排在 v 前面。
 *   Kahn 算法只有三步：
 *     1) 算出每个点的入度；
 *     2) 所有入度为 0 的点入队；
 *     3) 出队一个点就写进答案，并把它每条出边的终点入度减 1，
 *        减到 0 的入队。
 *   队列空了还有没输出的点 ⇒ 图里有环。
 *
 * 【结构体（王卓那套 VNode / ArcNode）】
 *   - 这里是**有向图**：algraph_add_edge(g, u, v) 只存 u→v 一条弧，
 *     不再反向存 v→u。
 *   - 顶点编号 0 .. vexnum-1，data 就等于编号。
 *   - 弧用头插；允许重边、允许自环。
 *   - 建图 / 加边 / 销毁**已经写好**，今天的任务只有
 *     algraph_indegree 和 algraph_topo 两个函数。
 *
 * 【为什么这样定义结构体】
 *   - ALGraph 管整张图：顶点数组、顶点数、弧数。算法和销毁都要拿 n，
 *     所以 n 和顶点数组放同一个结构体里。
 *   - VNode 管一个顶点：data 是顶点自己的信息，firstarc 是它的弧链表头。
 *     顶点表是 VNode 数组，顶点编号就是数组下标，从 u 出发直接
 *     vertices[u].firstarc。
 *   - ArcNode 管一条弧：adjvex 是终点，nextarc 是同一个起点下的下一条弧。
 *     起点不用存——它在 vertices[u] 的链上，起点自然是 u。
 *   - 图 → 顶点 → 弧 分三层，遍历时一层只拿一层的东西；三样全塞进
 *     一个结构体，顶点、边、头指针会搅在一起。
 *   - arcnum 只是记账，算法真正用的是 vexnum 和每条弧链。
 *
 * 【下标 / 参数】
 *   - algraph_indegree(g, indeg)：indeg 由调用方分配，长度至少 g->vexnum。
 *   - algraph_topo(g, out)：out 由调用方分配，长度至少 g->vexnum。
 *   - 图 g 的顶点编号范围 [0, g->vexnum)。
 *
 * 【返回值】
 *   algraph_indegree  成功填好返回 1；g / indeg 为 NULL 返回 0
 *   algraph_topo      返回写进 out 的顶点个数：
 *                     == g->vexnum 表示无环（out[0..n-1] 是拓扑序）；
 *                     <  g->vexnum 表示有环（out 里只是排出来的前缀）；
 *                     g / out 为 NULL 返回 0
 *
 * 【所有权】
 *   图的所有 malloc 都归 algraph_destroy 释放（弧、顶点数组、结构体）。
 *   algraph_topo 里自己 malloc 的 indeg / 队列数组必须自己 free；
 *   调用方给的 out **不要** free。
 *
 * 【老坑预警】
 *   1. 入度是“有多少条弧**指向**它”，不是出度；别数反。
 *   2. 重边会让入度多算；减的时候每条边都要减，不能只减一次。
 *   3. count 只有等于 vexnum 才是无环；队列空了不能直接 return 1。
 *   4. 遍历邻居沿 firstarc / nextarc 走：
 *      `for (ArcNode *a = g->vertices[u].firstarc; a != NULL; a = a->nextarc)`
 *      别把 a->adjvex 当循环变量。
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct ArcNode {
    int adjvex;             //这段弧的尾节点     /* 这条弧指向的顶点编号 */
    struct ArcNode *nextarc;//下一段的起点
} ArcNode;

typedef struct VNode {
    int data;                /* 顶点数据，这里就等于编号 */
    ArcNode *firstarc;       /* 第一条以它为起点的弧 */
} VNode;

typedef struct {
    VNode *vertices;         /* 顶点数组，malloc 了 vexnum 个 */
    int vexnum;              /* 顶点数 */
    int arcnum;              /* 已经加入的弧数 */
} ALGraph;

ALGraph *algraph_create(int n);
int      algraph_add_edge(ALGraph *g, int u, int v);
int      algraph_indegree(const ALGraph *g, int *indeg);
int      algraph_topo(const ALGraph *g, int *out);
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

int algraph_add_edge(ALGraph *g, int u, int v)
{
    if (g == NULL) return 0;
    if (u < 0 || u >= g->vexnum || v < 0 || v >= g->vexnum) return 0;

    ArcNode *a = malloc(sizeof(ArcNode));
    if (a == NULL) return 0;

    a->adjvex = v;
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

/* ==================== 你要写的 2 个函数 ==================== */

int algraph_indegree(const ALGraph *g, int *indeg)//算出每个顶点的入度数
{
    if(g == NULL || indeg == NULL){return 0;}

    int n = g->vexnum;
    for(int i = 0; i < n; ++i){//数组初始化
        indeg[i] = 0;
    }

    for(int i = 0; i < n; ++i){
        for(ArcNode *e = g->vertices[i].firstarc; e != NULL; e = e->nextarc){
            int v = e->adjvex;
            indeg[v]++;//算的入度，所以让v++
        }
    }

    return 1;
}

int algraph_topo(const ALGraph *g, int *out)
{
    if(g == NULL || out == NULL){return 0;}

    int *indeg = calloc(g->vexnum,sizeof(int));
    if(indeg == NULL){return 0;}
    algraph_indegree(g,indeg);

    int *queue = calloc(g->vexnum,sizeof(int));
    if(queue == NULL){free(indeg); return 0;}
    int head = 0,tail = 0;
    int count = 0;

    for(int i = 0; i < g->vexnum; ++i){
        if(indeg[i] == 0){
            queue[tail++] = i;
        }
    }

    while(head < tail){
        int u = queue[head++];
        out[count++] = u;

        for(ArcNode *e = g->vertices[u].firstarc; e != NULL; e = e->nextarc){
            if(--indeg[e->adjvex] == 0){
                queue[tail++] = e->adjvex;
            }
        }
    }

    free(queue);
    free(indeg);
    return count;
    // for(int i = 0; i < g->vexnum; ++i){  这个循环想要完成的操作太多了，既要把初始为0的顶点入队，又想把入度为0的顶点
    //     if(indeg[i] == 0){               出队
    //         queue[tail++] = i;
    //     }
    //     out[count++] = queue[head++];
    //     for(ArcNode *e = g->vertices[i].firstarc; e != NULL; e = e->nextarc){
    //         indeg[e->adjvex]--;
    //     }
    // }

    
}

/* ==================== 测试（不要改） ==================== */

static int fails = 0;
#define CHECK(cond, msg) do { \
    if (cond) printf("  \xE2\x9C\x85 %s\n", msg); \
    else { printf("  \xE2\x9D\x8C %s\n", msg); fails++; } \
} while (0)

/* out[0..n-1] 是否是 g 的合法拓扑序：每个点恰好一次、每条弧 u→v 都 u 在前 */
static int topo_ok(const ALGraph *g, const int *out)
{
    int n = g->vexnum;
    int *pos = malloc((size_t)n * sizeof(int));
    if (pos == NULL) return 0;

    for (int i = 0; i < n; i++) pos[i] = -1;
    for (int i = 0; i < n; i++) {
        int v = out[i];
        if (v < 0 || v >= n || pos[v] != -1) {
            free(pos);
            return 0;
        }
        pos[v] = i;
    }

    int ok = 1;
    for (int u = 0; u < n && ok; u++) {
        for (ArcNode *a = g->vertices[u].firstarc; a != NULL; a = a->nextarc) {
            if (pos[u] > pos[a->adjvex]) { ok = 0; break; }
        }
    }
    free(pos);
    return ok;
}

static void test_struct(void)
{
    printf("[1] 王卓式结构体：建图 / 加边\n");
    CHECK(algraph_create(0) == NULL, "n=0 → NULL");
    CHECK(algraph_create(-2) == NULL, "n<0 → NULL");

    ALGraph *g = algraph_create(4);
    CHECK(g != NULL && g->vexnum == 4, "n=4：vexnum == 4");
    CHECK(g != NULL && g->arcnum == 0, "空图：arcnum == 0");
    CHECK(g != NULL && g->vertices[2].data == 2 && g->vertices[2].firstarc == NULL,
          "VNode：data 是编号、firstarc 是 NULL");
    if (g == NULL) return;

    CHECK(algraph_add_edge(NULL, 0, 1) == 0, "g==NULL → 0");
    CHECK(algraph_add_edge(g, -1, 0) == 0, "u<0 → 0");
    CHECK(algraph_add_edge(g, 0, 4) == 0, "v>=n → 0");
    CHECK(algraph_add_edge(g, 0, 1) == 1, "0→1 加成功");
    CHECK(g->arcnum == 1, "arcnum 变成 1");
    CHECK(algraph_add_edge(g, 1, 2) == 1, "1→2 加成功");
    CHECK(g->arcnum == 2, "arcnum 变成 2");
    CHECK(algraph_add_edge(g, 0, 1) == 1, "重边也能加");
    CHECK(g->arcnum == 3, "重边也计入 arcnum");
    algraph_destroy(g);
    algraph_destroy(NULL);
    CHECK(1, "destroy(NULL) 不崩");
}

static void test_indegree(void)
{
    printf("[2] algraph_indegree：入度\n");
    ALGraph *g = algraph_create(4);
    if (g == NULL) { CHECK(0, "create 失败"); return; }
    algraph_add_edge(g, 0, 1);
    algraph_add_edge(g, 0, 2);
    algraph_add_edge(g, 1, 3);
    algraph_add_edge(g, 2, 3);

    int deg[4] = {-1, -1, -1, -1};
    CHECK(algraph_indegree(g, deg) == 1, "返回 1");
    CHECK(deg[0] == 0 && deg[1] == 1 && deg[2] == 1 && deg[3] == 2,
          "入度 = 0 1 1 2");
    CHECK(algraph_indegree(NULL, deg) == 0, "g==NULL → 0");
    CHECK(algraph_indegree(g, NULL) == 0, "indeg==NULL → 0");
    algraph_destroy(g);

    g = algraph_create(2);
    algraph_add_edge(g, 0, 0);
    algraph_add_edge(g, 0, 1);
    int d2[2] = {-1, -1};
    CHECK(algraph_indegree(g, d2) == 1 && d2[0] == 1 && d2[1] == 1,
          "自环 0→0：入度 = 1 1");
    algraph_destroy(g);
}

static void test_topo_basic(void)
{
    printf("[3] 拓扑排序：无环图\n");
    ALGraph *g = algraph_create(4);
    algraph_add_edge(g, 0, 1);
    algraph_add_edge(g, 0, 2);
    algraph_add_edge(g, 1, 3);
    algraph_add_edge(g, 2, 3);

    int out[4] = {-1, -1, -1, -1};
    int cnt = algraph_topo(g, out);
    CHECK(cnt == 4, "菱形 DAG：返回 4");
    CHECK(out[0] == 0 && out[3] == 3, "0 在首、3 在尾");
    CHECK(topo_ok(g, out), "每条弧 u→v 都是 u 排在 v 前");
    algraph_destroy(g);

    g = algraph_create(3);
    algraph_add_edge(g, 0, 2);
    algraph_add_edge(g, 1, 2);
    int o2[3] = {-1, -1, -1};
    cnt = algraph_topo(g, o2);
    CHECK(cnt == 3, "两个入度为 0 的点：返回 3");
    CHECK(o2[2] == 2, "2 排在最后");
    CHECK(topo_ok(g, o2), "双源图：顺序合法");
    algraph_destroy(g);

    g = algraph_create(2);
    algraph_add_edge(g, 0, 1);
    algraph_add_edge(g, 0, 1);
    int o3[2] = {-1, -1};
    CHECK(algraph_topo(g, o3) == 2, "重边 0→1 两次：仍能返回 2");
    CHECK(topo_ok(g, o3), "重边图：顺序合法");
    algraph_destroy(g);
}

static void test_cycle(void)
{
    printf("[4] 有环：返回的个数小于 n\n");
    ALGraph *g = algraph_create(2);
    algraph_add_edge(g, 0, 1);
    algraph_add_edge(g, 1, 0);
    int out[2] = {-1, -1};
    CHECK(algraph_topo(g, out) == 0, "2 点环：一个入度 0 都没有 → 0");
    algraph_destroy(g);

    g = algraph_create(3);
    algraph_add_edge(g, 0, 1);
    algraph_add_edge(g, 1, 2);
    algraph_add_edge(g, 2, 1);
    int o2[3] = {-1, -1, -1};
    CHECK(algraph_topo(g, o2) == 1, "带尾的 3 点环：只排出 0 → 返回 1");
    algraph_destroy(g);

    g = algraph_create(1);
    algraph_add_edge(g, 0, 0);
    int o3[1] = {-1};
    CHECK(algraph_topo(g, o3) == 0, "自环：返回 0");
    algraph_destroy(g);
}

static void test_invalid(void)
{
    printf("[5] 边界\n");
    ALGraph *g = algraph_create(1);
    int one[1] = {-1};
    CHECK(algraph_topo(g, one) == 1 && one[0] == 0, "单点无边：返回 1、out[0]=0");
    int out[2] = {-1, -1};
    CHECK(algraph_topo(NULL, out) == 0, "g==NULL → 0");
    CHECK(algraph_topo(g, NULL) == 0, "out==NULL → 0");
    algraph_destroy(g);
}

static void test_big(void)
{
    printf("[6] 1000 个点的链 / 环\n");
    ALGraph *g = algraph_create(1000);
    for (int i = 0; i < 999; i++) algraph_add_edge(g, i, i + 1);

    static int out[1000];
    int cnt = algraph_topo(g, out);
    CHECK(cnt == 1000, "1000 点长链：返回 1000");
    int ok = 1;
    for (int i = 0; i < 1000; i++) if (out[i] != i) ok = 0;
    CHECK(ok, "唯一顺序 0 1 ... 999");
    algraph_destroy(g);

    g = algraph_create(1000);
    for (int i = 0; i < 999; i++) algraph_add_edge(g, i, i + 1);
    algraph_add_edge(g, 999, 0);
    cnt = algraph_topo(g, out);
    CHECK(cnt == 0, "1000 点环：返回 0");
    algraph_destroy(g);
}

int main(void)
{
    printf("=== D 关 W1-2：拓扑排序（Kahn）===\n\n");
    test_struct();
    printf("\n");
    test_indegree();
    printf("\n");
    test_topo_basic();
    printf("\n");
    test_cycle();
    printf("\n");
    test_invalid();
    printf("\n");
    test_big();
    printf("\n");
    if (fails == 0) printf("\xE2\x9C\x85 全部通过\n");
    else printf("\xE2\x9D\x8C 失败 %d 条\n", fails);
    return fails ? 1 : 0;
}
