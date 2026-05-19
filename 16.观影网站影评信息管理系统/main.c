/*
 * ╔══════════════════════════════════════════════════════════════════════════╗
 * ║                                                                        ║
 * ║              ★  观 影 网 站 影 评 信 息 管 理 系 统  ★               ║
 * ║                                                                        ║
 * ║  ┌──────────────────────────────────────────────────────────────────┐  ║
 * ║  │  项目名称：观影网站影评信息管理系统                               │  ║
 * ║  │  功能描述：对用户、影片、影评三类实体进行增删改查的一体化管理     │  ║
 * ║  │  数据结构：单向链表（用户/影片/影评各一条独立链表）               │  ║
 * ║  │  持久化  ：文本文件存储，字段以 '|' 分隔                         │  ║
 * ║  │  交互方式：菜单驱动的命令行界面（CLI）                            │  ║
 * ║  └──────────────────────────────────────────────────────────────────┘  ║
 * ║                                                                        ║
 * ║  学生：惠俊卓          学号：424123888888          班级：华信竞赛队A部║
 * ║  审核：HuiJunzhuo║
 * ║  学年学期：2025-2026学年第二学期算法复习║
 * ║                                                                        ║
 * ║  编译：gcc -std=c99 -o movie_system main.c                           ║
 * ║  运行：./movie_system                                                  ║
 * ║                                                                        ║
 * ╚══════════════════════════════════════════════════════════════════════════╝
 *
 * ======================== 系统架构总览 ========================
 *
 *  本系统采用经典的"链表 + 文件"架构，核心设计思想如下：
 *
 *  1. 数据层：三条独立的单向链表分别存储用户、影片、影评数据，
 *     每条链表由全局头指针管理，节点通过 malloc 动态分配。
 *
 *  2. 持久化层：链表数据以纯文本格式保存到 .dat 文件，
 *     字段之间以竖线 '|' 分隔，便于 sscanf 解析恢复。
 *
 *  3. 业务层：围绕三条链表提供完整的 CRUD（增删改查）操作，
 *     并通过关联查询实现跨实体的信息联动展示。
 *
 *  4. 交互层：采用三级菜单体系（主菜单→子菜单→操作），
 *     用户通过数字选择驱动程序执行。
 *
 * ======================== 设计权衡说明 ========================
 *
 *  选用单向链表而非数组/动态数组的原因：
 *  - 插入/删除操作无需移动元素，O(1)（已知前驱节点时）
 *  - 不需要预分配固定大小的存储空间
 *  - 实现简单，适合作为课程设计的数据结构练习
 *
 *  选用纯文本文件而非二进制文件的原因：
 *  - 可读性强，便于调试和人工检查
 *  - 跨平台兼容性好
 *  - 课程设计场景下数据量不大，文本解析开销可接受
 *
 * ======================== 模块索引 ========================
 *
 *  [1] 常量与宏定义       — 长度限制、文件路径
 *  [2] 数据结构定义       — UserNode / MovieNode / ReviewNode
 *  [3] 全局状态           — 链表头指针、ID自增计数器
 *  [4] 工具函数           — 输入处理、输出美化
 *  [5] 链表操作（用户）   — 创建、追加、查找、释放
 *  [6] 链表操作（影片）   — 创建、追加、查找、释放
 *  [7] 链表操作（影评）   — 创建、追加、释放
 *  [8] 数据持久化（写入） — 三条链表 → 三个文件
 *  [9] 数据持久化（读取） — 三个文件 → 三条链表
 *  [10] 测试数据          — 预置的演示数据
 *  [11] 用户管理功能      — 浏览/添加/修改/删除/查询
 *  [12] 影片管理功能      — 浏览/添加/修改/删除/查询
 *  [13] 影评管理功能      — 浏览/查询（含关联展示）
 *  [14] 菜单系统          — 主菜单 + 三个子菜单
 *  [15] 主函数            — 启动入口
 *
 * ================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>


/* ═══════════════════════════════════════════════════════════════
 *  [1] 常量与宏定义
 * ═══════════════════════════════════════════════════════════════
 *
 *  这些常量定义了系统中各类字符串字段的最大允许长度，
 *  以及数据文件的存储路径。
 *
 *  为什么用宏而不是 enum 或 const？
 *  — 宏可以在数组声明中直接用作维度，C99 的 const 变量不行。
 *  — 宏在预处理阶段展开，不存在运行时开销。
 *
 *  字段长度说明：
 *  - MAX_NAME_LEN(64)  ：适用于用户名、影片名、导演名等短文本
 *  - MAX_EMAIL_LEN(128)：邮箱地址通常较长，单独设一个更大的值
 *  - MAX_URL_LEN(256)  ：影评链接可能很长，需要足够的缓冲空间
 *  - MAX_LINE_LEN(512) ：文件读取的行缓冲区，覆盖一行中所有字段之和
 */

#define MAX_NAME_LEN    64      /* 名称类字段最大长度（含 '\0'） */
#define MAX_EMAIL_LEN   128     /* 邮箱最大长度（含 '\0'）       */
#define MAX_URL_LEN     256     /* URL最大长度（含 '\0'）        */
#define MAX_LINE_LEN    512     /* 文件读取行缓冲区长度           */

/* 数据文件路径 —— 程序运行目录下的 .dat 文件 */
#define USER_FILE       "users.dat"     /* 用户数据文件 */
#define MOVIE_FILE      "movies.dat"    /* 影片数据文件 */
#define REVIEW_FILE     "reviews.dat"   /* 影评数据文件 */


/* ═══════════════════════════════════════════════════════════════
 *  [2] 数据结构定义
 * ═══════════════════════════════════════════════════════════════
 *
 *  系统管理三类核心实体，每类实体用一个单向链表节点表示。
 *  三个结构体的设计遵循相同范式：
 *    - 数据字段在前
 *    - next 指针在末尾
 *    - 字符串字段使用固定长度数组（避免动态分配的复杂性）
 *
 *  三者之间的关联关系：
 *    User (1) ──→ (N) Review (N) ←── (1) Movie
 *    一个用户可以发表多条影评，一部影片可以被多人评论。
 *    Review 通过 userId 和 movieId 字段建立外键关联。
 *
 * ================================================================
 */

/*--- 用户信息节点 ---*/
typedef struct UserNode {
    int     id;                         /* 用户编号（系统自动生成，唯一） */
    char    username[MAX_NAME_LEN];     /* 用户名（登录标识/显示名）     */
    char    level[MAX_NAME_LEN];        /* 用户等级（如：普通/会员/VIP）  */
    char    ageGroup[MAX_NAME_LEN];     /* 年龄组（如：18-25/26-35）     */
    char    occupation[MAX_NAME_LEN];   /* 职业组（如：学生/工程师/教师） */
    char    interest[MAX_NAME_LEN];     /* 兴趣分类（如：科幻/动作/文艺） */
    char    email[MAX_EMAIL_LEN];       /* 电子邮箱（用于联系/找回）      */
    struct  UserNode *next;             /* 链表指针，指向下一个用户节点   */
} UserNode;

/*--- 影片信息节点 ---*/
typedef struct MovieNode {
    int     id;                         /* 影片编号（系统自动生成，唯一） */
    char    title[MAX_NAME_LEN];        /* 影片名称                       */
    int     year;                       /* 上映年份（如：2014）           */
    char    director[MAX_NAME_LEN];     /* 导演                           */
    char    actor[MAX_NAME_LEN];        /* 主演                           */
    char    company[MAX_NAME_LEN];      /* 出品公司                       */
    char    rating[MAX_NAME_LEN];       /* 分级（如：PG/PG-13/R）        */
    struct  MovieNode *next;            /* 链表指针，指向下一个影片节点   */
} MovieNode;

/*--- 影评信息节点 ---*/
typedef struct ReviewNode {
    int     id;                         /* 影评编号（系统自动生成，唯一） */
    int     userId;                     /* 用户编号（外键 → UserNode.id） */
    int     movieId;                    /* 影片编号（外键 → MovieNode.id）*/
    float   score;                      /* 评分（0.0 ~ 10.0）             */
    char    link[MAX_URL_LEN];          /* 影评链接（完整URL）            */
    int     reviewCount;                /* 评价次数（该影评被浏览/点赞数）*/
    struct  ReviewNode *next;           /* 链表指针，指向下一个影评节点   */
} ReviewNode;


