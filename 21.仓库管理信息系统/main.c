/*
 * ╔══════════════════════════════════════════════════════════════════════════════╗
 * ║                                                                            ║
 * ║              ██████╗ ██████╗      ██╗██╗   ██╗███████╗                     ║
 * ║              ██╔═══██╗╚════██╗     ██║██║   ██║██╔════╝                     ║
 * ║              ██║   ██║ █████╔╝     ██║██║   ██║███████╗                     ║
 * ║              ██║   ██║ ╚═══██╗██   ██║██║   ██║╚════██║                     ║
 * ║              ╚██████╔╝██████╔╝╚█████╔╝╚██████╔╝███████║                     ║
 * ║               ╚═════╝ ╚═════╝  ╚════╝  ╚═════╝╚══════╝                     ║
 * ║                                                                            ║
 * ║                    仓 库 管 理 信 息 系 统                                  ║
 * ║                    Warehouse Management System                             ║
 * ║                                                                            ║
 * ╠══════════════════════════════════════════════════════════════════════════════╣
 * ║  项目名称  : 仓库管理信息系统（数据结构课程设计 - 项目21）                   ║
 * ║  功能描述  : 实现仓库物资的入库、出库、库存查询、物资增删改查等功能         ║
 * ║  设计思路  : 采用单链表存储核心数据，文件持久化保存，菜单式交互界面         ║
 * ║  数据结构  : 用户链表 / 物资链表 / 入库记录链表 / 出库记录链表             ║
 * ║  编译方式  : gcc -std=c99 -Wall -o main main.c                             ║
 * ║  作    者  : 惠俊卓                                                         ║
 * ║  日    期  : 2025-05                                                       ║
 * ╚══════════════════════════════════════════════════════════════════════════════╝
 *
 * ======================== 系统架构概述 ========================
 *
 * 本系统采用经典的"链表 + 文件"架构，核心思想如下：
 *
 *   1. 内存层 —— 四条单链表分别管理 用户、物资、入库记录、出库记录
 *      - 链表的增删改查操作均在内存中完成，保证操作效率
 *      - 全局头指针作为各链表的入口，所有模块共享访问
 *
 *   2. 持久层 —— 四个 .dat 文件对应四条链表的数据持久化
 *      - 每次写操作后立即同步到文件，保证数据不丢失
 *      - 使用 "|" 分隔的文本格式，兼顾可读性与解析效率
 *
 *   3. 交互层 —— 多级菜单驱动的控制台交互
 *      - 主菜单 → 子菜单 → 功能操作，层级清晰
 *      - 统一的输入校验与错误提示机制
 *
 * ======================== 模块划分 ========================
 *
 *   [工具函数]     clear_input / safe_read_int / print_line / print_centered
 *   [用户模块]     用户的增删查改、登录验证、密码修改、文件读写
 *   [物资模块]     物资的增删改查、列表展示、文件读写
 *   [入库模块]     入库操作、入库记录管理、文件读写
 *   [出库模块]     出库操作、出库记录管理、文件读写
 *   [库存模块]     库存总览、库存预警
 *   [测试数据]     首次运行时自动加载示例数据
 *   [主控模块]     主菜单循环、程序生命周期管理
 *
 * ======================== 设计权衡 ========================
 *
 *  - 选择单链表而非数组：仓库物资数量不确定，链表可动态扩展，无需预分配
 *  - 选择文本文件而非二进制：便于调试查看，且课程设计场景下数据量不大
 *  - 使用全局变量：简化模块间数据传递，适合此规模的课程设计项目
 *  - 每次操作后立即写文件：牺牲少量性能换取数据安全性
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ======================== 常量与宏定义 ========================
 *
 * 以下常量定义了系统中各字段的最大长度限制和数据文件路径。
 * 使用宏而非变量的原因：
 *   1. 编译期确定值，不占用运行时内存
 *   2. 可作为数组大小声明，保证类型安全
 *   3. 修改一处即可全局生效，便于维护
 *
 * 文件路径使用相对路径，数据文件将生成在程序运行目录下。
 * ====================================================================== */

#define MAX_NAME     64      /* 物资名称、用户名等字段的最大长度（含 '\0'） */
#define MAX_SPEC     64      /* 规格型号字段的最大长度 */
#define MAX_UNIT     16      /* 计量单位字段的最大长度（如"个"、"根"、"米"） */
#define MAX_USER     32      /* 用户名最大长度 */
#define MAX_PASS     64      /* 密码最大长度（支持较长密码以提高安全性） */
#define MAX_DATE     16      /* 日期字符串最大长度（格式: YYYY-MM-DD） */

#define FILE_USERS   "users.dat"      /* 用户数据持久化文件 */
#define FILE_MAT     "materials.dat"  /* 物资数据持久化文件 */
#define FILE_IN      "inbound.dat"    /* 入库记录持久化文件 */
#define FILE_OUT     "outbound.dat"   /* 出库记录持久化文件 */


/* ======================== 数据结构定义 ========================
 *
 * 系统采用四条独立的单链表分别管理不同类型的业务数据。
 * 所有节点结构遵循统一的设计模式：
 *   - 数据字段在前，指针字段在后
 *   - 指针字段命名为 next，指向同类型节点
 *   - 字符串字段使用固定长度数组，避免动态内存管理的复杂性
 *
 * 为什么用单链表而非双向链表？
 *   本系统以"顺序遍历"和"尾部追加"为主，单链表完全满足需求，
 *   且节省一个指针的空间开销（每个节点少 8 字节）。
 * ====================================================================== */

/**
 * @brief 用户信息节点（单链表）
 *
 * 存储系统用户的基本信息，用于登录验证和权限管理。
 * 密码以明文存储——在真实生产环境中应使用哈希加密，
 * 但作为课程设计项目，此处简化处理。
 */
typedef struct UserNode {
    char username[MAX_USER];   /* 用户名，作为用户的唯一标识 */
    char password[MAX_PASS];   /* 密码（明文存储，生产环境应加密） */
    struct UserNode *next;     /* 链表指针，指向下一个用户节点 */
} UserNode;

/**
 * @brief 物资信息节点（单链表）
 *
 * 存储仓库中每种物资的静态信息和动态库存。
 * id 字段由系统自动生成（从 1001 开始递增），保证唯一性。
 * stock 字段在入库/出库操作时会被动态更新。
 */
typedef struct MaterialNode {
    int  id;                   /* 物资编号（系统自增，从 1001 开始） */
    char name[MAX_NAME];       /* 物资名称（如"螺丝钉"、"钢管"） */
    char spec[MAX_SPEC];       /* 规格型号（如"M6x20"、"DN50"） */
    char unit[MAX_UNIT];       /* 计量单位（如"个"、"根"、"米"、"袋"） */
    int  stock;                /* 当前库存量（入库增加，出库减少） */
    struct MaterialNode *next; /* 链表指针，指向下一个物资节点 */
} MaterialNode;

/**
 * @brief 入库记录节点（单链表）
 *
 * 每次入库操作生成一条记录，包含入库的物资信息和操作详情。
 * 记录链表按时间顺序追加，便于后续查询历史入库记录。
 */
typedef struct InRecord {
    int  mat_id;               /* 对应物资的编号（关联 MaterialNode.id） */
    char name[MAX_NAME];       /* 物资名称（冗余存储，避免查询时回溯） */
    int  quantity;             /* 本次入库数量（必须为正整数） */
    char date[MAX_DATE];       /* 入库日期（格式: YYYY-MM-DD） */
    struct InRecord *next;     /* 链表指针，指向下一条入库记录 */
} InRecord;

