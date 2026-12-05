//由于没写move_lru_front 所以有的函数里涉及到插表头的操作的时候呈现的是硬编码
#include<stdio.h>
#include<stdlib.h>

#define NBUCKET 101

typedef struct rNode{
    int val;
    struct rNode *next;
}RNode;

typedef struct cq{
    int *data;
    int front;
    int rear;
    int cap;
}CQ;

typedef struct Node{
    int val;
    int key;
    struct Node *prev;
    struct Node *next;
    struct Node *hnext;
}Node;

typedef struct lRU{
    int cap;
    int size;
    Node *bucket[NBUCKET];
    Node *head;
    Node *tail;
}LRU;

RNode *list_reserve(RNode *head)
{
    RNode *prev = NULL;
    RNode *next = NULL;
    RNode *cur = head;

    while(cur != NULL){
        next = cur->next;
        cur->next = prev;
        prev = cur;
        cur = next;
    }
    return prev;
}

CQ *cq_create(int cap)// cap < 1 返回 NULL
{
    if(cap<1){ return NULL; }
    CQ *q = (CQ*)malloc(sizeof(CQ));
    if(q == NULL){ return NULL; }

    q->data = (int*)malloc(sizeof(int)*cap);
    if(q->data == NULL){ free(q); return NULL; }
    q->cap = cap;
    q->front = q->rear = 0;

    return q;
}

int cq_enqueue(CQ *q, int v)// 满返回 0，成功 1
{
    if(q == NULL || (q->rear+1)%q->cap == q->front ){ return 0; }

    q->data[q->rear] = v;
    q->rear = (q->rear+1)%q->cap;

    return 1;
}

int cq_dequeue(CQ *q, int *out)// 空返回 0，成功 1
{
    if(q == NULL || q->front == q->rear || out == NULL ){ return 0; }

    *out = q->data[q->front];
    q->front = (q->front+1)%q->cap;

    return 1;
}

int cq_front(CQ *q, int *out)// 空返回 0，成功 1
{
    if(q == NULL || q->front == q->rear || out == NULL){ return 0; }

    *out = q->data[q->front];
    return 1;
}

void cq_destroy(CQ *q)
{
    if(q == NULL){ return ; }
    free(q->data);
    free(q);
    return;
}

// typedef struct lRU{
//     int cap;
//     int size;
//     Node *bucket[NBUCKET];
//     Node *head;
//     Node *tail;
// }LRU;

// typedef struct rNode{
//     int val;
//     int key;
//     struct Node *prev;
//     struct Node *next;
//     struct Node *hnext;
// }Node;

int lru_hash(int key)
{
    return (unsigned)key % NBUCKET;
}
LRU *lru_create(int cap)//cap < 1 返回 NULL；两个哨兵；桶数组全 NULL
{
    if(cap < 1){ return NULL; }
    LRU *L = (LRU*)malloc(sizeof(LRU));
    if(L == NULL){ return NULL;}

    L->head = (Node*)malloc(sizeof(Node));
    if(L->head == NULL){ free(L); return NULL; }

    L->tail = (Node*)malloc(sizeof(Node));
    if(L->tail == NULL){ free(L->head); free(L); return NULL;}
    L->tail->prev = L->head;//都申请完再进行赋值，否则会对垃圾值和垃圾地址进行读写
    L->head->next = L->tail;
    L->tail->next = NULL;//双向链表记得哨兵闭环
    L->head->prev = NULL;

    for(int i = 0; i<NBUCKET ; i++){
        L->bucket[i] = NULL;
    }

    L->size = 0;
    L->cap = cap;
    return L;
}

int lru_get(LRU *L, int key, int *out)//命中写 out、移到表头、返回 1；未命中 0
{
    if(L == NULL || out == NULL){ return 0;}

    //if(L->bucket[lru_hash(key)] == NULL){ return 0; }

    Node *cur = L->bucket[lru_hash(key)];
    while(cur != NULL){
        if(cur->key == key){ 
            *out = cur->val;
            break;
        }
        cur = cur->hnext;
    }

    if(cur == NULL){ return 0;}

    cur->prev->next = cur->next;
    cur->next->prev = cur->prev;
    cur->next = L->head->next;
    cur->prev = L->head;
    L->head->next->prev = cur;
    L->head->next = cur;

    return 1;
}

