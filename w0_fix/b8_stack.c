/* ============================================================
 * B 关 W2-5：栈（顺序栈 + 链栈）
 *
 * 【今天练的只有一件事】
 *   LIFO：只在一端进出。写法不难，难在「栈顶指针的约定」和「判空/判满」。
 *
 * 【表示法一：顺序栈 SeqStack】
 *   data 是 malloc 出来的定长数组，cap 是它的容量（cap > 0）
 *   top  = 现在有几个元素，同时也是「下一个空位的下标」
 *          空栈 top == 0          （不是 -1）
 *          栈顶元素是 data[top - 1]
 *          满   top == cap
 *   容量在 create 时定死，**不扩容**：满了 push 就失败，不覆盖旧值。
 *   create(cap <= 0) 一律返回 NULL（栈至少要能装 1 个元素）。
 *
 * 【表示法二：链栈 LStack】
 *   **不带头结点**：s->top 直接就是栈顶那个节点
 *   空栈 s->top == NULL
 *   push = 在 top 处头插；pop = 删掉 top 那个节点
 *   链栈没有 cap，理论上不会满（只受 malloc 限制）
 *
 * 【返回值】
 *   ss_create(cap)         ：成功返回对象；cap <= 0 或 malloc 失败返回 NULL
 *   ss_destroy(s)          ：无返回值；s 为 NULL 时直接返回（不崩）
 *   ss_push(s, v)          ：1 成功，0 失败（s 为 NULL / 已满）
 *   ss_pop(s, out)         ：1 成功并把栈顶值写进 *out；0 失败（s 为 NULL /
 *                            空栈 / out 为 NULL）。**失败时不许动 *out**
 *   ss_peek(s, out)        ：同上，但不出栈
 *   ls_create()            ：成功返回空栈对象（top == NULL）；失败返回 NULL
 *   ls_destroy(s)          ：释放所有节点 + 对象本身；s 为 NULL 时直接返回
 *   ls_push / ls_pop / ls_peek ：返回值含义与顺序栈完全相同
 *
 * 【所有权】
 *   对象和数据区都由 create 申请，destroy 负责全部释放：
 *   顺序栈要 free(data) 再 free(对象)；链栈要一个节点一个节点 free，最后 free(对象)
 *   pop 掉的节点由 pop 自己 free，调用方只拿值
 *
 * 【老坑预警（都是你在顺序表/链表上踩过的）】
 *   1. top 和 cap 混用：cap 是「能装几个」，top 是「装了几个」，别拿 cap 当个数
 *   2. 顺序栈 push 忘了先判满，直接写 data[top] → 堆越界写
 *   3. pop 里 free 掉节点后又去读它的 next（先存 next 再 free）
 *   4. 链栈 push 里接了 next 却忘了让 s->top 指向新节点
 *
 * 规则：只填 10 个函数体，测试不要改。每填完一组敲 ./check.sh。
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>

/* ==================== 一、顺序栈 ==================== */

typedef struct {
    int *data;      /* 数据区 */
    int  top;       /* 元素个数，也是下一个空位的下标；空栈为 0 */
    int  cap;       /* 数据区能装几个 */
} SeqStack;

/* ---------- 1. 创建 ----------
 * cap <= 0 返回 NULL；malloc 失败把已申请的释放干净再返回 NULL
 * 成功的对象：data 有 cap 个 int，top = 0，cap = cap
 */
SeqStack *ss_create(int cap)
{
    if(cap <= 0){ return NULL; }

    SeqStack *s = (SeqStack*)malloc(sizeof(SeqStack));
    if(s == NULL){ return NULL; }

    //int *p = (int*)malloc(sizeof(int)*cap);
    // if(p == NULL){
    //     free(s);
    //     return NULL;
    // }

    s->data = (int*)malloc(sizeof(int)*cap);
    if(s->data == NULL){
        free(s);
        return NULL;
    }

    s->cap = cap;
    // s->data = p;
    s->top = 0;
    
    return s;
}

/* ---------- 2. 销毁 ----------
 * 先 free 数据区，再 free 结构体；s 为 NULL 直接 return
 */
void ss_destroy(SeqStack *s)
{
    if(s == NULL){ return ; }
    free(s->data);
    free(s);
}

/* ---------- 3. 入栈 ----------
 * 满（top == cap）返回 0，**不许覆盖**原来的栈顶；
 * 成功把 v 放到 data[top]，top 加 1，返回 1
 */
int ss_push(SeqStack *s, int v)
{
    if(s == NULL){ return 0; }
    if(s->top >= s->cap){ return 0; }
    //if(s->top == 0){ return 0; }  这是出栈需要考虑的事

    s->data[s->top++] = v;
    return 1;
}

/* ---------- 4. 出栈 ----------
 * 成功：*out = data[top - 1]，top 减 1，返回 1
 * 失败：s == NULL / top == 0 / out == NULL，返回 0，且不动 *out
 */
