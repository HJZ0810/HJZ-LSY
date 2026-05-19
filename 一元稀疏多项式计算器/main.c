/**
 * ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║                                                                           ║
 * ║              ┌──────────────────────────────────────────┐                 ║
 * ║              │      一 元 稀 疏 多 项 式 计 算 器        │                 ║
 * ║              │   Univariate Sparse Polynomial Calculator │                 ║
 * ║              └──────────────────────────────────────────┘                 ║
 * ║                                                                           ║
 * ║  项目名称：一元稀疏多项式计算器                                             ║
 * ║  课程名称：数据结构课程设计                                                 ║
 * ║  项目编号：Project 02                                                      ║
 * ║                                                                           ║
 * ║  ┌─────────────────────────────────────────────────────────────────────┐  ║
 * ║  │  功能概述                                                            │  ║
 * ║  │  ─────────────────────────────────────────────────────────────────  │  ║
 * ║  │  ● 多项式的创建与销毁（带头结点单链表）                                │  ║
 * ║  │  ● 多项式的输入（键盘 / 文件）与输出（序列格式 / 数学表达式格式）       │  ║
 * ║  │  ● 多项式加法、减法、乘法运算                                         │  ║
 * ║  │  ● 多项式求值（代入 x 计算函数值）                                    │  ║
 * ║  │  ● 多项式求导（计算导函数）                                           │  ║
 * ║  │  ● 多项式交换、复制等辅助操作                                         │  ║
 * ║  └─────────────────────────────────────────────────────────────────────┘  ║
 * ║                                                                           ║
 * ║  ┌─────────────────────────────────────────────────────────────────────┐  ║
 * ║  │  数据结构设计                                                        │  ║
 * ║  │  ─────────────────────────────────────────────────────────────────  │  ║
 * ║  │  采用带头结点的单链表存储多项式，链表按指数降序排列。                    │  ║
 * ║  │  每个结点存储一项：coef（系数）× x^exp（指数）                         │  ║
 * ║  │                                                                    │  ║
 * ║  │  结构示意：[头结点] -> [3x^5] -> [2x^3] -> [-x^1] -> [7x^0] -> NULL│  ║
 * ║  │                                                                    │  ║
 * ║  │  设计理由：                                                         │  ║
 * ║  │  ① 带头结点简化了插入/删除操作的边界判断                              │  ║
 * ║  │  ② 按指数降序排列便于归并运算（加法/减法）和输出格式化                  │  ║
 * ║  │  ③ 链表结构天然支持稀疏存储，不浪费空间存储系数为零的项                 │  ║
 * ║  │  ④ 支持负指数，扩展了多项式的表达范围                                  │  ║
 * ║  └─────────────────────────────────────────────────────────────────────┘  ║
 * ║                                                                           ║
 * ║  ┌─────────────────────────────────────────────────────────────────────┐  ║
 * ║  │  编译标准：C99                                                       │  ║
 * ║  │  编译命令：gcc -std=c99 -Wall -o poly main.c                        │  ║
 * ║  │  运行命令：./poly                                                    │  ║
 * ║  └─────────────────────────────────────────────────────────────────────┘  ║
 * ║                                                                           ║
 * ║  姓名：惠俊卓          学号：424123888888                                  ║
 * ║  班级：华信竞赛队A部    审核：HuiJunzhuo                                  ║
 * ║  学年学期：2025-2026学年第二学期算法复习                                    ║
 * ║                                                                           ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * 设计决策：不引入 math.h
 * ─────────────────────────────────────────────────────────────────
 * 原因：math.h 中的 pow() 和 fabs() 需要链接 -lm，在某些编译环境下
 * 可能导致链接错误。为提高代码的可移植性，自行实现了 my_fabs() 和
 * my_pow() 两个函数，功能完全覆盖本项目需求。
 * ─────────────────────────────────────────────────────────────────
 */

/* ======================== 常量定义 ======================== */

#define MAX_POLYS       10      /* 程序最多同时管理的多项式数量（预留扩展） */
#define FILENAME_LEN    256     /* 文件名缓冲区长度，防止溢出 */
#define EPS             1e-9    /* 浮点数比较精度阈值 */
                                /* 当 |a - b| < EPS 时认为 a ≈ b */
                                /* 选择 1e-9 而非更小的值，兼顾精度与安全性 */

/* ======================== 自定义数学函数 ======================== */

/**
 * my_fabs - 自定义绝对值函数
 * ─────────────────────────────────────────────────────────────────
 * 功能：计算浮点数的绝对值 |x|
 *
 * 参数：
 *   @x  - 输入的浮点数，取值范围为 double 全范围
 *
 * 返回值：
 *   |x|，即 x 的非负值
 *
 * 实现说明：
 *   使用三目运算符，避免分支预测失败的性能损耗。
 *   对于 IEEE 754 标准的 double，-0.0 的比较结果为 false，
 *   因此 my_fabs(-0.0) 返回 -0.0，但这在本项目中无影响。
 */
static double my_fabs(double x)
{
    return x < 0.0 ? -x : x;
}

/**
 * my_pow - 自定义幂函数（快速幂算法）
 * ─────────────────────────────────────────────────────────────────
 * 功能：计算 x 的 n 次幂，即 x^n，其中 n 为整数（可为负数）
 *
 * 参数：
 *   @x  - 底数，double 类型
 *   @n  - 指数，int 类型，可为负数
 *
 * 返回值：
 *   x^n 的结果，double 类型
 *   特殊情况：n=0 时返回 1.0；x=0 且 n<0 时返回 INFINITY
 *
 * 算法思路 —— 快速幂（Binary Exponentiation）：
 *   将指数 n 用二进制表示，通过逐位扫描来减少乘法次数。
 *   例如 x^13 = x^(11012) = x^8 × x^4 × x^1
 *
 *   步骤：
 *   1. 处理 n=0 的特殊情况，直接返回 1.0
 *   2. 若 n<0，记录标志并将 n 取反（最后取倒数）
 *   3. 循环：每次检查 n 的最低位
 *      - 若最低位为 1，将当前 base 累乘到 result
 *      - base 自乘（对应指数翻倍）
 *      - n 右移一位（等价于 n /= 2）
 *   4. 若原始 n 为负，返回 1/result
 *
 * 时间复杂度：O(log n)，其中 n 为指数的绝对值
 * 空间复杂度：O(1)
 *
 * 为什么不用 math.h 的 pow()？
 *   避免链接 -lm，提高跨平台可移植性。
 */
static double my_pow(double x, int n)
{
    if (n == 0) return 1.0;

    /*--- 处理负指数 ---*/
    int neg = 0;
    if (n < 0) {
        neg = 1;
        n = -n;
    }

    /*--- 快速幂核心循环 ---*/
    double result = 1.0;
    double base = x;

    while (n > 0) {
        if (n & 1) {            /* 当前最低位为 1，累乘当前幂 */
            result *= base;
        }
        base *= base;           /* 底数自乘，对应指数翻倍 */
        n >>= 1;                /* 指数右移，检查下一位 */
    }

    return neg ? 1.0 / result : result;
}

/**
 * is_integer - 判断浮点数是否"视觉上"为整数
 * ─────────────────────────────────────────────────────────────────
 * 功能：判断一个 double 值在 EPS 精度内是否等于某个整数
 *
 * 参数：
 *   @x  - 待检测的浮点数
 *
 * 返回值：
 *   1 - x 在精度范围内是整数（可用于整数格式输出）
 *   0 - x 不是整数（需要浮点格式输出）
 *
 * 设计理由：
 *   多项式的系数可能是整数也可能是浮点数。
 *   当系数为整数时（如 3.0），输出 "3" 比 "3.000000" 更美观。
 *   通过此函数判断，实现输出格式的智能切换。
 */
