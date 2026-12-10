/* ============================================================
 * C 关 W1-3：BST 常见题（验证 BST / 第 k 小 / 最近公共祖先）
 *
 * 【今天练的】
 *   三道题都在考同一件事：BST 的中序是升序。
 *   验证靠「上下界」，第 k 小靠「中序计数」，LCA 靠「第一个分叉点」。
 *
 * 【表示法】
 *   不带头结点。空树：root == NULL。
 *   BST 不允许重复值（相等算非法）。
 *
 * 【返回值】
 *   bst_is_valid       ：是 BST 返回 1，不是返回 0；空树返回 1
 *   bst_kth_smallest   ：k 从 1 开始。成功返回 1，把第 k 小的值写进 *out；
 *                        k <= 0、k > 节点数、空树、out == NULL 都返回 0（不许写 *out）
 *   bst_lca            ：返回 a、b 的最低公共祖先节点；
 *                        调用方保证 a、b 都在树里；空树返回 NULL
 *
 * 【所有权】
 *   三个函数都不 malloc、不 free，也不改树。
 *
 * 【老坑预警】
 *   1. 验证 BST 只比较「父子」不够：5 的左孩子 3、3 的右孩子 6，
 *      每对父子都合法，但 6 在 5 的左边 —— 必须带上下界往下传。
 *   2. 第 k 小：计数器要按引用传（int *），否则递归回来每人一份副本。
 *   3. LCA：a、b 都小往左、都大往右，第一个「分叉」的节点就是答案。
 *      其中一个等于当前节点时，当前节点就是答案。
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

typedef struct TreeNode {
    int val;
    struct TreeNode *left;
    struct TreeNode *right;
} TreeNode;

/* ==================== 你要写的 3 个函数 ==================== */

/* ---------- 1. 验证 BST ---------- */
/* 提示：自己加一个 static 辅助函数，把 (lo, hi) 开区间往下传 */
static int valid(TreeNode *root,long lo,long hi)
{
    if(root == NULL){return 1;}
    if(root->val >= hi || root->val <= lo) return 0;

    return valid(root->left,lo,root->val)
        && valid(root->right,root->val,hi);
}
int bst_is_valid(TreeNode *root)
{
    return valid(root,LONG_MIN,LONG_MAX);
}

/* ---------- 2. 第 k 小 ---------- */
static int kth(TreeNode *root,int *cnt,int k,int *out)
{
    if(root == NULL){return 0;}

    if(kth(root->left,cnt,k,out)){return 1;}
    if(++(*cnt) == k){*out = root->val; return 1;}
    return (kth(root->right,cnt,k,out));
}
int bst_kth_smallest(TreeNode *root, int k, int *out)
{
    if(root == NULL || k <= 0 || out == NULL){return 0;}

    int cnt = 0;
    return kth(root,&cnt,k,out);
    // if(out == NULL || root == NULL){return 0;}

    // int sign = bst_kth_smallest(root->left,k,out);
    // static int count = 1;
    // if(count++ == k){
    //     *out = root->val;
    //     return 1;
    // }
    // sign = bst_kth_smallest(root->right,k,out);
    // return sign;
}

/* ---------- 3. 最近公共祖先 ---------- */
TreeNode *bst_lca(TreeNode *root, int a, int b)
{
    if(root == NULL){return NULL;}

    if(a > b){
        int t = a;
        a = b;
        b = t;
    }
    if(a <= root->val && b >= root->val){return root;}
    if(a > root->val && b > root->val){return bst_lca(root->right,a,b);}
    return bst_lca(root->left,a,b);
}

/* ==================== 测试（不要改） ==================== */

static int fails = 0;
#define CHECK(cond, msg) do { \
    if (cond) printf("  \xE2\x9C\x85 %s\n", msg); \
    else { printf("  \xE2\x9D\x8C %s\n", msg); fails++; } \
} while (0)

static TreeNode *new_node(int v)
{
    TreeNode *p = (TreeNode*)malloc(sizeof(TreeNode));
    if (p == NULL) { printf("malloc failed\n"); exit(1); }
    p->val = v;
    p->left = NULL;
    p->right = NULL;
    return p;
}

static void tree_destroy(TreeNode *r)
{
    if (r == NULL) return;
    tree_destroy(r->left);
    tree_destroy(r->right);
    free(r);
}

/*        8
 *      /   \
 *     3     10
 *    / \      \
 *   1   6      14
 *      / \    /
 *     4   7  13
 */
static TreeNode *build_demo(void)
{
    TreeNode *n8 = new_node(8), *n3 = new_node(3), *n10 = new_node(10);
    TreeNode *n1 = new_node(1), *n6 = new_node(6), *n14 = new_node(14);
    TreeNode *n4 = new_node(4), *n7 = new_node(7), *n13 = new_node(13);
    n8->left = n3;  n8->right = n10;
    n3->left = n1;  n3->right = n6;
    n6->left = n4;  n6->right = n7;
    n10->right = n14;
    n14->left = n13;
    return n8;
}

/*        10
 *      /    \
 *     5      15
 *    / \    /  \
 *   1   7  12  20
 */
static TreeNode *build_valid(void)
{
    TreeNode *n10 = new_node(10), *n5 = new_node(5), *n15 = new_node(15);
    TreeNode *n1 = new_node(1), *n7 = new_node(7);
    TreeNode *n12 = new_node(12), *n20 = new_node(20);
    n10->left = n5;   n10->right = n15;
    n5->left = n1;    n5->right = n7;
    n15->left = n12;  n15->right = n20;
    return n10;
}

