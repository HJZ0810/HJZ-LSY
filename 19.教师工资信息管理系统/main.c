/*
 * ╔══════════════════════════════════════════════════════════════════════════╗
 * ║                                                                        ║
 * ║              教师工资信息管理系统  v1.0                                 ║
 * ║              Teacher Salary Information Management System              ║
 * ║                                                                        ║
 * ╠══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                        ║
 * ║  项目概述：                                                            ║
 * ║      本系统实现了一个基于控制台的教师工资信息管理平台，支持对角色、    ║
 * ║      员工、工资类别和工资支出的完整 CRUD 操作。系统采用链表作为核心   ║
 * ║      数据结构，所有数据通过文件持久化存储，程序重启后数据不丢失。      ║
 * ║                                                                        ║
 * ║  核心数据结构：                                                        ║
 * ║      ┌─────────────┐    ┌─────────────┐    ┌─────────────┐            ║
 * ║      │  RoleNode   │    │  EmpNode    │    │  CatNode    │            ║
 * ║      │  角色信息   │    │  员工信息   │    │  工资类别   │            ║
 * ║      └──────┬──────┘    └──────┬──────┘    └──────┬──────┘            ║
 * ║             │                  │                  │                   ║
 * ║             ▼                  ▼                  ▼                   ║
 * ║      ┌─────────────┐    ┌─────────────┐    ┌─────────────┐            ║
 * ║      │  PayNode    │?───│  EmpNode    │───?│  CatNode    │            ║
 * ║      │  工资支出   │    │  (外键关联) │    │  (外键关联) │            ║
 * ║      └─────────────┘    └─────────────┘    └─────────────┘            ║
 * ║                                                                        ║
 * ║  设计思路：                                                            ║
 * ║      1. 采用单链表存储所有实体，插入操作使用尾插法保持数据有序        ║
 * ║      2. 文件格式采用管道符 "|" 分隔，解析简单且兼容性好              ║
 * ║      3. 菜单驱动的交互模式，层次分明，操作直观                        ║
 * ║      4. 全局自增 ID 计数器保证编号唯一性                              ║
 * ║                                                                        ║
 * ║  学生：惠俊卓    学号：424123888888    班级：华信竞赛队A部║
 * ║  审核：HuiJunzhuo║
 * ║  学年学期：2025-2026学年第二学期算法复习║
 * ║                                                                        ║
 * ║  编译命令：                                                            ║
 * ║      gcc -std=c99 -Wall -Wextra -o teacher_salary main.c -lm          ║
 * ║                                                                        ║
 * ╚══════════════════════════════════════════════════════════════════════════╝
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ======================== 常量与宏定义 ======================== */

/*
 * MAX_STR - 全局字符串缓冲区大小
 * 设计考量：64字节足以容纳姓名、密码、日期等短文本，
 * 同时避免过度浪费栈空间。所有字符串字段统一使用此长度，
 * 保证数据结构的一致性和序列化的简洁性。
 */
#define MAX_STR       64

/*
 * 数据持久化文件路径
 * 采用纯文本格式，字段间以 '|' 分隔，行尾以 '\n' 终止。
 * 这种格式的优点：
 *   - 人类可读，便于调试
 *   - 无需引入第三方序列化库
 *   - fscanf 格式串简单直观
 * 缺点：
 *   - 不支持字段值中包含 '|' 或 '\n'（本系统数据不含这些字符，故无影响）
 */
#define FILE_ROLES    "data_roles.dat"      /* 角色数据文件 */
#define FILE_EMPS     "data_employees.dat"  /* 员工数据文件 */
#define FILE_CATS     "data_categories.dat" /* 工资类别文件 */
#define FILE_PAYMENTS "data_payments.dat"   /* 工资支出文件 */
#define FILE_ADMINS   "data_admins.dat"     /* 管理员账户文件 */


/* ======================== 数据结构定义 ======================== */

/*
 * 【设计说明】所有实体统一采用单链表（Singly Linked List）存储。
 *
 * 为什么选择链表而非数组？
 *   - 链表在插入/删除时无需移动其他元素，时间复杂度 O(1)（已定位节点时）
 *   - 不需要预分配固定大小，内存按需申请
 *   - 对于课程项目而言，链表是练习指针操作的经典场景
 *
 * 为什么没有使用双向链表？
 *   - 本系统的删除操作均可通过"前驱节点法"在单次遍历内完成
 *   - 双向链表的额外指针开销在小规模数据下不划算
 *   - 简单性优先原则：能用简单方案解决的问题不引入复杂度
 */

/*--- 角色信息节点 ---*/
/*
 * RoleNode - 描述教师角色（职称）
 * 例如：教授、副教授、讲师等
 * 角色与员工之间通过 role_id 形成一对多关系
 */
typedef struct RoleNode {
    int    id;                      /* 角色编号（全局唯一，自增） */
    char   name[MAX_STR];           /* 角色名称，如"教授"、"副教授" */
    char   desc[MAX_STR];           /* 角色描述，如"正高级职称" */
    struct RoleNode *next;          /* 链表指针，指向下一个角色节点 */
} RoleNode;

/*--- 员工信息节点 ---*/
/*
 * EmpNode - 描述教师（员工）信息
 * 员工是系统的核心实体，通过 role_id 关联角色，
 * 通过 id 被 PayNode（工资支出）引用
 */
typedef struct EmpNode {
    int    id;                      /* 员工编号（全局唯一，自增） */
    char   name[MAX_STR];           /* 员工姓名 */
    char   password[MAX_STR];       /* 登录密码（明文存储，课程项目简化处理） */
    char   gender[MAX_STR];         /* 性别："男" 或 "女" */
    int    role_id;                 /* 所属角色编号（外键，关联 RoleNode.id） */
    struct EmpNode *next;           /* 链表指针 */
} EmpNode;

/*--- 工资类别节点 ---*/
/*
 * CatNode - 描述工资的组成类别
 * 例如：基本工资 8000元、岗位津贴 3000元等
 * 每个类别有一个默认金额，在添加支出记录时可覆盖
 */
typedef struct CatNode {
    int    id;                      /* 类别编号（全局唯一，自增） */
    char   name[MAX_STR];           /* 类别名称 */
    double amount;                  /* 默认金额（单位：元） */
    struct CatNode *next;           /* 链表指针 */
} CatNode;

/*--- 工资支出节点 ---*/
/*
 * PayNode - 描述一笔具体的工资支出记录
 * 这是系统的核心业务实体，通过 emp_id 和 cat_id
 * 分别关联员工和工资类别，形成多对多关系
 */
typedef struct PayNode {
    int    id;                      /* 支出编号（全局唯一，自增） */
    int    emp_id;                  /* 员工编号（外键，关联 EmpNode.id） */
    int    cat_id;                  /* 工资类别编号（外键，关联 CatNode.id） */
    double amount;                  /* 实际支出金额（可与类别默认金额不同） */
    char   date[MAX_STR];           /* 支出日期，格式：yyyy-mm-dd */
    struct PayNode *next;           /* 链表指针 */
} PayNode;

/*--- 管理员账户节点 ---*/
/*
 * AdminNode - 描述系统管理员账户
 * 管理员可以登录系统并执行所有管理操作
 * 与员工表独立，因为管理员不一定是教师
 */
typedef struct AdminNode {
    char   username[MAX_STR];       /* 用户名（登录凭证） */
    char   password[MAX_STR];       /* 密码（明文存储） */
    struct AdminNode *next;         /* 链表指针 */
} AdminNode;


/* ======================== 全局状态 ======================== */

/*
 * 全局链表头指针
 * 采用 static 限制作用域在本文件内，避免外部误用。
 * 所有数据操作均通过这些头指针进行。
 */
static RoleNode  *g_roleHead  = NULL;   /* 角色链表头 */
static EmpNode   *g_empHead   = NULL;   /* 员工链表头 */
static CatNode   *g_catHead   = NULL;   /* 工资类别链表头 */
static PayNode   *g_payHead   = NULL;   /* 工资支出链表头 */
static AdminNode *g_adminHead = NULL;   /* 管理员链表头 */

/*
 * 自增编号计数器
 * 每次添加新记录时取当前值作为编号，然后自增。
 * 程序启动时从文件加载数据后，会将计数器设置为
 * 已有最大编号 + 1，保证编号的连续性和唯一性。
 */
