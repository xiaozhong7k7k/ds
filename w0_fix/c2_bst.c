/* ============================================================
 * C 关 W1-2：二叉排序树 BST（查找 / 插入 / 删除）
 *
 * 【今天练的】
 *   BST 只多一条规矩：左边全小、右边全大。
 *   所以「找」是顺着比较一路往下走，不用遍历整棵树。
 *   删除是唯一的难点：分三种情况，两个孩子时找「右子树最小」顶替。
 *
 * 【表示法】
 *   不带头结点。空树：root == NULL。
 *   BST 里不允许重复值。
 *   三个函数都返回（可能变了的）根指针，调用方必须接住：
 *       root = bst_insert(root, v);
 *       root = bst_delete(root, k);
 *
 * 【返回值】
 *   bst_insert ：插入成功返回根；值已存在则**原样返回 root**（不新建、不改树）
 *   bst_find   ：找到返回那个节点的指针；没有（含空树）返回 NULL
 *   bst_delete ：删除成功返回新根；值不存在则原样返回 root
 *
 * 【所有权】
 *   bst_insert 成功时 malloc 一个节点，失败返回原 root。
 *   bst_delete 负责 free 被摘下来的那**一个**节点，其它节点一个都不能动。
 *   测试段的 tree_destroy 负责整棵释放（后序，已给）。
 *
 * 【老坑预警】
 *   1. 空树先判，不要先解引用 root->left。
 *   2. 递归改孩子时用返回值接住：root->left = bst_insert(root->left, v);
 *   3. 删除「两个孩子」：先把后继的值抄上来，再去右子树里删掉那个后继
 *      （不要 free 后继再抄值——顺序反了就是 use-after-free）。
 *   4. 删掉的节点只 free 一次；返回前先存好孩子指针。
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>

typedef struct TreeNode {
    int val;
    struct TreeNode *left;
    struct TreeNode *right;
} TreeNode;

/* ==================== 你要写的 3 个函数 ==================== */

/* ---------- 1. 插入 ---------- */
TreeNode *bst_insert(TreeNode *root, int val)
{
    if(root == NULL){
        TreeNode *l = (TreeNode*)malloc(sizeof(TreeNode));
        if(l == NULL){return root;}
        l->val = val;
        l->left = NULL;//这两行是加的
        l->right = NULL;//之前没赋值是垃圾值，随机访问段错误
        return l;
    }

    if(root->val == val){return root;}
    if(root->val > val){ root->left = bst_insert(root->left,val);}//之前没用root->left和root->right
    else               { root->right = bst_insert(root->right,val);}//接住返回值，导致节点挂不上去

    return root;  
}

/* ---------- 2. 查找 ---------- */
TreeNode *bst_find(TreeNode *root, int key)
{
    if(root == NULL){return NULL;}

    TreeNode *find = NULL;
    if(root->val == key){return root;}
    if(root->val > key){find = bst_find(root->left,key);}
    else               {find = bst_find(root->right,key);}

    return find;   /* 占位：写完把这一行删掉 */
}

/* ---------- 3. 删除 ---------- */
static TreeNode *bst_find_minofright(TreeNode *root)
{
    if(root == NULL){return root;}
    TreeNode *cur = root;
    while(cur->left != NULL){
        cur = cur->left;
    }
    return cur;
}
TreeNode *bst_delete(TreeNode *root, int key)
{
    if(root == NULL){return root;}
    if(root->val > key){root->left = bst_delete(root->left,key); return root;}
    if(root->val < key){root->right = bst_delete(root->right,key); return root;}

    if(root->left == NULL && root->right == NULL){free(root); return NULL;}//叶子
    if(root->left == NULL){//单孩子
        TreeNode *r = root->right;
        free(root);
        return r;
    }
    if(root->right == NULL){
        TreeNode *l = root->left;
        free(root);
        return l;
    }

    TreeNode *min = bst_find_minofright(root->right);//双孩子
    root->val = min->val;
    root->right = bst_delete(root->right,min->val);//最重要的一步
    return root;
}

/* ==================== 测试（不要改） ==================== */

static int fails = 0;
#define CHECK(cond, msg) do { \
    if (cond) printf("  \xE2\x9C\x85 %s\n", msg); \
    else { printf("  \xE2\x9D\x8C %s\n", msg); fails++; } \
} while (0)

