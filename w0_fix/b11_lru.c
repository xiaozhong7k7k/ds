/* ============================================================
 * B 关 W2-8：LRU 缓存（哈希表 + 双向链表）
 *
 * 【今天练的只有一件事】
 *   LRU = Least Recently Used，最久没用的先淘汰。
 *   它要求两件事同时做到：
 *     ① 查一个 key 快          → 哈希表 O(1)
 *     ② 淘汰"最久没用"的那个    → 双向链表，表头最近、表尾最旧
 *   单用任何一个都不行：数组查得快但删中间慢；链表删得快但查要 O(n)。
 *   两个拼在一起，节点**同时挂在两条链上**：哈希桶的链 + 双向链表的链。
 *   这就是面试最爱问的"哈希 + 双向链表"。
 *
 * 【表示法】
 *   节点：
 *     key / val          键值对
 *     prev / next        双向链表的前后（表头侧 = 最近使用）
 *     hnext              同一个哈希桶里的下一个节点（单链表）
 *
 *   容器 LRU：
 *     head  / tail       两个**哨兵**节点，不存数据
 *                        head->next 是最近使用的，tail->prev 是最久没用的
 *                        空表：head->next == tail，tail->prev == head
 *     bucket[NBUCKET]    哈希桶数组，每个桶是一条 hnext 单链表
 *     size / cap         当前个数 / 容量上限
 *
 *   用双哨兵的好处：插入、删除都不用判"是不是第一个/最后一个"，
 *   循环的终点是 `p != L->tail`，不是 `p != NULL`。
 *
 * 【约定：返回值】
 *   lru_create(cap)         ：成功返回对象；cap < 1 或 malloc 失败返回 NULL
 *   lru_find(L, key)        ：找到返回节点指针；没有 / L 为 NULL 返回 NULL。
 *                             **find 只查不改，不许动链表顺序**
 *   lru_move_front(L, p)    ：把节点 p 挪到表头（最近使用）。无返回值
 *   lru_get(L, key, out)    ：命中 → 1 且 *out = 值，并把该节点移到表头；
 *                             未命中 / L 或 out 为 NULL → 0，**不动 *out**
 *   lru_put(L, key, val)    ：1 成功；0 失败（L 为 NULL / malloc 失败）
 *                             key 已存在：改 val + 移到表头，**不新建节点、size 不变**
 *                             key 不存在：新建节点插到表头；若 size 超过 cap，淘汰 tail->prev
 *   lru_destroy(L)          ：释放全部节点 + 两个哨兵 + 容器本身；L 为 NULL 直接返回
 *   lru_size(L)             ：已给好，返回个数；L 为 NULL 返回 -1
 *
 * 【所有权】
 *   create 申请容器 + 2 个哨兵；put 申请数据节点；淘汰时由 put 自己 free；
 *   destroy 负责剩下的全部。**节点同时挂在桶和链表上，但只有一份内存，
 *   只能 free 一次**——destroy 顺着双向链表走一圈就够了，不要去遍历桶。
 *
 * 【老坑预警】
 *   1. 淘汰时只从链表摘了，忘了从哈希桶摘 → 桶里留下野指针，valgrind 报 Invalid read
 *   2. key 已存在还新建节点 → size 虚高、桶里两个同 key 节点，查到的永远是旧的
 *   3. get 命中忘了移到表头 → 淘汰顺序全错（测试会抓）
 *   4. 循环条件写成 `p != NULL` → 走到 tail 哨兵上，把哨兵当成节点
 *   5. 改链表指针没先保存、顺序反了 → 断链
 *   6. 哈希函数只给了 key % NBUCKET，**负数 key 要处理**（见给出的实现）
 *
 * 规则：只填 6 个函数体（标了 TODO 的），测试不要改。
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>

#define NBUCKET 101

typedef struct LNode {
    int key;
    int val;
    struct LNode *prev;
    struct LNode *next;//属于B图的，只存储使用情况的
    struct LNode *hnext;//属于A图的，只存储位置的值，不用key直接查找，想要下表直接落在[0.长度-1]上，就要开对应的内存
    //但是很容易浪费空间，当然可以对最大的质数取余，但是容易发生冲突
} LNode;

typedef struct {
    LNode *head;                 /* 哨兵：head->next 是最近使用 */
    LNode *tail;                 /* 哨兵：tail->prev 是最久没用 */
    LNode *bucket[NBUCKET];//哈希建表
    int    size;
    int    cap;
} LRU;