static int g_roleNextId  = 1;
static int g_empNextId   = 1;
static int g_catNextId   = 1;
static int g_payNextId   = 1;

/* 当前登录用户的用户名，登录成功后设置，用于显示和修改密码 */
static char g_currentUser[MAX_STR] = "";


/* ======================== 工具函数 ======================== */

/*
 * clearInputBuffer - 清空标准输入缓冲区
 *
 * 功能：消费掉 stdin 中剩余的字符，直到遇到换行符或 EOF。
 * 场景：当 scanf/fscanf 等函数读取后缓冲区残留换行符时调用，
 *       防止后续 fgets 读到空行。
 */
static void clearInputBuffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

/*
 * safeInput - 安全读取一行用户输入
 *
 * 功能：从 stdin 读取一行文本，自动去除末尾的换行符。
 *       当输入超过缓冲区大小时，自动清空残余字符防止下次读取出错。
 *
 * 参数：
 *   buf  - 目标缓冲区指针，不能为空
 *   size - 缓冲区总大小（字节），必须 > 0
 *
 * 返回值：
 *   1 - 读取成功
 *   0 - 遇到 EOF 或读取失败（此时 buf[0] 被置为 '\0'）
 *
 * 设计说明：
 *   使用 fgets 而非 gets，因为 gets 不检查缓冲区边界，
 *   是 C 语言中最危险的函数之一（已被 C11 标准移除）。
 */
static int safeInput(char *buf, int size)
{
    if (fgets(buf, size, stdin) == NULL) {
        buf[0] = '\0';
        return 0;
    }
    /* 去除 fgets 读入的末尾换行符 */
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else {
        /*
         * 执行到这里说明：读入的字符串填满了缓冲区且没有遇到换行符，
         * 意味着用户输入超长，缓冲区中仍有残余字符，需要清空。
         */
        clearInputBuffer();
    }
    return 1;
}

/*
 * inputInt - 带校验的整数输入
 *
 * 功能：提示用户输入并循环校验，直到输入合法整数。
 *       遇到 EOF 时返回默认值 0，避免陷入死循环。
 *
 * 参数：
 *   prompt - 提示字符串，如 "请输入编号："
 *
 * 返回值：用户输入的整数值；EOF 时返回 0
 *
 * 实现思路：
 *   先以字符串形式读入（安全），再用 sscanf 解析为整数。
 *   这种"先读后解析"的模式比直接 scanf("%d") 更健壮——
 *   不合法输入不会残留在缓冲区中。
 */
static int inputInt(const char *prompt)
{
    char buf[MAX_STR];
    int  val;
    while (1) {
        printf("%s", prompt);
        if (!safeInput(buf, sizeof(buf))) {
            printf("\n");
            return 0;
        }
        if (sscanf(buf, "%d", &val) == 1) {
            return val;
        }
        printf("  [提示] 请输入有效的整数！\n");
    }
}

/*
 * inputDouble - 带校验的浮点数输入
 *
 * 功能：提示用户输入并循环校验，直到输入合法浮点数。
 *       遇到 EOF 时返回默认值 0.0。
 *
 * 参数：
 *   prompt - 提示字符串
 *
 * 返回值：用户输入的浮点值；EOF 时返回 0.0
 */
static double inputDouble(const char *prompt)
{
    char   buf[MAX_STR];
    double val;
    while (1) {
        printf("%s", prompt);
        if (!safeInput(buf, sizeof(buf))) {
            printf("\n");
            return 0.0;
        }
        if (sscanf(buf, "%lf", &val) == 1) {
            return val;
        }
        printf("  [提示] 请输入有效的数字！\n");
    }
}

/*
 * pressAnyKey - 暂停等待用户按回车继续
 * EOF 时跳过等待，避免程序阻塞
 */
static void pressAnyKey(void)
{
    printf("\n  按回车键继续...");
    char buf[4];
    safeInput(buf, sizeof(buf));
}

/*
 * printLine - 打印视觉分隔线
 * 用于菜单和表格中的行分隔，提升可读性
 */
static void printLine(void)
{
    printf("  --------------------------------------------------\n");
}

/*
 * printTitle - 打印带装饰的模块标题
 *
 * 参数：title - 模块名称字符串
 * 输出格式：空行 + 分隔线 + 标题文本 + 分隔线
 */
static void printTitle(const char *title)
{
    printf("\n");
    printLine();
    printf("  %s\n", title);
    printLine();
}

/*
 * safeStrncpy - 安全的字符串拷贝函数
 *
 * 功能：将 src 拷贝到 dst，最多拷贝 size-1 个字符，
 *       并保证 dst 以 '\0' 结尾。
 *
 * 参数：
 *   dst  - 目标缓冲区
 *   src  - 源字符串
 *   size - 目标缓冲区总大小（含 '\0' 空间）
 *
 * 为什么不用标准 strncpy？
 *   标准 strncpy 有两个坑：
 *   1. 如果 src 长度 >= size，dst 不会以 '\0' 结尾
 *   2. 如果 src 长度 < size，剩余部分会填充 '\0'（性能浪费）
 *   本函数规避了第一个问题，保证安全性。
 */
static void safeStrncpy(char *dst, const char *src, size_t size)
{
    if (size == 0) return;
    strncpy(dst, src, size - 1);
    dst[size - 1] = '\0';
}


/* ======================== 链表尾部追加函数 ======================== */

/*
 * 【设计说明】所有链表的插入均采用"尾插法"（Tail Insertion）。
 *
 * 为什么选择尾插法而非头插法？
 *   - 头插法会导致链表顺序与插入顺序相反（先插入的在后面）
 *   - 尾插法保持数据按插入时间有序，查询时顺序自然
 *   - 对于需要按编号顺序展示的场景更友好
 *
 * 时间复杂度：O(n)，n 为链表长度
 * 空间复杂度：O(1)
 *
 * 注：如果需要频繁尾插，可维护一个尾指针将复杂度降为 O(1)，
 * 但本系统数据量较小，单链表遍历到尾部的开销可忽略。
 */

/* roleAppend - 在角色链表尾部追加一个新节点 */
static void roleAppend(RoleNode *node)
{
    node->next = NULL;
    if (g_roleHead == NULL) {
        g_roleHead = node;
    } else {
        RoleNode *p = g_roleHead;
        while (p->next != NULL) p = p->next;
        p->next = node;
    }
}

/* empAppend - 在员工链表尾部追加一个新节点 */
static void empAppend(EmpNode *node)
{
    node->next = NULL;
    if (g_empHead == NULL) {
        g_empHead = node;
    } else {
        EmpNode *p = g_empHead;
        while (p->next != NULL) p = p->next;
        p->next = node;
    }
}

/* catAppend - 在工资类别链表尾部追加一个新节点 */
static void catAppend(CatNode *node)
{
    node->next = NULL;
    if (g_catHead == NULL) {
        g_catHead = node;
    } else {
        CatNode *p = g_catHead;
        while (p->next != NULL) p = p->next;
        p->next = node;
    }
}

/* payAppend - 在工资支出链表尾部追加一个新节点 */
static void payAppend(PayNode *node)
{
    node->next = NULL;
    if (g_payHead == NULL) {
        g_payHead = node;
    } else {
        PayNode *p = g_payHead;
        while (p->next != NULL) p = p->next;
        p->next = node;
    }
}

/* adminAppend - 在管理员链表尾部追加一个新节点 */
static void adminAppend(AdminNode *node)
{
    node->next = NULL;
    if (g_adminHead == NULL) {
        g_adminHead = node;
    } else {
        AdminNode *p = g_adminHead;
        while (p->next != NULL) p = p->next;
        p->next = node;
    }
}


/* ======================== 链表查找函数 ======================== */

/*
 * 【设计说明】按 ID 查找采用线性遍历。
 *
 * 时间复杂度：O(n)
 * 对于课程项目的数据规模（通常 < 1000 条），线性查找足够高效。
 * 如果数据量增长到万级以上，应考虑哈希表或平衡二叉搜索树。
 */