static void check_seq(const char *msg, const int *got, int n, const int *want, int m)
{
    int ok = (n == m);
    for (int i = 0; ok && i < m; i++) {
        if (got[i] != want[i]) ok = 0;
    }
    CHECK(ok, msg);
}

static int count_nodes(TreeNode *r)
{
    if (r == NULL) return 0;
    return 1 + count_nodes(r->left) + count_nodes(r->right);
}

/* 测试用中序：能按升序取值，就说明 BST 结构没坏 */
static void inorder_copy(TreeNode *r, int *out, int *n)
{
    if (r == NULL) return;
    inorder_copy(r->left, out, n);
    out[(*n)++] = r->val;
    inorder_copy(r->right, out, n);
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
    int v[] = {8, 3, 10, 1, 6, 14, 4, 7, 13};
    TreeNode *r = NULL;
    for (int i = 0; i < 9; i++) r = bst_insert(r, v[i]);
    return r;
}

static void test_insert(void)
{
    printf("[1] bst_insert\n");
    int out[32], n = 0;

    TreeNode *r = bst_insert(NULL, 5);
    CHECK(r != NULL && r->val == 5, "空树插入 5：5 成为根");
    CHECK(r != NULL && r->left == NULL && r->right == NULL, "新节点左右都是 NULL");
    inorder_copy(r, out, &n);
    int one[] = {5};
    check_seq("只有 5：中序 5", out, n, one, 1);
    tree_destroy(r);

    r = build_demo();
    CHECK(count_nodes(r) == 9, "9 个值全插进去：节点数 9");
    n = 0;
    inorder_copy(r, out, &n);
    int want[] = {1, 3, 4, 6, 7, 8, 10, 13, 14};
    check_seq("中序 = 升序 1 3 4 6 7 8 10 13 14", out, n, want, 9);
    CHECK(r != NULL && r->val == 8 && r->left->val == 3 && r->right->val == 10,
          "根 8：左 3、右 10");
    CHECK(r != NULL && r->left != NULL && r->left->left->val == 1 && r->left->right->val == 6,
          "3 的左 1、右 6");
    CHECK(r != NULL && r->right != NULL && r->right->left == NULL && r->right->right->val == 14,
          "10 没有左孩子，右是 14");

    TreeNode *r2 = bst_insert(r, 6);
    CHECK(r != NULL && r2 == r, "插重复值 6：返回原 root（根指针不变）");
    CHECK(count_nodes(r2) == 9, "插重复值：节点数还是 9");
    n = 0;
    inorder_copy(r2, out, &n);
    check_seq("插重复值：中序一点没变", out, n, want, 9);
    tree_destroy(r);

    TreeNode *s = NULL;
    for (int i = 1; i <= 5; i++) s = bst_insert(s, i);
    CHECK(s != NULL && s->right != NULL && s->right->right != NULL &&
          s->right->right->right != NULL && s->right->right->right->right != NULL &&
          s->right->right->right->right->val == 5, "1..5 递增插入：一路往右");
    n = 0;
    inorder_copy(s, out, &n);
    int inc[] = {1, 2, 3, 4, 5};
    check_seq("1..5：中序 1 2 3 4 5", out, n, inc, 5);
    tree_destroy(s);
}

static void test_find(void)
{
    printf("[2] bst_find\n");
    CHECK(bst_find(NULL, 5) == NULL, "空树：返回 NULL");

    TreeNode *r = build_demo();
    TreeNode *p = bst_find(r, 8);
    CHECK(p != NULL && p == r, "找根 8：返回根节点本身");

    p = bst_find(r, 1);
    CHECK(p != NULL && p->val == 1 && p->left == NULL && p->right == NULL,
          "找叶子 1");

    p = bst_find(r, 7);
    CHECK(p != NULL && p->val == 7, "找 7（右子树的左边）");

    p = bst_find(r, 13);
    CHECK(p != NULL && p->val == 13, "找 13");

    CHECK(bst_find(r, 5) == NULL, "找不存在的 5：NULL");
    CHECK(bst_find(r, 100) == NULL, "找 100（比所有值都大）：NULL");
    CHECK(bst_find(r, -1) == NULL, "找 -1（比所有值都小）：NULL");

    CHECK(count_nodes(r) == 9, "find 不改变树：节点数还是 9");
    tree_destroy(r);
}