int ss_pop(SeqStack *s, int *out)
{
    if(s == NULL){ return 0; }
    if(s->top == 0){ return 0; }
    if(out == NULL){ return 0; }

    *out = s->data[s->top-1];
    s->top -= 1;
    return 1;
}

/* ---------- 5. 取栈顶（不出栈） ----------
 * 返回值约定和 pop 一样，只是 top 不变
 */
int ss_peek(SeqStack *s, int *out)
{
    if(s == NULL){ return 0; }
    if(s->top == 0){ return 0; }
    if(out == NULL){ return 0; }

    *out = s->data[s->top-1];
    return 1;
}

/* ==================== 二、链栈 ==================== */

typedef struct LNode {
    int val;
    struct LNode *next;
} LNode;

typedef struct {
    LNode *top;     /* 栈顶节点；空栈为 NULL。不带头结点 */
} LStack;

/* ---------- 6. 创建 ----------
 * 申请一个 LStack，top 置 NULL
 */
LStack *ls_create(void)
{
    LStack *s = (LStack*)malloc(sizeof(LStack));
    if(s == NULL){ return 0; }
    s->top = NULL;
    return s;
}

/* ---------- 7. 销毁 ----------
 * 从头到尾释放所有节点，最后 free 对象；s 为 NULL 直接 return
 * 注意：free 之前先把 next 存下来
 */
void ls_destroy(LStack *s)
{
    if(s == NULL){ return ; }
    LNode *cur = s->top;
    free(s);
    while(cur != NULL){
        LNode *next = cur->next;
        free(cur);
        cur = next;
    }
}

/* ---------- 8. 入栈 ----------
 * malloc 一个新节点，头插到 top 处；链表为空也走同一套
 * malloc 失败返回 0
 */
int ls_push(LStack *s, int v)
{
    if(s == NULL){ return 0; }
    LNode *p = (LNode*)malloc(sizeof(LNode));
    if(p == NULL){ return 0; }

    p->val = v;
    p->next = s->top;
    s->top = p;

    return 1;
}

/* ---------- 9. 出栈 ----------
 * 空栈返回 0；成功把栈顶节点的值写进 *out，删掉该节点并 free
 */
int ls_pop(LStack *s, int *out)
{
    if(s == NULL || s->top == NULL || out == NULL){ return 0; }

    *out = s->top->val;
    LNode *temp = s->top;
    s->top = s->top->next;
    free(temp);

    return 1;
}

/* ---------- 10. 取栈顶（不出栈） ----------
 * 只读 s->top->val，不删节点
 */
int ls_peek(LStack *s, int *out)
{
    if(s == NULL || s->top == NULL || out == NULL){ return 0; }
    *out = s->top->val;
 
    return 1;
}

/* ==================== 测试（不要改） ==================== */

static int fails = 0;
#define CHECK(cond, msg) do { \
    if (cond) printf("  \xE2\x9C\x85 %s\n", msg); \
    else { printf("  \xE2\x9D\x8C %s\n", msg); fails++; } \
} while (0)

/* 把 s 里的元素按出栈顺序和 expect[0..n-1] 逐个比对；
 * 比完还要求「再出一次必须失败」，才算真的空了 */
static int drain_seq(SeqStack *s, const int *expect, int n) {
    for (int i = 0; i < n; i++) {
        int v = -12345;
        if (ss_pop(s, &v) != 1 || v != expect[i]) return 0;
    }
    int v = 0;
    return ss_pop(s, &v) == 0;
}

static int drain_link(LStack *s, const int *expect, int n) {
    for (int i = 0; i < n; i++) {
        int v = -12345;
        if (ls_pop(s, &v) != 1 || v != expect[i]) return 0;
    }
    int v = 0;
    return ls_pop(s, &v) == 0;
}

static void test_seq_create(void) {
    printf("[1] ss_create / ss_destroy\n");
    CHECK(ss_create(0) == NULL, "cap=0：连一个都装不下，返回 NULL");
    CHECK(ss_create(-3) == NULL, "cap<0：非法，返回 NULL");

    SeqStack *s = ss_create(2);
    CHECK(s != NULL && s->cap == 2 && s->top == 0,
          "cap=2：建出来了，top 是 0（空栈）");
    ss_destroy(s);

    s = ss_create(1);
    CHECK(s != NULL, "cap=1：最小合法容量，能建");
    ss_destroy(s);

    ss_destroy(NULL);
    CHECK(1, "ss_destroy(NULL)：不崩（这条只要跑到就算过）");
}

