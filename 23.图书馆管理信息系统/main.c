/*
 * +==============================================================================+
 * |                                                                            |
 * |              *  图书馆管理信息系统  (Library Management System)  *           |
 * |                                                                            |
 * +==============================================================================+
 * |  项目名称：图书馆管理信息系统                                               |
 * |  功能描述：实现图书管理、读者管理、借还管理、查询管理、系统管理五大核心模块   |
 * |  数据结构：单链表存储 + 二进制文件持久化                                     |
 * |  编译方式：gcc -std=c99 -Wall -o main main.c                               |
 * |  学年学期：2025-2026学年第二学期算法复习                                    |
 * |  作者：惠俊卓  学号：424123888888                                          |
 * |  华信竞赛队A部  审核：HuiJunzhuo                                           |
 * |                                                                            |
 * +==============================================================================+
 * |  设计思路：                                                                 |
 * |    1. 采用单链表作为核心数据结构，支持动态增删，无需预分配固定大小的数组     |
 * |    2. 四类实体（图书/读者/借阅/用户）各自独立链表，通过业务字段相互关联     |
 * |    3. 文件 I/O 使用 fwrite/fread 直接序列化结构体节点，简单高效             |
 * |    4. 用户权限分为三级（管理员/操作员/查询员），菜单根据权限动态过滤         |
 * |                                                                            |
 * +==============================================================================+
 * |  核心数据结构一览：                                                         |
 * |    BookNode   -- 图书信息节点（ISBN/书名/作者/分类/数量/可借数）             |
 * |    ReaderNode -- 读者信息节点（编号/姓名/电话/类型/当前借阅数）             |
 * |    BorrowNode -- 借阅记录节点（读者ID/ISBN/借阅日期/归还日期/状态）         |
 * |    UserNode   -- 用户信息节点（用户名/密码/权限等级）                       |
 * |                                                                            |
 * +==============================================================================+
 * |  文件结构：                                                                 |
 * |    books.dat   -- 图书数据持久化文件                                        |
 * |    readers.dat -- 读者数据持久化文件                                        |
 * |    borrows.dat -- 借阅记录持久化文件                                        |
 * |    users.dat   -- 用户数据持久化文件                                        |
 * +==============================================================================+
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ======================== 常量与宏定义 ======================== */
/*
 * MAX_STR：所有字符串字段的统一缓冲区大小，64字节足够覆盖
 *          ISBN、书名、姓名、电话等字段的常规长度。
 *          采用统一长度简化结构体设计和文件序列化逻辑。
 *
 * MAX_BOOKS / MAX_READERS / MAX_BORROWS / MAX_USERS：
 *          这些常量仅作为设计时的容量参考，实际运行时链表
 *          长度不受此限制（链表天然支持动态扩展）。
 *
 * *_FILE：四个数据持久化文件名，采用二进制格式存储结构体节点。
 *          二进制格式的优势是读写效率高、无需解析文本；
 *          劣势是跨平台兼容性差（结构体内存布局可能不同），
 *          但对于课程设计项目来说是最简洁的方案。
 */
#define MAX_STR      64       /* 字符串缓冲区统一大小 */
#define MAX_BOOKS    1000     /* 设计容量：最大图书数量 */
#define MAX_READERS  500      /* 设计容量：最大读者数量 */
#define MAX_BORROWS  2000     /* 设计容量：最大借阅记录数 */
#define MAX_USERS    50       /* 设计容量：最大用户数 */
#define BOOK_FILE    "books.dat"     /* 图书数据文件 */
#define READER_FILE  "readers.dat"   /* 读者数据文件 */
#define BORROW_FILE  "borrows.dat"   /* 借阅记录文件 */
#define USER_FILE    "users.dat"     /* 用户数据文件 */

/* ======================== 数据结构定义 ======================== */

/*
 * 图书分类枚举 BookCategory
 *
 * 用枚举而非字符串存储分类，好处是：
 *   1. 存储空间更小（int vs 字符串）
 *   2. 比较效率更高（整数比较 vs 字符串比较）
 *   3. 分类值有明确约束，防止非法输入
 *
 * 枚举值从1开始编号，0留给"未设置"状态。
 */
typedef enum {
    CAT_LITERATURE = 1,  /* 文学类 */
    CAT_SCIENCE,         /* 科学类 */
    CAT_TECHNOLOGY,      /* 技术类 */
    CAT_HISTORY,         /* 历史类 */
    CAT_PHILOSOPHY,      /* 哲学类 */
    CAT_ART,             /* 艺术类 */
    CAT_OTHER            /* 其他类 */
} BookCategory;

/*
 * 图书状态枚举 BookStatus
 *
 * 虽然当前代码中使用 available 数量字段来判断可借状态，
 * 此枚举保留用于未来扩展（如预约、维修中等状态）。
 */
typedef enum {
    STATUS_AVAILABLE = 0,  /* 在馆可借 */
    STATUS_BORROWED        /* 已借出 */
} BookStatus;

/*
 * 图书信息节点 BookNode
 *
 * 采用单链表结构，每个节点存储一本图书的完整信息。
 * 链表的优势在于：
 *   - 插入/删除操作 O(1)（已知位置时）
 *   - 无需预分配固定大小的数组
 *   - 内存按需分配，不浪费
 *
 * 劣势是随机访问效率 O(n)，但对于图书管理的规模（千级），
 * 线性遍历完全可接受。
 *
 * 设计权衡：使用固定大小的 char 数组而非 char* 指针，
 * 虽然浪费一些空间，但大幅简化了序列化/反序列化逻辑，
 * 因为 fwrite/fread 可以直接按 sizeof(BookNode) 整体读写。
 */
typedef struct BookNode {
    char       isbn[MAX_STR];      /* ISBN编号，作为图书的唯一标识符 */
    char       title[MAX_STR];     /* 书名 */
    char       author[MAX_STR];    /* 作者 */
    BookCategory category;         /* 图书分类 */
    int        total;              /* 馆藏总数量 */
    int        available;          /* 当前可借数量（= total - 已借出数） */
    struct BookNode *next;         /* 指向下一个图书节点的指针 */
} BookNode;

/*
 * 读者分类枚举 ReaderType
 *
 * 不同类型的读者可以设置不同的借阅上限（当前代码统一为5本），
 * 为未来扩展预留了类型区分能力。
 */
typedef enum {
    RTYPE_STUDENT = 1,   /* 学生 */
    RTYPE_TEACHER,       /* 教师 */
    RTYPE_OTHER          /* 其他（如校外人员） */
} ReaderType;

/*
 * 读者信息节点 ReaderNode
 *
 * borrow_count 记录当前未归还的借阅数量。
 * 删除读者前会检查此字段，确保所有图书已归还。
 */
typedef struct ReaderNode {
    char       id[MAX_STR];        /* 读者编号（唯一标识符） */
    char       name[MAX_STR];      /* 姓名 */
    char       phone[MAX_STR];     /* 联系电话 */
    ReaderType type;               /* 读者类型（学生/教师/其他） */
    int        borrow_count;       /* 当前未归还的借阅数量 */
    struct ReaderNode *next;       /* 指向下一个读者节点的指针 */
} ReaderNode;

/*
 * 借阅记录节点 BorrowNode
 *
 * 一条借阅记录连接了一个读者和一本图书。
 * returned 字段为0时表示该书尚未归还，为1时表示已归还。
 * return_date 仅在 returned=1 时有效。
 *
 * 设计上采用"软删除"模式：归还时不删除记录，而是标记为已归还，
 * 这样保留了完整的历史借阅数据，便于查询和统计。
 */
