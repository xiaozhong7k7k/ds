/* ============================================================
 * B 关 W2-6：队列（循环队列 + 链队列）
 *
 * 【今天练的只有一件事】
 *   栈是"只在同一端进出"，队列是"一端进、另一端出"。
 *   顺序队列如果 front、rear 都只往前加，走到数组末尾就废了 ——
 *   所以要绕回开头，这就叫循环队列。难点全在判空和判满。
 *
 * 【表示法一：循环队列 CirQueue】
 *   data 是 malloc 出来的定长数组，cap 是**数组长度**（不是能装几个）
 *   front = 队头元素的下标，出队取 data[front]
 *   rear  = 下一个入队位置的下标，入队写 data[rear]
 *   两个都只在 0..cap-1 里转：加 1 之后要 % cap
 *
 *   空   ：front == rear
 *   满   ：(rear + 1) % cap == front
 *   个数 ：(rear - front + cap) % cap
 *
 *   **牺牲一个单元**：数组长度为 cap 时，最多只装 cap - 1 个元素，
 *   永远留一个空位。原因是：如果不留，满的时候 rear 也会追到 front 上，
 *   "front == rear" 就同时表示空和满，分不出来了。
 *   所以 cq_create 传 cap < 2 一律返回 NULL（cap=1 时永远空也永远满）。
 *
 * 【表示法二：链队列 LinkQueue】
 *   **带头结点**（哨兵）：q->front 和 q->rear 一开始都指向那个哨兵
 *   队头元素是 q->front->next；队尾元素是 q->rear
 *   空队列：q->front == q->rear（都指哨兵），不是 NULL
 *
 *   ！最容易错的一处：出队把最后一个元素删掉之后，q->rear 会变成
 *     指向一块已经 free 的内存。这时必须让 q->rear = q->front。
 *
 * 【返回值】
 *   cq_create(cap)      ：成功返回对象；cap < 2 或 malloc 失败返回 NULL
 *   cq_destroy(q)       ：无返回值；q 为 NULL 直接返回
 *   cq_enqueue(q, v)    ：1 成功，0 失败（q 为 NULL / 已满）
 *   cq_dequeue(q, out)  ：1 成功并写 *out；0 失败（q 为 NULL / 空 / out 为 NULL），
 *                         **失败时不许动 *out**
 *   cq_front(q, out)    ：同上，但不出队
 *   cq_count(q)         ：返回元素个数；q 为 NULL 返回 -1
 *   lq_* 的返回值含义与 cq_* 完全相同（lq_count 没有，链队列数得靠自己遍历）
 *
 * 【所有权】
 *   循环队列：create 申请结构体 + 数据区，destroy 两次 free
 *   链队列  ：create 申请结构体 + 一个哨兵节点，destroy 要把哨兵和所有
 *             数据节点都释放，最后一个 free(q)；dequeue 掉的节点由 dequeue 自己 free
 *
 * 【老坑预警】
 *   1. 循环队列里加 1 忘了 % cap（rear 走到 cap 就越界了）
 *   2. 满的判断写成 rear == front（那是空的条件），或者写成 rear+1 == front
 *      （少了取模，绕回之后判错）
 *   3. 链队列删掉最后一个元素后忘了把 rear 拉回哨兵
 *   4. 循环队列的 cap 当成"能装几个"用（能装 cap-1 个）
 *
 * 规则：只填 11 个函数体，测试不要改。先做循环队列 6 个，跑绿再写链队列。
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>

/* ==================== 一、循环队列 ==================== */

typedef struct {
    int *data;      /* 数据区，长度 cap */
    int  front;     /* 队头元素的下标 */
    int  rear;      /* 下一个入队位置的下标 */
    int  cap;       /* 数组长度；实际最多装 cap-1 个 */
} CirQueue;

/* ---------- 1. 创建 ----------
 * cap < 2 返回 NULL；malloc 失败先回滚再返回 NULL
 * 成功：data 有 cap 个 int，front = rear = 0，cap = cap
 */
CirQueue *cq_create(int cap)
{
    if(cap < 2){ return NULL; }

    CirQueue *q = (CirQueue*)malloc(sizeof(CirQueue));
    if(q == NULL){ return NULL; }

    q->data = (int*)malloc(sizeof(int)*cap);
    if(q->data == NULL){
        free(q);
        return NULL;
    }

    q->cap = cap;
    q->front = q->rear = 0;

    return q;
}

