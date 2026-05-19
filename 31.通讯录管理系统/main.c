/*
 *  ██████╗ ██████╗ ███╗   ██╗████████╗ █████╗  ██████╗████████╗
 * ██╔════╝██╔═══██╗████╗  ██║╚══██╔══╝██╔══██╗██╔════╝╚══██╔══╝
 * ██║     ██║   ██║██╔██╗ ██║   ██║   ███████║██║        ██║
 * ██║     ██║   ██║██║╚██╗██║   ██║   ██╔══██║██║        ██║
 * ╚██████╗╚██████╔╝██║ ╚████║   ██║   ██║  ██║╚██████╗   ██║
 *  ╚═════╝ ╚═════╝ ╚═╝  ╚═══╝   ╚═╝   ╚═╝  ╚═╝ ╚═════╝   ╚═╝
 *
 * ╔══════════════════════════════════════════════════════════════════════════╗
 * ║                        通 讯 录 管 理 系 统                             ║
 * ║                     Contact Management System                          ║
 * ╠══════════════════════════════════════════════════════════════════════════╣
 * ║  项目名称：通讯录管理系统（C语言课程设计 Project #31）                   ║
 * ║  功能概述：基于单链表实现的终端通讯录管理系统，支持联系人与分组的        ║
 * ║           完整 CRUD 操作，通过文件 I/O 实现数据持久化。                  ║
 * ║                                                                        ║
 * ║  核心特性：                                                            ║
 * ║    [1] 联系人增删改查（姓名/电话/邮箱/分组/地址）                       ║
 * ║    [2] 分组管理（独立 CRUD，与联系人逻辑关联）                          ║
 * ║    [3] 文件持久化（contacts.dat / groups.dat，管道符分隔）              ║
 * ║    [4] 登录验证（3 次重试，硬编码凭据）                                 ║
 * ║    [5] 模糊查询（strstr 子串匹配）                                     ║
 * ║    [6] 内置测试数据（5 分组 + 20 联系人）                               ║
 * ║    [7] 统计汇总（各分组人数分布）                                       ║
 * ║                                                                        ║
 * ║  数据结构：                                                            ║
 * ║    Contact —— 联系人单链表节点（姓名/电话/邮箱/分组/地址 + next指针）   ║
 * ║    Group   —— 分组单链表节点（分组名/描述 + next指针）                  ║
 * ║    两条独立链表通过 group 字段名进行逻辑关联                            ║
 * ║                                                                        ║
 * ║  编译方式：                                                            ║
 * ║    gcc -std=c99 -Wall -Wextra -Wpedantic -o main main.c               ║
 * ║                                                                        ║
 * ║  数据文件格式：                                                        ║
 * ║    contacts.dat: 姓名|电话|邮箱|分组|地址 （每行一条）                  ║
 * ║    groups.dat:   分组名|描述              （每行一条）                  ║
 * ║                                                                        ║
 * ║  作者：惠俊卓║
 * ║  日期：2026年5月                                                       ║
 * ╚══════════════════════════════════════════════════════════════════════════╝
 *
 * ======================== 模块架构总览 ========================
 *
 *  本程序采用模块化设计，各模块职责清晰、边界分明：
 *
 *  ┌─────────────────────┬──────────────────────────────────────────┐
 *  │ 模块                 │ 职责                                     │
 *  ├─────────────────────┼──────────────────────────────────────────┤
 *  │ 常量/结构定义        │ 数据结构与编译期常量定义                  │
 *  │ 工具函数             │ UI 格式化、安全输入、屏幕暂停             │
 *  │ 联系人链表操作       │ 节点创建、尾插、遍历释放                  │
 *  │ 分组链表操作         │ 节点创建、尾插、查找、释放                │
 *  │ 文件读写             │ 联系人/分组的序列化与反序列化             │
 *  │ 登录系统             │ 用户名密码验证（硬编码凭据）              │
 *  │ 测试数据初始化       │ 预置 5 分组 + 20 联系人                  │
 *  │ 联系人业务逻辑       │ 显示、添加、删除、修改、查询              │
 *  │ 分组业务逻辑         │ 显示、添加、删除、修改                    │
 *  │ 统计/菜单/主函数     │ 入口与程序生命周期管理                    │
 *  └─────────────────────┴──────────────────────────────────────────┘
 *
 *  程序执行流程：
 *  main() → 加载数据 → 首次运行检测 → 登录验证 → 主菜单循环 → 退出清理
 *
 * ================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ╔═══════════════════════════════════════════════════════════════════╗
 * ║             模块一：常量定义与数据结构                             ║
 * ╠═══════════════════════════════════════════════════════════════════╣
 * ║                                                                   ║
 * ║  设计思路：                                                        ║
 * ║  · 缓冲区大小通过宏定义集中管理，便于统一调整字段长度上限          ║
 * ║  · 文件路径宏避免硬编码散落在业务逻辑中                            ║
 * ║  · 采用单链表而非数组，因为通讯录数据量动态变化，链表的插入/删除   ║
 * ║    操作时间复杂度更优（数组需要移动元素），且无需预分配固定大小     ║
 * ║  · 每个节点使用固定大小的字符数组存储字段，而非 char*，原因是：    ║
 * ║    (a) 简化内存管理，避免频繁 malloc/free                          ║
 * ║    (b) 序列化/反序列化更直接                                       ║
 * ║    (c) 课程项目中数据量有限，空间浪费可接受                        ║
 * ║                                                                   ║
 * ╚═══════════════════════════════════════════════════════════════════╝
 */

/*--- 缓冲区大小常量（均含 '\0' 终止符空间） ---*/
#define MAX_NAME     32      /* 姓名字段最大长度   */
#define MAX_PHONE    20      /* 电话字段最大长度   */
#define MAX_EMAIL    48      /* 邮箱字段最大长度   */
#define MAX_GROUP    24      /* 分组名字段最大长度 */
#define MAX_ADDR     64      /* 地址字段最大长度   */

/*--- 文件路径常量 ---*/
#define DATA_FILE    "contacts.dat"   /* 联系人数据文件 */
#define GROUP_FILE   "groups.dat"     /* 分组数据文件   */

/*--- UI 相关常量 ---*/
#define LINE_LEN     80               /* 终端分隔线字符数 */

/*
 * ======================== 联系人节点结构体 ========================
 *
 * struct Contact —— 通讯录中每一位联系人的数据载体
 *
 * 采用单链表结构，每个节点存储一条联系人的完整信息。
 * 通过 next 指针将所有节点串联成链表，形成联系人列表。
 *
 * 内存分配策略：
 *   使用 calloc 分配（而非 malloc），保证所有字段零初始化为 '\0'，
 *   这样即使 strncpy 未写满缓冲区，字符串也能正确终止。
 *
 * 字段说明：
 *   name[32]    —— 联系人姓名（UTF-8 中文最多约 10 个汉字）
 *   phone[20]   —— 电话号码（含国际区号时最长 15 位 + 分隔符）
 *   email[48]   —— 电子邮箱地址
 *   group[24]   —— 所属分组名称（与 Group 链表的 name 字段关联）
 *   address[64] —— 联系地址（含省市区详细地址）
 *   *next       —— 指向链表中下一个联系人节点，尾节点为 NULL
 */
typedef struct Contact {
    char name[MAX_NAME];        /* 姓名           */
    char phone[MAX_PHONE];      /* 电话           */
    char email[MAX_EMAIL];      /* 邮箱           */
    char group[MAX_GROUP];      /* 所属分组       */
    char address[MAX_ADDR];     /* 地址           */
    struct Contact *next;       /* 链表后继指针   */
} Contact;