static void test_seq_push_full(void) {
    printf("[2] ss_push：判满\n");
    SeqStack *s = ss_create(3);
    CHECK(s != NULL, "先建一个 cap=3 的栈（后面几条都靠它）");

    int ok = (ss_push(s, 1) == 1) && (ss_push(s, 2) == 1) && (ss_push(s, 3) == 1);
    CHECK(ok, "依次 push 1、2、3：都返回 1");
    CHECK(s != NULL && s->top == 3, "push 三个之后 top == 3");

    CHECK(ss_push(s, 4) == 0, "满了再 push 4：返回 0");
    CHECK(ss_push(s, 5) == 0, "继续 push 5：还是返回 0");

    int v = -12345;
    CHECK(ss_peek(s, &v) == 1 && v == 3,
          "满了以后栈顶还是 3（旧的没被 4 覆盖）");

    int want[] = {3, 2, 1};
    CHECK(drain_seq(s, want, 3), "出栈顺序是 3、2、1，出完再出必须失败");
    ss_destroy(s);
}

static void test_seq_empty(void) {
    printf("[3] 空栈 / NULL 边界\n");
    SeqStack *s = ss_create(4);
    int v = 999;

    CHECK(ss_pop(s, &v) == 0, "空栈 pop：返回 0");
    CHECK(v == 999, "空栈 pop 失败时不许动 *out");
    v = 999;
    CHECK(ss_peek(s, &v) == 0, "空栈 peek：返回 0");
    CHECK(v == 999, "空栈 peek 失败时不许动 *out");

    CHECK(ss_push(NULL, 1) == 0, "ss_push(NULL, 1)：返回 0");
    CHECK(ss_pop(NULL, &v) == 0, "ss_pop(NULL, ...)：返回 0");
    CHECK(ss_peek(NULL, &v) == 0, "ss_peek(NULL, ...)：返回 0");
    ss_destroy(s);
}

static void test_seq_lifo(void) {
    printf("[4] 顺序栈 LIFO 大顺序\n");
    SeqStack *s = ss_create(5);
    int ok = 1;
    for (int i = 1; i <= 5; i++) if (ss_push(s, i) != 1) ok = 0;
    CHECK(ok, "push 1..5：都成功");

    int v = 0;
    CHECK(ss_peek(s, &v) == 1 && v == 5, "peek 是 5，且 5 还在栈里");

    int want[] = {5, 4, 3, 2, 1};
    CHECK(drain_seq(s, want, 5), "出栈顺序 5、4、3、2、1（后进先出）");
    ss_destroy(s);
}

static void test_link_create(void) {
    printf("[5] ls_create / ls_destroy\n");
    LStack *s = ls_create();
    CHECK(s != NULL && s->top == NULL, "建出来的链栈：top 是 NULL（空栈）");

    int v = 999;
    CHECK(ls_pop(s, &v) == 0 && v == 999, "空链栈 pop：返回 0，且不动 *out");
    ls_destroy(s);

    ls_destroy(NULL);
    CHECK(1, "ls_destroy(NULL)：不崩（这条只要跑到就算过）");
}

static void test_link_lifo(void) {
    printf("[6] 链栈 push / pop\n");
    LStack *s = ls_create();
    int ok = 1;
    for (int i = 1; i <= 5; i++) if (ls_push(s, i) != 1) ok = 0;
    CHECK(ok, "push 1..5：都成功（链栈不会满）");

    int v = 0;
    CHECK(ls_peek(s, &v) == 1 && v == 5, "peek 是 5，且节点还在");

    int want[] = {5, 4, 3, 2, 1};
    CHECK(drain_link(s, want, 5), "出栈顺序 5、4、3、2、1");
    ls_destroy(s);
}

static void test_link_mixed(void) {
    printf("[7] 交替 push / pop（两种栈各来一遍）\n");

    SeqStack *a = ss_create(8);
    int v = 0;
    CHECK(ss_push(a, 1) == 1 && ss_push(a, 2) == 1 && ss_pop(a, &v) == 1 && v == 2,
          "顺序栈：push1 push2 pop → 2");
    CHECK(ss_push(a, 3) == 1 && ss_pop(a, &v) == 1 && v == 3,
          "顺序栈：push3 pop → 3（2 已经被弹走，不在了）");
    CHECK(ss_pop(a, &v) == 1 && v == 1 && ss_pop(a, &v) == 0,
          "顺序栈：再 pop → 1，然后空");
    ss_destroy(a);

    LStack *b = ls_create();
    CHECK(ls_push(b, 7) == 1 && ls_pop(b, &v) == 1 && v == 7 && ls_pop(b, &v) == 0,
          "链栈：push7 pop → 7，然后空");
    CHECK(ls_push(NULL, 1) == 0, "ls_push(NULL, 1)：返回 0");
    CHECK(ls_pop(NULL, &v) == 0 && ls_peek(NULL, &v) == 0, "ls_pop / ls_peek 传 NULL：返回 0");
    ls_destroy(b);
}

int main(void) {
    printf("=== B 关 W2-5：栈（顺序栈 + 链栈）===\n\n");
    test_seq_create();
    test_seq_push_full();
    test_seq_empty();
    test_seq_lifo();
    test_link_create();
    test_link_lifo();
    test_link_mixed();
    printf("\n=== 失败项：%d ===\n", fails);
    if (fails == 0) printf("全过。\n");
    return fails == 0 ? 0 : 1;
}