/* ═══════════════════════════════════════════════════════════════
 *  [3] 全局状态
 * ═══════════════════════════════════════════════════════════════
 *
 *  全局变量存放三条链表的头指针和三个 ID 自增计数器。
 *
 *  ID 分配策略：
 *  - 用户 ID 从 1000 开始递增（1001, 1002, ...）
 *  - 影片 ID 从 2000 开始递增（2001, 2002, ...）
 *  - 影评 ID 从 3000 开始递增（3001, 3002, ...）
 *  这种分段设计让 ID 天然携带实体类型信息，便于人工辨识。
 *
 *  为什么用 static？
 *  — 限制全局变量的链接作用域为本翻译单元（文件），
 *    避免与其他源文件产生命名冲突。虽然本项目是单文件，
 *  — 但这是一个良好的编码习惯。
 *
 * ================================================================
 */

static UserNode   *g_userHead   = NULL;   /* 用户链表头指针 */
static MovieNode  *g_movieHead  = NULL;   /* 影片链表头指针 */
static ReviewNode *g_reviewHead = NULL;   /* 影评链表头指针 */

static int g_userIdCounter   = 1000;   /* 用户ID自增计数器（下一个用户将获得 1001） */
static int g_movieIdCounter  = 2000;   /* 影片ID自增计数器（下一个影片将获得 2001） */
static int g_reviewIdCounter = 3000;   /* 影评ID自增计数器（下一条影评将获得 3001） */


/* ═══════════════════════════════════════════════════════════════
 *  [4] 工具函数
 * ═══════════════════════════════════════════════════════════════
 *
 *  这组函数提供通用的输入/输出辅助功能，被其他模块广泛调用。
 *  它们不涉及业务逻辑，纯粹是基础设施层。
 *
 * ================================================================
 */

/**
 * clearInputBuffer - 清除标准输入缓冲区中的残留字符
 *
 * 功能说明：
 *   在使用 scanf 读取数据后，输入缓冲区中通常会残留换行符 '\n'
 *   或其他未被消费的字符。如果不清除，后续的 fgets/readLine 会
 *   立即读到这些残留内容，导致"跳过输入"的 bug。
 *
 * 使用场景：
 *   每次 scanf 之后、fgets/readLine 之前调用。
 *
 * 算法：
 *   逐字符读取并丢弃，直到遇到换行符或文件结束符。
 */
static void clearInputBuffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

/**
 * readLine - 安全读取一行用户输入
 * @buf:  目标缓冲区指针
 * @size: 缓冲区大小（含 '\0' 空间）
 *
 * 功能说明：
 *   使用 fgets 从标准输入读取一行，然后自动去除末尾的换行符 '\n'。
 *   相比 gets()，fgets 有长度限制，不会造成缓冲区溢出。
 *
 * 安全注意：
 *   size 必须与 buf 的实际分配大小一致，否则可能导致截断或溢出。
 */
static void readLine(char *buf, int size)
{
    if (fgets(buf, size, stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';    /* 去除 fgets 带来的换行符 */
        }
    }
}

/**
 * printSeparator - 打印视觉分隔线
 *
 * 用于在控制台输出中分隔不同信息块，提升可读性。
 */
static void printSeparator(void)
{
    printf("------------------------------------------------------------\n");
}

/**
 * printBanner - 打印系统标题横幅
 *
 * 在主菜单每次循环时调用，作为视觉锚点帮助用户识别当前位置。
 */
static void printBanner(void)
{
    printf("\n");
    printSeparator();
    printf("       ★  观影网站影评信息管理系统  ★\n");
    printSeparator();
}


/* ═══════════════════════════════════════════════════════════════
 *  [5] 用户链表操作
 * ═══════════════════════════════════════════════════════════════
 *
 *  这组函数管理用户链表的生命周期：创建节点、追加到链表、
 *  按 ID 查找、以及释放整条链表。
 *
 *  内存管理策略：
 *  - 创建节点时 malloc，在程序退出或删除时 free
 *  - strncpy 之后手动补 '\0' 是防御性编程——当源字符串
 *    恰好等于 MAX_LEN-1 时，strncpy 不会自动添加终止符
 *
 * ================================================================
 */

/**
 * createUser - 创建一个新的用户节点
 * @username:   用户名
 * @level:      用户等级（如 "普通"、"会员"、"VIP"）
 * @ageGroup:   年龄组（如 "18-25"、"26-35"）
 * @occupation: 职业（如 "学生"、"工程师"）
 * @interest:   兴趣分类（如 "科幻"、"动作"）
 * @email:      电子邮箱
 *
 * 返回值：成功返回新节点指针，内存不足返回 NULL
 *
 * 说明：节点的 ID 由全局计数器自增生成，确保唯一性。
 *       所有字符串字段在 strncpy 后手动补 '\0'，
 *       防止源字符串过长时缺少终止符。
 */
static UserNode *createUser(const char *username, const char *level,
                            const char *ageGroup, const char *occupation,
                            const char *interest, const char *email)
{
    UserNode *node = (UserNode *)malloc(sizeof(UserNode));
    if (!node) {
        printf("错误：内存分配失败！\n");
        return NULL;
    }
    node->id = ++g_userIdCounter;

    /*--- 复制各字段到节点，限制长度防止溢出 ---*/
    strncpy(node->username,   username,   MAX_NAME_LEN - 1);
    strncpy(node->level,      level,      MAX_NAME_LEN - 1);
    strncpy(node->ageGroup,   ageGroup,   MAX_NAME_LEN - 1);
    strncpy(node->occupation, occupation, MAX_NAME_LEN - 1);
    strncpy(node->interest,   interest,   MAX_NAME_LEN - 1);
    strncpy(node->email,      email,      MAX_EMAIL_LEN - 1);

    /*--- 防御性补 '\0'：strncpy 在源字符串长度 >= n 时不写终止符 ---*/
    node->username[MAX_NAME_LEN - 1]   = '\0';
    node->level[MAX_NAME_LEN - 1]      = '\0';
    node->ageGroup[MAX_NAME_LEN - 1]   = '\0';
    node->occupation[MAX_NAME_LEN - 1] = '\0';
    node->interest[MAX_NAME_LEN - 1]   = '\0';
    node->email[MAX_EMAIL_LEN - 1]     = '\0';

    node->next = NULL;
    return node;
}

/**
 * addUserToList - 将用户节点追加到链表尾部
 * @node: 待追加的用户节点
 *
 * 算法：遍历链表找到最后一个节点，将其 next 指向新节点。
 *       如果链表为空，新节点直接成为头节点。
 * 时间复杂度：O(n)，n 为当前链表长度
 *
 * 说明：追加到尾部而非头部，是为了保持插入顺序与显示顺序一致
 *       （先添加的用户排在前面）。这样浏览时更直观。
 */
static void addUserToList(UserNode *node)
{
    if (!g_userHead) {
        g_userHead = node;      /* 链表为空，新节点即为头节点 */
    } else {
        UserNode *p = g_userHead;
        while (p->next) p = p->next;   /* 遍历到尾部 */
        p->next = node;                 /* 尾部指向新节点 */
    }
}

/**
 * findUserById - 根据用户编号查找用户节点
 * @id: 要查找的用户编号
 *
 * 返回值：找到返回节点指针，未找到返回 NULL
 *
 * 时间复杂度：O(n)
 * 说明：线性遍历是链表查找的基本方式。如果数据量大，
 *       可考虑引入哈希表或有序数组索引来加速查找。
 *       但课程设计场景下数据量有限，线性遍历足够。
 */
static UserNode *findUserById(int id)
{
    UserNode *p = g_userHead;
    while (p) {
        if (p->id == id) return p;
        p = p->next;
    }
    return NULL;
}

/**
 * freeAllUsers - 释放整条用户链表的内存
 *
 * 算法：遍历链表，逐个保存 next 指针后 free 当前节点。
 *       这是链表释放的标准模式——不能先 free 再访问 next。
 *
 * 调用时机：程序退出前（main 函数末尾）
 */
static void freeAllUsers(void)
{
    UserNode *p = g_userHead;
    while (p) {
        UserNode *tmp = p;
        p = p->next;
        free(tmp);
    }
    g_userHead = NULL;          /* 头指针置空，防止悬垂引用 */
}


/* ═══════════════════════════════════════════════════════════════
 *  [6] 影片链表操作
 * ═══════════════════════════════════════════════════════════════
 *
 *  影片链表的 CRUD 操作，与用户链表操作结构完全对称。
 *  这种"每类实体一组链表操作函数"的模式是 C 语言中
 *  模拟面向对象的常见做法（相当于每条链表是一个"类"）。
 *
 * ================================================================
 */

