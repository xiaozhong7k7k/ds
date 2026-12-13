/* ============================================================
 * C 关 W2-2：TopK —— 在 n 个数里找最大 / 最小的 k 个
 *
 * 【今天练的】
 *   TopK 不是"排完序取前 k 个"。整个数组排序是 O(n log n)，而只挑 k 个只要
 *   O(n log k)——面试官问的就是这个差别。
 *
 *   做法：只维护 k 个数。
 *     · 要「最大的 k 个」：维护一个大小为 k 的**小根堆**。
 *       堆顶是这 k 个里最小的；来一个比堆顶大的，就顶掉堆顶。
 *       扫完一遍，堆里剩的就是最大的 k 个。
 *     · 要「最小的 k 个」：反过来，维护大小为 k 的**大根堆**。
 *       来一个比堆顶小的，就顶掉堆顶。
 *
 *   为什么方向是反的？因为你要淘汰的是"当前这 k 个里最该被淘汰的那个"，
 *   它必须待在堆顶——所以堆顶必须是"这 k 个里最差的"。
 *
 * 【表示法】
 *   - 数组由调用方给，下标 0 开始；不带头结点、不 malloc、不 free。
 *   - out 由调用方分配，至少 max(k, 1) 个位置；**可以拿 out 当那 k 个元素的堆**，
 *     写完再原地整理成结果（不要求额外空间）。
 *   - 不许改 a（a 是 const）。
 *
 * 【返回值】
 *   topk_largest / topk_smallest：返回**实际写出的个数**。
 *     · a == NULL、out == NULL、n <= 0、k <= 0 → 返回 0，一个字节都不许写 out
 *     · k > n → 按 n 处理（返回 n）
 *     · 否则返回 k
 *
 * 【输出顺序】（写死，测试按它比）
 *   topk_largest ：out[0] 最大，往后递减（降序）
 *   topk_smallest：out[0] 最小，往后递增（升序）
 *
 * 【老坑预警】
 *   1. 「最大的 k 个」配**小根堆**，别配大根堆——大根堆的顶是最大的，
 *      你根本不知道谁该被淘汰。
 *   2. 堆的大小固定是 k，不要跟着 n 走；`sift_down` 传的是 k，不是 n。
 *   3. 前 k 个要先全部放进堆里**建一次堆**，之后才是逐个比较。
 *   4. 输出顺序：小根堆弹出来是升序，要降序就得从 out 的末尾往前填。
 *   5. 别写 `qsort(a, ...)`——a 是 const，而且那样就不叫 TopK 了。
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>

/* ==================== 你要写的 2 个函数 ==================== */
/* 需要的话自己加 static 辅助函数（小根堆 / 大根堆的 sift_down）。 */

void swap_int(int *a,int *b)
{
    int t = *a;
    *a = *b;
    *b = t;
}
/* ---------- 1. 最大的 k 个（降序） ---------- *///这里用小根堆，用大根堆数组排序时out[0]的位置被占了，就找不到最大值了
static void sift_down(int *a,int i,int n,int sign)
{
    if(a == NULL){return ;}
    int l = 2*i+1,r = 2*i+2,big = i;

    if(sign == 0){
        if(l < n && a[l] < a[big])  big = l;//小的上来
        if(r < n && a[r] < a[big])  big = r;
        if(big == i){return ;}
    }else{
        if(l < n && a[l] > a[big])  big = l;//大的上来
        if(r < n && a[r] > a[big])  big = r;
        if(big == i){return ;}
    }
    swap_int(&a[i],&a[big]);
    sift_down(a,big,n,sign);
}

int topk_largest(const int *a, int n, int k, int *out)
{
    if(a == NULL || out == NULL || n <= 0 || k <= 0){return 0;}

    if(n < k){k = n;}//这里直接改k的话后面就没那么多判断
    for(int i = 0; i < k; i++){//拷贝
        out[i] = a[i];
    }
    for(int i = k/2-1; i >= 0; i--){//建堆
        sift_down(out,i,k,0);
    }

    for(int j = k; j < n; j++){//写入剩余元素
        if(a[j] > out[0]){
            out[0] = a[j];
            sift_down(out,0,k,0);
        }
    }

    for(int i = k-1; i >= 1; i--){//让数组内部呈降序排列
        swap_int(&out[0],&out[i]);
        sift_down(out,0,i,0);//small_sift_down(out,0,k)这么写会导致排序白排
    }
    return k;
}