typedef struct BorrowNode {
    char       reader_id[MAX_STR];  /* 读者编号（外键，关联 ReaderNode.id） */
    char       isbn[MAX_STR];       /* 图书ISBN（外键，关联 BookNode.isbn） */
    char       borrow_date[MAX_STR];/* 借书日期，格式：YYYY-MM-DD */
    char       return_date[MAX_STR];/* 还书日期，格式：YYYY-MM-DD（未还时为空串） */
    int        returned;            /* 归还标志：0=未还，1=已还 */
    struct BorrowNode *next;        /* 指向下一个借阅记录的指针 */
} BorrowNode;

/*
 * 用户权限枚举 Permission
 *
 * 三级权限模型：
 *   - 管理员（PERM_ADMIN）：拥有全部功能，包括用户管理
 *   - 操作员（PERM_OPERATOR）：可执行借还和查询操作
 *   - 查询员（PERM_QUERY）：仅能查询，不能修改数据
 *
 * 枚举值越小，权限越高（0=管理员，2=查询员），
 * 这种设计便于后续用 <= 比较来判断权限等级。
 */
typedef enum {
    PERM_ADMIN = 0,    /* 管理员：全部权限 */
    PERM_OPERATOR,     /* 操作员：借还+查询 */
    PERM_QUERY         /* 查询员：仅查询 */
} Permission;

/*
 * 用户信息节点 UserNode
 *
 * 用户名和密码均以明文存储。
 * 注意：生产环境中应使用哈希（如 bcrypt）存储密码，
 * 但作为课程设计项目，明文存储简化了实现，便于演示。
 */
typedef struct UserNode {
    char       username[MAX_STR];  /* 用户名（唯一标识符） */
    char       password[MAX_STR];  /* 密码（明文存储，仅限课程设计用途） */
    Permission perm;               /* 权限等级 */
    struct UserNode *next;         /* 指向下一个用户节点的指针 */
} UserNode;

/* ======================== 全局状态变量 ======================== */
/*
 * 四个全局链表头指针，分别管理四类实体数据。
 * 使用 static 限制作用域在本文件内，避免命名冲突。
 *
 * g_current_user 和 g_current_perm 记录当前登录会话的状态，
 * 在登录成功后设置，整个会话期间保持不变。
 */
static BookNode   *g_books   = NULL;   /* 图书链表头指针 */
static ReaderNode *g_readers = NULL;   /* 读者链表头指针 */
static BorrowNode *g_borrows = NULL;   /* 借阅记录链表头指针 */
static UserNode   *g_users   = NULL;   /* 用户链表头指针 */
static char        g_current_user[MAX_STR] = "";  /* 当前登录的用户名 */
static Permission  g_current_perm = PERM_QUERY;   /* 当前用户的权限等级 */

/* ======================== 工具函数 ======================== */

/*
 * free_all - 释放所有链表占用的堆内存
 *
 * 功能概述：
 *   程序退出前调用，遍历四条链表逐一释放节点，
 *   防止内存泄漏。这是良好的 C 编程习惯。
 *
 * 算法思路：
 *   对每条链表采用"快慢指针"模式：
 *     1. bp 指向当前节点，tmp 保存当前节点
 *     2. bp 前进到下一个节点
 *     3. 释放 tmp 指向的节点
 *   循环直到链表末尾。
 *
 * 时间复杂度：O(n)，n 为所有链表节点总数
 * 空间复杂度：O(1)，仅使用临时指针
 */
static void free_all(void)
{
    /* --- 释放图书链表 --- */
    BookNode *bp = g_books;
    while (bp) {
        BookNode *tmp = bp;
        bp = bp->next;
        free(tmp);
    }
    g_books = NULL;

    /* --- 释放读者链表 --- */
    ReaderNode *rp = g_readers;
    while (rp) {
        ReaderNode *tmp = rp;
        rp = rp->next;
        free(tmp);
    }
    g_readers = NULL;

    /* --- 释放借阅记录链表 --- */
    BorrowNode *brp = g_borrows;
    while (brp) {
        BorrowNode *tmp = brp;
        brp = brp->next;
        free(tmp);
    }
    g_borrows = NULL;

    /* --- 释放用户链表 --- */
    UserNode *up = g_users;
    while (up) {
        UserNode *tmp = up;
        up = up->next;
        free(tmp);
    }
    g_users = NULL;
}

/*
 * print_line - 打印一条装饰性分隔线
 * 用于美化控制台输出，增强可读性
 */
static void print_line(void)
{
    printf("==============================================================\n");
}

/*
 * print_title - 打印带装饰的标题
 * @title: 标题文本字符串
 *
 * 输出格式为：空行 + 分隔线 + * 标题 + 分隔线
 * 用于各菜单页面的标题展示
 */
static void print_title(const char *title)
{
    printf("\n");
    print_line();
    printf("  * %s\n", title);
    print_line();
}

/* ======================== 枚举值 -> 可读字符串转换函数 ======================== */

/*
 * get_category_name - 将图书分类枚举转换为中文名称
 * @cat: BookCategory 枚举值
 * 返回值: 对应的中文分类名称字符串（静态存储，无需释放）
 */
static const char *get_category_name(BookCategory cat)
{
    switch (cat) {
        case CAT_LITERATURE:  return "文学";
        case CAT_SCIENCE:     return "科学";
        case CAT_TECHNOLOGY:  return "技术";
        case CAT_HISTORY:     return "历史";
        case CAT_PHILOSOPHY:  return "哲学";
        case CAT_ART:         return "艺术";
        default:              return "其他";
    }
}

/*
 * get_reader_type_name - 将读者类型枚举转换为中文名称
 * @type: ReaderType 枚举值
 * 返回值: 对应的中文类型名称字符串
 */
static const char *get_reader_type_name(ReaderType type)
{
    switch (type) {
        case RTYPE_STUDENT: return "学生";
        case RTYPE_TEACHER: return "教师";
        default:            return "其他";
    }
}

/*
 * get_perm_name - 将权限枚举转换为中文名称
 * @perm: Permission 枚举值
 * 返回值: 对应的中文权限名称字符串
 */
static const char *get_perm_name(Permission perm)
{
    switch (perm) {
        case PERM_ADMIN:    return "管理员";
        case PERM_OPERATOR: return "操作员";
        default:            return "查询员";
    }
}

/*
 * get_current_date - 获取当前系统日期
 * @buf:  输出缓冲区，存放格式化后的日期字符串
 * @size: 缓冲区大小
 *
 * 使用 strftime 格式化为 "YYYY-MM-DD" 格式。
 * 该格式符合 ISO 8601 标准，便于排序和比较。
 */
static void get_current_date(char *buf, int size)
{
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    strftime(buf, size, "%Y-%m-%d", tm_info);
}

/*
 * clear_input - 清除标准输入缓冲区中的残留字符
 *
 * 为什么需要这个函数：
 *   scanf("%d", &choice) 读取整数后，输入缓冲区中会残留
 *   换行符 '\n'。如果不清除，后续的 fgets/read_line 会
 *   立即读到这个换行符，导致跳过用户输入。
 *
 * 实现方式：
 *   逐字符读取并丢弃，直到遇到换行符或文件结束符。
 */
static void clear_input(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { /* 逐字符丢弃 */ }
}

/*
 * read_line - 安全读取一行用户输入
 * @buf:  存储输入的缓冲区
 * @size: 缓冲区大小
 *
 * 功能：
 *   1. 使用 fgets 读取一行（最多 size-1 个字符）
 *   2. 自动去除末尾的换行符（fgets 会保留它）
 *   3. 读取失败时（如 EOF）确保缓冲区为空串
 *
 * 为什么不用 gets()：
 *   gets() 不检查缓冲区大小，是著名的缓冲区溢出漏洞来源，
 *   已在 C11 标准中被移除。fgets 是安全的替代方案。
 */
