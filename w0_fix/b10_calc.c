/* ============================================================
 * B 关 W2-7：用栈写计算器（中缀 → 后缀 → 求值）
 *
 * 【今天练的只有一件事】
 *   中缀表达式 3*(4+5)-6/2 人看着舒服，机器却不好直接算：括号和优先级
 *   到处插队。后缀表达式（逆波兰）没有括号、不用管优先级，从左往右
 *   见到运算符就把前两个数拿出来算 —— 这就是用栈的完美场景。
 *
 *   所以整件事拆成两半：
 *     ① 中缀 → 后缀：用「运算符栈」重新排队
 *     ② 后缀 → 数值：用「操作数栈」一路算下去
 *
 * 【约定一：支持的表达式】
 *   只支持 + - * / 四个二元运算符、圆括号、非负整数。
 *   数字可以多位（12、340）；可以带空格（"1 + 2" 和 "1+2" 一样）。
 *   **不处理一元负号**：-3+5 这种不认，请写 0-3+5。
 *   整数除法向零取整：7/2 == 3。
 *   长度上限：infix 不超过 500 个字符，数字总个数不超过 200 个。
 *
 * 【约定二：中缀转后缀的输出格式】
 *   写进 out 的是一串 **token**，token 之间用空格分开，末尾也留一个空格。
 *   例："3*(4+5)-6/2"  →  "3 4 5 + * 6 2 / - "
 *   测试比对的是**拆分后的 token 序列**，不是逐字符，所以多几个空格不扣分。
 *
 * 【约定三：返回值】（1 = 成功，0 = 失败）
 *   prec(op)                   ：+ - 返回 1，* / 返回 2，其他（含括号）返回 0
 *   apply_op(a, b, op, out)    ：a op b 的结果写 *out 返回 1；
 *                                除数为 0 / 非法运算符 / out 为 NULL 返回 0 且**不动 *out**
 *   infix_to_postfix(infix, out, out_cap)
 *                              ：1 成功，后缀串写进 out（含 '\0'）。
 *                                0 失败（表达式非法 / out 太小 / 参数 NULL），此时 out 内容无意义
 *   eval_postfix(postfix, res) ：1 成功并写 *res；0 失败（空串 / 栈不够 / 除零 / 最后不是剩 1 个数），
 *                                **失败时不许动 *res**
 *   calc(infix, res)           ：已经给好了，不用写
 *
 * 【约定四：所有权】
 *   两个栈由 create 申请、destroy 释放。**每条失败路径上都要先 cs_destroy / is_destroy
 *   再 return 0**，否则 valgrind 会报 still reachable（这次专门盯这一项）。
 *   out / result 指向的内存是调用方的，函数里只写不 free。
 *
 * 【算法怎么走（思路，代码自己写）】
 *   ① 中缀 → 后缀（运算符栈 ops）
 *      - 遇到数字：把整个数字读完，直接输出
 *      - 遇到 '('：直接压栈
 *      - 遇到 ')'：一直弹出并输出，直到弹到 '('；弹出 '(' 就扔掉（后缀里不要括号）
 *      - 遇到运算符：先把它"前面优先级 >= 自己"的运算符全弹出输出，再把自己压栈
 *        （"=" 这个条件就是左结合：8-3-2 才会是 (8-3)-2）
 *      - 扫完：把栈里剩下的运算符全部弹出输出
 *   ② 后缀 → 数值（操作数栈 st）
 *      - 遇到数字：读完压栈
 *      - 遇到运算符：弹两个，**先弹出的是右操作数**，算完压回去
 *      - 结束时栈里必须正好剩 1 个数，那就是答案
 *
 * 【老坑预警】
 *   1. 多位数只读了第一位就输出（12 变成 1 2）
 *   2. 后缀求值弹出来直接按 (a op b) 算，忘了先弹的是 b
 *   3. 遇到 ')' 时把 '(' 也当成运算符弹出输出了
 *   4. 是 '<' 还是 '<='：写成 '<' 会让 8-3-2 算成 8-(3-2)=7
 *   5. 失败路径提前 return，忘了 destroy 栈（valgrind 会抓）
 *
 * 规则：只填 4 个函数体（标了 TODO 的），测试不要改。
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ==================== 现成的两个小栈（不用写） ==================== */