/**
 * createMovie - 创建一个新的影片节点
 * @title:    影片名称
 * @year:     上映年份
 * @director: 导演
 * @actor:    主演
 * @company:  出品公司
 * @rating:   分级（如 PG、PG-13、R）
 *
 * 返回值：成功返回新节点指针，内存不足返回 NULL
 */
static MovieNode *createMovie(const char *title, int year,
                              const char *director, const char *actor,
                              const char *company, const char *rating)
{
    MovieNode *node = (MovieNode *)malloc(sizeof(MovieNode));
    if (!node) {
        printf("错误：内存分配失败！\n");
        return NULL;
    }
    node->id = ++g_movieIdCounter;

    strncpy(node->title,    title,    MAX_NAME_LEN - 1);
    node->year = year;
    strncpy(node->director, director, MAX_NAME_LEN - 1);
    strncpy(node->actor,    actor,    MAX_NAME_LEN - 1);
    strncpy(node->company,  company,  MAX_NAME_LEN - 1);
    strncpy(node->rating,   rating,   MAX_NAME_LEN - 1);

    /*--- 防御性补 '\0' ---*/
    node->title[MAX_NAME_LEN - 1]    = '\0';
    node->director[MAX_NAME_LEN - 1] = '\0';
    node->actor[MAX_NAME_LEN - 1]    = '\0';
    node->company[MAX_NAME_LEN - 1]  = '\0';
    node->rating[MAX_NAME_LEN - 1]   = '\0';

    node->next = NULL;
    return node;
}

/**
 * addMovieToList - 将影片节点追加到链表尾部
 * @node: 待追加的影片节点
 *
 * 时间复杂度：O(n)
 */
static void addMovieToList(MovieNode *node)
{
    if (!g_movieHead) {
        g_movieHead = node;
    } else {
        MovieNode *p = g_movieHead;
        while (p->next) p = p->next;
        p->next = node;
    }
}

/**
 * findMovieById - 根据影片编号查找影片节点
 * @id: 要查找的影片编号
 *
 * 返回值：找到返回节点指针，未找到返回 NULL
 * 时间复杂度：O(n)
 */
static MovieNode *findMovieById(int id)
{
    MovieNode *p = g_movieHead;
    while (p) {
        if (p->id == id) return p;
        p = p->next;
    }
    return NULL;
}

/**
 * freeAllMovies - 释放整条影片链表的内存
 */
static void freeAllMovies(void)
{
    MovieNode *p = g_movieHead;
    while (p) {
        MovieNode *tmp = p;
        p = p->next;
        free(tmp);
    }
    g_movieHead = NULL;
}


/* ═══════════════════════════════════════════════════════════════
 *  [7] 影评链表操作
 * ═══════════════════════════════════════════════════════════════
 *
 *  影评链表与用户/影片链表类似，但影评节点不包含用户名
 *  或影片名的冗余存储，而是通过 userId/movieId 关联。
 *  展示时再通过 findUserById/findMovieById 查找关联实体。
 *
 *  这种设计遵循数据库范式中的"外键引用"思想，
 *  避免了数据冗余和更新异常。
 *
 * ================================================================
 */

/**
 * createReview - 创建一条新的影评记录
 * @userId:      发表影评的用户编号（外键）
 * @movieId:     被评论的影片编号（外键）
 * @score:       评分（0.0 ~ 10.0）
 * @link:        影评链接 URL
 * @reviewCount: 评价次数（如浏览数/点赞数）
 *
 * 返回值：成功返回新节点指针，内存不足返回 NULL
 */
static ReviewNode *createReview(int userId, int movieId, float score,
                                const char *link, int reviewCount)
{
    ReviewNode *node = (ReviewNode *)malloc(sizeof(ReviewNode));
    if (!node) {
        printf("错误：内存分配失败！\n");
        return NULL;
    }
    node->id = ++g_reviewIdCounter;
    node->userId = userId;
    node->movieId = movieId;
    node->score = score;
    strncpy(node->link, link, MAX_URL_LEN - 1);
    node->link[MAX_URL_LEN - 1] = '\0';    /* 确保链接字符串以 '\0' 结尾 */
    node->reviewCount = reviewCount;
    node->next = NULL;
    return node;
}

/**
 * addReviewToList - 将影评节点追加到链表尾部
 * @node: 待追加的影评节点
 *
 * 时间复杂度：O(n)
 */
static void addReviewToList(ReviewNode *node)
{
    if (!g_reviewHead) {
        g_reviewHead = node;
    } else {
        ReviewNode *p = g_reviewHead;
        while (p->next) p = p->next;
        p->next = node;
    }
}

/**
 * freeAllReviews - 释放整条影评链表的内存
 */
static void freeAllReviews(void)
{
    ReviewNode *p = g_reviewHead;
    while (p) {
        ReviewNode *tmp = p;
        p = p->next;
        free(tmp);
    }
    g_reviewHead = NULL;
}


/* ═══════════════════════════════════════════════════════════════
 *  [8] 数据持久化 —— 保存到文件
 * ═══════════════════════════════════════════════════════════════
 *
 *  将内存中的链表数据序列化到磁盘文件，实现数据持久化。
 *
 *  文件格式设计：
 *  - 每行一条记录
 *  - 字段之间以竖线 '|' 分隔（选择 '|' 而非 ',' 是因为
 *    用户数据中可能包含逗号，而 '|' 在正常文本中极少出现）
 *  - 末尾以 '\n' 换行
 *
 *  示例（users.dat）：
 *    1001|张三|VIP|18-25|学生|科幻|zhangsan@mail.com
 *
 *  保存时机：
 *  - 每次添加/修改/删除操作后自动保存（保证数据不丢失）
 *  - 用户在主菜单手动选择"保存"
 *  - 程序退出时自动保存
 *
 * ================================================================
 */

/**
 * saveUsersToFile - 将用户链表写入 users.dat
 *
 * 文件格式：id|username|level|ageGroup|occupation|interest|email
 * 每行一个用户，字段以 '|' 分隔
 */
static void saveUsersToFile(void)
{
    FILE *fp = fopen(USER_FILE, "w");
    if (!fp) {
        printf("警告：无法打开用户数据文件进行写入！\n");
        return;
    }
    UserNode *p = g_userHead;
    while (p) {
        fprintf(fp, "%d|%s|%s|%s|%s|%s|%s\n",
                p->id, p->username, p->level, p->ageGroup,
                p->occupation, p->interest, p->email);
        p = p->next;
    }
    fclose(fp);
}

/**
 * saveMoviesToFile - 将影片链表写入 movies.dat
 *
 * 文件格式：id|title|year|director|actor|company|rating
 */
static void saveMoviesToFile(void)
{
    FILE *fp = fopen(MOVIE_FILE, "w");
    if (!fp) {
        printf("警告：无法打开影片数据文件进行写入！\n");
        return;
    }
    MovieNode *p = g_movieHead;
    while (p) {
        fprintf(fp, "%d|%s|%d|%s|%s|%s|%s\n",
                p->id, p->title, p->year, p->director,
                p->actor, p->company, p->rating);
        p = p->next;
    }
    fclose(fp);
}

/**
 * saveReviewsToFile - 将影评链表写入 reviews.dat
 *
 * 文件格式：id|userId|movieId|score|link|reviewCount
 * 注意：score 使用 %.1f 格式，保留一位小数
 */
static void saveReviewsToFile(void)
{
    FILE *fp = fopen(REVIEW_FILE, "w");
    if (!fp) {
        printf("警告：无法打开影评数据文件进行写入！\n");
        return;
    }
    ReviewNode *p = g_reviewHead;
    while (p) {
        fprintf(fp, "%d|%d|%d|%.1f|%s|%d\n",
                p->id, p->userId, p->movieId, p->score,
                p->link, p->reviewCount);
        p = p->next;
    }
    fclose(fp);
}

/**
 * saveAllData - 一键保存所有数据到文件
 *
 * 依次调用三个保存函数，确保三类数据全部持久化。
 * 调用时机：增删改操作后、主菜单手动保存、程序退出。
 */
static void saveAllData(void)
{
    saveUsersToFile();
    saveMoviesToFile();
    saveReviewsToFile();
    printf("数据已保存到文件。\n");
}