static int is_integer(double x)
{
    return my_fabs(x - (double)(long long)x) < EPS;
}

/* ======================== 数据结构定义 ======================== */

/**
 * PolyNode - 多项式结点结构体
 * ─────────────────────────────────────────────────────────────────
 * 采用单链表结构存储多项式的每一项。每个结点代表多项式中的一个单项式：
 *
 *     coef × x^exp
 *
 * 字段说明：
 *   @coef  - 系数（double 类型），可为任意实数，包括负数和小数
 *   @exp   - 指数（int 类型），可为负数（支持 x^(-1) 等项）
 *   @next  - 指向下一项结点的指针，NULL 表示链表结束
 *
 * 链表组织规则：
 *   1. 使用带头结点的单链表，头结点不存储有效数据
 *   2. 结点按 exp 降序排列（指数大的在前）
 *   3. 链表中不存在 coef 为零的结点（插入时自动合并/删除）
 *
 * 存储示意：
 *   多项式 f(x) = 3x^5 + 2x^3 - x + 7
 *
 *   [HEAD] -> [3,5] -> [2,3] -> [-1,1] -> [7,0] -> NULL
 *    ↑
 *   头结点（coef=0, exp=0，仅作哨兵）
 *
 * 内存布局（64位系统，每个结点约 24 字节）：
 *   ┌──────────┬──────────┬──────────┐
 *   │ coef(8B) │ exp(4B)  │ pad(4B)  │  ← 对齐填充
 *   │ next(8B) │          │          │
 *   └──────────┴──────────┴──────────┘
 */
typedef struct PolyNode {
    double  coef;               /* 系数：项的数值因子 */
    int     exp;                /* 指数：x 的幂次 */
    struct PolyNode *next;      /* 后继指针：指向指数更小的下一项 */
} PolyNode, *Polynomial;        /* PolyNode 为结点类型，Polynomial 为头指针类型 */

/* ======================== 函数声明 ======================== */

/*
 * 函数声明按功能模块分组，便于快速定位。
 * 每个函数的详细说明见其定义处。
 */

/* --- 链表基本操作 --- */
Polynomial  createPoly(void);                           /* 创建空多项式 */
void        destroyPoly(Polynomial poly);               /* 销毁多项式（释放数据结点） */
void        insertTerm(Polynomial poly, double coef, int exp);  /* 插入/合并一项 */
int         polyLength(Polynomial poly);                /* 获取项数 */
int         isZeroPoly(Polynomial poly);                /* 判断是否为零多项式 */

/* --- 多项式输入输出 --- */
Polynomial  readPolyFromFile(const char *filename);     /* 从文件读取 */
void        readPolyFromInput(Polynomial poly);         /* 从键盘读取 */
void        printPolyRaw(Polynomial poly);              /* 输出序列格式 */
void        printPolyMath(Polynomial poly);             /* 输出数学表达式格式 */

/* --- 多项式四则运算 --- */
Polynomial  addPoly(Polynomial a, Polynomial b);        /* 加法：a + b */
Polynomial  subtractPoly(Polynomial a, Polynomial b);   /* 减法：a - b */
Polynomial  multiplyPoly(Polynomial a, Polynomial b);   /* 乘法：a × b */

/* --- 选作功能 --- */
double      evaluatePoly(Polynomial poly, double x);    /* 求值：f(x) */
Polynomial  derivativePoly(Polynomial poly);            /* 求导：f'(x) */

/* --- 辅助功能 --- */
void        swapPolys(Polynomial *a, Polynomial *b);    /* 交换两个多项式 */
void        copyPoly(Polynomial src, Polynomial dst);   /* 深拷贝多项式 */

/* --- 测试与菜单 --- */
void        runTests(void);                             /* 运行内置测试 */
void        showMenu(void);                             /* 显示主菜单 */


/* ============================================================
 *                     链表基本操作
 * ============================================================
 *
 * 本模块提供多项式链表的核心操作：创建、销毁、插入、查询。
 * 所有多项式操作都基于这些基础函数构建。
 *
 * 内存管理策略：
 *   - createPoly() 分配头结点，调用者负责最终 free
 *   - destroyPoly() 释放所有数据结点，但保留头结点
 *   - 这种"头结点与数据结点分离管理"的模式简化了复用逻辑
 */

/**
 * createPoly - 创建一个空的多项式链表
 * ─────────────────────────────────────────────────────────────────
 * 功能：分配并初始化一个带头结点的空链表
 *
 * 参数：无
 *
 * 返回值：
 *   成功 - 新创建的头结点指针
 *   失败 - 程序终止（exit(EXIT_FAILURE)）
 *
 * 头结点说明：
 *   头结点是一个"哨兵"结点，其 coef 和 exp 字段不存储有效数据。
 *   使用头结点的好处：
 *   ① 空链表和非空链表的操作逻辑统一，无需特殊判断
 *   ② 在链表头部插入结点时无需修改头指针
 *   ③ 简化了 insertTerm() 等函数的实现
 */
Polynomial createPoly(void)
{
    Polynomial head = (Polynomial)malloc(sizeof(PolyNode));
    if (!head) {
        fprintf(stderr, "错误：内存分配失败！\n");
        exit(EXIT_FAILURE);
    }
    head->coef = 0;
    head->exp  = 0;
    head->next = NULL;
    return head;
}

/**
 * destroyPoly - 销毁多项式链表的数据结点
 * ─────────────────────────────────────────────────────────────────
 * 功能：释放链表中所有数据结点的内存，将头结点的 next 置为 NULL
 *
 * 参数：
 *   @poly  - 多项式头结点指针，不可为 NULL
 *
 * 返回值：无
 *
 * 注意事项：
 *   ① 不释放头结点本身，头结点由调用者管理（free）
 *   ② 销毁后链表变为空多项式，可重新插入数据
 *   ③ 如果 poly 为 NULL，直接返回（防御性编程）
 *
 * 遍历策略：
 *   使用"双指针"技术：cur 指向当前结点，tmp 用于暂存。
 *   先保存 cur->next，再释放 cur，避免野指针访问。
 */
void destroyPoly(Polynomial poly)
{
    if (!poly) return;

    PolyNode *cur = poly->next;
    while (cur) {
        PolyNode *tmp = cur;        /* 暂存当前结点 */
        cur = cur->next;            /* 先移动到下一个结点 */
        free(tmp);                  /* 再释放当前结点 */
    }
    poly->next = NULL;              /* 头结点指向空，表示空多项式 */
}

/**
 * insertTerm - 向多项式中插入一项（核心操作）
 * ─────────────────────────────────────────────────────────────────
 * 功能：将一项 coef × x^exp 插入到多项式链表中，保持指数降序排列。
 *       如果已存在相同指数的项，则合并系数；合并后系数为零则删除该结点。
 *
 * 参数：
 *   @poly  - 多项式头结点指针
 *   @coef  - 新项的系数，double 类型
 *   @exp   - 新项的指数，int 类型，可为负数
 *
 * 返回值：无
 *
 * 算法步骤：
 *   1. 若 |coef| < EPS，直接返回（系数为零的项不存储）
 *   2. 从头结点开始，沿链表找到第一个 exp <= 目标指数的位置
 *   3. 若找到相同指数的结点：
 *      a. 合并系数：cur->coef += coef
 *      b. 若合并后 |coef| < EPS，删除该结点（避免存储零系数项）
 *   4. 若未找到相同指数：在 prev 结点后插入新结点
 *
 * 时间复杂度：O(n)，n 为当前多项式的项数
 * 空间复杂度：O(1)（不含新分配的结点）
 *
 * 设计要点：
 *   ① 系数为零时不插入 —— 保持链表的"稀疏"特性
 *   ② 合并后系数为零时删除 —— 自动清理，无需手动维护
 *   ③ 保持指数降序 —— 为后续的归并运算（加法/减法）奠定基础
 */
