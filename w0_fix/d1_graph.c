/* ============================================================
 * D 关 W1-1：图的存储 + DFS / BFS
 *
 * 【今天练的】
 *   图的存储只要会两种：邻接矩阵、邻接表。矩阵 O(n^2) 空间、查边 O(1)；
 *   邻接表 O(n+m) 空间、查边 O(deg)。稀疏图用表，稠密图用矩阵。
 *   这里写邻接表版——面试让手写时基本都是它。
 *
 *   遍历的骨架只有一句：**访问一个点，把它的邻居放进「待办」**。
 *   DFS 的待办是栈（递归就是系统栈），BFS 的待办是队列。区别只在这一处。
 *
 * 【表示法】
 *   - 无向图，顶点编号 0 .. n-1。
 *   - 邻接表用**头插**（O(1)），所以「后加的边先被访问」。
 *   - 邻居访问顺序不限定，测试只要求：起点第一、每个顶点恰好出现一次。
 *     （唯一例外是链状图，链只有一种顺序，那里逐位比。）
 *   - 自环 u == v 只存一个条目；重复边允许存多份，遍历时靠 visited 去重。
 *
 * 【下标 / 参数】
 *   - graph_create(n)：n <= 0 返回 NULL。
 *   - graph_add_edge(g, u, v)：u、v 必须在 [0, n) 内，越界返回 0。
 *   - graph_dfs / graph_bfs(g, start, out)：start 必须在 [0, n) 内。
 *   - out 由调用方分配，容量至少 g->n；函数只写「实际访问到的个数」个位置。
 *
 * 【返回值】
 *   graph_create     成功返回图，失败 NULL
 *   graph_add_edge   成功 1，失败 0（g==NULL / 越界 / malloc 失败）
 *   graph_dfs/bfs    返回访问到的顶点个数；g、out 为 NULL 或 start 越界 → 返回 0
 *   graph_destroy    NULL 也安全；Edge 链表、adj 数组、结构体全部释放
 *
 * 【所有权】
 *   谁 malloc 谁 free：Edge 由 add_edge 分配，destroy 一条条 free；
 *   adj 数组是 calloc 的，也要 free；最后 free(g)。少一层 valgrind 就报。
 *
 * 【老坑预警】
 *   1. 无向图一条边要存两份（u→v 和 v→u），只存一份就再也走不回去。
 *   2. visited 必须在**入队/入栈前**置位；BFS 里晚一步，同一个点会被塞进队列两次。
 *   3. visited 数组要 malloc/calloc 出来，别写 static（跨调用不重置）。
 *   4. 队列用数组 + head/tail 两个下标，别拿会变的变量当循环条件。
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Edge {
    int to;
    struct Edge *next;
} Edge;

typedef struct {
    int n;          /* 顶点数，编号 0 .. n-1 */
    Edge **adj;     /* adj[i]：第 i 个顶点的邻接表头 */
} Graph;

Graph *graph_create(int n);
int    graph_add_edge(Graph *g, int u, int v);
int    graph_dfs(const Graph *g, int start, int *out);
int    graph_bfs(const Graph *g, int start, int *out);
void   graph_destroy(Graph *g);

/* ==================== 你要写的 5 个函数 ==================== */
// static int locate(Graph *g,int to)
// {
//     for(int i = 0; i < g->n; ++i){
//         if(g->adj[i]->to == to){return i;}
//     }
//     return -1;
// }
Graph *graph_create(int n)
{
    if(n < 1){return NULL;}

    Graph *g = malloc(sizeof(Graph));//给总管理申请内存
    if(g == NULL) {return NULL;}
    g->n = n;

    // for(int i = 0; i < n; ++i){      //错了，这里不需要scanf，每一个节点的值都是graph_add_edge一个一个加进去的
    //     scanf("%d",&(g->adj[i]->to));//而且g->adj没有malloc也没有初始化，里面是垃圾值，读取直接错误
    //     g->adj[i]->next = NULL;      
    // }

    g->adj = calloc(n,sizeof(Edge *));//给表头节点数组申请并初始化
    if(g->adj == NULL){
        free(g);
        return NULL;
    }
    return g;
}

int graph_add_edge(Graph *g, int u, int v)
{
    if(g == NULL) return 0;
    if(u < 0 || u >= g->n) return 0;
    if(v < 0 || v >= g->n) return 0;

    // Edge *p1 = (Edge*)malloc(sizeof(Edge));
    // if(p1 == NULL) return 0;
    // p1->to = v;
    // p1->next = g->adj[u]->next;
    // g->adj[u]->next = p1;

    // Edge *p2 = (Edge*)malloc(sizeof(Edge));//写成带哨兵的了
    // if(p2 == NULL) {free(p1); return 0;}
    // p2->to = u;
    // p2->next = g->adj[v]->next;
    // g->adj[v]->next = p2;

    Edge *p1 = malloc(sizeof(Edge));//给两头申请内存
    if(p1 == NULL){return 0;}
    p1->to = v;

    if (u == v) {                 /* 自环只存一个条目 */
        p1->next = g->adj[u];
        g->adj[u] = p1;
        return 1;
    }

    Edge *p2 = malloc(sizeof(Edge));
    if(p2 == NULL){free(p1); return 0;}
    p2->to = u;

    p1->next = g->adj[u];//分别头插建表
    g->adj[u] = p1;
    p2->next = g->adj[v];
    g->adj[v] = p2;
    return 1;
}

