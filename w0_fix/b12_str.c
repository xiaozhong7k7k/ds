/* ============================================================
 * B 关 W3-1：串（原地操作 + BF 匹配 + next 数组）
 *
 * 【今天练的只有一件事】
 *   串和链表最大的区别：它有"连续"这个性质。
 *   所以串的题几乎全是一个套路——**两个下标**：
 *     i 读到哪里了，j 写到哪里了（或者 j 在对齐到哪一位）。
 *   把这两个下标管住，串的题就没有难的。
 *
 * 【表示法】
 *   全部用 C 字符串：char 数组，以 '\0' 结尾，不用结构体。
 *   空串 "" 是合法输入（长度为 0）。
 *   参数里 const char * 表示只读，char * 表示允许原地改。
 *
 * 【下标】
 *   一律从 0 开始。
 *   返回下标类函数（str_index_bf）：找不到返回 -1。
 *   返回长度类函数（str_remove_char）：返回删除之后的长度。
 *
 * 【返回值】
 *   str_reverse(s)               ：无返回值；s 为 NULL 直接返回
 *   str_index_bf(text, pat)      ：pat 第一次出现的下标；找不到 -1；
 *                                  text 或 pat 为 NULL → -1；
 *                                  pat 为空串 → 0（空串在任何位置都算出现）
 *   str_count(text, pat)         ：pat 在 text 里出现的次数，**不重叠**；
 *                                  text/pat 为 NULL 或 pat 为空串 → 0
 *   str_remove_char(s, c)        ：原地删掉所有 c，返回新长度；s 为 NULL → -1
 *   build_next(pat, next)        ：把 next 数组填好；pat 为空或参数 NULL 直接返回
 *
 * 【所有权】
 *   这五个函数**都不 malloc、不 free**，全部原地操作。
 *   缓冲区归调用者，函数只负责改内容 / 写结果。
 *   所以这一节没有 valgrind 泄漏问题——但数组越界照样会炸。
 *
 * 【next 数组的约定（重要，别用别的版本）】
 *   教材版：next[0] = -1。
 *   next[j] = 子串 pat[0..j-1] 的「最长相等前后缀」长度。
 *   例：pat = "ababaca" → next = {-1, 0, 0, 1, 2, 3, 0}
 *       j=0 固定 -1
 *       j=1 "a"        → 0
 *       j=2 "ab"       → 0
 *       j=3 "aba"      → 1   ("a")
 *       j=4 "abab"     → 2   ("ab")
 *       j=5 "ababa"    → 3   ("aba")
 *       j=6 "ababac"   → 0
 *
 * 【老坑预警】
 *   1. 空串和 NULL 是两回事："" 要正常跑，NULL 要提前返回
 *   2. 写指针 w 永远不能超过读指针 r（原地删除类）
 *   3. 删完要补 '\0'——不补，原串尾巴还在
 *   4. BF 匹配外层循环的上界是 i + m <= n，写成 i < n 会越界读
 *   5. next 的循环是 i < n-1（每轮填的是 next[i+1]），写成 i < n 会多写一格
 *   6. 求长度别调 strlen 也行，但自己写一遍更稳（这节就是练指针）
 *
 * 规则：只填 5 个函数体（标了 TODO 的），测试不要改。
 * ============================================================ */
#include <stdio.h>
#include <string.h>

/* ==================== 你要写的 5 个函数 ==================== */

/* ---------- 1. 原地反转 ----------
 * "hello" → "olleh"；空串不动；s 为 NULL 直接返回
 * 只能原地交换，不许开新数组
 */
void str_reverse(char *s)
{
    if(s == NULL){ return ; }
    if(s[0] == '\0'){ return ; }
    //int len = strlen(s);
    int len = 0;
    while(s[len] != '\0'){ len++; }

    for(int i = 0, j = len-1; i < (len/2) ; i++,j--){//判断条件不能是<=.否则长度为2时会重新换回来
        char ch = s[j];
        s[j] = s[i];
        s[i] = ch;
    }
}

/* ---------- 2. BF 匹配 ----------
 * text 里找 pat 第一次出现的位置。
 * 思路：i 从 0 到 n-m，每个 i 上拿 j 逐位比；比完 m 位全等就是命中。
 * 复杂度 O(n*m)，够了；KMP 是它的优化版。
 */
int str_index_bf(const char *text, const char *pat)
{
    if( text == NULL || pat == NULL){ return -1; }
    if(pat[0] == '\0'){ return 0; }
    
    int n = strlen(text);
    int m = strlen(pat);

    //以i为扫描指针，i回位+1还是+2由以什么为基决定
    int i = 0,j = 0;
    while(i < n && j < m){
        if(text[i] == pat[j]){ ++i; ++j; }
        else{ i = i-j+1; j = 0; }
    }
    //以i为窗口指针
    //for (int i = 0; i + m <= n; i++) {
    //  int j = 0;
    //  while (j < m && text[i + j] == pat[j]) j++;
    //  if (j == m) return i;
    //  }
    //return -1;


    if(j == m){ return i-m; }//以0为基时，条件就是==
    
    return -1;
}

