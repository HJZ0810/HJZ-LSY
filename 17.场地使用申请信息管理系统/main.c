/*
 * ╔══════════════════════════════════════════════════════════════════════════╗
 * ║                                                                        ║
 * ║               场 地 使 用 申 请 信 息 管 理 系 统                       ║
 * ║               Venue Usage Application Management System                ║
 * ║                                                                        ║
 * ╠══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                        ║
 * ║  项目名称：场地使用申请信息管理系统                                      ║
 * ║  版    本：v1.0                                                        ║
 * ║  作者：惠俊卓║
 * ║  学号：424123888888                                                ║
 * ║  班级：华信竞赛队A部║
 * ║  审核：HuiJunzhuo║
 * ║  学年学期：2025-2026学年第二学期算法复习║
 * ║                                                                        ║
 * ╠══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                        ║
 * ║  功能概述：                                                            ║
 * ║      本系统实现了对场地使用申请的全流程信息化管理，包括：                ║
 * ║      1. 单位信息管理（增删改查浏览）                                    ║
 * ║      2. 场地信息管理（增删改查浏览）                                    ║
 * ║      3. 场地使用申请登记与查询                                          ║
 * ║      4. 数据持久化（文件存储，制表符分隔格式）                           ║
 * ║      5. 内置测试数据可选加载                                            ║
 * ║                                                                        ║
 * ║  数据结构设计：                                                         ║
 * ║      - Unit  （单位信息）：单链表存储，以 code 为主键                    ║
 * ║      - Venue （场地信息）：单链表存储，以 code 为主键                    ║
 * ║      - Apply （申请记录）：单链表存储，关联 unit_code 和 venue_code      ║
 * ║      - 三张表通过"代码"形成逻辑关联，模拟关系型数据库的外键机制          ║
 * ║                                                                        ║
 * ║  存储策略：                                                             ║
 * ║      采用纯文本文件 + 制表符分隔（TSV）格式持久化                       ║
 * ║      文件：units.dat / venues.dat / applies.dat                         ║
 * ║      优势：人可读、跨平台、无需数据库依赖                               ║
 * ║                                                                        ║
 * ║  编译命令：                                                             ║
 * ║      gcc -std=c99 -o main main.c                                       ║
 * ║                                                                        ║
 * ╚══════════════════════════════════════════════════════════════════════════╝
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* ======================== 常量与宏定义 ======================== */

/*
 * MAX_STR —— 全局字符串缓冲区长度上限
 *
 * 设计考量：
 *   所有字符串字段统一使用固定长度数组，而非动态分配。
 *   128 字节在信息管理系统中足以覆盖绝大多数场景（单位名、地址等），
 *   同时避免了动态内存管理的复杂性，适合课程设计的代码可读性要求。
 */
#define MAX_STR      128

/*
 * 持久化文件名宏定义
 *
 * 使用宏而非硬编码字符串的原因：
 *   1. 集中管理，修改文件名只需改一处
 *   2. 提高代码可读性，见名知义
 *   3. 便于后续扩展（如支持自定义路径）
 */
#define FILE_UNIT    "units.dat"     /* 单位数据文件路径 */
#define FILE_VENUE   "venues.dat"    /* 场地数据文件路径 */
#define FILE_APPLY   "applies.dat"   /* 申请数据文件路径 */


/* ======================== 数据结构定义 ======================== */

/*
 * Unit —— 单位信息结构体
 *
 * 设计思路：
 *   采用单链表（Singly Linked List）存储所有单位信息。
 *   每个节点包含一个单位的完整属性，通过 next 指针串联。
 *   选择链表而非数组的原因：
 *     - 插入/删除操作频繁时，链表的时间复杂度为 O(1)（已知位置）
 *     - 无需预分配固定大小，内存使用更灵活
 *     - 符合课程设计对数据结构的考察要求
 *
 * 字段说明：
 *   code    —— 单位唯一标识码（主键），如 "U001"
 *   name    —— 单位全称，如 "计算机学院"
 *   level   —— 行政级别，如 "处级"、"科级"
 *   leader  —— 单位负责人姓名
 *   address —— 单位办公地址
 *   next    —— 链表后继指针，指向下一个单位节点
 */
typedef struct Unit {
    char code[MAX_STR];        /* 单位代码（主键）             */
    char name[MAX_STR];        /* 单位名称                     */
    char level[MAX_STR];       /* 行政级别                     */
    char leader[MAX_STR];      /* 负责人                       */
    char address[MAX_STR];     /* 单位地址                     */
    struct Unit *next;         /* 链表后继指针                 */
} Unit;

/*
 * Venue —— 场地信息结构体
 *
 * 设计思路：
 *   记录可申请使用的场地资源信息，同样采用单链表存储。
 *   其中 capacity 和 price 使用原生数值类型（int / double），
 *   而非字符串，便于后续的数值比较和计算（如按价格排序、容量筛选）。
 *
 * 字段说明：
 *   code      —— 场地唯一标识码（主键），如 "V001"
 *   address   —— 场地物理地址，如 "主楼A101"
 *   category  —— 场地分类，如 "室内"、"室外"、"体育场馆"
 *   capacity  —— 最大容纳人数（整数）
 *   price     —— 租用价格，单位：元/小时
 *   next      —— 链表后继指针
 */
typedef struct Venue {
    char code[MAX_STR];        /* 场地代码（主键）             */
    char address[MAX_STR];     /* 场地地址                     */
    char category[MAX_STR];    /* 分类：室内/室外/体育场馆等   */
    int  capacity;             /* 容纳人数                     */
    double price;              /* 租用价格（元/小时）          */
    struct Venue *next;        /* 链表后继指针                 */
} Venue;

/*
 * Apply —— 场地使用申请结构体
 *
 * 设计思路：
 *   申请记录是本系统的核心业务实体，通过 unit_code 和 venue_code
 *   两个外键字段关联到 Unit 和 Venue 表，模拟了关系型数据库中
 *   的多对多关系（一个单位可申请多个场地，一个场地可被多个单位申请）。
 *
 *   设计权衡：选择冗余存储 code 而非指针引用，原因是：
 *     1. 文件持久化时，code 可直接序列化，无需额外转换
 *     2. 反序列化时通过 find_unit/find_venue 重建关联
 *     3. 代码逻辑更简单，降低课程设计的复杂度
 *
 * 字段说明：
 *   unit_code  —— 申请单位的代码（外键 → Unit.code）
 *   venue_code —— 使用场地的代码（外键 → Venue.code）
 *   time_str   —— 使用时间，字符串格式，如 "2026-03-15 14:00"
 *   reason     —— 使用理由/事由
 *   remark     —— 备注信息（可为空）
 *   next       —— 链表后继指针
 */
typedef struct Apply {
    char unit_code[MAX_STR];   /* 申请单位代码（外键）         */
    char venue_code[MAX_STR];  /* 使用场地代码（外键）         */
    char time_str[MAX_STR];    /* 使用时间                     */
    char reason[MAX_STR];      /* 使用理由                     */
    char remark[MAX_STR];      /* 备注                         */
    struct Apply *next;        /* 链表后继指针                 */
} Apply;