/* ---------- 2. 最小的 k 个（升序） ---------- */
int topk_smallest(const int *a, int n, int k, int *out)
{
    if(a == NULL || out == NULL || n <= 0 || k <= 0){return 0;}
    
    if(n < k){k = n;}
    for(int i = 0; i < k; i++){//拷贝
        out[i] = a[i];
    }

    for(int i = k/2-1; i >= 0; i--){//建堆
        sift_down(out,i,k,1);
    }

    for(int i = k; i < n; i++){//写入剩余元素
        if(a[i] < out[0]){
            out[0] = a[i];
            sift_down(out,0,k,1);
        }
    }

    for(int i = k-1; i >= 1; i--){
        swap_int(&out[0],&out[i]);
        sift_down(out,0,i,1);
    }
    return k;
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

static int cmp_asc(const void *x, const void *y)
{
    int a = *(const int*)x, b = *(const int*)y;
    return (a > b) - (a < b);
}

static void test_largest_basic(void)
{
    printf("[1] topk_largest 基本\n");
    int a[] = {3, 1, 4, 1, 5, 9, 2, 6};
    int out[8] = {0};

    CHECK(topk_largest(a, 8, 3, out) == 3, "k=3：返回 3");
    int w1[] = {9, 6, 5};
    check_arr("k=3：9 6 5（降序）", out, w1, 3);

    int b[] = {42};
    int o2[1] = {0};
    CHECK(topk_largest(b, 1, 1, o2) == 1 && o2[0] == 42, "单元素 k=1：42");
}

static void test_largest_edge(void)
{
    printf("[2] topk_largest 边界\n");
    int a[] = {3, 1, 4, 1, 5, 9, 2, 6};

    int out[8] = {0};
    CHECK(topk_largest(a, 8, 1, out) == 1 && out[0] == 9, "k=1：只有 9");

    int o2[8] = {0};
    CHECK(topk_largest(a, 8, 8, o2) == 8, "k=n=8：返回 8");
    int w[] = {9, 6, 5, 4, 3, 2, 1, 1};
    check_arr("k=n：整个数组降序", o2, w, 8);

    int o3[20] = {0};
    CHECK(topk_largest(a, 8, 20, o3) == 8, "k>n：按 n 处理，返回 8");
    check_arr("k>n：仍然 8 个、降序", o3, w, 8);
}

static void test_largest_invalid(void)
{
    printf("[3] topk_largest 非法输入\n");
    int a[] = {1, 2, 3};
    int out[3] = {-7, -7, -7};

    CHECK(topk_largest(a, 3, 0, out) == 0, "k=0：返回 0");
    CHECK(out[0] == -7 && out[1] == -7 && out[2] == -7, "k=0：一个字节都没写 out");
    CHECK(topk_largest(a, 0, 2, out) == 0, "n=0：返回 0");
    CHECK(topk_largest(NULL, 3, 2, out) == 0, "a == NULL：返回 0");
    CHECK(topk_largest(a, 3, 2, NULL) == 0, "out == NULL：返回 0");
}

static void test_smallest_basic(void)
{
    printf("[4] topk_smallest 基本\n");
    int a[] = {3, 1, 4, 1, 5, 9, 2, 6};
    int out[8] = {0};

    CHECK(topk_smallest(a, 8, 3, out) == 3, "k=3：返回 3");
    int w[] = {1, 1, 2};
    check_arr("k=3：1 1 2（升序）", out, w, 3);

    int o2[8] = {0};
    CHECK(topk_smallest(a, 8, 4, o2) == 4, "k=4：返回 4");
    int w2[] = {1, 1, 2, 3};
    check_arr("k=4：1 1 2 3", o2, w2, 4);
}

static void test_no_mutate(void)
{
    printf("[5] 不改原数组\n");
    int a[] = {3, 1, 4, 1, 5, 9, 2, 6};
    int copy[8];
    for (int i = 0; i < 8; i++) copy[i] = a[i];

    int out[8];
    topk_largest(a, 8, 3, out);
    topk_smallest(a, 8, 3, out);
    check_arr("两次调用后 a 原样", a, copy, 8);
}

static void test_big(void)
{
    printf("[6] 10 万个数里取前 10（面试原题）\n");
    enum { N = 100000, K = 10 };
    static int a[N];
    static int asc[N];
    static int orig[N];

    unsigned seed = 12345u;
    for (int i = 0; i < N; i++) {
        seed = seed * 1103515245u + 12345u;
        a[i] = (int)((seed >> 16) % 2000001u) - 1000000;
        asc[i] = a[i];
        orig[i] = a[i];
    }
    qsort(asc, N, sizeof(int), cmp_asc);

    int out[K];
    int got = topk_largest(a, N, K, out);
    int ok = (got == K);
    for (int i = 0; i < K && ok; i++) if (out[i] != asc[N - 1 - i]) ok = 0;
    CHECK(ok, "前 10 大 = 排序后的最后 10 个（倒序）");

    int out2[K];
    int got2 = topk_smallest(a, N, K, out2);
    int ok2 = (got2 == K);
    for (int i = 0; i < K && ok2; i++) if (out2[i] != asc[i]) ok2 = 0;
    CHECK(ok2, "前 10 小 = 排序后的前 10 个");

    check_arr("10 万个数跑完，a 没被动过", a, orig, N);
}

static void test_neg_dup(void)
{
    printf("[7] 负数与重复值\n");
    int a[] = {-5, -1, -3, -1, -4};
    int out[5] = {0};
    CHECK(topk_largest(a, 5, 2, out) == 2, "负数 k=2：返回 2");
    int w[] = {-1, -1};
    check_arr("负数 k=2：-1 -1", out, w, 2);

    int b[] = {7, 7, 7, 7};
    int o2[4] = {0};
    CHECK(topk_largest(b, 4, 3, o2) == 3, "全相同 k=3：返回 3");
    int w2[] = {7, 7, 7};
    check_arr("全相同：7 7 7", o2, w2, 3);
}

int main(void)
{
    printf("=== C 关 W2-2：TopK ===\n\n");
    test_largest_basic();
    printf("\n");
    test_largest_edge();
    printf("\n");
    test_largest_invalid();
    printf("\n");
    test_smallest_basic();
    printf("\n");
    test_no_mutate();
    printf("\n");
    test_big();
    printf("\n");
    test_neg_dup();
    printf("\n");
    if (fails == 0) printf("\xE2\x9C\x85 全部通过\n");
    else printf("\xE2\x9D\x8C 失败 %d 条\n", fails);
    return fails ? 1 : 0;
}
