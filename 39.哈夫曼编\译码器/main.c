/* ╔══════════════════════════════════════════════════════════════════════════════╗
 * ║                                                                            ║
 * ║    ██╗  ██╗ █████╗ ███████╗███████╗███╗   ███╗ █████╗ ███╗   ██╗          ║
 * ║    ██║  ██║██╔══██╗██╔════╝██╔════╝████╗ ████║██╔══██╗████╗  ██║          ║
 * ║    ███████║███████║█████╗  █████╗  ██╔████╔██║███████║██╔██╗ ██║          ║
 * ║    ██╔══██║██╔══██║██╔══╝  ██╔══╝  ██║╚██╔╝██║██╔══██║██║╚██╗██║          ║
 * ║    ██║  ██║██║  ██║██║     ███████╗██║ ╚═╝ ██║██║  ██║██║ ╚████║          ║
 * ║    ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝     ╚══════╝╚═╝     ╚═╝╚═╝  ╚═╝╚═╝  ╚═══╝          ║
 * ║                                                                            ║
 * ║                   哈 夫 曼 编 / 译 码 器                                   ║
 * ║                   Huffman Encoding / Decoding System                       ║
 * ║                                                                            ║
 * ╠══════════════════════════════════════════════════════════════════════════════╣
 * ║                                                                            ║
 * ║  【项目描述】                                                               ║
 * ║      基于哈夫曼树的编/译码系统，实现文本数据的高效压缩编码与译码还原。      ║
 * ║      哈夫曼编码是一种贪心算法构建的最优前缀编码，保证了编码的无歧义性      ║
 * ║      和压缩效率的最优性——高频字符使用更短的编码，低频字符使用更长的编码。   ║
 * ║                                                                            ║
 * ║  【核心数据结构】                                                           ║
 * ║      HTNode — 哈夫曼树节点（静态数组存储，下标从 1 开始）                  ║
 * ║        - 下标 [1..n]      : 叶子节点，存储字符及权值（频度）               ║
 * ║        - 下标 [n+1..2n-1] : 内部节点，权值 = 左孩子权值 + 右孩子权值       ║
 * ║        - parent/lchild/rchild = 0 表示该关系不存在                          ║
 * ║                                                                            ║
 * ║      HCItem — 哈夫曼编码表项                                               ║
 * ║        - ch   : 对应字符                                                    ║
 * ║        - code : 该字符的哈夫曼编码串（二进制字符串形式）                    ║
 * ║                                                                            ║
 * ║  【功能模块】                                                               ║
 * ║      [1] 用户认证登录系统（用户名/密码，3 次重试）                         ║
 * ║      [2] 初始化 — 默认/自定义权值方案构建哈夫曼树                          ║
 * ║      [3] 编码 — 读取源文本，逐字符查表生成比特流                           ║
 * ║      [4] 译码 — 读取比特流，遍历哈夫曼树还原原文                           ║
 * ║      [5] 代码文件打印 — 每行 50 比特格式化显示                             ║
 * ║      [6] 哈夫曼树可视化 — 凹入表形式图形化展示树结构                       ║
 * ║                                                                            ║
 * ║  【输入/输出文件】                                                          ║
 * ║      hfmTree   — 哈夫曼树持久化文件（写入）                                ║
 * ║      ToBeTran  — 待编码的源文本文件（读取，不存在则使用内置报文）          ║
 * ║      CodeFile  — 编码后的比特流文件（写入/读取）                            ║
 * ║      TextFile  — 译码还原的文本文件（写入）                                ║
 * ║      TreePrint — 哈夫曼树图形化输出文件（写入）                             ║
 * ║                                                                            ║
 * ║  【编译方式】                                                               ║
 * ║      gcc -std=c99 -Wall -Wextra -Wpedantic -o main main.c                 ║
 * ║                                                                            ║
 * ║  【运行环境】C99 标准，支持 UTF-8 终端输出                                 ║
 * ║                                                                            ║
 * ╚══════════════════════════════════════════════════════════════════════════════╝
 */

/* ======================== 标准库头文件 ======================== */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║                         宏 定 义 (Constants & Macros)                   ║
 * ╠═══════════════════════════════════════════════════════════════════════════╣
 * ║  这些常量定义了系统的关键约束条件，修改它们可以调整系统容量。            ║
 * ║  注意：MAX_CHARS 决定了哈夫曼树的最大规模，树数组大小为 2*MAX_CHARS。    ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝ */

#define MAX_CHARS   30          /* 字符集最大容量（最多支持 30 个不同字符）      */
#define MAX_CODELEN 50          /* 单个字符哈夫曼编码的最大长度（比特数）        */
#define MAX_TEXT    1024        /* 源文本/译码文本最大长度（字符数）             */
#define MAX_CODEBUF 8192        /* 编码比特流缓冲区最大长度（比特数）            */
#define LINE_WIDTH  50          /* 打印代码文件时每行显示的比特数                */
#define LOGIN_USER  "admin"     /* 系统登录用户名（硬编码，演示用途）            */
#define LOGIN_PASS  "123456"    /* 系统登录密码（硬编码，演示用途）              */

/* ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║                        数 据 结 构 (Data Structures)                    ║
 * ╠═══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                           ║
 * ║  【HTNode — 哈夫曼树节点】                                                ║
 * ║                                                                           ║
 * ║  哈夫曼树采用静态数组存储，这是数据结构教材中的经典实现方式。             ║
 * ║  数组下标从 1 开始（而非 0），这样 parent/lchild/rchild 为 0 时          ║
 * ║  可以自然地表示"不存在"的语义，避免了下标判断的复杂性。                   ║
 * ║                                                                           ║
 * ║  存储布局：                                                                ║
 * ║    下标 [1..n]      → 叶子节点（n 个字符），ch 和 weight 有效             ║
 * ║    下标 [n+1..2n-1] → 内部节点，weight = 左孩子 + 右孩子                  ║
 * ║    下标 [2n-1]      → 根节点（权值等于所有叶子权值之和）                  ║
 * ║                                                                           ║
 * ║  【HCItem — 哈夫曼编码表项】                                              ║
 * ║                                                                           ║
 * ║  编码规则：从叶子到根回溯路径，左孩子编码为 '0'，右孩子编码为 '1'，       ║
 * ║  回溯完成后反转即得该字符的哈夫曼编码。这是前缀编码，保证无歧义译码。     ║
 * ║                                                                           ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝ */

/**
 * @brief 哈夫曼树节点结构体
 *
 * 每个节点存储四个关系指针（parent、lchild、rchild）和两个数据域（weight、ch）。
 * 通过 parent 指针可以从叶子向上回溯到根，用于生成编码；
 * 通过 lchild/rchild 指针可以从根向下遍历到叶子，用于译码。
 */
typedef struct {
    int  weight;                /* 节点权值：叶子节点为字符频度，                *
                                 * 内部节点为左右孩子权值之和                    */
    int  parent;                /* 父节点下标，0 表示无父节点（根节点或未使用）  */
    int  lchild;                /* 左孩子下标，0 表示无左孩子（叶子节点）        */
    int  rchild;                /* 右孩子下标，0 表示无右孩子（叶子节点）        */
    char ch;                    /* 对应字符（仅叶子节点有效，内部节点为 '\0'）   */
} HTNode;

/**
 * @brief 哈夫曼编码表项结构体
 *
 * 存储字符与其对应的哈夫曼编码串的映射关系。
 * 编码串以 '\0' 结尾的二进制字符串形式存储（如 "0110"），
 * 而非真正的二进制位，便于直接用字符串操作处理。
 */
typedef struct {
    char ch;                    /* 对应字符（如 'A'、'B' 等）                    */
    char code[MAX_CODELEN];     /* 哈夫曼编码串（如 "010"），以 '\0' 结尾        */
} HCItem;

/* ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║                       全 局 变 量 (Global State)                         ║
 * ╠═══════════════════════════════════════════════════════════════════════════╣
 * ║  使用 static 修饰，限制作用域在本文件内，避免命名冲突。                   ║
 * ║  哈夫曼树数组大小为 2*MAX_CHARS，足够容纳最多 30 个字符的完整树。         ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝ */

static HTNode huffmanTree[2 * MAX_CHARS];   /* 哈夫曼树静态数组，下标从 1 开始  */
static HCItem codeTable[MAX_CHARS];         /* 编码查找表，存储字符→编码的映射   */
static int    charCount = 0;                /* 当前字符集大小 n（叶子节点数）    */
static int    treeSize  = 0;                /* 树节点总数 = 2n - 1               */
static int    treeBuilt = 0;                /* 哈夫曼树是否已构建的标志位        */


/* ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║                模 块 一 ：工 具 函 数 (Utility Functions)                ║
 * ╠═══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                           ║
 * ║  本模块提供与业务逻辑无关的基础工具函数，包括：                            ║
 * ║    - 程序启动横幅展示（printBanner）                                      ║
 * ║    - 水平分隔线输出（printDivider）                                       ║
 * ║    - 带范围校验的整数读取（readInt）                                       ║
 * ║    - 编码表表格头/尾输出（printTableHeader/Footer）                       ║
 * ║                                                                           ║
 * ║  这些函数被其他模块广泛调用，是整个系统的基础设施。                        ║
 * ║                                                                           ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝ */

/**
 * @brief 打印程序启动横幅
 *
 * 使用 Unicode 制表符绘制精美的程序标题框，展示项目名称和英文副标题。
 * 在程序启动时调用，为用户提供视觉上的程序标识。
 */
static void printBanner(void)
{
    printf("\n");
    printf("  ╔══════════════════════════════════════════════════╗\n");
    printf("  ║          哈夫曼编/译码器  (项目39)              ║\n");
    printf("  ║        Huffman Encoding / Decoding System        ║\n");
    printf("  ╚══════════════════════════════════════════════════╝\n");
    printf("\n");
}

/**
 * @brief 打印水平分隔线
 *
 * 用于在菜单和输出区域之间添加视觉分隔，提升界面可读性。
 */
static void printDivider(void)
{
    printf("  ──────────────────────────────────────────────────\n");
}

/**
 * @brief 从标准输入读取一个整数，带范围校验和自动重试
 *
 * 实现思路：
 *   使用 fgets 读取整行输入（而非 scanf），避免输入缓冲区残留问题。
 *   通过 sscanf 解析整数，若解析失败或超出范围则提示重新输入。
 *   循环直到获得合法输入为止，保证调用者一定能拿到有效值。
 *
 * @param[in]  prompt  提示字符串（会自动添加缩进前缀）
 * @param[in]  min     允许的最小值（含）
 * @param[in]  max     允许的最大值（含）
 * @return     用户输入的合法整数，保证在 [min, max] 范围内
 *
 * @note 此函数会阻塞直到用户输入合法值，不会返回错误
 */
static int readInt(const char *prompt, int min, int max)
{
    int val;
    char buf[64];
    while (1) {
        printf("  %s", prompt);
        if (fgets(buf, sizeof(buf), stdin) == NULL) continue;
        if (sscanf(buf, "%d", &val) == 1 && val >= min && val <= max)
            return val;
        printf("  ?  请输入 [%d, %d] 范围内的整数！\n", min, max);
    }
}

/**
 * @brief 打印编码表的表格头
 *
 * 使用 Unicode 制表符绘制精美的表格头部，包含表名和列标题。
 * 与 printTableFooter() 配合使用，形成完整的表格框架。
 */
static void printTableHeader(void)
{
    printf("  ┌────────────────────────────────┐\n");
    printf("  │         编 码 表               │\n");
    printf("  ├──────┬─────────────────────────┤\n");
    printf("  │ 字符 │       编码              │\n");
    printf("  ├──────┼─────────────────────────┤\n");
}

/**
 * @brief 打印编码表的表格尾
 *
 * 与 printTableHeader() 配合使用，闭合表格框架。
 */
static void printTableFooter(void)
{
    printf("  └──────┴─────────────────────────┘\n");
}


/* ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║                模 块 二 ：登 录 系 统 (Authentication)                   ║
 * ╠═══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                           ║
 * ║  实现简单的用户名/密码认证机制，用于课程设计的交互完整性。                ║
 * ║  最多允许 3 次尝试，超过后程序自动退出。                                   ║
 * ║                                                                           ║
 * ║  注意：此为演示用途的简单认证，生产环境应使用加密存储和安全认证机制。     ║
 * ║                                                                           ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝ */

/**
 * @brief 执行用户登录验证
 *
 * 实现逻辑：
 *   1. 显示登录对话框
 *   2. 循环读取用户名和密码（最多 3 次）
 *   3. 与预设的 LOGIN_USER / LOGIN_PASS 比较
 *   4. 成功返回 1，失败次数耗尽返回 0
 *
 * 安全说明：
 *   - 使用 fgets 读取密码而非 gets，防止缓冲区溢出
 *   - 使用 strcspn 去除换行符，避免比较失败
 *   - 密码明文显示（演示用途，生产环境应隐藏输入）
 *
 * @return 1 登录成功，0 登录失败（超过尝试次数或输入流终止）
 */
static int doLogin(void)
{
    char user[64], pass[64];
    int attempts = 3;

    printf("\n  ┌─────────────────────────────────┐\n");
    printf("  │         系 统 登 录             │\n");
    printf("  └─────────────────────────────────┘\n");

    while (attempts-- > 0) {
        printf("  用户名: ");
        if (fgets(user, sizeof(user), stdin) == NULL) return 0;
        user[strcspn(user, "\n")] = '\0';
        printf("  密  码: ");
        if (fgets(pass, sizeof(pass), stdin) == NULL) return 0;
        pass[strcspn(pass, "\n")] = '\0';
        if (strcmp(user, LOGIN_USER) == 0 &&
            strcmp(pass, LOGIN_PASS) == 0) {
            printf("\n  ? 登录成功！欢迎使用哈夫曼编/译码器。\n");
            return 1;
        }
        printf("  ? 用户名或密码错误（剩余 %d 次机会）\n\n", attempts);
    }
    printf("  ? 登录失败次数过多，程序退出。\n");
    return 0;
}


/* ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║                模 块 三 ：菜 单 系 统 (Menu System)                      ║
 * ╠═══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                           ║
 * ║  主菜单是程序的交互核心，采用命令字母分发模式：                            ║
 * ║    I → 初始化建树 | E → 编码 | D → 译码                                  ║
 * ║    P → 打印代码   | T → 打印树 | Q → 退出                                ║
 * ║                                                                           ║
 * ║  菜单同时展示当前系统状态（字符集大小、树是否已建立），                    ║
 * ║  帮助用户了解当前可执行的操作。                                            ║
 * ║                                                                           ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝ */

/**
 * @brief 显示主菜单及当前系统状态
 *
 * 展示所有可用操作命令，并在底部显示当前系统状态：
 *   - 字符集大小（charCount）
 *   - 哈夫曼树是否已建立（treeBuilt）
 *
 * 状态信息帮助用户判断哪些操作可以执行（例如编码前必须先建树）。
 */
static void showMenu(void)
{
    printDivider();
    printf("  ╔══════════════════════════════════════╗\n");
    printf("  ║          主 菜 单                   ║\n");
    printf("  ╠══════════════════════════════════════╣\n");
    printf("  ║  I - 初始化（建立哈夫曼树）          ║\n");
    printf("  ║  E - 编码                            ║\n");
    printf("  ║  D - 译码                            ║\n");
    printf("  ║  P - 打印代码文件                    ║\n");
    printf("  ║  T - 打印哈夫曼树（图形化）          ║\n");
    printf("  ║  Q - 退出系统                        ║\n");
    printf("  ╚══════════════════════════════════════╝\n");
    printf("  当前状态: 字符集 %d 个 | 哈夫曼树 %s\n",
           charCount, treeBuilt ? "已建立 ?" : "未建立 ?");
    printDivider();
}


/* ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║           模 块 四 ：哈 夫 曼 树 构 建 (Huffman Tree Construction)       ║
 * ╠═══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                           ║
 * ║  本模块是整个系统的核心基础，负责构建哈夫曼树。                            ║
 * ║                                                                           ║
 * ║  【构建算法概述】                                                          ║
 * ║  哈夫曼树的构建是一个经典的贪心算法：                                      ║
 * ║    步骤 1: 初始化 n 个叶子节点（每个节点对应一个字符及其权值）            ║
 * ║    步骤 2: 重复 n-1 次合并操作：                                           ║
 * ║            a. 从当前无父节点的节点中选出权值最小的两个 m1、m2              ║
 * ║            b. 创建新父节点 i，权值 = m1.weight + m2.weight                ║
 * ║            c. 设置 m1.parent = m2.parent = i                              ║
 * ║            d. 设置 i.lchild = m1, i.rchild = m2                           ║
 * ║    步骤 3: 最后一个节点即为根节点                                          ║
 * ║                                                                           ║
 * ║  【时间复杂度】O(n?)，其中 n 为字符集大小                                  ║
 * ║    每次选取最小节点需要遍历 O(n)，共 n-1 次合并                           ║
 * ║    （若使用最小堆可优化至 O(n log n)，但本实现为简洁起见使用线性扫描）    ║
 * ║                                                                           ║
 * ║  【空间复杂度】O(n)，静态数组大小固定为 2*MAX_CHARS                        ║
 * ║                                                                           ║
 * ║  【权值方案】                                                              ║
 * ║    方案 1（默认）: 26 个英文字母，使用《数据结构》教材标准频度表           ║
 * ║    方案 2（自定义）: 用户手动输入字符集大小、字符及权值                    ║
 * ║                                                                           ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝ */

/**
 * @brief 加载默认权值方案（26 个英文字母，教材标准数据）
 *
 * 使用《数据结构》（严蔚敏版）教材中的标准频度表：
 *   A=186, B=64, C=13, D=22, E=32, F=103, G=21, H=15, I=47, J=57,
 *   K=1, L=5, M=32, N=57, O=63, P=15, Q=1, R=48, S=51, T=80,
 *   U=23, V=8, W=18, X=1, Y=16, Z=1
 *
 * 这组数据模拟了英文文本中各字母的出现频率分布，
 * 权值越大表示该字母在典型英文文本中出现越频繁。
 *
 * @note 节点存储从下标 1 开始，与哈夫曼树数组布局对齐
 */
static void initDefaultTree(void)
{
    const char chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    const int weights[] = {
        186, 64, 13, 22, 32, 103, 21, 15, 47, 57,
          1,  5, 32, 57, 63,  15,  1, 48, 51, 80,
         23,  8, 18,  1, 16,   1
    };
    charCount = 26;
    for (int i = 0; i < charCount; i++) {
        huffmanTree[i + 1].ch     = chars[i];
        huffmanTree[i + 1].weight = weights[i];
    }
    printf("  ? 已加载默认权值方案（26个字母，教材数据）\n");
}

/**
 * @brief 自定义输入字符集及权值
 *
 * 交互式读取流程：
 *   1. 读取字符集大小 n（范围 1~MAX_CHARS）
 *   2. 循环 n 次，每次读取一个字符和对应的权值
 *   3. 字符自动转为大写存储，保证编码一致性
 *
 * @note 输入的字符会自动转为大写，权值范围为 1~9999
 */
static void initCustomTree(void)
{
    char line[256];
    charCount = readInt("请输入字符集大小 n (1~26): ", 1, MAX_CHARS);
    for (int i = 0; i < charCount; i++) {
        char prompt[64];
        printf("  请输入第 %d 个字符: ", i + 1);
        if (fgets(line, sizeof(line), stdin) == NULL) return;
        huffmanTree[i + 1].ch = (char)toupper((unsigned char)line[0]);
        snprintf(prompt, sizeof(prompt),
                 "请输入字符 '%c' 的权值: ", huffmanTree[i + 1].ch);
        huffmanTree[i + 1].weight = readInt(prompt, 1, 9999);
    }
    printf("  ? 已读入 %d 个字符及权值\n", charCount);
}

/**
 * @brief 在指定范围内查找权值最小且无父节点的节点
 *
 * 这是哈夫曼树构建过程的核心辅助函数。通过线性扫描在 [1..limit]
 * 范围内找到满足条件的权值最小节点。
 *
 * 查找条件：
 *   1. 节点无父节点（parent == 0），即尚未被合并
 *   2. 节点下标不等于 exclude（用于排除第一次已选中的节点）
 *   3. 在满足条件的节点中选择权值最小的
 *
 * @param[in]  limit   搜索范围上界（含），通常为当前已初始化的节点数
 * @param[in]  exclude 需要排除的节点下标（0 表示不排除任何节点）
 * @return     权值最小的节点下标；若未找到返回 0
 *
 * @note 时间复杂度 O(limit)，每次建树过程中被调用 O(n) 次
 * @note 此函数仅在 buildHuffmanTree() 内部被调用
 */
static int findMinWeight(int limit, int exclude)
{
    int minIdx = 0;
    for (int j = 1; j <= limit; j++) {
        if (huffmanTree[j].parent == 0 && j != exclude) {
            /*--- 贪心选择：在无父节点中找权值最小的 ---*/
            if (minIdx == 0 ||
                huffmanTree[j].weight < huffmanTree[minIdx].weight)
                minIdx = j;
        }
    }
    return minIdx;
}

/**
 * @brief 将哈夫曼树数据持久化到 hfmTree 文件
 *
 * 文件格式设计为纯文本，便于人工阅读和调试：
 *   第 1 行：字符集大小 n
 *   第 2~n+1 行：每行一个"字符 权值"对
 *   第 n+2 行：树节点总数 2n-1
 *   第 n+3~3n+1 行：每行一个节点的 "weight parent lchild rchild"
 *
 * @note 文件以写模式打开，若已存在则覆盖
 */
static void saveTreeToFile(void)
{
    FILE *fp = fopen("hfmTree", "w");
    if (fp == NULL) { printf("  ?  无法保存 hfmTree 文件\n"); return; }
    fprintf(fp, "%d\n", charCount);
    for (int i = 1; i <= charCount; i++)
        fprintf(fp, "%c %d\n", huffmanTree[i].ch, huffmanTree[i].weight);
    fprintf(fp, "%d\n", treeSize);
    for (int i = 1; i <= treeSize; i++)
        fprintf(fp, "%d %d %d %d\n",
                huffmanTree[i].weight, huffmanTree[i].parent,
                huffmanTree[i].lchild, huffmanTree[i].rchild);
    fclose(fp);
}

/**
 * @brief 构建哈夫曼树（核心算法）
 *
 * 经典哈夫曼建树算法，分两个阶段完成：
 *
 * 【阶段一：初始化】
 *   清除所有节点的 parent/lchild/rchild 关系（设为 0）。
 *   对于下标 > n 的内部节点，额外清除 weight 和 ch。
 *   前 n 个节点保留用户已设置的字符和权值。
 *
 * 【阶段二：贪心合并】
 *   循环 n-1 次，每次执行以下操作：
 *     1. 调用 findMinWeight(i-1, 0) 选出权值最小的节点 m1
 *     2. 调用 findMinWeight(i-1, m1) 选出权值次小的节点 m2
 *     3. 将 m1、m2 的 parent 指向新节点 i
 *     4. 将 i 的 lchild 设为 m1，rchild 设为 m2
 *     5. i 的权值 = m1.weight + m2.weight
 *   循环结束后，下标 treeSize (2n-1) 即为根节点。
 *
 * 【构建完成后】
 *   设置 treeBuilt = 1，并将树数据保存到 hfmTree 文件。
 *
 * @pre  charCount > 0，且 huffmanTree[1..charCount] 已填充字符和权值
 * @post treeBuilt 设为 1，树数据写入 hfmTree 文件
 *
 * @note 时间复杂度 O(n?)，空间复杂度 O(n)
 * @note 贪心策略保证了生成的编码是最优前缀编码
 */
