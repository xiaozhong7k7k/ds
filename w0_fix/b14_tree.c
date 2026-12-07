/* ============================================================
 * C 关 W1-1：二叉树（链式存储 + 四种遍历 + 常见题）
 *
 * 【今天练的】
 *   链表是一条线，树是分叉。树题先想「当前节点做什么」，
 *   再把同样的事交给左子树、右子树。
 *
 * 【表示法】
 *   typedef struct TreeNode { int val; TreeNode *left, *right; } TreeNode;
 *   空树：root == NULL。
 *   所有函数都不改树的结构；tree_is_symmetric 只比较，不翻转。
 *
 * 【输出约定】
 *   遍历函数把值依次写进 out[]，*n 是写进去的个数。
 *   调用前 *n = 0；调用者保证 out 足够大（测试里 32 个 int）。
 *   空树：*n 保持 0。
 *
 * 【返回值】
 *   tree_count(NULL) = 0
 *   tree_leaves(NULL) = 0
 *   tree_height(NULL) = 0；叶子高度 = 1；demo 树高度 = 3
 *   tree_is_symmetric(NULL) = 1
 *
 * 【所有权】
 *   遍历/统计函数不 malloc、不 free。
 *   tree_destroy 负责释放所有节点；测试里每棵树最后都调它。
 *   levelorder / inorder_iter 用函数内局部数组当队列/栈，
 *   测试树最多 15 个节点，开 256 够用。
 *
 * 【老坑预警】
 *   1. 空树先 return，不要先解引用 root->left。
 *   2. 递归不要用全局/静态变量累加；返回值合并。
 *   3. 层序：出队时访问，再把左右孩子入队。
 *   4. 非递归中序：while (cur || top)，两个条件都要。
 *   5. destroy 用后序：先释放左右，再释放自己。
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>

typedef struct TreeNode {
    int val;
    struct TreeNode *left;
    struct TreeNode *right;
} TreeNode;

/* ==================== 你要写的 10 个函数 ==================== */

/* ---------- 1. 前序：根 → 左 → 右 ---------- */
void preorder(TreeNode *root, int *out, int *n)
{
    if(root == NULL || out == NULL || n == NULL){ return ;}

    out[(*n)++] = root->val;
    preorder(root->left,out,n);
    preorder(root->right,out,n);

    return ;
}

/* ---------- 2. 中序：左 → 根 → 右 ---------- */
void inorder(TreeNode *root, int *out, int *n)
{
    if(root == NULL || out == NULL || n == NULL){ return ;}

    inorder(root->left,out,n);
    out[(*n)++] = root->val;
    inorder(root->right,out,n);

    return ;
}

/* ---------- 3. 后序：左 → 右 → 根 ---------- */
void postorder(TreeNode *root, int *out, int *n)
{
    if(root == NULL || out == NULL || n == NULL){ return ;}

    postorder(root->left,out,n);
    postorder(root->right,out,n);
    out[(*n)++] = root->val;

    return ;
}

/* ---------- 4. 层序：用队列，一层一层来 ---------- */
void levelorder(TreeNode *root, int *out, int *n)//开智了这题
{
    if(root == NULL || out == NULL || n == NULL){ return ;}

    TreeNode *queue[256] = {NULL};
    int front,rear;
    front = rear = 0;

    queue[0] = root;
    ++rear;
    while(front < rear){
        int temp = queue[front++]->val;
        out[(*n)++] = temp;
        if(queue[front-1]->left != NULL){ 
            queue[rear++] = queue[front-1]->left;
        }
        if(queue[front-1]->right != NULL){
            queue[rear++] = queue[front-1]->right;
        }
    }
    return;
}

