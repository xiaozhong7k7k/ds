/* ============================================================
 * C 关 W2-1：堆（大根堆）—— siftUp / siftDown / 建堆 / 插入 / 取顶 / 堆排
 *
 * 【今天练的】
 *   堆就是一棵「用数组存的完全二叉树」，加一条：父亲 >= 孩子（大根堆）。
 *   所有操作只有两个动作：往上浮（siftUp）、往下沉（siftDown）。
 *
 * 【表示法】
 *   用数组存，下标从 0 开始：i 的左孩子 2*i+1，右孩子 2*i+2，父亲 (i-1)/2。
 *   大根堆：任意节点 >= 它的两个孩子。堆顶 a[0] 是最大值。
 *   空堆：n == 0。数组由调用方提供，容量 cap。
 *
 * 【返回值】
 *   heap_push ：成功 1，堆满（*n >= cap）返回 0 且不动数组
 *   heap_pop  ：成功 1，把堆顶写进 *out 再弹出；空堆返回 0
 *   其余 void。
 *
 * 【所有权】
 *   这些函数不 malloc、不 free，只改调用方给的数组。
 *
 * 【老坑预警】
 *   1. siftUp 从新插入的位置往上，和**父亲**比；siftDown 从 i 往下，和**较大的孩子**比。
 *   2. 孩子下标越界判断：l < n、r < n，少一个就是读垃圾。
 *   3. 建堆从「最后一个非叶节点」n/2-1 开始往前，不是从 0 开始。
 *   4. 堆排：建大根堆后，每次把堆顶换到末尾，堆的有效长度减 1，再 siftDown(0)。
 *      这样出来是**升序**（最大值一个个被换到最后）。
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>

/* ==================== 你要写的 6 个函数 ==================== */

static void swap_int(int *x, int *y)
{
    int t = *x; *x = *y; *y = t;
}

/* ---------- 1. 上浮：a[i] 比父亲大就往上换 ---------- */
//除了 i 这一个位置，其余部分已经是堆（等价于：i 到根那条链是好的，别处也都没坏）
void sift_up(int *a, int i)//参数
{
    if(i == 0){return ;}

    int fa = (i-1)/2;
    if(a[i] > a[fa]){
        swap_int(&a[i],&a[fa]);
        sift_up(a,fa);
    }
}

/* ---------- 2. 下沉：a[i] 比孩子小就往下换 ---------- */
//i 的左右两棵子树各自已经是堆。i 上面是谁、坏没坏，它完全不管
void sift_down(int *a, int n, int i)
{
    //第一版：if的判空条件失效，而且不能a[i++]来当作参数传到函数里，这样并不是对应的孩子所在的位置，这样树会被破坏
    //而且函数递归的位置不对，之前先递归再进行处理是因为要找到叶子再进行处理，但是这题的逻辑是先进行完操作再进入下一步
    //这里跟迭代的思想差不多
    // if(a == NULL || (2*i+2)>n){return ;}
    // sift_down(a,n,++i);
    // if(a[2*i+1] > a[2*i+2]){
    //     swap_int(&a[i],&a[2*i+1]);
    // }else{
    //     swap_int(&a[i],&a[2*i+2]);
    // }

    //第二版：这里big无法做到同时让a[big]作为两个函数参数的作用
    // if((2*i+1) >= n){return ;}
    // int l = 2*i+1,r = 2*i+2,big = 0;
    // if(a[l] > a[r]){
    //     big = l;
    // }else{
    //     big = r;
    // }

    int l = 2*i+1,r = 2*i+2,big = i;
    if(l < n && a[l] > a[big]) big = l;//含着a[l]与a[r]的大小比较
    if(r < n && a[r] > a[big]) big = r;
    if(big == i) return;

    swap_int(&a[i],&a[big]);
    sift_down(a,n,big);
}

/* ---------- 3. 建堆：把任意数组调成大根堆 ---------- */
void heap_build(int *a, int n)
{
    // for(int i = n/2; i >= 1 ; i--){
    //     sift_up(a,i);
    // }
    for(int i = n/2-1; i >= 0; i--){
        sift_down(a,n,i);
    }
}

/* ---------- 4. 插入 ---------- */
int heap_push(int *a, int *n, int cap, int v)
{
    /* 先放到末尾，再 sift_up。满了返回 0。 */
    if(*n == cap){return 0;}

    a[(*n)] = v;
    sift_up(a,*n);
    (*n)++;
    return 1;
}