/* ---------- 已给好：哈希函数 ---------- */
int lru_hash(int key)
{
    int h = key % NBUCKET;
    if (h < 0) h += NBUCKET;     /* C 的 % 对负数取余仍是负数，要拉回 [0, NBUCKET) */
    return h;
}

/* ==================== 你要写的 6 个函数 ==================== */

/* ---------- 1. 创建 ----------
 * malloc 容器；bucket 全部置 NULL；size = 0；cap = cap
 * malloc 两个哨兵，接成 head <-> tail 的空表
 * 任何一步失败：已申请的释放干净，返回 NULL
 */
LRU *lru_create(int cap)
{
    if(cap < 1){ return NULL; }

    LRU *H = (LRU*)malloc(sizeof(LRU));
    if(H == NULL){ return NULL; }
    H->size = 0;
    H->cap = cap;
    H->head = malloc(sizeof(LNode));
    if (H->head == NULL) { free(H); return NULL; }

    H->tail = malloc(sizeof(LNode));
    if (H->tail == NULL) { free(H->head); free(H); return NULL; }   

    H->head->prev = NULL;      
    H->tail->next = NULL;

    H->head->next = H->tail;   
    H->tail->prev = H->head;

    for(int i = 0; i<NBUCKET ; i++){
        // if(i == (NBUCKET-1)){ H->bucket[i]->hnext = NULL; }
        // H->bucket[i]->hnext = H->bucket[i+1];
        H->bucket[i] = NULL;
    }

    return H;
}

/* ---------- 2. 查找（只查不改） ----------
 * 用 lru_hash 定位桶，沿 hnext 找 key 相等（不是 val）的节点
 * 找到返回指针，没有返回 NULL
 */
LNode *lru_find(LRU *L, int key)
{
    if(L == NULL){ return NULL; }
    int index = lru_hash(key);
    LNode *p = L->bucket[index];

    while(p != NULL){
        if(p->key == key){
            return p;
        }
        p = p->hnext;
    }

    return NULL;
}

/* ---------- 3. 挪到表头 ----------
 * 第一步：把 p 从它现在的位置摘掉（左右两边接上）
 * 第二步：把 p 插到 head 和 head->next 之间
 * p 本来就在表头也要能正确执行（不崩、不重复）
 */
void lru_move_front(LRU *L, LNode *p)
{
    if(L == NULL || p == NULL){ return ; }
    if(p == L->head->next){ return ;}
    
    p->prev->next = p->next;
    p->next->prev = p->prev;

    p->prev = L->head;
    p->next = L->head->next;
    L->head->next->prev = p;
    L->head->next = p;
}

/* ---------- 4. 读 ----------
 * 命中：*out = val，move_front，返回 1
 * 未命中：返回 0，*out 一动不动
 */
int lru_get(LRU *L, int key, int *out)
{
    if(L == NULL || out == NULL){ return 0; }

    LNode *find = lru_find(L,key);
    if(find == NULL){ return 0; }
    *out = find->val;

    lru_move_front(L,find);
    return 1;
}

/* ---------- 5. 写 ----------
 * 已存在：改 val，移到表头，返回 1
 * 不存在：新建节点挂到表头 + 挂进桶，size++；
 *         若 size > cap，淘汰 tail->prev（从链表摘 + 从桶摘 + free + size--）
 * 失败：返回 0
 */