/* roleFindById - 在角色链表中按编号查找，找到返回节点指针，否则返回 NULL */
static RoleNode *roleFindById(int id)
{
    RoleNode *p = g_roleHead;
    while (p != NULL) {
        if (p->id == id) return p;
        p = p->next;
    }
    return NULL;
}

/* empFindById - 在员工链表中按编号查找 */
static EmpNode *empFindById(int id)
{
    EmpNode *p = g_empHead;
    while (p != NULL) {
        if (p->id == id) return p;
        p = p->next;
    }
    return NULL;
}

/* catFindById - 在工资类别链表中按编号查找 */
static CatNode *catFindById(int id)
{
    CatNode *p = g_catHead;
    while (p != NULL) {
        if (p->id == id) return p;
        p = p->next;
    }
    return NULL;
}


/* ======================== 链表删除函数 ======================== */

/*
 * 【算法说明】单链表按值删除的标准算法（前驱节点法）
 *
 * 步骤：
 *   1. 维护 prev（前驱）和 cur（当前）两个指针
 *   2. 从头遍历链表，比较 cur->id 与目标 id
 *   3. 找到目标后：
 *      - 若 prev == NULL（目标是头节点）：更新头指针
 *      - 否则：prev->next = cur->next（跳过当前节点）
 *   4. 释放当前节点的内存
 *
 * 时间复杂度：O(n)
 * 空间复杂度：O(1)
 */

/* roleDeleteById - 按编号删除角色节点，返回 1 成功 / 0 未找到 */
static int roleDeleteById(int id)
{
    RoleNode *prev = NULL, *cur = g_roleHead;
    while (cur != NULL) {
        if (cur->id == id) {
            if (prev == NULL) g_roleHead = cur->next;
            else prev->next = cur->next;
            free(cur);
            return 1;
        }
        prev = cur;
        cur = cur->next;
    }
    return 0;
}

/* empDeleteById - 按编号删除员工节点 */
static int empDeleteById(int id)
{
    EmpNode *prev = NULL, *cur = g_empHead;
    while (cur != NULL) {
        if (cur->id == id) {
            if (prev == NULL) g_empHead = cur->next;
            else prev->next = cur->next;
            free(cur);
            return 1;
        }
        prev = cur;
        cur = cur->next;
    }
    return 0;
}

/* catDeleteById - 按编号删除工资类别节点 */
static int catDeleteById(int id)
{
    CatNode *prev = NULL, *cur = g_catHead;
    while (cur != NULL) {
        if (cur->id == id) {
            if (prev == NULL) g_catHead = cur->next;
            else prev->next = cur->next;
            free(cur);
            return 1;
        }
        prev = cur;
        cur = cur->next;
    }
    return 0;
}


/* ======================== 数据持久化（文件读写） ======================== */

/*
 * 【设计说明】数据持久化方案
 *
 * 文件格式：纯文本，每行一条记录，字段以 '|' 分隔
 * 示例：1|教授|正高级职称
 *
 * 读写策略：
 *   - 写入（save）：遍历链表，将每个节点写入一行
 *   - 读取（load）：逐行解析文件，为每条记录创建节点并追加到链表
 *   - 每次增删改操作后立即调用 save，保证数据不丢失
 *
 * 为什么每次操作后都保存？
 *   - 简单可靠：不需要复杂的"脏标记"和批量提交逻辑
 *   - 对于小数据量，文件写入的性能开销可以忽略
 *   - 即使程序异常退出，已保存的数据也不会丢失
 *
 * 为什么用 fscanf 而非 fgets + strtok？
 *   - fscanf 的格式串可以直接指定字段宽度限制（%63[^|]），防止溢出
 *   - 一行代码完成解析，比手动分割更简洁
 */


/*--- 角色数据的序列化与反序列化 ---*/

/*
 * saveRoles - 将角色链表写入文件
 * 文件格式：id|name|desc（每行一条记录）
 */
static void saveRoles(void)
{
    FILE *fp = fopen(FILE_ROLES, "w");
    if (fp == NULL) {
        printf("  [错误] 无法打开文件 %s 进行写入！\n", FILE_ROLES);
        return;
    }
    RoleNode *p = g_roleHead;
    while (p != NULL) {
        fprintf(fp, "%d|%s|%s\n", p->id, p->name, p->desc);
        p = p->next;
    }
    fclose(fp);
}

/*
 * loadRoles - 从文件加载角色数据到链表
 * 文件不存在时静默跳过（首次运行场景）
 * 加载过程中同步更新自增 ID 计数器
 */
static void loadRoles(void)
{
    FILE *fp = fopen(FILE_ROLES, "r");
    if (fp == NULL) return;

    int  id;
    char name[MAX_STR];
    char desc[MAX_STR];
    while (fscanf(fp, "%d|%63[^|]|%63[^\n]\n", &id, name, desc) == 3) {
        RoleNode *node = (RoleNode *)malloc(sizeof(RoleNode));
        if (node == NULL) continue;
        node->id = id;
        safeStrncpy(node->name, name, MAX_STR);
        safeStrncpy(node->desc, desc, MAX_STR);
        roleAppend(node);
        /* 确保自增 ID 计数器不与已有编号冲突 */
        if (id >= g_roleNextId) g_roleNextId = id + 1;
    }
    fclose(fp);
}


/*--- 员工数据的序列化与反序列化 ---*/

/*
 * saveEmps - 将员工链表写入文件
 * 文件格式：id|name|password|gender|role_id
 */
static void saveEmps(void)
{
    FILE *fp = fopen(FILE_EMPS, "w");
    if (fp == NULL) {
        printf("  [错误] 无法打开文件 %s 进行写入！\n", FILE_EMPS);
        return;
    }
    EmpNode *p = g_empHead;
    while (p != NULL) {
        fprintf(fp, "%d|%s|%s|%s|%d\n",
                p->id, p->name, p->password, p->gender, p->role_id);
        p = p->next;
    }
    fclose(fp);
}

/*
 * loadEmps - 从文件加载员工数据
 * 解析格式串说明：%63[^|] 匹配最多63个非'|'字符（为'\0'留1字节）
 */
static void loadEmps(void)
{
    FILE *fp = fopen(FILE_EMPS, "r");
    if (fp == NULL) return;

    int  id, role_id;
    char name[MAX_STR], password[MAX_STR], gender[MAX_STR];
    while (fscanf(fp, "%d|%63[^|]|%63[^|]|%63[^|]|%d\n",
                  &id, name, password, gender, &role_id) == 5) {
        EmpNode *node = (EmpNode *)malloc(sizeof(EmpNode));
        if (node == NULL) continue;
        node->id = id;
        safeStrncpy(node->name, name, MAX_STR);
        safeStrncpy(node->password, password, MAX_STR);
        safeStrncpy(node->gender, gender, MAX_STR);
        node->role_id = role_id;
        empAppend(node);
        if (id >= g_empNextId) g_empNextId = id + 1;
    }
    fclose(fp);
}


/*--- 工资类别数据的序列化与反序列化 ---*/

/*
 * saveCats - 将工资类别链表写入文件
 * 文件格式：id|name|amount（金额保留两位小数）
 */
static void saveCats(void)
{
    FILE *fp = fopen(FILE_CATS, "w");
    if (fp == NULL) {
        printf("  [错误] 无法打开文件 %s 进行写入！\n", FILE_CATS);
        return;
    }
    CatNode *p = g_catHead;
    while (p != NULL) {
        fprintf(fp, "%d|%s|%.2f\n", p->id, p->name, p->amount);
        p = p->next;
    }
    fclose(fp);
}

/*
 * loadCats - 从文件加载工资类别数据
 */
static void loadCats(void)
{
    FILE *fp = fopen(FILE_CATS, "r");
    if (fp == NULL) return;

    int    id;
    char   name[MAX_STR];
    double amount;
    while (fscanf(fp, "%d|%63[^|]|%lf\n", &id, name, &amount) == 3) {
        CatNode *node = (CatNode *)malloc(sizeof(CatNode));
        if (node == NULL) continue;
        node->id = id;
        safeStrncpy(node->name, name, MAX_STR);
        node->amount = amount;
        catAppend(node);
        if (id >= g_catNextId) g_catNextId = id + 1;
    }
    fclose(fp);
}


/*--- 工资支出数据的序列化与反序列化 ---*/