/* ---------- 5. 取堆顶并弹出 ---------- */
int heap_pop(int *a, int *n, int *out)
{
    if (out == NULL || a == NULL || n == NULL || *n <= 0) return 0;//n<=0就是堆为空
    if(out == NULL || a == 0 || n == NULL){return 0;}
    
    *out = a[0];//取堆顶
    a[0] = a[(*n)-1];//让最后一个叶子当根
    --(*n);//长度减一
    sift_down(a,*n,0);//找到新的最大数当根
    return 1;
}

/* ---------- 6. 堆排序（原地，升序） ---------- */
void heap_sort(int *a, int n)
{
    /* 先 heap_build；然后 end 从 n-1 到 1：swap(a[0], a[end])，再 sift_down(a, end, 0)。 */
    if(a == NULL){return ;}

    heap_build(a,n);

    for(int end = n-1; end >= 1 ; end--){
        swap_int(&a[0],&a[end]);
        sift_down(a,end,0);
    }

}

/* ==================== 测试（不要改） ==================== */

static int fails = 0;
#define CHECK(cond, msg) do { \
    if (cond) printf("  \xE2\x9C\x85 %s\n", msg); \
    else { printf("  \xE2\x9D\x8C %s\n", msg); fails++; } \
} while (0)

static void check_arr(const char *msg, const int *got, const int *want, int n)
{
    int ok = 1;
    for (int i = 0; i < n; i++) if (got[i] != want[i]) ok = 0;
    CHECK(ok, msg);
}

/* 每个节点都不比父亲大，就是大根堆 */
static int is_heap(const int *a, int n)
{
    for (int i = 1; i < n; i++) {
        if (a[(i - 1) / 2] < a[i]) return 0;
    }
    return 1;
}

static int cmp_int(const void *x, const void *y)
{
    int a = *(const int*)x, b = *(const int*)y;
    return (a > b) - (a < b);
}

static void test_sift_up(void)
{
    printf("[1] sift_up\n");
    int sx = 1, sy = 2;
    swap_int(&sx, &sy);
    CHECK(sx == 2 && sy == 1, "swap_int 工具函数就绪");

    int a1[] = {5, 9};
    sift_up(a1, 1);
    int w1[] = {9, 5};
    check_arr("5 9 插入 9 后：9 5", a1, w1, 2);

    int a2[] = {9, 5, 8, 7, 6, 10};
    sift_up(a2, 5);
    int w2[] = {10, 5, 9, 7, 6, 8};
    check_arr("10 一路浮到根：10 5 9 7 6 8", a2, w2, 6);

    int a3[] = {9, 5, 8};
    sift_up(a3, 0);
    int w3[] = {9, 5, 8};
    check_arr("根上浮：不动", a3, w3, 3);
}

static void test_sift_down(void)
{
    printf("[2] sift_down\n");
    int a1[] = {3, 9, 8};
    sift_down(a1, 3, 0);
    int w1[] = {9, 3, 8};
    check_arr("3 9 8 从根下沉：9 3 8", a1, w1, 3);

    int a2[] = {1, 9, 8, 7, 6, 5};
    sift_down(a2, 6, 0);
    int w2[] = {9, 7, 8, 1, 6, 5};
    check_arr("1 一路沉到底：9 7 8 1 6 5", a2, w2, 6);

    int a3[] = {9, 5, 8};
    sift_down(a3, 3, 2);
    int w3[] = {9, 5, 8};
    check_arr("叶子上沉：不动", a3, w3, 3);

    int a4[] = {9, 8, 7, 6};
    sift_down(a4, 4, 3);
    int w4[] = {9, 8, 7, 6};
    check_arr("最后一个节点（没有孩子）：不动", a4, w4, 4);

    int a5[] = {5, 9, 10};
    sift_down(a5, 3, 0);
    int w5[] = {10, 9, 5};
    check_arr("两个孩子时挑大的：10 9 5", a5, w5, 3);
}