/* ---------- 2. 销毁 ---------- */
void cq_destroy(CirQueue *q)
{
    if(q == NULL){ return ; }
    free(q->data);
    free(q);
}

/* ---------- 3. 入队 ----------
 * 满就返回 0，不覆盖队头；成功把 v 写到 data[rear]，rear 前进一格（记得绕回）
 */
int cq_enqueue(CirQueue *q, int v)
{
    if(q == NULL){ return 0; }
    if( (q->rear+1)%q->cap == q->front){ return 0; }

    q->data[q->rear] = v;
    q->rear = (q->rear+1) % q->cap;

    return 1;
}

/* ---------- 4. 出队 ----------
 * 空返回 0 且不动 *out；成功 *out = data[front]，front 前进一格（记得绕回）
 */
int cq_dequeue(CirQueue *q, int *out)
{
    if(q == NULL){ return 0; }
    if(q->rear == q->front){ return 0; }
    if(out == NULL){ return 0; }

    *out = q->data[q->front];
    q->front = (q->front+1) % q->cap;

    return 1;
}

/* ---------- 5. 取队头（不出队） ---------- */
int cq_front(CirQueue *q, int *out)
{
    if(q == NULL || out == NULL || q->front == q->rear){ return 0; }

    *out = q->data[q->front];

    return 1;
}

/* ---------- 6. 元素个数 ----------
 * 用 (rear - front + cap) % cap；q 为 NULL 返回 -1
 */
int cq_count(CirQueue *q)
{
    if(q == NULL){ return -1; }

    int count = (q->rear - q->front + q->cap) % q->cap;

    return count;
}

/* ==================== 二、链队列 ==================== */

typedef struct QNode {
    int val;
    struct QNode *next;
} QNode;

typedef struct {
    QNode *front;   /* 指向哨兵；队头元素是 front->next */
    QNode *rear;    /* 指向队尾元素；空队列时等于 front */
} LinkQueue;

/* ---------- 7. 创建 ----------
 * 申请结构体 + 一个哨兵节点；front = rear = 哨兵，哨兵的 next = NULL
 * 任何一步失败：已申请的释放干净，返回 NULL
 */
LinkQueue *lq_create(void)
{
    LinkQueue *q = (LinkQueue*)malloc(sizeof(LinkQueue));
    if(q == NULL){ return NULL; }
    
    QNode *head = (QNode*)malloc(sizeof(QNode));
    if(head == NULL){ free(q);  return NULL; }

    head->next = NULL;
    q->front = q->rear = head;

    return q;
}

/* ---------- 8. 销毁 ----------
 * 从哨兵开始，把整条链（含哨兵）一个节点一个节点 free，最后 free(q)
 */
void lq_destroy(LinkQueue *q)
{
    if(q == NULL){ return ; }
    while(q->front != NULL){
        QNode *next = q->front->next;
        free(q->front);
        q->front = next;
    }
    free(q);
}

/* ---------- 9. 入队 ----------
 * 新节点接在 rear 后面，然后 rear 指向它；空队列也走同一套（不用特判）
 */
int lq_enqueue(LinkQueue *q, int v)
{
    if(q == NULL){ return 0; }

    QNode *p = (QNode*)malloc(sizeof(QNode));
    if(p == NULL){ return 0; }
    p->val = v;

    p->next = q->rear->next;
    q->rear->next = p;
    q->rear = p;

    return 1;
}

/* ---------- 10. 出队 ----------
 * 空返回 0（front == rear）；删 front->next 那个节点，
 * 删完如果队列空了，rear 要拉回 front
 */
int lq_dequeue(LinkQueue *q, int *out)
{
    if(q == NULL || q->front == q->rear || out == NULL){ return 0; }

    *out = q->front->next->val;
    QNode *next = q->front->next;
    q->front->next = next->next;
    free(next);

    if(q->front->next == NULL){
        q->rear = q->front;
    }
    return 1;
}

/* ---------- 11. 取队头（不出队） ---------- */
int lq_front(LinkQueue *q, int *out)
{
    if(q == NULL || out == NULL){ return 0; }
    if(q->front == q->rear){ return 0; }
    *out = q->front->next->val;

    return 1;
}

/* ==================== 测试（不要改） ==================== */

static int fails = 0;
#define CHECK(cond, msg) do { \
    if (cond) printf("  \xE2\x9C\x85 %s\n", msg); \
    else { printf("  \xE2\x9D\x8C %s\n", msg); fails++; } \
} while (0)