/*
 * ======================== 分组节点结构体 ========================
 *
 * struct Group —— 联系人分组的元数据载体
 *
 * 分组与联系人之间是"一对多"的逻辑关系，通过联系人的 group 字段名
 * 与分组的 name 字段进行字符串匹配关联。这种松耦合设计使得：
 *   (a) 分组和联系人的增删改查可以独立进行
 *   (b) 不需要维护额外的外键或指针关系
 *   (c) 代价是查询某分组下所有联系人时需要遍历（O(n)）
 *
 * 字段说明：
 *   name[24]  —— 分组名称（如"家人"、"同事"等，需全局唯一）
 *   desc[64]  —— 分组描述信息
 *   *next     —— 指向链表中下一个分组节点
 */
typedef struct Group {
    char name[MAX_GROUP];       /* 分组名称       */
    char desc[MAX_ADDR];        /* 分组描述       */
    struct Group *next;         /* 链表后继指针   */
} Group;

/*
 * ======================== 全局链表头指针 ========================
 *
 * 使用 static 限定作用域为本文件（内部链接），防止外部模块意外访问。
 * 程序运行期间，这两根指针是访问所有联系人和分组数据的唯一入口。
 * 所有增删改查操作都通过这两个头指针展开。
 */
static Contact *g_contacts = NULL;    /* 联系人链表头指针 */
static Group   *g_groups   = NULL;    /* 分组链表头指针   */


/* ╔═══════════════════════════════════════════════════════════════════╗
 * ║                   模块二：工具函数                                 ║
 * ╠═══════════════════════════════════════════════════════════════════╣
 * ║                                                                   ║
 * ║  本模块封装了终端 UI 相关的基础工具函数，包括：                    ║
 * ║  · 分隔线打印 —— 用于视觉分区，提升界面可读性                    ║
 * ║  · 标题栏打印 —— 居中对齐的模块标题，统一界面风格                ║
 * ║  · 安全输入   —— 封装 fgets 并自动剥离换行符                     ║
 * ║  · 屏幕暂停   —— 等待用户确认后继续，避免信息刷屏                ║
 * ║                                                                   ║
 * ║  设计原则：所有 UI 辅助功能集中于此，业务逻辑模块不直接操作终端。 ║
 * ╚═══════════════════════════════════════════════════════════════════╝
 */

/**
 * @brief 用指定字符打印一整行分隔线
 *
 * @param ch  用于填充的字符，通常为 '='（主分隔线）或 '-'（子分隔线）
 *
 * 功能：在终端输出一行由 80 个相同字符组成的视觉分隔线，
 *       用于区分不同的 UI 区域，增强界面的层次感和可读性。
 */
static void print_line(char ch)
{
    int i;
    for (i = 0; i < LINE_LEN; i++) putchar(ch);
    putchar('\n');
}

/**
 * @brief 打印居中对齐的标题栏
 *
 * @param title  标题字符串（支持 UTF-8 中文，但列宽计算按字节数，
 *               中文字符会被近似处理，居中效果可能略有偏差）
 *
 * 输出格式示例：
 *   ================================...================================
 *                              通 讯 录 管 理 系 统
 *   ================================...================================
 *
 * 实现细节：
 *   通过 (LINE_LEN - strlen(title)) / 2 计算左侧填充空格数，
 *   实现视觉上的居中效果。注意 UTF-8 中文字符占 3 字节但显示占 2 列，
 *   所以居中是近似的，但在终端中视觉效果通常可接受。
 */
static void print_title(const char *title)
{
    int len = (int)strlen(title);
    int pad = (LINE_LEN - len) / 2;
    int i;
    print_line('=');
    for (i = 0; i < pad; i++) putchar(' ');
    printf("%s\n", title);
    print_line('=');
}

/**
 * @brief 安全读取一行用户输入并去除末尾换行符
 *
 * @param[out] buf   存储输入结果的缓冲区（调用者负责分配）
 * @param[in]  size  缓冲区大小（含 '\0' 终止符空间）
 *
 * 实现策略：
 *   1. 使用 fgets 替代 gets/scanf("%s")，避免缓冲区溢出
 *   2. fgets 会将用户按下的 Enter 键（'\n'）也读入缓冲区
 *   3. 本函数自动剥离这个尾部 '\n'，让调用者拿到干净的字符串
 *   4. 剥离后字符串以 '\0' 正确终止
 *
 * 安全性：
 *   · 最多读取 size-1 个字符（为 '\0' 预留空间）
 *   · 不会发生缓冲区溢出
 *   · 输入超长时多余字符留在 stdin，下次读取时消费
 */
static void safe_input(char *buf, int size)
{
    if (fgets(buf, size, stdin) != NULL) {
        int len = (int)strlen(buf);
        /* 剥离 fgets 残留的换行符 */
        if (len > 0 && buf[len - 1] == '\n')
            buf[len - 1] = '\0';
    }
}

/**
 * @brief 暂停程序执行，等待用户按 Enter 继续
 *
 * 作用：
 *   在每个操作完成后暂停，让用户有时间阅读输出结果，
 *   按 Enter 后才显示下一个菜单。避免信息快速滚动被忽略。
 *
 * 实现细节：
 *   1. 先 fflush(stdout) 确保提示文字立即显示（防止缓冲延迟）
 *   2. 逐字符消费 stdin 中的残留输入，直到遇到换行或 EOF
 *   3. 这种方式能正确处理用户之前操作留下的多余输入
 */
static void pause_screen(void)
{
    printf("\n按 Enter 键继续...");
    fflush(stdout);
    {
        int c;
        while ((c = getchar()) != '\n' && c != EOF)
            ;   /* 逐字符消费，直到行尾或输入结束 */
    }
}


/* ╔═══════════════════════════════════════════════════════════════════╗
 * ║               模块三：联系人链表操作                               ║
 * ╠═══════════════════════════════════════════════════════════════════╣
 * ║                                                                   ║
 * ║  本模块是联系人数据的底层存储引擎，提供三个核心操作：              ║
 * ║                                                                   ║
 * ║  [1] create_contact()  —— 创建节点（堆分配 + 字段安全拷贝）       ║
 * ║  [2] add_contact_to_list() —— 尾插法插入链表                     ║
 * ║  [3] free_all_contacts()   —— 遍历释放整条链表                   ║
 * ║                                                                   ║
 * ║  所有上层业务逻辑（增删改查）均通过这三个函数操作链表，            ║
 * ║  实现了数据访问层与业务逻辑层的解耦。                              ║
 * ║                                                                   ║
 * ║  时间复杂度：                                                      ║
 * ║  · 创建节点：O(1)                                                 ║
 * ║  · 尾部插入：O(n) —— 需要遍历到链表末尾                          ║
 * ║  · 释放全部：O(n)                                                 ║
 * ║  （n 为当前链表中的节点数量）                                      ║
 * ╚═══════════════════════════════════════════════════════════════════╝
 */

/**
 * @brief 创建一个新的联系人节点
 *
 * @param[in] name   联系人姓名（非空字符串）
 * @param[in] phone  电话号码
 * @param[in] email  电子邮箱
 * @param[in] group  所属分组名（应与某个 Group 节点的 name 匹配）
 * @param[in] addr   联系地址
 *
 * @return 成功：返回新分配的 Contact 指针
 *         失败：返回 NULL（内存不足时）
 *
 * 内存管理策略：
 *   使用 calloc（而非 malloc）分配内存，calloc 会将分配的内存区域
 *   全部清零。这确保了所有字符数组字段初始为全 '\0'，即使后续
 *   strncpy 因源字符串过长而未写入终止符，字段仍能以 '\0' 正确终止。
 *
 * 字段拷贝策略：
 *   每个字段使用 strncpy 拷贝，拷贝长度限制为 MAX_xxx - 1，
 *   拷贝后手动在末尾补 '\0'。这是防御性编程的经典模式：
 *   即使源字符串恰好填满缓冲区，也能保证字符串正确终止。
 */