static void read_line(char *buf, int size)
{
    if (fgets(buf, size, stdin) != NULL) {
        int len = (int)strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';  /* 去除 fgets 保留的换行符 */
        }
    } else {
        buf[0] = '\0';  /* 读取失败时确保为空串，防止使用未初始化数据 */
    }
}

/* ======================== 文件持久化函数 ======================== */

/*
 * 【持久化设计说明】
 *
 * 本系统使用二进制文件进行数据持久化，核心思路是：
 *   - 保存时：遍历链表，逐节点 fwrite 写入文件
 *   - 加载时：逐节点 fread 读出，重建链表
 *
 * 优点：
 *   1. 实现简单，fwrite/fread 一次调用即可序列化整个节点
 *   2. 读写效率高，无需文本解析
 *
 * 缺点：
 *   1. 结构体中的指针字段（next）也被写入文件，
 *      但加载时会被重新赋值，所以文件中的指针值无意义
 *   2. 不同编译器/平台的结构体内存布局可能不同，
 *      文件不具备跨平台可移植性
 *   3. 每次保存都是全量写入，没有增量更新机制
 *
 * 对于课程设计项目来说，这些缺点可以接受。
 * 生产环境中应考虑使用 JSON/CSV/SQLite 等方案。
 */

/* --- save_books: 保存图书链表到文件 --- */
static void save_books(void)
{
    FILE *fp = fopen(BOOK_FILE, "wb");
    if (!fp) return;  /* 文件打开失败时静默返回（如权限不足） */
    BookNode *p = g_books;
    while (p) {
        fwrite(p, sizeof(BookNode), 1, fp);
        p = p->next;
    }
    fclose(fp);
}

/* --- load_books: 从文件加载图书数据，重建链表 --- */
static void load_books(void)
{
    FILE *fp = fopen(BOOK_FILE, "rb");
    if (!fp) return;  /* 文件不存在时静默返回（首次运行） */
    BookNode node;
    /* 循环读取：每次读一个 BookNode 大小的数据块 */
    while (fread(&node, sizeof(BookNode), 1, fp) == 1) {
        BookNode *p = (BookNode *)malloc(sizeof(BookNode));
        *p = node;
        p->next = g_books;  /* 头插法：新节点插入链表头部 */
        g_books = p;
    }
    fclose(fp);
}

/* --- save_readers: 保存读者链表到文件 --- */
static void save_readers(void)
{
    FILE *fp = fopen(READER_FILE, "wb");
    if (!fp) return;
    ReaderNode *p = g_readers;
    while (p) {
        fwrite(p, sizeof(ReaderNode), 1, fp);
        p = p->next;
    }
    fclose(fp);
}

/* --- load_readers: 从文件加载读者数据，重建链表 --- */
static void load_readers(void)
{
    FILE *fp = fopen(READER_FILE, "rb");
    if (!fp) return;
    ReaderNode node;
    while (fread(&node, sizeof(ReaderNode), 1, fp) == 1) {
        ReaderNode *p = (ReaderNode *)malloc(sizeof(ReaderNode));
        *p = node;
        p->next = g_readers;
        g_readers = p;
    }
    fclose(fp);
}

/* --- save_borrows: 保存借阅记录链表到文件 --- */
static void save_borrows(void)
{
    FILE *fp = fopen(BORROW_FILE, "wb");
    if (!fp) return;
    BorrowNode *p = g_borrows;
    while (p) {
        fwrite(p, sizeof(BorrowNode), 1, fp);
        p = p->next;
    }
    fclose(fp);
}

/* --- load_borrows: 从文件加载借阅记录，重建链表 --- */
static void load_borrows(void)
{
    FILE *fp = fopen(BORROW_FILE, "rb");
    if (!fp) return;
    BorrowNode node;
    while (fread(&node, sizeof(BorrowNode), 1, fp) == 1) {
        BorrowNode *p = (BorrowNode *)malloc(sizeof(BorrowNode));
        *p = node;
        p->next = g_borrows;
        g_borrows = p;
    }
    fclose(fp);
}

/* --- save_users: 保存用户链表到文件 --- */
static void save_users(void)
{
    FILE *fp = fopen(USER_FILE, "wb");
    if (!fp) return;
    UserNode *p = g_users;
    while (p) {
        fwrite(p, sizeof(UserNode), 1, fp);
        p = p->next;
    }
    fclose(fp);
}

/* --- load_users: 从文件加载用户数据，重建链表 --- */
static void load_users(void)
{
    FILE *fp = fopen(USER_FILE, "rb");
    if (!fp) return;
    UserNode node;
    while (fread(&node, sizeof(UserNode), 1, fp) == 1) {
        UserNode *p = (UserNode *)malloc(sizeof(UserNode));
        *p = node;
        p->next = g_users;
        g_users = p;
    }
    fclose(fp);
}

/* ======================== 图书管理模块 ======================== */

/*
 * find_book - 按ISBN查找图书节点
 * @isbn: 要查找的ISBN编号字符串
 *
 * 返回值: 找到则返回 BookNode 指针，未找到返回 NULL
 *
 * 算法：线性遍历链表，逐节点比较 ISBN 字符串。
 * 时间复杂度：O(n)，n 为图书总数。
 * 由于图书数量通常在千级规模，线性查找完全够用。
 */
static BookNode *find_book(const char *isbn)
{
    BookNode *p = g_books;
    while (p) {
        if (strcmp(p->isbn, isbn) == 0) return p;
        p = p->next;
    }
    return NULL;
}

/* print_book_header - 打印图书信息的表头 */
static void print_book_header(void)
{
    printf("  %-14s %-20s %-12s %-8s %-6s %-6s\n",
           "ISBN", "书名", "作者", "分类", "总数", "可借");
    printf("  ------------ -------------------- ------------ -------- ------ ------\n");
}

/* print_book - 打印单本图书的详细信息 */
static void print_book(const BookNode *b)
{
    printf("  %-14s %-20s %-12s %-8s %-6d %-6d\n",
           b->isbn, b->title, b->author,
           get_category_name(b->category), b->total, b->available);
}

/*
 * add_book - 录入新图书
 *
 * 业务流程：
 *   1. 分配新节点内存并清零
 *   2. 依次输入 ISBN、书名、作者、分类、数量
 *   3. 检查 ISBN 是否重复（图书的唯一标识）
 *   4. 可借数量初始化为总数量（新书全部可借）
 *   5. 头插法加入链表，保存到文件
 *
 * 为什么用头插法：
 *   头插法的插入操作是 O(1)（只需修改两个指针），
 *   且新录入的图书会出现在链表头部，便于立即查看。
 *   缺点是遍历时顺序与录入顺序相反，但对本系统无影响。
 */
static void add_book(void)
{
    print_title("录入图书");
    BookNode *b = (BookNode *)malloc(sizeof(BookNode));
    if (!b) { printf("  内存分配失败！\n"); return; }
    memset(b, 0, sizeof(BookNode));  /* 清零，确保所有字段为已知状态 */

    printf("  请输入ISBN: ");
    read_line(b->isbn, MAX_STR);
    /* ISBN 唯一性检查：防止同一本书重复录入 */
    if (find_book(b->isbn)) {
        printf("  错误：ISBN已存在！\n");
        free(b); return;
    }
    printf("  请输入书名: ");
    read_line(b->title, MAX_STR);
    printf("  请输入作者：");
    read_line(b->author, MAX_STR);
    printf("  请选择分类 (1.文学 2.科学 3.技术 4.历史 5.哲学 6.艺术 7.其他): ");
    int cat = 0;
    scanf("%d", &cat); clear_input();
    b->category = (BookCategory)cat;
    printf("  请输入数量: ");
    scanf("%d", &b->total); clear_input();
    b->available = b->total;  /* 新书初始可借数 = 总数 */

    /* 头插法：将新节点插入链表头部 */
    b->next = g_books;
    g_books = b;
    save_books();  /* 立即持久化，防止异常退出导致数据丢失 */
    printf("  [OK] 图书录入成功！\n");
}