/* ---------- 3. 数出现次数（不重叠） ----------
 * "aaaa" 里数 "aa" → 2（不是 3）
 * 命中之后 i 直接跳过整个 pat，这就是"不重叠"
 */
int str_count(const char *text, const char *pat)
{
    if(text == NULL || pat == NULL){ return 0; }
    if(pat[0] == '\0'){ return 0; }

    int n = strlen(text);
    int m = strlen(pat);

    int i = 0,j = 0,count = 0;
    while( i < n ){ //相较于str_index_bf少了个循环条件
        if(text[i] == pat[j]){ ++i; ++j; }
        else{ i = i-j+1; j = 0; }

        if(j == m){ j = 0; ++count;}
    }

    return count;
}

/* ---------- 4. 原地删除某个字符 ----------
 * "banana" 删 'a' → "bnn"，返回 3
 * 两个下标：r 读、w 写。留下来的才搬到 w 位置。
 */
int str_remove_char(char *s, char c)//新字符串\0后的数据不用管，strcat也是从\0开始写，只要用户不用老长度去进行操作
{
    if(s == NULL){ return -1; }
    //int count = 0;
    int r = 0,w = 0;
    
    while(s[r] != '\0'){
        if(s[r] != c){
            s[w] = s[r];
            w++;
        }
        r++;
    }
    
    s[w] = '\0';
    return w;
}

/* ---------- 5. 求 next 数组（KMP 的思想，先不写匹配） ----------
 * next[0] = -1；之后用「自己配自己」的方式递推：
 *   j == -1 或 pat[i] == pat[j] → 两个都前进，next[++i] = ++j
 *   否则 j 回退到 next[j]
 */
void build_next(const char *pat, int *next)
{
    if (pat == NULL || next == NULL) { return; }
    int m = (int)strlen(pat);
    if(m == 0){ return ; }

    next[0] = -1;
    int j = -1;
    int i = 0;

    while(i < m-1){
        if( j == -1 || pat[j] == pat[i]){
            ++i;
            ++j;
            next[i] = j;
        }else{
            j = next[j];
        }
    }
}

/* ==================== 测试（不要改） ==================== */

static int fails = 0;
#define CHECK(cond, msg) do { \
    if (cond) printf("  \xE2\x9C\x85 %s\n", msg); \
    else { printf("  \xE2\x9D\x8C %s\n", msg); fails++; } \
} while (0)