/* ======================== 全局状态 ======================== */

/*
 * 全局链表头指针
 *
 * 使用 static 修饰的原因：
 *   限制作用域为本文件（内部链接），避免与其他编译单元的同名变量冲突。
 *   虽然本项目为单文件，但这是良好的工程实践。
 *
 * 三张链表构成了系统的完整数据模型：
 *   g_unit_head  →  单位表（Unit 链表）
 *   g_venue_head →  场地表（Venue 链表）
 *   g_apply_head →  申请表（Apply 链表）
 */
static Unit  *g_unit_head  = NULL;
static Venue *g_venue_head = NULL;
static Apply *g_apply_head = NULL;


/* ======================== 工具函数 ======================== */

/*
 * clear_input —— 清空标准输入缓冲区
 *
 * 功能概述：
 *   消耗 stdin 中剩余的字符，直到遇到换行符或文件结束。
 *   主要用于解决 scanf 读取数值后残留换行符的问题。
 *
 * 使用场景：
 *   scanf("%d", &choice) 之后调用，否则后续 fgets/read_line
 *   会直接读到残留的 '\n'，导致跳过用户输入。
 *
 * 参数：无
 * 返回值：无
 */
static void clear_input(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

/*
 * read_line —— 安全读取一行用户输入
 *
 * 功能概述：
 *   从 stdin 读取一行文本，自动去除末尾的换行符，
 *   并确保缓冲区始终以 '\0' 结尾，防止未定义行为。
 *
 * 参数：
 *   buf  —— 目标字符数组，必须至少有 size 字节
 *   size —— 缓冲区大小（含 '\0' 空间），通常传 MAX_STR
 *
 * 返回值：无（结果直接写入 buf）
 *
 * 安全性：
 *   - fgets 最多读取 size-1 个字符，自动防止缓冲区溢出
 *   - 处理 EOF 情况（如管道输入或 Ctrl+D），确保 buf 为空串
 */
static void read_line(char *buf, int size)
{
    if (fgets(buf, size, stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n')
            buf[len - 1] = '\0';
    } else {
        /* 遇到 EOF 时将缓冲区置为空串，避免使用未初始化数据 */
        buf[0] = '\0';
    }
}

/*
 * print_separator —— 打印视觉分隔线
 *
 * 功能概述：
 *   在控制台输出一条由短横线组成的分隔线，
 *   用于美化输出、分隔不同信息段落，提升可读性。
 *
 * 参数：无
 * 返回值：无
 */
static void print_separator(void)
{
    printf("------------------------------------------------------------\n");
}


/* ======================== 单位信息管理模块 ======================== */

/*
 * create_unit —— 创建单位节点
 *
 * 功能概述：
 *   在堆上分配一个 Unit 结构体，用传入的参数初始化所有字段，
 *   并返回指向新节点的指针。这是所有单位操作的基础构建函数。
 *
 * 参数：
 *   code  —— 单位代码，如 "U001"，最大长度 MAX_STR-1
 *   name  —— 单位名称，如 "计算机学院"
 *   level —— 行政级别，如 "处级"、"科级"
 *   leader —— 负责人姓名
 *   addr  —— 单位地址
 *
 * 返回值：
 *   成功 —— 指向新分配 Unit 节点的指针
 *   失败 —— NULL（内存分配失败时）
 *
 * 安全性：
 *   使用 strncpy 限制拷贝长度为 MAX_STR-1，并手动补 '\0'，
 *   因为 strncpy 在源字符串过长时不会自动添加终止符。
 */
static Unit *create_unit(const char *code, const char *name,
                         const char *level, const char *leader,
                         const char *addr)
{
    Unit *u = (Unit *)malloc(sizeof(Unit));
    if (!u) {
        printf("[错误] 内存分配失败！\n");
        return NULL;
    }

    /* 安全拷贝所有字符串字段，限制长度防止溢出 */
    strncpy(u->code,    code,   MAX_STR - 1);
    strncpy(u->name,    name,   MAX_STR - 1);
    strncpy(u->level,   level,  MAX_STR - 1);
    strncpy(u->leader,  leader, MAX_STR - 1);
    strncpy(u->address, addr,   MAX_STR - 1);

    /* strncpy 不保证以 '\0' 结尾，必须手动补上 */
    u->code[MAX_STR - 1]    = '\0';
    u->name[MAX_STR - 1]    = '\0';
    u->level[MAX_STR - 1]   = '\0';
    u->leader[MAX_STR - 1]  = '\0';
    u->address[MAX_STR - 1] = '\0';

    u->next = NULL;
    return u;
}

/*
 * add_unit —— 将单位节点追加到链表尾部
 *
 * 功能概述：
 *   将一个已创建的 Unit 节点插入到全局链表 g_unit_head 的末尾。
 *   采用尾插法保证数据在链表中的顺序与添加顺序一致（先进先出）。
 *
 * 算法：
 *   1. 若链表为空（g_unit_head == NULL），直接将新节点设为头节点
 *   2. 否则遍历至尾部（p->next == NULL），将尾节点的 next 指向新节点
 *
 * 时间复杂度：O(n)，n 为链表长度（需遍历到尾部）
 * 空间复杂度：O(1)
 *
 * 参数：
 *   u —— 待添加的 Unit 节点指针，不能为 NULL
 *
 * 返回值：无
 */
static void add_unit(Unit *u)
{
    if (!g_unit_head) {
        g_unit_head = u;
    } else {
        Unit *p = g_unit_head;
        while (p->next) p = p->next;
        p->next = u;
    }
}

/*
 * find_unit —— 按单位代码查找
 *
 * 功能概述：
 *   在全局单位链表中线性查找指定 code 的节点。
 *   这是系统中最基础的检索操作，被修改、删除、申请验证等
 *   多个模块调用，是数据一致性的关键保障。
 *
 * 算法：单链表线性搜索（Linear Search）
 *   从头节点开始，逐个比较 code 字段，直到找到或遍历完。
 *
 * 时间复杂度：O(n)
 * 空间复杂度：O(1)
 *
 * 参数：
 *   code —— 要查找的单位代码字符串
 *
 * 返回值：
 *   找到 —— 指向对应 Unit 节点的指针
 *   未找到 —— NULL
 */
static Unit *find_unit(const char *code)
{
    Unit *p = g_unit_head;
    while (p) {
        if (strcmp(p->code, code) == 0)
            return p;
        p = p->next;
    }
    return NULL;
}

/*
 * delete_unit —— 按单位代码删除
 *
 * 功能概述：
 *   在全局单位链表中查找并删除指定 code 的节点，释放其内存。
 *   采用经典的"前驱指针法"处理单链表删除，正确处理头节点删除的边界情况。
 *
 * 算法步骤：
 *   1. 维护当前节点 p 和前驱节点 prev（初始为 NULL）
 *   2. 遍历链表，找到 code 匹配的节点
 *   3. 若 prev 为 NULL（删除的是头节点），更新 g_unit_head
 *   4. 否则将 prev->next 指向 p->next（跳过待删节点）
 *   5. 释放 p 的内存
 *
 * 时间复杂度：O(n)
 * 空间复杂度：O(1)
 *
 * 参数：
 *   code —— 要删除的单位代码
 *
 * 返回值：
 *   1 —— 删除成功
 *   0 —— 未找到对应代码
 */
static int delete_unit(const char *code)
{
    Unit *p = g_unit_head, *prev = NULL;
    while (p) {
        if (strcmp(p->code, code) == 0) {
            if (prev)
                prev->next = p->next;   /* 中间/尾部节点：前驱跳过当前 */
            else
                g_unit_head = p->next;  /* 头节点：更新全局头指针       */
            free(p);
            return 1;
        }
        prev = p;
        p = p->next;
    }
    return 0;
}

/*
 * print_unit —— 格式化打印单个单位信息
 *
 * 功能概述：
 *   以对齐的表格样式在控制台输出一个单位的完整信息。
 *   使用 %-Ns 格式控制左对齐和列宽，保证多条记录对齐。
 *
 * 参数：
 *   u —— 要打印的单位节点指针，不能为 NULL
 *
 * 返回值：无
 */
static void print_unit(const Unit *u)
{
    printf("  单位代码: %-10s  单位名称: %-20s\n", u->code, u->name);
    printf("  行政级别: %-10s  负责人:   %-10s\n", u->level, u->leader);
    printf("  单位地址: %s\n", u->address);
}

/*
 * list_units —— 浏览所有单位信息
 *
 * 功能概述：
 *   遍历整个单位链表，逐个打印单位信息，并在最后输出统计总数。
 *   空链表时给出友好提示而非空白输出。
 *
 * 参数：无
 * 返回值：无
 */
static void list_units(void)
{
    if (!g_unit_head) {
        printf("  [提示] 暂无单位信息。\n");
        return;
    }
    int count = 0;
    Unit *p = g_unit_head;
    while (p) {
        print_separator();
        print_unit(p);
        count++;
        p = p->next;
    }
    print_separator();
    printf("  共 %d 个单位。\n", count);
}

/*
 * menu_add_unit —— 交互式添加单位（菜单操作）
 *
 * 功能概述：
 *   通过控制台交互引导用户输入单位的所有字段，
 *   校验代码唯一性后创建节点并加入链表。
 *
 * 交互流程：
 *   1. 依次提示输入代码、名称、级别、负责人、地址
 *   2. 检查代码是否已存在（防止主键冲突）
 *   3. 创建节点并追加到链表尾部
 *   4. 输出操作结果反馈
 *
 * 参数：无
 * 返回值：无
 */
static void menu_add_unit(void)
{
    char code[MAX_STR], name[MAX_STR], level[MAX_STR];
    char leader[MAX_STR], addr[MAX_STR];

    printf("\n=== 添加单位信息 ===\n");
    printf("请输入单位代码: ");   read_line(code,   MAX_STR);
    printf("请输入单位名称: ");   read_line(name,   MAX_STR);
    printf("请输入行政级别: ");   read_line(level,  MAX_STR);
    printf("请输入负责人:   ");   read_line(leader, MAX_STR);
    printf("请输入单位地址: ");   read_line(addr,   MAX_STR);

    /* 主键唯一性校验——防止重复添加 */
    if (find_unit(code)) {
        printf("[错误] 单位代码 '%s' 已存在！\n", code);
        return;
    }

    Unit *u = create_unit(code, name, level, leader, addr);
    if (u) {
        add_unit(u);
        printf("[成功] 单位 '%s' 添加成功！\n", name);
    }
}

/*
 * menu_modify_unit —— 交互式修改单位信息
 *
 * 功能概述：
 *   根据用户输入的代码查找单位，显示当前信息后，
 *   逐字段提示用户输入新值（回车跳过表示保持不变）。
 *
 * 设计亮点：
 *   "回车保持不变"模式——用户只需修改需要变更的字段，
 *   其余字段保留原值，减少操作负担。
 *
 * 参数：无
 * 返回值：无
 */
static void menu_modify_unit(void)
{
    char code[MAX_STR];
    printf("\n=== 修改单位信息 ===\n");
    printf("请输入要修改的单位代码: ");
    read_line(code, MAX_STR);

    Unit *u = find_unit(code);
    if (!u) {
        printf("[错误] 未找到单位代码 '%s'！\n", code);
        return;
    }

    /* 先展示当前信息，让用户确认修改对象 */
    printf("当前信息:\n");
    print_unit(u);
    print_separator();

    /* 逐字段修改——输入为空则保持原值 */
    char buf[MAX_STR];

    printf("请输入新的单位名称 (回车保持不变): ");
    read_line(buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(u->name, buf, MAX_STR - 1);
        u->name[MAX_STR - 1] = '\0';
    }

    printf("请输入新的行政级别 (回车保持不变): ");
    read_line(buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(u->level, buf, MAX_STR - 1);
        u->level[MAX_STR - 1] = '\0';
    }

    printf("请输入新的负责人   (回车保持不变): ");
    read_line(buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(u->leader, buf, MAX_STR - 1);
        u->leader[MAX_STR - 1] = '\0';
    }

    printf("请输入新的单位地址 (回车保持不变): ");
    read_line(buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(u->address, buf, MAX_STR - 1);
        u->address[MAX_STR - 1] = '\0';
    }

    printf("[成功] 单位信息已更新！\n");
}

/*
 * menu_delete_unit —— 交互式删除单位
 *
 * 功能概述：
 *   根据用户输入的代码删除对应单位节点。
 *   注意：删除单位不会级联删除相关申请记录（简化设计）。
 *
 * 参数：无
 * 返回值：无
 */
static void menu_delete_unit(void)
{
    char code[MAX_STR];
    printf("\n=== 删除单位信息 ===\n");
    printf("请输入要删除的单位代码: ");
    read_line(code, MAX_STR);

    if (delete_unit(code))
        printf("[成功] 单位 '%s' 已删除！\n", code);
    else
        printf("[错误] 未找到单位代码 '%s'！\n", code);
}

/*
 * menu_query_unit —— 交互式查询单位
 *
 * 功能概述：
 *   根据用户输入的代码精确查找并显示单位信息。
 *   采用精确匹配（而非模糊搜索），保证查询结果的确定性。
 *
 * 参数：无
 * 返回值：无
 */
static void menu_query_unit(void)
{
    char code[MAX_STR];
    printf("\n=== 查询单位信息 ===\n");
    printf("请输入要查询的单位代码: ");
    read_line(code, MAX_STR);

    Unit *u = find_unit(code);
    if (u) {
        print_separator();
        print_unit(u);
        print_separator();
    } else {
        printf("[提示] 未找到单位代码 '%s'。\n", code);
    }
}


/* ======================== 场地信息管理模块 ======================== */

/*
 * create_venue —— 创建场地节点
 *
 * 功能概述：
 *   在堆上分配一个 Venue 结构体并初始化所有字段。
 *   与 create_unit 类似，但额外处理了数值类型字段（capacity, price）。
 *
 * 参数：
 *   code  —— 场地代码（主键），如 "V001"
 *   addr  —— 场地物理地址
 *   cat   —— 场地分类（"室内"/"室外"/"体育场馆"等）
 *   cap   —— 最大容纳人数，正整数
 *   price —— 租用价格（元/小时），正浮点数
 *
 * 返回值：
 *   成功 —— 指向新 Venue 节点的指针
 *   失败 —— NULL
 */
static Venue *create_venue(const char *code, const char *addr,
                           const char *cat, int cap, double price)
{
    Venue *v = (Venue *)malloc(sizeof(Venue));
    if (!v) {
        printf("[错误] 内存分配失败！\n");
        return NULL;
    }

    /* 拷贝字符串字段，数值字段直接赋值 */
    strncpy(v->code,     code, MAX_STR - 1);
    strncpy(v->address,  addr, MAX_STR - 1);
    strncpy(v->category, cat,  MAX_STR - 1);

    v->code[MAX_STR - 1]     = '\0';
    v->address[MAX_STR - 1]  = '\0';
    v->category[MAX_STR - 1] = '\0';

    v->capacity = cap;
    v->price    = price;
    v->next     = NULL;
    return v;
}

/*
 * add_venue —— 将场地节点追加到链表尾部
 *
 * 功能概述：
 *   与 add_unit 相同的尾插法逻辑，保持数据的添加顺序。
 *
 * 时间复杂度：O(n)
 * 参数：v —— 待添加的 Venue 节点
 * 返回值：无
 */
static void add_venue(Venue *v)
{
    if (!g_venue_head) {
        g_venue_head = v;
    } else {
        Venue *p = g_venue_head;
        while (p->next) p = p->next;
        p->next = v;
    }
}

/*
 * find_venue —— 按场地代码查找
 *
 * 功能概述：
 *   在场地链表中线性搜索指定 code 的节点。
 *   被场地管理模块和申请登记模块共同调用。
 *
 * 时间复杂度：O(n)
 * 参数：code —— 要查找的场地代码
 * 返回值：找到返回节点指针，否则返回 NULL
 */
static Venue *find_venue(const char *code)
{
    Venue *p = g_venue_head;
    while (p) {
        if (strcmp(p->code, code) == 0)
            return p;
        p = p->next;
    }
    return NULL;
}

/*
 * delete_venue —— 按场地代码删除
 *
 * 功能概述：
 *   与 delete_unit 相同的"前驱指针法"链表删除逻辑。
 *
 * 时间复杂度：O(n)
 * 参数：code —— 要删除的场地代码
 * 返回值：1=成功，0=未找到
 */
static int delete_venue(const char *code)
{
    Venue *p = g_venue_head, *prev = NULL;
    while (p) {
        if (strcmp(p->code, code) == 0) {
            if (prev)
                prev->next = p->next;
            else
                g_venue_head = p->next;
            free(p);
            return 1;
        }
        prev = p;
        p = p->next;
    }
    return 0;
}

/*
 * print_venue —— 格式化打印单个场地信息
 *
 * 功能概述：
 *   以对齐格式输出场地的代码、地址、分类、容纳人数和价格。
 *   价格使用 %.2f 保留两位小数，符合金额显示惯例。
 *
 * 参数：v —— 要打印的场地节点
 * 返回值：无
 */
static void print_venue(const Venue *v)
{
    printf("  场地代码: %-10s  场地地址: %s\n", v->code, v->address);
    printf("  分    类: %-10s  容纳人数: %d\n", v->category, v->capacity);
    printf("  租用价格: %.2f 元/小时\n", v->price);
}

/*
 * list_venues —— 浏览所有场地信息
 *
 * 功能概述：
 *   遍历场地链表，格式化输出全部场地信息及总数统计。
 *
 * 参数：无
 * 返回值：无
 */
static void list_venues(void)
{
    if (!g_venue_head) {
        printf("  [提示] 暂无场地信息。\n");
        return;
    }
    int count = 0;
    Venue *p = g_venue_head;
    while (p) {
        print_separator();
        print_venue(p);
        count++;
        p = p->next;
    }
    print_separator();
    printf("  共 %d 个场地。\n", count);
}

/*
 * menu_add_venue —— 交互式添加场地
 *
 * 功能概述：
 *   引导用户输入场地的所有属性值，校验代码唯一性后创建节点。
 *   注意：容纳人数和价格使用 scanf 读取数值类型，
 *   之后必须调用 clear_input() 消耗残留的换行符。
 *
 * 参数：无
 * 返回值：无
 */
static void menu_add_venue(void)
{
    char code[MAX_STR], addr[MAX_STR], cat[MAX_STR];
    int cap;
    double price;

    printf("\n=== 添加场地信息 ===\n");
    printf("请输入场地代码: ");   read_line(code, MAX_STR);
    printf("请输入场地地址: ");   read_line(addr, MAX_STR);
    printf("请输入场地分类 (室内/室外/体育场馆等): "); read_line(cat, MAX_STR);
    printf("请输入容纳人数: ");   scanf("%d", &cap);   clear_input();
    printf("请输入租用价格 (元/小时): "); scanf("%lf", &price); clear_input();

    /* 主键唯一性校验 */
    if (find_venue(code)) {
        printf("[错误] 场地代码 '%s' 已存在！\n", code);
        return;
    }

    Venue *v = create_venue(code, addr, cat, cap, price);
    if (v) {
        add_venue(v);
        printf("[成功] 场地 '%s' 添加成功！\n", code);
    }
}

/*
 * menu_modify_venue —— 交互式修改场地信息
 *
 * 功能概述：
 *   查找指定场地后，逐字段提示用户输入新值。
 *   对于数值字段（容纳人数、租用价格），输入 0 表示保持不变。
 *
 * 设计细节：
 *   容纳人数和价格使用 read_line + atoi/atof 读取，
 *   而非直接 scanf，这样可以统一使用"回车保持不变"的交互模式。
 *
 * 参数：无
 * 返回值：无
 */
static void menu_modify_venue(void)
{
    char code[MAX_STR];
    printf("\n=== 修改场地信息 ===\n");
    printf("请输入要修改的场地代码: ");
    read_line(code, MAX_STR);

    Venue *v = find_venue(code);
    if (!v) {
        printf("[错误] 未找到场地代码 '%s'！\n", code);
        return;
    }

    printf("当前信息:\n");
    print_venue(v);
    print_separator();

    char buf[MAX_STR];

    printf("请输入新的场地地址 (回车保持不变): ");
    read_line(buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(v->address, buf, MAX_STR - 1);
        v->address[MAX_STR - 1] = '\0';
    }

    printf("请输入新的场地分类 (回车保持不变): ");
    read_line(buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(v->category, buf, MAX_STR - 1);
        v->category[MAX_STR - 1] = '\0';
    }

    printf("请输入新的容纳人数 (0保持不变): ");
    read_line(buf, MAX_STR);
    if (strlen(buf) > 0) {
        int cap = atoi(buf);
        if (cap > 0) v->capacity = cap;
    }

    printf("请输入新的租用价格 (0保持不变): ");
    read_line(buf, MAX_STR);
    if (strlen(buf) > 0) {
        double p = atof(buf);
        if (p > 0) v->price = p;
    }

    printf("[成功] 场地信息已更新！\n");
}

/*
 * menu_delete_venue —— 交互式删除场地
 *
 * 功能概述：
 *   根据代码删除场地节点。同样不级联删除关联的申请记录。
 *
 * 参数：无
 * 返回值：无
 */
static void menu_delete_venue(void)
{
    char code[MAX_STR];
    printf("\n=== 删除场地信息 ===\n");
    printf("请输入要删除的场地代码: ");
    read_line(code, MAX_STR);

    if (delete_venue(code))
        printf("[成功] 场地 '%s' 已删除！\n", code);
    else
        printf("[错误] 未找到场地代码 '%s'！\n", code);
}

/*
 * menu_query_venue —— 交互式查询场地
 *
 * 功能概述：
 *   按代码精确查找场地并显示详细信息。
 *
 * 参数：无
 * 返回值：无
 */
static void menu_query_venue(void)
{
    char code[MAX_STR];
    printf("\n=== 查询场地信息 ===\n");
    printf("请输入要查询的场地代码: ");
    read_line(code, MAX_STR);

    Venue *v = find_venue(code);
    if (v) {
        print_separator();
        print_venue(v);
        print_separator();
    } else {
        printf("[提示] 未找到场地代码 '%s'。\n", code);
    }
}


/* ======================== 场地使用申请管理模块 ======================== */

/*
 * create_apply —— 创建申请记录节点
 *
 * 功能概述：
 *   在堆上分配一个 Apply 结构体，初始化所有字段。
 *   此时不验证 unit_code 和 venue_code 是否有效——
 *   验证职责由调用方（menu_add_apply）承担。
 *
 * 参数：
 *   uc —— 申请单位代码（外键）
 *   vc —— 使用场地代码（外键）
 *   t  —— 使用时间字符串
 *   r  —— 使用理由
 *   rm —— 备注信息（可为空串）
 *
 * 返回值：
 *   成功 —— 指向新 Apply 节点的指针
 *   失败 —— NULL
 */
static Apply *create_apply(const char *uc, const char *vc,
                           const char *t, const char *r, const char *rm)
{
    Apply *a = (Apply *)malloc(sizeof(Apply));
    if (!a) {
        printf("[错误] 内存分配失败！\n");
        return NULL;
    }

    strncpy(a->unit_code,  uc, MAX_STR - 1);
    strncpy(a->venue_code, vc, MAX_STR - 1);
    strncpy(a->time_str,   t,  MAX_STR - 1);
    strncpy(a->reason,     r,  MAX_STR - 1);
    strncpy(a->remark,     rm, MAX_STR - 1);

    a->unit_code[MAX_STR - 1]  = '\0';
    a->venue_code[MAX_STR - 1] = '\0';
    a->time_str[MAX_STR - 1]   = '\0';
    a->reason[MAX_STR - 1]     = '\0';
    a->remark[MAX_STR - 1]     = '\0';

    a->next = NULL;
    return a;
}

/*
 * add_apply —— 将申请记录追加到链表尾部
 *
 * 功能概述：
 *   与 add_unit/add_venue 逻辑一致的尾插法。
 *   保持申请记录按登记时间顺序排列。
 *
 * 时间复杂度：O(n)
 * 参数：a —— 待添加的 Apply 节点
 * 返回值：无
 */
static void add_apply(Apply *a)
{
    if (!g_apply_head) {
        g_apply_head = a;
    } else {
        Apply *p = g_apply_head;
        while (p->next) p = p->next;
        p->next = a;
    }
}

/*
 * print_apply —— 格式化打印单条申请记录
 *
 * 功能概述：
 *   打印申请记录的完整信息，包括通过外键关联查询到的
 *   单位名称和场地信息。若关联实体已被删除，显示"未知"。
 *
 * 设计亮点：
 *   通过 find_unit/find_venue 实时解析外键，实现"延迟关联"。
 *   这样即使单位/场地信息被修改，显示时也能反映最新状态。
 *
 * 参数：a —— 要打印的申请记录节点
 * 返回值：无
 */
static void print_apply(const Apply *a)
{
    /* 通过外键实时查找关联的单位和场地名称 */
    Unit  *u = find_unit(a->unit_code);
    Venue *v = find_venue(a->venue_code);

    printf("  申请单位: %s (%s)\n",
           u ? u->name : "未知", a->unit_code);
    printf("  使用场地: %s (%s)\n",
           v ? v->code  : "未知", a->venue_code);
    printf("  使用时间: %s\n", a->time_str);
    printf("  使用理由: %s\n", a->reason);
    if (strlen(a->remark) > 0)
        printf("  备    注: %s\n", a->remark);
}

/*
 * list_applies —— 浏览所有申请记录
 *
 * 功能概述：
 *   遍历申请链表，逐条打印并统计总数。
 *
 * 参数：无
 * 返回值：无
 */
static void list_applies(void)
{
    if (!g_apply_head) {
        printf("  [提示] 暂无申请记录。\n");
        return;
    }
    int count = 0;
    Apply *p = g_apply_head;
    while (p) {
        print_separator();
        print_apply(p);
        count++;
        p = p->next;
    }
    print_separator();
    printf("  共 %d 条申请记录。\n", count);
}

/*
 * menu_add_apply —— 交互式登记场地使用申请
 *
 * 功能概述：
 *   引导用户填写申请表单，包括单位代码、场地代码、使用时间、
 *   理由和备注。在创建记录前验证外键完整性（单位和场地必须存在）。
 *
 * 外键验证的必要性：
 *   如果不验证，会出现"孤儿记录"——引用了不存在的单位或场地。
 *   虽然 print_apply 能处理这种情况（显示"未知"），
 *   但在业务层面这是不合理的数据，应该在录入时就阻止。
 *
 * 参数：无
 * 返回值：无
 */
static void menu_add_apply(void)
{
    char uc[MAX_STR], vc[MAX_STR], t[MAX_STR];
    char r[MAX_STR], rm[MAX_STR];

    printf("\n=== 场地使用申请登记 ===\n");
    printf("请输入申请单位代码: "); read_line(uc, MAX_STR);
    printf("请输入使用场地代码: "); read_line(vc, MAX_STR);
    printf("请输入使用时间:     "); read_line(t,  MAX_STR);
    printf("请输入使用理由:     "); read_line(r,  MAX_STR);
    printf("请输入备注 (可为空): "); read_line(rm, MAX_STR);

    /* 外键完整性校验——确保引用的单位和场地都存在 */
    if (!find_unit(uc)) {
        printf("[错误] 未找到单位代码 '%s'！请先添加单位信息。\n", uc);
        return;
    }
    if (!find_venue(vc)) {
        printf("[错误] 未找到场地代码 '%s'！请先添加场地信息。\n", vc);
        return;
    }

    Apply *a = create_apply(uc, vc, t, r, rm);
    if (a) {
        add_apply(a);
        printf("[成功] 场地使用申请登记成功！\n");
    }
}

/*
 * menu_query_apply —— 按关键字查询申请记录
 *
 * 功能概述：
 *   支持按单位代码或场地代码两种维度检索申请记录。
 *   采用"或"逻辑——只要任一字段匹配即返回结果。
 *
 * 搜索算法：
 *   线性遍历整个申请链表，对每条记录检查 unit_code 和 venue_code。
 *   时间复杂度：O(n)
 *
 * 参数：无
 * 返回值：无
 */
static void menu_query_apply(void)
{
    char keyword[MAX_STR];
    printf("\n=== 查询场地使用申请 ===\n");
    printf("请输入查询关键字 (单位代码或场地代码): ");
    read_line(keyword, MAX_STR);

    int found = 0;
    Apply *p = g_apply_head;
    while (p) {
        /* 双字段"或"匹配——单位代码或场地代码任一命中即可 */
        if (strcmp(p->unit_code, keyword) == 0 ||
            strcmp(p->venue_code, keyword) == 0) {
            print_separator();
            print_apply(p);
            found++;
        }
        p = p->next;
    }
    if (found == 0)
        printf("[提示] 未找到与 '%s' 相关的申请记录。\n", keyword);
    else
        printf("  共找到 %d 条相关记录。\n", found);
}


/* ======================== 文件持久化模块 ======================== */

/*
 * 设计说明 —— 数据持久化策略
 *
 * 本系统采用"制表符分隔纯文本文件"（TSV）作为持久化方案。
 *
 * 文件格式示例（units.dat）：
 *   U001\t计算机学院\t处级\t张三\t主楼A座301\n
 *   U002\t电子信息学院\t处级\t李四\t主楼B座201\n
 *
 * 选用 TSV 而非 CSV 的原因：
 *   1. 单位名称、地址等字段中极可能包含逗号，但不太可能包含制表符
 *   2. TSV 格式更简单，无需处理引号转义
 *   3. fscanf 的 %[] 扫描集天然支持制表符分隔
 *
 * 选用 TSV 而非二进制格式的原因：
 *   1. 人可读，便于调试和手动编辑
 *   2. 跨平台（不同编译器/操作系统的结构体内存布局可能不同）
 *   3. 课程设计中更侧重逻辑正确性而非性能优化
 */

/*
 * save_units —— 保存单位数据到文件
 *
 * 功能概述：
 *   遍历单位链表，将每条记录以 TSV 格式写入 units.dat。
 *   写入模式为 "w"（覆盖写），即每次保存都是全量快照。
 *
 * 参数：无
 * 返回值：无
 */
static void save_units(void)
{
    FILE *fp = fopen(FILE_UNIT, "w");
    if (!fp) {
        printf("[错误] 无法打开文件 %s 进行写入！\n", FILE_UNIT);
        return;
    }
    Unit *p = g_unit_head;
    while (p) {
        fprintf(fp, "%s\t%s\t%s\t%s\t%s\n",
                p->code, p->name, p->level, p->leader, p->address);
        p = p->next;
    }
    fclose(fp);
}

/*
 * load_units —— 从文件加载单位数据
 *
 * 功能概述：
 *   从 units.dat 读取所有单位记录并重建链表。
 *   文件不存在时静默跳过（首次运行时正常情况）。
 *
 * scanf 格式说明：
 *   " %127[^\t\n]\t%127[^\t\n]\t..." 表示：
 *   - 前导空格跳过空白字符
 *   - %127[^\t\n] 匹配最多 127 个非制表符、非换行符的字符
 *   - \t 匹配字段间的制表符分隔符
 *   - 返回值 == 5 表示成功读取了所有 5 个字段
 *
 * 参数：无
 * 返回值：无
 */
static void load_units(void)
{
    FILE *fp = fopen(FILE_UNIT, "r");
    if (!fp) return;  /* 文件不存在则静默跳过 */

    char code[MAX_STR], name[MAX_STR], level[MAX_STR];
    char leader[MAX_STR], addr[MAX_STR];

    while (fscanf(fp, " %127[^\t\n]\t%127[^\t\n]\t%127[^\t\n]\t%127[^\t\n]\t%127[^\t\n]",
                  code, name, level, leader, addr) == 5) {
        Unit *u = create_unit(code, name, level, leader, addr);
        if (u) add_unit(u);
    }
    fclose(fp);
}

/*
 * save_venues —— 保存场地数据到文件
 *
 * 功能概述：
 *   遍历场地链表，将每条记录以 TSV 格式写入 venues.dat。
 *   容纳人数用 %d 输出，价格用 %.2f 保留两位小数。
 *
 * 参数：无
 * 返回值：无
 */
static void save_venues(void)
{
    FILE *fp = fopen(FILE_VENUE, "w");
    if (!fp) {
        printf("[错误] 无法打开文件 %s 进行写入！\n", FILE_VENUE);
        return;
    }
    Venue *p = g_venue_head;
    while (p) {
        fprintf(fp, "%s\t%s\t%s\t%d\t%.2f\n",
                p->code, p->address, p->category,
                p->capacity, p->price);
        p = p->next;
    }
    fclose(fp);
}

/*
 * load_venues —— 从文件加载场地数据
 *
 * 功能概述：
 *   从 venues.dat 读取场地记录，数值字段使用 %d 和 %lf 解析。
 *
 * 参数：无
 * 返回值：无
 */
static void load_venues(void)
{
    FILE *fp = fopen(FILE_VENUE, "r");
    if (!fp) return;

    char code[MAX_STR], addr[MAX_STR], cat[MAX_STR];
    int cap;
    double price;

    while (fscanf(fp, " %127[^\t\n]\t%127[^\t\n]\t%127[^\t\n]\t%d\t%lf",
                  code, addr, cat, &cap, &price) == 5) {
        Venue *v = create_venue(code, addr, cat, cap, price);
        if (v) add_venue(v);
    }
    fclose(fp);
}

/*
 * save_applies —— 保存申请数据到文件
 *
 * 功能概述：
 *   遍历申请链表，将每条记录以 TSV 格式写入 applies.dat。
 *
 * 参数：无
 * 返回值：无
 */
static void save_applies(void)
{
    FILE *fp = fopen(FILE_APPLY, "w");
    if (!fp) {
        printf("[错误] 无法打开文件 %s 进行写入！\n", FILE_APPLY);
        return;
    }
    Apply *p = g_apply_head;
    while (p) {
        fprintf(fp, "%s\t%s\t%s\t%s\t%s\n",
                p->unit_code, p->venue_code, p->time_str,
                p->reason, p->remark);
        p = p->next;
    }
    fclose(fp);
}

/*
 * load_applies —— 从文件加载申请数据
 *
 * 功能概述：
 *   从 applies.dat 读取申请记录并重建链表。
 *
 * 参数：无
 * 返回值：无
 */
static void load_applies(void)
{
    FILE *fp = fopen(FILE_APPLY, "r");
    if (!fp) return;

    char uc[MAX_STR], vc[MAX_STR], t[MAX_STR];
    char r[MAX_STR], rm[MAX_STR];

    while (fscanf(fp, " %127[^\t\n]\t%127[^\t\n]\t%127[^\t\n]\t%127[^\t\n]\t%127[^\t\n]",
                  uc, vc, t, r, rm) == 5) {
        Apply *a = create_apply(uc, vc, t, r, rm);
        if (a) add_apply(a);
    }
    fclose(fp);
}

/*
 * save_all —— 保存所有数据（统一入口）
 *
 * 功能概述：
 *   依次调用三张表的保存函数，完成全量持久化。
 *   在程序退出和用户主动保存时调用。
 *
 * 参数：无
 * 返回值：无
 */
static void save_all(void)
{
    save_units();
    save_venues();
    save_applies();
    printf("[成功] 所有数据已保存到文件。\n");
}

/*
 * load_all —— 加载所有数据（统一入口）
 *
 * 功能概述：
 *   依次从三个文件加载数据，重建全部链表。
 *   在程序启动时调用，实现数据的跨会话持久化。
 *
 * 参数：无
 * 返回值：无
 */
static void load_all(void)
{
    load_units();
    load_venues();
    load_applies();
}


/* ======================== 内存管理 ======================== */

/*
 * free_all —— 释放所有链表内存
 *
 * 功能概述：
 *   遍历三张链表，逐个释放节点内存，防止内存泄漏。
 *   这是程序退出前的清理工作，体现了良好的资源管理习惯。
 *
 * 算法：
 *   对每张链表，使用"保存后继再释放当前"的经典模式：
 *     1. tmp = pu（保存当前节点）
 *     2. pu = pu->next（移动到下一个）
 *     3. free(tmp)（释放当前节点）
 *   遍历完成后将头指针置 NULL，避免悬空指针。
 *
 * 参数：无
 * 返回值：无
 */
static void free_all(void)
{
    /* 释放单位链表 */
    Unit *pu = g_unit_head;
    while (pu) {
        Unit *tmp = pu;
        pu = pu->next;
        free(tmp);
    }
    g_unit_head = NULL;

    /* 释放场地链表 */
    Venue *pv = g_venue_head;
    while (pv) {
        Venue *tmp = pv;
        pv = pv->next;
        free(tmp);
    }
    g_venue_head = NULL;

    /* 释放申请链表 */
    Apply *pa = g_apply_head;
    while (pa) {
        Apply *tmp = pa;
        pa = pa->next;
        free(tmp);
    }
    g_apply_head = NULL;
}


/* ======================== 内置测试数据 ======================== */

/*
 * load_test_data —— 加载预置测试数据
 *
 * 功能概述：
 *   向系统注入一组预设的测试数据（3个单位、3个场地、2条申请），
 *   用于快速验证系统各模块的功能是否正常工作。
 *
 * 使用场景：
 *   首次运行程序且无已有数据文件时，用户可选择加载测试数据，
 *   而非手动逐条录入，大幅降低测试成本。
 *
 * 数据设计：
 *   - 单位覆盖不同行政级别（处级、科级）
 *   - 场地覆盖不同类型（室内、室外、体育场馆）
 *   - 申请记录关联不同的单位-场地组合
 *
 * 参数：无
 * 返回值：无
 */
static void load_test_data(void)
{
    printf("\n正在加载测试数据...\n");

    /*--- 创建测试单位 ---*/
    Unit *u1 = create_unit("U001", "计算机学院",   "处级", "张三", "主楼A座301");
    Unit *u2 = create_unit("U002", "电子信息学院", "处级", "李四", "主楼B座201");
    Unit *u3 = create_unit("U003", "体育教学部",   "科级", "王五", "体育馆1楼");
    add_unit(u1); add_unit(u2); add_unit(u3);

    /*--- 创建测试场地 ---*/
    Venue *v1 = create_venue("V001", "主楼A101",  "室内",     120, 200.00);
    Venue *v2 = create_venue("V002", "操场东区",  "室外",    1000, 500.00);
    Venue *v3 = create_venue("V003", "体育馆2层", "体育场馆", 300, 800.00);
    add_venue(v1); add_venue(v2); add_venue(v3);

    /*--- 创建测试申请 ---*/
    Apply *a1 = create_apply("U001", "V001", "2026-03-15 14:00",
                             "学院年度表彰大会", "需要投影设备");
    Apply *a2 = create_apply("U002", "V003", "2026-03-20 09:00",
                             "新生篮球赛", "自带篮球");
    add_apply(a1); add_apply(a2);

    printf("[成功] 测试数据加载完成！\n");
    printf("  - 单位: 3个  场地: 3个  申请: 2条\n");
}


/* ======================== 菜单系统 ======================== */

/*
 * 菜单系统设计说明
 *
 * 本系统采用"主菜单 + 子菜单"的两级菜单架构：
 *
 *   主菜单 (menu_main)
 *     ├── 1. 单位信息管理   (menu_unit)   → 子菜单
 *     ├── 2. 场地信息管理   (menu_venue)  → 子菜单
 *     ├── 3. 申请管理       (menu_apply)  → 子菜单
 *     ├── 4. 保存数据       (save_all)    → 直接执行
 *     ├── 5. 浏览所有数据   → 组合调用
 *     └── 0. 退出           → 保存 + 清理
 *
 * 每个子菜单使用 while(1) 无限循环 + switch-case 分发，
 * 输入 0 时 return 退出循环回到上级菜单。
 *
 * 这种设计模式称为"菜单驱动程序"（Menu-Driven Program），
 * 是 C 语言课程设计中最常见的交互模式。
 */

/*
 * menu_unit —— 单位信息管理子菜单
 *
 * 功能概述：
 *   提供单位信息的增删改查浏览功能入口。
 *   0 号选项返回主菜单，其他选项调用对应的功能函数。
 *
 * 参数：无
 * 返回值：无（通过 return 退出循环回到主菜单）
 */
static void menu_unit(void)
{
    int choice;
    while (1) {
        printf("\n");
        print_separator();
        printf("  单位信息管理\n");
        print_separator();
        printf("  1. 添加单位\n");
        printf("  2. 修改单位\n");
        printf("  3. 浏览所有单位\n");
        printf("  4. 删除单位\n");
        printf("  5. 查询单位\n");
        printf("  0. 返回主菜单\n");
        print_separator();
        printf("请输入选项: ");
        scanf("%d", &choice);
        clear_input();

        switch (choice) {
            case 1: menu_add_unit();    break;
            case 2: menu_modify_unit(); break;
            case 3: list_units();       break;
            case 4: menu_delete_unit(); break;
            case 5: menu_query_unit();  break;
            case 0: return;
            default: printf("[错误] 无效选项，请重新输入！\n");
        }
    }
}

/*
 * menu_venue —— 场地信息管理子菜单
 *
 * 功能概述：
 *   提供场地信息的增删改查浏览功能入口。
 *
 * 参数：无
 * 返回值：无
 */
static void menu_venue(void)
{
    int choice;
    while (1) {
        printf("\n");
        print_separator();
        printf("  场地信息管理\n");
        print_separator();
        printf("  1. 添加场地\n");
        printf("  2. 修改场地\n");
        printf("  3. 浏览所有场地\n");
        printf("  4. 删除场地\n");
        printf("  5. 查询场地\n");
        printf("  0. 返回主菜单\n");
        print_separator();
        printf("请输入选项: ");
        scanf("%d", &choice);
        clear_input();

        switch (choice) {
            case 1: menu_add_venue();    break;
            case 2: menu_modify_venue(); break;
            case 3: list_venues();       break;
            case 4: menu_delete_venue(); break;
            case 5: menu_query_venue();  break;
            case 0: return;
            default: printf("[错误] 无效选项，请重新输入！\n");
        }
    }
}

/*
 * menu_apply —— 场地使用申请管理子菜单
 *
 * 功能概述：
 *   提供场地使用申请的登记、浏览和查询功能入口。
 *   注意：申请记录不支持修改和删除（业务上申请一旦提交不应随意篡改）。
 *
 * 参数：无
 * 返回值：无
 */
static void menu_apply(void)
{
    int choice;
    while (1) {
        printf("\n");
        print_separator();
        printf("  场地使用申请管理\n");
        print_separator();
        printf("  1. 登记申请\n");
        printf("  2. 浏览所有申请\n");
        printf("  3. 查询申请\n");
        printf("  0. 返回主菜单\n");
        print_separator();
        printf("请输入选项: ");
        scanf("%d", &choice);
        clear_input();

        switch (choice) {
            case 1: menu_add_apply();    break;
            case 2: list_applies();      break;
            case 3: menu_query_apply();  break;
            case 0: return;
            default: printf("[错误] 无效选项，请重新输入！\n");
        }
    }
}


/* ======================== 主菜单 ======================== */

/*
 * menu_main —— 系统主菜单
 *
 * 功能概述：
 *   程序的核心控制循环，提供所有功能模块的顶层入口。
 *   采用 while(1) + switch-case 实现菜单驱动的交互式控制。
 *
 * 菜单选项：
 *   1 → 进入单位管理子菜单
 *   2 → 进入场地管理子菜单
 *   3 → 进入申请管理子菜单
 *   4 → 手动保存所有数据到文件
 *   5 → 一键浏览所有数据（单位+场地+申请）
 *   0 → 保存数据并退出系统
 *
 * 设计细节：
 *   退出时自动调用 save_all()，确保数据不丢失。
 *   这是一种"防御性编程"策略——即使用户忘记手动保存，
 *   退出时也能保证数据持久化。
 *
 * 参数：无
 * 返回值：无
 */
static void menu_main(void)
{
    int choice;
    while (1) {
        printf("\n");
        print_separator();
        printf("        场地使用申请信息管理系统\n");
        print_separator();
        printf("  1. 单位信息管理\n");
        printf("  2. 场地信息管理\n");
        printf("  3. 场地使用申请管理\n");
        printf("  4. 保存数据到文件\n");
        printf("  5. 浏览所有数据\n");
        printf("  0. 退出系统\n");
        print_separator();
        printf("请输入选项: ");
        scanf("%d", &choice);
        clear_input();

        switch (choice) {
            case 1:
                menu_unit();
                break;
            case 2:
                menu_venue();
                break;
            case 3:
                menu_apply();
                break;
            case 4:
                save_all();
                break;
            case 5:
                /* 组合调用——一次性展示所有数据的全景视图 */
                printf("\n=== 所有单位信息 ===\n");
                list_units();
                printf("\n=== 所有场地信息 ===\n");
                list_venues();
                printf("\n=== 所有申请记录 ===\n");
                list_applies();
                break;
            case 0:
                /* 退出前自动保存，防止数据丢失 */
                save_all();
                printf("感谢使用，再见！\n");
                return;
            default:
                printf("[错误] 无效选项，请重新输入！\n");
        }
    }
}


/* ======================== 主函数 ======================== */

/*
 * main —— 程序入口
 *
 * 功能概述：
 *   系统的生命周期管理函数，按以下顺序完成初始化、运行和清理：
 *
 *   生命周期流程：
 *     ┌─────────────────────────────────────────────┐
 *     │ 1. 显示欢迎信息和版本号                      │
 *     │ 2. 尝试从文件加载已有数据（load_all）         │
 *     │ 3. 若无数据 → 询问是否加载测试数据            │
 *     │    若有数据 → 显示加载统计                    │
 *     │ 4. 进入主菜单循环（menu_main）                │
 *     │ 5. 用户选择退出 → 保存数据 → 释放内存 → 结束  │
 *     └─────────────────────────────────────────────┘
 *
 * 返回值：
 *   0 —— 正常退出
 */
int main(void)
{
    /*--- 欢迎信息 ---*/
    printf("============================================================\n");
    printf("  场地使用申请信息管理系统 v1.0\n");
    printf("  作者：惠俊卓\n");
    printf("============================================================\n");

    /*--- 步骤1：尝试从文件加载已有数据 ---*/
    load_all();

    /*--- 步骤2：根据加载结果决定后续流程 ---*/
    int use_test = 0;
    if (!g_unit_head && !g_venue_head && !g_apply_head) {
        /* 三张表全为空——首次运行或数据文件被删除 */
        printf("\n当前无已有数据。\n");
        printf("是否加载测试数据？(1=是, 0=否): ");
        scanf("%d", &use_test);
        clear_input();
        if (use_test) {
            load_test_data();
        }
    } else {
        /* 数据加载成功——统计并展示加载结果 */
        printf("\n已从文件加载数据：\n");
        int uc = 0, vc = 0, ac = 0;
        Unit  *pu = g_unit_head;  while (pu) { uc++; pu = pu->next; }
        Venue *pv = g_venue_head; while (pv) { vc++; pv = pv->next; }
        Apply *pa = g_apply_head; while (pa) { ac++; pa = pa->next; }
        printf("  单位: %d个  场地: %d个  申请: %d条\n", uc, vc, ac);
    }

    /*--- 步骤3：进入主菜单循环 ---*/
    menu_main();

    /*--- 步骤4：清理资源 ---*/
    free_all();

    return 0;
}