static int drain_cq(CirQueue *q, const int *expect, int n) {
    for (int i = 0; i < n; i++) {
        int v = -12345;
        if (cq_dequeue(q, &v) != 1 || v != expect[i]) return 0;
    }
    int v = 0;
    return cq_dequeue(q, &v) == 0;
}

static int drain_lq(LinkQueue *q, const int *expect, int n) {
    for (int i = 0; i < n; i++) {
        int v = -12345;
        if (lq_dequeue(q, &v) != 1 || v != expect[i]) return 0;
    }
    int v = 0;
    return lq_dequeue(q, &v) == 0;
}

static void test_cq_create(void) {
    printf("[1] cq_create / cq_destroy\n");
    CHECK(cq_create(1) == NULL, "cap=1：永远空也永远满，返回 NULL");
    CHECK(cq_create(0) == NULL, "cap=0：返回 NULL");
    CHECK(cq_create(-2) == NULL, "cap<0：返回 NULL");

    CirQueue *q = cq_create(2);
    CHECK(q != NULL, "cap=2：最小合法容量，能建（此时最多装 1 个）");
    CHECK(q != NULL && q->front == 0 && q->rear == 0 && q->cap == 2,
          "新建的队列：front、rear 都是 0，cap 是 2");
    CHECK(q != NULL && cq_count(q) == 0, "新建的队列：cq_count 是 0");
    cq_destroy(q);

    cq_destroy(NULL);
    CHECK(1, "cq_destroy(NULL)：不崩（这条只要跑到就算过）");
}

static void test_cq_full(void) {
    printf("[2] 循环队列：判满 + 牺牲一个单元\n");
    CirQueue *q = cq_create(4);
    CHECK(q != NULL, "建一个 cap=4 的队列（最多装 3 个）");

    int ok = (cq_enqueue(q, 1) == 1) && (cq_enqueue(q, 2) == 1) && (cq_enqueue(q, 3) == 1);
    CHECK(ok, "连入 1、2、3：都返回 1");
    CHECK(cq_count(q) == 3, "cq_count 是 3");

    CHECK(cq_enqueue(q, 4) == 0, "再入 4：满了，返回 0（cap=4 只装 3 个）");

    int v = 0;
    CHECK(cq_front(q, &v) == 1 && v == 1, "队头还是 1（没被 4 覆盖）");

    CHECK(cq_dequeue(q, &v) == 1 && v == 1, "出队一个：拿到 1");
    CHECK(cq_enqueue(q, 4) == 1, "腾出位置后，4 能入队（rear 绕回）");
    CHECK(cq_count(q) == 3, "再数还是 3");

    int want[] = {2, 3, 4};
    CHECK(drain_cq(q, want, 3), "出队顺序 2、3、4，出完再出必须失败");
    cq_destroy(q);
}

static void test_cq_empty(void) {
    printf("[3] 循环队列：空 / NULL 边界\n");
    CirQueue *q = cq_create(3);
    int v = 999;

    CHECK(cq_dequeue(q, &v) == 0, "空队出队：返回 0");
    CHECK(v == 999, "空队出队失败时不许动 *out");
    v = 999;
    CHECK(cq_front(q, &v) == 0, "空队取队头：返回 0");
    CHECK(v == 999, "空队取队头失败时不许动 *out");

    CHECK(cq_enqueue(NULL, 1) == 0, "cq_enqueue(NULL, 1)：返回 0");
    CHECK(cq_dequeue(NULL, &v) == 0, "cq_dequeue(NULL, ...)：返回 0");
    CHECK(cq_front(NULL, &v) == 0, "cq_front(NULL, ...)：返回 0");
    CHECK(cq_count(NULL) == -1, "cq_count(NULL)：返回 -1");
    cq_destroy(q);
}