void insertTerm(Polynomial poly, double coef, int exp)
{
    /*--- 步骤1：过滤零系数项 ---*/
    if (my_fabs(coef) < EPS) return;

    /*--- 步骤2：寻找插入位置 ---*/
    /* prev 跟踪 cur 的前驱，用于插入操作 */
    PolyNode *prev = poly;
    PolyNode *cur  = poly->next;

    /* 沿降序方向遍历，找到第一个指数 <= 目标指数的位置 */
    while (cur && cur->exp > exp) {
        prev = cur;
        cur  = cur->next;
    }

    /*--- 步骤3：处理相同指数的情况（合并系数） ---*/
    if (cur && cur->exp == exp) {
        cur->coef += coef;
        /* 合并后系数为零，则删除该结点以保持稀疏性 */
        if (my_fabs(cur->coef) < EPS) {
            prev->next = cur->next;
            free(cur);
        }
        return;
    }

    /*--- 步骤4：插入新结点 ---*/
    PolyNode *newNode = (PolyNode *)malloc(sizeof(PolyNode));
    if (!newNode) {
        fprintf(stderr, "错误：内存分配失败！\n");
        exit(EXIT_FAILURE);
    }
    newNode->coef = coef;
    newNode->exp  = exp;
    newNode->next = prev->next;     /* 新结点指向原 prev->next */
    prev->next    = newNode;        /* prev 指向新结点 */
}

/**
 * polyLength - 获取多项式的项数
 * ─────────────────────────────────────────────────────────────────
 * 功能：统计链表中数据结点的数量（不含头结点）
 *
 * 参数：
 *   @poly  - 多项式头结点指针
 *
 * 返回值：项数（非负整数）
 *
 * 时间复杂度：O(n)
 */
int polyLength(Polynomial poly)
{
    int count = 0;
    PolyNode *cur = poly->next;
    while (cur) {
        count++;
        cur = cur->next;
    }
    return count;
}

/**
 * isZeroPoly - 判断多项式是否为零多项式
 * ─────────────────────────────────────────────────────────────────
 * 功能：判断多项式是否没有任何有效项（即零多项式）
 *
 * 参数：
 *   @poly  - 多项式头结点指针
 *
 * 返回值：
 *   1 - 零多项式（链表中无数据结点）
 *   0 - 非零多项式
 *
 * 实现说明：
 *   由于 insertTerm() 会自动删除系数合并后为零的项，
 *   因此只需判断头结点的 next 是否为 NULL。
 *   时间复杂度 O(1)，这是带头结点设计的优势之一。
 */
int isZeroPoly(Polynomial poly)
{
    return poly->next == NULL;
}


/* ============================================================
 *                   多项式输入输出
 * ============================================================
 *
 * 本模块提供多项式的多种输入和输出方式：
 *
 * 输入方式：
 *   ① 从标准输入（键盘）交互式读取
 *   ② 从文件读取（支持批量导入）
 *
 * 输出格式：
 *   ① 序列格式（printPolyRaw）：n c1 e1 c2 e2 ... cn en
 *      便于程序间数据交换和自动化测试
 *   ② 数学表达式格式（printPolyMath）：-3x^8+6x^3-18
 *      便于人类阅读，符合数学书写习惯
 */

/**
 * readPolyFromFile - 从文件读取多项式
 * ─────────────────────────────────────────────────────────────────
 * 功能：从指定文件读取多项式数据，构建链表
 *
 * 参数：
 *   @filename  - 文件路径字符串，不可为 NULL
 *
 * 返回值：
 *   成功 - 构建好的多项式头结点指针
 *   失败 - NULL（文件不存在或格式错误）
 *
 * 文件格式说明：
 *   第一行：项数 n（非负整数）
 *   接下来 n 行：每行两个数，分别为系数和指数
 *   示例（表示 2.5x^3 - x + 7）：
 *     3
 *     2.5 3
 *     -1 1
 *     7 0
 *
 * 错误处理：
 *   ① 文件不存在或无法打开 → 输出错误信息，返回 NULL
 *   ② 项数格式错误 → 关闭文件，释放内存，返回 NULL
 *   ③ 某项数据格式错误 → 关闭文件，释放内存，返回 NULL
 *
 * 设计决策：
 *   使用 insertTerm() 插入每一项，确保链表有序且自动合并同类项。
 *   即使文件中数据未按指数降序排列，最终链表也是正确排序的。
 */
Polynomial readPolyFromFile(const char *filename)
{
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "错误：无法打开文件 '%s'\n", filename);
        return NULL;
    }

    Polynomial poly = createPoly();
    int n;

    /*--- 读取项数 ---*/
    if (fscanf(fp, "%d", &n) != 1 || n < 0) {
        fprintf(stderr, "错误：文件格式错误，无法读取项数\n");
        fclose(fp);
        destroyPoly(poly);
        free(poly);
        return NULL;
    }

    /*--- 逐项读取并插入 ---*/
    for (int i = 0; i < n; i++) {
        double coef;
        int exp;
        if (fscanf(fp, "%lf %d", &coef, &exp) != 2) {
            fprintf(stderr, "错误：文件第 %d 项数据格式错误\n", i + 1);
            fclose(fp);
            destroyPoly(poly);
            free(poly);
            return NULL;
        }
        insertTerm(poly, coef, exp);
    }

    fclose(fp);
    return poly;
}

/**
 * readPolyFromInput - 从标准输入读取多项式
 * ─────────────────────────────────────────────────────────────────
 * 功能：通过键盘交互式输入多项式数据
 *
 * 参数：
 *   @poly  - 目标多项式头结点指针，应已通过 createPoly() 创建
 *
 * 返回值：无
 *
 * 输入格式：
 *   1. 先输入项数 n
 *   2. 再输入 n 对"系数 指数"
 *
 * 交互设计：
 *   ① 逐项提示输入，降低用户操作难度
 *   ② 输入非法字符时自动清空缓冲区，防止死循环
 *   ③ 输入前先清空原有数据，支持重复输入
 */
void readPolyFromInput(Polynomial poly)
{
    int n;
    printf("请输入项数：");
    if (scanf("%d", &n) != 1 || n < 0) {
        fprintf(stderr, "错误：输入格式错误\n");
        /* 清空输入缓冲区中的非法字符，防止后续 scanf 反复失败 */
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
        return;
    }

    /* 清空原有数据，为新输入做准备 */
    destroyPoly(poly);

    printf("请按指数降序输入 %d 对系数和指数（如：2 3 表示 2x^3）：\n", n);
    for (int i = 0; i < n; i++) {
        double coef;
        int exp;
        printf("  第 %d 项（系数 指数）：", i + 1);
        if (scanf("%lf %d", &coef, &exp) != 2) {
            fprintf(stderr, "错误：输入格式错误\n");
            int c;
            while ((c = getchar()) != '\n' && c != EOF);
            return;
        }
        insertTerm(poly, coef, exp);
    }
}