typedef struct {
    char *data;
    int   top;      /* 栈里元素个数；栈顶元素是 data[top - 1] */
    int   cap;
} CharStack;

typedef struct {
    int *data;
    int  top;
    int  cap;
} IntStack;

CharStack *cs_create(int cap)
{
    if (cap < 1) return NULL;
    CharStack *s = (CharStack *)malloc(sizeof(CharStack));
    if (s == NULL) return NULL;
    s->data = (char *)malloc(sizeof(char) * (size_t)cap);
    if (s->data == NULL) { free(s); return NULL; }
    s->cap = cap;
    s->top = 0;
    return s;
}

void cs_destroy(CharStack *s)
{
    if (s == NULL) return;
    free(s->data);
    free(s);
}

int cs_push(CharStack *s, char c)//入栈
{
    if (s == NULL || s->top >= s->cap) return 0;
    s->data[s->top++] = c;
    return 1;
}

int cs_pop(CharStack *s, char *out)//出栈
{
    if (s == NULL || out == NULL || s->top == 0) return 0;
    *out = s->data[--s->top];
    return 1;
}

int cs_peek(CharStack *s, char *out)//取栈顶
{
    if (s == NULL || out == NULL || s->top == 0) return 0;
    *out = s->data[s->top - 1];
    return 1;
}

int cs_empty(CharStack *s)//判栈空
{
    if (s == NULL) return -1;
    return s->top == 0;
}

//-----------------------------运算符栈和操作数栈的分界线---------------------------

IntStack *is_create(int cap)
{
    if (cap < 1) return NULL;
    IntStack *s = (IntStack *)malloc(sizeof(IntStack));
    if (s == NULL) return NULL;
    s->data = (int *)malloc(sizeof(int) * (size_t)cap);
    if (s->data == NULL) { free(s); return NULL; }
    s->cap = cap;
    s->top = 0;
    return s;
}

void is_destroy(IntStack *s)
{
    if (s == NULL) return;
    free(s->data);
    free(s);
}

int is_push(IntStack *s, int v)
{
    if (s == NULL || s->top >= s->cap) return 0;
    s->data[s->top++] = v;
    return 1;
}

int is_pop(IntStack *s, int *out)
{
    if (s == NULL || out == NULL || s->top == 0) return 0;
    *out = s->data[--s->top];
    return 1;
}

/* ==================== 你要写的 4 个函数 ==================== */

/* ---------- 1. 优先级 ----------
 * '+' '-' → 1；'*' '/' → 2；其它（含括号）→ 0
 */
int prec(char op)//后缀求值的时候用
{
    if(op == '+' || op == '-'){ return 1; }
    if(op == '*' || op == '/'){ return 2; }

    return 0;
}

/* ---------- 2. 算一次 a op b ----------
 * 结果写 *out 并返回 1；b 为 0 的除法、不认识的运算符、out 为 NULL 都返回 0，
 * 且失败时不许动 *out
 */
int apply_op(int a, int b, char op, int *out)//也是后缀求值的时候用
{
    //if(b == 0 || out == NULL ){ return 0; }  错误写法：只有除法要这么用
    if( out == NULL){ return 0; }
    switch(op) {
        case'+' :*out = a + b; return 1;

        case'-' :*out = a - b; return 1;

        case'*' :*out = a * b; return 1;

        case'/' :if(b == 0){ return 0; }
        else{ *out = a / b; }
        return 1;

        default: return 0;
    }
    return 0;
}

/* ---------- 3. 中缀 → 后缀 ----------
 * infix ：以 '\0' 结尾的表达式，可能有空格
 * out   ：输出缓冲区，容量 out_cap（含 '\0' 的位置）
 * 返回 1 成功 / 0 失败。失败包括：参数为 NULL、out_cap 太小、
 * 表达式非法（空串、括号不配、两个数字挨着、出现不认识的字符、末尾是运算符）
 */