/*
 * savePayments - 将工资支出链表写入文件
 * 文件格式：id|emp_id|cat_id|amount|date
 */
static void savePayments(void)
{
    FILE *fp = fopen(FILE_PAYMENTS, "w");
    if (fp == NULL) {
        printf("  [错误] 无法打开文件 %s 进行写入！\n", FILE_PAYMENTS);
        return;
    }
    PayNode *p = g_payHead;
    while (p != NULL) {
        fprintf(fp, "%d|%d|%d|%.2f|%s\n",
                p->id, p->emp_id, p->cat_id, p->amount, p->date);
        p = p->next;
    }
    fclose(fp);
}

/*
 * loadPayments - 从文件加载工资支出数据
 * 日期字段使用 %63[^\n] 匹配行尾，避免换行符干扰
 */
static void loadPayments(void)
{
    FILE *fp = fopen(FILE_PAYMENTS, "r");
    if (fp == NULL) return;

    int    id, emp_id, cat_id;
    double amount;
    char   date[MAX_STR];
    while (fscanf(fp, "%d|%d|%d|%lf|%63[^\n]\n",
                  &id, &emp_id, &cat_id, &amount, date) == 5) {
        PayNode *node = (PayNode *)malloc(sizeof(PayNode));
        if (node == NULL) continue;
        node->id = id;
        node->emp_id = emp_id;
        node->cat_id = cat_id;
        node->amount = amount;
        safeStrncpy(node->date, date, MAX_STR);
        payAppend(node);
        if (id >= g_payNextId) g_payNextId = id + 1;
    }
    fclose(fp);
}


/*--- 管理员数据的序列化与反序列化 ---*/

/*
 * saveAdmins - 将管理员链表写入文件
 * 文件格式：username|password
 */
static void saveAdmins(void)
{
    FILE *fp = fopen(FILE_ADMINS, "w");
    if (fp == NULL) return;
    AdminNode *p = g_adminHead;
    while (p != NULL) {
        fprintf(fp, "%s|%s\n", p->username, p->password);
        p = p->next;
    }
    fclose(fp);
}

/*
 * loadAdmins - 从文件加载管理员数据
 */
static void loadAdmins(void)
{
    FILE *fp = fopen(FILE_ADMINS, "r");
    if (fp == NULL) return;

    char username[MAX_STR], password[MAX_STR];
    while (fscanf(fp, "%63[^|]|%63[^\n]\n", username, password) == 2) {
        AdminNode *node = (AdminNode *)malloc(sizeof(AdminNode));
        if (node == NULL) continue;
        safeStrncpy(node->username, username, MAX_STR);
        safeStrncpy(node->password, password, MAX_STR);
        adminAppend(node);
    }
    fclose(fp);
}


/*--- 批量操作：一次性保存/加载所有数据 ---*/

/* saveAll - 保存全部五类数据到对应文件 */
static void saveAll(void)
{
    saveRoles();
    saveEmps();
    saveCats();
    savePayments();
    saveAdmins();
}

/* loadAll - 从文件加载全部五类数据 */
static void loadAll(void)
{
    loadRoles();
    loadEmps();
    loadCats();
    loadPayments();
    loadAdmins();
}


/* ======================== 链表内存释放函数 ======================== */

/*
 * 【设计说明】程序退出前必须释放所有动态分配的内存。
 * 虽然操作系统会在进程结束时回收所有内存，
 * 但良好的编程习惯要求显式释放——这有助于：
 *   1. 使用 Valgrind 等工具检测真正的内存泄漏
 *   2. 培养"谁申请谁释放"的资源管理意识
 *   3. 为将来重构为可热加载/热重载的架构打基础
 *
 * 释放算法：遍历链表，用临时指针保存当前节点，
 *           移动到下一个节点后再 free，避免 use-after-free。
 */

/* freeAllRoles - 释放角色链表全部节点 */
static void freeAllRoles(void)
{
    RoleNode *p = g_roleHead;
    while (p != NULL) {
        RoleNode *tmp = p;
        p = p->next;
        free(tmp);
    }
    g_roleHead = NULL;
}

/* freeAllEmps - 释放员工链表全部节点 */
static void freeAllEmps(void)
{
    EmpNode *p = g_empHead;
    while (p != NULL) {
        EmpNode *tmp = p;
        p = p->next;
        free(tmp);
    }
    g_empHead = NULL;
}

/* freeAllCats - 释放工资类别链表全部节点 */
static void freeAllCats(void)
{
    CatNode *p = g_catHead;
    while (p != NULL) {
        CatNode *tmp = p;
        p = p->next;
        free(tmp);
    }
    g_catHead = NULL;
}

/* freeAllPayments - 释放工资支出链表全部节点 */
static void freeAllPayments(void)
{
    PayNode *p = g_payHead;
    while (p != NULL) {
        PayNode *tmp = p;
        p = p->next;
        free(tmp);
    }
    g_payHead = NULL;
}

/* freeAllAdmins - 释放管理员链表全部节点 */
static void freeAllAdmins(void)
{
    AdminNode *p = g_adminHead;
    while (p != NULL) {
        AdminNode *tmp = p;
        p = p->next;
        free(tmp);
    }
    g_adminHead = NULL;
}

/* freeAll - 释放全部五条链表 */
static void freeAll(void)
{
    freeAllRoles();
    freeAllEmps();
    freeAllCats();
    freeAllPayments();
    freeAllAdmins();
}


/* ======================== 模块一：登录与账户管理 ======================== */

/*
 * login - 用户登录验证
 *
 * 功能：提示用户输入用户名和密码，在管理员链表中查找匹配项。
 *       登录成功后将用户名保存到全局变量 g_currentUser。
 *
 * 返回值：
 *   1 - 登录成功
 *   0 - 用户名或密码不匹配
 *
 * 安全说明：
 *   密码采用明文比对，仅适用于课程项目。
 *   生产环境应使用哈希+盐值（如 bcrypt）存储和验证密码。
 */
static int login(void)
{
    char username[MAX_STR], password[MAX_STR];

    printTitle("【系统登录】");
    printf("  用户名：");
    safeInput(username, sizeof(username));
    printf("  密  码：");
    safeInput(password, sizeof(password));

    /* 遍历管理员链表，逐一比对用户名和密码 */
    AdminNode *p = g_adminHead;
    while (p != NULL) {
        if (strcmp(p->username, username) == 0 &&
            strcmp(p->password, password) == 0) {
            safeStrncpy(g_currentUser, username, MAX_STR);
            printf("\n  [成功] 欢迎您，%s！登录成功。\n", username);
            return 1;
        }
        p = p->next;
    }

    printf("\n  [失败] 用户名或密码错误！\n");
    return 0;
}

/*
 * changePassword - 修改当前登录用户的密码
 *
 * 流程：
 *   1. 验证旧密码是否正确
 *   2. 输入新密码并要求二次确认
 *   3. 校验新密码长度 >= 3
 *   4. 更新链表节点并保存到文件
 *
 * 设计考量：
 *   - 要求输入旧密码防止他人趁用户离开时篡改
 *   - 二次确认防止输入错误
 *   - 最小长度限制防止设置空密码
 */
static void changePassword(void)
{
    char oldPwd[MAX_STR], newPwd[MAX_STR], confirmPwd[MAX_STR];

    printTitle("【修改密码】");

    printf("  请输入旧密码：");
    safeInput(oldPwd, sizeof(oldPwd));

    /* 在链表中定位当前用户节点并验证旧密码 */
    AdminNode *p = g_adminHead;
    while (p != NULL) {
        if (strcmp(p->username, g_currentUser) == 0) {
            if (strcmp(p->password, oldPwd) != 0) {
                printf("  [错误] 旧密码不正确！\n");
                return;
            }
            break;
        }
        p = p->next;
    }
    if (p == NULL) {
        printf("  [错误] 当前用户信息异常！\n");
        return;
    }

    printf("  请输入新密码：");
    safeInput(newPwd, sizeof(newPwd));
    printf("  请确认新密码：");
    safeInput(confirmPwd, sizeof(confirmPwd));

    /* 一致性校验 */
    if (strcmp(newPwd, confirmPwd) != 0) {
        printf("  [错误] 两次输入的新密码不一致！\n");
        return;
    }

    /* 长度校验 */
    if (strlen(newPwd) < 3) {
        printf("  [错误] 新密码长度不能少于3个字符！\n");
        return;
    }

    /* 更新密码并持久化 */
    safeStrncpy(p->password, newPwd, MAX_STR);
    saveAdmins();
    printf("  [成功] 密码修改成功！\n");
}


