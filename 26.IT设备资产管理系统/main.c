/*
 * +==========================================================================+
 * |                                                                        |
 * |              ##+########+    #######+######+ ##+   ##+                  |
 * |              ##|+==##+==+    ##+====+##+==##+##|   ##|                  |
 * |              ##|   ##|       #######+##|  ##|##|   ##|                  |
 * |              ##|   ##|       +====##|##|  ##|+##+ ##++                  |
 * |              ##|   ##|       #######|######++ +####++                  |
 * |              +=+   +=+       +======++=====+   +===+                  |
 * |                                                                        |
 * |                   IT 设 备 资 产 管 理 系 统                           |
 * |                   IT Equipment Asset Management System                  |
 * |                                                                        |
 * +==========================================================================+
 * |  文件名称: main.c                                                      |
 * |  功能描述: IT设备资产全生命周期管理系统的主程序源文件                    |
 * |  编译标准: C99 (ISO/IEC 9899:1999)                                     |
 * |  编译命令: gcc -std=c99 -Wall -Wextra -Wpedantic -o main main.c        |
 * |  作者：惠俊卓  学号：424123888888                                       |
 * |  华信竞赛队A部                                                          |
 * |  审核：HuiJunzhuo                                                       |
 * |  日    期: 2024                                                         |
 * +==========================================================================+
 * |                                                                        |
 * |  【项目概述】                                                          |
 * |  本系统是一个基于控制台的 IT 设备资产管理工具，采用 C 语言实现，       |
 * |  面向企业或教育机构的 IT 部门，提供设备资产从采购到报废的全生命周      |
 * |  期管理能力。系统采用单链表作为核心数据结构，通过二进制文件实现数      |
 * |  据持久化，支持多用户登录与基于角色的访问控制（RBAC）。                |
 * |                                                                        |
 * |  【功能模块】                                                          |
 * |    1. 资产管理 — 增删改查、按价格排序、按状态/类别统计                |
 * |    2. 软件管理 — 增删改查，关联硬件资产                               |
 * |    3. 服务管理 — 故障登记、处理流转、按类别查询                       |
 * |    4. 报表管理 — 生成资产/服务/软件三类文本报表                       |
 * |    5. 系统管理 — 用户管理、权限控制、密码修改                         |
 * |                                                                        |
 * |  【核心数据结构】                                                      |
 * |    - AssetNode     资产节点（单链表），存储设备基本信息                |
 * |    - SoftwareNode  软件节点（单链表），存储软件资产及许可证            |
 * |    - ServiceNode   服务节点（单链表），存储故障工单及流转状态          |
 * |    - UserNode      用户节点（单链表），存储用户账号及角色              |
 * |                                                                        |
 * |  【数据持久化策略】                                                    |
 * |    序列化时仅写入结构体中除 next 指针外的全部字段（数据部分），        |
 * |    读取时逐条反序列化并以头插法重建链表。简单高效，避免了指针          |
 * |    地址序列化的跨平台兼容性问题。                                      |
 * |    序列化大小 = sizeof(NodeType) - sizeof(NodeType *)                  |
 * |                                                                        |
 * |  【默认账户】                                                          |
 * |    管理员: admin  / 123456  (拥有全部权限)                             |
 * |    普通用户: user1 / 123456  (仅查看和添加)                            |
 * |                                                                        |
 * +==========================================================================+
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ======================== 宏定义 & 常量 ========================
 *
 * 定义系统运行时使用的关键常量：
 * - 字符串缓冲区大小：统一使用 MAX_STR(64) 和 MAX_DESC(256)
 * - 数据文件路径：所有持久化文件存放在 data/ 目录下
 *
 * 设计说明：
 *   使用宏而非 const 变量，是因为这些值在编译期确定，
 *   且需要用于数组大小声明等必须为常量表达式的场景。
 * ================================================================ */

#define MAX_STR       64        /* 通用字符串缓冲区长度，足以容纳名称、型号等字段 */
#define MAX_DESC      256       /* 描述性字段缓冲区长度，用于故障现象等长文本 */
#define DATA_DIR      "data/"   /* 数据文件存放目录，程序启动时自动创建 */
#define ASSET_FILE    "data/assets.dat"    /* 资产数据文件路径 */
#define SOFTWARE_FILE "data/software.dat"  /* 软件数据文件路径 */
#define SERVICE_FILE  "data/services.dat"  /* 服务记录数据文件路径 */
#define USER_FILE     "data/users.dat"     /* 用户数据文件路径 */

/* ======================== 枚举定义 ========================
 *
 * 使用枚举为系统中的离散状态值提供语义化命名，
 * 提升代码可读性，避免"魔法数字"（magic number）问题。
 * 枚举值从 0 开始，便于作为数组索引或 switch 分支。
 * ============================================================ */

/**
 * 资产状态枚举 (AssetStatus)
 *
 * 标识 IT 设备当前所处的生命周期阶段。
 * 在统计功能中用于按状态分类计数，在服务管理中用于状态联动。
 *
 *   STATUS_NORMAL (0) — 正常使用中，设备运行正常
 *   STATUS_REPAIR (1) — 维修中，设备暂停使用，等待修复
 *   STATUS_SCRAP  (2) — 已报废，设备退出服务，不再管理
 *   STATUS_IDLE   (3) — 闲置，设备完好但未分配使用人
 */
typedef enum {
    STATUS_NORMAL = 0,
    STATUS_REPAIR = 1,
    STATUS_SCRAP  = 2,
    STATUS_IDLE   = 3
} AssetStatus;

/**
 * 故障处理状态枚举 (ServiceStatus)
 *
 * 服务工单的流转状态，构成完整的工单生命周期：
 *   待处理 → 处理中 → 已完成 / 已取消
 *
 *   SvcPending (0) — 待处理：新建工单，等待分配处理人
 *   SvcProcess (1) — 处理中：已分配处理人，正在维修
 *   SvcDone    (2) — 已完成：故障已解决，自动填充解决日期
 *   SvcCancel  (3) — 已取消：无效工单或无法修复
 */
typedef enum {
    SvcPending  = 0,
    SvcProcess  = 1,
    SvcDone     = 2,
    SvcCancel   = 3
} ServiceStatus;

/**
 * 用户角色枚举 (UserRole)
 *
 * 基于角色的访问控制（RBAC），决定用户可执行的操作范围：
 *   ROLE_NORMAL (0) — 普通用户：查看资产、添加资产、修改自身密码
 *   ROLE_ADMIN  (1) — 管理员：额外拥有删除资产、用户管理等高级权限
 */
typedef enum {
    ROLE_NORMAL = 0,
    ROLE_ADMIN  = 1
} UserRole;

/* ======================== 数据结构定义 ========================
 *
 * 所有数据结构均采用"单链表 + 尾部 next 指针"的经典设计。
 *
 * 为什么选择单链表而非数组？
 *   1. 动态增长：无需预先估计数据规模，适合资产数量不确定的场景
 *   2. 插入/删除效率：头插法 O(1)，删除已知节点 O(1)
 *   3. 内存利用率：按需分配，无预分配浪费
 *
 * 为什么不用双向链表？
 *   本系统以"遍历显示"为主，反向遍历需求极少，
 *   单链表的简洁性更适合本项目的规模和复杂度。
 *
 * 每个结构体的最后一个字段都是 next 指针，
 * 这使得序列化时可以统一使用 sizeof(Node) - sizeof(Node*) 计算数据部分大小。
 * ================================================================ */

/**
 * 资产节点结构体 (AssetNode)
 *
 * 存储一条 IT 设备资产的完整信息。
 * 以单链表形式组织，全局头指针为 g_assets。
 *
 * 字段设计覆盖了设备的完整生命周期信息：
 *   - 标识信息：id(编号)、serial(序列号)
 *   - 基本信息：name(名称)、type(类别)、brand(品牌)、model(型号)
 *   - 采购信息：purchase_date(采购日期)、price(采购价格)
 *   - 状态信息：status(当前状态)
 *   - 归属信息：location(存放位置)、user(使用人)
 */
typedef struct AssetNode {
    int    id;                    /* 资产编号（自增主键，从1开始） */
    char   name[MAX_STR];         /* 资产名称（如"台式电脑"、"交换机"） */
    char   type[MAX_STR];         /* 资产类别（如"计算机"、"网络设备"、"外设"） */
    char   brand[MAX_STR];        /* 品牌（如"联想"、"华为"） */
    char   model[MAX_STR];        /* 型号（如"ThinkCentre M920"） */
    char   serial[MAX_STR];       /* 序列号（唯一标识硬件个体，如"SN20230315001"） */
    char   purchase_date[MAX_STR];/* 采购日期（格式 YYYY-MM-DD） */
    double price;                 /* 采购价格（单位：元） */
    int    status;                /* 当前状态，取值参见 AssetStatus 枚举 */
    char   location[MAX_STR];     /* 存放位置（如"A301办公室"、"C101机房"） */
    char   user[MAX_STR];         /* 当前使用人（如"张三"、"管理员"） */
    struct AssetNode *next;       /* 链表后继指针，NULL 表示链表结尾 */
} AssetNode;

/**
 * 软件节点结构体 (SoftwareNode)
 *
 * 存储软件资产记录，通过 asset_id 字段关联到具体的硬件资产。
 * 支持许可证管理和有效期追踪，便于 IT 部门掌握软件授权状态。
 *
 * 关联关系：SoftwareNode.asset_id → AssetNode.id
 *   一台设备可安装多个软件（一对多关系）
 */
typedef struct SoftwareNode {
    int    id;                    /* 软件编号（自增主键） */
    char   name[MAX_STR];         /* 软件名称（如"Windows 11 专业版"） */
    char   version[MAX_STR];      /* 版本号（如"23H2"、"R2024a"） */
    char   license[MAX_STR];      /* 许可证号（如"WIN-PRO-2023-001"） */
    char   install_date[MAX_STR]; /* 安装日期（格式 YYYY-MM-DD） */
    char   expire_date[MAX_STR];  /* 授权到期日期（格式 YYYY-MM-DD） */
    int    asset_id;              /* 关联的硬件资产编号（外键） */
    struct SoftwareNode *next;    /* 链表后继指针 */
} SoftwareNode;

/**
 * 服务记录节点结构体 (ServiceNode)
 *
 * 存储故障报修工单，支持从"待处理"到"已完成/已取消"的完整流转。
 * 工单完成时可联动更新关联资产的状态（从"维修中"恢复为"正常使用"）。
 *
 * 状态流转图：
 *   [新建] → 待处理(0) → 处理中(1) → 已完成(2)
 *                                    → 已取消(3)
 */
typedef struct ServiceNode {
    int    id;                    /* 服务工单编号（自增主键） */
    int    asset_id;              /* 关联的资产编号（外键） */
    char   fault_type[MAX_STR];   /* 故障类别：硬件故障/软件故障/网络故障 */
    char   fault_desc[MAX_DESC];  /* 故障现象详细描述（支持长文本） */
    char   report_date[MAX_STR];  /* 报修日期（新建时自动填充当天） */
    char   handler[MAX_STR];      /* 处理人（待分配时为空字符串） */
    int    status;                /* 处理状态，取值参见 ServiceStatus 枚举 */
    char   resolve_date[MAX_STR]; /* 解决日期（完成时自动填充，否则为空） */
    struct ServiceNode *next;     /* 链表后继指针 */
} ServiceNode;