static Contact *create_contact(const char *name, const char *phone,
                               const char *email, const char *group,
                               const char *addr)
{
    Contact *c = (Contact *)calloc(1, sizeof(Contact));
    if (!c) { printf("内存分配失败！\n"); return NULL; }

    /*--- 安全拷贝各字段，每个字段末尾强制补 '\0' ---*/
    strncpy(c->name,    name,  MAX_NAME  - 1);
    c->name[MAX_NAME - 1]    = '\0';
    strncpy(c->phone,   phone, MAX_PHONE - 1);
    c->phone[MAX_PHONE - 1]  = '\0';
    strncpy(c->email,   email, MAX_EMAIL - 1);
    c->email[MAX_EMAIL - 1]  = '\0';
    strncpy(c->group,   group, MAX_GROUP - 1);
    c->group[MAX_GROUP - 1]  = '\0';
    strncpy(c->address, addr,  MAX_ADDR  - 1);
    c->address[MAX_ADDR - 1]  = '\0';

    c->next = NULL;
    return c;
}

/**
 * @brief 将联系人节点追加到全局链表 g_contacts 的尾部
 *
 * @param[in] c  待插入的联系人节点（其 next 字段会被隐式设为 NULL）
 *
 * 插入算法（尾插法）：
 *   步骤 1：检查链表是否为空（g_contacts == NULL）
 *           → 若为空，直接将新节点设为头节点
 *   步骤 2：链表非空时，从头遍历到最后一个节点
 *           → 将最后一个节点的 next 指向新节点
 *   步骤 3：新节点的 next 已在 create_contact 中置 NULL
 *
 * 为什么用尾插法而非头插法：
 *   尾插法保持了数据的插入顺序，显示联系人时按添加先后排列，
 *   符合用户直觉。头插法虽然 O(1) 但会逆序，对用户不友好。
 *
 * 时间复杂度：O(n)，n 为链表当前长度
 */
static void add_contact_to_list(Contact *c)
{
    if (!g_contacts) {
        /*--- 链表为空，新节点成为头节点 ---*/
        g_contacts = c;
    } else {
        /*--- 链表非空，遍历至尾部追加 ---*/
        Contact *p = g_contacts;
        while (p->next) p = p->next;
        p->next = c;
    }
}

/**
 * @brief 释放全部联系人链表内存并重置头指针
 *
 * 释放算法：
 *   使用"双指针前进法"安全遍历并释放：
 *   步骤 1：p 指向当前节点，tmp 暂存 p
 *   步骤 2：p 前进到下一个节点（p = p->next）
 *   步骤 3：释放 tmp 指向的节点
 *   步骤 4：重复直到 p 为 NULL
 *   步骤 5：将 g_contacts 重置为 NULL
 *
 * 调用时机：
 *   · 程序正常退出时（main 函数末尾）
 *   · 重新加载数据前（清除旧数据）
 *   · 首次运行检测到需要加载测试数据时
 */
static void free_all_contacts(void)
{
    Contact *p = g_contacts;
    while (p) {
        Contact *tmp = p;
        p = p->next;
        free(tmp);
    }
    g_contacts = NULL;
}


/* ╔═══════════════════════════════════════════════════════════════════╗
 * ║                模块四：分组链表操作                                ║
 * ╠═══════════════════════════════════════════════════════════════════╣
 * ║                                                                   ║
 * ║  本模块与"联系人链表操作"模块对称，管理分组元数据的链表。          ║
 * ║  分组是联系人的逻辑分类维度，一个分组下可以有多个联系人。          ║
 * ║                                                                   ║
 * ║  提供的操作：                                                      ║
 * ║  · create_group()      —— 创建分组节点                           ║
 * ║  · add_group_to_list() —— 尾插法插入分组链表                     ║
 * ║  · free_all_groups()   —— 释放全部分组节点                       ║
 * ║  · group_exists()      —— 按名称查找分组（存在性检查）           ║
 * ║  · get_group_count()   —— 统计分组总数                           ║
 * ║                                                                   ║
 * ║  group_exists() 和 get_group_count() 是辅助查询函数，             ║
 * ║  供业务逻辑层在添加分组（防重复）和统计展示时调用。               ║
 * ╚═══════════════════════════════════════════════════════════════════╝
 */

/**
 * @brief 创建一个新的分组节点
 *
 * @param[in] name  分组名称（应全局唯一，业务层负责去重检查）
 * @param[in] desc  分组的描述信息
 *
 * @return 成功：返回新分配的 Group 指针
 *         失败：返回 NULL（内存不足时）
 *
 * 实现逻辑与 create_contact 完全对称：
 *   calloc 零初始化 → strncpy 安全拷贝 → 手动补 '\0'
 */
static Group *create_group(const char *name, const char *desc)
{
    Group *g = (Group *)calloc(1, sizeof(Group));
    if (!g) { printf("内存分配失败！\n"); return NULL; }

    strncpy(g->name, name, MAX_GROUP - 1);
    g->name[MAX_GROUP - 1] = '\0';
    strncpy(g->desc, desc, MAX_ADDR  - 1);
    g->desc[MAX_ADDR - 1]  = '\0';

    g->next = NULL;
    return g;
}

/**
 * @brief 将分组节点追加到全局链表 g_groups 的尾部
 *
 * @param[in] g  待插入的分组节点
 *
 * 采用尾插法，保持分组的创建顺序。
 * 算法逻辑与 add_contact_to_list() 完全一致。
 */
static void add_group_to_list(Group *g)
{
    if (!g_groups) {
        g_groups = g;
    } else {
        Group *p = g_groups;
        while (p->next) p = p->next;
        p->next = g;
    }
}

/**
 * @brief 释放全部分组链表内存并重置头指针
 *
 * 使用"双指针前进法"遍历释放，与 free_all_contacts() 同一模式。
 */
static void free_all_groups(void)
{
    Group *p = g_groups;
    while (p) {
        Group *tmp = p;
        p = p->next;
        free(tmp);
    }
    g_groups = NULL;
}

/**
 * @brief 检查指定名称的分组是否已存在
 *
 * @param[in] name  要查找的分组名
 *
 * @return 存在返回 1（true），不存在返回 0（false）
 *
 * 算法：线性遍历分组链表，逐节点 strcmp 比较名称字段。
 * 时间复杂度：O(m)，m 为分组数量。
 *
 * 用途：
 *   · 添加分组前的重复性检查（add_group 中调用）
 *   · 按组名查询联系人时的前置校验（search_by_group 中调用）
 */
static int group_exists(const char *name)
{
    Group *p = g_groups;
    while (p) {
        if (strcmp(p->name, name) == 0) return 1;
        p = p->next;
    }
    return 0;
}

/**
 * @brief 获取当前分组总数
 *
 * @return 分组链表中的节点数量
 *
 * 算法：线性遍历计数。时间复杂度：O(m)。
 * 用于统计信息展示模块。
 */
static int get_group_count(void)
{
    int count = 0;
    Group *p = g_groups;
    while (p) { count++; p = p->next; }
    return count;
}