/**
 * @brief 出库记录节点（单链表）
 *
 * 每次出库操作生成一条记录，出库前会校验库存是否充足。
 * 与入库记录结构对称设计，便于对比分析。
 */
typedef struct OutRecord {
    int  mat_id;               /* 对应物资的编号（关联 MaterialNode.id） */
    char name[MAX_NAME];       /* 物资名称（冗余存储，避免查询时回溯） */
    int  quantity;             /* 本次出库数量（不能超过当前库存） */
    char date[MAX_DATE];       /* 出库日期（格式: YYYY-MM-DD） */
    struct OutRecord *next;    /* 链表指针，指向下一条出库记录 */
} OutRecord;


/* ======================== 全局链表头指针 ========================
 *
 * 使用 static 修饰全局变量，限制其作用域仅在本文件内，
 * 避免与其他编译单元产生命名冲突（虽然本项目为单文件）。
 *
 * g_ 前缀是全局变量的命名约定，增强代码可读性。
 *
 * g_next_id 为物资编号自增计数器，初始值 1001。
 * 每添加一种新物资，该值递增 1 并持久化到文件，
 * 保证即使程序重启，编号也不会重复。
 * ====================================================================== */
static UserNode     *g_users     = NULL;  /* 用户链表头指针 */
static MaterialNode *g_materials = NULL;  /* 物资链表头指针 */
static InRecord     *g_inbound   = NULL;  /* 入库记录链表头指针 */
static OutRecord    *g_outbound  = NULL;  /* 出库记录链表头指针 */
static int           g_next_id   = 1001;  /* 物资编号自增计数器 */


/* ======================== 工具函数模块 ========================
 *
 * 本模块提供通用的辅助函数，被其他所有模块共用。
 * 包括：输入缓冲区清理、安全的整数读取、格式化输出等。
 *
 * 设计原则：
 *   - 所有工具函数均为 static，不暴露给外部
 *   - 函数命名清晰，一看就知道做什么
 *   - 输入函数自带错误处理，不会因非法输入导致程序崩溃
 * ====================================================================== */

/**
 * @brief 清空标准输入缓冲区
 *
 * 当 scanf 读取后残留换行符或其他字符时，调用此函数清除，
 * 防止影响后续的输入操作。
 *
 * @return  0  - 正常清空
 * @return -1  - 遇到 EOF（输入流结束）
 *
 * @note 这是 C 语言交互式程序中最常见的"坑"之一。
 *       scanf("%d", &x) 读取整数后，缓冲区中会残留 '\n'，
 *       如果不清除，下一个 gets/scanf 会直接读到这个换行符。
 */
static int clear_input(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;   /* 持续读取并丢弃字符，直到遇到换行或 EOF */
    return (c == EOF) ? -1 : 0;
}

/**
 * @brief 安全地从标准输入读取一个整数
 *
 * 封装 scanf 的整数读取，并自动处理以下异常情况：
 *   - 输入的不是数字（如输入了字母）
 *   - 输入流结束（EOF）
 *
 * @param value  输出参数，用于存储读取到的整数值
 * @return  0  - 读取成功
 * @return -1  - 读取失败（输入非法或 EOF）
 *
 * @note 读取失败时会自动清空输入缓冲区，避免死循环。
 *       调用者只需检查返回值，无需关心缓冲区清理。
 */
static int safe_read_int(int *value)
{
    if (scanf("%d", value) != 1) {
        clear_input();  /* 读取失败，清除非法输入 */
        return -1;
    }
    clear_input();      /* 读取成功，清除残留的换行符 */
    return 0;
}

/**
 * @brief 在控制台打印指定长度的分隔线
 *
 * @param ch   分隔线使用的字符（如 '='、'-'、'*'）
 * @param len  分隔线的字符数量
 *
 * @note 用于菜单和列表的视觉分隔，增强界面美观度。
 *       典型用法：print_line('=', 50) 打印 50 个等号。
 */
static void print_line(char ch, int len)
{
    for (int i = 0; i < len; i++) putchar(ch);
    putchar('\n');
}

/**
 * @brief 在指定宽度内居中打印标题文本
 *
 * 通过在文本前填充空格实现居中效果。
 * 如果文本长度超过总宽度，则直接打印不截断。
 *
 * @param title  要居中显示的标题字符串
 * @param width  显示区域的总宽度（字符数）
 *
 * @note 计算公式：左填充空格数 = (总宽度 - 文本长度) / 2
 *       使用整数除法，当宽度差为奇数时左侧会比右侧多一个空格。
 */
static void print_centered(const char *title, int width)
{
    int len = (int)strlen(title);
    int pad = (width - len) / 2;
    if (pad < 0) pad = 0;
    for (int i = 0; i < pad; i++) putchar(' ');
    printf("%s\n", title);
}


/* ======================== 用户管理模块 ========================
 *
 * 本模块负责系统用户的增删查改和登录验证。
 *
 * 功能清单：
 *   - create_user()     : 创建用户节点（内存分配 + 字段初始化）
 *   - add_user()        : 将用户追加到链表尾部
 *   - find_user()       : 按用户名查找用户（登录验证的核心）
 *   - save_users()      : 将用户链表序列化到文件
 *   - load_users()      : 从文件反序列化用户链表
 *   - free_users()      : 释放用户链表所有节点的内存
 *   - login()           : 交互式登录流程
 *   - change_password() : 交互式密码修改流程
 *
 * 存储格式：每行一个用户，用户名和密码用空格分隔
 *   例：admin 123456
 * ====================================================================== */

/**
 * @brief 创建一个新的用户节点
 *
 * 在堆上分配一个 UserNode，并将传入的用户名和密码拷贝进去。
 * 使用 strncpy 进行安全拷贝，防止缓冲区溢出。
 *
 * @param username  用户名字符串（不能为 NULL）
 * @param password  密码字符串（不能为 NULL）
 * @return 成功返回新创建的节点指针；内存分配失败则打印错误并退出程序
 *
 * @warning 如果 malloc 失败，程序会直接 exit(1) 终止。
 *          这是课程设计的简化处理，生产环境应使用更优雅的错误恢复机制。
 */
static UserNode *create_user(const char *username, const char *password)
{
    UserNode *node = (UserNode *)malloc(sizeof(UserNode));
    if (!node) {
        printf("内存分配失败！\n");
        exit(1);
    }
    /* 安全拷贝用户名，strncpy 不会自动加 '\0'，需手动确保 */
    strncpy(node->username, username, MAX_USER - 1);
    node->username[MAX_USER - 1] = '\0';
    /* 安全拷贝密码 */
    strncpy(node->password, password, MAX_PASS - 1);
    node->password[MAX_PASS - 1] = '\0';
    node->next = NULL;
    return node;
}

/**
 * @brief 将用户节点追加到用户链表的尾部
 *
 * 采用尾插法维护链表顺序，保证用户按注册顺序排列。
 * 时间复杂度 O(n)，因为需要遍历到链表末尾。
 *
 * @param username  用户名
 * @param password  密码
 *
 * @note 如果链表为空（g_users == NULL），新节点直接成为头节点。
 *       否则遍历到最后一个节点，将 next 指向新节点。
 */
static void add_user(const char *username, const char *password)
{
    UserNode *node = create_user(username, password);
    if (!g_users) {
        /* 链表为空，新节点成为头节点 */
        g_users = node;
    } else {
        /* 遍历到链表尾部，尾插新节点 */
        UserNode *p = g_users;
        while (p->next) p = p->next;
        p->next = node;
    }
}