/**
 * printPolyRaw - 以序列格式输出多项式
 * ─────────────────────────────────────────────────────────────────
 * 功能：将多项式输出为紧凑的序列格式，便于程序解析
 *
 * 参数：
 *   @poly  - 多项式头结点指针
 *
 * 输出格式：
 *   n c1 e1 c2 e2 ... cn en
 *
 *   示例：对于 2.5x^3 - x + 7，输出 "3 2.5 3 -1 1 7 0"
 *
 * 格式细节：
 *   ① 整数系数使用 %lld 格式（无小数点，更整洁）
 *   ② 浮点系数使用 %.6g 格式（最多6位有效数字，自动省略尾零）
 */
void printPolyRaw(Polynomial poly)
{
    int n = polyLength(poly);
    printf("%d", n);

    PolyNode *cur = poly->next;
    while (cur) {
        if (is_integer(cur->coef)) {
            printf(" %lld %d", (long long)cur->coef, cur->exp);
        } else {
            printf(" %.6g %d", cur->coef, cur->exp);
        }
        cur = cur->next;
    }
    printf("\n");
}

/**
 * printPolyMath - 以数学表达式格式输出多项式
 * ─────────────────────────────────────────────────────────────────
 * 功能：将多项式输出为符合数学书写习惯的表达式
 *
 * 参数：
 *   @poly  - 多项式头结点指针
 *
 * 输出示例：
 *   -3x^8+6x^3-18
 *   x^2+1
 *   0              ← 零多项式
 *
 * 格式化规则（按优先级）：
 *   ① 零多项式 → 输出 "0"
 *   ② 第一项正数不输出 "+"，负数输出 "-"
 *   ③ 系数为 ±1 且指数非零 → 省略系数 "1"（只输出符号）
 *   ④ 指数为 0 → 只输出系数（常数项）
 *   ⑤ 指数为 1 → 不输出 "^1"
 *   ⑥ 整数系数 → 无小数点输出
 */
void printPolyMath(Polynomial poly)
{
    if (isZeroPoly(poly)) {
        printf("0");
        return;
    }

    PolyNode *cur = poly->next;
    int first = 1;  /* 标记是否为第一项，用于控制 +/- 号的输出 */

    while (cur) {
        double c  = cur->coef;
        int    e  = cur->exp;
        int isInt = is_integer(c);

        /*
         * 处理符号：
         *   第一项：正数不输出符号，负数输出 "-"
         *   后续项：根据正负输出 "+" 或 "-"
         */
        if (first) {
            if (c < 0) printf("-");
            first = 0;
        } else {
            printf("%s", c < 0 ? "-" : "+");
        }

        /* 取绝对值用于后续输出（符号已单独处理） */
        double ac = my_fabs(c);

        /*--- 输出系数部分 ---*/
        if (e == 0) {
            /* 常数项：只输出系数的绝对值 */
            if (isInt) {
                printf("%lld", (long long)ac);
            } else {
                printf("%.6g", ac);
            }
        } else if (my_fabs(ac - 1.0) < EPS) {
            /* 系数为 ±1 且指数非零：省略系数，只输出变量 */
            /* （此处为空操作，直接进入变量输出逻辑） */
        } else {
            /* 一般情况：输出系数 */
            if (isInt) {
                printf("%lld", (long long)ac);
            } else {
                printf("%.6g", ac);
            }
        }

        /*--- 输出变量和指数部分 ---*/
        if (e != 0) {
            printf("x");
            if (e != 1) printf("^%d", e);  /* 指数为1时省略 "^1" */
        }

        cur = cur->next;
    }
    printf("\n");
}


/* ============================================================
 *                    多项式运算
 * ============================================================
 *
 * 本模块实现多项式的三种基本运算：加法、减法、乘法。
 *
 * 核心设计思想：
 *   所有运算都返回一个新的多项式（新分配内存），不修改原始多项式。
 *   这种"不可变"的设计模式有以下优势：
 *   ① 调用者无需担心原始数据被意外修改
 *   ② 同一个多项式可以参与多次运算而无需复制
 *   ③ 代码逻辑更清晰，副作用更少
 *
 * 调用者责任：
 *   使用完结果后，需要调用 destroyPoly() + free() 释放内存。
 */

/**
 * addPoly - 多项式加法
 * ─────────────────────────────────────────────────────────────────
 * 功能：计算两个多项式的和，result = a + b
 *
 * 参数：
 *   @a  - 多项式 a 的头结点指针
 *   @b  - 多项式 b 的头结点指针
 *
 * 返回值：
 *   新创建的多项式头结点指针，表示 a + b 的结果
 *
 * 算法思路 —— 有序链表归并：
 *   由于两个多项式都按指数降序排列，可以使用类似"归并排序"的
 *   双指针技术，在一次遍历中完成加法运算。
 *
 *   步骤：
 *   1. 初始化两个指针 pa、pb 分别指向 a、b 的第一个数据结点
 *   2. 比较 pa 和 pb 所指结点的指数：
 *      a. pa->exp > pb->exp：将 pa 的项插入结果，pa 前进
 *      b. pa->exp < pb->exp：将 pb 的项插入结果，pb 前进
 *      c. pa->exp == pb->exp：系数相加，若非零则插入结果，两者都前进
 *   3. 将剩余未处理的项全部插入结果
 *
 * 时间复杂度：O(m + n)，m、n 分别为 a、b 的项数
 * 空间复杂度：O(m + n)，结果链表的空间
 *
 * 注意：使用 insertTerm() 插入而非直接链接结点，
 *       这样可以自动处理系数为零的情况（删除结点）。
 */
Polynomial addPoly(Polynomial a, Polynomial b)
{
    Polynomial result = createPoly();
    PolyNode *pa = a->next;
    PolyNode *pb = b->next;

    /*--- 归并主循环：按指数降序合并 ---*/
    while (pa && pb) {
        if (pa->exp > pb->exp) {
            /* a 的当前项指数更大，先取 a 的项 */
            insertTerm(result, pa->coef, pa->exp);
            pa = pa->next;
        } else if (pa->exp < pb->exp) {
            /* b 的当前项指数更大，先取 b 的项 */
            insertTerm(result, pb->coef, pb->exp);
            pb = pb->next;
        } else {
            /* 指数相同：系数相加 */
            double sum = pa->coef + pb->coef;
            if (my_fabs(sum) >= EPS) {  /* 和为零则不插入 */
                insertTerm(result, sum, pa->exp);
            }
            pa = pa->next;
            pb = pb->next;
        }
    }

    /*--- 处理剩余项（只有一个链表还有剩余） ---*/
    while (pa) {
        insertTerm(result, pa->coef, pa->exp);
        pa = pa->next;
    }
    while (pb) {
        insertTerm(result, pb->coef, pb->exp);
        pb = pb->next;
    }

    return result;
}

/**
 * subtractPoly - 多项式减法
 * ─────────────────────────────────────────────────────────────────
 * 功能：计算两个多项式的差，result = a - b
 *
 * 参数：
 *   @a  - 被减多项式的头结点指针
 *   @b  - 减多项式的头结点指针
 *
 * 返回值：
 *   新创建的多项式头结点指针，表示 a - b 的结果
 *
 * 算法思路 —— 转化为加法：
 *   a - b = a + (-b)
 *
 *   步骤：
 *   1. 创建 b 的相反多项式 negB（所有系数取反）
 *   2. 调用 addPoly(a, negB) 计算结果
 *   3. 释放临时多项式 negB
 *
 * 为什么不直接实现减法？
 *   复用 addPoly() 的逻辑避免了代码重复，减少了出错可能。
 *   虽然多了一次遍历取反的开销，但对本项目的规模而言可忽略。
 *
 * 时间复杂度：O(m + n)
 * 空间复杂度：O(m + n)
 */