/* ======================== 模块二：角色信息管理 ======================== */

/*
 * 【模块概述】角色信息管理
 *
 * 角色（Role）代表教师的职称分类，如教授、副教授、讲师。
 * 每个角色有唯一编号、名称和描述。
 * 员工通过 role_id 字段关联到某个角色。
 *
 * 提供的操作：增、删、改、查
 */

/*
 * roleAdd - 添加新角色
 *
 * 流程：分配节点 → 自动分配编号 → 输入名称和描述 → 追加到链表 → 保存文件
 * 编号由全局计数器 g_roleNextId 自增分配，保证唯一性
 */
static void roleAdd(void)
{
    printTitle("【添加角色】");

    RoleNode *node = (RoleNode *)malloc(sizeof(RoleNode));
    if (node == NULL) {
        printf("  [错误] 内存分配失败！\n");
        return;
    }

    node->id = g_roleNextId++;
    printf("  角色编号（自动分配）：%d\n", node->id);

    printf("  请输入角色名称：");
    safeInput(node->name, MAX_STR);
    printf("  请输入角色描述：");
    safeInput(node->desc, MAX_STR);

    roleAppend(node);
    saveRoles();
    printf("  [成功] 角色 \"%s\"（编号 %d）添加成功！\n", node->name, node->id);
}

/*
 * roleDelete - 删除指定角色
 *
 * 流程：先展示所有角色列表 → 输入编号 → 调用 roleDeleteById 删除 → 保存
 * 注意：删除角色不会级联删除关联的员工（简化处理）
 */
static void roleDelete(void)
{
    printTitle("【删除角色】");

    if (g_roleHead == NULL) {
        printf("  [提示] 暂无角色信息。\n");
        return;
    }

    /* 先展示完整列表，方便用户确认要删除的编号 */
    printf("  %-8s %-16s %-24s\n", "编号", "名称", "描述");
    printLine();
    RoleNode *p = g_roleHead;
    while (p != NULL) {
        printf("  %-8d %-16s %-24s\n", p->id, p->name, p->desc);
        p = p->next;
    }
    printLine();

    int id = inputInt("  请输入要删除的角色编号：");

    if (roleDeleteById(id)) {
        saveRoles();
        printf("  [成功] 角色编号 %d 已删除。\n", id);
    } else {
        printf("  [错误] 未找到编号为 %d 的角色。\n", id);
    }
}

/*
 * roleModify - 修改角色信息
 *
 * 设计亮点："回车保持不变"模式
 *   用户可以直接回车跳过不想修改的字段，降低操作负担。
 *   只有非空输入才会覆盖原值。
 */
static void roleModify(void)
{
    printTitle("【修改角色】");

    if (g_roleHead == NULL) {
        printf("  [提示] 暂无角色信息。\n");
        return;
    }

    int id = inputInt("  请输入要修改的角色编号：");
    RoleNode *p = roleFindById(id);
    if (p == NULL) {
        printf("  [错误] 未找到编号为 %d 的角色。\n", id);
        return;
    }

    printf("  当前信息：名称=%s，描述=%s\n", p->name, p->desc);

    char buf[MAX_STR];
    printf("  请输入新的角色名称（直接回车保持不变）：");
    safeInput(buf, sizeof(buf));
    if (strlen(buf) > 0) {
        safeStrncpy(p->name, buf, MAX_STR);
    }

    printf("  请输入新的角色描述（直接回车保持不变）：");
    safeInput(buf, sizeof(buf));
    if (strlen(buf) > 0) {
        safeStrncpy(p->desc, buf, MAX_STR);
    }

    saveRoles();
    printf("  [成功] 角色编号 %d 信息已更新。\n", id);
}

/*
 * roleQuery - 查询并展示所有角色信息
 * 以表格形式输出，底部显示记录总数
 */
static void roleQuery(void)
{
    printTitle("【查询角色】");

    if (g_roleHead == NULL) {
        printf("  [提示] 暂无角色信息。\n");
        return;
    }

    printf("  %-8s %-16s %-24s\n", "编号", "名称", "描述");
    printLine();
    RoleNode *p = g_roleHead;
    int count = 0;
    while (p != NULL) {
        printf("  %-8d %-16s %-24s\n", p->id, p->name, p->desc);
        count++;
        p = p->next;
    }
    printLine();
    printf("  共 %d 条角色记录。\n", count);
}

/*
 * roleMenu - 角色管理子菜单
 * 采用 do-while 循环实现"操作后返回菜单"的交互模式
 */
static void roleMenu(void)
{
    int choice;
    do {
        printTitle("【角色信息管理】");
        printf("  1. 添加角色\n");
        printf("  2. 删除角色\n");
        printf("  3. 修改角色\n");
        printf("  4. 查询角色\n");
        printf("  0. 返回上级菜单\n");
        printLine();
        choice = inputInt("  请选择操作：");

        switch (choice) {
            case 1: roleAdd();    break;
            case 2: roleDelete(); break;
            case 3: roleModify(); break;
            case 4: roleQuery();  break;
            case 0: break;
            default: printf("  [提示] 无效选择，请重新输入。\n");
        }
        if (choice != 0) pressAnyKey();
    } while (choice != 0);
}


/* ======================== 模块三：员工信息管理 ======================== */

/*
 * 【模块概述】员工信息管理
 *
 * 员工（Employee）是系统的核心实体，代表学校中的教师。
 * 每个员工关联一个角色（职称），并拥有登录密码。
 *
 * 注意：员工与管理员是独立的两个实体——
 * 管理员负责系统管理，员工是工资发放的对象。
 */

/*
 * empAdd - 添加新员工
 *
 * 流程：分配节点 → 输入基本信息 → 展示可选角色列表 → 选择角色 → 保存
 * 设计亮点：添加员工时展示角色列表，避免用户记编号
 */
static void empAdd(void)
{
    printTitle("【添加员工】");

    EmpNode *node = (EmpNode *)malloc(sizeof(EmpNode));
    if (node == NULL) {
        printf("  [错误] 内存分配失败！\n");
        return;
    }

    node->id = g_empNextId++;
    printf("  员工编号（自动分配）：%d\n", node->id);

    printf("  请输入员工姓名：");
    safeInput(node->name, MAX_STR);
    printf("  请输入登录密码：");
    safeInput(node->password, MAX_STR);
    printf("  请输入性别（男/女）：");
    safeInput(node->gender, MAX_STR);

    /* 展示可选角色列表，降低用户记忆负担 */
    if (g_roleHead != NULL) {
        printf("\n  可选角色列表：\n");
        printf("  %-8s %-16s\n", "编号", "名称");
        RoleNode *rp = g_roleHead;
        while (rp != NULL) {
            printf("  %-8d %-16s\n", rp->id, rp->name);
            rp = rp->next;
        }
    }
    node->role_id = inputInt("  请输入角色编号：");

    empAppend(node);
    saveEmps();
    printf("  [成功] 员工 \"%s\"（编号 %d）添加成功！\n", node->name, node->id);
}

/*
 * empDelete - 删除指定员工
 * 注意：删除员工不会级联删除其工资支出记录
 */
static void empDelete(void)
{
    printTitle("【删除员工】");

    if (g_empHead == NULL) {
        printf("  [提示] 暂无员工信息。\n");
        return;
    }

    int id = inputInt("  请输入要删除的员工编号：");

    if (empDeleteById(id)) {
        saveEmps();
        printf("  [成功] 员工编号 %d 已删除。\n", id);
    } else {
        printf("  [错误] 未找到编号为 %d 的员工。\n", id);
    }
}

/*
 * empModify - 修改员工信息
 * 支持"回车保持不变"模式，输入0则角色编号不变
 */