/* ---------- 5. 非递归中序：用栈 ---------- */
void inorder_iter(TreeNode *root, int *out, int *n)//重点
{
    if(root == NULL || out == NULL || n == NULL){ return ;}
    
    TreeNode *stack[256] = {NULL};
    int top = -1;
    TreeNode *cur = root;
                                  //只写栈：一开始栈是空的，一次都进不去
    while(cur != NULL || top >= 0){//只写 cur：走到最左下就停了，栈里那些还没访问的全丢
        while(cur != NULL){
            stack[++top] = cur;
            cur = cur->left;
        }
        cur = stack[top--];
        out[(*n)++] = cur->val;
        cur = cur->right;
    }                      
}

/* ---------- 6. 节点数 ---------- */
int tree_count(TreeNode *root)
{
   if(root == NULL){ return 0;}

   int count = 1;
   count += tree_count(root->left);
   count += tree_count(root->right);

   return count;
}

/* ---------- 7. 叶子数 ---------- */
int tree_leaves(TreeNode *root)
{
    if(root == NULL){return 0;}
    if(root->left == NULL && root->right == NULL){return 1;}

    int count = 0;
    count += tree_leaves(root->left);
    count += tree_leaves(root->right);

    return count;
}

/* ---------- 8. 高度：空树 0，叶子 1 ---------- */
int tree_height(TreeNode *root)
{
    if(root == NULL){return 0;}

    int left = tree_height(root->left);
    int right = tree_height(root->right);

    return 1 + (left>right? left:right); 
}

/* ---------- 9. 是否对称（镜像）
 * 提示：可以自己加一个 static int mirror(TreeNode *a, TreeNode *b)
 */
static int mirror(TreeNode *a, TreeNode *b)
{
    if(a == NULL && b == NULL){return 1;}
    if(a == NULL || b == NULL){return 0;}
    if(a->val != b->val){return 0;}

    return mirror(a->left,b->right)
    && mirror(a->right,b->left);
}
int tree_is_symmetric(TreeNode *root)
{
    if(root == NULL){return 1;}
    return mirror(root->left,root->right);
}