static void dfs_visited(const Graph *g,int u,int *count,int *out,int *visited)
{
    visited[u] = 1;//进行标记操作
    out[(*count)] = u;
    (*count)++;//操作完指向下一个位置

    for(Edge *e = g->adj[u]; e != NULL; e = e->next){//进入链表
        int v = e->to;//连接点
        if(!visited[v]){
            dfs_visited(g,v,count,out,visited);//一条路走到黑，到底了就返回上一级函数，然后接着循环找另外出路
        }
    }
}
int graph_dfs(const Graph *g, int start, int *out)
{
    if(g == NULL || out == NULL || start < 0 || start >= g->n){return 0;}

    int *visited = calloc(g->n,sizeof(int));
    if (visited == NULL) return 0;

    int count = 0;//用来操作out数组的
    dfs_visited(g,start,&count,out,visited);

    free(visited);
    return count;
}

int graph_bfs(const Graph *g, int start, int *out)
{
    if(g == NULL || out == NULL || start < 0 || start >= g->n){return 0;}

    int *visited = calloc(g->n,sizeof(int));//申请表头数组
    if(visited == NULL){return 0;}
    visited[start] = 1;

    int *q = malloc(g->n*sizeof(int));//申请队列
    if(q == NULL){free(visited); return 0;}//记得要free（visited）
    int head = 0,tail = 0;
    int count = 0;

    q[tail++] = start;//g->adj[start]->to;start入队
    while(head < tail){//队不为空
        int u = q[head++];//out[count++] = q[head++];拿出队头
        out[count++] = u;
        for(Edge *e = g->adj[u]; e != NULL; e = e->next){//准备将刚出队的邻节点入队
            int v = e->to;//拿到邻接点
            if(!visited[v]){
                visited[v] = 1;//先标记再入队
                q[tail++] = v;
            }//for循环结束后意味着一个链表走完了，然后根据队随机读取下一个链表，直到所有节点都遍历完，队列为空结束
        }
    }
    free(q);
    free(visited);
    return count;
}

void graph_destroy(Graph *g)
{
    if(g == NULL)return ;
    for(int i = 0; i < g->n; ++i){
        Edge *cur = g->adj[i];
        while(cur){
            Edge *next = cur->next;
            free(cur);
            cur = next;
        }
    }
    free(g->adj);//这个是二级指针
    free(g);
}

/* ==================== 测试（不要改） ==================== */

static int fails = 0;
#define CHECK(cond, msg) do { \
    if (cond) printf("  \xE2\x9C\x85 %s\n", msg); \
    else { printf("  \xE2\x9D\x8C %s\n", msg); fails++; } \
} while (0)

/* 集合比较：got 必须是 want 的一个排列 */
static int set_ok(const int *got, int n, const int *want, int m)
{
    static char seen[4096];
    if (n != m) return 0;
    memset(seen, 0, sizeof seen);
    for (int i = 0; i < n; i++) {
        int v = got[i];
        if (v < 0 || v >= 4096 || seen[v]) return 0;
        seen[v] = 1;
    }
    for (int i = 0; i < m; i++) if (!seen[want[i]]) return 0;
    return 1;
}

static void test_create(void)
{
    printf("[1] graph_create 边界\n");
    CHECK(graph_create(0) == NULL, "n=0 → NULL");
    CHECK(graph_create(-3) == NULL, "n<0 → NULL");

    Graph *g = graph_create(3);
    CHECK(g != NULL && g->n == 3, "n=3：g->n == 3");
    graph_destroy(g);
    graph_destroy(NULL);
    CHECK(1, "destroy(NULL) 不崩");
}

static void test_add_edge(void)
{
    printf("[2] graph_add_edge 边界\n");
    Graph *g = graph_create(3);
    CHECK(graph_add_edge(g, 0, 1) == 1, "0-1 加成功");
    CHECK(graph_add_edge(g, -1, 0) == 0, "u<0 → 0");
    CHECK(graph_add_edge(g, 0, 3) == 0, "v>=n → 0");
    CHECK(graph_add_edge(NULL, 0, 1) == 0, "g==NULL → 0");
    graph_destroy(g);

    Graph *h = graph_create(2);
    graph_add_edge(h, 0, 1);
    int out[2] = {-1, -1};
    int w[] = {1, 0};
    CHECK(graph_dfs(h, 1, out) == 2, "无向：从 1 也能走到 0");
    CHECK(set_ok(out, 2, w, 2), "无向：集合 {1,0}");
    graph_destroy(h);
}