static void test_delete(void)
{
    printf("[3] bst_delete\n");
    int out[32], n = 0;

    CHECK(bst_delete(NULL, 3) == NULL, "空树删除：返回 NULL");

    TreeNode *one = bst_insert(NULL, 7);
    one = bst_delete(one, 7);
    CHECK(one == NULL, "只有一个节点：删完 root == NULL");

    TreeNode *r = build_demo();
    CHECK(count_nodes(r) == 9, "起点：9 个节点");

    TreeNode *r2 = bst_delete(r, 99);
    CHECK(r2 == r, "删不存在的 99：根指针不变");
    CHECK(count_nodes(r2) == 9, "删不存在的值：节点数不变");

    /* --- 情况一：叶子 --- */
    r = bst_delete(r, 7);
    int w1[] = {1, 3, 4, 6, 8, 10, 13, 14};
    n = 0;
    inorder_copy(r, out, &n);
    check_seq("删叶子 7：中序 1 3 4 6 8 10 13 14", out, n, w1, 8);
    CHECK(count_nodes(r) == 8, "删叶子：节点数 8");

    /* --- 情况三：两个孩子（先做，此时 3 的左右都还在） --- */
    r = bst_delete(r, 3);
    int w2[] = {1, 4, 6, 8, 10, 13, 14};
    n = 0;
    inorder_copy(r, out, &n);
    check_seq("删 3（两个孩子）：中序 1 4 6 8 10 13 14", out, n, w2, 7);
    CHECK(r != NULL && r->left != NULL && r->left->val == 4,
          "删 3：右子树最小 4 顶到 3 的位置");
    CHECK(r != NULL && r->left != NULL && r->left->left != NULL && r->left->left->val == 1,
          "4 的左孩子还是 1");

    /* --- 情况二：只有一个孩子（左） --- */
    r = bst_delete(r, 14);
    int w3[] = {1, 4, 6, 8, 10, 13};
    n = 0;
    inorder_copy(r, out, &n);
    check_seq("删 14（只有左孩子 13）：中序 1 4 6 8 10 13", out, n, w3, 6);
    CHECK(r != NULL && r->right != NULL && r->right->right != NULL && r->right->right->val == 13,
          "13 顶到 14 的位置（10 的右边）");

    /* --- 删根，而且根有两个孩子 --- */
    r = bst_delete(r, 8);
    int w4[] = {1, 4, 6, 10, 13};
    n = 0;
    inorder_copy(r, out, &n);
    check_seq("删根 8：中序 1 4 6 10 13", out, n, w4, 5);
    CHECK(r != NULL && r->val == 10, "右子树最小 10 成为新根");
    CHECK(r != NULL && r->left != NULL && r->left->val == 4 &&
          r->right != NULL && r->right->val == 13,
          "新根 10：左 4、右 13");

    r = bst_delete(r, 6);
    int w5[] = {1, 4, 10, 13};
    n = 0;
    inorder_copy(r, out, &n);
    check_seq("再删叶子 6：中序 1 4 10 13", out, n, w5, 4);
    tree_destroy(r);

    /* --- 情况二：只有一个孩子（右） --- */
    TreeNode *s = NULL;
    s = bst_insert(s, 5);
    s = bst_insert(s, 8);
    s = bst_insert(s, 9);
    s = bst_delete(s, 8);
    CHECK(s != NULL && s->right != NULL && s->right->val == 9,
          "删 8（只有右孩子 9）：9 顶上来");
    n = 0;
    inorder_copy(s, out, &n);
    int w6[] = {5, 9};
    check_seq("中序 5 9", out, n, w6, 2);
    tree_destroy(s);

    /* --- 一路删空 --- */
    s = build_demo();
    while (s != NULL) {
        int k = s->val;
        s = bst_delete(s, k);
    }
    CHECK(s == NULL, "按根的值逐个删空：最后 root == NULL");
}

int main(void)
{
    printf("=== C 关 W1-2：二叉排序树 BST ===\n\n");
    test_insert();
    printf("\n");
    test_find();
    printf("\n");
    test_delete();
    printf("\n");
    if (fails == 0) printf("\xE2\x9C\x85 全部通过\n");
    else printf("\xE2\x9D\x8C 失败 %d 条\n", fails);
    return fails ? 1 : 0;
}
