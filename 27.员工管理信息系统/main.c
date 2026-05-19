/**
 * +==============================================================================+
 * |                                                                            |
 * |   ███████+███+   ███+██████+ ██+      ██████+ ██+   ██+███████+███████+   |
 * |   ██+====+████+ ████|██+==██+██|     ██+===██++██+ ██++██+====+██+====+   |
 * |   █████+  ██+████+██|██████++██|     ██|   ██| +████++ █████+  █████+     |
 * |   ██+==+  ██|+██++██|██+===+ ██|     ██|   ██|  +██++  ██+==+  ██+==+     |
 * |   ███████+██| +=+ ██|██|     ███████++██████++   ██|   ███████+███████+   |
 * |   +======++=+     +=++=+     +======+ +=====+    +=+   +======++======+   |
 * |                                                                            |
 * +==============================================================================+
 * |  项目名称：员工管理信息系统 (Employee Management Information System)        |
 * |  功能描述：基于 C 语言的综合性企业员工信息管理平台，提供工种管理、          |
 * |            部门管理、员工档案管理和月收入管理四大核心功能模块，              |
 * |            每个模块均支持完整的增删改查（CRUD）操作，并提供多维度           |
 * |            的统计分析能力。                                                  |
 * |                                                                            |
 * |  技术栈：                                                                   |
 * |    * 语言标准：C99 (ISO/IEC 9899:1999)                                     |
 * |    * 数据结构：单链表（Singly Linked List）                                 |
 * |    * 持久化：  文本文件（fscanf / fprintf）                                 |
 * |    * 交互方式：终端菜单（Menu-Driven Interface）                            |
 * |                                                                            |
 * |  编译方式：                                                                 |
 * |    gcc -std=c99 -Wall -Wextra -Wpedantic -o main main.c                    |
 * |                                                                            |
 * |  运行环境：                                                                 |
 * |    * 操作系统：Linux / macOS / Windows (MinGW)                             |
 * |    * 依赖：    无外部依赖，纯标准库实现                                    |
 * |                                                                            |
 * |  数据结构总览：                                                             |
 * |    +-------------+-------------+--------------------------+                |
 * |    | 实体        | 存储结构    | 关系                     |                |
 * |    +-------------+-------------+--------------------------+                |
 * |    | JobNode     | 单链表      | <- 被 EmpNode.job_id 引用 |                |
 * |    | DeptNode    | 单链表      | <- 被 EmpNode.dept_id 引用|                |
 * |    | EmpNode     | 单链表      | <- 被 IncomeNode.emp_id   |                |
 * |    | IncomeNode  | 单链表      |   引用                   |                |
 * |    +-------------+-------------+--------------------------+                |
 * |                                                                            |
 * |  Author  : Course Design Project                                           |
 * |  Version : 1.0.0                                                           |
 * |  Date    : 2025                                                            |
 * +==============================================================================+
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* ===============================================================================
 *  第一部分：常量与宏定义
 *
 *  设计原则：
 *  1. 消除魔法数字（Magic Number）——所有常量通过宏定义集中管理
 *  2. 文件路径统一——便于修改存储位置，也便于测试时替换路径
 *  3. 使用 .dat 后缀标识数据文件，与源码、可执行文件区分
 *
 *  为什么不用 const 变量？
 *  C 语言中 #define 在预处理阶段展开，不占用运行时内存；
 *  而 const 变量在 C 中并非真正的编译期常量（不能用于数组长度等场景）。
 *  对于简单常量，宏定义是 C 语言的惯用法。
 * =============================================================================== */

#define MAX_STR      64           /* 所有字符串缓冲区的最大长度（含 '\0' 终止符） */
#define FILE_JOBS    "jobs.dat"   /* 工种数据持久化文件路径 */
#define FILE_EMPS    "emps.dat"   /* 员工数据持久化文件路径 */
#define FILE_DEPTS   "depts.dat"  /* 部门数据持久化文件路径 */
#define FILE_INCOMES "incomes.dat"/* 月收入数据持久化文件路径 */


/* ===============================================================================
 *  第二部分：数据结构定义
 *
 *  系统管理四类实体，每类实体对应一个单链表节点结构体：
 *
 *  +----------------------------------------------------------------------+
 *  |  实体关系图（ER Diagram 简化版）                                     |
 *  |                                                                      |
 *  |  JobNode <---- job_id ----+                                         |
 *  |  (工种)                    |    +---- emp_id ----+                   |
 *  |                            v    |                v                   |
 *  |                        EmpNode <+          IncomeNode               |
 *  |                        (员工)                (月收入)                |
 *  |                            ^                                        |
 *  |  DeptNode <--- dept_id ---+                                        |
 *  |  (部门)                                                             |
 *  +----------------------------------------------------------------------+
 *
 *  为什么选择单链表而非数组？
 *  1. 插入/删除操作无需移动元素，O(1) 修改指针即可
 *  2. 动态内存分配，无需预设最大容量
 *  3. 链表是 C 语言数据结构课程的核心教学内容，贴合课程设计目标
 *
 *  为什么字符串用固定长度数组而非 char*？
 *  1. 简化内存管理——节点创建时一次性分配，无需额外 malloc/free
 *  2. 文件序列化更简单——定长字段便于 fscanf/fprintf 处理
 *  3. 避免野指针风险——char* 需要精心管理生命周期
 *  4. 适合课程设计规模——MAX_STR=64 对于姓名、电话等字段足够
 * =============================================================================== */

/**
 * +----------------------------------------------------+
 * |  工种信息节点 (Job Node)                           |
 * |                                                    |
 * |  用途：记录企业工种的基本信息                       |
 * |  主键：id（自动递增）                              |
 * |  被引用：EmpNode.job_id 外键关联此表               |
 * |  业务含义：工种决定基本工资标准，一个工种可对应     |
 * |           多名员工（N:1 关系）                     |
 * +----------------------------------------------------+
 */
typedef struct JobNode {
    int    id;                   /* 工种编号，系统自动生成的唯一标识（主键） */
    char   name[MAX_STR];        /* 工种名称，如"软件工程师"、"产品经理" */
    double base_salary;          /* 该工种对应的基本工资标准（单位：元/月） */
    struct JobNode *next;        /* 链表后继指针，指向下一个工种节点 */
} JobNode;

/**
 * +----------------------------------------------------+
 * |  部门信息节点 (Department Node)                    |
 * |                                                    |
 * |  用途：记录企业组织架构中的部门信息                 |
 * |  主键：id（自动递增）                              |
 * |  被引用：EmpNode.dept_id 外键关联此表              |
 * |  业务含义：部门是员工归属的组织单元，包含经理       |
 * |           姓名和联系电话等管理信息                 |
 * +----------------------------------------------------+
 */
typedef struct DeptNode {
    int    id;                   /* 部门编号，系统自动生成的唯一标识（主键） */
    char   name[MAX_STR];        /* 部门名称，如"研发部"、"市场部" */
    char   manager[MAX_STR];     /* 部门经理姓名 */
    char   phone[MAX_STR];       /* 部门联系电话（对外联系用） */
    struct DeptNode *next;       /* 链表后继指针，指向下一个部门节点 */
} DeptNode;

/**
 * +----------------------------------------------------+
 * |  员工信息节点 (Employee Node)                      |
 * |                                                    |
 * |  用途：记录员工的完整档案信息                       |
 * |  主键：id（自动递增）                              |
 * |  外键：job_id -> JobNode.id（关联工种）             |
 * |        dept_id -> DeptNode.id（关联部门）           |
 * |  被引用：IncomeNode.emp_id 外键关联此表            |
 * |  业务含义：员工是系统的核心实体，所有其他数据       |
 * |           最终都围绕员工展开                       |
 * +----------------------------------------------------+
 */
typedef struct EmpNode {
    int    id;                   /* 员工编号，系统自动生成的唯一标识（主键） */
    char   name[MAX_STR];        /* 员工姓名 */
    char   gender[8];            /* 性别，取值为 "男" 或 "女" */
    int    age;                  /* 年龄（单位：周岁） */
    int    job_id;               /* 工种编号（外键），引用 JobNode.id */
    int    dept_id;              /* 部门编号（外键），引用 DeptNode.id */
    char   phone[MAX_STR];       /* 员工联系电话 */
    struct EmpNode *next;        /* 链表后继指针，指向下一个员工节点 */
} EmpNode;

/**
 * +----------------------------------------------------+
 * |  月收入记录节点 (Income Node)                      |
 * |                                                    |
 * |  用途：记录员工每月的薪资明细                       |
 * |  主键：id（自动递增）                              |
 * |  外键：emp_id -> EmpNode.id（关联员工）             |
 * |  业务规则：实发工资 = 基本工资 + 奖金 - 扣款       |
 * |  设计决策：net_income 冗余存储实发工资，虽然可以     |
 * |           实时计算，但存储后便于查询和统计          |
 * +----------------------------------------------------+
 */
typedef struct IncomeNode {
    int    id;                   /* 记录编号，系统自动生成的唯一标识（主键） */
    int    emp_id;               /* 员工编号（外键），引用 EmpNode.id */
    int    year;                 /* 薪资所属年份，如 2025 */
    int    month;                /* 薪资所属月份，取值 1~12 */
    double base_salary;          /* 基本工资（通常由工种决定） */
    double bonus;                /* 奖金（绩效奖金、年终奖分摊等） */
    double deduction;            /* 扣款（社保、公积金、个税等） */
    double net_income;           /* 实发工资 = base_salary + bonus - deduction */
    struct IncomeNode *next;     /* 链表后继指针，指向下一收入记录 */
} IncomeNode;