static void empModify(void)
{
    printTitle("【修改员工】");

    if (g_empHead == NULL) {
        printf("  [提示] 暂无员工信息。\n");
        return;
    }

    int id = inputInt("  请输入要修改的员工编号：");
    EmpNode *p = empFindById(id);
    if (p == NULL) {
        printf("  [错误] 未找到编号为 %d 的员工。\n", id);
        return;
    }

    printf("  当前信息：姓名=%s，性别=%s，角色编号=%d\n",
           p->name, p->gender, p->role_id);

    char buf[MAX_STR];
    printf("  请输入新的姓名（直接回车保持不变）：");
    safeInput(buf, sizeof(buf));
    if (strlen(buf) > 0) safeStrncpy(p->name, buf, MAX_STR);

    printf("  请输入新的性别（直接回车保持不变）：");
    safeInput(buf, sizeof(buf));
    if (strlen(buf) > 0) safeStrncpy(p->gender, buf, MAX_STR);

    printf("  请输入新的角色编号（输入0保持不变）：");
    int rid = inputInt("");
    if (rid > 0) p->role_id = rid;

    saveEmps();
    printf("  [成功] 员工编号 %d 信息已更新。\n", id);
}

/*
 * empQuery - 查询并展示所有员工信息
 * 展示时会关联查询角色名称，提供更直观的信息
 */
static void empQuery(void)
{
    printTitle("【查询员工】");

    if (g_empHead == NULL) {
        printf("  [提示] 暂无员工信息。\n");
        return;
    }

    printf("  %-8s %-12s %-8s %-8s %-12s\n",
           "编号", "姓名", "性别", "角色ID", "角色名称");
    printLine();
    EmpNode *p = g_empHead;
    int count = 0;
    while (p != NULL) {
        /* 关联查询：通过 role_id 查找角色名称 */
        RoleNode *r = roleFindById(p->role_id);
        printf("  %-8d %-12s %-8s %-8d %-12s\n",
               p->id, p->name, p->gender, p->role_id,
               r ? r->name : "未知");
        count++;
        p = p->next;
    }
    printLine();
    printf("  共 %d 条员工记录。\n", count);
}

/* empMenu - 员工管理子菜单 */
static void empMenu(void)
{
    int choice;
    do {
        printTitle("【员工信息管理】");
        printf("  1. 添加员工\n");
        printf("  2. 删除员工\n");
        printf("  3. 修改员工\n");
        printf("  4. 查询员工\n");
        printf("  0. 返回上级菜单\n");
        printLine();
        choice = inputInt("  请选择操作：");

        switch (choice) {
            case 1: empAdd();    break;
            case 2: empDelete(); break;
            case 3: empModify(); break;
            case 4: empQuery();  break;
            case 0: break;
            default: printf("  [提示] 无效选择，请重新输入。\n");
        }
        if (choice != 0) pressAnyKey();
    } while (choice != 0);
}


/* ======================== 模块四：工资类别管理 ======================== */

/*
 * 【模块概述】工资类别管理
 *
 * 工资类别（Category）定义了工资的组成部分，
 * 如基本工资、岗位津贴、绩效奖金、交通补贴等。
 * 每个类别有一个默认金额，在添加支出记录时可覆盖。
 *
 * 设计说明：
 *   此处没有"修改"功能——如果金额变化，建议新增类别而非修改旧类别，
 *   这样可以保留历史记录的金额参照。但删除和查询功能完备。
 */

/*
 * catAdd - 添加工资类别
 */
static void catAdd(void)
{
    printTitle("【添加工资类别】");

    CatNode *node = (CatNode *)malloc(sizeof(CatNode));
    if (node == NULL) {
        printf("  [错误] 内存分配失败！\n");
        return;
    }

    node->id = g_catNextId++;
    printf("  类别编号（自动分配）：%d\n", node->id);

    printf("  请输入类别名称（如：基本工资、岗位津贴、绩效奖金等）：");
    safeInput(node->name, MAX_STR);
    node->amount = inputDouble("  请输入金额：");

    catAppend(node);
    saveCats();
    printf("  [成功] 工资类别 \"%s\"（编号 %d，金额 %.2f）添加成功！\n",
           node->name, node->id, node->amount);
}

/*
 * catDelete - 删除工资类别
 * 先展示列表供用户确认，再执行删除
 */
static void catDelete(void)
{
    printTitle("【删除工资类别】");

    if (g_catHead == NULL) {
        printf("  [提示] 暂无工资类别信息。\n");
        return;
    }

    printf("  %-8s %-20s %-12s\n", "编号", "名称", "金额");
    printLine();
    CatNode *p = g_catHead;
    while (p != NULL) {
        printf("  %-8d %-20s %-12.2f\n", p->id, p->name, p->amount);
        p = p->next;
    }
    printLine();

    int id = inputInt("  请输入要删除的类别编号：");

    if (catDeleteById(id)) {
        saveCats();
        printf("  [成功] 工资类别编号 %d 已删除。\n", id);
    } else {
        printf("  [错误] 未找到编号为 %d 的类别。\n", id);
    }
}

/*
 * catQuery - 查询所有工资类别
 * 展示时同步计算并显示合计金额，提供财务概览
 */
static void catQuery(void)
{
    printTitle("【查询工资类别】");

    if (g_catHead == NULL) {
        printf("  [提示] 暂无工资类别信息。\n");
        return;
    }

    printf("  %-8s %-20s %-12s\n", "编号", "名称", "金额(元)");
    printLine();
    CatNode *p = g_catHead;
    int count = 0;
    double total = 0.0;
    while (p != NULL) {
        printf("  %-8d %-20s %-12.2f\n", p->id, p->name, p->amount);
        total += p->amount;
        count++;
        p = p->next;
    }
    printLine();
    printf("  共 %d 条类别记录，合计金额：%.2f 元\n", count, total);
}

/* catMenu - 工资类别管理子菜单 */
static void catMenu(void)
{
    int choice;
    do {
        printTitle("【工资类别管理】");
        printf("  1. 添加工资类别\n");
        printf("  2. 删除工资类别\n");
        printf("  3. 查询工资类别\n");
        printf("  0. 返回上级菜单\n");
        printLine();
        choice = inputInt("  请选择操作：");

        switch (choice) {
            case 1: catAdd();    break;
            case 2: catDelete(); break;
            case 3: catQuery();  break;
            case 0: break;
            default: printf("  [提示] 无效选择，请重新输入。\n");
        }
        if (choice != 0) pressAnyKey();
    } while (choice != 0);
}


/* ======================== 模块五：工资支出管理 ======================== */

/*
 * 【模块概述】工资支出管理
 *
 * 工资支出（Payment）是系统的核心业务记录，
 * 记录了"某员工在某日期收到了某类别的工资"。
 * 通过 emp_id 和 cat_id 关联员工和工资类别。
 *
 * 设计说明：
 *   - 添加支出时会先展示员工和类别列表，降低出错概率
 *   - 金额默认使用类别金额，但允许手动修改（灵活性）
 *   - 查询支持按员工筛选，方便查看个人工资明细
 */

/*
 * payAdd - 添加工资支出记录
 *
 * 流程：
 *   1. 展示员工列表和工资类别列表供参考
 *   2. 输入员工编号（验证存在性）
 *   3. 输入类别编号（验证存在性，显示默认金额）
 *   4. 输入实际金额（可修改默认值）
 *   5. 输入日期
 *   6. 保存到文件
 *
 * 防御性设计：
 *   - 员工/类别不存在时直接返回，不创建无效记录
 *   - 内存分配失败时清理已分配的节点，避免内存泄漏
 */