Polynomial subtractPoly(Polynomial a, Polynomial b)
{
    /*--- 步骤1：构造 b 的相反多项式 ---*/
    Polynomial negB = createPoly();
    PolyNode *pb = b->next;
    while (pb) {
        insertTerm(negB, -pb->coef, pb->exp);
        pb = pb->next;
    }

    /*--- 步骤2：执行加法 a + (-b) ---*/
    Polynomial result = addPoly(a, negB);

    /*--- 步骤3：释放临时多项式 ---*/
    destroyPoly(negB);
    free(negB);

    return result;
}

/**
 * multiplyPoly - 多项式乘法
 * ─────────────────────────────────────────────────────────────────
 * 功能：计算两个多项式的积，result = a × b
 *
 * 参数：
 *   @a  - 多项式 a 的头结点指针
 *   @b  - 多项式 b 的头结点指针
 *
 * 返回值：
 *   新创建的多项式头结点指针，表示 a × b 的结果
 *
 * 算法思路 —— 逐项相乘累加：
 *   对于 a 的每一项 a_i 和 b 的每一项 b_j：
 *     a_i × b_j = (coef_i × coef_j) × x^(exp_i + exp_j)
 *   将所有乘积项累加到结果多项式中。
 *
 *   步骤：
 *   1. 外层循环遍历 a 的每一项 pa
 *   2. 内层循环遍历 b 的每一项 pb
 *   3. 将 pa->coef × pb->coef 作为系数，
 *      pa->exp + pb->exp 作为指数，插入结果
 *   4. insertTerm() 自动处理同类项合并（指数相同时系数累加）
 *
 * 时间复杂度：O(m × n)，m、n 分别为 a、b 的项数
 * 空间复杂度：O(m × n)（最坏情况下结果有 m×n 项，合并后可能更少）
 *
 * 数学原理：
 *   (a1x^e1 + a2x^e2) × (b1x^f1 + b2x^f2)
 *   = a1b1x^(e1+f1) + a1b2x^(e1+f2) + a2b1x^(e2+f1) + a2b2x^(e2+f2)
 */
Polynomial multiplyPoly(Polynomial a, Polynomial b)
{
    Polynomial result = createPoly();
    PolyNode *pa = a->next;

    /*--- 外层循环：遍历 a 的每一项 ---*/
    while (pa) {
        PolyNode *pb = b->next;
        /*--- 内层循环：遍历 b 的每一项 ---*/
        while (pb) {
            /*
             * 项相乘规则：
             *   系数 = a 的系数 × b 的系数
             *   指数 = a 的指数 + b 的指数
             */
            insertTerm(result, pa->coef * pb->coef, pa->exp + pb->exp);
            pb = pb->next;
        }
        pa = pa->next;
    }

    return result;
}


/* ============================================================
 *               选作功能：求值与求导
 * ============================================================
 *
 * 本模块实现两个扩展功能：
 *   ① 求值（evaluatePoly）：给定 x，计算 f(x) 的值
 *   ② 求导（derivativePoly）：计算多项式的导函数 f'(x)
 *
 * 这两个功能是课程设计的选作部分，展示了链表存储结构的灵活性。
 */

/**
 * evaluatePoly - 多项式求值
 * ─────────────────────────────────────────────────────────────────
 * 功能：计算多项式在给定 x 处的函数值 f(x)
 *
 * 参数：
 *   @poly  - 多项式头结点指针
 *   @x     - 自变量的值，double 类型
 *
 * 返回值：
 *   f(x) 的计算结果，double 类型
 *
 * 算法思路：
 *   遍历链表中的每一项，计算 coef × x^exp，累加到结果中。
 *   result = Σ (coef_i × x^exp_i)
 *
 *   注意：由于链表按指数降序排列，但求值只需累加，顺序不影响结果。
 *
 * 时间复杂度：O(n × log(max_exp))，n 为项数，max_exp 为最大指数的绝对值
 *              （每项的 my_pow 调用耗时 O(log|exp|)）
 * 空间复杂度：O(1)
 *
 * 关于求值效率的思考：
 *   如果链表指数连续（如 0,1,2,...,n），可以用 Horner 法则优化到 O(n)。
 *   但稀疏多项式的指数不连续，Horner 法则不适用，直接逐项累加是最优解。
 */
double evaluatePoly(Polynomial poly, double x)
{
    double result = 0.0;
    PolyNode *cur = poly->next;
    while (cur) {
        result += cur->coef * my_pow(x, cur->exp);
        cur = cur->next;
    }
    return result;
}

/**
 * derivativePoly - 多项式求导
 * ─────────────────────────────────────────────────────────────────
 * 功能：计算多项式 f(x) 的导函数 f'(x)
 *
 * 参数：
 *   @poly  - 多项式头结点指针
 *
 * 返回值：
 *   新创建的多项式头结点指针，表示 f'(x)
 *
 * 数学原理：
 *   对单项式 coef × x^exp 求导：
 *     d/dx [coef × x^exp] = coef × exp × x^(exp-1)
 *
 *   特殊情况：
 *     常数项（exp = 0）：d/dx [c] = 0，不插入结果
 *
 * 算法步骤：
 *   1. 遍历链表中的每一项
 *   2. 若 exp != 0，按求导公式计算新系数和新指数，插入结果
 *   3. 若 exp == 0，跳过（常数项导数为零）
 *
 * 时间复杂度：O(n)
 * 空间复杂度：O(n)（结果链表的空间）
 *
 * 示例：
 *   f(x) = 3x^3 + 2x^2 - x + 5
 *   f'(x) = 9x^2 + 4x - 1
 *   （常数项 5 求导后消失）
 */
Polynomial derivativePoly(Polynomial poly)
{
    Polynomial result = createPoly();
    PolyNode *cur = poly->next;

    while (cur) {
        if (cur->exp != 0) {
            /*
             * 求导公式：d/dx [coef × x^exp] = (coef × exp) × x^(exp-1)
             * 新系数 = 原系数 × 原指数
             * 新指数 = 原指数 - 1
             */
            insertTerm(result, cur->coef * cur->exp, cur->exp - 1);
        }
        /* exp == 0 的常数项，导数为 0，不插入结果 */
        cur = cur->next;
    }

    return result;
}


/* ============================================================
 *                       辅助功能
 * ============================================================
 *
 * 本模块提供多项式操作的辅助函数：
 *   ① swapPolys - 交换两个多项式（只交换指针，不复制数据）
 *   ② copyPoly  - 深拷贝多项式（复制所有数据结点）
 */

/**
 * swapPolys - 交换两个多项式
 * ─────────────────────────────────────────────────────────────────
 * 功能：交换两个多项式的头结点指针，实现 O(1) 时间的多项式互换
 *
 * 参数：
 *   @a  - 指向多项式 a 头结点指针的指针（二级指针）
 *   @b  - 指向多项式 b 头结点指针的指针（二级指针）
 *
 * 返回值：无
 *
 * 实现说明：
 *   使用二级指针（Polynomial *）使得函数可以直接修改调用者的变量。
 *   只交换指针值，不移动任何数据结点，时间复杂度 O(1)。
 */
void swapPolys(Polynomial *a, Polynomial *b)
{
    Polynomial tmp = *a;
    *a = *b;
    *b = tmp;
}