/**
 * 用户节点结构体 (UserNode)
 *
 * 存储系统用户信息，用于登录认证与权限控制。
 *
 * 安全说明：
 *   密码以明文存储——这是教学项目的简化处理。
 *   生产环境应使用 bcrypt/scrypt 等哈希算法存储密码哈希值。
 */
typedef struct UserNode {
    int    id;                    /* 用户编号（自增主键） */
    char   username[MAX_STR];     /* 用户名（系统内唯一） */
    char   password[MAX_STR];     /* 密码（明文存储，教学项目简化处理） */
    int    role;                  /* 角色，取值参见 UserRole 枚举 */
    struct UserNode *next;        /* 链表后继指针 */
} UserNode;

/* ======================== 全局变量 ========================
 *
 * 使用 static 修饰的模块级全局变量，限制作用域在本文件内。
 *
 * 四条链表分别对应系统的四个核心数据实体：
 *   g_assets   → 资产链表（核心数据）
 *   g_software → 软件链表（资产的附属数据）
 *   g_services → 服务记录链表（资产的运维数据）
 *   g_users    → 用户链表（系统管理数据）
 *
 * 用户会话上下文：
 *   g_cur_uid  → 当前登录用户 ID（-1 表示未登录）
 *   g_cur_role → 当前用户角色（用于权限控制判断）
 *   g_cur_user → 当前登录用户名（用于显示和密码修改）
 * ================================================================ */

static AssetNode    *g_assets    = NULL;  /* 资产链表头指针 */
static SoftwareNode *g_software  = NULL;  /* 软件链表头指针 */
static ServiceNode  *g_services  = NULL;  /* 服务记录链表头指针 */
static UserNode     *g_users     = NULL;  /* 用户链表头指针 */
static int           g_cur_uid   = -1;    /* 当前登录用户 ID（-1 表示未登录） */
static int           g_cur_role  = ROLE_NORMAL; /* 当前用户角色 */
static char          g_cur_user[MAX_STR] = "";  /* 当前登录用户名 */

/* ======================== 通用工具函数 ========================
 *
 * 提供输入处理、界面格式化、状态/日期转换等基础功能。
 * 所有函数均为 static，仅限本文件内部调用，避免命名污染。
 *
 * 这些工具函数是整个系统的"基础设施层"，
 * 被上层的业务模块（资产、软件、服务、报表、系统）广泛依赖。
 * ================================================================ */

/**
 * clear_input - 清空标准输入缓冲区
 *
 * 功能：逐字符读取并丢弃 stdin 中直到下一个换行符（含）的所有字符。
 * 用途：在 scanf 之后调用，清除残留在缓冲区中的换行符，
 *       防止后续 fgets/read_line 读到空行。
 *
 * 设计说明：
 *   scanf("%d", &val) 只读取数字，不会消费行末的 '\n'。
 *   如果不清空，下一次 fgets 会立即读到这个 '\n' 导致跳过输入。
 */
static void clear_input(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { /* 逐字符消费直到换行或EOF */ }
}

/**
 * read_line - 安全读取一行用户输入
 *
 * 功能：使用 fgets 读取一行，自动去除末尾换行符，
 *       若输入超过缓冲区大小则自动清空多余字符。
 *
 * @param[out] buf   目标缓冲区，读取的字符串将存放于此
 * @param[in]  size  缓冲区大小（含 '\0' 空间）
 *
 * 安全性说明：
 *   fgets 最多读取 size-1 个字符，自动追加 '\0'，不会溢出。
 *   当输入超长时（len == size-1 且末尾无 '\n'），调用 clear_input()
 *   消费剩余字符，防止下次读取时读到残留数据。
 */
static void read_line(char *buf, int size)
{
    if (fgets(buf, size, stdin) != NULL) {
        int len = (int)strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';        /* 正常情况：去除末尾换行符 */
        } else {
            clear_input();              /* 输入超长：清空缓冲区残余字符 */
        }
    }
}

/**
 * print_line - 打印重复字符组成的分隔线
 *
 * @param[in] ch   要重复的字符（如 '='、'-'、'*'）
 * @param[in] len  重复次数
 */
static void print_line(char ch, int len)
{
    for (int i = 0; i < len; i++) {
        putchar(ch);
    }
    putchar('\n');
}

/**
 * print_title - 打印带装饰的居中标题
 *
 * 功能：用等号线包裹标题文字，自动计算居中偏移量，
 *       生成类似以下效果的标题框：
 *
 *   ============================================================
 *                          * 标题 *
 *   ============================================================
 *
 * @param[in] title  标题字符串
 */
static void print_title(const char *title)
{
    int len = 60;
    int tlen = (int)strlen(title);
    int pad = (len - tlen - 4) / 2;
    if (pad < 0) pad = 0;
    print_line('=', len);
    printf("%*s* %s *\n", pad, "", title);
    print_line('=', len);
}

/**
 * pause_screen - 暂停屏幕，等待用户按 Enter 继续
 *
 * 用途：在每次操作完成后调用，让用户有机会查看输出结果，
 *       避免菜单刷新后信息一闪而过。
 */
static void pause_screen(void)
{
    printf("\n按 Enter 键继续...");
    clear_input();
}

/**
 * status_str - 将资产状态码转换为中文描述字符串
 *
 * @param[in] s  AssetStatus 枚举值（0-3）
 * @return 对应的中文状态描述字符串，未知状态返回 "未知"
 *
 * 使用场景：表格显示、报表生成、统计输出
 */
static const char *status_str(int s)
{
    switch (s) {
        case STATUS_NORMAL: return "正常使用";
        case STATUS_REPAIR: return "维修中";
        case STATUS_SCRAP:  return "已报废";
        case STATUS_IDLE:   return "闲置";
        default:            return "未知";
    }
}

/**
 * service_status_str - 将服务状态码转换为中文描述字符串
 *
 * @param[in] s  ServiceStatus 枚举值（0-3）
 * @return 对应的中文状态描述字符串
 */
static const char *service_status_str(int s)
{
    switch (s) {
        case SvcPending: return "待处理";
        case SvcProcess: return "处理中";
        case SvcDone:    return "已完成";
        case SvcCancel:  return "已取消";
        default:         return "未知";
    }
}

/**
 * role_str - 将用户角色码转换为中文描述字符串
 *
 * @param[in] r  UserRole 枚举值（0 或 1）
 * @return "管理员" 或 "普通用户"
 */
static const char *role_str(int r)
{
    return r == ROLE_ADMIN ? "管理员" : "普通用户";
}

/**
 * get_date - 获取当前系统日期并格式化为字符串
 *
 * 功能：获取系统当前时间，格式化为 "YYYY-MM-DD" 格式。
 * 用途：自动填充报修日期、报表生成日期等。
 *
 * @param[out] buf   存放日期字符串的缓冲区
 * @param[in]  size  缓冲区大小
 */
static void get_date(char *buf, int size)
{
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    strftime(buf, size, "%Y-%m-%d", tm);
}

/**
 * next_id - 根据当前最大 ID 生成下一个自增 ID
 *
 * @param[in] current_max  当前链表中的最大 ID 值
 * @return current_max + 1
 *
 * 说明：使用"当前最大值+1"策略生成新 ID，简单且保证唯一。
 *       如果需要更健壮的 ID 生成（如删除后不重用），
 *       可改为全局自增计数器或 UUID。
 */
static int next_id(int current_max)
{
    return current_max + 1;
}

/* ======================== 链表内存释放函数 ========================
 *
 * 遍历各全局链表，逐节点释放（free），防止内存泄漏。
 * 在程序退出时由 cleanup_all() 统一调用。
 *
 * 释放模式统一为"保存后继 → 释放当前 → 前进"三步法，
 * 这是 C 语言链表释放的标准范式，避免释放当前节点后丢失后继指针。
 * ================================================================ */

/** free_assets - 释放资产链表所有节点 */
static void free_assets(void)
{
    AssetNode *p = g_assets;
    while (p) {
        AssetNode *tmp = p;   /* 暂存当前节点 */
        p = p->next;          /* 前进到下一个节点 */
        free(tmp);            /* 释放当前节点 */
    }
    g_assets = NULL;          /* 头指针置空，防止悬空引用 */
}

/** free_software - 释放软件链表所有节点 */
static void free_software(void)
{
    SoftwareNode *p = g_software;
    while (p) {
        SoftwareNode *tmp = p;
        p = p->next;
        free(tmp);
    }
    g_software = NULL;
}

/** free_services - 释放服务记录链表所有节点 */
static void free_services(void)
{
    ServiceNode *p = g_services;
    while (p) {
        ServiceNode *tmp = p;
        p = p->next;
        free(tmp);
    }
    g_services = NULL;
}

/** free_users - 释放用户链表所有节点 */
static void free_users(void)
{
    UserNode *p = g_users;
    while (p) {
        UserNode *tmp = p;
        p = p->next;
        free(tmp);
    }
    g_users = NULL;
}

/* ======================== 数据持久化 — 文件读写函数 ========================
 *
 * 【持久化策略】
 *   采用二进制文件存储，序列化时跳过 next 指针字段（仅写入数据部分），
 *   读取时逐条反序列化并以头插法重建链表。
 *
 * 【为什么选择二进制格式而非文本格式？】
 *   1. 性能：直接 fwrite/fread 结构体，无需解析文本
 *   2. 精度：double 类型无需担心浮点数格式化精度损失
 *   3. 简洁：代码量少，不易出错
 *
 * 【为什么跳过 next 指针？】
 *   指针值是进程的虚拟内存地址，不具备跨进程/跨次运行的意义。
 *   序列化时只保存"数据"，读取时重建"结构"（链表关系），
 *   这是序列化链表的标准做法。
 *
 * 【序列化大小计算】
 *   每条记录的写入大小 = sizeof(NodeType) - sizeof(NodeType*)
 *   即结构体总大小减去一个指针的大小（next 字段在末尾）。
 *
 * 【头插法的特性】
 *   加载后链表顺序与文件写入顺序相反。
 *   对于本系统而言，显示顺序不影响功能正确性。
 *   如需保持顺序，可改用尾插法（需维护尾指针）。
 * ====================================================================== */

/**
 * save_assets - 保存资产链表到二进制文件
 *
 * 遍历链表，将每个节点的数据部分（不含 next 指针）顺序写入文件。
 * 文件路径由宏 ASSET_FILE 指定。
 */
static void save_assets(void)
{
    FILE *fp = fopen(ASSET_FILE, "wb");
    if (!fp) {
        printf("  [错误] 无法打开资产数据文件进行写入！\n");
        return;
    }
    AssetNode *p = g_assets;
    while (p) {
        fwrite(p, sizeof(AssetNode) - sizeof(AssetNode *), 1, fp);
        p = p->next;
    }
    fclose(fp);
}

/**
 * load_assets - 从二进制文件加载资产数据
 *
 * 逐条读取并以头插法插入链表头部。
 * 文件不存在时静默返回（首次运行场景，此时将由 init_test_data 初始化）。
 */
static void load_assets(void)
{
    FILE *fp = fopen(ASSET_FILE, "rb");
    if (!fp) return;  /* 文件不存在是正常情况（首次运行） */
    AssetNode tmp;
    while (fread(&tmp, sizeof(AssetNode) - sizeof(AssetNode *), 1, fp) == 1) {
        AssetNode *node = (AssetNode *)malloc(sizeof(AssetNode));
        if (!node) { fclose(fp); return; }
        *node = tmp;              /* 复制数据部分 */
        node->next = g_assets;    /* 头插法：新节点指向原头节点 */
        g_assets = node;          /* 更新头指针 */
    }
    fclose(fp);
}