static void test_valid(void)
{
    printf("[1] bst_is_valid\n");
    CHECK(bst_is_valid(NULL) == 1, "空树算合法");
    TreeNode *t = new_node(42);
    CHECK(bst_is_valid(t) == 1, "单节点合法");
    tree_destroy(t);

    t = build_demo();
    CHECK(bst_is_valid(t) == 1, "demo 树合法");
    tree_destroy(t);

    t = build_valid();
    CHECK(bst_is_valid(t) == 1, "10/5/15/1/7/12/20 合法");
    tree_destroy(t);

    /* 每对父子都合法，但 6 落在 5 的左边 —— 只有上下界能抓出来 */
    t = new_node(5);
    t->left = new_node(3);
    t->left->right = new_node(6);
    CHECK(bst_is_valid(t) == 0, "5 的左 3、3 的右 6：局部合法、整体非法");
    tree_destroy(t);

    /* 左边出现比根大的值 */
    t = new_node(5);
    t->left = new_node(7);
    CHECK(bst_is_valid(t) == 0, "左孩子 7 比根 5 大：非法");
    tree_destroy(t);

    /* 深层违规：12 在 10 的左边 */
    t = new_node(10);
    t->left = new_node(5);
    t->left->left = new_node(1);
    t->left->right = new_node(12);
    t->right = new_node(15);
    CHECK(bst_is_valid(t) == 0, "12 挂在 10 的左子树里：非法");
    tree_destroy(t);

    /* 重复值 */
    t = new_node(5);
    t->left = new_node(5);
    CHECK(bst_is_valid(t) == 0, "重复值在左边：非法");
    tree_destroy(t);

    t = new_node(5);
    t->right = new_node(5);
    CHECK(bst_is_valid(t) == 0, "重复值在右边：非法");
    tree_destroy(t);
}

static void test_kth(void)
{
    printf("[2] bst_kth_smallest\n");
    int out = -1;
    CHECK(bst_kth_smallest(NULL, 1, &out) == 0, "空树：返回 0");
    CHECK(out == -1, "空树：不许写 *out");

    TreeNode *t = build_valid();      /* 中序：1 5 7 10 12 15 20 */
    out = -1;
    CHECK(bst_kth_smallest(t, 1, &out) == 1 && out == 1, "k=1：最小 1");
    out = -1;
    CHECK(bst_kth_smallest(t, 2, &out) == 1 && out == 5, "k=2：5");
    out = -1;
    CHECK(bst_kth_smallest(t, 5, &out) == 1 && out == 12, "k=5：12");
    out = -1;
    CHECK(bst_kth_smallest(t, 7, &out) == 1 && out == 20, "k=7：最大 20");
    out = -1;
    CHECK(bst_kth_smallest(t, 8, &out) == 0, "k=8 越界：返回 0");
    CHECK(out == -1, "k=8 越界：不许写 *out");
    CHECK(bst_kth_smallest(t, 0, &out) == 0, "k=0：返回 0");
    CHECK(bst_kth_smallest(t, -3, &out) == 0, "k < 0：返回 0");
    CHECK(bst_kth_smallest(t, 3, NULL) == 0, "out == NULL：返回 0");
    tree_destroy(t);

    TreeNode *one = new_node(9);
    out = -1;
    CHECK(bst_kth_smallest(one, 1, &out) == 1 && out == 9, "单节点 k=1：9");
    tree_destroy(one);
}

static void test_lca(void)
{
    printf("[3] bst_lca\n");
    CHECK(bst_lca(NULL, 1, 2) == NULL, "空树：NULL");

    TreeNode *t = build_demo();
    TreeNode *p = bst_lca(t, 1, 7);
    CHECK(p != NULL && p->val == 3, "LCA(1,7) = 3（一左一右，3 是分叉点）");

    p = bst_lca(t, 4, 7);
    CHECK(p != NULL && p->val == 6, "LCA(4,7) = 6（都在 6 底下）");

    p = bst_lca(t, 1, 13);
    CHECK(p != NULL && p->val == 8, "LCA(1,13) = 8（横跨根）");

    p = bst_lca(t, 8, 8);
    CHECK(p != NULL && p->val == 8, "LCA(8,8) = 8（同一个节点）");

    p = bst_lca(t, 3, 6);
    CHECK(p != NULL && p->val == 3, "LCA(3,6) = 3（3 是 6 的祖先）");

    p = bst_lca(t, 13, 14);
    CHECK(p != NULL && p->val == 14, "LCA(13,14) = 14（14 是 13 的祖先）");

    p = bst_lca(t, 4, 4);
    CHECK(p != NULL && p->val == 4, "LCA(4,4) = 4（叶子自己）");

    CHECK(bst_is_valid(t) == 1, "LCA 不改变树：仍然合法");
    tree_destroy(t);
}

int main(void)
{
    printf("=== C 关 W1-3：BST 常见题 ===\n\n");
    test_valid();
    printf("\n");
    test_kth();
    printf("\n");
    test_lca();
    printf("\n");
    if (fails == 0) printf("\xE2\x9C\x85 全部通过\n");
    else printf("\xE2\x9D\x8C 失败 %d 条\n", fails);
    return fails ? 1 : 0;
}