/* ===============================================================================
 *  第三部分：全局链表头指针
 *
 *  四条全局链表分别管理四类实体数据。使用 static 修饰的原因：
 *  1. 限制作用域在本翻译单元（.c 文件）内，外部代码无法直接访问
 *  2. 体现"信息隐藏"的封装思想——模块外部只能通过提供的函数操作数据
 *  3. 避免命名冲突——static 全局变量不会与其他翻译单元的同名变量冲突
 *
 *  初始化为 NULL 表示空链表。程序启动时通过 load_*() 从文件加载数据，
 *  若文件不存在（首次运行）则由 init_test_data() 填充测试数据。
 * =============================================================================== */

static JobNode     *g_jobs     = NULL;  /* 工种链表头指针——指向第一个工种节点 */
static DeptNode    *g_depts    = NULL;  /* 部门链表头指针——指向第一个部门节点 */
static EmpNode     *g_emps     = NULL;  /* 员工链表头指针——指向第一个员工节点 */
static IncomeNode  *g_incomes  = NULL;  /* 月收入链表头指针——指向第一条收入记录 */


/* ===============================================================================
 *  第四部分：工具函数
 *
 *  这些是与业务逻辑无关的通用辅助函数，职责划分：
 *
 *  +------------------+-------------------------------------------+
 *  | 函数              | 职责                                     |
 *  +------------------+-------------------------------------------+
 *  | print_line()     | 终端输出格式化——打印分隔线               |
 *  | print_title()    | 终端输出格式化——居中对齐标题             |
 *  | read_int()       | 安全输入——读取整数（含输入验证）         |
 *  | read_double()    | 安全输入——读取浮点数（含输入验证）       |
 *  | read_string()    | 安全输入——读取字符串（支持空格）         |
 *  | pause_screen()   | 屏幕控制——暂停等待用户按回车             |
 *  +------------------+-------------------------------------------+
 *
 *  安全输入设计要点：
 *  - read_int / read_double 内部循环读取直到获得合法输入
 *  - 非法输入时提示重新输入并清空缓冲区，防止死循环
 *  - 所有读取函数在成功后消费掉行末的换行符
 *    （这是为了让后续的 fgets 能正常工作，否则 fgets 会读到残留的 '\n'）
 * =============================================================================== */

/**
 * @brief 打印指定字符重复组成的分隔线
 *
 * 用于在终端输出中创建视觉分隔，增强界面可读性。
 * 典型调用：print_line('-', 50) 打印 50 个连字符。
 *
 * @param ch   分隔线使用的字符（如 '-'、'='、'*'）
 * @param len  分隔线长度（字符个数）
 */
static void print_line(char ch, int len)
{
    int i;
    for (i = 0; i < len; i++) putchar(ch);
    putchar('\n');
}

/**
 * @brief 打印居中对齐的标题行
 *
 * 在等号分隔线中间嵌入标题文字，格式如 "== 标题文字 =="。
 * 通过计算两侧填充字符数量实现视觉居中效果。
 *
 * @param title  标题文字字符串
 * @param width  总输出宽度（含标题和两侧填充字符）
 *
 * @note 居中算法：pad = (width - strlen(title)) / 2
 *       当宽度为奇数且标题为偶数长度时，右侧会多一个字符，这是可接受的。
 */
static void print_title(const char *title, int width)
{
    int len = (int)strlen(title);
    int pad = (width - len) / 2;   /* 计算单侧填充字符数 */
    int i;
    for (i = 0; i < pad; i++) putchar('=');
    printf(" %s ", title);
    for (i = 0; i < pad; i++) putchar('=');
    putchar('\n');
}

/**
 * @brief 安全读取一个整数值
 *
 * 使用 scanf 循环读取直到用户输入合法整数。输入非法时提示重新输入
 * 并清空缓冲区，防止死循环。
 *
 * @param prompt  提示信息字符串（如 "  请输入编号: "）
 * @return        用户输入的合法整数值
 *
 * @note 重要：函数内部会消费掉行末的换行符，确保后续 fgets 正常工作。
 *       如果不清除，fgets 会立即读到 '\n' 导致返回空字符串。
 */
static int read_int(const char *prompt)
{
    int val;
    printf("%s", prompt);
    while (scanf("%d", &val) != 1) {
        printf("  输入无效，请重新输入: ");
        while (getchar() != '\n');  /* 清空输入缓冲区中残留的非法字符 */
    }
    while (getchar() != '\n');      /* 消费行末换行符，为后续 fgets 清道 */
    return val;
}

/**
 * @brief 安全读取一个浮点数值
 *
 * 与 read_int 设计思路一致，循环读取直到获得合法的 double 输入。
 *
 * @param prompt  提示信息字符串
 * @return        用户输入的合法浮点数值
 */
static double read_double(const char *prompt)
{
    double val;
    printf("%s", prompt);
    while (scanf("%lf", &val) != 1) {
        printf("  输入无效，请重新输入: ");
        while (getchar() != '\n');
    }
    while (getchar() != '\n');
    return val;
}

/**
 * @brief 安全读取一行字符串
 *
 * 使用 fgets 读取整行输入（包括空格），并自动去除末尾换行符。
 * 相比 scanf("%s", ...)，能正确处理含空格的输入（如"张 三"）。
 *
 * @param prompt  提示信息字符串
 * @param buf     目标缓冲区（调用者负责确保空间足够）
 * @param size    缓冲区大小（含 '\0' 空间）
 *
 * @note fgets 最多读取 size-1 个字符，保证不会溢出缓冲区。
 *       若输入超过 size-1 个字符，多余部分残留在缓冲区中，
 *       后续读取可能受影响——但在课程设计场景下可接受。
 */
static void read_string(const char *prompt, char *buf, int size)
{
    printf("%s", prompt);
    if (fgets(buf, size, stdin) != NULL) {
        int len = (int)strlen(buf);
        if (len > 0 && buf[len - 1] == '\n')
            buf[len - 1] = '\0';   /* 去除 fgets 读入的换行符 */
    }
}

/**
 * @brief 暂停程序执行，等待用户按回车键继续
 *
 * 在每个操作完成后调用，让用户有时间查看输出结果。
 * 使用 getchar() 消费一个字符，配合之前的输入清空机制使用。
 */
static void pause_screen(void)
{
    printf("\n  按回车键继续...");
    getchar();
}


/* ===============================================================================
 *  第五部分：链表基础操作
 *
 *  为四类实体分别提供统一的链表操作接口，每类实体的操作模式完全对称：
 *
 *  +---------------------+------------------------------------------------+
 *  | 操作                | 说明                                           |
 *  +---------------------+------------------------------------------------+
 *  | create_*()          | 分配内存 + 初始化字段 + next 置 NULL           |
 *  | add_*_tail()        | 尾插法——保持数据按插入顺序排列                 |
 *  | find_*_by_id()      | 按主键遍历查找——O(n) 线性搜索                 |
 *  | next_*_id()         | 遍历找最大 ID 后 +1——自增主键生成策略         |
 *  +---------------------+------------------------------------------------+
 *
 *  设计决策——尾插法 vs 头插法：
 *  +----------+--------------+------------------------------------------+
 *  | 方法      | 时间复杂度   | 效果                                    |
 *  +----------+--------------+------------------------------------------+
 *  | 头插法    | O(1)         | 数据顺序与插入顺序相反                   |
 *  | 尾插法    | O(n)         | 数据顺序与插入顺序一致（更符合直觉）     |
 *  +----------+--------------+------------------------------------------+
 *  选择尾插法：遍历输出时与用户录入顺序一致，体验更好。
 *  若数据量大，可维护尾指针将尾插法优化到 O(1)，但课程设计规模无需。
 *
 *  关于 ID 自动生成策略：
 *  next_*_id() 遍历整个链表找到最大 ID 后 +1。
 *  这是简化实现——生产环境应使用独立的 ID 计数器或数据库序列。
 *  优点：即使删除中间记录也不会出错；缺点：O(n) 遍历开销。
 * =============================================================================== */

/* -----------------------------------------------------------------------------
 *  5.1 工种链表操作
 * ----------------------------------------------------------------------------- */

/**
 * @brief 创建新的工种节点
 *
 * 分配一块 JobNode 大小的堆内存，初始化所有字段。
 * 字符串使用 strncpy 安全拷贝，防止缓冲区溢出，并手动保证 '\0' 终止。
 *
 * @param id       工种编号（由 next_job_id() 自动生成）
 * @param name     工种名称（不能超过 MAX_STR-1 个字符）
 * @param salary   该工种的基本工资标准（单位：元/月）
 * @return         新分配的节点指针；内存分配失败时返回 NULL 并打印错误
 *
 * @note 调用者必须检查返回值是否为 NULL，否则可能导致空指针解引用
 */
static JobNode *create_job(int id, const char *name, double salary)
{
    JobNode *node = (JobNode *)malloc(sizeof(JobNode));
    if (!node) { printf("  内存分配失败!\n"); return NULL; }
    node->id = id;
    strncpy(node->name, name, MAX_STR - 1);   /* 安全拷贝，最多 MAX_STR-1 字节 */
    node->name[MAX_STR - 1] = '\0';            /* 强制保证 '\0' 终止 */
    node->base_salary = salary;
    node->next = NULL;                          /* 新节点是尾节点，后继为空 */
    return node;
}

/**
 * @brief 尾插法添加工种节点到链表
 *
 * 遍历链表找到尾部，将新节点连接到末尾。
 * 若链表为空则直接设为头节点。
 *
 * @param head  链表头指针的地址（二级指针，便于在链表为空时修改头指针）
 * @param node  待添加的节点（由 create_job 创建）
 *
 * @par 时间复杂度 O(n)，n 为链表当前长度
 */