/**
 * copyPoly - 深拷贝多项式
 * ─────────────────────────────────────────────────────────────────
 * 功能：将 src 多项式的所有数据结点复制到 dst 多项式中
 *
 * 参数：
 *   @src  - 源多项式头结点指针
 *   @dst  - 目标多项式头结点指针（应已创建，会先清空原有数据）
 *
 * 返回值：无
 *
 * 实现说明：
 *   ① 先清空目标多项式的原有数据（destroyPoly）
 *   ② 遍历源多项式的每一项，用 insertTerm() 插入目标
 *   ③ 由于 insertTerm() 保持指数降序，拷贝后 dst 也是有序的
 *
 * 时间复杂度：O(n)，n 为源多项式的项数
 */
void copyPoly(Polynomial src, Polynomial dst)
{
    destroyPoly(dst);
    PolyNode *cur = src->next;
    while (cur) {
        insertTerm(dst, cur->coef, cur->exp);
        cur = cur->next;
    }
}


/* ============================================================
 *                      测试数据
 * ============================================================
 *
 * runTests() 函数包含 11 个测试用例，覆盖以下场景：
 *
 *   测试 1：加法，含浮点系数
 *   测试 2：减法，含负指数
 *   测试 3：加法，合并同类项
 *   测试 4：加法，互为相反数（结果为零多项式）
 *   测试 5：加法，大指数
 *   测试 6：加法，零多项式边界
 *   测试 7：多项式交换
 *   测试 8：乘法
 *   测试 9：求值
 *   测试 10：求导
 *   测试 11：文件读取
 *
 * 测试数据来源于课程设计要求，用于验证各功能的正确性。
 * 每个测试都打印期望结果和实际结果，便于人工比对。
 */

/**
 * runTests - 运行内置测试数据
 * ─────────────────────────────────────────────────────────────────
 * 功能：执行 11 个预设测试用例，验证所有多项式操作的正确性
 *
 * 参数：无
 * 返回值：无
 *
 * 内存管理：
 *   每个测试用例都独立分配和释放多项式，避免测试间相互干扰。
 *   严格遵循 "destroyPoly + free" 的释放模式。
 */
void runTests(void)
{
    printf("\n");
    printf("========================================================\n");
    printf("  开始运行测试数据...\n");
    printf("========================================================\n\n");

    Polynomial a, b, result;

    /* ======================== 测试1：加法（含浮点系数） ========================
     * 验证浮点系数的加法运算，以及同类项自动合并（5x^8 + (-5x^8) = 0）
     * 期望结果：-3.1x^11+11x^9+2x+7
     */
    printf("【测试1】(2x+5x^8-3.1x^11)+(7-5x^8+11x^9)\n");
    printf("  期望：-3.1x^11+11x^9+2x+7\n");
    a = createPoly();
    b = createPoly();
    insertTerm(a, 2, 1);
    insertTerm(a, 5, 8);
    insertTerm(a, -3.1, 11);
    insertTerm(b, 7, 0);
    insertTerm(b, -5, 8);
    insertTerm(b, 11, 9);
    printf("  a = "); printPolyMath(a);
    printf("  b = "); printPolyMath(b);
    result = addPoly(a, b);
    printf("  a+b = "); printPolyMath(result);
    printf("  序列格式："); printPolyRaw(result);
    destroyPoly(a); destroyPoly(b); destroyPoly(result);
    free(a); free(b); free(result);
    printf("\n");

    /* ======================== 测试2：减法（含负指数） ========================
     * 验证减法运算，以及负指数的支持（x^(-3) 项）
     * 期望结果：-7.8x^15-1.2x^9+12x^-3-x
     */
    printf("【测试2】(6x^-3-x+4.4x^2-1.2x^9)-(-6x^-3+5.4x^2-x^2+7.8x^15)\n");
    printf("  期望：-7.8x^15-1.2x^9+12x^-3-x\n");
    a = createPoly();
    b = createPoly();
    insertTerm(a, 6, -3);
    insertTerm(a, -1, 1);
    insertTerm(a, 4.4, 2);
    insertTerm(a, -1.2, 9);
    insertTerm(b, -6, -3);
    insertTerm(b, 5.4, 2);
    insertTerm(b, -1, 2);
    insertTerm(b, 7.8, 15);
    printf("  a = "); printPolyMath(a);
    printf("  b = "); printPolyMath(b);
    result = subtractPoly(a, b);
    printf("  a-b = "); printPolyMath(result);
    printf("  序列格式："); printPolyRaw(result);
    destroyPoly(a); destroyPoly(b); destroyPoly(result);
    free(a); free(b); free(result);
    printf("\n");

    /* ======================== 测试3：合并同类项 ========================
     * 验证加法中同类项的自动合并（x^3 + (-x^3) = 0，x^4 + (-x^4) = 0）
     * 期望结果：1+x+x^2+x^5
     */
    printf("【测试3】(1+x+x^2+x^3+x^4+x^5)+(-x^3-x^4)\n");
    printf("  期望：1+x+x^2+x^5\n");
    a = createPoly();
    b = createPoly();
    insertTerm(a, 1, 0);
    insertTerm(a, 1, 1);
    insertTerm(a, 1, 2);
    insertTerm(a, 1, 3);
    insertTerm(a, 1, 4);
    insertTerm(a, 1, 5);
    insertTerm(b, -1, 3);
    insertTerm(b, -1, 4);
    printf("  a = "); printPolyMath(a);
    printf("  b = "); printPolyMath(b);
    result = addPoly(a, b);
    printf("  a+b = "); printPolyMath(result);
    printf("  序列格式："); printPolyRaw(result);
    destroyPoly(a); destroyPoly(b); destroyPoly(result);
    free(a); free(b); free(result);
    printf("\n");

    /* ======================== 测试4：互为相反数 ========================
     * 边界测试：两个多项式互为相反数，相加后结果为零多项式
     * 期望结果：0
     */
    printf("【测试4】(x+x^3)+(-x-x^3)\n");
    printf("  期望：0\n");
    a = createPoly();
    b = createPoly();
    insertTerm(a, 1, 1);
    insertTerm(a, 1, 3);
    insertTerm(b, -1, 1);
    insertTerm(b, -1, 3);
    printf("  a = "); printPolyMath(a);
    printf("  b = "); printPolyMath(b);
    result = addPoly(a, b);
    printf("  a+b = "); printPolyMath(result);
    printf("  序列格式："); printPolyRaw(result);
    destroyPoly(a); destroyPoly(b); destroyPoly(result);
    free(a); free(b); free(result);
    printf("\n");

    /* ======================== 测试5：大指数 ========================
     * 边界测试：验证大指数（100、200）的正确处理
     * 期望结果：x+2x^100+x^200
     */
    printf("【测试5】(x+x^100)+(x^100+x^200)\n");
    printf("  期望：x+2x^100+x^200\n");
    a = createPoly();
    b = createPoly();
    insertTerm(a, 1, 1);
    insertTerm(a, 1, 100);
    insertTerm(b, 1, 100);
    insertTerm(b, 1, 200);
    printf("  a = "); printPolyMath(a);
    printf("  b = "); printPolyMath(b);
    result = addPoly(a, b);
    printf("  a+b = "); printPolyMath(result);
    printf("  序列格式："); printPolyRaw(result);
    destroyPoly(a); destroyPoly(b); destroyPoly(result);
    free(a); free(b); free(result);
    printf("\n");

    /* ======================== 测试6：零多项式加法 ========================
     * 边界测试：非零多项式与零多项式相加
     * 期望结果：x+x^2+x^3（不变）
     */
    printf("【测试6】(x+x^2+x^3)+0\n");
    printf("  期望：x+x^2+x^3\n");
    a = createPoly();
    b = createPoly();
    insertTerm(a, 1, 1);
    insertTerm(a, 1, 2);
    insertTerm(a, 1, 3);
    /* b 为空多项式（零多项式） */
    printf("  a = "); printPolyMath(a);
    printf("  b = "); printPolyMath(b);
    result = addPoly(a, b);
    printf("  a+b = "); printPolyMath(result);
    printf("  序列格式："); printPolyRaw(result);
    destroyPoly(a); destroyPoly(b); destroyPoly(result);
    free(a); free(b); free(result);
    printf("\n");

    /* ======================== 测试7：多项式交换 ========================
     * 验证 swapPolys() 函数的正确性
     * 交换后 a 应为原 b 的值，b 应为原 a 的值
     */
    printf("【测试7】互换前后两个多项式\n");
    a = createPoly();
    b = createPoly();
    insertTerm(a, 1, 1);
    insertTerm(a, 1, 2);
    insertTerm(a, 1, 3);
    insertTerm(b, 2, 0);
    insertTerm(b, 5, 8);
    printf("  交换前：\n");
    printf("    a = "); printPolyMath(a);
    printf("    b = "); printPolyMath(b);
    swapPolys(&a, &b);
    printf("  交换后：\n");
    printf("    a = "); printPolyMath(a);
    printf("    b = "); printPolyMath(b);
    destroyPoly(a); destroyPoly(b);
    free(a); free(b);
    printf("\n");

    /* ======================== 测试8：乘法 ========================
     * 验证多项式乘法：(1+x)(1-x) = 1-x^2
     * 期望结果：1-x^2
     */
    printf("【测试8】(1+x)(1-x)\n");
    printf("  期望：1-x^2\n");
    a = createPoly();
    b = createPoly();
    insertTerm(a, 1, 0);
    insertTerm(a, 1, 1);
    insertTerm(b, 1, 0);
    insertTerm(b, -1, 1);
    printf("  a = "); printPolyMath(a);
    printf("  b = "); printPolyMath(b);
    result = multiplyPoly(a, b);
    printf("  a*b = "); printPolyMath(result);
    printf("  序列格式："); printPolyRaw(result);
    destroyPoly(a); destroyPoly(b); destroyPoly(result);
    free(a); free(b); free(result);
    printf("\n");

    /* ======================== 测试9：求值 ========================
     * 验证多项式求值：f(x)=x^2+2x+1，f(3)=9+6+1=16
     * 期望结果：16
     */
    printf("【测试9】求值：f(x)=x^2+2x+1，在x=3处\n");
    printf("  期望：16\n");
    a = createPoly();
    insertTerm(a, 1, 2);
    insertTerm(a, 2, 1);
    insertTerm(a, 1, 0);
    printf("  f(x) = "); printPolyMath(a);
    double val = evaluatePoly(a, 3.0);
    printf("  f(3) = %.6g\n", val);
    destroyPoly(a);
    free(a);
    printf("\n");

    /* ======================== 测试10：求导 ========================
     * 验证多项式求导：f(x)=3x^3+2x^2-x+5，f'(x)=9x^2+4x-1
     * 期望结果：9x^2+4x-1
     */
    printf("【测试10】求导：f(x)=3x^3+2x^2-x+5\n");
    printf("  期望：9x^2+4x-1\n");
    a = createPoly();
    insertTerm(a, 3, 3);
    insertTerm(a, 2, 2);
    insertTerm(a, -1, 1);
    insertTerm(a, 5, 0);
    printf("  f(x) = "); printPolyMath(a);
    result = derivativePoly(a);
    printf("  f'(x) = "); printPolyMath(result);
    printf("  序列格式："); printPolyRaw(result);
    destroyPoly(a); destroyPoly(result);
    free(a); free(result);
    printf("\n");

    /* ======================== 测试11：文件读取 ========================
     * 验证文件读取功能：创建临时文件，读取后比对结果
     * 文件内容：3项，2.5x^3-x+7
     */
    printf("【测试11】从文件读取多项式\n");
    FILE *testFp = fopen("test_poly.txt", "w");
    if (testFp) {
        fprintf(testFp, "3\n2.5 3\n-1 1\n7 0\n");
        fclose(testFp);
        a = readPolyFromFile("test_poly.txt");
        if (a) {
            printf("  文件内容：3项，2.5x^3-x+7\n");
            printf("  读取结果："); printPolyMath(a);
            printf("  序列格式："); printPolyRaw(a);
            destroyPoly(a);
            free(a);
        }
        remove("test_poly.txt");  /* 清理临时文件 */
    }
    printf("\n");

    printf("========================================================\n");
    printf("  所有测试完成！\n");
    printf("========================================================\n\n");
}