int infix_to_postfix(const char *infix, char *out, int out_cap)
{
    if(infix == NULL || out == NULL || infix[0] == '\0'){ return 0; }
    CharStack *S = cs_create(256);//这里不用out_cap作为栈的大小：可能不够
    if(S == NULL){ return 0; }

    int expect_num = 1;
    int i = 0;//读入  如果有两个数组要遍历，尽量用两个不同的下表，否则会出错
    int n = 0;//写出

    while(infix[i] != '\0'){
        char c = infix[i]; //单纯为了写的方便点，但是后面的逻辑可能会出问题，求稳还是直接写infix[i]好
        if(infix[i] == ' '){ i++; continue; }//开头空格跳过

        if(infix[i] <= '9' && c >= '0'){  //写入数字
            if(expect_num == 0){ cs_destroy(S); return 0; }//防止前面是 数字 和  ）
            while(infix[i] <= '9' && infix[i] >= '0'){
                if(n + 2> out_cap){ cs_destroy(S); return 0; }//防止越界写入
                out[n++] = infix[i++];
            }
            expect_num = 0; //改一下状态
            out[n++] = ' ';
        }else if(c == '('){ //前面合法的只能是运算符
            if(expect_num == 0){ cs_destroy(S); return 0; }//防止前面是数字 和 ）
            if(!cs_push(S,c)){ cs_destroy(S); return 0; } // 进行压栈操作
            expect_num = 1; //改状态机
            i++; //读完向后移一位
        }else if(c == ')'){ //前面合法的只能是数字
            if( expect_num == 1){ cs_destroy(S); return 0; } //防止前面是运算符和（
                while(1){
                    char top;
                    if(!cs_pop(S,&top)){ cs_destroy(S); return 0; } //取栈顶操作
                    if(n+2 > out_cap){ cs_destroy(S); return 0; } //防止越界写入
                    if(top == '('){ break; } //读到（ 就停
                    out[n++] = top;
                    out[n++] = ' '; //对装后缀的数组进行操作
                }
                i++; //读完后移一位
                expect_num = 0; //改一下状态机
        }else if(c == '+' || c == '-' || c == '*' || c == '/'){ //前面只能是数字和 ）
            if (expect_num == 1) { cs_destroy(S); return 0; } //防止前面是（
            while(1){     //循环写入out数组，先在里面根据优先级对out进行写入，出去之后再进行压栈操作
                char top;
                if (!cs_peek(S, &top)) break; //依旧取栈顶，判空
                if (top == '(') break; //遇到（ ，直接停止写入操作，快进到压栈，直到遇到）前，
                                //不论哪个运算符都是直接压栈，这里如果是（后秒接），那么前面的判异机制直接return
                if (prec(top) < prec(c)) break; //优先级比栈顶高，直接压栈
                cs_pop(S, &top); //优先级比栈顶低，取栈顶到优先级比现在的运算符低，否则直接全取出来
                if (n + 2 > out_cap) { cs_destroy(S); return 0; } //防止越界写入
                out[n++] = top;
                out[n++] = ' ';
            }
            if (!cs_push(S, c)) { cs_destroy(S); return 0; } //防栈满
            expect_num = 1; //改状态机
            i++; //读完后移一位
        } else {
            cs_destroy(S);//非法字符，毁栈return 0
            return 0;                             /* ← 非法字符 */
        }
    }

    if(expect_num == 1){ cs_destroy(S); return 0; } //防止栈里面剩一个运算符或者（

    while(!cs_empty(S)){ //把栈清空,还是需要前面那个if，否则会把运算符加到最后
        char top;
        cs_pop(S,&top);
        if(top == '('){ cs_destroy(S); return 0; }
        if(n + 2> out_cap){ cs_destroy(S); return 0; }
        out[n++] = top;
        out[n++] = ' ';
    }

    out[n] = '\0'; //一定要记得手动结束
    cs_destroy(S);
    return 1;
}

/* ---------- 4. 后缀 → 数值 ----------
 * postfix：token 之间用空格分开的后缀串（就是上面 infix_to_postfix 的输出）
 * result ：成功后写答案
 * 返回 1 成功 / 0 失败（空串、运算符不够两个数、除数为 0、结束时不是剩 1 个数）
 */