static void add_job_tail(JobNode **head, JobNode *node)
{
    if (*head == NULL) { *head = node; return; }  /* 链表为空，直接设为头节点 */
    JobNode *p = *head;
    while (p->next) p = p->next;   /* 遍历到尾节点 */
    p->next = node;                 /* 将新节点挂到尾部 */
}

/**
 * @brief 按工种编号查找节点
 *
 * 从头到尾遍历工种链表，返回第一个 id 匹配的节点。
 *
 * @param id  要查找的工种编号
 * @return    匹配的节点指针；未找到返回 NULL
 *
 * @par 时间复杂度 O(n)
 */
static JobNode *find_job_by_id(int id)
{
    JobNode *p = g_jobs;
    while (p) {
        if (p->id == id) return p;  /* 找到目标，立即返回 */
        p = p->next;
    }
    return NULL;  /* 遍历完毕仍未找到 */
}

/**
 * @brief 生成下一个可用的工种编号
 *
 * 遍历链表找到当前最大 ID 并返回 max+1。
 * 链表为空时返回 1（第一个可用编号）。
 *
 * @return 下一个可用的工种编号
 *
 * @par 时间复杂度 O(n)
 * @note 简化实现，不处理 ID 溢出（int 范围足够）和删除后的空隙重用
 */
static int next_job_id(void)
{
    int max_id = 0;
    JobNode *p = g_jobs;
    while (p) {
        if (p->id > max_id) max_id = p->id;
        p = p->next;
    }
    return max_id + 1;
}

/* -----------------------------------------------------------------------------
 *  5.2 部门链表操作
 *
 *  与工种链表操作完全对称——体现了"同类模块、统一模式"的设计思想。
 *  新增字段：manager（经理姓名）、phone（联系电话）。
 * ----------------------------------------------------------------------------- */

/**
 * @brief 创建新的部门节点
 *
 * @param id     部门编号
 * @param name   部门名称
 * @param mgr    部门经理姓名
 * @param phone  部门联系电话
 * @return       新节点指针；内存分配失败时返回 NULL
 */
static DeptNode *create_dept(int id, const char *name,
                             const char *mgr, const char *phone)
{
    DeptNode *node = (DeptNode *)malloc(sizeof(DeptNode));
    if (!node) { printf("  内存分配失败!\n"); return NULL; }
    node->id = id;
    strncpy(node->name, name, MAX_STR - 1);
    node->name[MAX_STR - 1] = '\0';
    strncpy(node->manager, mgr, MAX_STR - 1);
    node->manager[MAX_STR - 1] = '\0';
    strncpy(node->phone, phone, MAX_STR - 1);
    node->phone[MAX_STR - 1] = '\0';
    node->next = NULL;
    return node;
}

/**
 * @brief 尾插法添加部门节点到链表
 *
 * @param head  链表头指针的地址
 * @param node  待添加的节点
 */
static void add_dept_tail(DeptNode **head, DeptNode *node)
{
    if (*head == NULL) { *head = node; return; }
    DeptNode *p = *head;
    while (p->next) p = p->next;
    p->next = node;
}

/**
 * @brief 按部门编号查找节点
 *
 * @param id  要查找的部门编号
 * @return    匹配的节点指针；未找到返回 NULL
 */
static DeptNode *find_dept_by_id(int id)
{
    DeptNode *p = g_depts;
    while (p) {
        if (p->id == id) return p;
        p = p->next;
    }
    return NULL;
}

/**
 * @brief 生成下一个可用的部门编号
 *
 * @return 下一个可用的部门编号
 */
static int next_dept_id(void)
{
    int max_id = 0;
    DeptNode *p = g_depts;
    while (p) {
        if (p->id > max_id) max_id = p->id;
        p = p->next;
    }
    return max_id + 1;
}

/* -----------------------------------------------------------------------------
 *  5.3 员工链表操作
 *
 *  员工是系统的核心实体，结构体字段最多（7 个数据字段）。
 *  注意 gender 字段长度为 8（而非 MAX_STR），因为性别值很短，
 *  过大的缓冲区是浪费。这种"按需分配"的思想在实际工程中很常见。
 * ----------------------------------------------------------------------------- */

/**
 * @brief 创建新的员工节点
 *
 * @param id       员工编号
 * @param name     员工姓名
 * @param gender   性别（"男" 或 "女"）
 * @param age      年龄（周岁）
 * @param job_id   工种编号（外键，引用 JobNode.id）
 * @param dept_id  部门编号（外键，引用 DeptNode.id）
 * @param phone    联系电话
 * @return         新节点指针；内存分配失败时返回 NULL
 */
static EmpNode *create_emp(int id, const char *name, const char *gender,
                           int age, int job_id, int dept_id, const char *phone)
{
    EmpNode *node = (EmpNode *)malloc(sizeof(EmpNode));
    if (!node) { printf("  内存分配失败!\n"); return NULL; }
    node->id = id;
    strncpy(node->name, name, MAX_STR - 1);
    node->name[MAX_STR - 1] = '\0';
    strncpy(node->gender, gender, 7);   /* gender[8]，最多拷贝 7 字节 + '\0' */
    node->gender[7] = '\0';
    node->age = age;
    node->job_id = job_id;
    node->dept_id = dept_id;
    strncpy(node->phone, phone, MAX_STR - 1);
    node->phone[MAX_STR - 1] = '\0';
    node->next = NULL;
    return node;
}

/**
 * @brief 尾插法添加员工节点到链表
 *
 * @param head  链表头指针的地址
 * @param node  待添加的节点
 */
static void add_emp_tail(EmpNode **head, EmpNode *node)
{
    if (*head == NULL) { *head = node; return; }
    EmpNode *p = *head;
    while (p->next) p = p->next;
    p->next = node;
}

/**
 * @brief 按员工编号查找节点
 *
 * @param id  要查找的员工编号
 * @return    匹配的节点指针；未找到返回 NULL
 */
static EmpNode *find_emp_by_id(int id)
{
    EmpNode *p = g_emps;
    while (p) {
        if (p->id == id) return p;
        p = p->next;
    }
    return NULL;
}

/**
 * @brief 生成下一个可用的员工编号
 *
 * @return 下一个可用的员工编号
 */
static int next_emp_id(void)
{
    int max_id = 0;
    EmpNode *p = g_emps;
    while (p) {
        if (p->id > max_id) max_id = p->id;
        p = p->next;
    }
    return max_id + 1;
}

/* -----------------------------------------------------------------------------
 *  5.4 月收入链表操作
 *
 *  月收入记录是唯一包含"计算字段"的实体——net_income 由其他三个金额字段
 *  自动计算得出。create_income 接收计算后的结果，不在此处重复计算，
 *  保持职责单一。计算逻辑在业务层（income_add / income_modify）中实现。
 * ----------------------------------------------------------------------------- */

/**
 * @brief 创建新的月收入记录节点
 *
 * @param id     记录编号
 * @param emp_id 员工编号（外键）
 * @param year   年份
 * @param month  月份（1~12）
 * @param base   基本工资
 * @param bonus  奖金
 * @param deduc  扣款（社保、个税等）
 * @param net    实发工资（由调用方计算后传入：base + bonus - deduc）
 * @return       新节点指针；内存分配失败时返回 NULL
 */
static IncomeNode *create_income(int id, int emp_id, int year, int month,
                                 double base, double bonus,
                                 double deduc, double net)
{
    IncomeNode *node = (IncomeNode *)malloc(sizeof(IncomeNode));
    if (!node) { printf("  内存分配失败!\n"); return NULL; }
    node->id = id;
    node->emp_id = emp_id;
    node->year = year;
    node->month = month;
    node->base_salary = base;
    node->bonus = bonus;
    node->deduction = deduc;
    node->net_income = net;
    node->next = NULL;
    return node;
}

/**
 * @brief 尾插法添加收入记录节点到链表
 *
 * @param head  链表头指针的地址
 * @param node  待添加的节点
 */
static void add_income_tail(IncomeNode **head, IncomeNode *node)
{
    if (*head == NULL) { *head = node; return; }
    IncomeNode *p = *head;
    while (p->next) p = p->next;
    p->next = node;
}

/**
 * @brief 生成下一个可用的收入记录编号
 *
 * @return 下一个可用的记录编号
 */
static int next_income_id(void)
{
    int max_id = 0;
    IncomeNode *p = g_incomes;
    while (p) {
        if (p->id > max_id) max_id = p->id;
        p = p->next;
    }
    return max_id + 1;
}


/* ===============================================================================
 *  第六部分：链表内存释放
 *
 *  在程序退出前调用，释放所有动态分配的链表节点内存。
 *
 *  为什么需要显式释放？操作系统不是会在进程退出时回收所有内存吗？
 *  +------------------------------------------------------------------------+
 *  | 1. 便于使用 Valgrind 等工具检测真正的内存泄漏                          |
 *  |    （如果不释放，所有节点都会被报告为"泄漏"，掩盖真正的问题）          |
 *  | 2. 体现对资源管理的严谨态度——好习惯从小项目养成                       |
 *  | 3. 若将来改为库函数长期运行，必须手动释放                             |
 *  +------------------------------------------------------------------------+
 *
 *  释放算法（统一模式）：
 *  1. 用临时指针 t 保存当前节点
 *  2. 前进到下一节点 p = p->next
 *  3. 释放 t 指向的节点 free(t)
 *  4. 循环直到链表末尾
 *  5. 将全局头指针置 NULL，防止悬空引用（dangling pointer）
 *
 *  注意：必须先保存 next 再 free，否则 free 后访问 p->next 是未定义行为！
 * =============================================================================== */

/** @brief 释放工种链表全部节点内存 */
static void free_all_jobs(void)
{
    JobNode *p = g_jobs;
    while (p) { JobNode *t = p; p = p->next; free(t); }
    g_jobs = NULL;  /* 头指针置 NULL，避免悬空引用 */
}