/*
 * modify_book - 修改已有图书信息
 *
 * 业务流程：
 *   1. 按 ISBN 查找目标图书
 *   2. 显示当前信息供参考
 *   3. 逐字段输入新值（回车跳过表示不修改）
 *   4. 保存到文件
 *
 * 设计亮点："回车不修改"模式 ---- 用户只需修改想改的字段，
 * 其余字段保持不变，提升了操作效率。
 */
static void modify_book(void)
{
    print_title("修改图书");
    char isbn[MAX_STR];
    printf("  请输入要修改的图书ISBN: ");
    read_line(isbn, MAX_STR);
    BookNode *b = find_book(isbn);
    if (!b) { printf("  错误：未找到该图书！\n"); return; }

    /* 显示当前信息，方便用户确认修改对象 */
    print_book_header();
    print_book(b);

    /* 书名修改（回车跳过） */
    printf("\n  请输入新书名 (直接回车不修改): ");
    char buf[MAX_STR];
    read_line(buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(b->title, buf, MAX_STR - 1);
        b->title[MAX_STR - 1] = '\0';  /* 确保字符串终止 */
    }

    /* 作者修改（回车跳过） */
    printf("  请输入新作者 (直接回车不修改): ");
    read_line(buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(b->author, buf, MAX_STR - 1);
        b->author[MAX_STR - 1] = '\0';
    }

    /* 分类修改（输入0跳过） */
    printf("  请输入新分类 (1-7, 0不修改): ");
    int cat = 0;
    scanf("%d", &cat); clear_input();
    if (cat >= 1 && cat <= 7) b->category = (BookCategory)cat;

    save_books();
    printf("  [OK] 图书信息修改成功！\n");
}

/*
 * delete_book - 删除图书
 *
 * 业务规则：
 *   - 如果该图书尚有未归还的副本（available < total），禁止删除
 *   - 这是为了保证借阅记录的数据完整性
 *
 * 算法：
 *   1. 线性查找目标节点，同时记录前驱节点（用于链表删除）
 *   2. 检查业务约束
 *   3. 修改前驱的 next 指针（或更新链表头），释放节点内存
 *
 * 时间复杂度：O(n)
 */
static void delete_book(void)
{
    print_title("删除图书");
    char isbn[MAX_STR];
    printf("  请输入要删除的图书ISBN: ");
    read_line(isbn, MAX_STR);

    /* 带前驱的链表遍历，为删除操作做准备 */
    BookNode *prev = NULL, *cur = g_books;
    while (cur && strcmp(cur->isbn, isbn) != 0) {
        prev = cur; cur = cur->next;
    }
    if (!cur) { printf("  错误：未找到该图书！\n"); return; }

    /* 业务约束：有借出未归还的图书不能删除 */
    if (cur->available < cur->total) {
        printf("  错误：该图书尚有借出未归还，无法删除！\n"); return;
    }

    /* 链表删除操作 */
    if (prev) prev->next = cur->next;  /* 删除中间/末尾节点 */
    else g_books = cur->next;           /* 删除头节点 */
    free(cur);
    save_books();
    printf("  [OK] 图书删除成功！\n");
}

/*
 * review_books - 图书校审（展示全部图书供核对）
 *
 * 功能：遍历并打印所有图书信息，用于管理员定期盘点。
 * 输出末尾显示总数，便于快速确认数据完整性。
 */
static void review_books(void)
{
    print_title("图书校审");
    BookNode *p = g_books;
    int count = 0;
    print_book_header();
    while (p) {
        print_book(p);
        count++;
        p = p->next;
    }
    printf("  ------------------------------------------------------------\n");
    printf("  共 %d 本图书\n", count);
    printf("\n  校审完成：所有图书信息已展示，请核对。\n");
}

/*
 * list_books_by_category - 按分类筛选并显示图书
 *
 * 用户选择一个分类后，遍历链表筛选出属于该分类的图书。
 * 时间复杂度：O(n)，需要遍历整个链表。
 */
static void list_books_by_category(void)
{
    print_title("按分类浏览图书");
    printf("  请选择分类 (1.文学 2.科学 3.技术 4.历史 5.哲学 6.艺术 7.其他): ");
    int cat = 0;
    scanf("%d", &cat); clear_input();
    BookNode *p = g_books;
    int count = 0;
    print_book_header();
    while (p) {
        if ((int)p->category == cat) {
            print_book(p); count++;
        }
        p = p->next;
    }
    printf("  该分类共 %d 本图书\n", count);
}

/*
 * book_menu - 图书管理子菜单
 *
 * 菜单驱动模式：循环显示菜单，用户选择后执行对应操作，
 * 输入0返回上级菜单。这是 C 语言控制台程序的经典交互模式。
 */
static void book_menu(void)
{
    int choice;
    while (1) {
        print_title("图书信息管理");
        printf("  1. 录入图书\n");
        printf("  2. 修改图书\n");
        printf("  3. 删除图书\n");
        printf("  4. 校审图书\n");
        printf("  5. 按分类浏览\n");
        printf("  0. 返回上级\n");
        print_line();
        printf("  请选择: ");
        scanf("%d", &choice); clear_input();
        switch (choice) {
            case 1: add_book(); break;
            case 2: modify_book(); break;
            case 3: delete_book(); break;
            case 4: review_books(); break;
            case 5: list_books_by_category(); break;
            case 0: return;
            default: printf("  无效选择！\n");
        }
    }
}

/* ======================== 读者管理模块 ======================== */

/*
 * find_reader - 按编号查找读者节点
 * @id: 读者编号字符串
 * 返回值: 找到返回 ReaderNode 指针，否则返回 NULL
 * 时间复杂度：O(n)
 */
static ReaderNode *find_reader(const char *id)
{
    ReaderNode *p = g_readers;
    while (p) {
        if (strcmp(p->id, id) == 0) return p;
        p = p->next;
    }
    return NULL;
}

/* print_reader_header - 打印读者信息表头 */
static void print_reader_header(void)
{
    printf("  %-12s %-12s %-15s %-8s %-8s\n",
           "编号", "姓名", "电话", "类型", "借阅数");
    printf("  ------------ ------------ --------------- -------- --------\n");
}

/* print_reader - 打印单个读者的详细信息 */
static void print_reader(const ReaderNode *r)
{
    printf("  %-12s %-12s %-15s %-8s %-8d\n",
           r->id, r->name, r->phone,
           get_reader_type_name(r->type), r->borrow_count);
}

/*
 * add_reader - 录入新读者
 *
 * 与 add_book 类似的头插法模式。
 * 唯一性校验使用读者编号（相当于读者的"身份证号"）。
 * borrow_count 初始化为0（新读者尚未借阅任何图书）。
 */
static void add_reader(void)
{
    print_title("录入读者");
    ReaderNode *r = (ReaderNode *)malloc(sizeof(ReaderNode));
    if (!r) { printf("  内存分配失败！\n"); return; }
    memset(r, 0, sizeof(ReaderNode));

    printf("  请输入读者编号: ");
    read_line(r->id, MAX_STR);
    if (find_reader(r->id)) {
        printf("  错误：编号已存在！\n"); free(r); return;
    }
    printf("  请输入姓名: ");
    read_line(r->name, MAX_STR);
    printf("  请输入电话: ");
    read_line(r->phone, MAX_STR);
    printf("  请选择类型 (1.学生 2.教师 3.其他): ");
    int t = 0;
    scanf("%d", &t); clear_input();
    r->type = (ReaderType)t;
    r->borrow_count = 0;

    r->next = g_readers;
    g_readers = r;
    save_readers();
    printf("  [OK] 读者录入成功！\n");
}