/* ============================================================
 *                    菜单与主函数
 * ============================================================
 *
 * 程序采用经典的"菜单驱动"交互模式：
 *   1. 显示菜单，列出所有可用操作
 *   2. 用户输入选项编号
 *   3. 执行对应操作，显示结果
 *   4. 循环直到用户选择退出
 *
 * 主函数维护两个全局多项式 polyA 和 polyB，
 * 用户可以分别输入、查看、运算这两个多项式。
 *
 * 内存管理策略：
 *   polyA 和 polyB 在程序启动时创建，退出时释放。
 *   运算产生的临时多项式在使用后立即释放。
 */

/**
 * showMenu - 显示主菜单
 * ─────────────────────────────────────────────────────────────────
 * 功能：在终端打印格式化的主菜单，列出所有可用操作
 *
 * 参数：无
 * 返回值：无
 *
 * 菜单项说明：
 *   1-2  ：从键盘输入多项式 A/B
 *   3-4  ：从文件读取多项式 A/B
 *   5    ：显示当前两个多项式
 *   6-8  ：加法/减法/乘法
 *   9    ：多项式求值
 *   10   ：多项式求导
 *   11   ：交换 A 和 B
 *   12   ：运行内置测试
 *   0    ：退出程序
 */
void showMenu(void)
{
    printf("\n");
    printf("╔══════════════════════════════════════════════════════╗\n");
    printf("║          一元稀疏多项式计算器 - 主菜单              ║\n");
    printf("╠══════════════════════════════════════════════════════╣\n");
    printf("║  1. 从键盘输入多项式 A                             ║\n");
    printf("║  2. 从键盘输入多项式 B                             ║\n");
    printf("║  3. 从文件读取多项式 A                             ║\n");
    printf("║  4. 从文件读取多项式 B                             ║\n");
    printf("║  5. 显示当前多项式                                 ║\n");
    printf("║  6. 计算 A + B                                     ║\n");
    printf("║  7. 计算 A - B                                     ║\n");
    printf("║  8. 计算 A * B                                     ║\n");
    printf("║  9. 计算多项式在 x 处的值                          ║\n");
    printf("║ 10. 求多项式的导函数                               ║\n");
    printf("║ 11. 交换多项式 A 和 B                              ║\n");
    printf("║ 12. 运行内置测试数据                               ║\n");
    printf("║  0. 退出程序                                       ║\n");
    printf("╚══════════════════════════════════════════════════════╝\n");
    printf("请选择操作 [0-12]: ");
}