int lru_put(LRU *L, int key, int val)
{
    if(L == NULL){ return 0; }

    LNode *p = lru_find(L,key);
    if(p != NULL){
        p->val = val;
        lru_move_front(L,p);
        //L->size++;
        return 1;
    }

    LNode *new_one = (LNode*)malloc(sizeof(LNode));
    if(new_one == NULL){ return 0; }
    new_one->key = key;
    new_one->val = val;

    new_one->next = L->head->next;
    new_one->prev = L->head;
    L->head->next->prev = new_one;
    L->head->next = new_one;

    if(L->size == L->cap){
        LNode *temp = L->tail->prev;
        L->tail->prev = temp->prev;
        temp->prev->next = L->tail;

        //LNode *next = L->bucket[lru_hash(temp->key)];
        // while(next != NULL){
        //     if(next->hnext->key == key){ break; }
        //     next = next->hnext;
        // }
        int h = lru_hash(temp->key);
        LNode *prev = NULL, *cur = L->bucket[h];
        while(cur != NULL && cur != temp){ prev = cur; cur = cur->hnext; }
        if(prev == NULL){ L->bucket[h] = temp->hnext; }   /* temp 是桶头 */
        else            { prev->hnext  = temp->hnext; }
        //next->hnext = next->hnext->hnext;

        free(temp);
        L->size--;
    }

    new_one->hnext = L->bucket[lru_hash(key)];
    L->bucket[lru_hash(key)] = new_one;
    L->size++;
    
    return 1;
}

/* ---------- 6. 销毁 ----------
 * 从 head->next 走到 tail，一个一个 free；再 free 两个哨兵；最后 free(L)
 * 只用双向链表走一遍就够（节点同时挂在桶上，但内存只有一份）
 */
void lru_destroy(LRU *L)
{
    if(L == NULL){ return ; }
    LNode *cur = L->head->next;
    while(cur != L->tail){
        LNode *next = cur->next;
        free(cur);
        cur = next;
    }
    free(L->head);
    free(L->tail);
    free(L);
    return ;
}

/* ---------- 7. 个数（已给好，不用写） ---------- */
int lru_size(LRU *L)
{
    if (L == NULL) return -1;
    return L->size;
}

/* ==================== 测试（不要改） ==================== */

static int fails = 0;
#define CHECK(cond, msg) do { \
    if (cond) printf("  \xE2\x9C\x85 %s\n", msg); \
    else { printf("  \xE2\x9D\x8C %s\n", msg); fails++; } \
} while (0)

static LRU *must_create(int cap)
{
    LRU *L = lru_create(cap);
    if (L == NULL) { CHECK(0, "lru_create 返回了 NULL"); }
    return L;
}

/* 顺着链表从表头走到表尾，输出 key 序列，返回个数；超过 16 个返回 -1 */
static int dump_keys(LRU *L, int *out)
{
    if (L == NULL || L->head == NULL || L->tail == NULL) return -1;
    int n = 0;
    for (LNode *p = L->head->next; p != L->tail; p = p->next) {
        if (n >= 16) return -1;
        out[n++] = p->key;
    }
    return n;
}

static void test_create(void)
{
    printf("[1] lru_create / lru_destroy\n");
    CHECK(lru_create(0) == NULL, "cap = 0：返回 NULL");
    CHECK(lru_create(-3) == NULL, "cap < 0：返回 NULL");

    LRU *L = must_create(2);
    if (L == NULL) return;
    CHECK(L->size == 0 && L->cap == 2, "新建：size = 0，cap = 2");
    CHECK(L->head != NULL && L->tail != NULL, "两个哨兵都申请出来了");
    CHECK(L->head->next == L->tail && L->tail->prev == L->head,
          "空表：head <-> tail 直接相接");
    CHECK(lru_size(L) == 0, "lru_size 是 0");
    lru_destroy(L);

    lru_destroy(NULL);
    CHECK(lru_size(NULL) == -1, "lru_size(NULL) 返回 -1");
    CHECK(1, "lru_destroy(NULL) 不崩");
}

static void test_put_get(void)
{
    printf("[2] put / get 基本\n");
    LRU *L = must_create(3);
    if (L == NULL) return;

    CHECK(lru_put(L, 1, 100) == 1, "put(1, 100) 成功");
    CHECK(lru_size(L) == 1, "size 是 1");

    int v = -1;
    CHECK(lru_get(L, 1, &v) == 1 && v == 100, "get(1) 命中，值是 100");
    v = -999;
    CHECK(lru_get(L, 99, &v) == 0, "get(99) 未命中，返回 0");
    CHECK(v == -999, "未命中时不动 *out");

    CHECK(lru_find(L, 1) != NULL, "lru_find(1) 找得到");
    CHECK(lru_find(L, 99) == NULL, "lru_find(99) 返回 NULL");
    lru_destroy(L);
}