static void buildHuffmanTree(void)
{
    int n = charCount;
    treeSize = 2 * n - 1;

    /*--- 阶段一：初始化所有节点，清除 parent/child 关系 ---*/
    for (int i = 1; i <= treeSize; i++) {
        huffmanTree[i].parent = 0;
        huffmanTree[i].lchild = 0;
        huffmanTree[i].rchild = 0;
        if (i > n) { huffmanTree[i].weight = 0; huffmanTree[i].ch = '\0'; }
    }

    /*--- 阶段二：贪心合并 —— 每次选两个最小权值节点合并为新父节点 ---*/
    for (int i = n + 1; i <= treeSize; i++) {
        int m1 = findMinWeight(i - 1, 0);       /* 权值最小的节点              */
        int m2 = findMinWeight(i - 1, m1);       /* 权值次小的节点              */
        huffmanTree[m1].parent = i;              /* m1 成为 i 的左孩子          */
        huffmanTree[m2].parent = i;              /* m2 成为 i 的右孩子          */
        huffmanTree[i].lchild  = m1;
        huffmanTree[i].rchild  = m2;
        huffmanTree[i].weight  = huffmanTree[m1].weight +
                                 huffmanTree[m2].weight;
    }

    /*--- 建树完成，持久化到文件 ---*/
    treeBuilt = 1;
    saveTreeToFile();
    printf("  ? 哈夫曼树建立完成（共 %d 个节点），已保存至 hfmTree\n",
           treeSize);
}


/* ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║              模 块 五 ：编 码 模 块 (Encoding)                           ║
 * ╠═══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                           ║
 * ║  编码模块的核心任务：                                                      ║
 * ║    1. 从已构建的哈夫曼树生成编码表（字符 → 编码串的映射）                 ║
 * ║    2. 读取源文本，逐字符查表编码                                          ║
 * ║    3. 将编码后的比特流写入文件                                             ║
 * ║                                                                           ║
 * ║  【编码生成原理】                                                          ║
 * ║  对每个叶子节点（字符），从叶子沿 parent 指针回溯到根：                    ║
 * ║    - 若当前节点是父节点的左孩子 → 记录 '0'                               ║
 * ║    - 若当前节点是父节点的右孩子 → 记录 '1'                               ║
 * ║  回溯完成后反转路径即得该字符的哈夫曼编码。                               ║
 * ║                                                                           ║
 * ║  这种编码方式保证了前缀编码的性质：任何字符的编码都不是另一个字符          ║
 * ║  编码的前缀，因此译码时可以无歧义地逐比特解析。                            ║
 * ║                                                                           ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝ */

/**
 * @brief 生成哈夫曼编码表
 *
 * 对每个叶子节点执行回溯操作，生成其哈夫曼编码：
 *   1. 从叶子节点 i 出发，沿 parent 指针向上回溯
 *   2. 若当前节点 c 是父节点 f 的左孩子，记录 '0'
 *   3. 若当前节点 c 是父节点 f 的右孩子，记录 '1'
 *   4. 回溯到根节点后，反转记录的字符串即为编码
 *
 * 举例：若某字符的回溯路径为 右→左→右，则逆序记录为 "010"，
 *       反转后编码为 "010"（实际取决于具体路径方向）。
 *
 * @pre  哈夫曼树已构建（treeBuilt == 1）
 * @post codeTable[0..charCount-1] 填充完毕，每个字符都有对应编码
 *
 * @note 时间复杂度 O(n * h)，其中 h 为树高（最坏 O(n)）
 * @note 编码结果存储在全局 codeTable 数组中
 */
static void generateCodes(void)
{
    char temp[MAX_CODELEN];
    for (int i = 1; i <= charCount; i++) {
        int pos = 0, c = i, f = huffmanTree[c].parent;
        /*--- 从叶子回溯到根，逆序记录路径上的 0/1 ---*/
        while (f != 0) {
            temp[pos++] = (huffmanTree[f].lchild == c) ? '0' : '1';
            c = f; f = huffmanTree[c].parent;
        }
        temp[pos] = '\0';
        /*--- 反转得到正序编码 ---*/
        codeTable[i - 1].ch = huffmanTree[i].ch;
        for (int j = 0; j < pos; j++)
            codeTable[i - 1].code[j] = temp[pos - 1 - j];
        codeTable[i - 1].code[pos] = '\0';
    }
}

/**
 * @brief 在编码表中查找指定字符的哈夫曼编码
 *
 * 线性扫描编码表，返回匹配字符的编码字符串。
 * 由于字符集通常较小（≤30），线性查找的性能完全足够。
 *
 * @param[in]  ch  待查找的字符（大写字母）
 * @return     该字符的编码字符串指针；若未找到返回 NULL
 *
 * @note 时间复杂度 O(n)，n 为字符集大小
 */
static const char *findCode(char ch)
{
    for (int i = 0; i < charCount; i++)
        if (codeTable[i].ch == ch) return codeTable[i].code;
    return NULL;
}

/**
 * @brief 在终端显示完整的编码表
 *
 * 以精美的 Unicode 表格形式展示所有字符及其对应编码。
 * 用于编码完成后让用户直观查看编码结果。
 */
static void displayCodeTable(void)
{
    printTableHeader();
    for (int i = 0; i < charCount; i++)
        printf("  │  %c   │ %-23s │\n",
               codeTable[i].ch, codeTable[i].code);
    printTableFooter();
}

/**
 * @brief 读取待编码的源文本
 *
 * 读取策略（两级回退）：
 *   1. 优先从 ToBeTran 文件读取源文本
 *   2. 若文件不存在，使用内置测试报文 "THISPROGRAMISMYFAVORITE"
 *      并自动创建 ToBeTran 文件以便后续使用
 *
 * @param[out] text  存放读取到的文本缓冲区
 * @param[in]  size  text 缓冲区大小（含 '\0' 终止符）
 *
 * @note 读取后会去除末尾的换行符
 */