int eval_postfix(const char *postfix, int *result)
{
    if(postfix == NULL || result == NULL){ return 0; }
    IntStack *I = is_create(200);
    if(I == NULL){ return 0; }

    int i = 0,sign = 0;
    while(postfix[i] != '\0'){
        if(postfix[i] == ' '){ i++; continue; } //空格跳过，后移一位
            if (postfix[i] <= '9' && postfix[i] >= '0') {
            int num = 0;
            while (postfix[i] <= '9' && postfix[i] >= '0') {
                num = num * 10 + (postfix[i] - '0');    //把一个个字符换成原来表达的数字
                i++; //读完后移一位
            }
            if (!is_push(I, num)) { is_destroy(I); return 0; } //压栈，防栈满了
            sign = 1;      //改标志，确定不是空串                              /* ← 补 */
        }else{
            int a,b,v;
            if(!is_pop(I,&b)){ is_destroy(I); return 0; }//防止少右操作数
            if(!is_pop(I,&a)){ is_destroy(I); return 0; }//防止少左操作数
            if(!apply_op(a,b,postfix[i++],&v)){ is_destroy(I); return 0; }//防止运算时的异常操作
            is_push(I,v); //把计算完的结果压回栈里面
            sign = 1; //改状态，防空串
        }
    }
    if(sign == 0){ is_destroy(I); return 0; } //空串异常
    if(I->top != 1){ is_destroy(I); return 0;} //栈里面存的不是最终结果的一个数，可能多，可能少
    is_pop(I,result); //把结果给result带回去
    is_destroy(I);

    return 1; //正常结束
}

/* ---------- 5. 一步到位（已给好，不用写） ---------- */
int calc(const char *infix, int *result)
{
    char postfix[2048];

    if (infix == NULL || result == NULL) return 0;
    if (infix_to_postfix(infix, postfix, (int)sizeof(postfix)) != 1) return 0;
    return eval_postfix(postfix, result);
}

/* ==================== 测试（不要改） ==================== */

static int fails = 0;
#define CHECK(cond, msg) do { \
    if (cond) printf("  \xE2\x9C\x85 %s\n", msg); \
    else { printf("  \xE2\x9D\x8C %s\n", msg); fails++; } \
} while (0)

/* 把带空格的串拆成 token，返回 token 个数；超过 max 返回 -1 */
static int split_tokens(const char *s, char tok[][32], int max)
{
    int n = 0, i = 0;
    while (s[i] != '\0') {
        while (s[i] == ' ' || s[i] == '\t' || s[i] == '\n') i++;
        if (s[i] == '\0') break;
        if (n >= max) return -1;
        int k = 0;
        while (s[i] != '\0' && s[i] != ' ' && s[i] != '\t' && s[i] != '\n') {
            if (k < 31) tok[n][k++] = s[i];
            i++;
        }
        tok[n][k] = '\0';
        n++;
    }
    return n;
}

static int same_tokens(const char *got, const char *expect)
{
    char ga[80][32], ea[80][32];
    int ng = split_tokens(got, ga, 80);
    int ne = split_tokens(expect, ea, 80);
    if (ng < 0 || ne < 0 || ng != ne) return 0;
    for (int i = 0; i < ng; i++) if (strcmp(ga[i], ea[i]) != 0) return 0;
    return 1;
}

static void to_postfix(const char *infix, const char *expect, const char *msg)
{
    char buf[2048];
    buf[0] = '\0';
    int ok = infix_to_postfix(infix, buf, (int)sizeof(buf));
    CHECK(ok == 1 && same_tokens(buf, expect), msg);
}

static void bad_postfix(const char *infix, const char *msg)
{
    char buf[2048];
    buf[0] = '\0';
    CHECK(infix_to_postfix(infix, buf, (int)sizeof(buf)) == 0, msg);
}

static void test_prec(void)
{
    printf("[1] prec：优先级表\n");
    CHECK(prec('+') == 1, "prec('+') == 1");
    CHECK(prec('-') == 1, "prec('-') == 1");
    CHECK(prec('*') == 2, "prec('*') == 2");
    CHECK(prec('/') == 2, "prec('/') == 2");
    CHECK(prec('(') == 0, "prec('(') == 0（括号不参与优先级比较）");
    CHECK(prec(')') == 0, "prec(')') == 0");
    CHECK(prec('A') == 0, "prec('A') == 0（不认识的字符也是 0）");
}