/* ═══════════════════════════════════════════════════════════════
 *  [9] 数据持久化 —— 从文件加载
 * ═══════════════════════════════════════════════════════════════
 *
 *  从磁盘文件反序列化数据到内存链表，是保存操作的逆过程。
 *
 *  解析策略：
 *  - 使用 fgets 逐行读取（避免 scanf 的跨行读取问题）
 *  - 使用 sscanf 配合 "%d|%63[^|]|..." 格式串解析字段
 *    - %63[^|] 表示"读取最多63个非'|'字符"，对应 MAX_NAME_LEN-1
 *    - 这种写法比 strtok 更安全，不会修改原始字符串
 *
 *  ID 计数器同步：
 *  - 加载数据后，需要检查每个节点的 ID 是否大于当前计数器
 *  - 如果是，更新计数器，确保后续新建节点的 ID 不会与已有数据冲突
 *  - 这是保证 ID 唯一性的关键步骤
 *
 *  容错处理：
 *  - 文件不存在时静默跳过（首次运行时正常情况）
 *  - sscanf 返回值不匹配预期字段数时，丢弃该行并释放内存
 *
 * ================================================================
 */

/**
 * loadUsersFromFile - 从 users.dat 加载用户数据到链表
 *
 * 解析格式：id|username|level|ageGroup|occupation|interest|email
 * 字段数验证：sscanf 必须成功解析 7 个字段才认为有效
 */
static void loadUsersFromFile(void)
{
    FILE *fp = fopen(USER_FILE, "r");
    if (!fp) return;    /* 文件不存在则静默跳过（首次运行正常情况） */

    char line[MAX_LINE_LEN];
    while (fgets(line, sizeof(line), fp)) {
        /* 去除行末换行符 */
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';

        UserNode *node = (UserNode *)malloc(sizeof(UserNode));
        if (!node) continue;

        /*
         * sscanf 格式说明：
         * %d         → 整数（id）
         * %63[^|]    → 最多63个非'|'字符（username，对应 MAX_NAME_LEN-1）
         * %127[^\n]  → 最多127个非换行符（email，对应 MAX_EMAIL_LEN-1）
         *
         * 返回值 == 7 表示所有字段都成功解析
         */
        if (sscanf(line, "%d|%63[^|]|%63[^|]|%63[^|]|%63[^|]|%63[^|]|%127[^\n]",
                   &node->id, node->username, node->level,
                   node->ageGroup, node->occupation,
                   node->interest, node->email) == 7) {
            node->next = NULL;
            addUserToList(node);
            /* 同步 ID 计数器：确保新节点 ID 不会与已有数据冲突 */
            if (node->id > g_userIdCounter) {
                g_userIdCounter = node->id;
            }
        } else {
            free(node);     /* 解析失败，释放内存，跳过此行 */
        }
    }
    fclose(fp);
}

/**
 * loadMoviesFromFile - 从 movies.dat 加载影片数据到链表
 *
 * 解析格式：id|title|year|director|actor|company|rating
 * 注意：year 是 int 类型，使用 %d 解析
 */
static void loadMoviesFromFile(void)
{
    FILE *fp = fopen(MOVIE_FILE, "r");
    if (!fp) return;

    char line[MAX_LINE_LEN];
    while (fgets(line, sizeof(line), fp)) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';

        MovieNode *node = (MovieNode *)malloc(sizeof(MovieNode));
        if (!node) continue;

        if (sscanf(line, "%d|%63[^|]|%d|%63[^|]|%63[^|]|%63[^|]|%63[^\n]",
                   &node->id, node->title, &node->year,
                   node->director, node->actor,
                   node->company, node->rating) == 7) {
            node->next = NULL;
            addMovieToList(node);
            if (node->id > g_movieIdCounter) {
                g_movieIdCounter = node->id;
            }
        } else {
            free(node);
        }
    }
    fclose(fp);
}

/**
 * loadReviewsFromFile - 从 reviews.dat 加载影评数据到链表
 *
 * 解析格式：id|userId|movieId|score|link|reviewCount
 * 注意：score 是 float 类型，使用 %f 解析
 */
static void loadReviewsFromFile(void)
{
    FILE *fp = fopen(REVIEW_FILE, "r");
    if (!fp) return;

    char line[MAX_LINE_LEN];
    while (fgets(line, sizeof(line), fp)) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';

        ReviewNode *node = (ReviewNode *)malloc(sizeof(ReviewNode));
        if (!node) continue;

        if (sscanf(line, "%d|%d|%d|%f|%255[^|]|%d",
                   &node->id, &node->userId, &node->movieId,
                   &node->score, node->link, &node->reviewCount) == 6) {
            node->next = NULL;
            addReviewToList(node);
            if (node->id > g_reviewIdCounter) {
                g_reviewIdCounter = node->id;
            }
        } else {
            free(node);
        }
    }
    fclose(fp);
}

/**
 * loadAllData - 从文件加载所有数据
 *
 * 依次加载用户、影片、影评三类数据。
 * 调用时机：程序启动时选择"从文件加载"模式。
 */
static void loadAllData(void)
{
    loadUsersFromFile();
    loadMoviesFromFile();
    loadReviewsFromFile();
}


/* ═══════════════════════════════════════════════════════════════
 *  [10] 测试数据加载
 * ═══════════════════════════════════════════════════════════════
 *
 *  内置一组预设的测试数据，用于课程设计演示和功能快速验证。
 *  用户在启动时选择"演示模式"即可加载这批数据，无需手动录入。
 *
 *  测试数据设计原则：
 *  - 覆盖不同用户等级、年龄组、职业、兴趣
 *  - 影片涵盖经典国产片、好莱坞大片、日本动画等不同类型
 *  - 影评关联到不同的用户和影片，便于测试关联查询
 *  - ID 范围与计数器初始值匹配（用户1001-1008, 影片2001-2008, 影评3001-3010）
 *
 * ================================================================
 */

/**
 * loadTestData - 加载内置测试数据
 *
 * 一次性向三条链表中添加预设数据：
 * - 8 个用户（覆盖不同等级、年龄组、职业）
 * - 8 部影片（覆盖不同年代、类型、产地）
 * - 10 条影评（关联不同用户和影片）
 */
static void loadTestData(void)
{
    /*--- 测试用户数据：8 个用户，涵盖不同角色画像 ---*/
    addUserToList(createUser("张三",    "VIP",    "18-25", "学生",   "科幻",   "zhangsan@mail.com"));
    addUserToList(createUser("李四",    "普通",    "26-35", "工程师", "动作",   "lisi@mail.com"));
    addUserToList(createUser("王五",    "会员",    "36-45", "教师",   "文艺",   "wangwu@mail.com"));
    addUserToList(createUser("赵六",    "VIP",    "18-25", "学生",   "悬疑",   "zhaoliu@mail.com"));
    addUserToList(createUser("孙七",    "普通",    "26-35", "医生",   "喜剧",   "sunqi@mail.com"));
    addUserToList(createUser("周八",    "会员",    "46-55", "律师",   "纪录片", "zhouba@mail.com"));
    addUserToList(createUser("吴九",    "VIP",    "18-25", "设计师", "动画",   "wujiu@mail.com"));
    addUserToList(createUser("郑十",    "普通",    "26-35", "会计",   "恐怖",   "zhengshi@mail.com"));

    /*--- 测试影片数据：8 部经典影片 ---*/
    addMovieToList(createMovie("星际穿越",     2014, "克里斯托弗·诺兰", "马修·麦康纳",     "派拉蒙影业",   "PG-13"));
    addMovieToList(createMovie("盗梦空间",     2010, "克里斯托弗·诺兰", "莱昂纳多·迪卡普里奥", "华纳兄弟",   "PG-13"));
    addMovieToList(createMovie("霸王别姬",     1993, "陈凯歌",          "张国荣",          "汤臣电影",     "R"));
    addMovieToList(createMovie("千与千寻",     2001, "宫崎骏",          "柊瑠美",          "吉卜力工作室", "PG"));
    addMovieToList(createMovie("肖申克的救赎", 1994, "弗兰克·德拉邦特", "蒂姆·罗宾斯",     "哥伦比亚影业", "R"));
    addMovieToList(createMovie("阿甘正传",     1994, "罗伯特·泽米吉斯", "汤姆·汉克斯",     "派拉蒙影业",   "PG-13"));
    addMovieToList(createMovie("泰坦尼克号",   1997, "詹姆斯·卡梅隆",   "莱昂纳多·迪卡普里奥", "二十世纪福克斯", "PG-13"));
    addMovieToList(createMovie("流浪地球",     2019, "郭帆",            "吴京",            "中国电影股份", "PG-13"));

    /*--- 测试影评数据：10 条影评，关联不同用户和影片 ---*/
    addReviewToList(createReview(1001, 2001, 9.5, "https://review.example.com/001", 128));
    addReviewToList(createReview(1002, 2002, 9.0, "https://review.example.com/002", 96));
    addReviewToList(createReview(1003, 2003, 9.8, "https://review.example.com/003", 256));
    addReviewToList(createReview(1004, 2004, 8.5, "https://review.example.com/004", 64));
    addReviewToList(createReview(1005, 2005, 9.7, "https://review.example.com/005", 320));
    addReviewToList(createReview(1001, 2006, 8.8, "https://review.example.com/006", 72));
    addReviewToList(createReview(1006, 2007, 8.2, "https://review.example.com/007", 88));
    addReviewToList(createReview(1007, 2008, 7.5, "https://review.example.com/008", 45));
    addReviewToList(createReview(1003, 2001, 9.2, "https://review.example.com/009", 110));
    addReviewToList(createReview(1008, 2005, 9.6, "https://review.example.com/010", 200));

    printf("已加载 %d 个用户、%d 部影片、%d 条影评的测试数据。\n",
           8, 8, 10);
}