static void readSourceText(char *text, int size)
{
    FILE *fin = fopen("ToBeTran", "r");
    if (fin == NULL) {
        printf("  ?  ToBeTran 文件不存在，使用内置测试报文\n");
        snprintf(text, (size_t)size, "THISPROGRAMISMYFAVORITE");
        /*--- 自动创建 ToBeTran 文件以便后续使用 ---*/
        fin = fopen("ToBeTran", "w");
        if (fin) { fprintf(fin, "%s", text); fclose(fin); }
    } else {
        if (fgets(text, (size_t)size, fin) == NULL) text[0] = '\0';
        text[strcspn(text, "\n")] = '\0';
        fclose(fin);
    }
}

/**
 * @brief 执行编码操作（编码模块主入口）
 *
 * 完整编码流程：
 *   1. 前置检查：确认哈夫曼树已构建
 *   2. 生成编码表：调用 generateCodes() 为每个字符生成哈夫曼编码
 *   3. 读取源文本：从 ToBeTran 文件或使用内置报文
 *   4. 逐字符编码：查表获取编码串并追加到比特流缓冲区
 *   5. 写入文件：将完整比特流写入 CodeFile
 *   6. 显示结果：打印编码表和统计信息
 *
 * @pre  哈夫曼树已构建（treeBuilt == 1）
 * @post CodeFile 文件包含编码后的比特流（如 "01101001..."）
 *
 * @note 未在字符集中的字符会被跳过并给出警告
 * @note 编码缓冲区溢出时会截断并给出警告
 */
static void doEncode(void)
{
    FILE *fout;
    char text[MAX_TEXT], codebuf[MAX_CODEBUF];
    int  codeLen = 0;

    if (!treeBuilt) {
        printf("  ?  请先建立哈夫曼树（菜单 I）！\n"); return;
    }

    /*--- 步骤 1: 生成编码表 ---*/
    generateCodes();

    /*--- 步骤 2: 读取源文本 ---*/
    readSourceText(text, MAX_TEXT);

    /*--- 步骤 3: 逐字符编码，拼接比特流 ---*/
    for (int i = 0; text[i] != '\0'; i++) {
        char upper = (char)toupper((unsigned char)text[i]);
        const char *code = findCode(upper);
        if (code) {
            int len = (int)strlen(code);
            if (codeLen + len >= MAX_CODEBUF) {
                printf("  ?  编码缓冲区溢出，已截断\n");
                break;
            }
            memcpy(codebuf + codeLen, code, (size_t)len);
            codeLen += len;
        } else {
            printf("  ?  字符 '%c' 不在字符集中，已跳过\n", text[i]);
        }
    }
    codebuf[codeLen] = '\0';

    /*--- 步骤 4: 将编码结果写入文件 ---*/
    fout = fopen("CodeFile", "w");
    if (!fout) { printf("  ? 无法创建 CodeFile 文件！\n"); return; }
    fprintf(fout, "%s", codebuf);
    fclose(fout);

    /*--- 步骤 5: 显示编码表和统计信息 ---*/
    displayCodeTable();
    printf("\n  原文: %s\n  编码长度: %d 比特\n", text, codeLen);
    printf("  ? 编码完成，结果已保存至 CodeFile\n");
}


/* ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║              模 块 六 ：译 码 模 块 (Decoding)                           ║
 * ╠═══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                           ║
 * ║  译码是编码的逆过程：从比特流还原原始文本。                                ║
 * ║                                                                           ║
 * ║  【译码原理】                                                              ║
 * ║  哈夫曼编码的前缀性质保证了译码的唯一性。译码时：                          ║
 * ║    1. 从根节点开始遍历                                                    ║
 * ║    2. 读取一个比特：'0' 走左子树，'1' 走右子树                            ║
 * ║    3. 到达叶子节点时，输出该叶子对应的字符，然后回到根节点继续            ║
 * ║    4. 重复直到比特流耗尽                                                  ║
 * ║                                                                           ║
 * ║  由于前缀编码的性质，每当我们到达一个叶子节点时，                          ║
 * ║  可以确定当前比特序列恰好对应一个完整的字符编码，无需回溯。                ║
 * ║                                                                           ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝ */

/**
 * @brief 执行译码操作（译码模块主入口）
 *
 * 完整译码流程：
 *   1. 前置检查：确认哈夫曼树已构建
 *   2. 读取编码流：从 CodeFile 文件加载比特流
 *   3. 遍历译码：从根节点开始，逐比特在树上行走
 *      - '0' → 进入左子树
 *      - '1' → 进入右子树
 *      - 到达叶子（lchild == 0 && rchild == 0）→ 输出字符，回到根
 *   4. 写入文件：将译码结果写入 TextFile
 *
 * @pre  哈夫曼树已构建（treeBuilt == 1），CodeFile 文件存在
 * @post TextFile 文件包含译码还原的文本
 *
 * @note 比特流中的非法字符（非 '0'/'1'）会被自动跳过
 */
static void doDecode(void)
{
    FILE *fin, *fout;
    char codebuf[MAX_CODEBUF], decoded[MAX_TEXT];
    int  decLen = 0;

    if (!treeBuilt) {
        printf("  ?  请先建立哈夫曼树（菜单 I）！\n"); return;
    }

    /*--- 步骤 1: 从 CodeFile 读取编码比特流 ---*/
    fin = fopen("CodeFile", "r");
    if (!fin) {
        printf("  ?  CodeFile 不存在！请先执行编码（菜单 E）。\n");
        return;
    }
    if (fgets(codebuf, sizeof(codebuf), fin) == NULL) codebuf[0] = '\0';
    fclose(fin);

    /*--- 步骤 2: 译码核心 —— 从根节点沿比特流遍历哈夫曼树 ---*/
    int root = treeSize, cur = root;
    for (int i = 0; codebuf[i] != '\0'; i++) {
        if (codebuf[i] == '0')      cur = huffmanTree[cur].lchild;
        else if (codebuf[i] == '1') cur = huffmanTree[cur].rchild;
        else continue;  /* 跳过非法字符（容错处理） */
        /*--- 到达叶子节点：输出字符并重置到根节点 ---*/
        if (huffmanTree[cur].lchild == 0 &&
            huffmanTree[cur].rchild == 0) {
            decoded[decLen++] = huffmanTree[cur].ch;
            cur = root;
        }
    }
    decoded[decLen] = '\0';

    /*--- 步骤 3: 将译码结果写入 TextFile ---*/
    fout = fopen("TextFile", "w");
    if (!fout) { printf("  ? 无法创建 TextFile 文件！\n"); return; }
    fprintf(fout, "%s", decoded);
    fclose(fout);
    printf("\n  译码结果: %s\n  ? 译码完成，结果已保存至 TextFile\n", decoded);
}


/* ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║           模 块 七 ：代 码 文 件 打 印 (Code File Printer)               ║
 * ╠═══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                           ║
 * ║  将 CodeFile 中的比特流以格式化的表格形式显示在终端上。                   ║
 * ║  每行显示 LINE_WIDTH (50) 个比特，便于人工阅读和校验。                    ║
 * ║  不足一行的部分用空格填充，保持表格边框对齐。                             ║
 * ║                                                                           ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝ */

/**
 * @brief 读取 CodeFile 并以格式化表格形式打印
 *
 * 从 CodeFile 文件加载编码比特流，以每行 50 比特的格式
 * 在终端上以 Unicode 表格形式展示，并在底部显示总比特数。
 *
 * @pre  CodeFile 文件存在（需先执行编码操作）
 */
static void printCodeFile(void)
{
    FILE *fin;
    char codebuf[MAX_CODEBUF];

    fin = fopen("CodeFile", "r");
    if (!fin) {
        printf("  ?  CodeFile 不存在！请先执行编码（菜单 E）。\n");
        return;
    }
    if (fgets(codebuf, sizeof(codebuf), fin) == NULL) codebuf[0] = '\0';
    fclose(fin);

    int len = (int)strlen(codebuf);
    printf("\n  ┌──────────────────────────────────────────────────┐\n");
    printf("  │              代 码 文 件 内 容                   │\n");
    printf("  ├──────────────────────────────────────────────────┤\n");

    int count = 0;
    for (int i = 0; i < len; i++) {
        if (count == 0) printf("  │ ");
        putchar(codebuf[i]);
        count++;
        if (count == LINE_WIDTH) { printf(" │\n"); count = 0; }
    }
    /*--- 最后一行不足 LINE_WIDTH 个字符时用空格填充对齐 ---*/
    if (count > 0) {
        for (int j = count; j < LINE_WIDTH; j++) putchar(' ');
        printf(" │\n");
    }
    printf("  └──────────────────────────────────────────────────┘\n");
    printf("  总比特数: %d\n", len);
}


/* ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║         模 块 八 ：哈 夫 曼 树 可 视 化 (Tree Visualization)              ║
 * ╠═══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                           ║
 * ║  使用凹入表（indented tree）形式递归打印哈夫曼树的层次结构。              ║
 * ║                                                                           ║
 * ║  【显示规则】                                                              ║
 * ║    - 右子树（编码 '1'）显示在上方，左子树（编码 '0'）显示在下方          ║
 * ║    - 这样从上到下阅读时，上方对应 "1" 路径，下方对应 "0" 路径            ║
 * ║    - 叶子节点显示 [字符] 和权值，内部节点显示 (#) 和权值                  ║
 * ║    - 使用 ├── 和 └── 连接线表示父子关系                                  ║
 * ║                                                                           ║
 * ║  【递归策略】                                                              ║
 * ║  采用先右后左的遍历顺序（反向中序遍历），使右子树自然显示在上方。         ║
 * ║  每层递归通过 prefix 字符串传递缩进前缀，实现对齐效果。                   ║
 * ║                                                                           ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝ */

/**
 * @brief 递归打印子树（凹入表形式）
 *
 * 采用先右后左的反向中序遍历，使右子树（编码 '1'）显示在上方，
 * 左子树（编码 '0'）显示在下方，符合从上到下阅读的习惯。
 *
 * @param[in,out] fp      输出文件指针（可为 NULL，此时仅屏幕输出）
 * @param[in]     idx     当前节点在 huffmanTree 数组中的下标
 * @param[in]     depth   当前节点的深度（根节点深度为 0）
 * @param[in]     prefix  当前行的前缀字符串（用于缩进和连接线绘制）
 * @param[in]     isLast  当前节点是否为父节点的最后一个孩子
 *
 * @note isLast 参数决定使用 "└──"（最后一个孩子）还是 "├──"（非最后一个）
 * @note prefix 参数在递归过程中不断累积，实现层级缩进效果
 */
static void printSubTree(FILE *fp, int idx, int depth, char *prefix,
                         int isLast)
{
    char newPrefix[256];
    if (idx == 0) return;

    /*--- 构建子节点的前缀：最后一个孩子用空格，其他用竖线 ---*/
    snprintf(newPrefix, sizeof(newPrefix), "%s%s",
             prefix, isLast ? "    " : "│   ");

    /*--- 先递归右子树（显示在上方） ---*/
    if (huffmanTree[idx].rchild != 0)
        printSubTree(fp, huffmanTree[idx].rchild, depth + 1,
                     newPrefix, huffmanTree[idx].lchild == 0 ? 1 : 0);

    /*--- 打印当前节点：叶子显示字符，内部节点显示 '#' ---*/
    {
        char line[512];
        const char *br = (depth == 0) ? "" :
                         (isLast ? "└── " : "├── ");
        if (huffmanTree[idx].lchild == 0 &&
            huffmanTree[idx].rchild == 0)
            snprintf(line, sizeof(line), "%s%s[%c] w=%d\n",
                     prefix, br, huffmanTree[idx].ch,
                     huffmanTree[idx].weight);
        else
            snprintf(line, sizeof(line), "%s%s(#) w=%d\n",
                     prefix, br, huffmanTree[idx].weight);
        printf("%s", line);
        if (fp) fprintf(fp, "%s", line);
    }

    /*--- 递归左子树（显示在下方） ---*/
    if (huffmanTree[idx].lchild != 0)
        printSubTree(fp, huffmanTree[idx].lchild, depth + 1,
                     newPrefix, 1);
}