static void test_cq_wrap(void) {
    printf("[4] 循环队列：绕圈（front/rear 走到末尾能绕回开头）\n");
    CirQueue *q = cq_create(3);   /* 最多 2 个，很容易把 rear 逼到末尾 */
    int v = 0;

    CHECK(cq_enqueue(q, 1) == 1 && cq_enqueue(q, 2) == 1, "入 1、2（满了）");
    CHECK(cq_enqueue(q, 3) == 0, "再入 3：满，返回 0");
    CHECK(cq_dequeue(q, &v) == 1 && v == 1, "出队：1");
    CHECK(cq_enqueue(q, 3) == 1, "入 3：这次 rear 要绕回数组开头");
    CHECK(cq_dequeue(q, &v) == 1 && v == 2, "出队：2（顺序没乱）");
    CHECK(cq_enqueue(q, 4) == 1, "入 4：再绕一次");
    int want[] = {3, 4};
    CHECK(drain_cq(q, want, 2), "出队 3、4，队空");

    int ok = 1;
    for (int i = 1; i <= 20; i++) {
        v = 0;
        if (cq_enqueue(q, i) != 1) ok = 0;
        if (cq_dequeue(q, &v) != 1 || v != i) ok = 0;
    }
    CHECK(ok && cq_count(q) == 0, "20 轮「进一个出一个」：值都对得上，绕圈不丢元素");
    cq_destroy(q);
}

static void test_lq_create(void) {
    printf("[5] lq_create / lq_destroy\n");
    LinkQueue *q = lq_create();
    CHECK(q != NULL && q->front != NULL && q->front == q->rear,
          "建出来的链队列：front 和 rear 都指着哨兵（不为 NULL）");
    CHECK(q != NULL && q->front->next == NULL, "哨兵的 next 是 NULL");

    int v = 999;
    CHECK(lq_dequeue(q, &v) == 0 && v == 999, "空链队出队：返回 0，且不动 *out");
    lq_destroy(q);

    lq_destroy(NULL);
    CHECK(1, "lq_destroy(NULL)：不崩（这条只要跑到就算过）");
}

static void test_lq_fifo(void) {
    printf("[6] 链队列：FIFO\n");
    LinkQueue *q = lq_create();
    int ok = 1;
    for (int i = 1; i <= 5; i++) if (lq_enqueue(q, i) != 1) ok = 0;
    CHECK(ok, "入队 1..5：都成功（链队列没有上限）");

    int v = 0;
    CHECK(lq_front(q, &v) == 1 && v == 1, "队头是 1（先进先出）");

    int want[] = {1, 2, 3, 4, 5};
    CHECK(drain_lq(q, want, 5), "出队顺序 1、2、3、4、5");

    CHECK(lq_enqueue(NULL, 1) == 0, "lq_enqueue(NULL, 1)：返回 0");
    CHECK(lq_dequeue(NULL, &v) == 0 && lq_front(NULL, &v) == 0,
          "lq_dequeue / lq_front 传 NULL：返回 0");
    lq_destroy(q);
}

static void test_lq_tail(void) {
    printf("[7] 链队列：删到空之后还能继续用（rear 要拉回哨兵）\n");
    LinkQueue *q = lq_create();
    int v = 0;

    CHECK(lq_enqueue(q, 1) == 1 && lq_dequeue(q, &v) == 1 && v == 1,
          "入 1、出 1：队列空");
    CHECK(lq_enqueue(q, 2) == 1, "空了再入 2：成功（rear 已经拉回哨兵）");
    CHECK(lq_dequeue(q, &v) == 1 && v == 2, "出队：2");

    int ok = 1;
    for (int i = 0; i < 5; i++) {
        v = 0;
        if (lq_enqueue(q, 100 + i) != 1) ok = 0;
        if (lq_dequeue(q, &v) != 1 || v != 100 + i) ok = 0;
    }
    CHECK(ok, "连续 5 轮「入一个出一个」：都对");

    CHECK(lq_enqueue(q, 7) == 1 && lq_enqueue(q, 8) == 1 && lq_enqueue(q, 9) == 1,
          "连入 7、8、9");
    CHECK(lq_dequeue(q, &v) == 1 && v == 7, "出队 7");
    CHECK(lq_enqueue(q, 10) == 1, "出队后再入 10");
    int want[] = {8, 9, 10};
    CHECK(drain_lq(q, want, 3), "出队 8、9、10，队列空");
    lq_destroy(q);
}

int main(void) {
    printf("=== B 关 W2-6：队列（循环队列 + 链队列）===\n\n");
    test_cq_create();
    test_cq_full();
    test_cq_empty();
    test_cq_wrap();
    test_lq_create();
    test_lq_fifo();
    test_lq_tail();
    printf("\n=== 失败项：%d ===\n", fails);
    if (fails == 0) printf("全过。\n");
    return fails == 0 ? 0 : 1;
}