static void test_apply(void)
{
    printf("[2] apply_op：单次四则\n");
    int v = -1;
    CHECK(apply_op(3, 4, '+', &v) == 1 && v == 7, "3 + 4 = 7");
    v = -1;
    CHECK(apply_op(10, 3, '-', &v) == 1 && v == 7, "10 - 3 = 7");
    v = -1;
    CHECK(apply_op(3, 4, '*', &v) == 1 && v == 12, "3 * 4 = 12");
    v = -1;
    CHECK(apply_op(8, 2, '/', &v) == 1 && v == 4, "8 / 2 = 4");
    v = -1;
    CHECK(apply_op(7, 2, '/', &v) == 1 && v == 3, "7 / 2 = 3（整除，向零取整）");
    v = -1;
    CHECK(apply_op(0, 5, '-', &v) == 1 && v == -5, "0 - 5 = -5（结果是负数也要对）");
    v = -1;
    CHECK(apply_op(7, 0, '+', &v) == 1 && v == 7, "7 + 0 = 7（b 为 0 只有除法才失败，加减乘都正常）");

    v = -999;
    CHECK(apply_op(7, 0, '/', &v) == 0, "7 / 0：除数为 0，返回 0");
    CHECK(v == -999, "7 / 0 失败时不许动 *out");
    v = -999;
    CHECK(apply_op(1, 2, '%', &v) == 0, "不认识的运算符 '%'：返回 0");
    CHECK(apply_op(1, 2, '+', NULL) == 0, "out 为 NULL：返回 0");
}

static void test_convert(void)
{
    printf("[3] infix_to_postfix：中缀转后缀\n");
    to_postfix("3+4", "3 4 +", "3+4 → 3 4 +");
    to_postfix("1+2*3", "1 2 3 * +", "1+2*3 → 1 2 3 * +（先乘后加）");
    to_postfix("3*(4+5)-6/2", "3 4 5 + * 6 2 / -", "3*(4+5)-6/2 → 3 4 5 + * 6 2 / -");
    to_postfix("(1+2)*(3+4)", "1 2 + 3 4 + *", "(1+2)*(3+4) → 1 2 + 3 4 + *");
    to_postfix("8-3-2", "8 3 - 2 -", "8-3-2 → 8 3 - 2 -（左结合，不能变成 8 3 2 - -）");
    to_postfix("8/4/2", "8 4 / 2 /", "8/4/2 → 8 4 / 2 /（左结合）");
    to_postfix("12+34*56", "12 34 56 * +", "12+34*56 → 12 34 56 * +（多位数不能被拆开）");
    to_postfix("((1+2))", "1 2 +", "((1+2)) → 1 2 +（多余的括号扔掉）");
    to_postfix("1 + 2 * 3", "1 2 3 * +", "带空格：1 + 2 * 3 与 1+2*3 一样");
    to_postfix("100", "100", "单个数字：100 → 100");
    to_postfix("2*(3+4)*5", "2 3 4 + * 5 *", "2*(3+4)*5 → 2 3 4 + * 5 *");
}

static void test_convert_bad(void)
{
    printf("[4] infix_to_postfix：非法表达式必须返回 0\n");
    bad_postfix("1+", "1+：末尾是运算符");
    bad_postfix("(1+2", "(1+2：左括号没闭合");
    bad_postfix("1+2)", "1+2)：右括号没得配");
    bad_postfix("", "空串");
    bad_postfix("abc", "abc：不认识的字符");
    bad_postfix("1++2", "1++2：连续两个运算符");
    bad_postfix("1 2", "1 2：两个数字挨着，中间没有运算符");
    bad_postfix("()", "()：空括号");

    char buf[2048];
    CHECK(infix_to_postfix(NULL, buf, (int)sizeof(buf)) == 0, "infix 为 NULL：返回 0");
    CHECK(infix_to_postfix("1+2", NULL, 100) == 0, "out 为 NULL：返回 0");
    char small[4];
    CHECK(infix_to_postfix("1+2", small, (int)sizeof(small)) == 0,
          "out 只有 4 字节，装不下 \"1 2 + \"：返回 0（不许越界写）");
}