/**
 * @brief 将编码表写入文件
 *
 * 以 "字符\t编码" 的表格形式将编码表写入 TreePrint 文件，
 * 方便用户在文件中查看完整的编码映射关系。
 *
 * @param[in]  fp  输出文件指针（已打开的可写文件）
 */
static void writeCodeTableToFile(FILE *fp)
{
    fprintf(fp, "编码表:\n字符\t编码\n");
    for (int i = 0; i < charCount; i++)
        fprintf(fp, "%c\t%s\n", codeTable[i].ch, codeTable[i].code);
    fprintf(fp, "\n凹入表形式:\n");
}

/**
 * @brief 打印哈夫曼树（可视化主入口）
 *
 * 完整流程：
 *   1. 前置检查：确认哈夫曼树已构建
 *   2. 打开 TreePrint 文件用于同时输出到文件（失败仅警告，不阻断）
 *   3. 生成编码表并在终端显示
 *   4. 将编码表写入文件
 *   5. 以凹入表形式递归打印树结构（同时输出到屏幕和文件）
 *   6. 关闭文件
 *
 * @pre  哈夫曼树已构建（treeBuilt == 1）
 * @post TreePrint 文件包含编码表和树形结构的文本表示
 */
static void printTreeVisual(void)
{
    FILE *fp;
    if (!treeBuilt) {
        printf("  ?  请先建立哈夫曼树（菜单 I）！\n"); return;
    }
    fp = fopen("TreePrint", "w");
    if (!fp) printf("  ?  无法创建 TreePrint 文件，仅屏幕输出\n");

    printf("\n  ═══════════════════════════════════════════\n");
    printf("         哈夫曼树（树形结构）\n");
    printf("         左0 / 右1，根节点在底部\n");
    printf("  ═══════════════════════════════════════════\n\n");
    if (fp) fprintf(fp, "哈夫曼树（树形结构）\n左0 / 右1\n\n");

    generateCodes();
    displayCodeTable();
    if (fp) writeCodeTableToFile(fp);

    printf("\n  ──── 凹入表形式 ────\n\n");
    printSubTree(fp, treeSize, 0, "", 1);
    printf("\n");

    if (fp) {
        fclose(fp);
        printf("  ? 树形结构已保存至 TreePrint\n");
    }
}


/* ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║           模 块 九 ：初 始 化 菜 单 处 理 (Init Menu Handler)            ║
 * ╠═══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                           ║
 * ║  处理用户选择初始化方式的子菜单，并调用相应的初始化和建树函数。            ║
 * ║                                                                           ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝ */

/**
 * @brief 处理初始化菜单：选择权值方案并构建哈夫曼树
 *
 * 提供两种权值输入方式：
 *   1. 使用默认方案 — 26 个字母，教材标准频度数据
 *   2. 自定义输入 — 用户手动输入字符集大小、字符及权值
 *
 * 选择方案后自动调用 buildHuffmanTree() 完成建树。
 */
static void handleInit(void)
{
    printf("\n  ┌──────────────────────────────────────┐\n");
    printf("  │  选择权值方案:                        │\n");
    printf("  │    1 - 使用默认方案（教材测试数据）   │\n");
    printf("  │    2 - 自定义输入字符和权值           │\n");
    printf("  └──────────────────────────────────────┘\n");
    if (readInt("请选择 (1-2): ", 1, 2) == 1)
        initDefaultTree();
    else
        initCustomTree();
    buildHuffmanTree();
}


/* ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║           模 块 十 ：主 菜 单 循 环 (Main Menu Loop)                     ║
 * ╠═══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                           ║
 * ║  程序的主交互循环，采用 while(1) + switch-case 模式：                      ║
 * ║    1. 显示菜单和系统状态                                                  ║
 * ║    2. 读取用户输入的命令字符                                              ║
 * ║    3. 根据命令分发到对应的功能函数                                        ║
 * ║    4. 循环直到用户输入 'Q' 退出                                           ║
 * ║                                                                           ║
 * ║  命令不区分大小写（统一转为大写处理）。                                    ║
 * ║                                                                           ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝ */

/**
 * @brief 主菜单循环：读取用户输入并分发到对应功能
 *
 * 支持的命令：
 *   I - 初始化（建立哈夫曼树）
 *   E - 编码（生成比特流）
 *   D - 译码（还原文本）
 *   P - 打印代码文件（格式化显示比特流）
 *   T - 打印哈夫曼树（图形化展示）
 *   Q - 退出系统
 */
static void runMenu(void)
{
    char choice[16];
    while (1) {
        showMenu();
        printf("  请选择操作: ");
        if (fgets(choice, sizeof(choice), stdin) == NULL) break;
        choice[strcspn(choice, "\n")] = '\0';
        switch ((char)toupper((unsigned char)choice[0])) {
        case 'I': handleInit();            break;
        case 'E': doEncode();              break;
        case 'D': doDecode();              break;
        case 'P': printCodeFile();         break;
        case 'T': printTreeVisual();       break;
        case 'Q':
            printf("\n  ? 感谢使用，再见！\n\n"); return;
        default:
            printf("  ?  无效选项，请重新输入。\n"); break;
        }
    }
}


/* ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║                      程 序 入 口 (Entry Point)                           ║
 * ╠═══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                           ║
 * ║  主函数是程序的入口点，执行流程：                                          ║
 * ║    1. 打印启动横幅，展示程序标题                                          ║
 * ║    2. 执行用户登录验证（最多 3 次尝试）                                   ║
 * ║    3. 登录成功后进入主菜单循环                                             ║
 * ║    4. 用户选择退出后正常返回                                               ║
 * ║                                                                           ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝ */

/**
 * @brief 主函数 — 程序入口
 *
 * @return 0 正常退出，1 登录失败
 */
int main(void)
{
    printBanner();
    if (!doLogin()) return 1;
    runMenu();
    return 0;
}