/*
 * modify_reader - 修改读者信息
 *
 * 与 modify_book 相同的"回车不修改"交互模式。
 * 可修改字段：姓名、电话、类型。
 * 读者编号不可修改（作为唯一标识符）。
 */
static void modify_reader(void)
{
    print_title("修改读者");
    char id[MAX_STR];
    printf("  请输入要修改的读者编号: ");
    read_line(id, MAX_STR);
    ReaderNode *r = find_reader(id);
    if (!r) { printf("  错误：未找到该读者！\n"); return; }

    print_reader_header();
    print_reader(r);
    char buf[MAX_STR];
    printf("\n  请输入新姓名 (回车不修改): ");
    read_line(buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(r->name, buf, MAX_STR - 1);
        r->name[MAX_STR - 1] = '\0';
    }

    printf("  请输入新电话 (回车不修改): ");
    read_line(buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(r->phone, buf, MAX_STR - 1);
        r->phone[MAX_STR - 1] = '\0';
    }

    printf("  请输入新类型 (1-3, 0不修改): ");
    int t = 0;
    scanf("%d", &t); clear_input();
    if (t >= 1 && t <= 3) r->type = (ReaderType)t;

    save_readers();
    printf("  [OK] 读者信息修改成功！\n");
}

/*
 * delete_reader - 删除读者
 *
 * 业务约束：borrow_count > 0 时禁止删除，
 * 确保所有借阅记录的数据完整性。
 * （如果允许删除有借阅的读者，会导致借阅记录成为"孤儿数据"）
 */
static void delete_reader(void)
{
    print_title("删除读者");
    char id[MAX_STR];
    printf("  请输入要删除的读者编号: ");
    read_line(id, MAX_STR);
    ReaderNode *prev = NULL, *cur = g_readers;
    while (cur && strcmp(cur->id, id) != 0) {
        prev = cur; cur = cur->next;
    }
    if (!cur) { printf("  错误：未找到该读者！\n"); return; }
    if (cur->borrow_count > 0) {
        printf("  错误：该读者尚有未归还图书，无法删除！\n"); return;
    }
    if (prev) prev->next = cur->next;
    else g_readers = cur->next;
    free(cur);
    save_readers();
    printf("  [OK] 读者删除成功！\n");
}

/* list_readers_by_type - 按类型筛选并显示读者 */
static void list_readers_by_type(void)
{
    print_title("按类型浏览读者");
    printf("  请选择类型 (1.学生 2.教师 3.其他): ");
    int t = 0;
    scanf("%d", &t); clear_input();
    ReaderNode *p = g_readers;
    int count = 0;
    print_reader_header();
    while (p) {
        if ((int)p->type == t) { print_reader(p); count++; }
        p = p->next;
    }
    printf("  该类型共 %d 位读者\n", count);
}

/* reader_menu - 读者管理子菜单 */
static void reader_menu(void)
{
    int choice;
    while (1) {
        print_title("读者信息管理");
        printf("  1. 录入读者\n");
        printf("  2. 修改读者\n");
        printf("  3. 删除读者\n");
        printf("  4. 按类型浏览\n");
        printf("  0. 返回上级\n");
        print_line();
        printf("  请选择: ");
        scanf("%d", &choice); clear_input();
        switch (choice) {
            case 1: add_reader(); break;
            case 2: modify_reader(); break;
            case 3: delete_reader(); break;
            case 4: list_readers_by_type(); break;
            case 0: return;
            default: printf("  无效选择！\n");
        }
    }
}

/* ======================== 借还管理模块 ======================== */

/*
 * borrow_book - 借书操作
 *
 * 业务流程：
 *   1. 输入读者编号，验证读者存在
 *   2. 输入图书ISBN，验证图书存在且有可借副本
 *   3. 检查读者借阅数量是否达到上限（5本）
 *   4. 创建借阅记录，自动填入当前日期
 *   5. 更新图书可借数（减1）和读者借阅数（加1）
 *   6. 保存三个相关数据文件
 *
 * 为什么需要同时更新三个文件：
 *   借书操作涉及三个实体的状态变更----图书的可借数、
 *   读者的借阅数、借阅记录。这三者必须保持一致性，
 *   因此在操作完成后一次性保存所有变更。
 *
 * 约束条件：
 *   - 同一读者最多同时借阅 5 本图书
 *   - 图书可借数量必须 > 0
 */
static void borrow_book(void)
{
    print_title("借书");
    char rid[MAX_STR], isbn[MAX_STR];
    printf("  请输入读者编号: ");
    read_line(rid, MAX_STR);
    ReaderNode *r = find_reader(rid);
    if (!r) { printf("  错误：未找到该读者！\n"); return; }

    printf("  请输入图书ISBN: ");
    read_line(isbn, MAX_STR);
    BookNode *b = find_book(isbn);
    if (!b) { printf("  错误：未找到该图书！\n"); return; }
    if (b->available <= 0) {
        printf("  错误：该图书已全部借出！\n"); return;
    }
    if (r->borrow_count >= 5) {
        printf("  错误：该读者已达到最大借阅数(5本)！\n"); return;
    }

    /* 创建新的借阅记录节点 */
    BorrowNode *br = (BorrowNode *)malloc(sizeof(BorrowNode));
    if (!br) { printf("  内存分配失败！\n"); return; }
    strncpy(br->reader_id, rid, MAX_STR - 1);
    br->reader_id[MAX_STR - 1] = '\0';
    strncpy(br->isbn, isbn, MAX_STR - 1);
    br->isbn[MAX_STR - 1] = '\0';
    get_current_date(br->borrow_date, MAX_STR);  /* 自动记录借阅日期 */
    memset(br->return_date, 0, MAX_STR);           /* 归还日期为空（未还） */
    br->returned = 0;                               /* 标记为未归还 */

    /* 头插法加入借阅链表 */
    br->next = g_borrows;
    g_borrows = br;

    /* 更新关联实体的状态 */
    b->available--;     /* 图书可借数减1 */
    r->borrow_count++;  /* 读者借阅数加1 */

    /* 同步保存所有相关数据 */
    save_books(); save_readers(); save_borrows();
    printf("  [OK] 借书成功！借阅日期：%s\n", br->borrow_date);
}

/*
 * return_book - 还书操作
 *
 * 业务流程：
 *   1. 输入读者编号和图书ISBN
 *   2. 在借阅链表中查找匹配的未归还记录
 *   3. 标记为已归还，填入归还日期
 *   4. 更新图书可借数（加1）和读者借阅数（减1）
 *   5. 保存所有相关数据
 *
 * 查找策略：
 *   通过读者编号 + ISBN + returned==0 三重条件匹配，
 *   确保找到的是该读者对该书的最近一次未归还记录。
 */
static void return_book(void)
{
    print_title("还书");
    char rid[MAX_STR], isbn[MAX_STR];
    printf("  请输入读者编号: ");
    read_line(rid, MAX_STR);
    printf("  请输入图书ISBN: ");
    read_line(isbn, MAX_STR);

    /* 在借阅链表中查找匹配的未归还记录 */
    BorrowNode *p = g_borrows;
    while (p) {
        if (strcmp(p->reader_id, rid) == 0 &&
            strcmp(p->isbn, isbn) == 0 && !p->returned) {
            break;  /* 找到匹配记录，跳出循环 */
        }
        p = p->next;
    }
    if (!p) { printf("  错误：未找到对应的借阅记录！\n"); return; }

    /* 更新借阅记录状态 */
    p->returned = 1;
    get_current_date(p->return_date, MAX_STR);

    /* 恢复关联实体的状态 */
    BookNode *b = find_book(isbn);
    if (b) b->available++;              /* 图书可借数加1 */
    ReaderNode *r = find_reader(rid);
    if (r && r->borrow_count > 0) r->borrow_count--;  /* 读者借阅数减1 */

    save_books(); save_readers(); save_borrows();
    printf("  [OK] 还书成功！归还日期：%s\n", p->return_date);
}