/* ═══════════════════════════════════════════════════════════════
 *  [11] 用户管理功能
 * ═══════════════════════════════════════════════════════════════
 *
 *  用户管理模块提供完整的 CRUD 操作：
 *  - C (Create)：添加新用户
 *  - R (Read)  ：浏览所有用户 / 按编号或用户名查询
 *  - U (Update)：修改用户信息（支持保留原值）
 *  - D (Delete)：删除用户（带确认提示）
 *
 *  交互设计要点：
 *  - 修改操作支持"直接回车保留原值"，减少重复输入
 *  - 删除操作必须二次确认，防止误操作
 *  - 查询支持精确匹配（编号）和模糊匹配（用户名子串）
 *
 * ================================================================
 */

/**
 * displayUser - 格式化显示单个用户信息
 * @u: 用户节点指针
 *
 * 以表格行的形式输出，需要配合 displayUserHeader 使用。
 * 字段宽度与表头对齐，保证表格整齐。
 */
static void displayUser(const UserNode *u)
{
    printf("| %-6d | %-10s | %-6s | %-8s | %-8s | %-8s | %-24s |\n",
           u->id, u->username, u->level, u->ageGroup,
           u->occupation, u->interest, u->email);
}

/**
 * displayUserHeader - 打印用户信息表格的表头
 *
 * 表头与 displayUser 的输出格式必须严格对齐，
 * 否则表格会出现错位。
 */
static void displayUserHeader(void)
{
    printSeparator();
    printf("| %-6s | %-10s | %-6s | %-8s | %-8s | %-8s | %-24s |\n",
           "编号", "用户名", "等级", "年龄组", "职业", "兴趣", "邮箱");
    printSeparator();
}

/**
 * browseUsers - 浏览所有用户信息
 *
 * 遍历用户链表，以表格形式展示全部用户。
 * 如果链表为空，提示"暂无用户数据"。
 */
static void browseUsers(void)
{
    if (!g_userHead) {
        printf("暂无用户数据。\n");
        return;
    }
    displayUserHeader();
    int count = 0;
    UserNode *p = g_userHead;
    while (p) {
        displayUser(p);
        p = p->next;
        count++;
    }
    printSeparator();
    printf("共 %d 位用户。\n", count);
}

/**
 * addUser - 交互式添加新用户
 *
 * 流程：
 *   1. 依次提示输入用户名、等级、年龄组、职业、兴趣、邮箱
 *   2. 验证用户名非空
 *   3. 创建节点并追加到链表
 *   4. 自动保存到文件
 *
 * 输入方式：使用 readLine 读取，支持空格和中文
 */
static void addUser(void)
{
    char username[MAX_NAME_LEN], level[MAX_NAME_LEN];
    char ageGroup[MAX_NAME_LEN], occupation[MAX_NAME_LEN];
    char interest[MAX_NAME_LEN], email[MAX_EMAIL_LEN];

    printf("\n--- 添加新用户 ---\n");
    printf("请输入用户名：");     readLine(username,   MAX_NAME_LEN);
    printf("请输入用户等级：");   readLine(level,      MAX_NAME_LEN);
    printf("请输入年龄组：");     readLine(ageGroup,   MAX_NAME_LEN);
    printf("请输入职业组：");     readLine(occupation, MAX_NAME_LEN);
    printf("请输入兴趣分类：");   readLine(interest,   MAX_NAME_LEN);
    printf("请输入电子邮箱：");   readLine(email,      MAX_EMAIL_LEN);

    /*--- 输入校验：用户名是必填字段 ---*/
    if (strlen(username) == 0) {
        printf("错误：用户名不能为空！\n");
        return;
    }

    UserNode *node = createUser(username, level, ageGroup,
                                occupation, interest, email);
    if (node) {
        addUserToList(node);
        printf("用户添加成功！编号：%d\n", node->id);
        saveAllData();      /* 立即持久化，防止数据丢失 */
    }
}

/**
 * modifyUser - 交互式修改用户信息
 *
 * 流程：
 *   1. 输入用户编号，查找对应节点
 *   2. 显示当前信息
 *   3. 逐字段提示修改（直接回车保留原值）
 *   4. 自动保存到文件
 *
 * 设计说明：
 *   "回车保留原值"是常见的表单编辑模式，
 *   用户只需修改需要变更的字段，操作效率高。
 */
static void modifyUser(void)
{
    int id;
    printf("\n--- 修改用户信息 ---\n");
    printf("请输入要修改的用户编号：");
    if (scanf("%d", &id) != 1) {
        clearInputBuffer();
        printf("输入无效！\n");
        return;
    }
    clearInputBuffer();

    UserNode *node = findUserById(id);
    if (!node) {
        printf("未找到编号为 %d 的用户。\n", id);
        return;
    }

    /*--- 显示当前信息供用户参考 ---*/
    printf("当前用户信息：\n");
    displayUserHeader();
    displayUser(node);
    printSeparator();

    char buf[MAX_NAME_LEN];
    char emailBuf[MAX_EMAIL_LEN];  /* 邮箱字段需要更大的缓冲区（128字节） */
    printf("（直接回车保留原值）\n");

    /*--- 逐字段修改，每个字段独立处理 ---*/
    printf("用户名 [%s]：", node->username);
    readLine(buf, MAX_NAME_LEN);
    if (strlen(buf) > 0) {
        strncpy(node->username, buf, MAX_NAME_LEN - 1);
        node->username[MAX_NAME_LEN - 1] = '\0';
    }

    printf("用户等级 [%s]：", node->level);
    readLine(buf, MAX_NAME_LEN);
    if (strlen(buf) > 0) {
        strncpy(node->level, buf, MAX_NAME_LEN - 1);
        node->level[MAX_NAME_LEN - 1] = '\0';
    }

    printf("年龄组 [%s]：", node->ageGroup);
    readLine(buf, MAX_NAME_LEN);
    if (strlen(buf) > 0) {
        strncpy(node->ageGroup, buf, MAX_NAME_LEN - 1);
        node->ageGroup[MAX_NAME_LEN - 1] = '\0';
    }

    printf("职业组 [%s]：", node->occupation);
    readLine(buf, MAX_NAME_LEN);
    if (strlen(buf) > 0) {
        strncpy(node->occupation, buf, MAX_NAME_LEN - 1);
        node->occupation[MAX_NAME_LEN - 1] = '\0';
    }

    printf("兴趣分类 [%s]：", node->interest);
    readLine(buf, MAX_NAME_LEN);
    if (strlen(buf) > 0) {
        strncpy(node->interest, buf, MAX_NAME_LEN - 1);
        node->interest[MAX_NAME_LEN - 1] = '\0';
    }

    printf("电子邮箱 [%s]：", node->email);
    readLine(emailBuf, MAX_EMAIL_LEN);
    if (strlen(emailBuf) > 0) {
        strncpy(node->email, emailBuf, MAX_EMAIL_LEN - 1);
        node->email[MAX_EMAIL_LEN - 1] = '\0';
    }

    printf("用户信息修改成功！\n");
    saveAllData();
}

/**
 * deleteUser - 交互式删除用户
 *
 * 流程：
 *   1. 输入用户编号
 *   2. 查找节点并显示信息
 *   3. 二次确认（y/n）
 *   4. 确认后从链表中摘除并释放内存
 *   5. 自动保存到文件
 *
 * 链表删除算法：
 *   - 特殊处理头节点（头节点无前驱，需要单独处理）
 *   - 非头节点通过 prev->next 模式删除
 *   - 删除前必须确认，避免误操作导致数据丢失
 */