int lru_put(LRU *L, int key, int val)//已存在则更新并移到表头；不存在则新建插表头、size++；size > cap 淘汰 tail->prev（时间链、桶链、free 三步）
{
    if(L == NULL){ return 0;}

    int h = lru_hash(key);
    //if(L->bucket[h] != NULL) 没必要，这个循环自带处理空桶的能力
    Node *cur = L->bucket[h];
    while(cur != NULL){
        if(cur->key == key){
            cur->val = val;

            cur->prev->next = cur->next;//移动到表头
            cur->next->prev = cur->prev;

            cur->next = L->head->next;
            cur->prev = L->head;
            L->head->next->prev = cur;
            L->head->next = cur;

            return 1;
        }
        cur = cur->hnext;
    }

    if(L->cap == L->size){
        Node *temp = L->tail->prev;
        L->tail->prev = temp->prev;
        temp->prev->next = L->tail;//摘时间链

        int hv = lru_hash(temp->key);
        Node *p = L->bucket[hv];//找到所在桶

        if(p == temp){
            L->bucket[hv] = temp->hnext;//摘桶头,这里要桶头本身，需要外部给的指针
        }else{
            while(p->hnext != temp){ p = p->hnext;}//非桶头，摘除时找到前驱
            p->hnext = temp->hnext;//这里只是改节点内容，用局部变量也行
        }
        free(temp);
        L->size--;
    }

    Node *node = (Node*)malloc(sizeof(Node));
    if(node == NULL){ return 0;}
    node->val = val;
    node->key = key;
    node->hnext = L->bucket[h];//新节点放桶头
    L->bucket[h] = node;

    node->next = L->head->next;
    node->prev = L->head;
    L->head->next->prev = node;
    L->head->next = node;

    L->size++;
    return 1;
}
void lru_destroy(LRU *L)//时间够再写
{
    if(L == NULL){ return ;}

    Node *cur = L->head->next;
    while(cur != L->tail){
        Node *next = cur->next;//这里桶没有连续性，节点都是分开的，所以用时间表来进行删除
        free(cur);
        cur = next;
    }
    free(L->head);
    free(L->tail);
    free(L);
    return;
}

/* ============================================================
 * B-W3 验收复盘（2026-12-05）
 *
 * ① 单链表逆置
 *   - 错：RNode 的 next 写成 struct Node *（LRU 的节点类型），
 *         编译报 incompatible pointer。
 *   - 错：反转循环末尾写 cur = cur->next；此时 cur->next 已经是 prev，
 *         要用循环开头存下的 next。
 *   - 已改对：next 存下来再用。
 *
 * ② 循环队列
 *   - 错：cq_create 里 cap 字段写成 NBUCKET（从 LRU 复制过来的），
 *         data 只申请了 cap 个 int，enqueue 会越界写。
 *   - 错：q == NULL 放在 q->rear / q->front 后面；q 为 NULL 先崩。
 *   - 已改对：cap = cap；NULL 判断放最前。
 *
 * ③ LRU（还没改对的）
 *   - lru_create 先写 head->next = tail，tail 还没 malloc；
 *     head->prev / tail->next 也没置 NULL。
 *     → 先 malloc 两个哨兵，再接线。
 *   - lru_hash 对 key=0、-101 这类会算出 101，越界。
 *     → return (unsigned)key % NBUCKET;
 *   - put 命中分支多写 size++；更新已有 key 不改变元素个数。
 *   - put 未命中时新节点还没进时间链，却先做了摘链两行；
 *     新节点的 prev/next 是 malloc 的垃圾，不能碰。
 *   - 淘汰 tail->prev 只摘时间链，没摘桶链；
 *     桶里留下指向已 free 节点的 hnext，下次 get/put 就是 UAF。
 *     → 摘桶链先找前驱。
 *   - destroy 只 free 了 head/tail/L，数据节点全泄漏。
 *
 * ③ LRU（已改对的）
 *   - create 的 bucket 初始化 / size。
 *   - hash 的正数分支。
 *   - get 的“先摘再插”。
 *   - put 的桶头 prepend、key/hnext、malloc 判断、cur = cur->hnext。
 *
 * 记住三句：
 *   1. 桶非空 ≠ key 存在；不同 key 会撞同一个桶。
 *   2. 新节点还没进链，不能摘链；摘链前先找前驱。
 *   3. 改指针前先存指针；画图再写。
 * ============================================================ */
/* 2026-12-05 23:20 更新：以上问题已全部改对；b13 验收 26 条自测全过、valgrind 干净。 */