/* borrow_menu - 借还管理子菜单 */
static void borrow_menu(void)
{
    int choice;
    while (1) {
        print_title("借还管理");
        printf("  1. 借书\n");
        printf("  2. 还书\n");
        printf("  0. 返回上级\n");
        print_line();
        printf("  请选择: ");
        scanf("%d", &choice); clear_input();
        switch (choice) {
            case 1: borrow_book(); break;
            case 2: return_book(); break;
            case 0: return;
            default: printf("  无效选择！\n");
        }
    }
}

/* ======================== 查询管理模块 ======================== */

/*
 * query_book_by_isbn - 按ISBN精确查询图书
 * 精确匹配，时间复杂度 O(n)
 */
static void query_book_by_isbn(void)
{
    char isbn[MAX_STR];
    printf("  请输入ISBN: ");
    read_line(isbn, MAX_STR);
    BookNode *b = find_book(isbn);
    if (!b) { printf("  未找到该图书！\n"); return; }
    print_book_header();
    print_book(b);
}

/*
 * query_book_by_title - 按书名关键字模糊查询
 *
 * 使用 strstr 进行子串匹配，即只要书名中包含
 * 用户输入的关键字就算匹配成功。
 * 这是最简单的模糊查询实现，适合课程设计。
 *
 * 时间复杂度：O(n * m)，n 为图书数，m 为平均书名长度。
 */
static void query_book_by_title(void)
{
    char keyword[MAX_STR];
    printf("  请输入书名关键字: ");
    read_line(keyword, MAX_STR);
    BookNode *p = g_books;
    int count = 0;
    print_book_header();
    while (p) {
        if (strstr(p->title, keyword)) {  /* 子串匹配 */
            print_book(p); count++;
        }
        p = p->next;
    }
    printf("  共找到 %d 条记录\n", count);
}

/* query_book_by_category - 按分类查询图书 */
static void query_book_by_category(void)
{
    printf("  请选择分类 (1.文学 2.科学 3.技术 4.历史 5.哲学 6.艺术 7.其他): ");
    int cat = 0;
    scanf("%d", &cat); clear_input();
    BookNode *p = g_books;
    int count = 0;
    print_book_header();
    while (p) {
        if ((int)p->category == cat) {
            print_book(p); count++;
        }
        p = p->next;
    }
    printf("  共找到 %d 条记录\n", count);
}

/* query_book_menu - 图书查询子菜单 */
static void query_book_menu(void)
{
    int choice;
    while (1) {
        print_title("图书查询");
        printf("  1. 按ISBN查询\n");
        printf("  2. 按书名查询\n");
        printf("  3. 按分类查询\n");
        printf("  0. 返回上级\n");
        print_line();
        printf("  请选择: ");
        scanf("%d", &choice); clear_input();
        switch (choice) {
            case 1: query_book_by_isbn(); break;
            case 2: query_book_by_title(); break;
            case 3: query_book_by_category(); break;
            case 0: return;
            default: printf("  无效选择！\n");
        }
    }
}

/*
 * query_borrows - 借阅记录查询
 *
 * 支持三种查询模式：
 *   1. 按读者编号查询：查看某读者的所有借阅历史
 *   2. 按图书ISBN查询：查看某本书的所有借阅历史
 *   3. 查看所有未还记录：全局视角查看当前借出情况
 *
 * 这是一个复合查询函数，通过内部 choice 变量
 * 区分不同的查询维度。
 */
static void query_borrows(void)
{
    print_title("借阅查询");
    printf("  1. 按读者编号查询\n");
    printf("  2. 按图书ISBN查询\n");
    printf("  3. 查看所有未还记录\n");
    printf("  请选择: ");
    int choice;
    scanf("%d", &choice); clear_input();

    BorrowNode *p = g_borrows;
    int count = 0;
    char key[MAX_STR] = "";

    /* 选项1和2需要用户输入查询关键字 */
    if (choice == 1 || choice == 2) {
        printf("  请输入查询关键字: ");
        read_line(key, MAX_STR);
    }

    /* 打印借阅记录表头 */
    printf("  %-12s %-14s %-12s %-12s %-8s\n",
           "读者编号", "ISBN", "借阅日期", "归还日期", "状态");
    printf("  ------------ -------------- ------------ ------------ --------\n");

    /* 遍历所有借阅记录，按条件筛选 */
    while (p) {
        int match = 0;
        if (choice == 1 && strcmp(p->reader_id, key) == 0) match = 1;
        else if (choice == 2 && strcmp(p->isbn, key) == 0) match = 1;
        else if (choice == 3 && !p->returned) match = 1;

        if (match) {
            printf("  %-12s %-14s %-12s %-12s %-8s\n",
                   p->reader_id, p->isbn, p->borrow_date,
                   p->returned ? p->return_date : "--",
                   p->returned ? "已还" : "未还");
            count++;
        }
        p = p->next;
    }
    printf("  共 %d 条记录\n", count);
}

/* query_menu - 查询管理主菜单 */
static void query_menu(void)
{
    int choice;
    while (1) {
        print_title("查询管理");
        printf("  1. 图书查询\n");
        printf("  2. 借阅查询\n");
        printf("  0. 返回上级\n");
        print_line();
        printf("  请选择: ");
        scanf("%d", &choice); clear_input();
        switch (choice) {
            case 1: query_book_menu(); break;
            case 2: query_borrows(); break;
            case 0: return;
            default: printf("  无效选择！\n");
        }
    }
}

/* ======================== 系统管理模块 ======================== */

/*
 * find_user - 按用户名查找用户节点
 * @username: 用户名字符串
 * 返回值: 找到返回 UserNode 指针，否则返回 NULL
 */
static UserNode *find_user(const char *username)
{
    UserNode *p = g_users;
    while (p) {
        if (strcmp(p->username, username) == 0) return p;
        p = p->next;
    }
    return NULL;
}

/* show_user_info - 显示当前登录用户的基本信息 */
static void show_user_info(void)
{
    print_title("用户信息");
    printf("  当前用户: %s\n", g_current_user);
    printf("  权限等级: %s\n", get_perm_name(g_current_perm));
}

/*
 * change_password - 修改当前用户密码
 *
 * 安全措施：修改前必须验证旧密码，防止他人趁机篡改。
 * 新密码直接覆盖旧密码并保存到文件。
 */
static void change_password(void)
{
    print_title("修改密码");
    char old_pw[MAX_STR], new_pw[MAX_STR];
    printf("  请输入旧密码: ");
    read_line(old_pw, MAX_STR);
    UserNode *u = find_user(g_current_user);
    if (!u || strcmp(u->password, old_pw) != 0) {
        printf("  错误：旧密码不正确！\n"); return;
    }
    printf("  请输入新密码: ");
    read_line(new_pw, MAX_STR);
    strncpy(u->password, new_pw, MAX_STR - 1);
    u->password[MAX_STR - 1] = '\0';
    save_users();
    printf("  [OK] 密码修改成功！\n");
}

/*
 * manage_users - 用户管理（仅管理员可用）
 *
 * 功能：查看用户列表、添加用户、删除用户。
 * 权限检查：只有 PERM_ADMIN 才能执行此操作。
 *
 * 安全约束：
 *   - 不能删除当前正在登录的用户（防止自锁）
 */