static void deleteUser(void)
{
    int id;
    printf("\n--- 删除用户 ---\n");
    printf("请输入要删除的用户编号：");
    if (scanf("%d", &id) != 1) {
        clearInputBuffer();
        printf("输入无效！\n");
        return;
    }
    clearInputBuffer();

    /*--- 情况一：要删除的是头节点 ---*/
    if (g_userHead && g_userHead->id == id) {
        UserNode *tmp = g_userHead;
        printf("确认删除用户 %s（编号 %d）？(y/n)：", tmp->username, tmp->id);
        char confirm[8];
        readLine(confirm, 8);
        if (confirm[0] == 'y' || confirm[0] == 'Y') {
            g_userHead = tmp->next;     /* 头指针后移 */
            free(tmp);
            printf("用户已删除。\n");
            saveAllData();
        } else {
            printf("已取消删除。\n");
        }
        return;
    }

    /*--- 情况二：要删除的不是头节点，使用 prev->next 模式 ---*/
    UserNode *prev = g_userHead;
    while (prev && prev->next) {
        if (prev->next->id == id) {
            UserNode *tmp = prev->next;
            printf("确认删除用户 %s（编号 %d）？(y/n)：", tmp->username, tmp->id);
            char confirm[8];
            readLine(confirm, 8);
            if (confirm[0] == 'y' || confirm[0] == 'Y') {
                prev->next = tmp->next; /* 跳过待删除节点 */
                free(tmp);
                printf("用户已删除。\n");
                saveAllData();
            } else {
                printf("已取消删除。\n");
            }
            return;
        }
        prev = prev->next;
    }
    printf("未找到编号为 %d 的用户。\n", id);
}

/**
 * queryUser - 交互式查询用户
 *
 * 支持两种查询模式：
 *   1. 按编号精确查询 —— O(n) 遍历，找到即返回
 *   2. 按用户名模糊查询 —— 使用 strstr 进行子串匹配，
 *      可能返回多条结果
 *
 * 模糊查询说明：
 *   strstr(p->username, keyword) 检查 keyword 是否为
 *   username 的子串。例如 keyword="张" 可匹配"张三"。
 */
static void queryUser(void)
{
    int choice;
    printf("\n--- 查询用户 ---\n");
    printf("1. 按编号查询\n");
    printf("2. 按用户名查询\n");
    printf("请选择：");
    if (scanf("%d", &choice) != 1) {
        clearInputBuffer();
        printf("输入无效！\n");
        return;
    }
    clearInputBuffer();

    if (choice == 1) {
        /*--- 按编号精确查询 ---*/
        int id;
        printf("请输入用户编号：");
        if (scanf("%d", &id) != 1) {
            clearInputBuffer();
            printf("输入无效！\n");
            return;
        }
        clearInputBuffer();

        UserNode *node = findUserById(id);
        if (node) {
            displayUserHeader();
            displayUser(node);
            printSeparator();
        } else {
            printf("未找到编号为 %d 的用户。\n", id);
        }
    } else if (choice == 2) {
        /*--- 按用户名模糊查询（子串匹配） ---*/
        char keyword[MAX_NAME_LEN];
        printf("请输入用户名关键词：");
        readLine(keyword, MAX_NAME_LEN);

        displayUserHeader();
        int found = 0;
        UserNode *p = g_userHead;
        while (p) {
            if (strstr(p->username, keyword)) {
                displayUser(p);
                found++;
            }
            p = p->next;
        }
        printSeparator();
        if (found == 0) {
            printf("未找到包含 \"%s\" 的用户。\n", keyword);
        } else {
            printf("共找到 %d 位用户。\n", found);
        }
    } else {
        printf("无效选择！\n");
    }
}


/* ═══════════════════════════════════════════════════════════════
 *  [12] 影片管理功能
 * ═══════════════════════════════════════════════════════════════
 *
 *  影片管理模块与用户管理模块结构对称，同样提供完整的 CRUD 操作。
 *  字段差异在于：影片有上映年份(int)、分级等特有属性。
 *
 * ================================================================
 */

/**
 * displayMovie - 格式化显示单部影片信息
 * @m: 影片节点指针
 */
static void displayMovie(const MovieNode *m)
{
    printf("| %-6d | %-14s | %-6d | %-14s | %-16s | %-12s | %-6s |\n",
           m->id, m->title, m->year, m->director,
           m->actor, m->company, m->rating);
}

/**
 * displayMovieHeader - 打印影片信息表格的表头
 */
static void displayMovieHeader(void)
{
    printSeparator();
    printf("| %-6s | %-14s | %-6s | %-14s | %-16s | %-12s | %-6s |\n",
           "编号", "影片名称", "年份", "导演", "主演", "出品公司", "分级");
    printSeparator();
}

/**
 * browseMovies - 浏览所有影片信息
 */
static void browseMovies(void)
{
    if (!g_movieHead) {
        printf("暂无影片数据。\n");
        return;
    }
    displayMovieHeader();
    int count = 0;
    MovieNode *p = g_movieHead;
    while (p) {
        displayMovie(p);
        p = p->next;
        count++;
    }
    printSeparator();
    printf("共 %d 部影片。\n", count);
}

/**
 * addMovie - 交互式添加新影片
 *
 * 流程与 addUser 类似，额外处理上映年份的整数输入。
 * 年份输入使用 scanf，之后立即 clearInputBuffer 防止残留。
 */
static void addMovie(void)
{
    char title[MAX_NAME_LEN], director[MAX_NAME_LEN];
    char actor[MAX_NAME_LEN], company[MAX_NAME_LEN], rating[MAX_NAME_LEN];
    int year;

    printf("\n--- 添加新影片 ---\n");
    printf("请输入影片名称：");   readLine(title,    MAX_NAME_LEN);
    printf("请输入上映年份：");
    if (scanf("%d", &year) != 1) {
        clearInputBuffer();
        printf("输入无效！\n");
        return;
    }
    clearInputBuffer();
    printf("请输入导演：");       readLine(director, MAX_NAME_LEN);
    printf("请输入主演：");       readLine(actor,    MAX_NAME_LEN);
    printf("请输入出品公司：");   readLine(company,  MAX_NAME_LEN);
    printf("请输入分级：");       readLine(rating,   MAX_NAME_LEN);

    if (strlen(title) == 0) {
        printf("错误：影片名称不能为空！\n");
        return;
    }

    MovieNode *node = createMovie(title, year, director, actor, company, rating);
    if (node) {
        addMovieToList(node);
        printf("影片添加成功！编号：%d\n", node->id);
        saveAllData();
    }
}

/**
 * modifyMovie - 交互式修改影片信息
 *
 * 与 modifyUser 类似，支持"回车保留原值"模式。
 * 年份字段特殊处理：使用 atoi 转换后校验范围（1800-2100）。
 */
static void modifyMovie(void)
{
    int id;
    printf("\n--- 修改影片信息 ---\n");
    printf("请输入要修改的影片编号：");
    if (scanf("%d", &id) != 1) {
        clearInputBuffer();
        printf("输入无效！\n");
        return;
    }
    clearInputBuffer();

    MovieNode *node = findMovieById(id);
    if (!node) {
        printf("未找到编号为 %d 的影片。\n", id);
        return;
    }

    printf("当前影片信息：\n");
    displayMovieHeader();
    displayMovie(node);
    printSeparator();

    char buf[MAX_NAME_LEN];
    printf("（直接回车保留原值）\n");

    printf("影片名称 [%s]：", node->title);
    readLine(buf, MAX_NAME_LEN);
    if (strlen(buf) > 0) {
        strncpy(node->title, buf, MAX_NAME_LEN - 1);
        node->title[MAX_NAME_LEN - 1] = '\0';
    }

    printf("上映年份 [%d]：", node->year);
    readLine(buf, MAX_NAME_LEN);
    if (strlen(buf) > 0) {
        int y = atoi(buf);
        if (y > 1800 && y < 2100) node->year = y;  /* 简单的年份范围校验 */
    }

    printf("导演 [%s]：", node->director);
    readLine(buf, MAX_NAME_LEN);
    if (strlen(buf) > 0) {
        strncpy(node->director, buf, MAX_NAME_LEN - 1);
        node->director[MAX_NAME_LEN - 1] = '\0';
    }

    printf("主演 [%s]：", node->actor);
    readLine(buf, MAX_NAME_LEN);
    if (strlen(buf) > 0) {
        strncpy(node->actor, buf, MAX_NAME_LEN - 1);
        node->actor[MAX_NAME_LEN - 1] = '\0';
    }

    printf("出品公司 [%s]：", node->company);
    readLine(buf, MAX_NAME_LEN);
    if (strlen(buf) > 0) {
        strncpy(node->company, buf, MAX_NAME_LEN - 1);
        node->company[MAX_NAME_LEN - 1] = '\0';
    }

    printf("分级 [%s]：", node->rating);
    readLine(buf, MAX_NAME_LEN);
    if (strlen(buf) > 0) {
        strncpy(node->rating, buf, MAX_NAME_LEN - 1);
        node->rating[MAX_NAME_LEN - 1] = '\0';
    }

    printf("影片信息修改成功！\n");
    saveAllData();
}