static int streq(const char *a, const char *b)
{
    if (a == NULL || b == NULL) return a == b;
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

static void test_reverse(void)
{
    printf("[1] str_reverse\n");
    char a[] = "hello";
    str_reverse(a);
    CHECK(streq(a, "olleh"), "\"hello\" -> \"olleh\"");

    char b[] = "abc";
    str_reverse(b);
    CHECK(streq(b, "cba"), "\"abc\" -> \"cba\"");

    char c[] = "ab";
    str_reverse(c);
    CHECK(streq(c, "ba"), "\"ab\" -> \"ba\"");

    char d[] = "a";
    str_reverse(d);
    CHECK(streq(d, "a"), "单个字符不变");

    char e[] = "";
    str_reverse(e);
    CHECK(streq(e, ""), "空串不崩");

    str_reverse(NULL);
    CHECK(1, "NULL 不崩");
}

static void test_index_bf(void)
{
    printf("[2] str_index_bf\n");
    CHECK(str_index_bf("abc", "abc") == 0,  "\"abc\" 里找 \"abc\" -> 0");
    CHECK(str_index_bf("abc", "bc") == 1,   "\"abc\" 里找 \"bc\" -> 1");
    CHECK(str_index_bf("abc", "c") == 2,    "\"abc\" 里找 \"c\" -> 2");
    CHECK(str_index_bf("abc", "d") == -1,   "找不到 -> -1");
    CHECK(str_index_bf("abc", "abcd") == -1,"模式比正文长 -> -1");
    CHECK(str_index_bf("ababab", "baba") == 1, "\"ababab\" 里找 \"baba\" -> 1");
    CHECK(str_index_bf("ababab", "abab") == 0, "\"ababab\" 里找 \"abab\" -> 0");
    CHECK(str_index_bf("aaaa", "aa") == 0,  "重叠出现时返回最左边 -> 0");
    CHECK(str_index_bf("abc", "") == 0,     "空模式 -> 0");
    CHECK(str_index_bf("", "a") == -1,      "空正文 -> -1");
    CHECK(str_index_bf("", "") == 0,        "两个空串 -> 0");
    CHECK(str_index_bf(NULL, "a") == -1,    "text 为 NULL -> -1");
    CHECK(str_index_bf("a", NULL) == -1,    "pat 为 NULL -> -1");
    CHECK(str_index_bf("aaaaaaaaab", "aaab") == 6, "长串匹配在末尾 -> 6");
    CHECK(str_index_bf("aaaaab", "aab") == 3, "长串匹配 -> 3");
}

static void test_count(void)
{
    printf("[3] str_count\n");
    CHECK(str_count("aaaa", "aa") == 2,        "\"aaaa\" 数 \"aa\" -> 2（不重叠）");
    CHECK(str_count("aaa", "a") == 3,          "\"aaa\" 数 \"a\" -> 3");
    CHECK(str_count("abcabcabc", "abc") == 3,  "重复三次 -> 3");
    CHECK(str_count("abc", "d") == 0,          "找不到 -> 0");
    CHECK(str_count("abc", "") == 0,           "空模式 -> 0");
    CHECK(str_count("", "a") == 0,             "空正文 -> 0");
    CHECK(str_count(NULL, "a") == 0,           "text 为 NULL -> 0");
    CHECK(str_count("a", NULL) == 0,           "pat 为 NULL -> 0");
    CHECK(str_count("abababa", "aba") == 2,    "\"abababa\" 数 \"aba\" -> 2");
    CHECK(str_count("aaaaa", "aa") == 2,       "\"aaaaa\" 数 \"aa\" -> 2");
}

static void test_remove(void)
{
    printf("[4] str_remove_char\n");
    char a[] = "banana";
    CHECK(str_remove_char(a, 'a') == 3 && streq(a, "bnn"), "\"banana\" 删 'a' -> \"bnn\" (3)");

    char b[] = "abc";
    CHECK(str_remove_char(b, 'x') == 3 && streq(b, "abc"), "删不存在的字符 -> 原样 (3)");

    char c[] = "abc";
    CHECK(str_remove_char(c, 'a') == 2 && streq(c, "bc"), "删头 -> \"bc\" (2)");

    char d[] = "abc";
    CHECK(str_remove_char(d, 'c') == 2 && streq(d, "ab"), "删尾 -> \"ab\" (2)");

    char e[] = "aaa";
    CHECK(str_remove_char(e, 'a') == 0 && streq(e, ""),   "全删光 -> \"\" (0)");

    char f[] = "";
    CHECK(str_remove_char(f, 'a') == 0 && streq(f, ""),   "空串 -> 0");

    char g[] = "a b a";
    CHECK(str_remove_char(g, ' ') == 3 && streq(g, "aba"), "删空格 -> \"aba\" (3)");

    CHECK(str_remove_char(NULL, 'a') == -1, "NULL -> -1");

    char h[] = "banana";
    CHECK(str_remove_char(h, 'b') == 5 && streq(h, "anana"), "删第一个字符 -> \"anana\" (5)");
}

static void test_next(void)
{
    printf("[5] build_next\n");

    int n1[1] = {0};
    build_next("a", n1);
    CHECK(n1[0] == -1, "\"a\" -> {-1}");

    int n2[2] = {0};
    build_next("ab", n2);
    CHECK(n2[0] == -1 && n2[1] == 0, "\"ab\" -> {-1, 0}");

    int n3[3] = {0};
    build_next("abc", n3);
    CHECK(n3[0] == -1 && n3[1] == 0 && n3[2] == 0, "\"abc\" -> {-1, 0, 0}");

    int n4[4] = {0};
    build_next("aaaa", n4);
    CHECK(n4[0] == -1 && n4[1] == 0 && n4[2] == 1 && n4[3] == 2,
          "\"aaaa\" -> {-1, 0, 1, 2}");

    int n5[6] = {0};
    build_next("ababab", n5);
    CHECK(n5[0] == -1 && n5[1] == 0 && n5[2] == 0 &&
          n5[3] == 1  && n5[4] == 2 && n5[5] == 3,
          "\"ababab\" -> {-1, 0, 0, 1, 2, 3}");

    int n6[7] = {0};
    build_next("ababaca", n6);
    CHECK(n6[0] == -1 && n6[1] == 0 && n6[2] == 0 && n6[3] == 1 &&
          n6[4] == 2  && n6[5] == 3 && n6[6] == 0,
          "\"ababaca\" -> {-1, 0, 0, 1, 2, 3, 0}");

    int n7[8] = {0};
    build_next("abcabcab", n7);
    CHECK(n7[0] == -1 && n7[1] == 0 && n7[2] == 0 && n7[3] == 0 &&
          n7[4] == 1  && n7[5] == 2 && n7[6] == 3 && n7[7] == 4,
          "\"abcabcab\" -> {-1, 0, 0, 0, 1, 2, 3, 4}");

    int guard[4] = {7, 7, 7, 7};
    build_next("", guard);
    CHECK(guard[0] == 7, "空模式：一个都不写");
    build_next(NULL, guard);
    CHECK(guard[0] == 7, "pat 为 NULL 不崩");
}

int main(void)
{
    printf("=== B 关 W3-1：串（BF 匹配 + 原地操作 + next 数组）===\n\n");
    test_reverse();
    test_index_bf();
    test_count();
    test_remove();
    test_next();
    printf("\n=== 失败项：%d ===\n", fails);
    if (fails == 0) printf("\xE5\x85\xA8\xE8\xBF\x87\xE3\x80\x82\n");
    return 0;
}