static void manage_users(void)
{
    /* 权限守卫：非管理员直接拒绝 */
    if (g_current_perm != PERM_ADMIN) {
        printf("  错误：仅管理员可执行此操作！\n"); return;
    }
    print_title("用户管理");

    /* 显示现有用户列表 */
    printf("  现有用户列表:\n");
    UserNode *p = g_users;
    int idx = 1;
    while (p) {
        printf("  %d. %-12s  权限: %s\n", idx++, p->username, get_perm_name(p->perm));
        p = p->next;
    }

    printf("\n  1. 添加用户  2. 删除用户  0. 返回\n");
    printf("  请选择: ");
    int choice;
    scanf("%d", &choice); clear_input();

    if (choice == 1) {
        /* --- 添加新用户 --- */
        UserNode *u = (UserNode *)malloc(sizeof(UserNode));
        if (!u) return;
        memset(u, 0, sizeof(UserNode));
        printf("  用户名: "); read_line(u->username, MAX_STR);
        if (find_user(u->username)) {
            printf("  错误：用户已存在！\n"); free(u); return;
        }
        printf("  密码: "); read_line(u->password, MAX_STR);
        printf("  权限 (0.管理员 1.操作员 2.查询员): ");
        int perm = 0; scanf("%d", &perm); clear_input();
        u->perm = (Permission)perm;
        u->next = g_users; g_users = u;  /* 头插法 */
        save_users();
        printf("  [OK] 用户添加成功！\n");
    } else if (choice == 2) {
        /* --- 删除用户 --- */
        char uname[MAX_STR];
        printf("  要删除的用户名: "); read_line(uname, MAX_STR);
        /* 安全检查：不能删除当前登录用户 */
        if (strcmp(uname, g_current_user) == 0) {
            printf("  错误：不能删除当前登录用户！\n"); return;
        }
        UserNode *prev = NULL, *cur = g_users;
        while (cur && strcmp(cur->username, uname) != 0) {
            prev = cur; cur = cur->next;
        }
        if (!cur) { printf("  错误：用户不存在！\n"); return; }
        if (prev) prev->next = cur->next;
        else g_users = cur->next;
        free(cur);
        save_users();
        printf("  [OK] 用户删除成功！\n");
    }
}

/* system_menu - 系统管理子菜单 */
static void system_menu(void)
{
    int choice;
    while (1) {
        print_title("系统管理");
        printf("  1. 用户信息\n");
        printf("  2. 修改密码\n");
        printf("  3. 用户管理\n");
        printf("  0. 返回上级\n");
        print_line();
        printf("  请选择: ");
        scanf("%d", &choice); clear_input();
        switch (choice) {
            case 1: show_user_info(); break;
            case 2: change_password(); break;
            case 3: manage_users(); break;
            case 0: return;
            default: printf("  无效选择！\n");
        }
    }
}

/* ======================== 登录认证模块 ======================== */

/*
 * login - 用户登录验证
 *
 * 返回值: 登录成功返回1，失败返回0
 *
 * 业务流程：
 *   1. 提示输入用户名和密码
 *   2. 在用户链表中查找匹配的用户
 *   3. 验证密码是否正确
 *   4. 成功则设置全局会话状态（g_current_user, g_current_perm）
 *
 * 注意：密码以明文比较，生产环境应使用哈希比对。
 */
static int login(void)
{
    char username[MAX_STR], password[MAX_STR];
    print_title("图书馆管理信息系统 - 用户登录");
    printf("  用户名: ");
    read_line(username, MAX_STR);
    printf("  密  码: ");
    read_line(password, MAX_STR);

    UserNode *u = find_user(username);
    if (!u || strcmp(u->password, password) != 0) {
        printf("  错误：用户名或密码不正确！\n");
        return 0;
    }

    /* 登录成功，设置全局会话状态 */
    strncpy(g_current_user, username, MAX_STR - 1);
    g_current_user[MAX_STR - 1] = '\0';
    g_current_perm = u->perm;
    printf("  [OK] 登录成功！欢迎, %s [%s]\n", username, get_perm_name(u->perm));
    return 1;
}

/* ======================== 测试数据初始化模块 ======================== */

/*
 * 【测试数据设计说明】
 *
 * 以下四个 init_test_* 函数用于在首次运行时自动创建
 * 预置的测试数据，方便用户直接体验系统功能，无需手动录入。
 *
 * 设计原则：
 *   1. 每个函数开头检查对应链表是否已有数据（if (g_xxx) return）
 *   2. 如果已有数据（从文件加载的），则跳过初始化
 *   3. 只在首次运行（数据文件不存在）时创建测试数据
 */

/*
 * init_test_users - 初始化测试用户账号
 *
 * 预置三个不同权限等级的测试账号：
 *   - admin / 123456 / 管理员
 *   - operator / 123456 / 操作员
 *   - query / 123456 / 查询员
 *
 * 方便测试不同权限下的功能访问控制。
 */
static void init_test_users(void)
{
    if (g_users) return;  /* 已有用户数据则跳过 */

    /* 创建管理员账号 */
    UserNode *u1 = (UserNode *)malloc(sizeof(UserNode));
    if (!u1) return;
    memset(u1, 0, sizeof(UserNode));
    strncpy(u1->username, "admin", MAX_STR - 1);
    u1->username[MAX_STR - 1] = '\0';
    strncpy(u1->password, "123456", MAX_STR - 1);
    u1->password[MAX_STR - 1] = '\0';
    u1->perm = PERM_ADMIN;
    u1->next = NULL;

    /* 创建操作员账号 */
    UserNode *u2 = (UserNode *)malloc(sizeof(UserNode));
    if (!u2) { free(u1); return; }
    memset(u2, 0, sizeof(UserNode));
    strncpy(u2->username, "operator", MAX_STR - 1);
    u2->username[MAX_STR - 1] = '\0';
    strncpy(u2->password, "123456", MAX_STR - 1);
    u2->password[MAX_STR - 1] = '\0';
    u2->perm = PERM_OPERATOR;
    u2->next = NULL;

    /* 创建查询员账号 */
    UserNode *u3 = (UserNode *)malloc(sizeof(UserNode));
    if (!u3) { free(u1); free(u2); return; }
    memset(u3, 0, sizeof(UserNode));
    strncpy(u3->username, "query", MAX_STR - 1);
    u3->username[MAX_STR - 1] = '\0';
    strncpy(u3->password, "123456", MAX_STR - 1);
    u3->password[MAX_STR - 1] = '\0';
    u3->perm = PERM_QUERY;
    u3->next = NULL;

    /* 串链：admin -> operator -> query */
    u1->next = u2; u2->next = u3;
    g_users = u1;
    save_users();
}

/*
 * init_test_books - 初始化测试图书数据
 *
 * 预置10本经典计算机教材，涵盖技术类和科学类。
 * 每本书初始馆藏3本，全部可借。
 */
static void init_test_books(void)
{
    if (g_books) return;  /* 已有图书数据则跳过 */

    /* 预置图书信息表 */
    const char *titles[] = {
        "C程序设计语言", "数据结构与算法", "计算机网络",
        "操作系统概念", "数据库系统概论", "人工智能导论",
        "软件工程", "编译原理", "离散数学", "线性代数"
    };
    const char *authors[] = {
        "K&R", "严蔚敏", "谢希仁",
        "Silberschatz", "王珊", "Russell",
        "张海藩", "Alfred Aho", "屈婉玲", "同济大学"
    };
    const BookCategory cats[] = {
        CAT_TECHNOLOGY, CAT_TECHNOLOGY, CAT_TECHNOLOGY,
        CAT_TECHNOLOGY, CAT_TECHNOLOGY, CAT_SCIENCE,
        CAT_TECHNOLOGY, CAT_TECHNOLOGY, CAT_SCIENCE, CAT_SCIENCE
    };
    char isbn_buf[MAX_STR];

    /* 批量创建图书节点并加入链表 */
    for (int i = 0; i < 10; i++) {
        BookNode *b = (BookNode *)malloc(sizeof(BookNode));
        snprintf(isbn_buf, MAX_STR, "ISBN-%04d", i + 1);
        strncpy(b->isbn, isbn_buf, MAX_STR - 1);
        strncpy(b->title, titles[i], MAX_STR - 1);
        strncpy(b->author, authors[i], MAX_STR - 1);
        b->category = cats[i];
        b->total = 3; b->available = 3;  /* 每本3册，全部可借 */
        b->next = g_books;
        g_books = b;
    }
    save_books();
}