static void test_eval(void)
{
    printf("[5] eval_postfix：后缀求值\n");
    int v = 0;
    CHECK(eval_postfix("3 4 +", &v) == 1 && v == 7, "\"3 4 +\" → 7");
    v = 0;
    CHECK(eval_postfix("3 4 5 + *", &v) == 1 && v == 27, "\"3 4 5 + *\" → 27（先弹的是右操作数）");
    v = 0;
    CHECK(eval_postfix("8 4 /", &v) == 1 && v == 2, "\"8 4 /\" → 2");
    v = 0;
    CHECK(eval_postfix("8 4 / 2 /", &v) == 1 && v == 1, "\"8 4 / 2 /\" → 1（从左往右）");
    v = 0;
    CHECK(eval_postfix("5", &v) == 1 && v == 5, "\"5\" → 5（只有一个数）");
    v = 0;
    CHECK(eval_postfix("10", &v) == 1 && v == 10, "\"10\" → 10（多位数）");
    v = 0;
    CHECK(eval_postfix("3 4 + 5 *", &v) == 1 && v == 35, "\"3 4 + 5 *\" → 35");

    v = -999;
    CHECK(eval_postfix("", &v) == 0 && v == -999, "空串：返回 0，且不动 *result");
    v = -999;
    CHECK(eval_postfix("3 +", &v) == 0 && v == -999, "\"3 +\"：栈里不够两个数，返回 0");
    v = -999;
    CHECK(eval_postfix("3 4 5 +", &v) == 0 && v == -999, "\"3 4 5 +\"：最后剩两个数，返回 0");
    v = -999;
    CHECK(eval_postfix("7 0 /", &v) == 0 && v == -999, "\"7 0 /\"：除零，返回 0 且不动 *result");
    CHECK(eval_postfix(NULL, &v) == 0, "postfix 为 NULL：返回 0");
    CHECK(eval_postfix("3 4 +", NULL) == 0, "result 为 NULL：返回 0");
}

static void test_calc(void)
{
    printf("[6] calc：中缀一步到位\n");
    int v = 0;
    CHECK(calc("3*(4+5)-6/2", &v) == 1 && v == 24, "3*(4+5)-6/2 = 24");
    v = 0;
    CHECK(calc("1+2*3", &v) == 1 && v == 7, "1+2*3 = 7");
    v = 0;
    CHECK(calc("(1+2)*(3+4)", &v) == 1 && v == 21, "(1+2)*(3+4) = 21");
    v = 0;
    CHECK(calc("100-1-2", &v) == 1 && v == 97, "100-1-2 = 97（左结合）");
    v = 0;
    CHECK(calc("7/2", &v) == 1 && v == 3, "7/2 = 3（整除）");
    v = 0;
    CHECK(calc("42", &v) == 1 && v == 42, "42 = 42（就是一个数）");
    v = 0;
    CHECK(calc("((2+3)*4-6)/2", &v) == 1 && v == 7, "((2+3)*4-6)/2 = 7");
    v = 0;
    CHECK(calc("9*9*9", &v) == 1 && v == 729, "9*9*9 = 729");
    v = 0;
    CHECK(calc("2*(3+(4*5-6)/2)", &v) == 1 && v == 20, "2*(3+(4*5-6)/2) = 20（嵌套括号）");
    v = 0;
    CHECK(calc("((((((1+1))))))", &v) == 1 && v == 2, "六层括号：((((((1+1)))))) = 2");
    v = 0;
    CHECK(calc("1+2+3+4+5+6+7+8+9+10+11+12+13+14+15+16+17+18+19+20", &v) == 1 && v == 210,
          "20 个数相加 = 210（长表达式不炸缓冲区）");

    v = -999;
    CHECK(calc("1/0", &v) == 0 && v == -999, "1/0：返回 0，且不动 *result");
    v = -999;
    CHECK(calc("", &v) == 0 && v == -999, "空串：返回 0");
    v = -999;
    CHECK(calc("1+", &v) == 0 && v == -999, "1+：返回 0");
    CHECK(calc(NULL, &v) == 0, "infix 为 NULL：返回 0");
    CHECK(calc("1+2", NULL) == 0, "result 为 NULL：返回 0");
}

int main(void)
{
    printf("=== B 关 W2-7：用栈写计算器（中缀 → 后缀 → 求值）===\n\n");
    test_prec();
    test_apply();
    test_convert();
    test_convert_bad();
    test_eval();
    test_calc();
    printf("\n=== 失败项：%d ===\n", fails);
    if (fails == 0) printf("全过。\n");
    return fails == 0 ? 0 : 1;
}