/**
 * deleteMovie - 交互式删除影片
 *
 * 删除算法与 deleteUser 相同：
 *   - 头节点特殊处理
 *   - 非头节点使用 prev->next 模式
 *   - 二次确认后才执行删除
 */
static void deleteMovie(void)
{
    int id;
    printf("\n--- 删除影片 ---\n");
    printf("请输入要删除的影片编号：");
    if (scanf("%d", &id) != 1) {
        clearInputBuffer();
        printf("输入无效！\n");
        return;
    }
    clearInputBuffer();

    /*--- 情况一：删除头节点 ---*/
    if (g_movieHead && g_movieHead->id == id) {
        MovieNode *tmp = g_movieHead;
        printf("确认删除影片 %s（编号 %d）？(y/n)：", tmp->title, tmp->id);
        char confirm[8];
        readLine(confirm, 8);
        if (confirm[0] == 'y' || confirm[0] == 'Y') {
            g_movieHead = tmp->next;
            free(tmp);
            printf("影片已删除。\n");
            saveAllData();
        } else {
            printf("已取消删除。\n");
        }
        return;
    }

    /*--- 情况二：删除非头节点 ---*/
    MovieNode *prev = g_movieHead;
    while (prev && prev->next) {
        if (prev->next->id == id) {
            MovieNode *tmp = prev->next;
            printf("确认删除影片 %s（编号 %d）？(y/n)：", tmp->title, tmp->id);
            char confirm[8];
            readLine(confirm, 8);
            if (confirm[0] == 'y' || confirm[0] == 'Y') {
                prev->next = tmp->next;
                free(tmp);
                printf("影片已删除。\n");
                saveAllData();
            } else {
                printf("已取消删除。\n");
            }
            return;
        }
        prev = prev->next;
    }
    printf("未找到编号为 %d 的影片。\n", id);
}

/**
 * queryMovie - 交互式查询影片
 *
 * 支持两种查询模式：
 *   1. 按编号精确查询
 *   2. 按影片名模糊查询（子串匹配）
 */
static void queryMovie(void)
{
    int choice;
    printf("\n--- 查询影片 ---\n");
    printf("1. 按编号查询\n");
    printf("2. 按影片名查询\n");
    printf("请选择：");
    if (scanf("%d", &choice) != 1) {
        clearInputBuffer();
        printf("输入无效！\n");
        return;
    }
    clearInputBuffer();

    if (choice == 1) {
        /*--- 按编号精确查询 ---*/
        int id;
        printf("请输入影片编号：");
        if (scanf("%d", &id) != 1) {
            clearInputBuffer();
            printf("输入无效！\n");
            return;
        }
        clearInputBuffer();

        MovieNode *node = findMovieById(id);
        if (node) {
            displayMovieHeader();
            displayMovie(node);
            printSeparator();
        } else {
            printf("未找到编号为 %d 的影片。\n", id);
        }
    } else if (choice == 2) {
        /*--- 按影片名模糊查询 ---*/
        char keyword[MAX_NAME_LEN];
        printf("请输入影片名关键词：");
        readLine(keyword, MAX_NAME_LEN);

        displayMovieHeader();
        int found = 0;
        MovieNode *p = g_movieHead;
        while (p) {
            if (strstr(p->title, keyword)) {
                displayMovie(p);
                found++;
            }
            p = p->next;
        }
        printSeparator();
        if (found == 0) {
            printf("未找到包含 \"%s\" 的影片。\n", keyword);
        } else {
            printf("共找到 %d 部影片。\n", found);
        }
    } else {
        printf("无效选择！\n");
    }
}


/* ═══════════════════════════════════════════════════════════════
 *  [13] 影评管理功能
 * ═══════════════════════════════════════════════════════════════
 *
 *  影评管理模块只提供浏览和查询功能（不提供添加/修改/删除）。
 *  这是因为在实际业务中，影评的创建通常由用户在前端完成，
 *  后台管理系统主要负责审核和查看。
 *
 *  影评查询的特殊之处在于"关联展示"：
 *  - 影评本身只存储 userId 和 movieId
 *  - 展示时需要反查用户链表和影片链表，获取用户名和影片名
 *  - 这体现了关系型数据的"外键关联"思想
 *
 *  支持三种查询维度：
 *  - 按用户编号（查看某用户的所有影评）
 *  - 按影片编号（查看某影片的所有影评）
 *  - 按评分范围（查看特定评分区间的影评）
 *
 * ================================================================
 */

/**
 * displayReview - 格式化显示单条影评信息
 * @r: 影评节点指针
 *
 * 关联查询说明：
 *   影评本身只存储 userId 和 movieId（外键），
 *   显示时需要反查对应的 UserNode 和 MovieNode，
 *   获取用户名和影片名进行展示。
 *   如果关联实体已被删除，显示"未知"。
 */
static void displayReview(const ReviewNode *r)
{
    /* 反查关联的用户信息 */
    const UserNode *user = findUserById(r->userId);
    const char *userName = user ? user->username : "未知";

    /* 反查关联的影片信息 */
    const MovieNode *movie = findMovieById(r->movieId);
    const char *movieName = movie ? movie->title : "未知";

    printf("| %-6d | %-10s | %-14s | %-5.1f | %-36s | %-6d |\n",
           r->id, userName, movieName, r->score,
           r->link, r->reviewCount);
}

/**
 * displayReviewHeader - 打印影评信息表格的表头
 */
static void displayReviewHeader(void)
{
    printSeparator();
    printf("| %-6s | %-10s | %-14s | %-5s | %-36s | %-6s |\n",
           "编号", "用户名", "影片名", "评分", "影评链接", "评价次数");
    printSeparator();
}

/**
 * browseReviews - 浏览所有影评信息
 */
static void browseReviews(void)
{
    if (!g_reviewHead) {
        printf("暂无影评数据。\n");
        return;
    }
    displayReviewHeader();
    int count = 0;
    ReviewNode *p = g_reviewHead;
    while (p) {
        displayReview(p);
        p = p->next;
        count++;
    }
    printSeparator();
    printf("共 %d 条影评。\n", count);
}

/**
 * queryReview - 交互式查询影评
 *
 * 支持三种查询维度：
 *   1. 按用户编号 —— 查看某用户发表的所有影评
 *   2. 按影片编号 —— 查看某影片收到的所有影评
 *   3. 按评分范围 —— 查看评分在 [minScore, maxScore] 区间内的影评
 *
 * 三种模式都是线性遍历链表，时间复杂度 O(n)。
 */
static void queryReview(void)
{
    int choice;
    printf("\n--- 查询影评 ---\n");
    printf("1. 按用户编号查询\n");
    printf("2. 按影片编号查询\n");
    printf("3. 按评分范围查询\n");
    printf("请选择：");
    if (scanf("%d", &choice) != 1) {
        clearInputBuffer();
        printf("输入无效！\n");
        return;
    }
    clearInputBuffer();

    displayReviewHeader();
    int found = 0;
    ReviewNode *p = g_reviewHead;

    if (choice == 1) {
        /*--- 按用户编号查询：筛选 userId 匹配的影评 ---*/
        int userId;
        printf("请输入用户编号：");
        if (scanf("%d", &userId) != 1) {
            clearInputBuffer();
            printf("输入无效！\n");
            return;
        }
        clearInputBuffer();

        while (p) {
            if (p->userId == userId) {
                displayReview(p);
                found++;
            }
            p = p->next;
        }
    } else if (choice == 2) {
        /*--- 按影片编号查询：筛选 movieId 匹配的影评 ---*/
        int movieId;
        printf("请输入影片编号：");
        if (scanf("%d", &movieId) != 1) {
            clearInputBuffer();
            printf("输入无效！\n");
            return;
        }
        clearInputBuffer();

        while (p) {
            if (p->movieId == movieId) {
                displayReview(p);
                found++;
            }
            p = p->next;
        }
    } else if (choice == 3) {
        /*--- 按评分范围查询：筛选 score 在 [min, max] 区间内的影评 ---*/
        float minScore, maxScore;
        printf("请输入最低评分：");
        if (scanf("%f", &minScore) != 1) {
            clearInputBuffer();
            printf("输入无效！\n");
            return;
        }
        printf("请输入最高评分：");
        if (scanf("%f", &maxScore) != 1) {
            clearInputBuffer();
            printf("输入无效！\n");
            return;
        }
        clearInputBuffer();

        while (p) {
            if (p->score >= minScore && p->score <= maxScore) {
                displayReview(p);
                found++;
            }
            p = p->next;
        }
    } else {
        printf("无效选择！\n");
        return;
    }

    printSeparator();
    if (found == 0) {
        printf("未找到符合条件的影评。\n");
    } else {
        printf("共找到 %d 条影评。\n", found);
    }
}