/** save_software - 保存软件链表到二进制文件 */
static void save_software(void)
{
    FILE *fp = fopen(SOFTWARE_FILE, "wb");
    if (!fp) {
        printf("  [错误] 无法打开软件数据文件进行写入！\n");
        return;
    }
    SoftwareNode *p = g_software;
    while (p) {
        fwrite(p, sizeof(SoftwareNode) - sizeof(SoftwareNode *), 1, fp);
        p = p->next;
    }
    fclose(fp);
}

/** load_software - 从二进制文件加载软件数据（头插法重建链表） */
static void load_software(void)
{
    FILE *fp = fopen(SOFTWARE_FILE, "rb");
    if (!fp) return;
    SoftwareNode tmp;
    while (fread(&tmp, sizeof(SoftwareNode) - sizeof(SoftwareNode *), 1, fp) == 1) {
        SoftwareNode *node = (SoftwareNode *)malloc(sizeof(SoftwareNode));
        if (!node) { fclose(fp); return; }
        *node = tmp;
        node->next = g_software;
        g_software = node;
    }
    fclose(fp);
}

/** save_services - 保存服务记录链表到二进制文件 */
static void save_services(void)
{
    FILE *fp = fopen(SERVICE_FILE, "wb");
    if (!fp) {
        printf("  [错误] 无法打开服务数据文件进行写入！\n");
        return;
    }
    ServiceNode *p = g_services;
    while (p) {
        fwrite(p, sizeof(ServiceNode) - sizeof(ServiceNode *), 1, fp);
        p = p->next;
    }
    fclose(fp);
}

/** load_services - 从二进制文件加载服务记录数据（头插法重建链表） */
static void load_services(void)
{
    FILE *fp = fopen(SERVICE_FILE, "rb");
    if (!fp) return;
    ServiceNode tmp;
    while (fread(&tmp, sizeof(ServiceNode) - sizeof(ServiceNode *), 1, fp) == 1) {
        ServiceNode *node = (ServiceNode *)malloc(sizeof(ServiceNode));
        if (!node) { fclose(fp); return; }
        *node = tmp;
        node->next = g_services;
        g_services = node;
    }
    fclose(fp);
}

/** save_users - 保存用户链表到二进制文件 */
static void save_users(void)
{
    FILE *fp = fopen(USER_FILE, "wb");
    if (!fp) {
        printf("  [错误] 无法打开用户数据文件进行写入！\n");
        return;
    }
    UserNode *p = g_users;
    while (p) {
        fwrite(p, sizeof(UserNode) - sizeof(UserNode *), 1, fp);
        p = p->next;
    }
    fclose(fp);
}

/** load_users - 从二进制文件加载用户数据（头插法重建链表） */
static void load_users(void)
{
    FILE *fp = fopen(USER_FILE, "rb");
    if (!fp) return;
    UserNode tmp;
    while (fread(&tmp, sizeof(UserNode) - sizeof(UserNode *), 1, fp) == 1) {
        UserNode *node = (UserNode *)malloc(sizeof(UserNode));
        if (!node) { fclose(fp); return; }
        *node = tmp;
        node->next = g_users;
        g_users = node;
    }
    fclose(fp);
}

/**
 * cleanup_all - 释放所有链表内存
 *
 * 程序退出前调用，遍历释放四条全局链表的全部节点。
 * 虽然操作系统会在进程结束时回收所有内存，
 * 但显式释放是良好的编程习惯，也有助于使用 Valgrind 等工具检测内存泄漏。
 */
static void cleanup_all(void)
{
    free_assets();
    free_software();
    free_services();
    free_users();
}

/**
 * save_all - 保存所有数据到文件
 *
 * 将四条链表分别序列化到对应的数据文件中。
 * 在每次数据变更后调用，确保数据持久化。
 */
static void save_all(void)
{
    save_assets();
    save_software();
    save_services();
    save_users();
}

/**
 * load_all - 从文件加载所有数据
 *
 * 从四个数据文件反序列化并重建链表。
 * 在程序启动时调用，恢复上次运行的数据状态。
 */
static void load_all(void)
{
    load_assets();
    load_software();
    load_services();
    load_users();
}

/* ======================== 测试数据初始化模块 ========================
 *
 * 首次运行时自动生成测试数据，便于系统开箱即用。
 * 测试数据规模：12条资产、5条软件、3条服务、2个用户。
 *
 * 设计思路：
 *   通过检查用户链表是否为空来判断是否为首次运行。
 *   已有数据时跳过初始化，避免重复添加。
 *   测试数据覆盖了多种类别、状态和场景，便于演示各项功能。
 * ================================================================== */

/**
 * has_test_data - 检查是否已有测试数据
 *
 * 通过判断用户链表是否为空来检测是否为首次运行。
 *
 * @return 非0 表示已有数据（跳过初始化），0 表示需要初始化
 */
static int has_test_data(void)
{
    return g_users != NULL;
}

/**
 * init_test_users - 初始化测试用户数据
 *
 * 创建两个默认用户：
 *   admin / 123456 / 管理员（拥有全部权限）
 *   user1 / 123456 / 普通用户（仅查看和添加）
 *
 * 使用尾插法保持创建顺序，便于理解。
 */
static void init_test_users(void)
{
    /*--- 创建管理员账号 ---*/
    UserNode *admin = (UserNode *)malloc(sizeof(UserNode));
    if (!admin) return;
    admin->id = 1;
    strcpy(admin->username, "admin");
    strcpy(admin->password, "123456");
    admin->role = ROLE_ADMIN;
    admin->next = NULL;
    g_users = admin;

    /*--- 创建普通用户账号 ---*/
    UserNode *u1 = (UserNode *)malloc(sizeof(UserNode));
    if (!u1) return;
    u1->id = 2;
    strcpy(u1->username, "user1");
    strcpy(u1->password, "123456");
    u1->role = ROLE_NORMAL;
    u1->next = NULL;
    admin->next = u1;
}

/**
 * init_test_assets - 初始化测试资产数据（12条记录）
 *
 * 涵盖计算机、外设、网络设备、服务器、电源设备等多个类别，
 * 包含正常、闲置、维修等多种状态，便于演示各项统计和查询功能。
 *
 * 测试数据设计要点：
 *   - 覆盖所有资产类别（计算机、外设、网络设备、服务器、电源设备）
 *   - 覆盖多种状态（正常、闲置、维修）
 *   - 价格跨度大（800 ~ 45000），便于排序功能演示
 *   - 不同使用人和存放位置，便于查询功能演示
 */