/** @brief 释放部门链表全部节点内存 */
static void free_all_depts(void)
{
    DeptNode *p = g_depts;
    while (p) { DeptNode *t = p; p = p->next; free(t); }
    g_depts = NULL;
}

/** @brief 释放员工链表全部节点内存 */
static void free_all_emps(void)
{
    EmpNode *p = g_emps;
    while (p) { EmpNode *t = p; p = p->next; free(t); }
    g_emps = NULL;
}

/** @brief 释放月收入链表全部节点内存 */
static void free_all_incomes(void)
{
    IncomeNode *p = g_incomes;
    while (p) { IncomeNode *t = p; p = p->next; free(t); }
    g_incomes = NULL;
}


/* ===============================================================================
 *  第七部分：文件持久化（序列化 / 反序列化）
 *
 *  持久化方案概述：
 *  +------------------------------------------------------------------------+
 *  |  格式：纯文本（每行一条记录，字段用空格分隔）                          |
 *  |  写入策略：全量覆盖写入——每次 save_*() 重写整个文件                   |
 *  |  读取策略：全量读取——程序启动时一次性加载到内存链表                   |
 *  |  触发时机：每次增删改操作后立即保存（实时持久化）                      |
 *  +------------------------------------------------------------------------+
 *
 *  为什么选择文本格式而非二进制？
 *  1. 可读性强——用 cat/less 命令即可查看数据文件内容，便于调试
 *  2. 跨平台兼容——不同编译器/系统的 struct 内存布局可能不同
 *  3. 课程设计规模下性能差异可忽略
 *
 *  文本格式的局限性（已知妥协）：
 *  - 字段值不能包含空格（fscanf 以空白字符为分隔符）
 *  - 全量写入效率较低（N 条记录也要重写整个文件）
 *  - 无并发控制（单用户系统，无文件锁）
 *
 *  load_* 函数在文件不存在时静默返回（errno 不打印），
 *  这是"首次运行"场景的正常行为，由 init_test_data() 负责初始化。
 * =============================================================================== */

/**
 * @brief 将工种链表数据保存到文件
 *
 * 遍历链表，以 "%d %s %.2f\n" 格式逐条写入。
 * 使用覆盖模式 ("w")，确保文件内容与内存数据完全一致。
 */