/* ---------- 10. 销毁：后序释放 ---------- */
void tree_destroy(TreeNode *root)
{
    if(root == NULL){return ;}
    if(root->left == NULL && root->right == NULL){free(root); return;}

    tree_destroy(root->right);
    tree_destroy(root->left);
    free(root);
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

static TreeNode *new_node(int v)
{
    TreeNode *p = (TreeNode*)malloc(sizeof(TreeNode));
    if (p == NULL) {
        printf("malloc failed\n");
        exit(1);
    }
    p->val = v;
    p->left = NULL;
    p->right = NULL;
    return p;
}

/*        1
 *      /   \
 *     2     3
 *    / \   / \
 *   4   5 6   7
 */
static TreeNode *build_demo(void)
{
    TreeNode *n1 = new_node(1);
    TreeNode *n2 = new_node(2);
    TreeNode *n3 = new_node(3);
    TreeNode *n4 = new_node(4);
    TreeNode *n5 = new_node(5);
    TreeNode *n6 = new_node(6);
    TreeNode *n7 = new_node(7);
    n1->left = n2; n1->right = n3;
    n2->left = n4; n2->right = n5;
    n3->left = n6; n3->right = n7;
    return n1;
}

/*     1
 *    /
 *   2
 *  /
 * 3
 */
static TreeNode *build_left_skew(void)
{
    TreeNode *n1 = new_node(1);
    TreeNode *n2 = new_node(2);
    TreeNode *n3 = new_node(3);
    n1->left = n2;
    n2->left = n3;
    return n1;
}

/*        1
 *      /   \
 *     2     2
 *    / \   / \
 *   3   4 4   3
 */
static TreeNode *build_symmetric(void)
{
    TreeNode *n1 = new_node(1);
    TreeNode *l2 = new_node(2);
    TreeNode *r2 = new_node(2);
    TreeNode *l3 = new_node(3);
    TreeNode *l4 = new_node(4);
    TreeNode *r4 = new_node(4);
    TreeNode *r3 = new_node(3);
    n1->left = l2; n1->right = r2;
    l2->left = l3; l2->right = l4;
    r2->left = r4; r2->right = r3;
    return n1;
}

static void test_preorder(void)
{
    printf("[1] preorder\n");
    int out[32], n = 0;
    TreeNode *t = build_demo();
    preorder(t, out, &n);
    int want[] = {1, 2, 4, 5, 3, 6, 7};
    check_seq("demo: 1 2 4 5 3 6 7", out, n, want, 7);
    tree_destroy(t);

    n = 0;
    preorder(NULL, out, &n);
    CHECK(n == 0, "空树：n = 0");

    t = new_node(1);
    n = 0;
    preorder(t, out, &n);
    int one[] = {1};
    check_seq("单节点：1", out, n, one, 1);
    tree_destroy(t);

    t = build_left_skew();
    n = 0;
    preorder(t, out, &n);
    int skew[] = {1, 2, 3};
    check_seq("左斜树：1 2 3", out, n, skew, 3);
    tree_destroy(t);
}

static void test_inorder(void)
{
    printf("[2] inorder\n");
    int out[32], n = 0;
    TreeNode *t = build_demo();
    inorder(t, out, &n);
    int want[] = {4, 2, 5, 1, 6, 3, 7};
    check_seq("demo: 4 2 5 1 6 3 7", out, n, want, 7);
    tree_destroy(t);

    n = 0;
    inorder(NULL, out, &n);
    CHECK(n == 0, "空树：n = 0");

    t = new_node(1);
    n = 0;
    inorder(t, out, &n);
    int one[] = {1};
    check_seq("单节点：1", out, n, one, 1);
    tree_destroy(t);

    t = build_left_skew();
    n = 0;
    inorder(t, out, &n);
    int skew[] = {3, 2, 1};
    check_seq("左斜树：3 2 1", out, n, skew, 3);
    tree_destroy(t);
}

static void test_postorder(void)
{
    printf("[3] postorder\n");
    int out[32], n = 0;
    TreeNode *t = build_demo();
    postorder(t, out, &n);
    int want[] = {4, 5, 2, 6, 7, 3, 1};
    check_seq("demo: 4 5 2 6 7 3 1", out, n, want, 7);
    tree_destroy(t);

    n = 0;
    postorder(NULL, out, &n);
    CHECK(n == 0, "空树：n = 0");

    t = new_node(1);
    n = 0;
    postorder(t, out, &n);
    int one[] = {1};
    check_seq("单节点：1", out, n, one, 1);
    tree_destroy(t);

    t = build_left_skew();
    n = 0;
    postorder(t, out, &n);
    int skew[] = {3, 2, 1};
    check_seq("左斜树：3 2 1", out, n, skew, 3);
    tree_destroy(t);
}

static void test_levelorder(void)
{
    printf("[4] levelorder\n");
    int out[32], n = 0;
    TreeNode *t = build_demo();
    levelorder(t, out, &n);
    int want[] = {1, 2, 3, 4, 5, 6, 7};
    check_seq("demo: 1 2 3 4 5 6 7", out, n, want, 7);
    tree_destroy(t);

    n = 0;
    levelorder(NULL, out, &n);
    CHECK(n == 0, "空树：n = 0");

    t = new_node(1);
    n = 0;
    levelorder(t, out, &n);
    int one[] = {1};
    check_seq("单节点：1", out, n, one, 1);
    tree_destroy(t);

    t = build_left_skew();
    n = 0;
    levelorder(t, out, &n);
    int skew[] = {1, 2, 3};
    check_seq("左斜树：1 2 3", out, n, skew, 3);
    tree_destroy(t);
}

static void test_inorder_iter(void)
{
    printf("[5] inorder_iter\n");
    int out[32], n = 0;
    TreeNode *t = build_demo();
    inorder_iter(t, out, &n);
    int want[] = {4, 2, 5, 1, 6, 3, 7};
    check_seq("demo: 4 2 5 1 6 3 7", out, n, want, 7);
    tree_destroy(t);

    n = 0;
    inorder_iter(NULL, out, &n);
    CHECK(n == 0, "空树：n = 0");

    t = new_node(1);
    n = 0;
    inorder_iter(t, out, &n);
    int one[] = {1};
    check_seq("单节点：1", out, n, one, 1);
    tree_destroy(t);

    t = build_left_skew();
    n = 0;
    inorder_iter(t, out, &n);
    int skew[] = {3, 2, 1};
    check_seq("左斜树：3 2 1", out, n, skew, 3);
    tree_destroy(t);

    t = build_symmetric();
    n = 0;
    inorder_iter(t, out, &n);
    int sym[] = {3, 2, 4, 1, 4, 2, 3};
    check_seq("对称树：3 2 4 1 4 2 3", out, n, sym, 7);
    tree_destroy(t);
}

static void test_count(void)
{
    printf("[6] tree_count\n");
    TreeNode *t = build_demo();
    CHECK(tree_count(t) == 7, "demo = 7");
    tree_destroy(t);
    CHECK(tree_count(NULL) == 0, "空树 = 0");
    t = new_node(1);
    CHECK(tree_count(t) == 1, "单节点 = 1");
    tree_destroy(t);
    t = build_left_skew();
    CHECK(tree_count(t) == 3, "左斜树 = 3");
    tree_destroy(t);
}

static void test_leaves(void)
{
    printf("[7] tree_leaves\n");
    TreeNode *t = build_demo();
    CHECK(tree_leaves(t) == 4, "demo = 4");
    tree_destroy(t);
    CHECK(tree_leaves(NULL) == 0, "空树 = 0");
    t = new_node(1);
    CHECK(tree_leaves(t) == 1, "单节点 = 1");
    tree_destroy(t);
    t = build_left_skew();
    CHECK(tree_leaves(t) == 1, "左斜树 = 1");
    tree_destroy(t);
}

static void test_height(void)
{
    printf("[8] tree_height\n");
    TreeNode *t = build_demo();
    CHECK(tree_height(t) == 3, "demo = 3");
    tree_destroy(t);
    CHECK(tree_height(NULL) == 0, "空树 = 0");
    t = new_node(1);
    CHECK(tree_height(t) == 1, "单节点 = 1");
    tree_destroy(t);
    t = build_left_skew();
    CHECK(tree_height(t) == 3, "左斜树 = 3");
    tree_destroy(t);
}

static void test_symmetric(void)
{
    printf("[9] tree_is_symmetric\n");
    TreeNode *t = build_symmetric();
    CHECK(tree_is_symmetric(t) == 1, "对称树 = 1");
    tree_destroy(t);
    t = build_demo();
    CHECK(tree_is_symmetric(t) == 0, "demo 不对称 = 0");
    tree_destroy(t);
    CHECK(tree_is_symmetric(NULL) == 1, "空树 = 1");
    t = new_node(1);
    CHECK(tree_is_symmetric(t) == 1, "单节点 = 1");
    tree_destroy(t);
}

static void test_destroy(void)
{
    printf("[10] tree_destroy\n");
    TreeNode *t = build_demo();
    tree_destroy(t);
    CHECK(1, "demo 销毁不崩");
    tree_destroy(NULL);
    CHECK(1, "NULL 销毁不崩");
}

int main(void)
{
    printf("=== C 关 W1-1：二叉树（遍历 + 常见题）===\n\n");
    test_preorder();
    test_inorder();
    test_postorder();
    test_levelorder();
    test_inorder_iter();
    test_count();
    test_leaves();
    test_height();
    test_symmetric();
    test_destroy();
    printf("\n=== 失败项：%d ===\n", fails);
    if (fails == 0) printf("全过。\n");
    return 0;
}