static void test_chain(void)
{
    printf("[3] 链状图：顺序唯一\n");
    Graph *g = graph_create(5);
    for (int i = 0; i < 4; i++) graph_add_edge(g, i, i + 1);

    int out[5] = {0};
    CHECK(graph_dfs(g, 0, out) == 5, "DFS：访问 5 个");
    int ok = (out[0] == 0);
    for (int i = 1; i < 5; i++) if (out[i] != i) ok = 0;
    CHECK(ok, "DFS 顺序 0 1 2 3 4");

    int out2[5] = {0};
    CHECK(graph_bfs(g, 0, out2) == 5, "BFS：访问 5 个");
    ok = (out2[0] == 0);
    for (int i = 1; i < 5; i++) if (out2[i] != i) ok = 0;
    CHECK(ok, "BFS 顺序 0 1 2 3 4");

    int out3[5] = {0};
    CHECK(graph_dfs(g, 4, out3) == 5, "从 4 出发：5 个");
    ok = (out3[0] == 4);
    for (int i = 1; i < 5; i++) if (out3[i] != 4 - i) ok = 0;
    CHECK(ok, "从 4 出发：4 3 2 1 0");
    graph_destroy(g);
}

static void test_star(void)
{
    printf("[4] 星形 + 不连通\n");
    Graph *g = graph_create(4);
    graph_add_edge(g, 0, 1);
    graph_add_edge(g, 0, 2);
    graph_add_edge(g, 0, 3);

    int out[4] = {0};
    int w[] = {0, 1, 2, 3};
    CHECK(graph_dfs(g, 0, out) == 4, "星形 DFS：4 个");
    CHECK(out[0] == 0 && set_ok(out, 4, w, 4), "星形 DFS：起点 0、集合全中");

    int out2[4] = {0};
    CHECK(graph_bfs(g, 0, out2) == 4, "星形 BFS：4 个");
    CHECK(out2[0] == 0 && set_ok(out2, 4, w, 4), "星形 BFS：起点 0、集合全中");
    graph_destroy(g);

    Graph *h = graph_create(4);
    graph_add_edge(h, 0, 1);
    graph_add_edge(h, 2, 3);
    int o[4] = {-1, -1, -1, -1};
    int w1[] = {0, 1};
    int w2[] = {2, 3};
    CHECK(graph_dfs(h, 0, o) == 2, "不连通：从 0 只到 2 个");
    CHECK(set_ok(o, 2, w1, 2), "不连通：集合 {0,1}");
    int o2[4] = {-1, -1, -1, -1};
    CHECK(graph_bfs(h, 2, o2) == 2, "不连通：从 2 只到 2 个");
    CHECK(set_ok(o2, 2, w2, 2), "不连通：集合 {2,3}");
    graph_destroy(h);
}

static void test_cycle_self(void)
{
    printf("[5] 环 / 自环 / 重边：不许死循环\n");
    Graph *g = graph_create(3);
    graph_add_edge(g, 0, 1);
    graph_add_edge(g, 1, 2);
    graph_add_edge(g, 2, 0);

    int out[3] = {0};
    CHECK(graph_dfs(g, 0, out) == 3, "三角形 DFS：3 个不重复");
    CHECK(graph_add_edge(g, 0, 0) == 1, "自环 0-0 加成功");
    int out2[3] = {0};
    CHECK(graph_bfs(g, 0, out2) == 3, "有自环时 BFS 仍 3 个");
    CHECK(graph_add_edge(g, 0, 1) == 1, "重边 0-1 再加一次");
    int out3[3] = {0};
    CHECK(graph_dfs(g, 0, out3) == 3, "有重边时 DFS 仍 3 个");
    graph_destroy(g);
}

static void test_invalid_call(void)
{
    printf("[6] 非法调用\n");
    Graph *g = graph_create(3);
    int out[3] = {0};
    CHECK(graph_dfs(g, -1, out) == 0, "start<0 → 0");
    CHECK(graph_dfs(g, 3, out) == 0, "start>=n → 0");
    CHECK(graph_bfs(g, 3, out) == 0, "DFS/BFS start>=n → 0");
    CHECK(graph_dfs(NULL, 0, out) == 0, "g==NULL → 0");
    CHECK(graph_dfs(g, 0, NULL) == 0, "out==NULL → 0");
    graph_destroy(g);
}

static void test_big(void)
{
    printf("[7] 1000 个点的长链\n");
    Graph *g = graph_create(1000);
    for (int i = 0; i < 999; i++) graph_add_edge(g, i, i + 1);
    static int out[1000];
    CHECK(graph_dfs(g, 0, out) == 1000, "DFS 走完 1000 个");
    CHECK(graph_bfs(g, 0, out) == 1000, "BFS 走完 1000 个");
    graph_destroy(g);
}

int main(void)
{
    printf("=== D 关 W1-1：图的存储 + DFS/BFS ===\n\n");
    test_create();
    printf("\n");
    test_add_edge();
    printf("\n");
    test_chain();
    printf("\n");
    test_star();
    printf("\n");
    test_cycle_self();
    printf("\n");
    test_invalid_call();
    printf("\n");
    test_big();
    printf("\n");
    if (fails == 0) printf("\xE2\x9C\x85 全部通过\n");
    else printf("\xE2\x9D\x8C 失败 %d 条\n", fails);
    return fails ? 1 : 0;
}