/*
 * init_test_readers - 初始化测试读者数据
 *
 * 预置5位读者，类型覆盖学生、教师和其他。
 * 初始借阅数均为0。
 */
static void init_test_readers(void)
{
    if (g_readers) return;  /* 已有读者数据则跳过 */

    const char *names[] = {"张三", "李四", "王五", "赵六", "钱七"};
    const char *phones[] = {"13800000001", "13800000002", "13800000003",
                            "13800000004", "13800000005"};
    const ReaderType types[] = {
        RTYPE_STUDENT, RTYPE_STUDENT, RTYPE_TEACHER,
        RTYPE_STUDENT, RTYPE_OTHER
    };
    char id_buf[MAX_STR];

    for (int i = 0; i < 5; i++) {
        ReaderNode *r = (ReaderNode *)malloc(sizeof(ReaderNode));
        snprintf(id_buf, MAX_STR, "R%04d", i + 1);
        strncpy(r->id, id_buf, MAX_STR - 1);
        strncpy(r->name, names[i], MAX_STR - 1);
        strncpy(r->phone, phones[i], MAX_STR - 1);
        r->type = types[i];
        r->borrow_count = 0;
        r->next = g_readers;
        g_readers = r;
    }
    save_readers();
}

/*
 * init_test_borrows - 初始化测试借阅记录
 *
 * 创建两条示例记录：
 *   - R0001 借了 ISBN-0001，已归还（用于展示历史记录查询）
 *   - R0002 借了 ISBN-0003，未归还（用于展示当前借阅查询）
 *
 * 同步更新了对应图书和读者的状态，
 * 确保数据一致性（available 和 borrow_count 正确反映借阅关系）。
 */
static void init_test_borrows(void)
{
    if (g_borrows) return;  /* 已有借阅数据则跳过 */

    /* 记录1：已归还的借阅（R0001 -> ISBN-0001） */
    BorrowNode *br1 = (BorrowNode *)malloc(sizeof(BorrowNode));
    strncpy(br1->reader_id, "R0001", MAX_STR - 1);
    strncpy(br1->isbn, "ISBN-0001", MAX_STR - 1);
    strncpy(br1->borrow_date, "2025-03-01", MAX_STR - 1);
    strncpy(br1->return_date, "2025-03-15", MAX_STR - 1);
    br1->returned = 1; br1->next = NULL;

    /* 记录2：未归还的借阅（R0002 -> ISBN-0003） */
    BorrowNode *br2 = (BorrowNode *)malloc(sizeof(BorrowNode));
    strncpy(br2->reader_id, "R0002", MAX_STR - 1);
    strncpy(br2->isbn, "ISBN-0003", MAX_STR - 1);
    strncpy(br2->borrow_date, "2025-04-01", MAX_STR - 1);
    memset(br2->return_date, 0, MAX_STR);  /* 未归还，日期为空 */
    br2->returned = 0; br2->next = NULL;

    /* 同步更新关联实体状态 */
    BookNode *b = find_book("ISBN-0003");
    if (b && b->available > 0) b->available--;  /* 可借数减1 */
    ReaderNode *r = find_reader("R0002");
    if (r) r->borrow_count++;  /* 借阅数加1 */

    /* 串链并保存 */
    br1->next = br2;
    g_borrows = br1;
    save_books(); save_readers(); save_borrows();
}

/* ======================== 主函数与主菜单 ======================== */

/*
 * main_menu - 系统主菜单
 *
 * 整体架构说明：
 *   这是整个系统的顶层交互入口。采用"菜单驱动"模式，
 *   用户通过数字选择进入各子功能模块。
 *
 * 权限控制逻辑：
 *   - 查询员（PERM_QUERY）：仅能使用"查询管理"（选项4）
 *   - 操作员（PERM_OPERATOR）：可使用借还管理 + 查询管理
 *   - 管理员（PERM_ADMIN）：可使用所有功能
 *
 * 菜单循环：使用 while(1) + switch-case 实现，
 * 选择0时通过 return 退出循环，返回到 main 函数。
 */
static void main_menu(void)
{
    int choice;
    while (1) {
        /* 显示主菜单及当前用户信息 */
        print_title("图书馆管理信息系统");
        printf("  当前用户: %-12s 权限: %s\n\n", g_current_user, get_perm_name(g_current_perm));
        printf("  1. 图书信息管理\n");
        printf("  2. 读者信息管理\n");
        printf("  3. 借还管理\n");
        printf("  4. 查询管理\n");
        printf("  5. 系统管理\n");
        printf("  0. 退出系统\n");
        print_line();
        printf("  请选择: ");
        scanf("%d", &choice); clear_input();

        switch (choice) {
            case 1:
                /* 图书管理需要操作员及以上权限 */
                if (g_current_perm == PERM_QUERY) {
                    printf("  权限不足！查询员无法管理图书。\n");
                } else { book_menu(); }
                break;
            case 2:
                /* 读者管理需要操作员及以上权限 */
                if (g_current_perm == PERM_QUERY) {
                    printf("  权限不足！查询员无法管理读者。\n");
                } else { reader_menu(); }
                break;
            case 3:
                /* 借还操作需要操作员及以上权限 */
                if (g_current_perm == PERM_QUERY) {
                    printf("  权限不足！查询员无法执行借还操作。\n");
                } else { borrow_menu(); }
                break;
            case 4: query_menu(); break;    /* 所有权限均可查询 */
            case 5: system_menu(); break;   /* 系统管理内部有额外权限检查 */
            case 0:
                printf("\n  感谢使用图书馆管理信息系统，再见！\n\n");
                return;  /* 退出菜单循环，回到 main() */
            default: printf("  无效选择！\n");
        }
    }
}

/*
 * main - 程序入口
 *
 * 【整体程序流程】
 *
 *   +---------------------------------------------+
 *   |  1. 从文件加载已有数据（四条链表）           |
 *   +---------------------------------------------+
 *   |  2. 如果是首次运行，初始化测试数据           |
 *   +---------------------------------------------+
 *   |  3. 登录验证（最多3次尝试）                  |
 *   +---------------------------------------------+
 *   |  4. 进入主菜单循环                           |
 *   +---------------------------------------------+
 *   |  5. 用户选择退出 -> 释放内存 -> 程序结束       |
 *   +---------------------------------------------+
 *
 * 设计要点：
 *   - 先加载后初始化：确保已有数据不会被测试数据覆盖
 *   - 登录失败3次后强制退出：防止暴力破解（虽然密码是明文）
 *   - 最后调用 free_all()：养成良好的内存管理习惯
 */
int main(void)
{
    /* 第一步：从持久化文件加载已有数据 */
    load_users(); load_books(); load_readers(); load_borrows();

    /* 第二步：首次运行时初始化测试数据 */
    init_test_users();
    init_test_books();
    init_test_readers();
    init_test_borrows();

    /* 第三步：登录认证（最多3次尝试） */
    int attempts = 0;
    while (attempts < 3) {
        if (login()) {
            main_menu();   /* 登录成功，进入主菜单 */
            break;
        }
        attempts++;
        if (attempts < 3) {
            printf("  还剩 %d 次尝试机会\n", 3 - attempts);
        }
    }
    if (attempts >= 3) {
        printf("  登录失败次数过多，系统退出。\n");
    }

    /* 第四步：释放所有链表内存，防止内存泄漏 */
    free_all();

    return 0;
}