/* ╔═══════════════════════════════════════════════════════════════════╗
 * ║            模块五：文件读写（数据持久化）                          ║
 * ╠═══════════════════════════════════════════════════════════════════╣
 * ║                                                                   ║
 * ║  序列化策略：                                                      ║
 * ║  · 采用纯文本格式，便于人工阅读和调试                              ║
 * ║  · 字段之间使用管道符 '|' 分隔（选择 '|' 而非 ',' 是因为地址      ║
 * ║    字段中可能包含逗号，而 '|' 在中文地址中极少出现）              ║
 * ║  · 每条记录独占一行，便于逐行解析                                  ║
 * ║                                                                   ║
 * ║  容错设计：                                                        ║
 * ║  · 文件不存在时静默返回（首次运行场景）                            ║
 * ║  · 格式不匹配的行（字段数不对）会被静默跳过                        ║
 * ║  · 部分损坏数据不会影响其余记录的加载                              ║
 * ║                                                                   ║
 * ║  持久化时机：                                                      ║
 * ║  · 每次增删改操作后自动触发全量写入                                ║
 * ║  · 退出程序时主动保存                                              ║
 * ║  · 这种"写穿"策略确保数据一致性，代价是频繁的磁盘 I/O            ║
 * ║    （对于课程项目的数据量完全可以接受）                            ║
 * ╚═══════════════════════════════════════════════════════════════════╝
 */

/**
 * @brief 将全部联系人序列化写入 contacts.dat 文件
 *
 * 写入格式：每行一条联系人，字段以 '|' 分隔
 *   示例：张三|13800000001|zhangsan@qq.com|家人|北京市朝阳区
 *
 * 行为：
 *   · 以 "w" 模式打开文件（不存在则创建，已存在则清空重写）
 *   · 遍历链表逐条写入
 *   · 文件打开失败时打印错误并返回（不崩溃）
 */