/* ═══════════════════════════════════════════════════════════════
 *  [14] 菜单系统
 * ═══════════════════════════════════════════════════════════════
 *
 *  菜单系统采用三级结构：
 *
 *  主菜单 (mainMenu)
 *    ├── 1. 用户信息管理 → userMenu
 *    │     ├── 1. 浏览所有用户
 *    │     ├── 2. 添加用户
 *    │     ├── 3. 修改用户信息
 *    │     ├── 4. 删除用户
 *    │     ├── 5. 查询用户
 *    │     └── 0. 返回主菜单
 *    ├── 2. 影片信息管理 → movieMenu
 *    │     ├── 1. 浏览所有影片
 *    │     ├── 2. 添加影片
 *    │     ├── 3. 修改影片信息
 *    │     ├── 4. 删除影片
 *    │     ├── 5. 查询影片
 *    │     └── 0. 返回主菜单
 *    ├── 3. 影评信息管理 → reviewMenu
 *    │     ├── 1. 浏览所有影评
 *    │     ├── 2. 查询影评
 *    │     └── 0. 返回主菜单
 *    ├── 4. 保存所有数据
 *    └── 0. 退出系统
 *
 *  每个菜单函数都是一个无限循环（while(1)），
 *  通过 switch-case 分发到对应的功能函数，
 *  选择 0 时 return 退出循环。
 *
 *  输入校验：每个菜单循环都检查 scanf 返回值，
 *  非数字输入会触发 clearInputBuffer 并提示重新输入。
 *
 * ================================================================
 */

/**
 * userMenu - 用户信息管理子菜单
 *
 * 提供用户实体的完整 CRUD 操作入口。
 * 选择 0 返回主菜单（通过 return 退出循环）。
 */
static void userMenu(void)
{
    int choice;
    while (1) {
        printf("\n");
        printSeparator();
        printf("  【用户信息管理】\n");
        printSeparator();
        printf("  1. 浏览所有用户\n");
        printf("  2. 添加用户\n");
        printf("  3. 修改用户信息\n");
        printf("  4. 删除用户\n");
        printf("  5. 查询用户\n");
        printf("  0. 返回主菜单\n");
        printSeparator();
        printf("请选择操作：");

        if (scanf("%d", &choice) != 1) {
            clearInputBuffer();
            printf("输入无效，请输入数字！\n");
            continue;
        }
        clearInputBuffer();

        switch (choice) {
            case 1: browseUsers();   break;
            case 2: addUser();       break;
            case 3: modifyUser();    break;
            case 4: deleteUser();    break;
            case 5: queryUser();     break;
            case 0: return;          /* 返回主菜单 */
            default: printf("无效选择，请重新输入！\n");
        }
    }
}

/**
 * movieMenu - 影片信息管理子菜单
 *
 * 提供影片实体的完整 CRUD 操作入口。
 */
static void movieMenu(void)
{
    int choice;
    while (1) {
        printf("\n");
        printSeparator();
        printf("  【影片信息管理】\n");
        printSeparator();
        printf("  1. 浏览所有影片\n");
        printf("  2. 添加影片\n");
        printf("  3. 修改影片信息\n");
        printf("  4. 删除影片\n");
        printf("  5. 查询影片\n");
        printf("  0. 返回主菜单\n");
        printSeparator();
        printf("请选择操作：");

        if (scanf("%d", &choice) != 1) {
            clearInputBuffer();
            printf("输入无效，请输入数字！\n");
            continue;
        }
        clearInputBuffer();

        switch (choice) {
            case 1: browseMovies();  break;
            case 2: addMovie();      break;
            case 3: modifyMovie();   break;
            case 4: deleteMovie();   break;
            case 5: queryMovie();    break;
            case 0: return;
            default: printf("无效选择，请重新输入！\n");
        }
    }
}

/**
 * reviewMenu - 影评信息管理子菜单
 *
 * 仅提供浏览和查询功能（无添加/修改/删除）。
 * 影评数据通常由用户在前端创建，后台只负责查看。
 */
static void reviewMenu(void)
{
    int choice;
    while (1) {
        printf("\n");
        printSeparator();
        printf("  【影评信息管理】\n");
        printSeparator();
        printf("  1. 浏览所有影评\n");
        printf("  2. 查询影评\n");
        printf("  0. 返回主菜单\n");
        printSeparator();
        printf("请选择操作：");

        if (scanf("%d", &choice) != 1) {
            clearInputBuffer();
            printf("输入无效，请输入数字！\n");
            continue;
        }
        clearInputBuffer();

        switch (choice) {
            case 1: browseReviews(); break;
            case 2: queryReview();   break;
            case 0: return;
            default: printf("无效选择，请重新输入！\n");
        }
    }
}

/**
 * mainMenu - 主菜单循环
 *
 * 系统的顶层入口，提供三大功能模块的导航，
 * 以及数据保存和退出功能。
 *
 * 退出流程：选择 0 时自动保存数据 → 释放内存 → 返回
 */
static void mainMenu(void)
{
    int choice;
    while (1) {
        printBanner();
        printf("  1. 用户信息管理\n");
        printf("  2. 影片信息管理\n");
        printf("  3. 影评信息管理\n");
        printf("  4. 保存所有数据\n");
        printf("  0. 退出系统\n");
        printSeparator();
        printf("请选择操作：");

        if (scanf("%d", &choice) != 1) {
            clearInputBuffer();
            printf("输入无效，请输入数字！\n");
            continue;
        }
        clearInputBuffer();

        switch (choice) {
            case 1: userMenu();    break;
            case 2: movieMenu();   break;
            case 3: reviewMenu();  break;
            case 4: saveAllData(); break;
            case 0:
                /*--- 退出前自动保存，防止未保存的数据丢失 ---*/
                printf("正在保存数据...\n");
                saveAllData();
                printf("感谢使用，再见！\n");
                return;
            default: printf("无效选择，请重新输入！\n");
        }
    }
}


/* ═══════════════════════════════════════════════════════════════
 *  [15] 主函数 —— 程序入口
 * ═══════════════════════════════════════════════════════════════
 *
 *  程序启动后的执行流程：
 *
 *  Step 1: 显示启动界面和学生信息
 *  Step 2: 选择启动模式
 *          - 模式1：加载内置测试数据（演示/调试用）
 *          - 模式2：从文件加载已有数据（正常使用）
 *  Step 3: 进入主菜单循环
 *  Step 4: 用户选择退出 → 自动保存 → 释放内存 → 程序结束
 *
 * ================================================================
 */

int main(void)
{
    int mode;

    /*--- Step 1: 显示启动界面 ---*/
    printf("\n");
    printSeparator();
    printf("  ★  观影网站影评信息管理系统  ★\n");
    printf("  学生：惠俊卓  学号：424123888888\n");
    printSeparator();

    /*--- Step 2: 选择启动模式 ---*/
    printf("\n请选择启动模式：\n");
    printf("  1. 加载测试数据（演示模式）\n");
    printf("  2. 从文件加载数据（正常使用）\n");
    printf("请选择：");

    if (scanf("%d", &mode) != 1) {
        clearInputBuffer();
        printf("输入无效，默认使用测试数据。\n");
        mode = 1;       /* 输入异常时降级到演示模式 */
    }
    clearInputBuffer();

    if (mode == 1) {
        loadTestData();
    } else {
        loadAllData();
        printf("数据加载完成。\n");
    }

    /*--- Step 3: 进入主菜单循环 ---*/
    mainMenu();

    /*--- Step 4: 程序结束前释放所有动态分配的内存 ---*/
    /*
     * 虽然操作系统会在进程结束时回收所有内存，
     * 但显式释放是良好的编程习惯：
     * 1. 避免内存泄漏检测工具（如 Valgrind）报错
     * 2. 体现对资源管理的责任心
     * 3. 如果将来改为库函数，显式释放是必须的
     */
    freeAllUsers();
    freeAllMovies();
    freeAllReviews();

    return 0;
}