static void test_build(void)
{
    printf("[3] heap_build\n");
    int a[] = {3, 1, 4, 1, 5, 9, 2, 6};
    heap_build(a, 8);
    CHECK(is_heap(a, 8), "3 1 4 1 5 9 2 6 建堆：满足大根堆");

    int copy[8];
    for (int i = 0; i < 8; i++) copy[i] = a[i];
    qsort(copy, 8, sizeof(int), cmp_int);
    int want[] = {1, 1, 2, 3, 4, 5, 6, 9};
    check_arr("建堆只换位置、不丢元素", copy, want, 8);

    int b[] = {9, 8, 7, 6, 5, 4};
    heap_build(b, 6);
    CHECK(is_heap(b, 6), "已经是大根堆：建完还是它");

    int c[] = {42};
    heap_build(c, 1);
    CHECK(is_heap(c, 1), "单元素建堆");

    heap_build(NULL, 0);
    CHECK(1, "空数组建堆：不崩");

    int d[] = {1, 2, 3, 4, 5, 6, 7};
    heap_build(d, 7);
    CHECK(is_heap(d, 7) && d[0] == 7, "递增数组建堆：堆顶是 7");
}

static void test_push(void)
{
    printf("[4] heap_push\n");
    int a[8] = {9, 5, 8};
    int n = 3;
    CHECK(heap_push(a, &n, 8, 10) == 1, "插入 10：成功");
    int w1[] = {10, 9, 8, 5};
    check_arr("插入 10 后：10 9 8 5", a, w1, 4);
    CHECK(n == 4, "插入后 n = 4");

    CHECK(heap_push(a, &n, 4, 7) == 0, "满了（cap=4）：返回 0");
    CHECK(n == 4 && is_heap(a, 4), "满了：数组不变，还是堆");

    int b[16] = {0};
    int m = 0;
    int vals[] = {4, 2, 8, 1, 9, 3, 7, 5, 6};
    int ok = 1;
    for (int i = 0; i < 9; i++) ok = ok && (heap_push(b, &m, 16, vals[i]) == 1);
    CHECK(ok && m == 9, "连续插入 9 个：全成功，n = 9");
    CHECK(is_heap(b, 9) && b[0] == 9, "连续插入后：是大根堆，堆顶 9");
}

static void test_pop(void)
{
    printf("[5] heap_pop\n");
    int a[] = {9, 8, 7, 6, 5, 4};
    int n = 6;
    int got[6], v = 0, ok = 1;
    for (int i = 0; i < 6; i++) {
        ok = ok && (heap_pop(a, &n, &v) == 1);
        got[i] = v;
        if (!is_heap(a, n)) ok = 0;
    }
    int want[] = {9, 8, 7, 6, 5, 4};
    CHECK(ok, "连续弹出 6 次：每次都成功，弹完仍是大根堆");
    check_arr("弹出顺序 = 降序 9 8 7 6 5 4", got, want, 6);
    CHECK(n == 0, "弹完 n = 0");

    CHECK(heap_pop(a, &n, &v) == 0, "空堆弹出：返回 0");

    int b[1] = {5};
    int m = 1;
    CHECK(heap_pop(b, &m, &v) == 1 && v == 5 && m == 0, "只有一个元素：弹出它，n = 0");
}

static void test_sort(void)
{
    printf("[6] heap_sort\n");
    int a[] = {4, 1, 7, 3, 9, 2};
    heap_sort(a, 6);
    int w1[] = {1, 2, 3, 4, 7, 9};
    check_arr("4 1 7 3 9 2 堆排：升序 1 2 3 4 7 9", a, w1, 6);

    int b[] = {5, 5, 3};
    heap_sort(b, 3);
    int w2[] = {3, 5, 5};
    check_arr("有重复值：3 5 5", b, w2, 3);

    int c[] = {42};
    heap_sort(c, 1);
    CHECK(c[0] == 42, "单元素：不动");

    heap_sort(NULL, 0);
    CHECK(1, "空数组：不崩");

    int d[] = {1, 2, 3, 4, 5};
    heap_sort(d, 5);
    int w3[] = {1, 2, 3, 4, 5};
    check_arr("已经是升序：排完还是 1 2 3 4 5", d, w3, 5);
}

int main(void)
{
    printf("=== C 关 W2-1：堆 ===\n\n");
    test_sift_up();
    printf("\n");
    test_sift_down();
    printf("\n");
    test_build();
    printf("\n");
    test_push();
    printf("\n");
    test_pop();
    printf("\n");
    test_sort();
    printf("\n");
    if (fails == 0) printf("\xE2\x9C\x85 全部通过\n");
    else printf("\xE2\x9D\x8C 失败 %d 条\n", fails);
    return fails ? 1 : 0;
}