/**
 * main - 程序入口函数
 * ─────────────────────────────────────────────────────────────────
 * 功能：初始化程序，运行主菜单循环，处理用户交互
 *
 * 参数：无
 * 返回值：0 - 正常退出
 *
 * 整体流程：
 *   1. 初始化两个空多项式 polyA 和 polyB
 *   2. 打印程序标题和作者信息
 *   3. 进入主菜单循环：
 *      a. 显示菜单
 *      b. 读取用户选择
 *      c. 执行对应操作（switch-case）
 *      d. 非法输入时清空缓冲区并提示重新输入
 *   4. 用户选择退出时，释放所有资源并返回
 *
 * 输入安全处理：
 *   使用 scanf 返回值判断输入是否合法。
 *   遇到非法字符时，清空输入缓冲区防止死循环。
 *   goto EXIT 用于跳出多层循环（while + switch），是此场景的合理用法。
 */
int main(void)
{
    /*--- 初始化两个多项式（带头结点的空链表） ---*/
    Polynomial polyA = createPoly();
    Polynomial polyB = createPoly();
    int choice;
    char filename[FILENAME_LEN];

    /*--- 打印程序标题 ---*/
    printf("\n");
    printf("  ╔════════════════════════════════════════════════╗\n");
    printf("  ║     一元稀疏多项式计算器                       ║\n");
    printf("  ║     数据结构课程设计 - 项目2                   ║\n");
    printf("  ║                                                ║\n");
    printf("  ║     姓名：惠俊卓  学号：424123888888          ║\n");
    printf("  ║     班级：华信竞赛队A部  审核：HuiJunzhuo    ║\n");
    printf("  ╚════════════════════════════════════════════════╝\n");

    /* ======================== 主菜单循环 ======================== */
    while (1) {
        showMenu();

        /*--- 读取用户输入 ---*/
        if (scanf("%d", &choice) != 1) {
            /* 输入非法字符（非数字），清空缓冲区并提示重试 */
            int c;
            while ((c = getchar()) != '\n' && c != EOF);
            printf("输入无效，请重新选择。\n");
            continue;
        }

        /*--- 根据用户选择执行对应操作 ---*/
        switch (choice) {

        /* ---- 退出程序 ---- */
        case 0:
            printf("\n感谢使用，再见！\n");
            goto EXIT;  /* 跳出 while 循环，执行资源释放 */

        /* ---- 从键盘输入多项式 A ---- */
        case 1:
            printf("\n--- 输入多项式 A ---\n");
            readPolyFromInput(polyA);
            printf("多项式 A = "); printPolyMath(polyA);
            break;

        /* ---- 从键盘输入多项式 B ---- */
        case 2:
            printf("\n--- 输入多项式 B ---\n");
            readPolyFromInput(polyB);
            printf("多项式 B = "); printPolyMath(polyB);
            break;

        /* ---- 从文件读取多项式 A ---- */
        case 3:
            printf("\n--- 从文件读取多项式 A ---\n");
            printf("请输入文件名：");
            scanf("%255s", filename);
            {
                /* 临时读取到新多项式，成功后再复制到 polyA */
                Polynomial tmp = readPolyFromFile(filename);
                if (tmp) {
                    destroyPoly(polyA);
                    copyPoly(tmp, polyA);
                    printf("多项式 A = "); printPolyMath(polyA);
                    printf("序列格式："); printPolyRaw(polyA);
                    destroyPoly(tmp);
                    free(tmp);
                }
            }
            break;

        /* ---- 从文件读取多项式 B ---- */
        case 4:
            printf("\n--- 从文件读取多项式 B ---\n");
            printf("请输入文件名：");
            scanf("%255s", filename);
            {
                Polynomial tmp = readPolyFromFile(filename);
                if (tmp) {
                    destroyPoly(polyB);
                    copyPoly(tmp, polyB);
                    printf("多项式 B = "); printPolyMath(polyB);
                    printf("序列格式："); printPolyRaw(polyB);
                    destroyPoly(tmp);
                    free(tmp);
                }
            }
            break;

        /* ---- 显示当前多项式 ---- */
        case 5:
            printf("\n--- 当前多项式 ---\n");
            printf("多项式 A = "); printPolyMath(polyA);
            printf("  序列格式："); printPolyRaw(polyA);
            printf("多项式 B = "); printPolyMath(polyB);
            printf("  序列格式："); printPolyRaw(polyB);
            break;

        /* ---- 计算 A + B ---- */
        case 6:
            printf("\n--- 计算 A + B ---\n");
            printf("A = "); printPolyMath(polyA);
            printf("B = "); printPolyMath(polyB);
            {
                Polynomial sum = addPoly(polyA, polyB);
                printf("A + B = "); printPolyMath(sum);
                printf("序列格式："); printPolyRaw(sum);
                destroyPoly(sum);
                free(sum);
            }
            break;

        /* ---- 计算 A - B ---- */
        case 7:
            printf("\n--- 计算 A - B ---\n");
            printf("A = "); printPolyMath(polyA);
            printf("B = "); printPolyMath(polyB);
            {
                Polynomial diff = subtractPoly(polyA, polyB);
                printf("A - B = "); printPolyMath(diff);
                printf("序列格式："); printPolyRaw(diff);
                destroyPoly(diff);
                free(diff);
            }
            break;

        /* ---- 计算 A × B ---- */
        case 8:
            printf("\n--- 计算 A * B ---\n");
            printf("A = "); printPolyMath(polyA);
            printf("B = "); printPolyMath(polyB);
            {
                Polynomial prod = multiplyPoly(polyA, polyB);
                printf("A * B = "); printPolyMath(prod);
                printf("序列格式："); printPolyRaw(prod);
                destroyPoly(prod);
                free(prod);
            }
            break;

        /* ---- 多项式求值 ---- */
        case 9:
            printf("\n--- 计算多项式在 x 处的值 ---\n");
            {
                int which;
                double x;
                printf("选择多项式（1-A，2-B）：");
                scanf("%d", &which);
                printf("请输入 x 的值：");
                scanf("%lf", &x);
                Polynomial target = (which == 1) ? polyA : polyB;
                printf("f(x) = "); printPolyMath(target);
                double val = evaluatePoly(target, x);
                printf("f(%.6g) = %.6g\n", x, val);
            }
            break;

        /* ---- 多项式求导 ---- */
        case 10:
            printf("\n--- 求多项式的导函数 ---\n");
            {
                int which;
                printf("选择多项式（1-A，2-B）：");
                scanf("%d", &which);
                Polynomial target = (which == 1) ? polyA : polyB;
                printf("f(x) = "); printPolyMath(target);
                Polynomial deriv = derivativePoly(target);
                printf("f'(x) = "); printPolyMath(deriv);
                printf("序列格式："); printPolyRaw(deriv);
                destroyPoly(deriv);
                free(deriv);
            }
            break;

        /* ---- 交换 A 和 B ---- */
        case 11:
            printf("\n--- 交换多项式 A 和 B ---\n");
            printf("交换前：\n");
            printf("  A = "); printPolyMath(polyA);
            printf("  B = "); printPolyMath(polyB);
            swapPolys(&polyA, &polyB);
            printf("交换后：\n");
            printf("  A = "); printPolyMath(polyA);
            printf("  B = "); printPolyMath(polyB);
            break;

        /* ---- 运行内置测试 ---- */
        case 12:
            runTests();
            break;

        /* ---- 无效选项 ---- */
        default:
            printf("无效选项，请重新选择。\n");
            break;
        }
    }

EXIT:
    /* ======================== 资源释放 ======================== */
    /* 释放两个主多项式的数据结点和头结点 */
    destroyPoly(polyA);
    destroyPoly(polyB);
    free(polyA);
    free(polyB);

    return 0;
}