static void payAdd(void)
{
    printTitle("【添加工资支出】");

    /* 前置检查：必须先有员工和工资类别才能添加支出 */
    if (g_empHead == NULL) {
        printf("  [提示] 暂无员工信息，请先添加员工。\n");
        return;
    }

    /* 展示员工列表 */
    printf("  当前员工列表：\n");
    printf("  %-8s %-12s\n", "编号", "姓名");
    EmpNode *ep = g_empHead;
    while (ep != NULL) {
        printf("  %-8d %-12s\n", ep->id, ep->name);
        ep = ep->next;
    }
    printLine();

    if (g_catHead == NULL) {
        printf("  [提示] 暂无工资类别信息，请先添加类别。\n");
        return;
    }

    /* 展示工资类别列表 */
    printf("  当前工资类别列表：\n");
    printf("  %-8s %-20s %-12s\n", "编号", "名称", "金额");
    CatNode *cp = g_catHead;
    while (cp != NULL) {
        printf("  %-8d %-20s %-12.2f\n", cp->id, cp->name, cp->amount);
        cp = cp->next;
    }
    printLine();

    PayNode *node = (PayNode *)malloc(sizeof(PayNode));
    if (node == NULL) {
        printf("  [错误] 内存分配失败！\n");
        return;
    }

    node->id = g_payNextId++;
    printf("  支出编号（自动分配）：%d\n", node->id);

    /* 输入并验证员工编号 */
    node->emp_id = inputInt("  请输入员工编号：");
    if (empFindById(node->emp_id) == NULL) {
        printf("  [错误] 未找到编号为 %d 的员工。\n", node->emp_id);
        free(node);
        return;
    }

    /* 输入并验证类别编号，同时显示默认金额 */
    node->cat_id = inputInt("  请输入工资类别编号：");
    CatNode *cat = catFindById(node->cat_id);
    if (cat == NULL) {
        printf("  [错误] 未找到编号为 %d 的类别。\n", node->cat_id);
        free(node);
        return;
    }

    /* 默认使用类别金额，允许手动覆盖 */
    printf("  类别 \"%s\" 默认金额：%.2f 元\n", cat->name, cat->amount);
    node->amount = inputDouble("  请输入支出金额（可修改）：");

    printf("  请输入支出日期（格式：yyyy-mm-dd）：");
    safeInput(node->date, MAX_STR);

    payAppend(node);
    savePayments();
    printf("  [成功] 工资支出记录（编号 %d）添加成功！\n", node->id);
}

/*
 * payQuery - 查询工资支出记录
 *
 * 参数交互：用户输入员工编号查看该员工的支出明细，
 *           输入 0 则查看全部记录。
 *
 * 展示内容：关联查询员工姓名和类别名称，显示合计金额
 */
static void payQuery(void)
{
    printTitle("【查询工资支出】");

    if (g_payHead == NULL) {
        printf("  [提示] 暂无工资支出记录。\n");
        return;
    }

    int empFilter = inputInt("  请输入员工编号查看（输入0查看全部）：");

    printf("  %-8s %-10s %-10s %-12s %-14s %-12s\n",
           "编号", "员工编号", "员工姓名", "类别名称", "金额(元)", "日期");
    printLine();

    PayNode *p = g_payHead;
    int count = 0;
    double total = 0.0;
    while (p != NULL) {
        /* 筛选逻辑：empFilter==0 时显示全部，否则只显示匹配的员工 */
        if (empFilter == 0 || p->emp_id == empFilter) {
            EmpNode *emp = empFindById(p->emp_id);
            CatNode *cat = catFindById(p->cat_id);
            printf("  %-8d %-10d %-10s %-12s %-14.2f %-12s\n",
                   p->id, p->emp_id,
                   emp ? emp->name : "未知",
                   cat ? cat->name : "未知",
                   p->amount, p->date);
            total += p->amount;
            count++;
        }
        p = p->next;
    }
    printLine();
    printf("  共 %d 条记录，合计金额：%.2f 元\n", count, total);
}

/* payMenu - 工资支出管理子菜单 */
static void payMenu(void)
{
    int choice;
    do {
        printTitle("【工资支出管理】");
        printf("  1. 添加工资支出\n");
        printf("  2. 查询工资支出\n");
        printf("  0. 返回上级菜单\n");
        printLine();
        choice = inputInt("  请选择操作：");

        switch (choice) {
            case 1: payAdd();   break;
            case 2: payQuery(); break;
            case 0: break;
            default: printf("  [提示] 无效选择，请重新输入。\n");
        }
        if (choice != 0) pressAnyKey();
    } while (choice != 0);
}


/* ======================== 模块六：信息浏览与查看 ======================== */

/*
 * browseAll - 系统信息总览
 *
 * 功能：汇总展示所有数据的统计信息，包括：
 *   - 各实体的记录数
 *   - 工资支出总额
 *   - 可选的详细信息查看
 *
 * 设计目的：
 *   提供一个"仪表盘"式的总览视图，
 *   让管理员快速了解系统数据规模，无需逐个模块查看。
 */
static void browseAll(void)
{
    printTitle("【系统信息总览】");

    /* 遍历各链表统计记录数 */
    int roleCount = 0;
    RoleNode *rp = g_roleHead;
    while (rp != NULL) { roleCount++; rp = rp->next; }

    int empCount = 0;
    EmpNode *ep = g_empHead;
    while (ep != NULL) { empCount++; ep = ep->next; }

    int catCount = 0;
    CatNode *cp = g_catHead;
    while (cp != NULL) { catCount++; cp = cp->next; }

    int payCount = 0;
    double payTotal = 0.0;
    PayNode *pp = g_payHead;
    while (pp != NULL) { payCount++; payTotal += pp->amount; pp = pp->next; }

    /* 展示统计表格 */
    printf("  当前登录用户：%s\n\n", g_currentUser);
    printf("  %-20s %-10s\n", "数据类别", "记录数");
    printLine();
    printf("  %-20s %-10d\n", "角色信息", roleCount);
    printf("  %-20s %-10d\n", "员工信息", empCount);
    printf("  %-20s %-10d\n", "工资类别", catCount);
    printf("  %-20s %-10d\n", "工资支出", payCount);
    printLine();
    printf("  工资支出总计：%.2f 元\n\n", payTotal);

    /* 可选：查看各模块的详细数据 */
    int detail = inputInt("  是否查看详细信息？(1=是, 0=否)：");
    if (detail == 1) {
        roleQuery();
        pressAnyKey();
        empQuery();
        pressAnyKey();
        catQuery();
        pressAnyKey();
        payQuery();
    }
}


/* ======================== 模块七：测试数据注入 ======================== */

/*
 * insertTestData - 插入预设的测试数据
 *
 * 功能：清空当前所有数据，然后插入一组完整的测试数据，
 *       包括管理员、角色、员工、工资类别和支出记录。
 *
 * 测试数据设计思路：
 *   - 2个管理员：admin 和 teacher（方便测试多账户）
 *   - 3个角色：教授、副教授、讲师（覆盖高校职称体系）
 *   - 5个员工：覆盖不同角色和性别
 *   - 4个工资类别：基本工资 + 3种补贴/奖金
 *   - 6条支出记录：覆盖多个员工和类别
 *
 * 使用场景：
 *   首次运行或需要重置数据时选择"测试模式"
 */