static void init_test_assets(void)
{
    const char *names[] = {
        "台式电脑", "笔记本电脑", "打印机", "交换机", "服务器",
        "显示器", "投影仪", "路由器", "UPS电源", "扫描仪",
        "无线AP", "台式电脑"
    };
    const char *types[] = {
        "计算机", "计算机", "外设", "网络设备", "服务器",
        "外设", "外设", "网络设备", "电源设备", "外设",
        "网络设备", "计算机"
    };
    const char *brands[] = {
        "联想", "戴尔", "惠普", "华为", "浪潮",
        "三星", "爱普生", "TP-LINK", "山特", "佳能",
        "锐捷", "华硕"
    };
    const char *models[] = {
        "ThinkCentre M920", "Latitude 5520", "LaserJet Pro", "S5735", "NF5280M6",
        "S24R35", "CB-FH06", "TL-SG2210P", "C3KS", "DR-C225",
        "RG-AP730", "VivoPC"
    };
    const char *locations[] = {
        "A301办公室", "B205实验室", "A102文印室", "C101机房", "C101机房",
        "B205实验室", "A201会议室", "C101机房", "C101机房", "A102文印室",
        "B区走廊", "A302办公室"
    };
    const char *users[] = {
        "张三", "李四", "王五", "管理员", "管理员",
        "赵六", "孙七", "管理员", "管理员", "王五",
        "管理员", "钱八"
    };
    const char *dates[] = {
        "2023-03-15", "2023-06-20", "2022-11-08", "2024-01-10", "2023-09-25",
        "2024-02-14", "2022-07-30", "2024-03-05", "2023-12-01", "2023-04-18",
        "2024-05-20", "2024-06-10"
    };
    double prices[] = {
        5500.0, 7200.0, 2800.0, 3500.0, 45000.0,
        1800.0, 6500.0, 800.0, 3200.0, 4500.0,
        1200.0, 4800.0
    };
    int statuses[] = {
        STATUS_NORMAL, STATUS_NORMAL, STATUS_NORMAL, STATUS_NORMAL, STATUS_NORMAL,
        STATUS_IDLE, STATUS_NORMAL, STATUS_NORMAL, STATUS_NORMAL, STATUS_REPAIR,
        STATUS_NORMAL, STATUS_NORMAL
    };
    const char *serials[] = {
        "SN20230315001", "SN20230620002", "SN20221108003", "SN20240110004", "SN20230925005",
        "SN20240214006", "SN20220730007", "SN20240305008", "SN20231201009", "SN20230418010",
        "SN20240520011", "SN20240610012"
    };

    int count = 12;
    AssetNode *tail = NULL;
    for (int i = 0; i < count; i++) {
        AssetNode *node = (AssetNode *)malloc(sizeof(AssetNode));
        if (!node) return;
        node->id = i + 1;
        strcpy(node->name, names[i]);
        strcpy(node->type, types[i]);
        strcpy(node->brand, brands[i]);
        strcpy(node->model, models[i]);
        strcpy(node->serial, serials[i]);
        strcpy(node->purchase_date, dates[i]);
        node->price = prices[i];
        node->status = statuses[i];
        strcpy(node->location, locations[i]);
        strcpy(node->user, users[i]);
        node->next = NULL;
        /* 使用尾插法保持数据顺序与数组一致 */
        if (!g_assets) {
            g_assets = node;
            tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
    }
}

/**
 * init_test_software - 初始化测试软件数据（5条记录）
 *
 * 包含操作系统、办公套件、专业软件等，分别关联到不同资产。
 * 覆盖了许可证管理和有效期追踪的典型使用场景。
 */
static void init_test_software(void)
{
    const char *names[] = {
        "Windows 11 专业版", "Microsoft Office 2021", "Adobe Photoshop",
        "MATLAB R2024a", "VMware Workstation"
    };
    const char *versions[] = { "23H2", "2021", "25.0", "R2024a", "17.5" };
    const char *licenses[] = {
        "WIN-PRO-2023-001", "OFF-2021-002", "ADO-PS-003",
        "MAT-R24-004", "VMW-17-005"
    };
    const char *installs[] = { "2023-04-01", "2023-04-01", "2023-06-25", "2024-02-10", "2024-01-15" };
    const char *expires[] = { "2028-04-01", "2026-04-01", "2025-06-25", "2025-02-10", "2026-01-15" };
    int asset_ids[] = { 1, 1, 2, 6, 5 };  /* 分别关联到不同的硬件资产 */

    SoftwareNode *tail = NULL;
    for (int i = 0; i < 5; i++) {
        SoftwareNode *node = (SoftwareNode *)malloc(sizeof(SoftwareNode));
        if (!node) return;
        node->id = i + 1;
        strcpy(node->name, names[i]);
        strcpy(node->version, versions[i]);
        strcpy(node->license, licenses[i]);
        strcpy(node->install_date, installs[i]);
        strcpy(node->expire_date, expires[i]);
        node->asset_id = asset_ids[i];
        node->next = NULL;
        if (!g_software) {
            g_software = node;
            tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
    }
}

/**
 * init_test_services - 初始化测试服务记录（3条工单）
 *
 * 覆盖三种典型状态：处理中、已完成、待处理。
 * 其中"已完成"的记录关联了维修状态的资产，用于演示状态联动。
 */
static void init_test_services(void)
{
    ServiceNode *tail = NULL;

    /*--- 工单1：扫描仪硬件故障，处理中 ---*/
    ServiceNode *s1 = (ServiceNode *)malloc(sizeof(ServiceNode));
    if (!s1) return;
    s1->id = 1; s1->asset_id = 10;
    strcpy(s1->fault_type, "硬件故障");
    strcpy(s1->fault_desc, "扫描仪进纸卡纸，无法正常扫描");
    strcpy(s1->report_date, "2024-05-10");
    strcpy(s1->handler, "技术员小刘");
    s1->status = SvcProcess;
    strcpy(s1->resolve_date, "");
    s1->next = NULL;
    g_services = s1; tail = s1;

    /*--- 工单2：打印机硬件故障，已完成 ---*/
    ServiceNode *s2 = (ServiceNode *)malloc(sizeof(ServiceNode));
    if (!s2) return;
    s2->id = 2; s2->asset_id = 3;
    strcpy(s2->fault_type, "硬件故障");
    strcpy(s2->fault_desc, "打印机硒鼓漏粉，打印出现黑条");
    strcpy(s2->report_date, "2024-05-08");
    strcpy(s2->handler, "技术员小王");
    s2->status = SvcDone;
    strcpy(s2->resolve_date, "2024-05-12");
    s2->next = NULL;
    tail->next = s2; tail = s2;

    /*--- 工单3：电脑软件故障，待处理 ---*/
    ServiceNode *s3 = (ServiceNode *)malloc(sizeof(ServiceNode));
    if (!s3) return;
    s3->id = 3; s3->asset_id = 1;
    strcpy(s3->fault_type, "软件故障");
    strcpy(s3->fault_desc, "系统蓝屏，疑似内存或驱动问题");
    strcpy(s3->report_date, "2024-05-14");
    strcpy(s3->handler, "");
    s3->status = SvcPending;
    strcpy(s3->resolve_date, "");
    s3->next = NULL;
    tail->next = s3; tail = s3;
}

/**
 * init_test_data - 统一初始化所有测试数据
 *
 * 首次运行时调用，依次初始化用户、资产、软件、服务数据，
 * 然后持久化到文件。已有数据时直接跳过。
 */
static void init_test_data(void)
{
    if (has_test_data()) return;  /* 已有数据，跳过初始化 */
    init_test_users();
    init_test_assets();
    init_test_software();
    init_test_services();
    save_all();
    printf("  [系统] 测试数据已初始化（12条资产、5条软件、3条服务记录、2个用户）\n");
}

/* ======================== 登录认证模块 ========================
 *
 * 实现基于用户名/密码的登录认证，允许最多 3 次尝试。
 * 认证成功后设置全局用户上下文（ID、角色、用户名），
 * 供后续权限控制函数使用。
 *
 * 安全说明：
 *   - 允许 3 次尝试，防止暴力破解（虽然教学项目未做锁定机制）
 *   - 密码明文比对（生产环境应使用哈希比对）
 *   - 登录成功后记录用户会话信息，后续操作基于此做权限判断
 * ============================================================== */

/**
 * find_user - 在用户链表中按用户名查找用户节点
 *
 * 算法：线性遍历链表，逐个比较用户名字符串。
 * 时间复杂度：O(n)，n 为用户数量。
 *
 * @param[in] username  要查找的用户名
 * @return 匹配的 UserNode 指针，未找到返回 NULL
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
 * login - 用户登录交互函数
 *
 * 功能：提示输入用户名和密码，最多允许 3 次尝试。
 *       登录成功后将用户信息写入全局变量。
 *
 * 流程：
 *   1. 显示登录提示（含剩余尝试次数）
 *   2. 读取用户名和密码
 *   3. 在用户链表中查找匹配的用户
 *   4. 验证密码是否正确
 *   5. 成功：设置全局会话信息，返回 1
 *   6. 失败：减少尝试次数，回到步骤 1
 *
 * @return 1 登录成功，0 登录失败（超过尝试次数）
 */
static int login(void)
{
    char username[MAX_STR], password[MAX_STR];
    int attempts = 3;  /* 最大尝试次数 */

    while (attempts > 0) {
        printf("\n");
        print_line('-', 50);
        printf("  用户登录（剩余%d次机会）\n", attempts);
        print_line('-', 50);
        printf("  用户名: ");
        read_line(username, MAX_STR);
        printf("  密  码: ");
        read_line(password, MAX_STR);

        UserNode *u = find_user(username);
        if (u && strcmp(u->password, password) == 0) {
            /* 登录成功：设置全局会话上下文 */
            g_cur_uid = u->id;
            g_cur_role = u->role;
            strcpy(g_cur_user, u->username);
            printf("\n  [OK] 登录成功！欢迎 %s（%s）\n",
                   u->username, role_str(u->role));
            return 1;
        }
        attempts--;
        printf("  [X] 用户名或密码错误！\n");
    }
    printf("\n  登录失败次数过多，程序退出。\n");
    return 0;
}

/* ======================== 修改密码模块 ======================== */

/**
 * change_password - 修改当前登录用户的密码
 *
 * 流程：
 *   1. 验证旧密码是否正确
 *   2. 输入新密码
 *   3. 再次输入新密码确认
 *   4. 校验两次输入是否一致
 *   5. 校验密码长度（≥3位）
 *   6. 更新密码并持久化
 *
 * 安全设计：
 *   - 必须先验证旧密码，防止他人趁用户离开时篡改
 *   - 要求二次确认，防止输入错误
 *   - 修改后立即保存到文件，确保持久化
 */
static void change_password(void)
{
    char old_pw[MAX_STR], new_pw[MAX_STR], confirm[MAX_STR];

    print_title("修改密码");
    printf("  请输入旧密码: ");
    read_line(old_pw, MAX_STR);

    /*--- 步骤1：验证旧密码 ---*/
    UserNode *u = find_user(g_cur_user);
    if (!u || strcmp(u->password, old_pw) != 0) {
        printf("  [X] 旧密码错误！\n");
        return;
    }

    /*--- 步骤2-3：输入并确认新密码 ---*/
    printf("  请输入新密码: ");
    read_line(new_pw, MAX_STR);
    printf("  请确认新密码: ");
    read_line(confirm, MAX_STR);

    /*--- 步骤4-5：校验一致性与长度 ---*/
    if (strcmp(new_pw, confirm) != 0) {
        printf("  [X] 两次输入的密码不一致！\n");
        return;
    }
    if (strlen(new_pw) < 3) {
        printf("  [X] 密码长度不能少于3位！\n");
        return;
    }

    /*--- 步骤6：更新并持久化 ---*/
    strcpy(u->password, new_pw);
    save_users();
    printf("  [OK] 密码修改成功！\n");
}

/* ======================== 资产管理模块 ========================
 *
 * 提供 IT 设备资产的完整 CRUD 操作，以及按价格排序、
 * 按状态/类别统计等分析功能。这是系统的核心模块。
 *
 * 权限控制：
 *   - 普通用户：查看、添加、修改、查询、统计、排序
 *   - 管理员：额外拥有删除权限
 *
 * 数据结构：使用单链表（g_assets）存储，支持动态增删。
 * 持久化：每次增删改操作后立即调用 save_assets() 写入文件。
 * ============================================================== */

/**
 * asset_count - 获取资产链表节点总数
 *
 * @return 链表中的资产记录条数
 * 时间复杂度：O(n)
 */
static int asset_count(void)
{
    int cnt = 0;
    AssetNode *p = g_assets;
    while (p) { cnt++; p = p->next; }
    return cnt;
}

/**
 * asset_max_id - 获取资产链表中的最大 ID
 *
 * 遍历整个链表找到最大 id 值，用于 next_id() 生成新编号。
 *
 * @return 当前最大 ID 值（链表为空时返回 0）
 * 时间复杂度：O(n)
 */
static int asset_max_id(void)
{
    int max = 0;
    AssetNode *p = g_assets;
    while (p) {
        if (p->id > max) max = p->id;
        p = p->next;
    }
    return max;
}

/**
 * find_asset - 按 ID 查找资产节点
 *
 * 算法：线性遍历链表，逐个比较 ID。
 * 时间复杂度：O(n)
 *
 * @param[in] id  要查找的资产编号
 * @return 匹配的 AssetNode 指针，未找到返回 NULL
 */
static AssetNode *find_asset(int id)
{
    AssetNode *p = g_assets;
    while (p) {
        if (p->id == id) return p;
        p = p->next;
    }
    return NULL;
}

/**
 * print_asset - 打印单条资产记录（表格行格式）
 *
 * 输出格式与 print_asset_header() 定义的表头对齐。
 *
 * @param[in] a  要打印的资产节点指针
 */
static void print_asset(const AssetNode *a)
{
    printf("  | %-4d | %-8s | %-6s | %-6s | %-16s | %-12s | %8.0f | %-6s | %-10s | %-6s |\n",
           a->id, a->name, a->type, a->brand, a->model,
           a->purchase_date, a->price, status_str(a->status),
           a->location, a->user);
}

/** print_asset_header - 打印资产表格表头（含列名和分隔线） */
static void print_asset_header(void)
{
    printf("  +------+----------+--------+--------+------------------+--------------+----------+--------+------------+--------+\n");
    printf("  | 编号 | 名称     | 类别   | 品牌   | 型号             | 采购日期     | 价格(元) | 状态   | 位置       | 使用人 |\n");
    printf("  +------+----------+--------+--------+------------------+--------------+----------+--------+------------+--------+\n");
}

/** print_asset_footer - 打印资产表格底部边框 */
static void print_asset_footer(void)
{
    printf("  +------+----------+--------+--------+------------------+--------------+----------+--------+------------+--------+\n");
}

/**
 * show_all_assets - 显示所有资产记录
 *
 * 遍历链表并以表格形式打印全部资产信息，末尾显示总条数。
 * 用于资产列表查看、删除前确认等场景。
 */
static void show_all_assets(void)
{
    print_title("资产列表");
    if (!g_assets) {
        printf("  暂无资产数据。\n");
        return;
    }
    print_asset_header();
    AssetNode *p = g_assets;
    while (p) {
        print_asset(p);
        p = p->next;
    }
    print_asset_footer();
    printf("  共 %d 条资产记录。\n", asset_count());
}

/**
 * add_asset - 交互式添加新资产
 *
 * 流程：
 *   1. 分配新节点内存
 *   2. 自动生成 ID（当前最大值 + 1）
 *   3. 逐项提示用户输入资产信息
 *   4. 以头插法插入链表头部（O(1) 操作）
 *   5. 持久化到文件
 *
 * 设计说明：
 *   使用头插法而非尾插法，因为添加操作不需要遍历到链表末尾，
 *   时间复杂度为 O(1)，而尾插法需要 O(n) 遍历。
 *   链表顺序对功能无影响（显示时遍历全部节点）。
 */
static void add_asset(void)
{
    AssetNode *node = (AssetNode *)malloc(sizeof(AssetNode));
    if (!node) {
        printf("  [错误] 内存分配失败！\n");
        return;
    }
    print_title("添加资产");
    node->id = next_id(asset_max_id());
    printf("  资产名称: "); read_line(node->name, MAX_STR);
    printf("  资产类别: "); read_line(node->type, MAX_STR);
    printf("  品    牌: "); read_line(node->brand, MAX_STR);
    printf("  型    号: "); read_line(node->model, MAX_STR);
    printf("  序 列 号: "); read_line(node->serial, MAX_STR);
    printf("  采购日期: "); read_line(node->purchase_date, MAX_STR);
    printf("  采购价格: "); scanf("%lf", &node->price); clear_input();
    printf("  状态(0正常/1维修/2报废/3闲置): ");
    scanf("%d", &node->status); clear_input();
    printf("  存放位置: "); read_line(node->location, MAX_STR);
    printf("  使 用 人: "); read_line(node->user, MAX_STR);

    /* 头插法：新节点插入链表头部，O(1) 时间复杂度 */
    node->next = g_assets;
    g_assets = node;
    save_assets();
    printf("\n  [OK] 资产添加成功！编号: %d\n", node->id);
}

/**
 * delete_asset - 删除指定资产（仅管理员可用）
 *
 * 流程：
 *   1. 权限检查（仅管理员可执行）
 *   2. 显示资产列表供选择
 *   3. 输入要删除的资产编号
 *   4. 在链表中查找目标节点及其前驱
 *   5. 二次确认（防止误删）
 *   6. 从链表中摘除节点 → 释放内存 → 持久化
 *
 * 链表删除算法：
 *   遍历链表，维护 prev(前驱) 和 p(当前) 两个指针。
 *   找到目标后：prev->next = p->next（摘除节点）
 *   特殊情况：目标是头节点时，直接更新 g_assets。
 */
static void delete_asset(void)
{
    if (g_cur_role != ROLE_ADMIN) {
        printf("  [X] 权限不足，仅管理员可删除资产！\n");
        return;
    }
    show_all_assets();
    if (!g_assets) return;

    int id;
    printf("  请输入要删除的资产编号: ");
    scanf("%d", &id); clear_input();

    /*--- 遍历查找目标节点及其前驱 ---*/
    AssetNode *prev = NULL, *p = g_assets;
    while (p && p->id != id) { prev = p; p = p->next; }
    if (!p) {
        printf("  [X] 未找到编号为 %d 的资产！\n", id);
        return;
    }

    /*--- 二次确认，防止误删 ---*/
    printf("  确认删除资产 [%d] %s %s？(y/n): ",
           p->id, p->name, p->model);
    char confirm[8];
    read_line(confirm, 8);
    if (confirm[0] != 'y' && confirm[0] != 'Y') {
        printf("  已取消删除。\n");
        return;
    }

    /*--- 从链表中摘除节点 ---*/
    if (prev) prev->next = p->next;   /* 非头节点：前驱跳过当前节点 */
    else g_assets = p->next;           /* 头节点：更新链表头指针 */
    free(p);                           /* 释放节点内存 */
    save_assets();                     /* 持久化变更 */
    printf("  [OK] 资产删除成功！\n");
}

/**
 * modify_asset - 修改资产信息
 *
 * 支持修改资产名称、存放位置、使用人和状态。
 * 采用"回车跳过"模式：直接回车保留原值，输入新值则覆盖。
 *
 * 设计说明：
 *   "回车跳过"模式减少了用户的输入负担，
 *   只需修改需要变更的字段，其余保持不变。
 */
static void modify_asset(void)
{
    show_all_assets();
    if (!g_assets) return;

    int id;
    printf("  请输入要修改的资产编号: ");
    scanf("%d", &id); clear_input();

    AssetNode *a = find_asset(id);
    if (!a) {
        printf("  [X] 未找到编号为 %d 的资产！\n", id);
        return;
    }

    /*--- 显示当前信息供参考 ---*/
    printf("\n  当前信息: 名称=%s, 类别=%s, 品牌=%s, 型号=%s\n",
           a->name, a->type, a->brand, a->model);
    printf("  位置=%s, 使用人=%s, 状态=%s\n",
           a->location, a->user, status_str(a->status));

    /*--- 回车跳过模式：输入为空时保留原值 ---*/
    char buf[MAX_STR];

    printf("\n  资产名称[%s]: ", a->name);
    read_line(buf, MAX_STR);
    if (strlen(buf) > 0) strcpy(a->name, buf);

    printf("  存放位置[%s]: ", a->location);
    read_line(buf, MAX_STR);
    if (strlen(buf) > 0) strcpy(a->location, buf);

    printf("  使 用 人[%s]: ", a->user);
    read_line(buf, MAX_STR);
    if (strlen(buf) > 0) strcpy(a->user, buf);

    printf("  状态(0正常/1维修/2报废/3闲置)[%d]: ", a->status);
    read_line(buf, MAX_STR);
    if (strlen(buf) > 0) a->status = atoi(buf);

    save_assets();
    printf("  [OK] 资产信息修改成功！\n");
}

/**
 * search_asset_by_name - 按名称/品牌/型号/类别进行模糊查询
 *
 * 使用 strstr 进行子串匹配，支持部分关键字搜索。
 * 用户输入的关键字只要出现在资产的名称、型号、品牌或类别中，
 * 即视为匹配成功。
 *
 * 时间复杂度：O(n * m)，n 为资产数量，m 为关键字长度。
 */
static void search_asset_by_name(void)
{
    char keyword[MAX_STR];
    printf("  请输入查询关键字: ");
    read_line(keyword, MAX_STR);

    print_asset_header();
    int found = 0;
    AssetNode *p = g_assets;
    while (p) {
        /* 多字段子串匹配：名称、型号、品牌、类别中任意匹配即命中 */
        if (strstr(p->name, keyword) || strstr(p->model, keyword) ||
            strstr(p->brand, keyword) || strstr(p->type, keyword)) {
            print_asset(p);
            found++;
        }
        p = p->next;
    }
    print_asset_footer();
    printf("  共找到 %d 条匹配记录。\n", found);
}

/**
 * search_asset_by_type - 按资产类别精确查询
 *
 * 使用 strcmp 进行精确匹配（区分大小写）。
 * 与模糊查询不同，类别查询要求完全一致。
 */
static void search_asset_by_type(void)
{
    char type[MAX_STR];
    printf("  请输入资产类别: ");
    read_line(type, MAX_STR);

    print_asset_header();
    int found = 0;
    AssetNode *p = g_assets;
    while (p) {
        if (strcmp(p->type, type) == 0) {
            print_asset(p);
            found++;
        }
        p = p->next;
    }
    print_asset_footer();
    printf("  共找到 %d 条匹配记录。\n", found);
}

/**
 * search_asset - 资产查询子菜单
 *
 * 提供两种查询模式：
 *   1. 模糊查询 — 按名称/品牌/型号/类别进行子串匹配
 *   2. 精确查询 — 按类别进行精确匹配
 */
static void search_asset(void)
{
    print_title("资产查询");
    printf("  1. 按名称/品牌/型号查询\n");
    printf("  2. 按类别查询\n");
    printf("  0. 返回\n");
    printf("  请选择: ");

    int ch;
    scanf("%d", &ch); clear_input();
    switch (ch) {
        case 1: search_asset_by_name(); break;
        case 2: search_asset_by_type(); break;
        default: break;
    }
}

/**
 * asset_statistics - 资产统计分析
 *
 * 统计维度：
 *   - 按状态分类：正常使用/维修中/已报废/闲置的数量
 *   - 总价值与平均单价
 *   - 按类别统计：各类别的数量和总价值
 *
 * 算法说明（按类别统计）：
 *   采用"首次出现判定法"避免重复统计：
 *   遍历链表，对每个节点检查它是否是该类别第一次出现的位置。
 *   判定方法：向前遍历，如果在当前节点之前没有同类别节点，
 *   则当前节点是该类别的首次出现，此时才进行统计。
 *
 * 时间复杂度：O(n2)（两层嵌套遍历），适用于中小规模数据。
 * 如需优化，可使用哈希表记录已统计的类别，降至 O(n)。
 */
static void asset_statistics(void)
{
    print_title("资产统计");
    int total = 0, normal = 0, repair = 0, scrap = 0, idle = 0;
    double total_price = 0.0;

    /*--- 第一轮遍历：按状态分类计数 + 累加总价值 ---*/
    AssetNode *p = g_assets;
    while (p) {
        total++;
        total_price += p->price;
        switch (p->status) {
            case STATUS_NORMAL: normal++; break;
            case STATUS_REPAIR: repair++; break;
            case STATUS_SCRAP:  scrap++;  break;
            case STATUS_IDLE:   idle++;   break;
        }
        p = p->next;
    }

    printf("  资产总数:     %d\n", total);
    printf("  正常使用:     %d\n", normal);
    printf("  维修中:       %d\n", repair);
    printf("  已报废:       %d\n", scrap);
    printf("  闲置:         %d\n", idle);
    printf("  资产总价值:   %.2f 元\n", total_price);
    printf("  平均单价:     %.2f 元\n", total > 0 ? total_price / total : 0.0);

    /*--- 第二轮遍历：按类别统计 ---
     * 算法：遍历链表，对每个节点检查它是否是该类别第一次出现的位置
     * （通过向前比较指针来判断），仅首次出现时才统计该类别。
     * 这种方法避免了额外的数据结构（如哈希表），代码简洁。
     */
    printf("\n  --- 按类别统计 ---\n");
    AssetNode *cat = g_assets;
    while (cat) {
        int cnt = 0;
        double sum = 0;

        /* 检查 cat 是否是该类别的首次出现 */
        AssetNode *prev = g_assets;
        int already = 0;
        while (prev != cat) {
            if (strcmp(prev->type, cat->type) == 0) {
                already = 1;   /* 前面已有同类节点，跳过统计 */
                break;
            }
            prev = prev->next;
        }

        if (!already) {
            /* 统计该类别所有节点的数量和总价值 */
            AssetNode *q = g_assets;
            while (q) {
                if (strcmp(q->type, cat->type) == 0) {
                    cnt++;
                    sum += q->price;
                }
                q = q->next;
            }
            printf("  %-10s  数量: %d  总价值: %.2f 元\n",
                   cat->type, cnt, sum);
        }
        cat = cat->next;
    }
}

/**
 * sort_assets_by_price - 按价格降序排列资产
 *
 * 算法：选择排序（Selection Sort）
 *
 * 步骤：
 *   1. 链表 → 指针数组：将链表节点指针转存到临时数组
 *   2. 选择排序：对数组执行降序选择排序
 *   3. 数组 → 重建链表：按排序后顺序重新链接节点
 *
 * 为什么使用选择排序？
 *   1. 实现简单，代码量少
 *   2. 对于教学项目的数据规模（几十到几百条），性能足够
 *   3. 原地排序（指针数组内交换），空间复杂度 O(n)
 *
 * 为什么先转为数组再排序？
 *   链表上实现排序需要频繁修改指针，容易出错。
 *   转为数组后可以使用下标随机访问，排序逻辑更清晰。
 *   排序完成后再重建链表，步骤分明。
 *
 * 时间复杂度：O(n2)
 * 空间复杂度：O(n)（指针数组）
 */
static void sort_assets_by_price(void)
{
    int cnt = asset_count();
    if (cnt < 2) {
        printf("  数据不足，无需排序。\n");
        return;
    }

    /*--- 步骤1：链表 → 指针数组 ---*/
    AssetNode **arr = (AssetNode **)malloc(cnt * sizeof(AssetNode *));
    if (!arr) return;

    AssetNode *p = g_assets;
    for (int i = 0; i < cnt; i++) {
        arr[i] = p;
        p = p->next;
    }

    /*--- 步骤2：选择排序（降序）---
     * 每轮找到未排序部分的最大值，放到已排序部分的末尾 */
    for (int i = 0; i < cnt - 1; i++) {
        int max_idx = i;
        for (int j = i + 1; j < cnt; j++) {
            if (arr[j]->price > arr[max_idx]->price)
                max_idx = j;
        }
        if (max_idx != i) {
            AssetNode *tmp = arr[i];
            arr[i] = arr[max_idx];
            arr[max_idx] = tmp;
        }
    }

    /*--- 步骤3：数组 → 重建链表 ---*/
    for (int i = 0; i < cnt - 1; i++) arr[i]->next = arr[i + 1];
    arr[cnt - 1]->next = NULL;
    g_assets = arr[0];
    free(arr);

    save_assets();
    printf("  [OK] 资产已按价格降序排列！\n");
    show_all_assets();
}

/**
 * asset_menu - 资产管理子菜单
 *
 * 循环显示操作选项，直到用户选择返回。
 * 支持：查看、添加、修改、删除、查询、统计、排序。
 */
static void asset_menu(void)
{
    int choice;
    while (1) {
        printf("\n");
        print_title("资产管理");
        printf("  1. 查看所有资产\n");
        printf("  2. 添加资产\n");
        printf("  3. 修改资产\n");
        printf("  4. 删除资产（仅管理员）\n");
        printf("  5. 查询资产\n");
        printf("  6. 资产统计\n");
        printf("  7. 按价格排序\n");
        printf("  0. 返回主菜单\n");
        printf("  请选择: ");
        scanf("%d", &choice); clear_input();

        switch (choice) {
            case 1: show_all_assets();       break;
            case 2: add_asset();             break;
            case 3: modify_asset();          break;
            case 4: delete_asset();          break;
            case 5: search_asset();          break;
            case 6: asset_statistics();      break;
            case 7: sort_assets_by_price();  break;
            case 0: return;
            default: printf("  无效选项！\n");
        }
        if (choice != 0) pause_screen();
    }
}

/* ======================== 软件管理模块 ========================
 *
 * 管理安装在各资产上的软件资产，包括许可证信息和有效期追踪。
 * 通过 asset_id 字段与资产模块关联（外键关系）。
 *
 * 功能：查看、添加、修改、删除、查询软件记录。
 * ============================================================== */

/** software_count - 获取软件链表节点总数 */
static int software_count(void)
{
    int cnt = 0;
    SoftwareNode *p = g_software;
    while (p) { cnt++; p = p->next; }
    return cnt;
}

/** software_max_id - 获取软件链表中的最大 ID */
static int software_max_id(void)
{
    int max = 0;
    SoftwareNode *p = g_software;
    while (p) {
        if (p->id > max) max = p->id;
        p = p->next;
    }
    return max;
}

/**
 * find_software - 按 ID 查找软件节点
 *
 * @param[in] id  软件编号
 * @return 匹配的 SoftwareNode 指针，未找到返回 NULL
 */
static SoftwareNode *find_software(int id)
{
    SoftwareNode *p = g_software;
    while (p) {
        if (p->id == id) return p;
        p = p->next;
    }
    return NULL;
}

/** print_software_header - 打印软件表格表头 */
static void print_software_header(void)
{
    printf("  +------+------------------+--------+------------------+------------+------------+--------+\n");
    printf("  | 编号 | 名称             | 版本   | 许可证           | 安装日期   | 到期日期   |资产编号|\n");
    printf("  +------+------------------+--------+------------------+------------+------------+--------+\n");
}

/** print_software - 打印单条软件记录（表格行格式） */
static void print_software(const SoftwareNode *s)
{
    printf("  | %-4d | %-16s | %-6s | %-16s | %-10s | %-10s | %-6d |\n",
           s->id, s->name, s->version, s->license,
           s->install_date, s->expire_date, s->asset_id);
}

/** print_software_footer - 打印软件表格底部边框 */
static void print_software_footer(void)
{
    printf("  +------+------------------+--------+------------------+------------+------------+--------+\n");
}

/**
 * show_all_software - 显示所有软件记录
 *
 * 以表格形式展示全部软件资产，末尾显示总条数。
 */
static void show_all_software(void)
{
    print_title("软件列表");
    if (!g_software) {
        printf("  暂无软件数据。\n");
        return;
    }
    print_software_header();
    SoftwareNode *p = g_software;
    while (p) {
        print_software(p);
        p = p->next;
    }
    print_software_footer();
    printf("  共 %d 条软件记录。\n", software_count());
}

/**
 * add_software - 交互式添加新软件记录
 *
 * 流程：分配内存 → 自动生成 ID → 输入信息 → 头插法插入 → 持久化
 */
static void add_software(void)
{
    SoftwareNode *node = (SoftwareNode *)malloc(sizeof(SoftwareNode));
    if (!node) { printf("  [错误] 内存分配失败！\n"); return; }

    print_title("添加软件");
    node->id = next_id(software_max_id());
    printf("  软件名称: "); read_line(node->name, MAX_STR);
    printf("  版 本 号: "); read_line(node->version, MAX_STR);
    printf("  许 可 证: "); read_line(node->license, MAX_STR);
    printf("  安装日期: "); read_line(node->install_date, MAX_STR);
    printf("  到期日期: "); read_line(node->expire_date, MAX_STR);
    printf("  关联资产编号: "); scanf("%d", &node->asset_id); clear_input();

    /* 头插法插入链表头部 */
    node->next = g_software;
    g_software = node;
    save_software();
    printf("\n  [OK] 软件添加成功！编号: %d\n", node->id);
}

/**
 * delete_software - 删除指定软件记录
 *
 * 按编号查找并从链表中摘除节点，释放内存后持久化。
 */
static void delete_software(void)
{
    show_all_software();
    if (!g_software) return;

    int id;
    printf("  请输入要删除的软件编号: ");
    scanf("%d", &id); clear_input();

    /*--- 遍历查找目标节点及其前驱 ---*/
    SoftwareNode *prev = NULL, *p = g_software;
    while (p && p->id != id) { prev = p; p = p->next; }
    if (!p) {
        printf("  [X] 未找到编号为 %d 的软件！\n", id);
        return;
    }

    /*--- 从链表中摘除节点 ---*/
    if (prev) prev->next = p->next;
    else g_software = p->next;
    free(p);
    save_software();
    printf("  [OK] 软件删除成功！\n");
}

/**
 * modify_software - 修改软件信息
 *
 * 支持修改名称、版本号和到期日期。
 * 采用"回车跳过"模式，输入为空时保留原值。
 */
static void modify_software(void)
{
    show_all_software();
    if (!g_software) return;

    int id;
    printf("  请输入要修改的软件编号: ");
    scanf("%d", &id); clear_input();

    SoftwareNode *s = find_software(id);
    if (!s) {
        printf("  [X] 未找到编号为 %d 的软件！\n", id);
        return;
    }
    printf("\n  当前: 名称=%s, 版本=%s, 到期=%s\n",
           s->name, s->version, s->expire_date);

    /*--- 回车跳过模式 ---*/
    char buf[MAX_STR];

    printf("  软件名称[%s]: ", s->name);
    read_line(buf, MAX_STR);
    if (strlen(buf) > 0) strcpy(s->name, buf);

    printf("  版 本 号[%s]: ", s->version);
    read_line(buf, MAX_STR);
    if (strlen(buf) > 0) strcpy(s->version, buf);

    printf("  到期日期[%s]: ", s->expire_date);
    read_line(buf, MAX_STR);
    if (strlen(buf) > 0) strcpy(s->expire_date, buf);

    save_software();
    printf("  [OK] 软件信息修改成功！\n");
}

/**
 * search_software - 按关键字查询软件
 *
 * 支持在软件名称和许可证号中进行子串模糊匹配。
 */
static void search_software(void)
{
    char keyword[MAX_STR];
    printf("  请输入查询关键字: ");
    read_line(keyword, MAX_STR);

    print_title("软件查询结果");
    print_software_header();
    int found = 0;
    SoftwareNode *p = g_software;
    while (p) {
        if (strstr(p->name, keyword) || strstr(p->license, keyword)) {
            print_software(p);
            found++;
        }
        p = p->next;
    }
    print_software_footer();
    printf("  共找到 %d 条匹配记录。\n", found);
}

/**
 * software_menu - 软件管理子菜单
 *
 * 支持：查看、添加、修改、删除、查询。
 */
static void software_menu(void)
{
    int choice;
    while (1) {
        printf("\n");
        print_title("软件管理");
        printf("  1. 查看所有软件\n");
        printf("  2. 添加软件\n");
        printf("  3. 修改软件\n");
        printf("  4. 删除软件\n");
        printf("  5. 查询软件\n");
        printf("  0. 返回主菜单\n");
        printf("  请选择: ");
        scanf("%d", &choice); clear_input();

        switch (choice) {
            case 1: show_all_software();  break;
            case 2: add_software();       break;
            case 3: modify_software();    break;
            case 4: delete_software();    break;
            case 5: search_software();    break;
            case 0: return;
            default: printf("  无效选项！\n");
        }
        if (choice != 0) pause_screen();
    }
}

/* ======================== 服务管理模块 ========================
 *
 * 管理 IT 设备的故障报修与维修工单流转。
 * 支持工单状态的完整生命周期：待处理 → 处理中 → 已完成/已取消。
 *
 * 核心联动逻辑：
 *   当工单状态变为"已完成"时，自动将关联资产的状态
 *   从"维修中"更新为"正常使用"。
 *   这是系统中唯一涉及跨模块数据联动的场景。
 * ============================================================== */

/** service_count - 获取服务记录链表节点总数 */
static int service_count(void)
{
    int cnt = 0;
    ServiceNode *p = g_services;
    while (p) { cnt++; p = p->next; }
    return cnt;
}

/** service_max_id - 获取服务记录链表中的最大 ID */
static int service_max_id(void)
{
    int max = 0;
    ServiceNode *p = g_services;
    while (p) {
        if (p->id > max) max = p->id;
        p = p->next;
    }
    return max;
}

/**
 * find_service - 按 ID 查找服务记录节点
 *
 * @param[in] id  服务工单编号
 * @return 匹配的 ServiceNode 指针，未找到返回 NULL
 */
static ServiceNode *find_service(int id)
{
    ServiceNode *p = g_services;
    while (p) {
        if (p->id == id) return p;
        p = p->next;
    }
    return NULL;
}

/** print_service_header - 打印服务记录表格表头 */
static void print_service_header(void)
{
    printf("  +------+--------+----------+----------------------+------+----------+------------+----------+\n");
    printf("  | 编号 |资产编号| 故障类别 | 故障现象             | 报修日期 | 处理人   | 状态       | 解决日期 |\n");
    printf("  +------+--------+----------+----------------------+------+----------+------------+----------+\n");
}

/**
 * print_service - 打印单条服务记录（表格行格式）
 *
 * 过长的故障描述（>20字符）会截断并添加 "..." 后缀，
 * 保持表格对齐美观。
 *
 * @param[in] s  要打印的服务记录节点
 */
static void print_service(const ServiceNode *s)
{
    /* 截断过长描述以保持表格宽度一致 */
    char desc[24];
    int dlen = (int)strlen(s->fault_desc);
    if (dlen <= 20) {
        strncpy(desc, s->fault_desc, sizeof(desc) - 1);
        desc[sizeof(desc) - 1] = '\0';
    } else {
        strncpy(desc, s->fault_desc, 17);
        desc[17] = '.';
        desc[18] = '.';
        desc[19] = '.';
        desc[20] = '\0';
    }
    printf("  | %-4d | %-6d | %-8s | %-20s | %-8s | %-8s | %-10s | %-8s |\n",
           s->id, s->asset_id, s->fault_type, desc,
           s->report_date, s->handler[0] ? s->handler : "未分配",
           service_status_str(s->status),
           s->resolve_date[0] ? s->resolve_date : "—");
}

/** print_service_footer - 打印服务记录表格底部边框 */
static void print_service_footer(void)
{
    printf("  +------+--------+----------+----------------------+------+----------+------------+----------+\n");
}

/**
 * show_all_services - 显示所有服务记录
 *
 * 以表格形式展示全部工单，末尾显示总条数。
 */
static void show_all_services(void)
{
    print_title("服务记录列表");
    if (!g_services) {
        printf("  暂无服务记录。\n");
        return;
    }
    print_service_header();
    ServiceNode *p = g_services;
    while (p) {
        print_service(p);
        p = p->next;
    }
    print_service_footer();
    printf("  共 %d 条服务记录。\n", service_count());
}

/**
 * add_service - 故障登记（新增服务工单）
 *
 * 流程：
 *   1. 输入关联资产编号
 *   2. 校验资产是否存在（不存在时警告但允许继续）
 *   3. 输入故障类别和详细描述
 *   4. 自动填充报修日期（当天）和待处理状态
 *   5. 头插法插入链表 → 持久化
 *
 * 设计说明：
 *   关联资产校验采用"软校验"策略——资产不存在时仅警告，
 *   不强制阻止。这是因为资产可能在系统外管理，
 *   或者资产编号可能在后续补录。
 */
static void add_service(void)
{
    ServiceNode *node = (ServiceNode *)malloc(sizeof(ServiceNode));
    if (!node) { printf("  [错误] 内存分配失败！\n"); return; }

    print_title("故障登记");
    node->id = next_id(service_max_id());
    printf("  关联资产编号: "); scanf("%d", &node->asset_id); clear_input();

    /*--- 校验关联资产是否存在，并显示资产信息供参考 ---*/
    AssetNode *a = find_asset(node->asset_id);
    if (a) {
        printf("  [提示] 资产: %s %s（%s）\n", a->name, a->model, a->location);
    } else {
        printf("  [警告] 未找到该编号的资产，是否继续？(y/n): ");
        char c[4]; read_line(c, 4);
        if (c[0] != 'y' && c[0] != 'Y') { free(node); return; }
    }

    printf("  故障类别(硬件故障/软件故障/网络故障): ");
    read_line(node->fault_type, MAX_STR);
    printf("  故障现象描述: ");
    read_line(node->fault_desc, MAX_DESC);
    get_date(node->report_date, MAX_STR);     /* 自动填充当天日期 */
    strcpy(node->handler, "");                 /* 初始无处理人 */
    node->status = SvcPending;                 /* 初始状态：待处理 */
    strcpy(node->resolve_date, "");

    /* 头插法插入链表 */
    node->next = g_services;
    g_services = node;
    save_services();
    printf("\n  [OK] 故障登记成功！服务编号: %d，报修日期: %s\n",
           node->id, node->report_date);
}

/**
 * process_service - 处理服务工单（更新状态）
 *
 * 支持将工单状态更新为：处理中(1)、已完成(2)、已取消(3)。
 *
 * 联动逻辑（核心设计）：
 *   当状态变为"已完成"时：
 *   1. 自动填充解决日期为当天
 *   2. 查找关联资产，若资产状态为"维修中"，自动更新为"正常使用"
 *
 * 这是系统中唯一涉及跨模块数据一致性的场景，
 * 体现了"工单驱动资产状态变更"的业务逻辑。
 */
static void process_service(void)
{
    show_all_services();
    if (!g_services) return;

    int id;
    printf("  请输入要处理的服务编号: ");
    scanf("%d", &id); clear_input();

    ServiceNode *s = find_service(id);
    if (!s) {
        printf("  [X] 未找到编号为 %d 的服务记录！\n", id);
        return;
    }

    printf("\n  当前状态: %s\n", service_status_str(s->status));
    printf("  请选择新状态: 1-处理中  2-已完成  3-已取消\n");
    printf("  请选择: ");
    int st;
    scanf("%d", &st); clear_input();

    if (st < 1 || st > 3) {
        printf("  无效选项！\n");
        return;
    }
    s->status = st;

    /*--- 转为处理中或已完成时，若尚未分配处理人则要求输入 ---*/
    if (st == SvcProcess || st == SvcDone) {
        if (strlen(s->handler) == 0) {
            printf("  请输入处理人: ");
            read_line(s->handler, MAX_STR);
        }
    }

    /*--- 已完成时的联动逻辑 ---*/
    if (st == SvcDone) {
        get_date(s->resolve_date, MAX_STR);  /* 自动填充解决日期 */
        AssetNode *a = find_asset(s->asset_id);
        if (a && a->status == STATUS_REPAIR) {
            a->status = STATUS_NORMAL;       /* 联动更新资产状态 */
            save_assets();
            printf("  [提示] 资产 %d 状态已更新为正常使用。\n", a->id);
        }
    }
    save_services();
    printf("  [OK] 服务状态更新成功！\n");
}

/**
 * search_service - 按故障类别查询服务记录
 *
 * 使用 strcmp 精确匹配故障类别（硬件故障/软件故障/网络故障）。
 */
static void search_service(void)
{
    char type[MAX_STR];
    printf("  请输入故障类别(硬件故障/软件故障/网络故障): ");
    read_line(type, MAX_STR);

    print_service_header();
    int found = 0;
    ServiceNode *p = g_services;
    while (p) {
        if (strcmp(p->fault_type, type) == 0) {
            print_service(p);
            found++;
        }
        p = p->next;
    }
    print_service_footer();
    printf("  共找到 %d 条匹配记录。\n", found);
}

/**
 * service_menu - 服务管理子菜单
 *
 * 支持：查看工单、故障登记、处理工单、按类别查询。
 */
static void service_menu(void)
{
    int choice;
    while (1) {
        printf("\n");
        print_title("服务管理");
        printf("  1. 查看所有服务记录\n");
        printf("  2. 故障登记\n");
        printf("  3. 处理服务\n");
        printf("  4. 按故障类别查询\n");
        printf("  0. 返回主菜单\n");
        printf("  请选择: ");
        scanf("%d", &choice); clear_input();

        switch (choice) {
            case 1: show_all_services(); break;
            case 2: add_service();       break;
            case 3: process_service();   break;
            case 4: search_service();    break;
            case 0: return;
            default: printf("  无效选项！\n");
        }
        if (choice != 0) pause_screen();
    }
}

/* ======================== 报表管理模块 ========================
 *
 * 生成资产、服务、软件三类文本报表，输出到 data/ 目录下的 .txt 文件。
 * 报表包含完整的数据列表和汇总统计信息，便于打印和存档。
 *
 * 设计说明：
 *   使用纯文本格式（而非 CSV/Excel），因为：
 *   1. 无需额外库依赖
 *   2. 可直接用记事本/终端查看
 *   3. 格式对齐后视觉效果良好
 * ============================================================== */

/**
 * report_assets - 生成资产报表
 *
 * 输出到 data/report_assets.txt，包含：
 *   - 报表头部（标题、生成日期）
 *   - 全部资产明细表格
 *   - 资产总数和总价值汇总
 */
static void report_assets(void)
{
    FILE *fp = fopen("data/report_assets.txt", "w");
    if (!fp) {
        printf("  [错误] 无法创建报表文件！\n");
        return;
    }
    /*--- 报表头部 ---*/
    fprintf(fp, "==============================================\n");
    fprintf(fp, "         IT设备资产管理系统 - 资产报表\n");
    fprintf(fp, "==============================================\n");
    fprintf(fp, "生成日期: ");
    char date[MAX_STR];
    get_date(date, MAX_STR);
    fprintf(fp, "%s\n\n", date);

    /*--- 表头 ---*/
    fprintf(fp, "%-4s %-10s %-8s %-8s %-18s %-12s %10s %-8s %-12s %-8s\n",
            "编号", "名称", "类别", "品牌", "型号", "采购日期", "价格(元)", "状态", "位置", "使用人");
    fprintf(fp, "--------------------------------------------------------------------------------------------------------------\n");

    /*--- 数据行 ---*/
    int total = 0;
    double total_price = 0.0;
    AssetNode *p = g_assets;
    while (p) {
        fprintf(fp, "%-4d %-10s %-8s %-8s %-18s %-12s %10.0f %-8s %-12s %-8s\n",
                p->id, p->name, p->type, p->brand, p->model,
                p->purchase_date, p->price, status_str(p->status),
                p->location, p->user);
        total++;
        total_price += p->price;
        p = p->next;
    }

    /*--- 汇总 ---*/
    fprintf(fp, "--------------------------------------------------------------------------------------------------------------\n");
    fprintf(fp, "资产总数: %d    资产总价值: %.2f 元\n", total, total_price);
    fclose(fp);
    printf("  [OK] 资产报表已生成: data/report_assets.txt\n");
}

/**
 * report_services - 生成服务报表
 *
 * 输出到 data/report_services.txt，包含：
 *   - 全部服务工单明细
 *   - 按状态分类的统计汇总（待处理/处理中/已完成/已取消）
 */
static void report_services(void)
{
    FILE *fp = fopen("data/report_services.txt", "w");
    if (!fp) {
        printf("  [错误] 无法创建报表文件！\n");
        return;
    }
    /*--- 报表头部 ---*/
    fprintf(fp, "==============================================\n");
    fprintf(fp, "       IT设备资产管理系统 - 服务报表\n");
    fprintf(fp, "==============================================\n");
    char date[MAX_STR];
    get_date(date, MAX_STR);
    fprintf(fp, "生成日期: %s\n\n", date);

    /*--- 表头 ---*/
    fprintf(fp, "%-4s %-8s %-10s %-24s %-10s %-10s %-10s %-10s\n",
            "编号", "资产编号", "故障类别", "故障现象", "报修日期", "处理人", "状态", "解决日期");
    fprintf(fp, "----------------------------------------------------------------------------------------------------\n");

    /*--- 数据行 + 分类统计 ---*/
    int pending = 0, processing = 0, done = 0, canceled = 0;
    ServiceNode *p = g_services;
    while (p) {
        fprintf(fp, "%-4d %-8d %-10s %-24s %-10s %-10s %-10s %-10s\n",
                p->id, p->asset_id, p->fault_type, p->fault_desc,
                p->report_date, p->handler[0] ? p->handler : "未分配",
                service_status_str(p->status),
                p->resolve_date[0] ? p->resolve_date : "—");
        switch (p->status) {
            case SvcPending: pending++; break;
            case SvcProcess: processing++; break;
            case SvcDone:    done++; break;
            case SvcCancel:  canceled++; break;
        }
        p = p->next;
    }

    /*--- 汇总统计 ---*/
    fprintf(fp, "----------------------------------------------------------------------------------------------------\n");
    fprintf(fp, "服务统计: 待处理=%d  处理中=%d  已完成=%d  已取消=%d  总计=%d\n",
            pending, processing, done, canceled, service_count());
    fclose(fp);
    printf("  [OK] 服务报表已生成: data/report_services.txt\n");
}

/**
 * report_software_list - 生成软件报表
 *
 * 输出到 data/report_software.txt，包含全部软件资产明细和总数。
 */
static void report_software_list(void)
{
    FILE *fp = fopen("data/report_software.txt", "w");
    if (!fp) {
        printf("  [错误] 无法创建报表文件！\n");
        return;
    }
    /*--- 报表头部 ---*/
    fprintf(fp, "==============================================\n");
    fprintf(fp, "       IT设备资产管理系统 - 软件报表\n");
    fprintf(fp, "==============================================\n");
    char date[MAX_STR];
    get_date(date, MAX_STR);
    fprintf(fp, "生成日期: %s\n\n", date);

    /*--- 表头 ---*/
    fprintf(fp, "%-4s %-18s %-8s %-18s %-12s %-12s %-8s\n",
            "编号", "名称", "版本", "许可证", "安装日期", "到期日期", "资产编号");
    fprintf(fp, "------------------------------------------------------------------------------------\n");

    /*--- 数据行 ---*/
    SoftwareNode *p = g_software;
    while (p) {
        fprintf(fp, "%-4d %-18s %-8s %-18s %-12s %-12s %-8d\n",
                p->id, p->name, p->version, p->license,
                p->install_date, p->expire_date, p->asset_id);
        p = p->next;
    }

    /*--- 汇总 ---*/
    fprintf(fp, "------------------------------------------------------------------------------------\n");
    fprintf(fp, "软件总数: %d\n", software_count());
    fclose(fp);
    printf("  [OK] 软件报表已生成: data/report_software.txt\n");
}

/**
 * report_menu - 报表管理子菜单
 *
 * 支持分别生成或一键生成全部报表。
 */
static void report_menu(void)
{
    int choice;
    while (1) {
        printf("\n");
        print_title("报表管理");
        printf("  1. 生成资产报表\n");
        printf("  2. 生成服务报表\n");
        printf("  3. 生成软件报表\n");
        printf("  4. 生成所有报表\n");
        printf("  0. 返回主菜单\n");
        printf("  请选择: ");
        scanf("%d", &choice); clear_input();

        switch (choice) {
            case 1: report_assets();        break;
            case 2: report_services();      break;
            case 3: report_software_list(); break;
            case 4:
                report_assets();
                report_services();
                report_software_list();
                printf("\n  [OK] 所有报表已生成完毕！\n");
                break;
            case 0: return;
            default: printf("  无效选项！\n");
        }
        if (choice != 0) pause_screen();
    }
}

/* ======================== 系统管理模块 ========================
 *
 * 提供用户管理和权限控制功能。
 * 管理员可添加/删除用户、修改用户角色；
 * 普通用户仅可修改自身密码。
 *
 * 权限校验采用"函数入口检查"模式：
 *   每个需要权限的函数在开头检查 g_cur_role，
 *   不满足时直接返回并提示"权限不足"。
 * ============================================================== */

/** user_count - 获取用户链表节点总数 */
static int user_count(void)
{
    int cnt = 0;
    UserNode *p = g_users;
    while (p) { cnt++; p = p->next; }
    return cnt;
}

/** user_max_id - 获取用户链表中的最大 ID */
static int user_max_id(void)
{
    int max = 0;
    UserNode *p = g_users;
    while (p) {
        if (p->id > max) max = p->id;
        p = p->next;
    }
    return max;
}

/**
 * show_all_users - 显示所有用户列表（仅管理员）
 *
 * 以表格形式展示用户编号、用户名和角色。
 * 非管理员调用时直接提示权限不足。
 */
static void show_all_users(void)
{
    if (g_cur_role != ROLE_ADMIN) {
        printf("  [X] 权限不足！\n");
        return;
    }
    print_title("用户列表");
    printf("  +------+------------+------------+\n");
    printf("  | 编号 | 用户名     | 角色       |\n");
    printf("  +------+------------+------------+\n");

    UserNode *p = g_users;
    while (p) {
        printf("  | %-4d | %-10s | %-10s |\n",
               p->id, p->username, role_str(p->role));
        p = p->next;
    }
    printf("  +------+------------+------------+\n");
    printf("  共 %d 个用户。\n", user_count());
}

/**
 * add_user - 添加新用户（仅管理员）
 *
 * 创建新用户并设置用户名、密码和角色。
 * 插入前检查用户名唯一性，防止重复注册。
 */
static void add_user(void)
{
    if (g_cur_role != ROLE_ADMIN) {
        printf("  [X] 权限不足！\n");
        return;
    }
    UserNode *node = (UserNode *)malloc(sizeof(UserNode));
    if (!node) { printf("  [错误] 内存分配失败！\n"); return; }

    print_title("添加用户");
    node->id = next_id(user_max_id());
    printf("  用户名: "); read_line(node->username, MAX_STR);

    /*--- 唯一性校验：用户名不可重复 ---*/
    if (find_user(node->username)) {
        printf("  [X] 用户名已存在！\n");
        free(node);
        return;
    }
    printf("  密  码: "); read_line(node->password, MAX_STR);
    printf("  角色(0普通用户/1管理员): ");
    scanf("%d", &node->role); clear_input();

    /* 头插法插入 */
    node->next = g_users;
    g_users = node;
    save_users();
    printf("\n  [OK] 用户添加成功！\n");
}

/**
 * delete_user - 删除用户（仅管理员，不可删除自身）
 *
 * 按用户名查找并从链表中摘除。
 * 包含自我删除保护：防止管理员删除自己导致无人管理。
 */
static void delete_user(void)
{
    if (g_cur_role != ROLE_ADMIN) {
        printf("  [X] 权限不足！\n");
        return;
    }
    show_all_users();

    char username[MAX_STR];
    printf("  请输入要删除的用户名: ");
    read_line(username, MAX_STR);

    /*--- 安全保护：禁止删除当前登录用户 ---*/
    if (strcmp(username, g_cur_user) == 0) {
        printf("  [X] 不能删除当前登录用户！\n");
        return;
    }

    /*--- 遍历查找目标节点及其前驱 ---*/
    UserNode *prev = NULL, *p = g_users;
    while (p && strcmp(p->username, username) != 0) {
        prev = p; p = p->next;
    }
    if (!p) {
        printf("  [X] 未找到用户 %s！\n", username);
        return;
    }

    /*--- 从链表中摘除 ---*/
    if (prev) prev->next = p->next;
    else g_users = p->next;
    free(p);
    save_users();
    printf("  [OK] 用户 %s 已删除！\n", username);
}

/**
 * modify_user_role - 修改用户角色（仅管理员）
 *
 * 可将用户在普通用户和管理员之间切换。
 */
static void modify_user_role(void)
{
    if (g_cur_role != ROLE_ADMIN) {
        printf("  [X] 权限不足！\n");
        return;
    }
    show_all_users();

    char username[MAX_STR];
    printf("  请输入要修改的用户名: ");
    read_line(username, MAX_STR);

    UserNode *u = find_user(username);
    if (!u) {
        printf("  [X] 未找到用户 %s！\n", username);
        return;
    }
    printf("  当前角色: %s\n", role_str(u->role));
    printf("  新角色(0普通用户/1管理员): ");
    int role;
    scanf("%d", &role); clear_input();
    if (role != ROLE_NORMAL && role != ROLE_ADMIN) {
        printf("  无效角色！\n");
        return;
    }
    u->role = role;
    save_users();
    printf("  [OK] 用户 %s 角色已更新为 %s！\n", username, role_str(role));
}

/**
 * system_menu - 系统管理子菜单
 *
 * 支持：修改密码、用户列表、添加用户、删除用户、修改权限。
 * 非管理员功能（2-5）会自行校验权限。
 */
static void system_menu(void)
{
    int choice;
    while (1) {
        printf("\n");
        print_title("系统管理");
        printf("  1. 修改密码\n");
        printf("  2. 查看用户列表（管理员）\n");
        printf("  3. 添加用户（管理员）\n");
        printf("  4. 删除用户（管理员）\n");
        printf("  5. 修改用户权限（管理员）\n");
        printf("  0. 返回主菜单\n");
        printf("  请选择: ");
        scanf("%d", &choice); clear_input();

        switch (choice) {
            case 1: change_password();    break;
            case 2: show_all_users();     break;
            case 3: add_user();           break;
            case 4: delete_user();        break;
            case 5: modify_user_role();   break;
            case 0: return;
            default: printf("  无效选项！\n");
        }
        if (choice != 0) pause_screen();
    }
}

/* ======================== 主菜单 & 程序入口 ========================
 *
 * 系统的顶层控制逻辑：
 *   print_main_menu() — 显示主菜单界面
 *   main()            — 程序主入口，协调所有模块
 * ============================================================== */

/**
 * print_main_menu - 打印系统主菜单
 *
 * 显示系统标题、当前登录用户信息和功能入口列表。
 */
static void print_main_menu(void)
{
    printf("\n");
    printf("  ★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★\n");
    printf("  ★                                          ★\n");
    printf("  ★      IT 设 备 资 产 管 理 系 统          ★\n");
    printf("  ★                                          ★\n");
    printf("  ★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★★\n");
    printf("  当前用户: %s（%s）\n", g_cur_user, role_str(g_cur_role));
    printf("  ------------------------------------------------\n");
    printf("  1. 资产管理（增删改查、统计、排序）\n");
    printf("  2. 软件管理（增删改查）\n");
    printf("  3. 服务管理（故障登记、处理、查询）\n");
    printf("  4. 报表管理（生成报表、打印）\n");
    printf("  5. 系统管理（用户、权限）\n");
    printf("  0. 退出系统\n");
    printf("  ------------------------------------------------\n");
    printf("  请选择: ");
}

/**
 * main - 程序主入口
 *
 * 整体执行流程：
 *   1. 创建数据目录（mkdir -p data）
 *   2. 加载持久化数据（从 .dat 文件反序列化链表）
 *   3. 首次运行时自动初始化测试数据
 *   4. 用户登录认证（最多 3 次尝试）
 *   5. 进入主菜单事件循环（无限循环，直到用户选择退出）
 *   6. 退出时保存数据并释放内存
 *
 * @return 0 正常退出，1 登录失败退出
 */
int main(void)
{
    /*--- 步骤1：确保数据目录存在 ---*/
    system("mkdir -p data");

    /*--- 欢迎信息 ---*/
    printf("\n");
    print_line('*', 60);
    printf("*%*s*\n", 58, "");
    printf("*    欢迎使用 IT 设备资产管理系统    *\n");
    printf("*%*s*\n", 58, "");
    print_line('*', 60);

    /*--- 步骤2：加载持久化数据 ---*/
    load_all();

    /*--- 步骤3：首次运行时自动初始化测试数据 ---*/
    init_test_data();

    /*--- 步骤4：登录认证 ---*/
    if (!login()) { cleanup_all(); return 1; }

    /*--- 步骤5：主事件循环 ---*/
    int choice;
    while (1) {
        print_main_menu();
        scanf("%d", &choice); clear_input();

        switch (choice) {
            case 1: asset_menu();    break;
            case 2: software_menu(); break;
            case 3: service_menu();  break;
            case 4: report_menu();   break;
            case 5: system_menu();   break;
            case 0:
                /*--- 步骤6：退出前保存数据并释放内存 ---*/
                save_all();
                cleanup_all();
                printf("\n  数据已保存，感谢使用，再见！\n\n");
                return 0;
            default: printf("  无效选项，请重新选择！\n");
        }
    }
}