static void save_contacts(void)
{
    FILE *fp = fopen(DATA_FILE, "w");
    Contact *p = g_contacts;
    if (!fp) {
        printf("无法打开文件 %s 进行写入！\n", DATA_FILE);
        return;
    }
    while (p) {
        fprintf(fp, "%s|%s|%s|%s|%s\n",
                p->name, p->phone, p->email, p->group, p->address);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief 从 contacts.dat 文件反序列化加载联系人数据
 *
 * 解析策略：
 *   · 逐行读取文件内容到 line 缓冲区
 *   · 使用 sscanf 的扫描集（%[^|]）按 '|' 分隔符提取 5 个字段
 *   · 字段宽度限制：%31[^|] 等，防止缓冲区溢出
 *   · sscanf 返回值必须恰好为 5，否则跳过该行（格式异常容错）
 *
 * 安全性：
 *   · sscanf 中的 %31[^|] 格式限制了最大读取长度
 *   · 创建节点时还有 strncpy 的二次保护
 *   · 双重防护确保即使数据文件被恶意篡改也不会溢出
 *
 * 行为：
 *   · 文件不存在时静默返回（return），不报错
 *   · 这是首次运行时的正常场景——此时会由测试数据模块接管
 */
static void load_contacts(void)
{
    char line[256];
    FILE *fp = fopen(DATA_FILE, "r");
    if (!fp) return;  /* 首次运行或文件不存在，静默跳过 */

    while (fgets(line, sizeof(line), fp)) {
        char name[MAX_NAME], phone[MAX_PHONE], email[MAX_EMAIL];
        char group[MAX_GROUP], addr[MAX_ADDR];
        /*--- sscanf 返回成功匹配的字段数，必须恰好为 5 ---*/
        if (sscanf(line, "%31[^|]|%19[^|]|%47[^|]|%23[^|]|%63[^\n]",
                   name, phone, email, group, addr) == 5) {
            Contact *c = create_contact(name, phone, email, group, addr);
            if (c) add_contact_to_list(c);
        }
    }
    fclose(fp);
}

/**
 * @brief 将全部分组序列化写入 groups.dat 文件
 *
 * 写入格式：每行一条分组
 *   示例：家人|家庭成员
 */
static void save_groups(void)
{
    FILE *fp = fopen(GROUP_FILE, "w");
    Group *p = g_groups;
    if (!fp) {
        printf("无法打开文件 %s 进行写入！\n", GROUP_FILE);
        return;
    }
    while (p) {
        fprintf(fp, "%s|%s\n", p->name, p->desc);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief 从 groups.dat 文件反序列化加载分组数据
 *
 * 解析逻辑与 load_contacts 对称：
 *   · 逐行读取 → sscanf 按 '|' 分隔 → 字段数校验 → 创建节点
 *   · 格式不匹配的行静默跳过
 *   · 文件不存在时静默返回
 */
static void load_groups(void)
{
    char line[128];
    FILE *fp = fopen(GROUP_FILE, "r");
    if (!fp) return;

    while (fgets(line, sizeof(line), fp)) {
        char name[MAX_GROUP], desc[MAX_ADDR];
        if (sscanf(line, "%23[^|]|%63[^\n]", name, desc) == 2) {
            Group *g = create_group(name, desc);
            if (g) add_group_to_list(g);
        }
    }
    fclose(fp);
}


/* ╔═══════════════════════════════════════════════════════════════════╗
 * ║                    模块六：登录系统                                ║
 * ╠═══════════════════════════════════════════════════════════════════╣
 * ║                                                                   ║
 * ║  实现一个简单的用户名/密码验证机制。                               ║
 * ║                                                                   ║
 * ║  安全说明（仅限课程项目场景）：                                    ║
 * ║  · 凭据硬编码为 admin/123456，生产环境绝不可这样做                ║
 * ║  · 密码明文比对，无加密或哈希处理                                 ║
 * ║  · 无暴力破解防护（仅限制 3 次尝试）                              ║
 * ║  · 生产环境应替换为：哈希存储 + 加盐 + 速率限制                   ║
 * ║                                                                   ║
 * ║  重试机制：允许最多 3 次登录尝试，超过后程序直接退出。            ║
 * ╚═══════════════════════════════════════════════════════════════════╝
 */

/**
 * @brief 用户登录验证
 *
 * @return 登录成功返回 1，登录失败（3 次用尽）返回 0
 *
 * 交互流程：
 *   1. 显示登录界面标题
 *   2. 循环最多 3 次：
 *      a. 提示输入用户名
 *      b. 提示输入密码
 *      c. 与硬编码凭据比较（strcmp 严格匹配）
 *      d. 匹配成功 → 返回 1
 *      e. 匹配失败 → 显示剩余次数，继续循环
 *   3. 3 次均失败 → 打印错误信息，返回 0
 */
static int login(void)
{
    char user[MAX_NAME], pass[MAX_NAME];
    int attempts;

    print_title("通 讯 录 管 理 系 统 — 登 录");

    for (attempts = 3; attempts > 0; attempts--) {
        printf("  用户名: ");
        safe_input(user, MAX_NAME);
        printf("  密  码: ");
        safe_input(pass, MAX_NAME);

        /*--- 硬编码凭据比对（仅限教学演示） ---*/
        if (strcmp(user, "admin") == 0 && strcmp(pass, "123456") == 0) {
            printf("\n  ** 登录成功！欢迎使用通讯录管理系统 **\n");
            return 1;
        }
        printf("  用户名或密码错误，剩余 %d 次尝试机会。\n\n", attempts - 1);
    }
    printf("  登录失败次数过多，程序退出。\n");
    return 0;
}


/* ╔═══════════════════════════════════════════════════════════════════╗
 * ║               模块七：测试数据初始化                               ║
 * ╠═══════════════════════════════════════════════════════════════════╣
 * ║                                                                   ║
 * ║  本模块提供"开箱即用"的体验：首次运行时自动填充测试数据。         ║
 * ║                                                                   ║
 * ║  测试数据规模：                                                    ║
 * ║  · 5 个分组：家人、朋友、同事、同学、商业                         ║
 * ║  · 20 个联系人：均匀分配至 5 个分组（每组 4 人）                  ║
 * ║  · 覆盖全国主要城市的地址信息                                     ║
 * ║                                                                   ║
 * ║  触发条件：当 contacts.dat 和 groups.dat 均不存在或为空时          ║
 * ║  加载后立即写入文件，后续启动从文件读取，不会重复生成。           ║
 * ╚═══════════════════════════════════════════════════════════════════╝
 */

/**
 * @brief 加载内置测试数据并持久化到文件
 *
 * 数据结构：
 *   · gname/gdesc —— 5 个分组的名称和描述
 *   · cname/cphone/cemail/cgroup/caddr —— 20 个联系人的各字段
 *   · 使用 const char* 数组声明，数据存储在只读段（.rodata）
 *
 * 分组分配策略：
 *   每 4 个联系人为一组，循环分配至 5 个分组，
 *   确保每个分组至少有 4 个联系人，便于测试分组查询功能。
 *
 * 执行完成后立即调用 save_contacts() 和 save_groups()，
 * 将数据写入磁盘文件。下次启动时 load_contacts() 和
 * load_groups() 会从文件加载，不会再次触发本函数。
 */
static void load_test_data(void)
{
    /*--- 分组预置数据（5 个分组） ---*/
    const char *gname[] = {"家人", "朋友", "同事", "同学", "商业"};
    const char *gdesc[] = {"家庭成员", "社交好友", "工作伙伴", "学校同学", "商业合作"};

    /*--- 联系人预置数据（20 条记录） ---*/
    const char *cname[] = {
        "张三", "李四", "王五", "赵六", "钱七",
        "孙八", "周九", "吴十", "郑文", "王明",
        "李华", "张伟", "刘洋", "陈静", "杨帆",
        "黄磊", "朱琳", "林峰", "何敏", "马超"
    };
    const char *cphone[] = {
        "13800000001", "13800000002", "13800000003", "13800000004", "13800000005",
        "13800000006", "13800000007", "13800000008", "13800000009", "13800000010",
        "13900000001", "13900000002", "13900000003", "13900000004", "13900000005",
        "13700000001", "13700000002", "13700000003", "13700000004", "13700000005"
    };
    const char *cemail[] = {
        "zhangsan@qq.com",   "lisi@qq.com",       "wangwu@qq.com",     "zhaoliu@qq.com",
        "qianqi@qq.com",     "sunba@qq.com",      "zhoujiu@qq.com",    "wushi@qq.com",
        "zhengwen@qq.com",   "wangming@qq.com",   "lihua@163.com",     "zhangwei@163.com",
        "liuyang@163.com",   "chenjing@163.com",  "yangfan@163.com",   "huanglei@gmail.com",
        "zhulin@gmail.com",  "linfeng@gmail.com", "hemin@gmail.com",   "machao@gmail.com"
    };
    /*--- 分组分配：每 4 人一组，循环分配 ---*/
    const char *cgroup[] = {
        "家人", "家人", "朋友", "朋友", "同事",
        "同事", "同学", "同学", "商业", "商业",
        "家人", "朋友", "同事", "同学", "商业",
        "家人", "朋友", "同事", "同学", "商业"
    };
    const char *caddr[] = {
        "北京市朝阳区",   "上海市浦东新区", "广州市天河区",   "深圳市南山区",
        "杭州市西湖区",   "成都市武侯区",   "武汉市洪山区",   "南京市鼓楼区",
        "重庆市渝中区",   "西安市雁塔区",   "天津市和平区",   "苏州市姑苏区",
        "长沙市岳麓区",   "青岛市市南区",   "大连市中山区",   "厦门市思明区",
        "昆明市五华区",   "合肥市蜀山区",   "郑州市金水区",   "济南市历下区"
    };

    int i;

    /*--- 批量创建 5 个分组节点并插入链表 ---*/
    for (i = 0; i < 5; i++) {
        Group *g = create_group(gname[i], gdesc[i]);
        if (g) add_group_to_list(g);
    }

    /*--- 批量创建 20 个联系人节点并插入链表 ---*/
    for (i = 0; i < 20; i++) {
        Contact *c = create_contact(cname[i], cphone[i], cemail[i],
                                     cgroup[i], caddr[i]);
        if (c) add_contact_to_list(c);
    }

    /*--- 立即持久化到文件，下次启动直接从文件加载 ---*/
    save_contacts();
    save_groups();
}


/* ╔═══════════════════════════════════════════════════════════════════╗
 * ║               模块八：联系人显示                                   ║
 * ╠═══════════════════════════════════════════════════════════════════╣
 * ║                                                                   ║
 * ║  本模块负责联系人数据的终端格式化输出。                            ║
 * ║  采用固定列宽的表格布局，在终端中呈现清晰的数据视图。              ║
 * ║                                                                   ║
 * ║  输出结构：                                                        ║
 * ║  ┌────────────────────────────────────────────────────────────┐   ║
 * ║  │ 标题栏（居中对齐）                                          │   ║
 * ║  │ 姓名    电话          邮箱                  分组    地址    │   ║
 * ║  │ --------------------------------------------------------  │   ║
 * ║  │ 张三    13800000001   zhangsan@qq.com      家人  北京市... │   ║
 * ║  │ ...                                                       │   ║
 * ║  │ --------------------------------------------------------  │   ║
 * ║  │ 共 N 条联系人记录。                                         │   ║
 * ║  └────────────────────────────────────────────────────────────┘   ║
 * ║                                                                   ║
 * ║  中文对齐说明：                                                    ║
 * ║  printf 的 %-Ns 格式按字节宽度对齐，中文字符占 3 字节但显示       ║
 * ║  占 2 列，因此表格对齐是近似的。对于课程项目而言足够使用。        ║
 * ╚═══════════════════════════════════════════════════════════════════╝
 */

/**
 * @brief 打印联系人表格的列标题行
 *
 * 固定列宽分配：
 *   姓名(8) | 电话(14) | 邮箱(24) | 分组(8) | 地址(20)
 *
 * 使用左对齐格式 %-Ns，确保即使数据长度不同也能保持表格整齐。
 */
static void print_contact_header(void)
{
    printf("%-8s %-14s %-24s %-8s %-20s\n",
           "姓名", "电话", "邮箱", "分组", "地址");
    print_line('-');
}

/**
 * @brief 打印单个联系人的格式化信息
 *
 * @param[in] c  要打印的联系人节点指针
 *
 * 输出格式与表头列宽严格对应，确保表格对齐。
 */
static void print_contact(const Contact *c)
{
    printf("%-8s %-14s %-24s %-8s %-20s\n",
           c->name, c->phone, c->email, c->group, c->address);
}

/**
 * @brief 显示全部联系人的表格列表
 *
 * 流程：
 *   1. 打印居中标题
 *   2. 检查链表是否为空 → 空则提示并返回
 *   3. 打印表头
 *   4. 遍历链表逐条输出
 *   5. 打印底部统计信息
 */
static void show_all_contacts(void)
{
    int count = 0;
    Contact *p = g_contacts;

    print_title("全 部 联 系 人 列 表");
    if (!p) { printf("  暂无联系人记录。\n"); return; }

    print_contact_header();
    while (p) { print_contact(p); count++; p = p->next; }
    print_line('-');
    printf("  共 %d 条联系人记录。\n", count);
}


/* ╔═══════════════════════════════════════════════════════════════════╗
 * ║            模块九：联系人业务逻辑（增删改查）                      ║
 * ╠═══════════════════════════════════════════════════════════════════╣
 * ║                                                                   ║
 * ║  本模块实现了面向用户的联系人管理功能：                            ║
 * ║                                                                   ║
 * ║  [1] add_contact()      —— 交互式添加新联系人                    ║
 * ║  [2] delete_contact()   —— 按姓名精确删除（仅删首个匹配项）      ║
 * ║  [3] modify_contact()   —— 按姓名查找 + 增量字段更新             ║
 * ║  [4] search_by_name()   —— 按姓名关键字模糊查询（strstr）        ║
 * ║  [5] search_by_group()  —— 按分组名精确筛选                      ║
 * ║                                                                   ║
 * ║  设计亮点：                                                        ║
 * ║  · modify_contact 使用"增量更新"模式：直接按 Enter 保留原值       ║
 * ║  · search_by_name 使用 strstr 实现子串模糊匹配                   ║
 * ║  · delete_contact 采用单向链表删除的经典前驱指针法                ║
 * ║  · 所有写操作后自动 save_xxx() 确保持久化                         ║
 * ╚═══════════════════════════════════════════════════════════════════╝
 */

/**
 * @brief 交互式添加新联系人
 *
 * 交互流程：
 *   1. 显示"添加联系人"标题
 *   2. 依次提示用户输入 5 个字段（姓名/电话/邮箱/分组/地址）
 *   3. 校验姓名非空（姓名是唯一必填字段）
 *   4. 创建节点并插入链表
 *   5. 自动保存到文件
 *
 * 设计决策：
 *   · 仅校验姓名非空，其余字段允许为空（灵活输入）
 *   · 分组字段不校验是否存在于分组链表中（允许"悬空引用"，
 *     简化实现，代价是可能产生无归属的联系人）
 */
static void add_contact(void)
{
    char name[MAX_NAME], phone[MAX_PHONE], email[MAX_EMAIL];
    char group[MAX_GROUP], addr[MAX_ADDR];
    Contact *c;

    print_title("添 加 联 系 人");
    printf("  姓  名: "); safe_input(name,  MAX_NAME);
    printf("  电  话: "); safe_input(phone, MAX_PHONE);
    printf("  邮  箱: "); safe_input(email, MAX_EMAIL);
    printf("  分  组: "); safe_input(group, MAX_GROUP);
    printf("  地  址: "); safe_input(addr,  MAX_ADDR);

    /*--- 姓名为必填字段，为空则拒绝添加 ---*/
    if (strlen(name) == 0) { printf("  姓名不能为空！\n"); return; }

    c = create_contact(name, phone, email, group, addr);
    if (c) {
        add_contact_to_list(c);
        save_contacts();
        printf("\n  ** 联系人 [%s] 添加成功！ **\n", name);
    }
}

/**
 * @brief 按姓名删除联系人
 *
 * 算法：单向链表节点删除（前驱指针法）
 *   步骤 1：初始化 prev = NULL, p = 头节点
 *   步骤 2：遍历链表，逐节点比较姓名
 *   步骤 3：找到匹配节点时：
 *           · 若 prev 非空 → prev->next = p->next（绕过目标节点）
 *           · 若 prev 为空 → 说明删除的是头节点 → 更新 g_contacts
 *   步骤 4：free 释放目标节点内存
 *   步骤 5：保存文件并打印成功消息
 *
 * 注意：仅删除第一个匹配项。若存在同名联系人，只会删除第一个。
 *       这是有意的设计简化——在实际系统中应提示用户确认。
 */
static void delete_contact(void)
{
    char name[MAX_NAME];
    Contact *p = g_contacts, *prev = NULL;
    int found = 0;

    print_title("删 除 联 系 人");
    printf("  请输入要删除的联系人姓名: ");
    safe_input(name, MAX_NAME);

    while (p) {
        if (strcmp(p->name, name) == 0) {
            /*--- 找到目标节点，执行链表删除操作 ---*/
            if (prev)
                prev->next = p->next;   /* 非头节点：前驱绕过目标 */
            else
                g_contacts = p->next;   /* 头节点：更新链表头指针 */
            free(p);
            save_contacts();
            printf("  ** 联系人 [%s] 已删除！ **\n", name);
            found = 1;
            break;
        }
        prev = p;
        p = p->next;
    }
    if (!found) printf("  未找到联系人 [%s]。\n", name);
}

/**
 * @brief 按姓名查找并修改联系人信息
 *
 * 交互设计 —— 增量更新模式：
 *   找到目标联系人后，逐字段提示输入新值。
 *   每个字段显示当前值作为参考，用户直接按 Enter 则保留原值，
 *   输入新值则覆盖。这种"增量更新"体验避免了用户必须重新
 *   输入所有字段的繁琐。
 *
 * 实现细节：
 *   · 使用 buf 缓冲区接收新输入
 *   · 仅当输入非空（strlen > 0）时才执行 strncpy 覆盖
 *   · 每次 strncpy 后手动补 '\0'，防御性编程
 *   · 修改完成后自动保存
 *
 * 注意：姓名字段不可修改（作为主键使用）。
 *       如需修改姓名，应先删除再新建。
 */
static void modify_contact(void)
{
    char name[MAX_NAME], buf[MAX_ADDR];
    Contact *p;

    print_title("修 改 联 系 人");
    printf("  请输入要修改的联系人姓名: ");
    safe_input(name, MAX_NAME);

    p = g_contacts;
    while (p) {
        if (strcmp(p->name, name) == 0) {
            /*--- 找到目标，显示当前信息并进入增量更新模式 ---*/
            printf("  当前信息:\n");
            print_contact_header();
            print_contact(p);
            printf("\n  （直接按 Enter 保留原值）\n");

            /*--- 逐字段增量更新：非空输入才覆盖原值 ---*/
            printf("  新电话 [%s]: ", p->phone);
            safe_input(buf, MAX_PHONE);
            if (strlen(buf) > 0) {
                strncpy(p->phone, buf, MAX_PHONE - 1);
                p->phone[MAX_PHONE - 1] = '\0';
            }

            printf("  新邮箱 [%s]: ", p->email);
            safe_input(buf, MAX_EMAIL);
            if (strlen(buf) > 0) {
                strncpy(p->email, buf, MAX_EMAIL - 1);
                p->email[MAX_EMAIL - 1] = '\0';
            }

            printf("  新分组 [%s]: ", p->group);
            safe_input(buf, MAX_GROUP);
            if (strlen(buf) > 0) {
                strncpy(p->group, buf, MAX_GROUP - 1);
                p->group[MAX_GROUP - 1] = '\0';
            }

            printf("  新地址 [%s]: ", p->address);
            safe_input(buf, MAX_ADDR);
            if (strlen(buf) > 0) {
                strncpy(p->address, buf, MAX_ADDR - 1);
                p->address[MAX_ADDR - 1] = '\0';
            }

            save_contacts();
            printf("  ** 联系人 [%s] 信息已更新！ **\n", name);
            return;
        }
        p = p->next;
    }
    printf("  未找到联系人 [%s]。\n", name);
}

/**
 * @brief 按姓名关键字模糊查询联系人
 *
 * 匹配算法：使用 strstr() 进行子串匹配
 *   · strstr(haystack, needle) 在 haystack 中查找 needle 子串
 *   · 返回非 NULL 表示找到匹配，输出该联系人
 *   · 这实现了"包含即匹配"的模糊搜索效果
 *
 * 示例：输入"张"会匹配"张三"、"张伟"等所有含"张"的姓名。
 *
 * 遍历策略：完整遍历链表，输出所有匹配项（非仅首个）。
 * 时间复杂度：O(n * k)，n 为联系人数，k 为平均姓名长度。
 */
static void search_by_name(void)
{
    char name[MAX_NAME];
    int count = 0;
    Contact *p = g_contacts;

    print_title("按 姓 名 查 询");
    printf("  请输入姓名关键字: ");
    safe_input(name, MAX_NAME);

    print_contact_header();
    while (p) {
        /*--- strstr 子串匹配：包含关键字即命中 ---*/
        if (strstr(p->name, name)) {
            print_contact(p);
            count++;
        }
        p = p->next;
    }
    print_line('-');
    if (count == 0) printf("  未找到匹配 [%s] 的联系人。\n", name);
    else printf("  共找到 %d 条匹配记录。\n", count);
}

/**
 * @brief 按分组名查询该组下所有联系人
 *
 * 算法：
 *   1. 先调用 group_exists() 检查分组是否存在（前置校验）
 *   2. 分组不存在则直接提示并返回
 *   3. 遍历联系人链表，逐节点 strcmp 比较 group 字段
 *   4. 匹配的联系人全部输出
 *
 * 前置校验的意义：
 *   避免用户输入不存在的分组名后，在空结果中感到困惑。
 *   先明确告知"分组不存在"，用户体验更好。
 */
static void search_by_group(void)
{
    char group[MAX_GROUP];
    int count = 0;
    Contact *p = g_contacts;

    print_title("按 组 名 查 询");
    printf("  请输入分组名称: ");
    safe_input(group, MAX_GROUP);

    /*--- 前置校验：分组不存在时直接返回 ---*/
    if (!group_exists(group)) {
        printf("  分组 [%s] 不存在。\n", group);
        return;
    }
    print_contact_header();
    while (p) {
        if (strcmp(p->group, group) == 0) {
            print_contact(p);
            count++;
        }
        p = p->next;
    }
    print_line('-');
    if (count == 0) printf("  分组 [%s] 暂无联系人。\n", group);
    else printf("  分组 [%s] 共有 %d 位联系人。\n", group, count);
}


/* ╔═══════════════════════════════════════════════════════════════════╗
 * ║                   模块十：分组管理                                 ║
 * ╠═══════════════════════════════════════════════════════════════════╣
 * ║                                                                   ║
 * ║  本模块实现了独立的分组 CRUD 子系统，通过子菜单入口访问。          ║
 * ║                                                                   ║
 * ║  架构设计：                                                        ║
 * ║  · 分组元数据与联系人数据解耦存储（两条独立链表）                  ║
 * ║  · 通过联系人的 group 字段名与分组的 name 字段进行逻辑关联        ║
 * ║  · 分组的增删改查不影响联系人链表的结构                            ║
 * ║                                                                   ║
 * ║  注意事项：                                                        ║
 * ║  · 删除分组时不会同步删除该分组下的联系人                          ║
 * ║    （联系人的 group 字段变为"悬空引用"，但仍可正常显示和使用）   ║
 * ║  · 添加分组时会检查重名（group_exists），避免逻辑混乱             ║
 * ║                                                                   ║
 * ║  包含函数：                                                        ║
 * ║  · show_all_groups() —— 显示全部分组列表                         ║
 * ║  · add_group()       —— 交互式添加新分组（含去重检查）           ║
 * ║  · delete_group()    —— 按名称删除分组                           ║
 * ║  · modify_group()    —— 修改分组描述                             ║
 * ║  · group_menu()      —— 分组管理子菜单循环                       ║
 * ╚═══════════════════════════════════════════════════════════════════╝
 */

/**
 * @brief 显示全部分组列表（表格形式）
 *
 * 输出格式：两列固定宽度表格（分组名 + 描述）
 * 空链表时显示"暂无分组记录"提示。
 */
static void show_all_groups(void)
{
    int count = 0;
    Group *p = g_groups;

    print_title("全 部 分 组 列 表");
    if (!p) { printf("  暂无分组记录。\n"); return; }

    printf("%-12s %-30s\n", "分组名", "描述");
    print_line('-');
    while (p) {
        printf("%-12s %-30s\n", p->name, p->desc);
        count++;
        p = p->next;
    }
    print_line('-');
    printf("  共 %d 个分组。\n", count);
}

/**
 * @brief 交互式添加新分组
 *
 * 流程：
 *   1. 提示输入分组名
 *   2. 调用 group_exists() 检查是否重名 → 重名则拒绝
 *   3. 提示输入分组描述
 *   4. 创建节点并插入链表
 *   5. 自动保存到文件
 *
 * 重名检查的必要性：
 *   分组名是联系人与分组关联的"外键"，如果允许重名，
 *   会导致按组名查询时逻辑歧义。因此必须保证全局唯一。
 */
static void add_group(void)
{
    char name[MAX_GROUP], desc[MAX_ADDR];
    Group *g;

    print_title("添 加 分 组");
    printf("  分组名称: ");
    safe_input(name, MAX_GROUP);
    /*--- 重名检查：分组名必须全局唯一 ---*/
    if (group_exists(name)) {
        printf("  分组 [%s] 已存在！\n", name);
        return;
    }
    printf("  分组描述: ");
    safe_input(desc, MAX_ADDR);

    g = create_group(name, desc);
    if (g) {
        add_group_to_list(g);
        save_groups();
        printf("  ** 分组 [%s] 创建成功！ **\n", name);
    }
}

/**
 * @brief 按名称删除分组
 *
 * 算法：与 delete_contact 相同的前驱指针法
 *
 * 重要设计决策：
 *   删除分组时不会级联删除该分组下的联系人。
 *   这些联系人的 group 字段将成为"悬空引用"——
 *   指向一个已不存在的分组名。
 *   这是有意的简化设计：在实际系统中应提示用户
 *   先处理关联联系人，或自动将它们移至默认分组。
 */
static void delete_group(void)
{
    char name[MAX_GROUP];
    Group *p = g_groups, *prev = NULL;

    print_title("删 除 分 组");
    printf("  请输入要删除的分组名称: ");
    safe_input(name, MAX_GROUP);

    while (p) {
        if (strcmp(p->name, name) == 0) {
            if (prev)
                prev->next = p->next;
            else
                g_groups = p->next;
            free(p);
            save_groups();
            printf("  ** 分组 [%s] 已删除！ **\n", name);
            return;
        }
        prev = p;
        p = p->next;
    }
    printf("  未找到分组 [%s]。\n", name);
}

/**
 * @brief 修改分组描述信息
 *
 * 增量更新模式：与 modify_contact 类似，
 * 直接按 Enter 保留原描述，输入新值则覆盖。
 *
 * 注意：分组名称不可修改（作为关联主键使用）。
 */
static void modify_group(void)
{
    char name[MAX_GROUP], buf[MAX_ADDR];
    Group *p;

    print_title("修 改 分 组");
    printf("  请输入要修改的分组名称: ");
    safe_input(name, MAX_GROUP);

    p = g_groups;
    while (p) {
        if (strcmp(p->name, name) == 0) {
            printf("  当前描述: %s\n", p->desc);
            printf("  新描述（按 Enter 保留）: ");
            safe_input(buf, MAX_ADDR);
            if (strlen(buf) > 0) {
                strncpy(p->desc, buf, MAX_ADDR - 1);
                p->desc[MAX_ADDR - 1] = '\0';
            }
            save_groups();
            printf("  ** 分组 [%s] 信息已更新！ **\n", name);
            return;
        }
        p = p->next;
    }
    printf("  未找到分组 [%s]。\n", name);
}

/**
 * @brief 分组管理子菜单循环
 *
 * 提供查看/添加/删除/修改分组的独立菜单入口。
 * 采用与主菜单相同的 while(1) + switch-case 模式。
 * 输入 '0' 时 return 返回主菜单。
 */
static void group_menu(void)
{
    char choice[8];
    while (1) {
        print_title("分 组 管 理");
        printf("  1. 查看所有分组\n");
        printf("  2. 添加新分组\n");
        printf("  3. 删除分组\n");
        printf("  4. 修改分组\n");
        printf("  0. 返回主菜单\n");
        print_line('-');
        printf("  请选择操作: ");
        safe_input(choice, 8);

        switch (choice[0]) {
            case '1': show_all_groups(); break;
            case '2': add_group();       break;
            case '3': delete_group();    break;
            case '4': modify_group();    break;
            case '0': return;
            default:  printf("  无效选项，请重新选择。\n");
        }
        pause_screen();
    }
}


/* ╔═══════════════════════════════════════════════════════════════════╗
 * ║                  模块十一：统计信息                                ║
 * ╠═══════════════════════════════════════════════════════════════════╣
 * ║                                                                   ║
 * ║  本模块汇总展示通讯录的数据概览，帮助用户了解数据全貌。            ║
 * ║                                                                   ║
 * ║  统计内容：                                                        ║
 * ║  · 联系人总数                                                     ║
 * ║  · 分组总数                                                       ║
 * ║  · 每个分组下的联系人人数                                         ║
 * ║                                                                   ║
 * ║  性能分析：                                                        ║
 * ║  · 统计各分组人数采用嵌套遍历：外层遍历分组，内层遍历联系人       ║
 * ║  · 时间复杂度：O(m * n)，m = 分组数，n = 联系人数                 ║
 * ║  · 对于课程项目的数据量（m=5, n=20），性能完全无压力               ║
 * ║  · 若数据量增大，可考虑使用哈希表优化到 O(n)                      ║
 * ╚═══════════════════════════════════════════════════════════════════╝
 */

/**
 * @brief 显示通讯录统计摘要
 *
 * 输出内容：
 *   1. 联系人总数（遍历计数）
 *   2. 分组总数（调用 get_group_count()）
 *   3. 各分组人数分布（嵌套遍历统计）
 *
 * 统计算法：
 *   对于每个分组 g，遍历全部联系人链表，
 *   统计 group 字段与 g->name 匹配的节点数。
 *   这是 O(m*n) 的暴力统计，简单直接但数据量大时效率低。
 */
static void show_statistics(void)
{
    int total = 0;
    Contact *p = g_contacts;

    print_title("统 计 信 息");

    /*--- 统计联系人总数 ---*/
    while (p) { total++; p = p->next; }
    printf("  联系人总数 : %d\n", total);
    printf("  分组总数   : %d\n", get_group_count());

    /*--- 统计每个分组下的联系人人数（嵌套遍历） ---*/
    {
        Group *g = g_groups;
        print_line('-');
        printf("  %-12s %s\n", "分组", "人数");
        print_line('-');
        while (g) {
            int cnt = 0;
            Contact *c = g_contacts;
            while (c) {
                if (strcmp(c->group, g->name) == 0) cnt++;
                c = c->next;
            }
            printf("  %-12s %d\n", g->name, cnt);
            g = g->next;
        }
    }
}


/* ╔═══════════════════════════════════════════════════════════════════╗
 * ║              模块十二：主菜单与程序入口                            ║
 * ╠═══════════════════════════════════════════════════════════════════╣
 * ║                                                                   ║
 * ║  本模块是程序的顶层调度中心：                                      ║
 * ║                                                                   ║
 * ║  main_menu() —— 主菜单循环                                       ║
 * ║  · 显示 9 个功能选项（0-8）                                       ║
 * ║  · 通过 switch-case 分派到各业务模块                              ║
 * ║  · 选择 '0' 时保存数据并退出循环                                  ║
 * ║  · 选择 '7' 进入分组管理子菜单（group_menu）                     ║
 * ║                                                                   ║
 * ║  main() —— 程序入口                                               ║
 * ║  · 完整生命周期管理：加载 → 登录 → 交互 → 清理                   ║
 * ║  · 返回值：0 = 正常退出，1 = 登录失败退出                         ║
 * ║                                                                   ║
 * ║  菜单输入处理：                                                    ║
 * ║  · 使用 char[8] 缓冲区接收输入                                    ║
 * ║  · 只取第一个字符 choice[0] 进行 switch 匹配                      ║
 * ║  · 这种方式简单有效，但输入 "12" 会被当作 "1" 处理               ║
 * ║    （对于课程项目而言可接受）                                      ║
 * ╚═══════════════════════════════════════════════════════════════════╝
 */

/**
 * @brief 主菜单循环
 *
 * 菜单选项：
 *   1 —— 显示所有联系人（show_all_contacts）
 *   2 —— 添加联系人（add_contact）
 *   3 —— 删除联系人（delete_contact）
 *   4 —— 修改联系人（modify_contact）
 *   5 —— 按姓名查询（search_by_name）
 *   6 —— 按组名查询（search_by_group）
 *   7 —— 分组管理子菜单（group_menu）
 *   8 —— 统计信息（show_statistics）
 *   0 —— 保存数据并退出
 *
 * 每次操作完成后调用 pause_screen() 暂停，
 * 用户按 Enter 后返回菜单，避免信息刷屏。
 */
static void main_menu(void)
{
    char choice[8];
    while (1) {
        print_title("通 讯 录 管 理 系 统");
        printf("  1. 显示所有联系人\n");
        printf("  2. 添加联系人\n");
        printf("  3. 删除联系人\n");
        printf("  4. 修改联系人\n");
        printf("  5. 按姓名查询\n");
        printf("  6. 按组名查询\n");
        printf("  7. 分组管理\n");
        printf("  8. 统计信息\n");
        printf("  0. 退出系统\n");
        print_line('-');
        printf("  请选择操作: ");
        safe_input(choice, 8);

        switch (choice[0]) {
            case '1': show_all_contacts();  break;
            case '2': add_contact();        break;
            case '3': delete_contact();     break;
            case '4': modify_contact();     break;
            case '5': search_by_name();     break;
            case '6': search_by_group();    break;
            case '7': group_menu();         break;
            case '8': show_statistics();    break;
            case '0':
                /*--- 退出前执行最终保存，确保数据不丢失 ---*/
                save_contacts();
                save_groups();
                printf("\n  感谢使用通讯录管理系统，再见！\n\n");
                return;
            default:
                printf("  无效选项，请重新选择。\n");
        }
        pause_screen();
    }
}

/**
 * @brief 程序入口 —— 管理完整的程序生命周期
 *
 * 生命周期五阶段：
 *   阶段 1 —— 数据加载
 *     从 contacts.dat 和 groups.dat 加载持久化数据。
 *     文件不存在时（首次运行），对应链表保持为空。
 *
 *   阶段 2 —— 首次运行检测
 *     若两条链表均为空，判定为首次运行：
 *     · 释放可能的残留节点（防御性清理）
 *     · 加载内置测试数据（5 分组 + 20 联系人）
 *     · 测试数据会自动写入文件
 *
 *   阶段 3 —— 登录验证
 *     调用 login() 进行用户名/密码验证。
 *     3 次失败后释放资源并以返回码 1 退出。
 *
 *   阶段 4 —— 主菜单交互
 *     进入 main_menu() 的无限循环，处理用户操作。
 *     用户选择"退出"时循环结束。
 *
 *   阶段 5 —— 资源清理
 *     释放所有动态分配的链表内存，以返回码 0 正常退出。
 *
 * @return 0 —— 正常退出
 *         1 —— 登录失败退出
 */
int main(void)
{
    /* ======================== 阶段 1：加载持久化数据 ======================== */
    load_groups();
    load_contacts();

    /* ======================== 阶段 2：首次运行检测 ==========================
     *  若联系人和分组链表均为空，说明数据文件不存在（首次运行）。
     *  此时加载内置测试数据，确保系统开箱即用。
     *  加载后数据会自动写入文件，后续启动将从文件读取。
     * ====================================================================== */
    if (!g_contacts || !g_groups) {
        free_all_contacts();    /* 防御性清理：释放可能的残留节点 */
        free_all_groups();
        load_test_data();
        printf("  已加载内置测试数据（20个联系人、5个分组）。\n\n");
    }

    /* ======================== 阶段 3：登录验证 ============================== */
    if (!login()) {
        free_all_contacts();
        free_all_groups();
        return 1;   /* 登录失败，以错误码退出 */
    }

    /* ======================== 阶段 4：主菜单交互循环 ======================== */
    main_menu();

    /* ======================== 阶段 5：释放所有动态内存 ====================== */
    free_all_contacts();
    free_all_groups();
    return 0;   /* 正常退出 */
}