static void insertTestData(void)
{
    printf("\n  [测试模式] 正在插入测试数据...\n");

    /*--- 第一步：清空所有已有数据和计数器 ---*/
    freeAll();
    g_roleNextId = 1;
    g_empNextId  = 1;
    g_catNextId  = 1;
    g_payNextId  = 1;

    /*--- 第二步：创建管理员账户 ---*/
    AdminNode *a1 = (AdminNode *)malloc(sizeof(AdminNode));
    if (a1 == NULL) {
        printf("  [错误] 内存分配失败！\n");
        return;
    }
    safeStrncpy(a1->username, "admin", MAX_STR);
    safeStrncpy(a1->password, "123456", MAX_STR);
    adminAppend(a1);

    AdminNode *a2 = (AdminNode *)malloc(sizeof(AdminNode));
    if (a2 == NULL) {
        printf("  [错误] 内存分配失败！\n");
        return;
    }
    safeStrncpy(a2->username, "teacher", MAX_STR);
    safeStrncpy(a2->password, "123456", MAX_STR);
    adminAppend(a2);

    /*--- 第三步：创建角色信息 ---*/
    const char *roleNames[]  = {"教授", "副教授", "讲师"};
    const char *roleDescs[]  = {"正高级职称", "副高级职称", "中级职称"};
    for (int i = 0; i < 3; i++) {
        RoleNode *node = (RoleNode *)malloc(sizeof(RoleNode));
        if (node == NULL) {
            printf("  [错误] 内存分配失败！\n");
            return;
        }
        node->id = g_roleNextId++;
        safeStrncpy(node->name, roleNames[i], MAX_STR);
        safeStrncpy(node->desc, roleDescs[i], MAX_STR);
        roleAppend(node);
    }

    /*--- 第四步：创建员工信息 ---*/
    struct { const char *name; const char *gender; int roleId; } emps[] = {
        {"张三", "男", 1},
        {"李四", "女", 1},
        {"王五", "男", 2},
        {"赵六", "女", 2},
        {"孙七", "男", 3},
    };
    for (int i = 0; i < 5; i++) {
        EmpNode *node = (EmpNode *)malloc(sizeof(EmpNode));
        if (node == NULL) {
            printf("  [错误] 内存分配失败！\n");
            return;
        }
        node->id = g_empNextId++;
        safeStrncpy(node->name, emps[i].name, MAX_STR);
        safeStrncpy(node->password, "123456", MAX_STR);
        safeStrncpy(node->gender, emps[i].gender, MAX_STR);
        node->role_id = emps[i].roleId;
        empAppend(node);
    }

    /*--- 第五步：创建工资类别 ---*/
    struct { const char *name; double amount; } cats[] = {
        {"基本工资",  8000.00},
        {"岗位津贴",  3000.00},
        {"绩效奖金",  2000.00},
        {"交通补贴",   500.00},
    };
    for (int i = 0; i < 4; i++) {
        CatNode *node = (CatNode *)malloc(sizeof(CatNode));
        if (node == NULL) {
            printf("  [错误] 内存分配失败！\n");
            return;
        }
        node->id = g_catNextId++;
        safeStrncpy(node->name, cats[i].name, MAX_STR);
        node->amount = cats[i].amount;
        catAppend(node);
    }

    /*--- 第六步：创建工资支出记录 ---*/
    struct { int empId; int catId; double amount; const char *date; } pays[] = {
        {1, 1, 8000.00, "2025-09-01"},
        {1, 2, 3000.00, "2025-09-01"},
        {2, 1, 8000.00, "2025-09-01"},
        {3, 1, 7000.00, "2025-09-01"},
        {4, 1, 7000.00, "2025-09-01"},
        {5, 1, 5000.00, "2025-09-01"},
    };
    for (int i = 0; i < 6; i++) {
        PayNode *node = (PayNode *)malloc(sizeof(PayNode));
        if (node == NULL) {
            printf("  [错误] 内存分配失败！\n");
            return;
        }
        node->id = g_payNextId++;
        node->emp_id = pays[i].empId;
        node->cat_id = pays[i].catId;
        node->amount = pays[i].amount;
        safeStrncpy(node->date, pays[i].date, MAX_STR);
        payAppend(node);
    }

    /*--- 第七步：将所有测试数据持久化到文件 ---*/
    saveAll();
    printf("  [测试模式] 测试数据插入完成！\n");
    printf("  [测试模式] 管理员账户：admin/123456 或 teacher/123456\n");
}


/* ======================== 主菜单 ======================== */

/*
 * mainMenu - 系统主菜单
 *
 * 功能：登录成功后进入的顶层菜单，提供六大功能模块的入口。
 *
 * 菜单结构：
 *   ┌─────────────────────────────────────┐
 *   │  1. 角色信息管理  →  CRUD 子菜单    │
 *   │  2. 员工信息管理  →  CRUD 子菜单    │
 *   │  3. 工资类别管理  →  CRUD 子菜单    │
 *   │  4. 工资支出管理  →  增/查 子菜单   │
 *   │  5. 信息浏览与查看 → 统计总览       │
 *   │  6. 修改密码                        │
 *   │  0. 退出系统（自动保存数据）        │
 *   └─────────────────────────────────────┘
 *
 * 退出时自动调用 saveAll()，确保所有数据持久化。
 */
static void mainMenu(void)
{
    int choice;
    do {
        printTitle("【教师工资信息管理系统 - 主菜单】");
        printf("  当前用户：%s\n\n", g_currentUser);
        printf("  1. 角色信息管理\n");
        printf("  2. 员工信息管理\n");
        printf("  3. 工资类别管理\n");
        printf("  4. 工资支出管理\n");
        printf("  5. 信息浏览与查看\n");
        printf("  6. 修改密码\n");
        printf("  0. 退出系统\n");
        printLine();
        choice = inputInt("  请选择操作：");

        switch (choice) {
            case 1: roleMenu();  break;
            case 2: empMenu();   break;
            case 3: catMenu();   break;
            case 4: payMenu();   break;
            case 5: browseAll(); break;
            case 6: changePassword(); break;
            case 0:
                saveAll();
                printf("\n  [系统] 数据已保存，感谢使用，再见！\n\n");
                break;
            default:
                printf("  [提示] 无效选择，请重新输入。\n");
        }
        if (choice != 0) pressAnyKey();
    } while (choice != 0);
}


/* ======================== 主函数 ======================== */

/*
 * main - 程序入口
 *
 * 整体流程概述：
 *   ┌──────────────┐     ┌──────────────┐     ┌──────────────┐
 *   │  显示欢迎信息 │────?│  选择启动模式 │────?│  登录验证    │
 *   └──────────────┘     └──────────────┘     └──────────────┘
 *         测试模式 ──? 插入预设数据           │
 *         正常模式 ──? 从文件加载             ▼
 *                                    ┌──────────────┐
 *                                    │   主菜单循环  │
 *                                    └──────────────┘
 *                                             │
 *                                             ▼
 *                                    ┌──────────────┐
 *                                    │  保存 & 退出  │
 *                                    └──────────────┘
 *
 * 启动模式说明：
 *   - 测试模式（输入1）：清空数据，插入预设的测试数据集
 *   - 正常模式（输入2）：从文件加载已有数据；若无管理员则创建默认账户
 *
 * 登录安全：
 *   最多允许 3 次登录尝试，超过后程序自动退出。
 *   这是一个简单的暴力破解防护机制。
 *
 * 返回值：0 表示正常退出
 */
int main(void)
{
    /*--- 显示系统启动横幅 ---*/
    printf("\n");
    printf("  ╔══════════════════════════════════════════════════╗\n");
    printf("  ║         教师工资信息管理系统 v1.0               ║\n");
    printf("  ║   Teacher Salary Information Management System  ║\n");
    printf("  ╠══════════════════════════════════════════════════╣\n");
    printf("  ║  学生：惠俊卓  学号：424123888888               ║\n");
    printf("  ║  班级：华信竞赛队A部║\n");
    printf("  ║  审核：HuiJunzhuo║\n");
    printf("  ╚══════════════════════════════════════════════════╝\n");

    /*
     * 启动模式选择
     * 测试模式适合演示和调试，正常模式适合实际使用。
     * 两种模式共享后续的登录和主菜单流程。
     */
    printf("\n  请选择启动模式：\n");
    printf("  1. 测试模式（插入预设测试数据）\n");
    printf("  2. 正常模式（从文件加载数据）\n");
    int mode = inputInt("  请选择：");

    if (mode == 1) {
        insertTestData();
    } else {
        /* 正常模式：从持久化文件恢复数据 */
        loadAll();

        /*
         * 首次运行保护：如果管理员表为空，自动创建默认管理员。
         * 这避免了"没有管理员就无法登录"的死锁问题。
         */
        if (g_adminHead == NULL) {
            printf("  [系统] 未检测到管理员账户，已创建默认账户。\n");
            printf("  [系统] 默认用户名：admin，密码：123456\n");
            AdminNode *defAdmin = (AdminNode *)malloc(sizeof(AdminNode));
            if (defAdmin != NULL) {
                safeStrncpy(defAdmin->username, "admin", MAX_STR);
                safeStrncpy(defAdmin->password, "123456", MAX_STR);
                adminAppend(defAdmin);
                saveAdmins();
            }
        }
    }

    /*--- 登录验证（最多3次尝试） ---*/
    int loggedIn = 0;
    for (int attempt = 0; attempt < 3; attempt++) {
        if (login()) {
            loggedIn = 1;
            break;
        }
        if (attempt < 2) {
            printf("  还有 %d 次尝试机会。\n", 2 - attempt);
        }
    }

    /* 登录成功进入主菜单，失败则退出 */
    if (loggedIn) {
        mainMenu();
    } else {
        printf("\n  [系统] 登录失败次数过多，系统退出。\n\n");
    }

    /* 程序退出前释放所有动态分配的内存 */
    freeAll();

    return 0;
}