static void test_lru_order(void)
{
    printf("[3] 淘汰顺序：最久没用的先走\n");
    LRU *L = must_create(2);
    if (L == NULL) return;

    lru_put(L, 1, 10);
    lru_put(L, 2, 20);
    int keys[16];
    CHECK(dump_keys(L, keys) == 2 && keys[0] == 2 && keys[1] == 1,
          "刚 put 完：表头是 2（最近），表尾是 1");

    lru_put(L, 3, 30);        /* cap=2，应淘汰最旧的 1 */
    CHECK(lru_size(L) == 2, "淘汰之后 size 仍然是 2");
    int v = -1;
    CHECK(lru_get(L, 1, &v) == 0, "1 被淘汰了，get(1) 未命中");
    v = -1;
    CHECK(lru_get(L, 2, &v) == 1 && v == 20, "2 还在");
    v = -1;
    CHECK(lru_get(L, 3, &v) == 1 && v == 30, "3 在");

    CHECK(dump_keys(L, keys) == 2 && keys[0] == 3 && keys[1] == 2,
          "get 之后：3 最近，2 次之");
    lru_destroy(L);
}

static void test_get_refresh(void)
{
    printf("[4] get 命中要把节点挪到表头\n");
    LRU *L = must_create(2);
    if (L == NULL) return;

    lru_put(L, 1, 10);
    lru_put(L, 2, 20);
    int v = 0;
    CHECK(lru_get(L, 1, &v) == 1 && v == 10, "get(1) 命中");

    int keys[16];
    CHECK(dump_keys(L, keys) == 2 && keys[0] == 1 && keys[1] == 2,
          "命中之后 1 变成最近使用（表头）");

    lru_put(L, 3, 30);        /* 现在最旧的是 2，应该淘汰 2 */
    CHECK(lru_get(L, 2, &v) == 0, "2 被淘汰");
    v = 0;
    CHECK(lru_get(L, 1, &v) == 1 && v == 10, "1 没被淘汰（它刚才被用过）");
    v = 0;
    CHECK(lru_get(L, 3, &v) == 1 && v == 30, "3 在");
    lru_destroy(L);
}

static void test_update(void)
{
    printf("[5] put 同一个 key：改值 + 移到表头，不涨 size\n");
    LRU *L = must_create(3);
    if (L == NULL) return;

    lru_put(L, 1, 10);
    lru_put(L, 2, 20);
    CHECK(lru_put(L, 1, 11) == 1, "put(1, 11) 成功");
    CHECK(lru_size(L) == 2, "size 还是 2（没有新建节点）");

    int v = 0;
    CHECK(lru_get(L, 1, &v) == 1 && v == 11, "get(1) 拿到新值 11");

    int keys[16];
    CHECK(dump_keys(L, keys) == 2 && keys[0] == 1 && keys[1] == 2,
          "覆盖之后 1 在表头（最近使用）");

    lru_put(L, 3, 30);
    CHECK(lru_size(L) == 3, "再 put 一个没满，size = 3");
    v = 0;
    CHECK(lru_get(L, 2, &v) == 1 && v == 20, "2 还在（容量够，没淘汰）");
    lru_destroy(L);
}

static void test_cap1(void)
{
    printf("[6] cap = 1：每次 put 都换人\n");
    LRU *L = must_create(1);
    if (L == NULL) return;

    lru_put(L, 1, 10);
    lru_put(L, 2, 20);
    CHECK(lru_size(L) == 1, "size 一直是 1");
    int v = -1;
    CHECK(lru_get(L, 1, &v) == 0, "1 被淘汰");
    v = 0;
    CHECK(lru_get(L, 2, &v) == 1 && v == 20, "2 在");

    for (int i = 0; i < 10; i++) lru_put(L, 100 + i, i);
    CHECK(lru_size(L) == 1, "连续 put 10 次，size 还是 1");
    v = 0;
    CHECK(lru_get(L, 109, &v) == 1 && v == 9, "最后一次 put 的还在");
    v = 0;
    CHECK(lru_get(L, 108, &v) == 0, "倒数第二次的已被淘汰");
    lru_destroy(L);
}