static void save_jobs(void)
{
    FILE *fp = fopen(FILE_JOBS, "w");
    JobNode *p = g_jobs;
    if (!fp) return;
    while (p) {
        fprintf(fp, "%d %s %.2f\n", p->id, p->name, p->base_salary);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief 从文件加载工种数据到链表
 *
 * 使用 fscanf 逐条读取，匹配 "%d %s %lf" 格式。
 * 文件不存在时静默返回（首次运行场景）。
 */
static void load_jobs(void)
{
    FILE *fp = fopen(FILE_JOBS, "r");
    int id; char name[MAX_STR]; double sal;
    if (!fp) return;
    while (fscanf(fp, "%d %s %lf", &id, name, &sal) == 3)
        add_job_tail(&g_jobs, create_job(id, name, sal));
    fclose(fp);
}

/**
 * @brief 将部门链表数据保存到文件
 */
static void save_depts(void)
{
    FILE *fp = fopen(FILE_DEPTS, "w");
    DeptNode *p = g_depts;
    if (!fp) return;
    while (p) {
        fprintf(fp, "%d %s %s %s\n", p->id, p->name, p->manager, p->phone);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief 从文件加载部门数据到链表
 */
static void load_depts(void)
{
    FILE *fp = fopen(FILE_DEPTS, "r");
    int id; char name[MAX_STR], mgr[MAX_STR], phone[MAX_STR];
    if (!fp) return;
    while (fscanf(fp, "%d %s %s %s", &id, name, mgr, phone) == 4)
        add_dept_tail(&g_depts, create_dept(id, name, mgr, phone));
    fclose(fp);
}

/**
 * @brief 将员工链表数据保存到文件
 */
static void save_emps(void)
{
    FILE *fp = fopen(FILE_EMPS, "w");
    EmpNode *p = g_emps;
    if (!fp) return;
    while (p) {
        fprintf(fp, "%d %s %s %d %d %d %s\n",
                p->id, p->name, p->gender, p->age,
                p->job_id, p->dept_id, p->phone);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief 从文件加载员工数据到链表
 */
static void load_emps(void)
{
    FILE *fp = fopen(FILE_EMPS, "r");
    int id, age, jid, did;
    char name[MAX_STR], gen[8], phone[MAX_STR];
    if (!fp) return;
    while (fscanf(fp, "%d %s %s %d %d %d %s",
                  &id, name, gen, &age, &jid, &did, phone) == 7)
        add_emp_tail(&g_emps, create_emp(id, name, gen, age, jid, did, phone));
    fclose(fp);
}

/**
 * @brief 将月收入链表数据保存到文件
 */
static void save_incomes(void)
{
    FILE *fp = fopen(FILE_INCOMES, "w");
    IncomeNode *p = g_incomes;
    if (!fp) return;
    while (p) {
        fprintf(fp, "%d %d %d %d %.2f %.2f %.2f %.2f\n",
                p->id, p->emp_id, p->year, p->month,
                p->base_salary, p->bonus, p->deduction, p->net_income);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief 从文件加载月收入数据到链表
 */
static void load_incomes(void)
{
    FILE *fp = fopen(FILE_INCOMES, "r");
    int id, eid, yr, mo;
    double base, bonus, deduc, net;
    if (!fp) return;
    while (fscanf(fp, "%d %d %d %d %lf %lf %lf %lf",
                  &id, &eid, &yr, &mo, &base, &bonus, &deduc, &net) == 8)
        add_income_tail(&g_incomes,
                        create_income(id, eid, yr, mo, base, bonus, deduc, net));
    fclose(fp);
}

/**
 * @brief 保存全部四类数据到对应文件
 *
 * 在以下场景调用：
 * 1. 各模块的增删改操作后（实时持久化，确保数据不丢失）
 * 2. 程序正常退出前（最终安全保存）
 */
static void save_all(void)
{
    save_jobs(); save_depts(); save_emps(); save_incomes();
}

/**
 * @brief 从文件加载全部四类数据到内存链表
 *
 * 仅在程序启动时调用一次，从四个数据文件重建内存数据结构。
 */
static void load_all(void)
{
    load_jobs(); load_depts(); load_emps(); load_incomes();
}


/* ===============================================================================
 *  第八部分：测试数据初始化
 *
 *  设计说明：
 *  首次运行时（数据文件不存在），自动写入一组测试数据，让用户无需手动
 *  录入大量数据即可立即体验系统全部功能。
 *
 *  检测逻辑：尝试以读模式打开工种数据文件
 *  +----------+------------------------------------------+
 *  | 结果      | 行为                                    |
 *  +----------+------------------------------------------+
 *  | 打开成功  | 说明已有数据 -> 跳过初始化               |
 *  | 打开失败  | 说明首次运行 -> 写入测试数据并保存       |
 *  +----------+------------------------------------------+
 *
 *  测试数据设计原则：
 *  - 3 个工种——覆盖不同薪资水平（7000/8000/9000）
 *  - 5 个部门——覆盖企业常见组织架构（研发/市场/财务/人事/运维）
 *  - 10 名员工——分布在不同部门和工种，形成丰富的关联关系
 *  - 8 条收入记录——覆盖多员工多月份场景，便于统计功能演示
 * =============================================================================== */

static void init_test_data(void)
{
    /*--- 若数据文件已存在，说明非首次运行，跳过初始化以保护用户数据 ---*/
    FILE *fp = fopen(FILE_JOBS, "r");
    if (fp) { fclose(fp); return; }

    /*--- 工种数据（3 个，覆盖不同薪资水平） ---*/
    add_job_tail(&g_jobs, create_job(1, "软件工程师", 8000.0));
    add_job_tail(&g_jobs, create_job(2, "产品经理", 9000.0));
    add_job_tail(&g_jobs, create_job(3, "测试工程师", 7000.0));

    /*--- 部门数据（5 个，覆盖企业常见组织架构） ---*/
    add_dept_tail(&g_depts, create_dept(1, "研发部", "张伟", "13800001111"));
    add_dept_tail(&g_depts, create_dept(2, "市场部", "李娜", "13800002222"));
    add_dept_tail(&g_depts, create_dept(3, "财务部", "王芳", "13800003333"));
    add_dept_tail(&g_depts, create_dept(4, "人事部", "赵强", "13800004444"));
    add_dept_tail(&g_depts, create_dept(5, "运维部", "刘洋", "13800005555"));

    /*--- 员工数据（10 人，分布于不同部门和工种，形成丰富的关联关系） ---*/
    add_emp_tail(&g_emps, create_emp(1,  "陈明", "男", 28, 1, 1, "13900001111"));
    add_emp_tail(&g_emps, create_emp(2,  "杨丽", "女", 25, 2, 2, "13900002222"));
    add_emp_tail(&g_emps, create_emp(3,  "黄磊", "男", 32, 1, 1, "13900003333"));
    add_emp_tail(&g_emps, create_emp(4,  "周婷", "女", 27, 3, 3, "13900004444"));
    add_emp_tail(&g_emps, create_emp(5,  "吴刚", "男", 35, 1, 5, "13900005555"));
    add_emp_tail(&g_emps, create_emp(6,  "郑雪", "女", 24, 2, 2, "13900006666"));
    add_emp_tail(&g_emps, create_emp(7,  "孙浩", "男", 30, 3, 3, "13900007777"));
    add_emp_tail(&g_emps, create_emp(8,  "朱琳", "女", 29, 1, 4, "13900008888"));
    add_emp_tail(&g_emps, create_emp(9,  "何杰", "男", 26, 2, 5, "13900009999"));
    add_emp_tail(&g_emps, create_emp(10, "林敏", "女", 31, 3, 1, "13900010000"));

    /*--- 月收入记录（8 条，覆盖多员工多月份场景） ---*/
    add_income_tail(&g_incomes, create_income(1, 1,  2025, 1, 8000, 2000, 500, 9500));
    add_income_tail(&g_incomes, create_income(2, 2,  2025, 1, 9000, 1500, 300, 10200));
    add_income_tail(&g_incomes, create_income(3, 3,  2025, 1, 8000, 1000, 400, 8600));
    add_income_tail(&g_incomes, create_income(4, 4,  2025, 1, 7000, 800,  200, 7600));
    add_income_tail(&g_incomes, create_income(5, 5,  2025, 1, 8000, 3000, 600, 10400));
    add_income_tail(&g_incomes, create_income(6, 1,  2025, 2, 8000, 2500, 500, 10000));
    add_income_tail(&g_incomes, create_income(7, 6,  2025, 2, 9000, 1800, 350, 10450));
    add_income_tail(&g_incomes, create_income(8, 10, 2025, 2, 7000, 1200, 250, 7950));

    /*--- 持久化到文件，确保下次启动可加载 ---*/
    save_all();
    printf("  [系统] 已初始化测试数据（3工种、5部门、10员工、8条收入记录）\n");
}


/* ===============================================================================
 *  第九部分：登录系统
 *
 *  安全机制设计：
 *  +------------------------------------------------------------------------+
 *  |  认证方式：硬编码用户名/密码（admin / 123456）                         |
 *  |  重试限制：最多 3 次尝试，全部失败则程序退出                           |
 *  |  适用场景：课程设计演示——生产环境应改为哈希密码 + 盐值存储             |
 *  +------------------------------------------------------------------------+
 *
 *  返回值约定：1 = 登录成功，0 = 登录失败（调用方应据此决定是否继续）
 * =============================================================================== */

/**
 * @brief 用户登录验证
 *
 * 循环提示用户输入用户名和密码，与硬编码凭据比对。
 * 最多重试 3 次，全部失败则返回 0。
 *
 * @return 1 登录成功；0 登录失败
 */
static int login(void)
{
    char user[MAX_STR], pass[MAX_STR];
    int attempts;
    for (attempts = 0; attempts < 3; attempts++) {
        print_line('=', 50);
        print_title("员工管理信息系统 - 登录", 50);
        print_line('=', 50);
        read_string("  用户名: ", user, MAX_STR);
        read_string("  密  码: ", pass, MAX_STR);
        if (strcmp(user, "admin") == 0 && strcmp(pass, "123456") == 0) {
            printf("\n  [OK] 登录成功！欢迎使用员工管理信息系统。\n");
            return 1;
        }
        printf("\n  [X] 用户名或密码错误！还剩%d次机会。\n\n", 2 - attempts);
    }
    printf("  登录失败次数过多，程序退出。\n");
    return 0;
}


/* ===============================================================================
 *  第十部分：工种管理模块
 *
 *  功能概述：
 *  提供工种信息的完整 CRUD 操作，包括查看全部、增加、删除、修改和查询。
 *  查询支持按编号精确查找和按名称关键字模糊匹配两种模式。
 *
 *  数据完整性保障：
 *  - 每次增删改操作后立即调用 save_jobs() 持久化到文件
 *  - 删除操作采用"查找前驱 + 修改指针"的标准链表删除算法
 *  - 修改操作支持"回车保留原值"的友好交互模式
 *
 *  模块结构（所有 CRUD 模块统一遵循此模式）：
 *  +------------------+----------------------------------------------------+
 *  | 函数              | 职责                                               |
 *  +------------------+----------------------------------------------------+
 *  | display_all_*()  | 展示——以表格形式打印全部记录                      |
 *  | *_add()          | 增加——收集输入 -> 验证 -> 创建节点 -> 持久化        |
 *  | *_delete()       | 删除——查找前驱 -> 修改指针 -> 释放内存 -> 持久化    |
 *  | *_modify()       | 修改——查找节点 -> 逐字段更新 -> 持久化             |
 *  | *_query()        | 查询——按编号精确 / 按关键字模糊 / 显示全部        |
 *  | *_menu()         | 菜单——无限循环，分发到上述操作                    |
 *  +------------------+----------------------------------------------------+
 * =============================================================================== */

/**
 * @brief 显示全部工种信息
 *
 * 以表格形式打印所有工种记录，包含编号、名称和基本工资。
 * 链表为空时显示"(暂无数据)"提示。
 */
static void display_all_jobs(void)
{
    JobNode *p = g_jobs;
    print_line('-', 56);
    printf("  %-6s %-20s %-15s\n", "编号", "工种名称", "基本工资");
    print_line('-', 56);
    if (!p) { printf("  (暂无数据)\n"); return; }
    while (p) {
        printf("  %-6d %-20s %-15.2f\n", p->id, p->name, p->base_salary);
        p = p->next;
    }
    print_line('-', 56);
}

/**
 * @brief 增加工种
 *
 * 自动生成编号，提示用户输入名称和基本工资，创建节点并尾插到链表。
 * 操作完成后立即持久化到文件。
 */
static void job_add(void)
{
    int id = next_job_id();
    char name[MAX_STR];
    double sal;
    print_line('*', 50);
    printf("  【增加工种】\n");
    print_line('*', 50);
    read_string("  工种名称: ", name, MAX_STR);
    sal = read_double("  基本工资: ");
    add_job_tail(&g_jobs, create_job(id, name, sal));
    save_jobs();
    printf("\n  [OK] 工种 [%s] 添加成功！编号: %d\n", name, id);
}

/**
 * @brief 删除工种
 *
 * 链表删除算法详解（单链表删除的核心技巧）：
 *
 *  步骤 1：遍历链表，找到目标节点 p 及其前驱节点 prev
 *          prev -> p -> p.next
 *
 *  步骤 2：分两种情况处理指针
 *          情况 A（p 是头节点，prev == NULL）：
 *            直接将头指针指向 p->next
 *            g_jobs = p->next
 *
 *          情况 B（p 不是头节点，prev != NULL）：
 *            将 prev->next 指向 p->next，跳过 p
 *            prev -> p.next（p 被孤立）
 *
 *  步骤 3：释放 p 的内存 free(p)
 *
 *  步骤 4：持久化 save_jobs()
 */
static void job_delete(void)
{
    int id;
    JobNode *p, *prev = NULL;
    display_all_jobs();
    id = read_int("\n  请输入要删除的工种编号: ");
    p = g_jobs;
    while (p && p->id != id) { prev = p; p = p->next; }  /* 查找目标及其前驱 */
    if (!p) { printf("  [X] 未找到编号为 %d 的工种。\n", id); return; }
    if (prev) prev->next = p->next;   /* 非头节点：前驱跳过当前节点 */
    else g_jobs = p->next;             /* 头节点：直接更新头指针 */
    printf("  [OK] 工种 [%s] 已删除。\n", p->name);
    free(p);                            /* 释放被删除节点的内存 */
    save_jobs();                        /* 持久化变更 */
}

/**
 * @brief 修改工种信息
 *
 * 支持"回车保留原值"的交互模式：用户直接按回车则保留原字段值，
 * 输入新值则更新。工资为 0 时也保留原值（业务上工资不可能为 0）。
 */
static void job_modify(void)
{
    int id;
    JobNode *p;
    char buf[MAX_STR];
    double sal;
    display_all_jobs();
    id = read_int("\n  请输入要修改的工种编号: ");
    p = find_job_by_id(id);
    if (!p) { printf("  [X] 未找到编号为 %d 的工种。\n", id); return; }
    printf("  当前信息: %s, 基本工资: %.2f\n", p->name, p->base_salary);
    read_string("  新名称 (回车保留): ", buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(p->name, buf, MAX_STR - 1);
        p->name[MAX_STR - 1] = '\0';
    }
    sal = read_double("  新工资 (输入0保留): ");
    if (sal > 0) p->base_salary = sal;
    save_jobs();
    printf("  [OK] 工种信息已更新。\n");
}

/**
 * @brief 查询工种
 *
 * 提供三种查询模式：
 * 1. 按编号精确查找——直接调用 find_job_by_id()，O(n) 遍历
 * 2. 按名称关键字模糊匹配——使用 strstr() 子串搜索
 * 3. 显示全部记录——调用 display_all_jobs()
 *
 * @note 模糊匹配使用 strstr(str, keyword)，若 keyword 是 str 的子串则命中。
 *       这是简单实现，不支持正则表达式或多关键字组合查询。
 */
static void job_query(void)
{
    int choice, id;
    char keyword[MAX_STR];
    JobNode *p;
    print_line('*', 50);
    printf("  【查询工种】1-按编号  2-按名称  3-显示全部\n");
    print_line('*', 50);
    choice = read_int("  请选择: ");
    if (choice == 1) {
        id = read_int("  输入工种编号: ");
        p = find_job_by_id(id);
        if (p) printf("  编号:%d  名称:%s  工资:%.2f\n",
                       p->id, p->name, p->base_salary);
        else printf("  [X] 未找到。\n");
    } else if (choice == 2) {
        read_string("  输入关键字: ", keyword, MAX_STR);
        p = g_jobs;
        while (p) {
            if (strstr(p->name, keyword))
                printf("  编号:%d  名称:%s  工资:%.2f\n",
                       p->id, p->name, p->base_salary);
            p = p->next;
        }
    } else { display_all_jobs(); }
}

/**
 * @brief 工种管理子菜单
 *
 * 无限循环菜单，用户选择 0 返回上级菜单。
 * 每次操作后调用 pause_screen() 让用户查看结果。
 */
static void job_menu(void)
{
    int choice;
    while (1) {
        print_line('=', 50);
        print_title("工种管理", 50);
        print_line('=', 50);
        printf("  1. 查看所有工种\n");
        printf("  2. 增加工种\n");
        printf("  3. 删除工种\n");
        printf("  4. 修改工种\n");
        printf("  5. 查询工种\n");
        printf("  0. 返回主菜单\n");
        print_line('-', 50);
        choice = read_int("  请选择操作: ");
        switch (choice) {
            case 1: display_all_jobs(); break;
            case 2: job_add(); break;
            case 3: job_delete(); break;
            case 4: job_modify(); break;
            case 5: job_query(); break;
            case 0: return;
            default: printf("  无效选择！\n");
        }
        pause_screen();
    }
}


/* ===============================================================================
 *  第十一部分：部门管理模块
 *
 *  功能概述：
 *  提供部门信息的完整 CRUD 操作。部门数据包含名称、经理和联系电话。
 *  查询支持按编号查找和按名称/经理姓名的模糊匹配。
 *
 *  与工种模块的结构完全对称——这是有意为之的设计：
 *  "同类模块、统一模式"降低代码理解成本，也便于维护和扩展。
 * =============================================================================== */

/**
 * @brief 显示全部部门信息
 */
static void display_all_depts(void)
{
    DeptNode *p = g_depts;
    print_line('-', 64);
    printf("  %-6s %-12s %-12s %-15s\n", "编号", "部门名称", "经理", "联系电话");
    print_line('-', 64);
    if (!p) { printf("  (暂无数据)\n"); return; }
    while (p) {
        printf("  %-6d %-12s %-12s %-15s\n",
               p->id, p->name, p->manager, p->phone);
        p = p->next;
    }
    print_line('-', 64);
}

/**
 * @brief 增加部门
 */
static void dept_add(void)
{
    int id = next_dept_id();
    char name[MAX_STR], mgr[MAX_STR], phone[MAX_STR];
    print_line('*', 50);
    printf("  【增加部门】\n");
    print_line('*', 50);
    read_string("  部门名称: ", name, MAX_STR);
    read_string("  经理姓名: ", mgr, MAX_STR);
    read_string("  联系电话: ", phone, MAX_STR);
    add_dept_tail(&g_depts, create_dept(id, name, mgr, phone));
    save_depts();
    printf("\n  [OK] 部门 [%s] 添加成功！编号: %d\n", name, id);
}

/**
 * @brief 删除部门
 */
static void dept_delete(void)
{
    int id;
    DeptNode *p, *prev = NULL;
    display_all_depts();
    id = read_int("\n  请输入要删除的部门编号: ");
    p = g_depts;
    while (p && p->id != id) { prev = p; p = p->next; }
    if (!p) { printf("  [X] 未找到编号为 %d 的部门。\n", id); return; }
    if (prev) prev->next = p->next;
    else g_depts = p->next;
    printf("  [OK] 部门 [%s] 已删除。\n", p->name);
    free(p);
    save_depts();
}

/**
 * @brief 修改部门信息
 *
 * 支持分别修改部门名称、经理姓名和联系电话，
 * 每个字段均可通过回车保留原值。
 */
static void dept_modify(void)
{
    int id;
    DeptNode *p;
    char buf[MAX_STR];
    display_all_depts();
    id = read_int("\n  请输入要修改的部门编号: ");
    p = find_dept_by_id(id);
    if (!p) { printf("  [X] 未找到编号为 %d 的部门。\n", id); return; }
    printf("  当前: %s, 经理: %s, 电话: %s\n", p->name, p->manager, p->phone);
    read_string("  新名称 (回车保留): ", buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(p->name, buf, MAX_STR - 1);
        p->name[MAX_STR - 1] = '\0';
    }
    read_string("  新经理 (回车保留): ", buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(p->manager, buf, MAX_STR - 1);
        p->manager[MAX_STR - 1] = '\0';
    }
    read_string("  新电话 (回车保留): ", buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(p->phone, buf, MAX_STR - 1);
        p->phone[MAX_STR - 1] = '\0';
    }
    save_depts();
    printf("  [OK] 部门信息已更新。\n");
}

/**
 * @brief 查询部门
 *
 * 支持按编号、按名称/经理关键字、显示全部三种模式。
 * 关键字同时匹配部门名称和经理姓名，提高查询命中率。
 */
static void dept_query(void)
{
    int choice, id;
    char keyword[MAX_STR];
    DeptNode *p;
    print_line('*', 50);
    printf("  【查询部门】1-按编号  2-按名称  3-显示全部\n");
    print_line('*', 50);
    choice = read_int("  请选择: ");
    if (choice == 1) {
        id = read_int("  输入部门编号: ");
        p = find_dept_by_id(id);
        if (p) printf("  编号:%d  名称:%s  经理:%s  电话:%s\n",
                       p->id, p->name, p->manager, p->phone);
        else printf("  [X] 未找到。\n");
    } else if (choice == 2) {
        read_string("  输入关键字: ", keyword, MAX_STR);
        p = g_depts;
        while (p) {
            /*--- 同时匹配部门名称和经理姓名，提高查询灵活性 ---*/
            if (strstr(p->name, keyword) || strstr(p->manager, keyword))
                printf("  编号:%d  名称:%s  经理:%s  电话:%s\n",
                       p->id, p->name, p->manager, p->phone);
            p = p->next;
        }
    } else { display_all_depts(); }
}

/**
 * @brief 部门管理子菜单
 */
static void dept_menu(void)
{
    int choice;
    while (1) {
        print_line('=', 50);
        print_title("部门管理", 50);
        print_line('=', 50);
        printf("  1. 查看所有部门\n");
        printf("  2. 增加部门\n");
        printf("  3. 删除部门\n");
        printf("  4. 修改部门\n");
        printf("  5. 查询部门\n");
        printf("  0. 返回主菜单\n");
        print_line('-', 50);
        choice = read_int("  请选择操作: ");
        switch (choice) {
            case 1: display_all_depts(); break;
            case 2: dept_add(); break;
            case 3: dept_delete(); break;
            case 4: dept_modify(); break;
            case 5: dept_query(); break;
            case 0: return;
            default: printf("  无效选择！\n");
        }
        pause_screen();
    }
}


/* ===============================================================================
 *  第十二部分：员工管理模块
 *
 *  功能概述：
 *  员工是系统的核心实体，管理模块提供完整的 CRUD 操作。
 *
 *  设计亮点——外键完整性检查：
 *  增加员工时会验证 job_id 和 dept_id 是否存在于对应链表中。
 *  这相当于在应用层实现了"外键约束"——数据库有原生支持，
 *  但纯链表实现需要手动检查。
 *
 *  为什么不在修改时也检查外键？
 *  因为修改操作允许保留原值（输入 0 保留），此时外键不会改变。
 *  如果用户输入了新的工种/部门编号但不存在，系统会使用无效外键——
 *  这是简化实现的已知妥协。完整实现应在修改时也加入验证。
 * =============================================================================== */

/**
 * @brief 显示全部员工信息
 */
static void display_all_emps(void)
{
    EmpNode *p = g_emps;
    print_line('-', 78);
    printf("  %-5s %-8s %-4s %-4s %-6s %-6s %-13s\n",
           "编号", "姓名", "性别", "年龄", "工种", "部门", "电话");
    print_line('-', 78);
    if (!p) { printf("  (暂无数据)\n"); return; }
    while (p) {
        printf("  %-5d %-8s %-4s %-4d %-6d %-6d %-13s\n",
               p->id, p->name, p->gender, p->age,
               p->job_id, p->dept_id, p->phone);
        p = p->next;
    }
    print_line('-', 78);
}

/**
 * @brief 增加员工
 *
 * 关键步骤：
 * 1. 自动生成员工编号
 * 2. 收集员工基本信息（姓名、性别、年龄、电话）
 * 3. 收集关联信息（工种编号、部门编号）
 * 4. 外键完整性检查——验证工种和部门是否存在
 * 5. 创建节点并添加到链表
 * 6. 持久化到文件
 *
 * @note 若工种或部门编号不存在，操作将被拒绝并提示用户
 */
static void emp_add(void)
{
    int id = next_emp_id();
    char name[MAX_STR], gender[8], phone[MAX_STR];
    int age, jid, did;
    print_line('*', 50);
    printf("  【增加员工】\n");
    print_line('*', 50);
    read_string("  姓名: ", name, MAX_STR);
    read_string("  性别(男/女): ", gender, 8);
    age = read_int("  年龄: ");
    jid = read_int("  工种编号: ");
    did = read_int("  部门编号: ");
    read_string("  电话: ", phone, MAX_STR);

    /*--- 外键完整性检查：确保引用的工种和部门确实存在 ---*/
    if (!find_job_by_id(jid)) { printf("  [X] 工种编号不存在！\n"); return; }
    if (!find_dept_by_id(did)) { printf("  [X] 部门编号不存在！\n"); return; }

    add_emp_tail(&g_emps, create_emp(id, name, gender, age, jid, did, phone));
    save_emps();
    printf("\n  [OK] 员工 [%s] 添加成功！编号: %d\n", name, id);
}

/**
 * @brief 删除员工
 */
static void emp_delete(void)
{
    int id;
    EmpNode *p, *prev = NULL;
    display_all_emps();
    id = read_int("\n  请输入要删除的员工编号: ");
    p = g_emps;
    while (p && p->id != id) { prev = p; p = p->next; }
    if (!p) { printf("  [X] 未找到编号为 %d 的员工。\n", id); return; }
    if (prev) prev->next = p->next;
    else g_emps = p->next;
    printf("  [OK] 员工 [%s] 已删除。\n", p->name);
    free(p);
    save_emps();
}

/**
 * @brief 修改员工信息
 *
 * 支持修改所有字段，每个字段提供"回车保留原值"的交互模式。
 * 数值字段（年龄、工种、部门）输入 0 时保留原值。
 */
static void emp_modify(void)
{
    int id, tmp;
    EmpNode *p;
    char buf[MAX_STR];
    display_all_emps();
    id = read_int("\n  请输入要修改的员工编号: ");
    p = find_emp_by_id(id);
    if (!p) { printf("  [X] 未找到编号为 %d 的员工。\n", id); return; }
    printf("  当前: %s, 性别:%s, 年龄:%d\n", p->name, p->gender, p->age);
    read_string("  新姓名 (回车保留): ", buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(p->name, buf, MAX_STR - 1);
        p->name[MAX_STR - 1] = '\0';
    }
    read_string("  新性别 (回车保留): ", buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(p->gender, buf, 7);
        p->gender[7] = '\0';
    }
    tmp = read_int("  新年龄 (输入0保留): ");
    if (tmp > 0) p->age = tmp;
    tmp = read_int("  新工种编号 (输入0保留): ");
    if (tmp > 0) p->job_id = tmp;
    tmp = read_int("  新部门编号 (输入0保留): ");
    if (tmp > 0) p->dept_id = tmp;
    read_string("  新电话 (回车保留): ", buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(p->phone, buf, MAX_STR - 1);
        p->phone[MAX_STR - 1] = '\0';
    }
    save_emps();
    printf("  [OK] 员工信息已更新。\n");
}

/**
 * @brief 查询员工
 *
 * 支持按编号精确查找、按姓名关键字模糊匹配、显示全部三种模式。
 */
static void emp_query(void)
{
    int choice, id;
    char keyword[MAX_STR];
    EmpNode *p;
    print_line('*', 50);
    printf("  【查询员工】1-按编号  2-按姓名  3-显示全部\n");
    print_line('*', 50);
    choice = read_int("  请选择: ");
    if (choice == 1) {
        id = read_int("  输入员工编号: ");
        p = find_emp_by_id(id);
        if (p) printf("  编号:%d  姓名:%s  性别:%s  年龄:%d  工种:%d  部门:%d  电话:%s\n",
                       p->id, p->name, p->gender, p->age,
                       p->job_id, p->dept_id, p->phone);
        else printf("  [X] 未找到。\n");
    } else if (choice == 2) {
        read_string("  输入姓名关键字: ", keyword, MAX_STR);
        p = g_emps;
        while (p) {
            if (strstr(p->name, keyword))
                printf("  编号:%d  姓名:%s  性别:%s  年龄:%d  工种:%d  部门:%d  电话:%s\n",
                       p->id, p->name, p->gender, p->age,
                       p->job_id, p->dept_id, p->phone);
            p = p->next;
        }
    } else { display_all_emps(); }
}

/**
 * @brief 员工管理子菜单
 */
static void emp_menu(void)
{
    int choice;
    while (1) {
        print_line('=', 50);
        print_title("员工管理", 50);
        print_line('=', 50);
        printf("  1. 查看所有员工\n");
        printf("  2. 增加员工\n");
        printf("  3. 删除员工\n");
        printf("  4. 修改员工\n");
        printf("  5. 查询员工\n");
        printf("  0. 返回主菜单\n");
        print_line('-', 50);
        choice = read_int("  请选择操作: ");
        switch (choice) {
            case 1: display_all_emps(); break;
            case 2: emp_add(); break;
            case 3: emp_delete(); break;
            case 4: emp_modify(); break;
            case 5: emp_query(); break;
            case 0: return;
            default: printf("  无效选择！\n");
        }
        pause_screen();
    }
}


/* ===============================================================================
 *  第十三部分：月收入管理模块
 *
 *  功能概述：
 *  管理员工每月的薪资明细记录。本模块的核心业务逻辑是实发工资的自动计算：
 *
 *      +------------------------------------------------------+
 *      |  实发工资 = 基本工资 + 奖金 - 扣款                   |
 *      |  net_income = base_salary + bonus - deduction        |
 *      +------------------------------------------------------+
 *
 *  设计说明：
 *  - 增加记录时验证员工编号是否合法（外键完整性）
 *  - 实发工资在创建和修改时自动计算，避免人工输入错误
 *  - 查询支持按员工编号筛选和显示全部两种模式
 *
 *  为什么不让用户直接输入实发工资？
 *  因为实发工资是派生数据，由基本工资 + 奖金 - 扣款决定。
 *  自动计算避免了人工输入的不一致性（如工资加奖金减扣款算错）。
 * =============================================================================== */

/**
 * @brief 显示全部月收入记录
 */
static void display_all_incomes(void)
{
    IncomeNode *p = g_incomes;
    print_line('-', 78);
    printf("  %-4s %-6s %-6s %-4s %-10s %-10s %-8s %-10s\n",
           "编号", "员工", "年份", "月", "基本工资", "奖金", "扣款", "实发");
    print_line('-', 78);
    if (!p) { printf("  (暂无数据)\n"); return; }
    while (p) {
        printf("  %-4d %-6d %-6d %-4d %-10.2f %-10.2f %-8.2f %-10.2f\n",
               p->id, p->emp_id, p->year, p->month,
               p->base_salary, p->bonus, p->deduction, p->net_income);
        p = p->next;
    }
    print_line('-', 78);
}

/**
 * @brief 增加月收入记录
 *
 * 业务规则：
 * 1. 员工编号必须存在于员工链表中（外键完整性检查）
 * 2. 实发工资 = 基本工资 + 奖金 - 扣款（自动计算，非人工输入）
 * 3. 记录编号自动生成
 */
static void income_add(void)
{
    int id = next_income_id();
    int eid, yr, mo;
    double base, bonus, deduc, net;
    print_line('*', 50);
    printf("  【增加收入记录】\n");
    print_line('*', 50);
    eid = read_int("  员工编号: ");
    if (!find_emp_by_id(eid)) { printf("  [X] 员工不存在！\n"); return; }
    yr = read_int("  年份: ");
    mo = read_int("  月份: ");
    base = read_double("  基本工资: ");
    bonus = read_double("  奖金: ");
    deduc = read_double("  扣款: ");
    net = base + bonus - deduc;    /*--- 自动计算实发工资 ---*/
    add_income_tail(&g_incomes,
                    create_income(id, eid, yr, mo, base, bonus, deduc, net));
    save_incomes();
    printf("\n  [OK] 收入记录添加成功！实发工资: %.2f\n", net);
}

/**
 * @brief 删除月收入记录
 */
static void income_delete(void)
{
    int id;
    IncomeNode *p, *prev = NULL;
    display_all_incomes();

    id = read_int("\n  请输入要删除的记录编号: ");
    p = g_incomes;
    while (p && p->id != id) { prev = p; p = p->next; }
    if (!p) { printf("  [X] 未找到编号为 %d 的记录。\n", id); return; }
    if (prev) prev->next = p->next;
    else g_incomes = p->next;
    printf("  [OK] 收入记录已删除。\n");
    free(p);
    save_incomes();
}

/**
 * @brief 修改月收入记录
 *
 * 修改基本工资、奖金和扣款后自动重新计算实发工资。
 * 员工编号、年份和月份不可修改——若需变更需删除后重建。
 *
 * @note 这是简化设计。完整实现应允许修改所有字段，
 *       但考虑到"员工+年+月"组合具有业务含义（一个月只有一条记录），
 *       修改这些字段可能导致数据混乱。
 */
static void income_modify(void)
{
    int id;
    IncomeNode *p;
    display_all_incomes();
    id = read_int("\n  请输入要修改的记录编号: ");
    p = g_incomes;
    while (p && p->id != id) p = p->next;
    if (!p) { printf("  [X] 未找到编号为 %d 的记录。\n", id); return; }
    printf("  当前: 员工%d, %d年%d月\n", p->emp_id, p->year, p->month);
    p->base_salary = read_double("  新基本工资: ");
    p->bonus = read_double("  新奖金: ");
    p->deduction = read_double("  新扣款: ");
    p->net_income = p->base_salary + p->bonus - p->deduction;  /*--- 自动重算 ---*/
    save_incomes();
    printf("  [OK] 收入记录已更新。实发: %.2f\n", p->net_income);
}

/**
 * @brief 查询月收入记录
 *
 * 支持按员工编号筛选（显示该员工所有月份的收入）和显示全部两种模式。
 */
static void income_query(void)
{
    int choice, eid;
    IncomeNode *p;
    print_line('*', 50);
    printf("  【查询收入】1-按员工  2-显示全部\n");
    print_line('*', 50);
    choice = read_int("  请选择: ");
    if (choice == 1) {
        eid = read_int("  输入员工编号: ");
        p = g_incomes;
        while (p) {
            if (p->emp_id == eid)
                printf("  编号:%d  %d年%d月  基本:%.2f  奖金:%.2f  扣款:%.2f  实发:%.2f\n",
                       p->id, p->year, p->month,
                       p->base_salary, p->bonus, p->deduction, p->net_income);
            p = p->next;
        }
    } else { display_all_incomes(); }
}

/**
 * @brief 月收入管理子菜单
 */
static void income_menu(void)
{
    int choice;
    while (1) {
        print_line('=', 50);
        print_title("月收入管理", 50);
        print_line('=', 50);
        printf("  1. 查看所有收入记录\n");
        printf("  2. 增加收入记录\n");
        printf("  3. 删除收入记录\n");
        printf("  4. 修改收入记录\n");
        printf("  5. 查询收入记录\n");
        printf("  0. 返回主菜单\n");
        print_line('-', 50);
        choice = read_int("  请选择操作: ");
        switch (choice) {
            case 1: display_all_incomes(); break;
            case 2: income_add(); break;
            case 3: income_delete(); break;
            case 4: income_modify(); break;
            case 5: income_query(); break;
            case 0: return;
            default: printf("  无效选择！\n");
        }
        pause_screen();
    }
}


/* ===============================================================================
 *  第十四部分：统计分析模块
 *
 *  功能概述：
 *  提供四个维度的数据统计分析：
 *
 *  +--------------------------------------------------------------------------+
 *  |  统计功能                  | 算法                                      |
 *  +----------------------------+--------------------------------------------+
 *  |  1. 按部门统计员工人数     | 外层遍历部门，内层遍历员工计数            |
 *  |  2. 按工种统计员工人数     | 外层遍历工种，内层遍历员工计数            |
 *  |  3. 员工月收入汇总         | 筛选指定员工的收入记录并累加              |
 *  |  4. 系统数据概览           | 分别遍历四条链表统计记录数                |
 *  +----------------------------+--------------------------------------------+
 *
 *  算法复杂度分析：
 *  统计功能 1 和 2 采用嵌套遍历，时间复杂度 O(m * n)，
 *  其中 m 为分类实体数（部门/工种），n 为员工数。
 *  对于课程设计规模（m < 10, n < 1000），性能完全可接受。
 *
 *  若数据量大，可优化为：
 *  - 使用哈希表统计，时间复杂度降至 O(n)
 *  - 或预计算统计缓存，避免每次遍历
 *  但这些都是过度设计，当前规模下简单遍历更清晰。
 * =============================================================================== */

/**
 * @brief 统计分析子菜单
 *
 * 集成四个统计功能，通过 switch-case 分发。
 * 员工月收入汇总功能包含按员工编号筛选、逐条显示和合计计算。
 */
static void stat_menu(void)
{
    int choice;
    while (1) {
        print_line('=', 50);
        print_title("查询统计", 50);
        print_line('=', 50);
        printf("  1. 按部门统计员工人数\n");
        printf("  2. 按工种统计员工人数\n");
        printf("  3. 员工月收入汇总\n");
        printf("  4. 系统数据概览\n");
        printf("  0. 返回主菜单\n");
        print_line('-', 50);
        choice = read_int("  请选择操作: ");

        if (choice == 1) {
            /*--- 按部门统计员工人数：外层遍历部门，内层遍历员工计数 ---*/
            DeptNode *d = g_depts;
            print_line('-', 40);
            printf("  部门名称     员工人数\n");
            print_line('-', 40);
            while (d) {
                int cnt = 0;
                EmpNode *e = g_emps;
                while (e) {
                    if (e->dept_id == d->id) cnt++;
                    e = e->next;
                }
                printf("  %-12s %d\n", d->name, cnt);
                d = d->next;
            }
            print_line('-', 40);
        } else if (choice == 2) {
            /*--- 按工种统计员工人数：外层遍历工种，内层遍历员工计数 ---*/
            JobNode *j = g_jobs;
            print_line('-', 40);
            printf("  工种名称     员工人数\n");
            print_line('-', 40);
            while (j) {
                int cnt = 0;
                EmpNode *e = g_emps;
                while (e) {
                    if (e->job_id == j->id) cnt++;
                    e = e->next;
                }
                printf("  %-12s %d\n", j->name, cnt);
                j = j->next;
            }
            print_line('-', 40);
        } else if (choice == 3) {
            /*--- 员工月收入汇总：筛选指定员工的所有收入记录并累加 ---*/
            int eid = read_int("  输入员工编号: ");
            IncomeNode *p = g_incomes;
            double total = 0;
            EmpNode *ep = find_emp_by_id(eid);
            if (!ep) { printf("  [X] 员工不存在！\n"); pause_screen(); continue; }
            printf("  员工: %s (编号%d)\n", ep->name, ep->id);
            print_line('-', 50);
            while (p) {
                if (p->emp_id == eid) {
                    printf("  %d年%d月  实发: %.2f\n",
                           p->year, p->month, p->net_income);
                    total += p->net_income;
                }
                p = p->next;
            }
            print_line('-', 50);
            printf("  合计收入: %.2f\n", total);
        } else if (choice == 4) {
            /*--- 系统数据概览：分别遍历四条链表统计记录数 ---*/
            int jc = 0, dc = 0, ec = 0, ic = 0;
            JobNode *j = g_jobs; DeptNode *d = g_depts;
            EmpNode *e = g_emps; IncomeNode *p = g_incomes;
            while (j) { jc++; j = j->next; }
            while (d) { dc++; d = d->next; }
            while (e) { ec++; e = e->next; }
            while (p) { ic++; p = p->next; }
            print_line('-', 40);
            printf("  工种数量:   %d\n", jc);
            printf("  部门数量:   %d\n", dc);
            printf("  员工数量:   %d\n", ec);
            printf("  收入记录:   %d\n", ic);
            print_line('-', 40);
        } else if (choice == 0) {
            return;
        } else {
            printf("  无效选择！\n");
        }
        pause_screen();
    }
}


/* ===============================================================================
 *  第十五部分：主菜单与程序入口
 *
 *  程序整体执行流程：
 *
 *  +--------------------------------------------------------------------------+
 *  |                                                                          |
 *  |  main()                                                                 |
 *  |    |                                                                    |
 *  |    +-> load_all()          从 .dat 文件加载已有数据到内存链表            |
 *  |    |                                                                    |
 *  |    +-> init_test_data()    首次运行时初始化测试数据并保存                |
 *  |    |                                                                    |
 *  |    +-> login()             登录验证（3 次机会，失败则退出）              |
 *  |    |                                                                    |
 *  |    +-> main_menu()         进入主菜单无限循环                            |
 *  |    |     |                                                               |
 *  |    |     +-> 1: job_menu()       工种管理                               |
 *  |    |     +-> 2: dept_menu()      部门管理                               |
 *  |    |     +-> 3: emp_menu()       员工管理                               |
 *  |    |     +-> 4: income_menu()    月收入管理                             |
 *  |    |     +-> 5: stat_menu()      查询统计                               |
 *  |    |     +-> 0: 退出（保存数据 -> break）                                |
 *  |    |                                                                    |
 *  |    +-> free_all_*()        释放所有链表内存                              |
 *  |    |                                                                    |
 *  |    +-> return 0            程序正常退出                                 |
 *  |                                                                          |
 *  +--------------------------------------------------------------------------+
 *
 *  菜单层级结构：
 *  主菜单
 *  +-- 1. 工种管理（子菜单：查看/增加/删除/修改/查询）
 *  +-- 2. 部门管理（子菜单：查看/增加/删除/修改/查询）
 *  +-- 3. 员工管理（子菜单：查看/增加/删除/修改/查询）
 *  +-- 4. 月收入管理（子菜单：查看/增加/删除/修改/查询）
 *  +-- 5. 查询统计（子菜单：部门统计/工种统计/收入汇总/数据概览）
 *  +-- 0. 退出系统（保存数据 -> 释放内存 -> return 0）
 * =============================================================================== */

/**
 * @brief 主菜单循环
 *
 * 显示系统主菜单，根据用户选择分发到各功能子菜单。
 * 选择 0 时保存全部数据并退出循环。
 */
static void main_menu(void)
{
    int choice;
    while (1) {
        print_line('*', 50);
        printf("\n");
        print_title("员工管理信息系统", 50);
        printf("  版本 1.0  |  C99 + 链表 + 文件持久化\n\n");
        print_line('*', 50);
        printf("  1. 工种管理\n");
        printf("  2. 部门管理\n");
        printf("  3. 员工管理\n");
        printf("  4. 月收入管理\n");
        printf("  5. 查询统计\n");
        printf("  0. 退出系统\n");
        print_line('*', 50);
        choice = read_int("  请选择功能模块: ");
        switch (choice) {
            case 1: job_menu(); break;
            case 2: dept_menu(); break;
            case 3: emp_menu(); break;
            case 4: income_menu(); break;
            case 5: stat_menu(); break;
            case 0:
                save_all();
                printf("\n  感谢使用，数据已保存，再见！\n\n");
                return;
            default: printf("  无效选择！\n");
        }
    }
}

/**
 * @brief 程序入口函数（Program Entry Point）
 *
 * 执行流程概述：
 * 1. load_all()       —— 从 .dat 文件加载已有数据到内存链表
 * 2. init_test_data() —— 首次运行时初始化测试数据并保存到文件
 * 3. login()          —— 登录验证（3 次机会，失败则退出）
 * 4. main_menu()      —— 进入主菜单交互循环
 * 5. free_all_*()     —— 退出前释放所有动态内存，防止内存泄漏
 *
 * @return 0 程序正常退出；1 登录失败退出
 *
 * @note 注意函数调用顺序：必须先 load_all() 再 init_test_data()，
 *       因为 init_test_data() 通过检测文件是否存在来判断是否首次运行。
 *       如果顺序颠倒，首次运行时 init 会先创建文件，load 再加载，
 *       虽然结果相同但逻辑上不够清晰。
 */
int main(void)
{
    load_all();         /*--- 第一步：从文件加载已有数据到内存链表 ---*/
    init_test_data();   /*--- 第二步：首次运行时初始化测试数据并保存 ---*/

    if (!login())       /*--- 第三步：登录验证，3 次失败则返回 1 退出 ---*/
        return 1;

    main_menu();        /*--- 第四步：进入主菜单循环 ---*/

    /*--- 第五步：程序退出前释放所有链表内存，防止内存泄漏 ---*/
    free_all_jobs();
    free_all_depts();
    free_all_emps();
    free_all_incomes();

    return 0;
}