/**
 * @brief 按用户名查找用户节点
 *
 * 遍历用户链表，比较每个节点的用户名与目标值。
 * 这是登录验证和密码修改的核心查找函数。
 *
 * @param username  要查找的用户名
 * @return 找到则返回对应节点指针；未找到返回 NULL
 *
 * 时间复杂度: O(n)，n 为用户总数
 * 空间复杂度: O(1)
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

/**
 * @brief 将用户链表数据持久化到文件
 *
 * 遍历整个用户链表，将每个用户的用户名和密码写入文件。
 * 文件格式为文本，每行一个用户，字段用空格分隔。
 *
 * @note 使用 "w" 模式打开文件，每次写入会覆盖旧内容。
 *       这是一种"全量写入"策略，简单可靠但不适合大数据量场景。
 */
static void save_users(void)
{
    FILE *fp = fopen(FILE_USERS, "w");
    if (!fp) return;  /* 文件打开失败则静默返回（可能是权限问题） */
    UserNode *p = g_users;
    while (p) {
        fprintf(fp, "%s %s\n", p->username, p->password);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief 从文件加载用户数据到内存链表
 *
 * 程序启动时调用，从 users.dat 文件中读取所有用户信息，
 * 并重建用户链表。如果文件不存在（首次运行），则静默跳过。
 *
 * @note 使用 fscanf 的格式化读取，%63s 限制读取长度防止溢出。
 *       读取成功后调用 add_user() 将数据追加到链表。
 */
static void load_users(void)
{
    FILE *fp = fopen(FILE_USERS, "r");
    if (!fp) return;  /* 文件不存在（首次运行），静默跳过 */
    char uname[MAX_USER], passwd[MAX_PASS];
    while (fscanf(fp, "%63s %63s", uname, passwd) == 2) {
        add_user(uname, passwd);
    }
    fclose(fp);
}

/**
 * @brief 释放用户链表的所有内存
 *
 * 程序退出前调用，遍历链表逐个释放节点，防止内存泄漏。
 * 释放完成后将头指针置为 NULL，避免悬挂指针。
 *
 * @note 释放顺序：从头到尾逐个释放，使用 tmp 指针保存当前节点，
 *       先移动 p 到下一个节点，再释放 tmp，避免访问已释放的内存。
 */
static void free_users(void)
{
    UserNode *p = g_users;
    while (p) {
        UserNode *tmp = p;     /* 保存当前节点 */
        p = p->next;           /* 移动到下一个节点 */
        free(tmp);             /* 释放当前节点 */
    }
    g_users = NULL;            /* 头指针归零，防止悬挂指针 */
}

/**
 * @brief 交互式用户登录流程
 *
 * 提示用户输入用户名和密码，验证通过后返回成功。
 * 登录界面包含系统标题和分隔线，增强视觉效果。
 *
 * @return  1  - 登录成功
 * @return  0  - 登录失败（用户名或密码错误）
 *
 * @note 在 main() 中最多允许尝试 3 次，超过则退出程序。
 *       使用 scanf 读取输入，限制长度防止缓冲区溢出。
 */
static int login(void)
{
    char username[MAX_USER], password[MAX_PASS];

    /* 打印登录界面标题 */
    print_line('=', 50);
    print_centered("仓 库 管 理 信 息 系 统", 50);
    print_line('=', 50);

    /* 读取用户名 */
    printf("请输入用户名: ");
    if (scanf("%63s", username) != 1) return 0;
    clear_input();

    /* 读取密码 */
    printf("请输入密  码: ");
    if (scanf("%63s", password) != 1) return 0;
    clear_input();

    /* 验证用户名和密码 */
    UserNode *u = find_user(username);
    if (u && strcmp(u->password, password) == 0) {
        printf("\n* 登录成功！欢迎, %s *\n", username);
        return 1;
    }
    printf("\nX 用户名或密码错误！\n");
    return 0;
}

/**
 * @brief 交互式密码修改功能
 *
 * 流程：输入用户名 → 输入旧密码 → 验证 → 输入新密码 → 保存。
 * 修改成功后立即将用户数据写回文件，保证持久化。
 *
 * @note 安全设计：
 *   1. 必须先验证旧密码才能修改，防止未授权修改
 *   2. 使用 strncpy 限制新密码长度，防止缓冲区溢出
 *   3. 修改后立即保存到文件
 */
static void change_password(void)
{
    char username[MAX_USER], old_pass[MAX_PASS], new_pass[MAX_PASS];

    print_line('-', 40);
    printf("        【修改密码】\n");
    print_line('-', 40);

    /* 第一步：读取并验证用户名和旧密码 */
    printf("请输入用户名: ");
    if (scanf("%63s", username) != 1) { clear_input(); return; }
    clear_input();
    printf("请输入旧密码: ");
    if (scanf("%63s", old_pass) != 1) { clear_input(); return; }
    clear_input();

    /* 验证旧密码是否正确 */
    UserNode *u = find_user(username);
    if (!u || strcmp(u->password, old_pass) != 0) {
        printf("X 用户名或旧密码错误！\n");
        return;
    }

    /* 第二步：读取新密码并更新 */
    printf("请输入新密码: ");
    if (scanf("%63s", new_pass) != 1) { clear_input(); return; }
    clear_input();

    /* 更新内存中的密码（安全拷贝） */
    strncpy(u->password, new_pass, MAX_PASS - 1);
    u->password[MAX_PASS - 1] = '\0';

    /* 持久化到文件 */
    save_users();
    printf("* 密码修改成功！*\n");
}


/* ======================== 物资管理模块 ========================
 *
 * 本模块是系统的核心模块，负责仓库物资信息的全生命周期管理。
 *
 * 功能清单：
 *   - create_material()  : 创建物资节点（内存分配 + 字段初始化）
 *   - add_material()     : 添加新物资到链表，自动生成编号
 *   - find_material()    : 按编号查找物资（入库/出库操作的基础）
 *   - save_materials()   : 将物资链表序列化到文件
 *   - load_materials()   : 从文件反序列化物资链表
 *   - free_materials()   : 释放物资链表所有节点的内存
 *   - print_material()   : 格式化打印单条物资信息
 *   - list_materials()   : 以表格形式展示所有物资
 *   - material_add()     : 交互式添加物资
 *   - material_delete()  : 交互式删除物资
 *   - material_modify()  : 交互式修改物资
 *   - material_query()   : 按名称关键字查询物资
 *   - material_menu()    : 物资管理子菜单
 *
 * 存储格式：第一行为自增编号，后续每行一条物资，字段用 "|" 分隔
 *   例：1001|螺丝钉|M6x20|个|5000
 * ====================================================================== */

/**
 * @brief 创建一个新的物资节点
 *
 * 在堆上分配一个 MaterialNode，初始化所有字段。
 * 编号由调用者传入（由 g_next_id 自动生成），其余字段从参数拷贝。
 *
 * @param id     物资编号（系统自增，通常由 add_material 传入）
 * @param name   物资名称
 * @param spec   规格型号
 * @param unit   计量单位
 * @param stock  初始库存量（可以为 0）
 * @return 新创建的物资节点指针；失败则退出程序
 */
static MaterialNode *create_material(int id, const char *name,
    const char *spec, const char *unit, int stock)
{
    MaterialNode *node = (MaterialNode *)malloc(sizeof(MaterialNode));
    if (!node) { printf("内存分配失败！\n"); exit(1); }

    node->id = id;

    /* 安全拷贝各字符串字段，统一加上 '\0' 终止符 */
    strncpy(node->name, name, MAX_NAME - 1);   node->name[MAX_NAME - 1] = '\0';
    strncpy(node->spec, spec, MAX_SPEC - 1);    node->spec[MAX_SPEC - 1] = '\0';
    strncpy(node->unit, unit, MAX_UNIT - 1);    node->unit[MAX_UNIT - 1] = '\0';

    node->stock = stock;
    node->next = NULL;
    return node;
}

/**
 * @brief 添加新物资到物资链表
 *
 * 自动分配编号（g_next_id 递增），创建节点并追加到链表尾部。
 * 返回新物资的编号，方便调用者提示用户。
 *
 * @param name   物资名称
 * @param spec   规格型号
 * @param unit   计量单位
 * @param stock  初始库存量
 * @return 新物资的编号（如 1001、1002...）
 *
 * @note 编号分配策略：使用全局自增计数器 g_next_id，
 *       每次分配后递增，保证唯一性。
 *       即使删除物资，编号也不会被回收，避免编号混乱。
 */
static int add_material(const char *name, const char *spec,
                        const char *unit, int stock)
{
    int id = g_next_id++;
    MaterialNode *node = create_material(id, name, spec, unit, stock);

    if (!g_materials) {
        g_materials = node;
    } else {
        /* 尾插法：遍历到链表末尾 */
        MaterialNode *p = g_materials;
        while (p->next) p = p->next;
        p->next = node;
    }
    return id;
}

/**
 * @brief 按物资编号查找物资节点
 *
 * 遍历物资链表，比较每个节点的 id 与目标值。
 * 这是入库、出库、修改、删除操作的基础查找函数。
 *
 * @param id  要查找的物资编号
 * @return 找到则返回对应节点指针；未找到返回 NULL
 *
 * 时间复杂度: O(n)，n 为物资种类数
 */
static MaterialNode *find_material(int id)
{
    MaterialNode *p = g_materials;
    while (p) {
        if (p->id == id) return p;
        p = p->next;
    }
    return NULL;
}

/**
 * @brief 将物资链表数据持久化到文件
 *
 * 文件格式：
 *   第一行：g_next_id（当前自增编号值，用于恢复编号序列）
 *   后续行：id|name|spec|unit|stock（一条物资一行，字段用 "|" 分隔）
 *
 * @note 第一行保存 g_next_id 非常关键！
 *       如果不保存，程序重启后编号会从 1001 重新开始，
 *       导致新物资与已有物资编号冲突。
 */
static void save_materials(void)
{
    FILE *fp = fopen(FILE_MAT, "w");
    if (!fp) return;

    /* 第一行写入自增编号，保证重启后编号连续 */
    fprintf(fp, "%d\n", g_next_id);

    /* 遍历链表，逐条写入物资信息 */
    MaterialNode *p = g_materials;
    while (p) {
        fprintf(fp, "%d|%s|%s|%s|%d\n",
                p->id, p->name, p->spec, p->unit, p->stock);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief 从文件加载物资数据到内存链表
 *
 * 程序启动时调用，从 materials.dat 文件中恢复物资链表。
 * 第一行读取自增编号值，后续行逐条解析并创建节点。
 *
 * @note 使用 fscanf 的格式化读取：
 *       %d|       读取编号，遇到 "|" 停止
 *       %63[^|]   读取最多 63 个非 "|" 字符（即名称）
 *       %d        读取库存数量
 *       这种格式解析方式简洁高效，但要求文件格式严格匹配。
 */
static void load_materials(void)
{
    FILE *fp = fopen(FILE_MAT, "r");
    if (!fp) return;

    /* 读取第一行：自增编号值 */
    if (fscanf(fp, "%d\n", &g_next_id) != 1) { fclose(fp); return; }

    int id, stock;
    char name[MAX_NAME], spec[MAX_SPEC], unit[MAX_UNIT];

    /* 逐行解析物资数据 */
    while (fscanf(fp, "%d|%63[^|]|%63[^|]|%15[^|]|%d",
                  &id, name, spec, unit, &stock) == 5) {
        MaterialNode *node = create_material(id, name, spec, unit, stock);
        if (!g_materials) {
            g_materials = node;
        } else {
            MaterialNode *p = g_materials;
            while (p->next) p = p->next;
            p->next = node;
        }
    }
    fclose(fp);
}

/**
 * @brief 释放物资链表的所有内存
 *
 * 遍历并释放每个物资节点，防止内存泄漏。
 * 释放完成后头指针置 NULL。
 */
static void free_materials(void)
{
    MaterialNode *p = g_materials;
    while (p) {
        MaterialNode *tmp = p;
        p = p->next;
        free(tmp);
    }
    g_materials = NULL;
}

/**
 * @brief 格式化打印单条物资信息（表格行）
 *
 * @param m  物资节点指针
 *
 * @note 使用 %-Ns 格式实现左对齐定宽输出，保证表格对齐美观。
 *       字段宽度与表头一致：编号6、名称10、规格10、单位6、库存8。
 */
static void print_material(const MaterialNode *m)
{
    printf("| %-6d | %-10s | %-10s | %-6s | %-8d |\n",
           m->id, m->name, m->spec, m->unit, m->stock);
}

/**
 * @brief 以表格形式展示所有物资信息
 *
 * 打印表头 + 分隔线 + 数据行 + 分隔线的完整表格。
 * 如果链表为空，显示"暂无物资信息"提示。
 */
static void list_materials(void)
{
    print_line('-', 56);
    printf("| %-6s | %-10s | %-10s | %-6s | %-8s |\n",
           "编号", "名称", "规格", "单位", "库存");
    print_line('-', 56);

    MaterialNode *p = g_materials;
    if (!p) {
        printf("|           暂无物资信息            |\n");
    }
    while (p) {
        print_material(p);
        p = p->next;
    }
    print_line('-', 56);
}

/**
 * @brief 交互式添加新物资
 *
 * 流程：输入名称 → 规格 → 单位 → 初始库存 → 自动编号并保存。
 * 添加成功后显示新物资的编号，方便用户记录。
 */
static void material_add(void)
{
    char name[MAX_NAME], spec[MAX_SPEC], unit[MAX_UNIT];
    int stock;

    print_line('-', 40);
    printf("        【添加物资】\n");
    print_line('-', 40);

    printf("请输入物资名称: ");
    if (scanf("%63s", name) != 1) { clear_input(); return; }
    clear_input();
    printf("请输入规格型号: ");
    if (scanf("%63s", spec) != 1) { clear_input(); return; }
    clear_input();
    printf("请输入计量单位: ");
    if (scanf("%15s", unit) != 1) { clear_input(); return; }
    clear_input();
    printf("请输入初始库存: ");
    if (scanf("%d", &stock) != 1) { clear_input(); return; }
    clear_input();

    /* 添加到链表并持久化 */
    int id = add_material(name, spec, unit, stock);
    save_materials();
    printf("* 物资添加成功！编号: %d *\n", id);
}

/**
 * @brief 交互式删除物资
 *
 * 根据物资编号从链表中删除对应节点。
 * 需要特殊处理头节点删除的情况（头指针需要更新）。
 *
 * 算法思路：
 *   1. 如果要删除的是头节点，直接更新头指针
 *   2. 否则遍历链表，找到目标节点的前驱节点
 *   3. 将前驱节点的 next 跳过目标节点，指向目标节点的下一个
 *   4. 释放目标节点的内存
 */
static void material_delete(void)
{
    int id;

    print_line('-', 40);
    printf("        【删除物资】\n");
    print_line('-', 40);

    printf("请输入要删除的物资编号: ");
    if (scanf("%d", &id) != 1) { clear_input(); return; }
    clear_input();

    /*
     * 情况一：删除头节点
     * 头节点比较特殊，需要单独处理——直接将头指针指向第二个节点
     */
    if (g_materials && g_materials->id == id) {
        MaterialNode *tmp = g_materials;
        g_materials = g_materials->next;   /* 头指针后移 */
        free(tmp);                          /* 释放原头节点 */
        save_materials();
        printf("* 物资 %d 删除成功！*\n", id);
        return;
    }

    /*
     * 情况二：删除非头节点
     * 使用"前驱指针"法：prev 指向当前节点，检查 prev->next 是否为目标
     * 这样删除时可以直接修改 prev->next，无需额外的"前一个"指针
     */
    MaterialNode *prev = g_materials;
    while (prev && prev->next) {
        if (prev->next->id == id) {
            MaterialNode *tmp = prev->next;    /* 保存要删除的节点 */
            prev->next = tmp->next;            /* 跳过目标节点 */
            free(tmp);                          /* 释放目标节点 */
            save_materials();
            printf("* 物资 %d 删除成功！*\n", id);
            return;
        }
        prev = prev->next;
    }

    /* 遍历完仍未找到 */
    printf("X 未找到编号为 %d 的物资！\n", id);
}

/**
 * @brief 交互式修改物资信息
 *
 * 支持修改物资的名称、规格、单位三个字段。
 * 输入 "0" 表示不修改该字段，保留原值。
 * 库存数量不在这里修改（通过入库/出库操作间接修改）。
 *
 * @note 修改完成后立即持久化到文件。
 */
static void material_modify(void)
{
    int id;

    print_line('-', 40);
    printf("        【修改物资】\n");
    print_line('-', 40);

    printf("请输入要修改的物资编号: ");
    if (scanf("%d", &id) != 1) { clear_input(); return; }
    clear_input();

    MaterialNode *m = find_material(id);
    if (!m) {
        printf("X 未找到编号为 %d 的物资！\n", id);
        return;
    }

    /* 显示当前信息，方便用户确认 */
    printf("当前信息: %s | %s | %s | 库存:%d\n",
           m->name, m->spec, m->unit, m->stock);

    /* 修改名称（输入 0 跳过） */
    printf("请输入新的名称(输入0不修改): ");
    char buf[MAX_NAME];
    if (scanf("%63s", buf) != 1) { clear_input(); return; }
    clear_input();
    if (strcmp(buf, "0") != 0) {
        strncpy(m->name, buf, MAX_NAME - 1);
        m->name[MAX_NAME - 1] = '\0';
    }

    /* 修改规格（输入 0 跳过） */
    printf("请输入新的规格(输入0不修改): ");
    if (scanf("%63s", buf) != 1) { clear_input(); return; }
    clear_input();
    if (strcmp(buf, "0") != 0) {
        strncpy(m->spec, buf, MAX_SPEC - 1);
        m->spec[MAX_SPEC - 1] = '\0';
    }

    /* 修改单位（输入 0 跳过） */
    printf("请输入新的单位(输入0不修改): ");
    if (scanf("%15s", buf) != 1) { clear_input(); return; }
    clear_input();
    if (strcmp(buf, "0") != 0) {
        strncpy(m->unit, buf, MAX_UNIT - 1);
        m->unit[MAX_UNIT - 1] = '\0';
    }

    save_materials();
    printf("* 物资信息修改成功！*\n");
}

/**
 * @brief 按名称关键字模糊查询物资
 *
 * 使用 strstr() 实现子串匹配，支持部分名称搜索。
 * 例如输入"螺丝"可以匹配到"螺丝钉"。
 *
 * @note 查询结果以表格形式展示，并显示匹配总数。
 *       如果没有匹配项，显示"未找到匹配物资"。
 */
static void material_query(void)
{
    char keyword[MAX_NAME];
    int found = 0;

    print_line('-', 40);
    printf("        【查询物资】\n");
    print_line('-', 40);

    printf("请输入物资名称关键字: ");
    if (scanf("%63s", keyword) != 1) { clear_input(); return; }
    clear_input();

    /* 打印表头 */
    print_line('-', 56);
    printf("| %-6s | %-10s | %-10s | %-6s | %-8s |\n",
           "编号", "名称", "规格", "单位", "库存");
    print_line('-', 56);

    /* 遍历链表，逐条匹配 */
    MaterialNode *p = g_materials;
    while (p) {
        if (strstr(p->name, keyword)) {   /* 子串匹配 */
            print_material(p);
            found++;
        }
        p = p->next;
    }

    if (!found) printf("|          未找到匹配物资           |\n");
    print_line('-', 56);
    printf("共找到 %d 条记录\n", found);
}

/**
 * @brief 物资管理子菜单
 *
 * 提供物资的增删改查功能入口，使用无限循环 + switch-case
 * 实现菜单驱动的交互模式。输入 0 返回上级菜单。
 */
static void material_menu(void)
{
    int choice;
    while (1) {
        print_line('*', 50);
        print_centered("物 资 信 息 管 理", 50);
        print_line('*', 50);
        printf("  1. 查看所有物资\n");
        printf("  2. 添加物资\n");
        printf("  3. 删除物资\n");
        printf("  4. 修改物资\n");
        printf("  5. 查询物资\n");
        printf("  0. 返回上级菜单\n");
        print_line('*', 50);
        printf("请选择操作: ");
        if (safe_read_int(&choice) != 0) continue;
        switch (choice) {
            case 1: list_materials();   break;
            case 2: material_add();     break;
            case 3: material_delete();  break;
            case 4: material_modify();  break;
            case 5: material_query();   break;
            case 0: return;             /* 返回上级菜单 */
            default: printf("无效选项，请重新输入！\n");
        }
    }
}


/* ======================== 入库管理模块 ========================
 *
 * 本模块负责物资入库操作和入库记录的管理。
 *
 * 入库操作会同时修改两条链表：
 *   1. 物资链表 —— 对应物资的 stock 字段增加
 *   2. 入库记录链表 —— 新增一条入库记录
 *
 * 数据一致性保证：先修改内存数据，再同时写入两个文件。
 * 虽然不是真正的事务机制，但对于课程设计场景已足够可靠。
 *
 * 存储格式：每行一条记录，字段用 "|" 分隔
 *   例：1001|螺丝钉|2000|2025-03-01
 * ====================================================================== */

/**
 * @brief 创建入库记录节点
 *
 * @param mat_id    对应物资的编号
 * @param name      物资名称（冗余存储，便于直接展示记录）
 * @param quantity  入库数量（必须为正整数）
 * @param date      入库日期字符串
 * @return 新创建的入库记录节点指针
 */
static InRecord *create_in_record(int mat_id, const char *name,
                                  int quantity, const char *date)
{
    InRecord *node = (InRecord *)malloc(sizeof(InRecord));
    if (!node) { printf("内存分配失败！\n"); exit(1); }

    node->mat_id = mat_id;
    strncpy(node->name, name, MAX_NAME - 1);
    node->name[MAX_NAME - 1] = '\0';
    node->quantity = quantity;
    strncpy(node->date, date, MAX_DATE - 1);
    node->date[MAX_DATE - 1] = '\0';
    node->next = NULL;
    return node;
}

/**
 * @brief 将入库记录追加到入库记录链表尾部
 *
 * @param node  要追加的入库记录节点
 *
 * @note 采用尾插法，保证记录按时间顺序排列（先入库的在前）。
 */
static void append_in_record(InRecord *node)
{
    if (!g_inbound) {
        g_inbound = node;
    } else {
        InRecord *p = g_inbound;
        while (p->next) p = p->next;
        p->next = node;
    }
}

/**
 * @brief 将入库记录链表持久化到文件
 *
 * 遍历链表，将每条记录写入 inbound.dat 文件。
 */
static void save_inbound(void)
{
    FILE *fp = fopen(FILE_IN, "w");
    if (!fp) return;
    InRecord *p = g_inbound;
    while (p) {
        fprintf(fp, "%d|%s|%d|%s\n",
                p->mat_id, p->name, p->quantity, p->date);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief 从文件加载入库记录到内存链表
 *
 * 程序启动时调用，从 inbound.dat 恢复入库记录链表。
 */
static void load_inbound(void)
{
    FILE *fp = fopen(FILE_IN, "r");
    if (!fp) return;
    int mat_id, quantity;
    char name[MAX_NAME], date[MAX_DATE];
    while (fscanf(fp, "%d|%63[^|]|%d|%15s",
                  &mat_id, name, &quantity, date) == 4) {
        InRecord *node = create_in_record(mat_id, name, quantity, date);
        append_in_record(node);
    }
    fclose(fp);
}

/**
 * @brief 释放入库记录链表的所有内存
 */
static void free_inbound(void)
{
    InRecord *p = g_inbound;
    while (p) {
        InRecord *tmp = p;
        p = p->next;
        free(tmp);
    }
    g_inbound = NULL;
}

/**
 * @brief 交互式物资入库操作
 *
 * 完整流程：
 *   1. 输入物资编号，查找对应物资
 *   2. 显示物资当前信息（名称、库存）
 *   3. 输入入库数量（必须为正整数）
 *   4. 输入入库日期
 *   5. 更新物资库存（stock += quantity）
 *   6. 创建入库记录并追加到链表
 *   7. 同时保存物资数据和入库记录到文件
 *
 * @note 入库数量必须大于 0，否则提示"数量无效"。
 *       日期格式由用户自行保证（系统不做严格校验）。
 */
static void do_inbound(void)
{
    int id, qty;
    char date[MAX_DATE];

    print_line('-', 40);
    printf("        【物资入库】\n");
    print_line('-', 40);

    /* 步骤 1：查找目标物资 */
    printf("请输入物资编号: ");
    if (scanf("%d", &id) != 1) { clear_input(); return; }
    clear_input();

    MaterialNode *m = find_material(id);
    if (!m) {
        printf("X 未找到编号为 %d 的物资！\n", id);
        return;
    }

    /* 步骤 2：显示当前信息 */
    printf("物资名称: %s, 当前库存: %d\n", m->name, m->stock);

    /* 步骤 3：读取入库数量 */
    printf("请输入入库数量: ");
    if (scanf("%d", &qty) != 1 || qty <= 0) {
        clear_input();
        printf("X 数量无效！\n");
        return;
    }
    clear_input();

    /* 步骤 4：读取入库日期 */
    printf("请输入入库日期(如2025-05-14): ");
    if (scanf("%15s", date) != 1) { clear_input(); return; }
    clear_input();

    /* 步骤 5-7：更新库存、创建记录、持久化 */
    m->stock += qty;
    InRecord *node = create_in_record(id, m->name, qty, date);
    append_in_record(node);
    save_materials();
    save_inbound();

    printf("* 入库成功！%s 当前库存: %d *\n", m->name, m->stock);
}

/**
 * @brief 以表格形式展示所有入库记录
 */
static void list_inbound(void)
{
    print_line('-', 56);
    printf("| %-6s | %-10s | %-8s | %-12s |\n",
           "编号", "名称", "数量", "日期");
    print_line('-', 56);

    InRecord *p = g_inbound;
    if (!p) printf("|           暂无入库记录            |\n");
    while (p) {
        printf("| %-6d | %-10s | %-8d | %-12s |\n",
               p->mat_id, p->name, p->quantity, p->date);
        p = p->next;
    }
    print_line('-', 56);
}

/**
 * @brief 入库管理子菜单
 *
 * 提供物资入库和查看入库记录两个功能入口。
 */
static void inbound_menu(void)
{
    int choice;
    while (1) {
        print_line('*', 50);
        print_centered("入 库 信 息 管 理", 50);
        print_line('*', 50);
        printf("  1. 物资入库\n");
        printf("  2. 查看入库记录\n");
        printf("  0. 返回上级菜单\n");
        print_line('*', 50);
        printf("请选择操作: ");
        if (safe_read_int(&choice) != 0) continue;
        switch (choice) {
            case 1: do_inbound();      break;
            case 2: list_inbound();    break;
            case 0: return;
            default: printf("无效选项，请重新输入！\n");
        }
    }
}


/* ======================== 出库管理模块 ========================
 *
 * 本模块负责物资出库操作和出库记录的管理。
 *
 * 与入库模块对称设计，但增加了库存校验：
 *   - 出库前检查目标物资的库存是否 >= 出库数量
 *   - 库存不足时拒绝出库并提示用户
 *
 * 数据一致性保证：与入库模块相同的"先内存后文件"策略。
 * ====================================================================== */

/**
 * @brief 创建出库记录节点
 *
 * @param mat_id    对应物资的编号
 * @param name      物资名称
 * @param quantity  出库数量（不能超过当前库存）
 * @param date      出库日期字符串
 * @return 新创建的出库记录节点指针
 */
static OutRecord *create_out_record(int mat_id, const char *name,
                                    int quantity, const char *date)
{
    OutRecord *node = (OutRecord *)malloc(sizeof(OutRecord));
    if (!node) { printf("内存分配失败！\n"); exit(1); }

    node->mat_id = mat_id;
    strncpy(node->name, name, MAX_NAME - 1);
    node->name[MAX_NAME - 1] = '\0';
    node->quantity = quantity;
    strncpy(node->date, date, MAX_DATE - 1);
    node->date[MAX_DATE - 1] = '\0';
    node->next = NULL;
    return node;
}

/**
 * @brief 将出库记录追加到出库记录链表尾部
 *
 * @param node  要追加的出库记录节点
 */
static void append_out_record(OutRecord *node)
{
    if (!g_outbound) {
        g_outbound = node;
    } else {
        OutRecord *p = g_outbound;
        while (p->next) p = p->next;
        p->next = node;
    }
}

/**
 * @brief 将出库记录链表持久化到文件
 */
static void save_outbound(void)
{
    FILE *fp = fopen(FILE_OUT, "w");
    if (!fp) return;
    OutRecord *p = g_outbound;
    while (p) {
        fprintf(fp, "%d|%s|%d|%s\n",
                p->mat_id, p->name, p->quantity, p->date);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief 从文件加载出库记录到内存链表
 */
static void load_outbound(void)
{
    FILE *fp = fopen(FILE_OUT, "r");
    if (!fp) return;
    int mat_id, quantity;
    char name[MAX_NAME], date[MAX_DATE];
    while (fscanf(fp, "%d|%63[^|]|%d|%15s",
                  &mat_id, name, &quantity, date) == 4) {
        OutRecord *node = create_out_record(mat_id, name, quantity, date);
        append_out_record(node);
    }
    fclose(fp);
}

/**
 * @brief 释放出库记录链表的所有内存
 */
static void free_outbound(void)
{
    OutRecord *p = g_outbound;
    while (p) {
        OutRecord *tmp = p;
        p = p->next;
        free(tmp);
    }
    g_outbound = NULL;
}

/**
 * @brief 交互式物资出库操作
 *
 * 完整流程：
 *   1. 输入物资编号，查找对应物资
 *   2. 显示物资当前信息
 *   3. 输入出库数量（必须为正整数）
 *   4. 校验库存是否充足（qty <= stock）
 *   5. 输入出库日期
 *   6. 更新物资库存（stock -= quantity）
 *   7. 创建出库记录并追加到链表
 *   8. 同时保存物资数据和出库记录到文件
 *
 * @note 与入库操作的关键区别：步骤 4 的库存校验。
 *       这是仓库管理的基本约束——不能出库超过现有库存的物资。
 */
static void do_outbound(void)
{
    int id, qty;
    char date[MAX_DATE];

    print_line('-', 40);
    printf("        【物资出库】\n");
    print_line('-', 40);

    /* 步骤 1：查找目标物资 */
    printf("请输入物资编号: ");
    if (scanf("%d", &id) != 1) { clear_input(); return; }
    clear_input();

    MaterialNode *m = find_material(id);
    if (!m) {
        printf("X 未找到编号为 %d 的物资！\n", id);
        return;
    }

    /* 步骤 2：显示当前信息 */
    printf("物资名称: %s, 当前库存: %d\n", m->name, m->stock);

    /* 步骤 3：读取出库数量 */
    printf("请输入出库数量: ");
    if (scanf("%d", &qty) != 1 || qty <= 0) {
        clear_input();
        printf("X 数量无效！\n");
        return;
    }
    clear_input();

    /* 步骤 4：库存校验——这是出库操作的关键约束 */
    if (qty > m->stock) {
        printf("X 库存不足！当前库存: %d\n", m->stock);
        return;
    }

    /* 步骤 5：读取出库日期 */
    printf("请输入出库日期(如2025-05-14): ");
    if (scanf("%15s", date) != 1) { clear_input(); return; }
    clear_input();

    /* 步骤 6-8：更新库存、创建记录、持久化 */
    m->stock -= qty;
    OutRecord *node = create_out_record(id, m->name, qty, date);
    append_out_record(node);
    save_materials();
    save_outbound();

    printf("* 出库成功！%s 当前库存: %d *\n", m->name, m->stock);
}

/**
 * @brief 以表格形式展示所有出库记录
 */
static void list_outbound(void)
{
    print_line('-', 56);
    printf("| %-6s | %-10s | %-8s | %-12s |\n",
           "编号", "名称", "数量", "日期");
    print_line('-', 56);

    OutRecord *p = g_outbound;
    if (!p) printf("|           暂无出库记录            |\n");
    while (p) {
        printf("| %-6d | %-10s | %-8d | %-12s |\n",
               p->mat_id, p->name, p->quantity, p->date);
        p = p->next;
    }
    print_line('-', 56);
}

/**
 * @brief 出库管理子菜单
 *
 * 提供物资出库和查看出库记录两个功能入口。
 */
static void outbound_menu(void)
{
    int choice;
    while (1) {
        print_line('*', 50);
        print_centered("出 库 信 息 管 理", 50);
        print_line('*', 50);
        printf("  1. 物资出库\n");
        printf("  2. 查看出库记录\n");
        printf("  0. 返回上级菜单\n");
        print_line('*', 50);
        printf("请选择操作: ");
        if (safe_read_int(&choice) != 0) continue;
        switch (choice) {
            case 1: do_outbound();     break;
            case 2: list_outbound();   break;
            case 0: return;
            default: printf("无效选项，请重新输入！\n");
        }
    }
}


/* ======================== 库存查询模块 ========================
 *
 * 本模块提供库存信息的查询和预警功能。
 *
 * 功能清单：
 *   - stock_overview()  : 库存总览——显示所有物资及其库存总量
 *   - stock_alert()     : 库存预警——找出库存低于指定阈值的物资
 *
 * 库存预警的设计思路：
 *   用户输入一个阈值，系统遍历所有物资，找出 stock <= threshold 的物资。
 *   这对于仓库管理员及时补货非常重要。
 * ====================================================================== */

/**
 * @brief 库存总览
 *
 * 展示所有物资的库存信息，并计算库存总量。
 * 本质上是 list_materials() 的增强版，额外显示汇总数据。
 */
static void stock_overview(void)
{
    print_line('*', 50);
    print_centered("库 存 总 览", 50);
    print_line('*', 50);

    /* 展示物资列表 */
    list_materials();

    /* 计算并显示库存总量 */
    int total = 0;
    MaterialNode *p = g_materials;
    while (p) { total += p->stock; p = p->next; }
    printf("库存总量: %d\n", total);
}

/**
 * @brief 库存预警功能
 *
 * 用户输入一个预警阈值，系统找出所有库存 <= 阈值的物资并展示。
 * 这是仓库管理中的重要功能——帮助管理员识别需要补货的物资。
 *
 * @note 预警逻辑使用 <=（小于等于），即库存恰好等于阈值也会被预警。
 *       如果所有物资库存都充足，显示友好提示。
 */
static void stock_alert(void)
{
    int threshold;
    int found = 0;

    print_line('-', 40);
    printf("        【库存预警】\n");
    print_line('-', 40);

    /* 读取预警阈值 */
    printf("请输入预警阈值: ");
    if (scanf("%d", &threshold) != 1) { clear_input(); return; }
    clear_input();

    /* 打印表头 */
    print_line('-', 56);
    printf("| %-6s | %-10s | %-10s | %-6s | %-8s |\n",
           "编号", "名称", "规格", "单位", "库存");
    print_line('-', 56);

    /* 遍历链表，筛选低库存物资 */
    MaterialNode *p = g_materials;
    while (p) {
        if (p->stock <= threshold) {
            print_material(p);
            found++;
        }
        p = p->next;
    }

    if (!found) printf("|         所有物资库存充足          |\n");
    print_line('-', 56);
    printf("共有 %d 种物资库存低于 %d\n", found, threshold);
}

/**
 * @brief 库存管理子菜单
 *
 * 提供库存总览和库存预警两个功能入口。
 */
static void stock_menu(void)
{
    int choice;
    while (1) {
        print_line('*', 50);
        print_centered("库 存 信 息 管 理", 50);
        print_line('*', 50);
        printf("  1. 库存总览\n");
        printf("  2. 库存预警\n");
        printf("  0. 返回上级菜单\n");
        print_line('*', 50);
        printf("请选择操作: ");
        if (safe_read_int(&choice) != 0) continue;
        switch (choice) {
            case 1: stock_overview();  break;
            case 2: stock_alert();     break;
            case 0: return;
            default: printf("无效选项，请重新输入！\n");
        }
    }
}


/* ======================== 测试数据模块 ========================
 *
 * 本模块在程序首次运行时自动加载示例数据，方便用户快速体验系统功能。
 *
 * 设计思路：
 *   - 通过检测 g_users 是否为空来判断是否为首次运行
 *   - 如果已有用户数据，说明之前运行过，跳过测试数据加载
 *   - 测试数据包含：1 个管理员账户、5 种物资、3 条入库记录、3 条出库记录
 *
 * 为什么需要测试数据？
 *   空系统不利于用户体验——用户需要手动添加数据才能看到系统效果。
 *   预置的示例数据让用户一进入系统就能看到完整的功能展示。
 * ====================================================================== */

/**
 * @brief 加载测试数据
 *
 * 在程序首次运行时自动添加示例数据，包括：
 *   - 默认管理员账户（admin / 123456）
 *   - 5 种示例物资（螺丝钉、钢管、电缆、水泥、油漆）
 *   - 3 条入库记录
 *   - 3 条出库记录
 *
 * @note 如果用户链表不为空（说明之前运行过），则跳过加载。
 *       所有数据添加后立即持久化到文件。
 */
static void load_test_data(void)
{
    /* 检测是否为首次运行：已有用户数据则跳过 */
    if (g_users) return;

    /* --- 添加默认管理员账户 --- */
    add_user("admin", "123456");
    save_users();

    /* --- 添加示例物资 --- */
    add_material("螺丝钉",   "M6x20",   "个", 5000);
    add_material("钢管",     "DN50",    "根", 200);
    add_material("电缆",       "BV2.5",   "米", 3000);
    add_material("水泥",       "P.O425",  "袋", 800);
    add_material("油漆",       "白色",    "桶", 150);
    save_materials();

    /* --- 添加示例入库记录 --- */
    {
        InRecord *r1 = create_in_record(1001, "螺丝钉", 2000, "2025-03-01");
        InRecord *r2 = create_in_record(1002, "钢管",   100,  "2025-03-05");
        InRecord *r3 = create_in_record(1003, "电缆",   1500, "2025-03-10");
        append_in_record(r1);
        append_in_record(r2);
        append_in_record(r3);
    }
    save_inbound();

    /* --- 添加示例出库记录 --- */
    {
        OutRecord *r1 = create_out_record(1001, "螺丝钉", 500,  "2025-04-01");
        OutRecord *r2 = create_out_record(1002, "钢管",   30,   "2025-04-05");
        OutRecord *r3 = create_out_record(1004, "水泥",   200,  "2025-04-10");
        append_out_record(r1);
        append_out_record(r2);
        append_out_record(r3);
    }
    save_outbound();
}


/* ======================== 主控模块 ========================
 *
 * 本模块是程序的"指挥中心"，负责：
 *   1. 显示系统主菜单
 *   2. 根据用户选择调度到各子模块
 *   3. 管理程序的完整生命周期（初始化 → 运行 → 清理）
 *
 * 菜单层级结构：
 *
 *   主菜单
 *   ├── 1. 物资信息管理 → material_menu()
 *   │   ├── 查看所有物资
 *   │   ├── 添加物资
 *   │   ├── 删除物资
 *   │   ├── 修改物资
 *   │   └── 查询物资
 *   ├── 2. 入库信息管理 → inbound_menu()
 *   │   ├── 物资入库
 *   │   └── 查看入库记录
 *   ├── 3. 出库信息管理 → outbound_menu()
 *   │   ├── 物资出库
 *   │   └── 查看出库记录
 *   ├── 4. 库存信息管理 → stock_menu()
 *   │   ├── 库存总览
 *   │   └── 库存预警
 *   ├── 5. 修改密码 → change_password()
 *   └── 0. 退出系统
 * ====================================================================== */

/**
 * @brief 显示系统主菜单
 *
 * 打印系统标题和功能选项列表。
 * 使用等号线框突出主菜单，与子菜单的星号线框区分。
 */
static void show_main_menu(void)
{
    print_line('=', 50);
    print_centered("仓 库 管 理 信 息 系 统", 50);
    print_line('=', 50);
    printf("  1. 物资信息管理\n");
    printf("  2. 入库信息管理\n");
    printf("  3. 出库信息管理\n");
    printf("  4. 库存信息管理\n");
    printf("  5. 修改密码\n");
    printf("  0. 退出系统\n");
    print_line('=', 50);
}

/**
 * @brief 主菜单事件循环
 *
 * 使用无限循环 + switch-case 实现菜单驱动的程序控制。
 * 用户输入 0 时退出循环，返回到 main() 进行资源清理。
 *
 * @note 循环中使用 safe_read_int() 读取输入，
 *       即使用户输入非数字也不会导致程序崩溃。
 */
static void main_loop(void)
{
    int choice;
    while (1) {
        show_main_menu();
        printf("请选择操作: ");
        if (safe_read_int(&choice) != 0) continue;
        switch (choice) {
            case 1: material_menu();   break;   /* 进入物资管理子菜单 */
            case 2: inbound_menu();    break;   /* 进入入库管理子菜单 */
            case 3: outbound_menu();   break;   /* 进入出库管理子菜单 */
            case 4: stock_menu();      break;   /* 进入库存管理子菜单 */
            case 5: change_password(); break;   /* 修改密码 */
            case 0:
                printf("\n感谢使用仓库管理信息系统，再见！\n");
                return;                          /* 退出主循环 */
            default: printf("无效选项，请重新输入！\n");
        }
    }
}


/* ======================== 程序入口 main() ========================
 *
 * main() 函数是整个程序的入口点，负责管理程序的完整生命周期：
 *
 *   阶段一：数据初始化
 *     1. 从四个数据文件加载已有数据到内存链表
 *     2. 如果是首次运行（无用户数据），自动加载测试数据
 *
 *   阶段二：身份验证
 *     3. 提示用户登录，最多允许 3 次尝试
 *     4. 3 次都失败则退出程序
 *
 *   阶段三：业务运行
 *     5. 进入主菜单循环，响应用户操作
 *
 *   阶段四：资源清理
 *     6. 退出时释放所有链表内存，防止内存泄漏
 *     7. 返回 0 表示正常退出
 *
 * @return 0  - 程序正常退出
 * @return 1  - 登录失败，程序被迫退出
 * ====================================================================== */
int main(void)
{
    /*
     * ==================== 阶段一：数据初始化 ====================
     *
     * 从四个持久化文件加载数据。如果文件不存在（首次运行），
     * 各 load 函数会静默跳过，不会报错。
     *
     * 加载顺序很重要：先加载所有数据，再判断是否需要加载测试数据。
     * 因为 load_test_data() 通过检测 g_users 是否为空来判断是否首次运行。
     */
    load_users();
    load_materials();
    load_inbound();
    load_outbound();

    /*
     * 首次运行时自动加载测试数据
     * 如果 g_users 不为空（说明之前运行过），此函数会直接跳过
     */
    load_test_data();

    /*
     * ==================== 阶段二：身份验证 ====================
     *
     * 安全设计：限制登录尝试次数，防止暴力破解。
     * 最多允许 3 次尝试，每次失败后显示剩余次数。
     * 3 次都失败则打印错误信息并返回非零退出码。
     */
    int attempts = 0;       /* 已尝试次数 */
    int logged_in = 0;      /* 登录成功标志：0=未登录, 1=已登录 */
    while (attempts < 3) {
        if (login()) { logged_in = 1; break; }
        attempts++;
        if (attempts < 3)
            printf("还剩 %d 次机会\n", 3 - attempts);
    }
    if (!logged_in) {
        printf("登录失败次数过多，程序退出。\n");
        return 1;
    }

    /*
     * ==================== 阶段三：业务运行 ====================
     *
     * 进入主菜单循环，程序在此处持续运行直到用户选择退出。
     * main_loop() 内部是无限循环，只有用户输入 0 时才会返回。
     */
    main_loop();

    /*
     * ==================== 阶段四：资源清理 ====================
     *
     * 释放所有链表占用的堆内存。虽然程序退出时操作系统会回收所有内存，
     * 但显式释放是一个良好的编程习惯：
     *   1. 避免内存泄漏检测工具（如 Valgrind）报错
     *   2. 如果将来代码被重构为可重入的库函数，显式释放是必须的
     *   3. 体现对资源管理的重视
     */
    free_users();
    free_materials();
    free_inbound();
    free_outbound();

    return 0;   /* 程序正常退出 */
}