static void test_find_no_move(void)
{
    printf("[7] lru_find 只查不改\n");
    LRU *L = must_create(3);
    if (L == NULL) return;

    lru_put(L, 1, 10);
    lru_put(L, 2, 20);
    int keys1[16], keys2[16];
    int n1 = dump_keys(L, keys1);
    LNode *p = lru_find(L, 1);
    CHECK(p != NULL && p->key == 1 && p->val == 10, "lru_find(1) 拿到节点");
    int n2 = dump_keys(L, keys2);
    CHECK(n1 == n2 && keys1[0] == keys2[0] && keys1[1] == keys2[1],
          "find 之后链表顺序没变（find 不许改顺序）");
    lru_destroy(L);
}

static void test_negative_key(void)
{
    printf("[8] 负数 key\n");
    LRU *L = must_create(2);
    if (L == NULL) return;

    CHECK(lru_put(L, -7, 70) == 1, "put(-7, 70) 成功");
    int v = 0;
    CHECK(lru_get(L, -7, &v) == 1 && v == 70, "get(-7) 拿到 70（哈希函数已处理负数）");
    CHECK(lru_put(L, -7, 71) == 1, "put(-7, 71) 覆盖成功");
    v = 0;
    CHECK(lru_get(L, -7, &v) == 1 && v == 71, "拿到新值 71");
    CHECK(lru_size(L) == 1, "size 还是 1");
    lru_destroy(L);
}

static void test_stress(void)
{
    printf("[9] cap = 8，连插 100 个\n");
    LRU *L = must_create(8);
    if (L == NULL) return;

    for (int i = 0; i < 100; i++) {
        if (lru_put(L, i, i * 10) != 1) { CHECK(0, "put 中途失败"); lru_destroy(L); return; }
    }
    CHECK(lru_size(L) == 8, "100 个插完，size 稳定在 8");

    int ok_recent = 1, ok_old = 1;
    for (int i = 92; i <= 99; i++) {
        int v = -1;
        if (lru_get(L, i, &v) != 1 || v != i * 10) ok_recent = 0;
    }
    CHECK(ok_recent, "最近 8 个（92..99）都还能查到，值也对");
    for (int i = 0; i < 92; i++) {
        int v = -1;
        if (lru_get(L, i, &v) != 0) ok_old = 0;
    }
    CHECK(ok_old, "更早的 92 个全被淘汰干净");

    int keys[16];
    int n = dump_keys(L, keys);
    int ordered = (n == 8);
    for (int i = 0; i < n && ordered; i++) {
        if (keys[i] != 99 - i) ordered = 0;   /* 上面刚按 92..99 查过，现在表头应是 99 */
    }
    CHECK(ordered, "8 个节点的顺序正确（99 最近，92 最旧）");
    lru_destroy(L);
}

static void test_null(void)
{
    printf("[10] NULL 边界\n");
    int v = -1;
    CHECK(lru_get(NULL, 1, &v) == 0, "lru_get(NULL, ...) 返回 0");
    CHECK(lru_put(NULL, 1, 10) == 0, "lru_put(NULL, ...) 返回 0");
    CHECK(lru_find(NULL, 1) == NULL, "lru_find(NULL, ...) 返回 NULL");

    LRU *L = must_create(2);
    if (L == NULL) return;
    lru_put(L, 1, 10);
    v = -999;
    CHECK(lru_get(L, 1, NULL) == 0, "lru_get 的 out 为 NULL：返回 0");
    CHECK(lru_size(L) == 1, "out 为 NULL 时什么都没动");
    lru_destroy(L);
}

int main(void)
{
    printf("=== B 关 W2-8：LRU 缓存（哈希 + 双向链表）===\n\n");
    test_create();
    test_put_get();
    test_lru_order();
    test_get_refresh();
    test_update();
    test_cap1();
    test_find_no_move();
    test_negative_key();
    test_stress();
    test_null();
    printf("\n=== 失败项：%d ===\n", fails);
    if (fails == 0) printf("全过。\n");
    return fails == 0 ? 0 : 1;
}
