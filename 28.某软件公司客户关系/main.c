/**
 * ╔══════════════════════════════════════════════════════════════════════════╗
 * ║                                                                        ║
 * ║    ██████╗██████╗ ███╗   ███╗    ███████╗██╗   ██╗███████╗           ║
 * ║   ██╔════╝██╔══██╗████╗ ████║    ██╔════╝╚██╗ ██╔╝██╔════╝           ║
 * ║   ██║     ██████╔╝██╔████╔██║    ███████╗ ╚████╔╝ ███████╗           ║
 * ║   ██║     ██╔══██╗██║╚██╔╝██║    ╚════██║  ╚██╔╝  ╚════██║           ║
 * ║   ╚██████╗██║  ██║██║ ╚═╝ ██║    ███████║   ██║   ███████║           ║
 * ║    ╚═════╝╚═╝  ╚═╝╚═╝     ╚═╝    ╚══════╝   ╚═╝   ╚══════╝           ║
 * ║                                                                        ║
 * ║            软 件 公 司 客 户 关 系 管 理 系 统 (CRM)                  ║
 * ║                    Customer Relationship Management                    ║
 * ║                                                                        ║
 * ╠══════════════════════════════════════════════════════════════════════════╣
 * ║  @file      main.c                                                    ║
 * ║  @brief     数据结构课程设计 — 软件公司客户关系管理系统                ║
 * ║  @project   Project 28                                                 ║
 * ║  @version   2.0                                                        ║
 * ║  @date      2025                                                       ║
 * ╠══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                        ║
 * ║  【系统概述】                                                          ║
 * ║    本系统面向中小型软件公司，提供客户全生命周期管理能力，              ║
 * ║    涵盖客户资料维护、员工工作协同、售后服务跟踪三大核心业务域。        ║
 * ║                                                                        ║
 * ║  【技术架构】                                                          ║
 * ║    · 语言标准：C99（兼容 C11）                                        ║
 * ║    · 数据结构：10条独立单向链表，各实体独立存储                        ║
 * ║    · 持久化  ：文本文件，管道符 '|' 分隔字段，行级序列化              ║
 * ║    · 交互方式：终端菜单式 UI，Unicode Box Drawing 制表符美化           ║
 * ║    · 认证方式：用户名/密码登录（最多3次尝试）                          ║
 * ║                                                                        ║
 * ║  【业务实体 ER 关系】                                                  ║
 * ║                                                                        ║
 * ║    Customer (客户) ──1:N──> Contact (联系人)                           ║
 * ║         │                                                              ║
 * ║         ├──1:N──> Complaint   (投诉工单)                              ║
 * ║         ├──1:N──> Requirement (需求管理)                              ║
 * ║         ├──1:N──> Contract    (商业合同)                              ║
 * ║         ├──1:N──> Project     (项目总结)                              ║
 * ║         └──1:N──> LinkRecord  (联系记录) ──N:1──> Employee            ║
 * ║                                                                        ║
 * ║    Employee (员工) ──1:N──> WorkLog  (工作日志)                       ║
 * ║         │                                                              ║
 * ║         └──1:N──> Task (计划任务)                                     ║
 * ║                                                                        ║
 * ║  【模块划分】                                                          ║
 * ║    [M1] 常量/结构体/工具函数   — 基础设施层                           ║
 * ║    [M2] 文件 I/O 序列化        — 持久化层                             ║
 * ║    [M3] 客户管理               — 核心业务：客户 CRUD + 联系人         ║
 * ║    [M4] 员工管理               — 核心业务：员工 CRUD + 日志/任务      ║
 * ║    [M5] 客户服务管理           — 核心业务：投诉/需求/项目/合同        ║
 * ║    [M6] 测试数据初始化         — 首次运行的示例数据                   ║
 * ║    [M7] 主控逻辑               — 登录 + 主菜单循环                   ║
 * ║                                                                        ║
 * ║  【编译与运行】                                                        ║
 * ║    $ gcc -std=c99 -Wall -Wextra -Wpedantic -o crm main.c              ║
 * ║    $ ./crm                                                             ║
 * ║    默认账号：admin / 123456                                            ║
 * ║    数据目录：./data/（程序自动创建）                                   ║
 * ║                                                                        ║
 * ║  @license  课程设计用途，仅供学习参考                                  ║
 * ╚══════════════════════════════════════════════════════════════════════════╝
 */


/* ============================================================================
 *  标准库引用
 *  本项目仅依赖 C 标准库，无任何第三方依赖，确保最大可移植性。
 *  - stdio.h  : printf/fgets/fprintf 等终端与文件 I/O
 *  - stdlib.h : calloc/free/atoi/atof/system 等内存与系统调用
 *  - string.h : strcpy/strcmp/strlen 等字符串操作
 *  - ctype.h  : 字符类型判断（本项目预留，未实际使用）
 * ============================================================================ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>


/* ============================================================================
 *  [M1] 常量定义区
 *  ─────────────────────────────────────────────────────────────────────────
 *  所有编译期常量集中管理，采用宏定义实现"单一事实源"。
 *  设计原则：
 *    · 魔法数字零容忍 —— 所有字面量均提升为有意义的宏名
 *    · 文件路径集中管理 —— 修改存储位置只需改动一处
 *    · 缓冲区大小统一 —— 防止各处硬编码不一致
 * ============================================================================ */

/*--- 字符串缓冲区规格 ---*/
#define MAX_STR    64       /* 一般字符串字段最大长度（含 '\0' 终止符）    */
#define MAX_LONG   256      /* 长文本字段最大长度（地址、内容摘要等）      */

/*--- 数据文件存储路径 ---*/
/*  统一使用 '|' 分隔的纯文本格式，便于人工查看和调试。
 *  选择 '|' 而非 ',' 作为分隔符，是因为业务数据中逗号出现频率远高于管道符。
 */
#define DATA_DIR   "data/"  /**< 数据文件存放目录，由 main() 中 system() 创建 */
#define FILE_CUST  "data/customers.dat"     /**< 客户数据文件 */
#define FILE_CONT  "data/contacts.dat"      /**< 联系人数据文件 */
#define FILE_EMP   "data/employees.dat"     /**< 员工数据文件 */
#define FILE_LOG   "data/logs.dat"          /**< 工作日志数据文件 */
#define FILE_TASK  "data/tasks.dat"         /**< 计划任务数据文件 */
#define FILE_LINK  "data/links.dat"         /**< 联系记录数据文件 */
#define FILE_COMP  "data/complaints.dat"    /**< 投诉数据文件 */
#define FILE_REQ   "data/requirements.dat"  /**< 需求数据文件 */
#define FILE_PROJ  "data/projects.dat"      /**< 项目数据文件 */
#define FILE_CNTR  "data/contracts.dat"     /**< 合同数据文件 */


/* ============================================================================
 *  [M1] 数据结构定义区
 *  ─────────────────────────────────────────────────────────────────────────
 *  10种业务实体，全部采用"单向链表节点"形式建模。
 *
 *  为什么选择单向链表而非数组？
 *    1. 动态增删：CRM 系统中客户/员工数量不可预估，链表天然支持动态扩展
 *    2. 删除效率：链表删除节点只需修改指针，无需移动后续元素
 *    3. 内存按需：每个节点独立分配，不浪费预分配空间
 *
 *  为什么选择10条独立链表而非一张大表？
 *    1. 文件独立：每种实体独立序列化到不同文件，局部故障不影响全局
 *    2. 模块解耦：客户模块不需要知道员工模块的内部实现
 *    3. 代码清晰：每条链表的 CRUD 逻辑独立，降低认知负担
 *
 *  所有结构体遵循统一布局规范：
 *    字段顺序：主键 id → 外键 → 业务字段 → 链表指针 *next
 *    内存对齐：int 放前面，char 数组放中间，指针放最后（减少 padding）
 * ============================================================================ */

/**
 * @brief 客户信息节点（Customer）
 *
 * 客户是 CRM 系统的核心实体，其他大多数实体都通过 cust_id 外键
 * 关联到客户。客户信息包括基本资料和分级分类字段。
 *
 * 关联关系：
 *   Customer 1:N Contact   （一个客户可有多个联系人）
 *   Customer 1:N Complaint （一个客户可提交多条投诉）
 *   Customer 1:N Requirement（一个客户可提出多个需求）
 *   Customer 1:N Contract  （一个客户可签订多份合同）
 *   Customer 1:N LinkRecord（一个客户可有多条联系记录）
 *   Customer 1:N Project   （一个客户可关联多个项目）
 */
typedef struct Customer {
    int    id;                    /* 客户编号（主键，自增生成，全局唯一）     */
    char   name[MAX_STR];         /* 客户名称（如"华为技术"）                */
    char   region[MAX_STR];       /* 所属区域（华南/华东/华北/西南等）       */
    char   industry[MAX_STR];     /* 行业类型（通信/互联网/电商/金融等）     */
    char   status[MAX_STR];       /* 客户状态（活跃/潜在/流失）              */
    char   grade[MAX_STR];        /* 客户等级（A=重要/B=一般/C=普通）        */
    char   phone[MAX_STR];        /* 联系电话                                */
    char   address[MAX_LONG];     /* 详细地址（使用长缓冲区，地址可能较长）  */
    struct Customer *next;        /* 链表后继指针，NULL 表示链表结束          */
} Customer;

/**
 * @brief 联系人信息节点（Contact）
 *
 * 每个客户可拥有多个联系人，通过 cust_id 外键关联到客户。
 * 典型场景：华为技术有技术总监和采购经理两个联系人。
 * 设计为独立实体而非客户内嵌数组，是因为联系人数量不确定，
 * 且可能独立于客户被查询（如"查找所有技术总监"）。
 */
typedef struct Contact {
    int    id;                    /* 联系人编号（主键，自增生成）             */
    int    cust_id;               /* 所属客户编号（外键 → Customer.id）       */
    char   name[MAX_STR];         /* 联系人姓名                              */
    char   title[MAX_STR];        /* 职务/头衔（技术总监/采购经理等）        */
    char   phone[MAX_STR];        /* 电话号码                                */
    char   email[MAX_STR];        /* 电子邮箱                                */
    struct Contact *next;         /* 链表后继指针                             */
} Contact;

/**
 * @brief 员工信息节点（Employee）
 *
 * 公司内部员工资料，是工作日志、计划任务、联系记录的归属实体。
 * 员工通过 WorkLog/Task/LinkRecord 间接参与客户服务的全流程。
 */
typedef struct Employee {
    int    id;                    /* 员工编号（主键，自增生成）               */
    char   name[MAX_STR];         /* 员工姓名                                */
    char   dept[MAX_STR];         /* 所属部门（销售部/技术部/客服部等）      */
    char   position[MAX_STR];     /* 职位（销售经理/技术主管等）             */
    char   phone[MAX_STR];        /* 联系电话                                */
    struct Employee *next;        /* 链表后继指针                             */
} Employee;

/**
 * @brief 工作日志节点（WorkLog）
 *
 * 记录员工每日工作内容，通过 emp_id 关联员工。
 * 日志内容为自由文本，支持长文本描述（使用 MAX_LONG 缓冲区）。
 */
typedef struct WorkLog {
    int    id;                    /* 日志编号（主键，自增生成）               */
    int    emp_id;                /* 所属员工编号（外键 → Employee.id）       */
    char   date[MAX_STR];         /* 日志日期，格式 YYYY-MM-DD               */
    char   content[MAX_LONG];     /* 日志内容（自由文本，可达255字符）        */
    struct WorkLog *next;         /* 链表后继指针                             */
} WorkLog;

/**
 * @brief 计划任务节点（Task）
 *
 * 员工的任务计划，支持三态流转：待处理 → 进行中 → 已完成。
 * 状态值存储为中文字符串，便于直接显示，省去状态码映射逻辑。
 * （权衡：在大型系统中应使用枚举+映射表，但课程设计中字符串更直观）
 */
typedef struct Task {
    int    id;                    /* 任务编号（主键，自增生成）               */
    int    emp_id;                /* 负责员工编号（外键 → Employee.id）       */
    char   title[MAX_STR];        /* 任务标题                                */
    char   deadline[MAX_STR];     /* 截止日期，格式 YYYY-MM-DD               */
    char   status[MAX_STR];       /* 任务状态（待处理/进行中/已完成）        */
    struct Task *next;            /* 链表后继指针                             */
} Task;

/**
 * @brief 联系记录节点（LinkRecord）
 *
 * 记录员工与客户之间的每次沟通，是连接 Employee 和 Customer 的桥梁实体。
 * 同时关联两个外键（emp_id + cust_id），实现"谁在什么时候联系了哪个客户"。
 */
typedef struct LinkRecord {
    int    id;                    /* 记录编号（主键，自增生成）               */
    int    emp_id;                /* 联系员工编号（外键 → Employee.id）       */
    int    cust_id;               /* 联系客户编号（外键 → Customer.id）       */
    char   date[MAX_STR];         /* 联系日期，格式 YYYY-MM-DD               */
    char   method[MAX_STR];       /* 联系方式（电话/拜访/邮件/微信等）       */
    char   content[MAX_LONG];     /* 联系内容摘要                            */
    struct LinkRecord *next;      /* 链表后继指针                             */
} LinkRecord;

/**
 * @brief 用户投诉节点（Complaint）
 *
 * 客户提交的投诉工单，支持状态跟踪和结果记录。
 * 新投诉默认"待处理"，录入处理结果后自动标记为"已处理"。
 * 设计上将投诉与需求分离，是因为两者的处理流程和优先级完全不同。
 */
typedef struct Complaint {
    int    id;                    /* 投诉编号（主键，自增生成）               */
    int    cust_id;               /* 投诉客户编号（外键 → Customer.id）       */
    char   date[MAX_STR];         /* 投诉日期，格式 YYYY-MM-DD               */
    char   content[MAX_LONG];     /* 投诉内容描述                            */
    char   status[MAX_STR];       /* 处理状态（待处理/已处理）               */
    char   result[MAX_LONG];      /* 处理结果描述（待处理时为空串）          */
    struct Complaint *next;       /* 链表后继指针                             */
} Complaint;

/**
 * @brief 新需求节点（Requirement）
 *
 * 客户提出的功能或服务需求，支持三态跟踪：待处理 → 处理中 → 已完成。
 * 与投诉不同，需求通常是正向的功能期望，处理周期更长。
 */
typedef struct Requirement {
    int    id;                    /* 需求编号（主键，自增生成）               */
    int    cust_id;               /* 提出客户编号（外键 → Customer.id）       */
    char   date[MAX_STR];         /* 提出日期，格式 YYYY-MM-DD               */
    char   content[MAX_LONG];     /* 需求描述                                */
    char   status[MAX_STR];       /* 处理状态（待处理/处理中/已完成）        */
    struct Requirement *next;     /* 链表后继指针                             */
} Requirement;

/**
 * @brief 项目总结节点（Project）
 *
 * 已完成或进行中的项目，记录项目概况和经验总结。
 * 项目通过 cust_id 关联客户，用于回答"某客户做过哪些项目"这类查询。
 */
typedef struct Project {
    int    id;                    /* 项目编号（主键，自增生成）               */
    char   name[MAX_STR];         /* 项目名称                                */
    int    cust_id;               /* 关联客户编号（外键 → Customer.id）       */
    char   date[MAX_STR];         /* 项目日期，格式 YYYY-MM-DD               */
    char   summary[MAX_LONG];     /* 项目总结/经验教训                       */
    struct Project *next;         /* 链表后继指针                             */
} Project;

/**
 * @brief 合同信息节点（Contract）
 *
 * 公司与客户签订的商业合同，支持金额记录和状态管理。
 * 金额使用 double 类型存储（单位：元），在终端显示时保留两位小数。
 * （注意：生产环境中金额应使用定点数避免浮点精度问题，课程设计中 double 够用）
 */
typedef struct Contract {
    int    id;                    /* 合同编号（主键，自增生成）               */
    int    cust_id;               /* 签约客户编号（外键 → Customer.id）       */
    char   title[MAX_STR];        /* 合同标题                                */
    char   sign_date[MAX_STR];    /* 签订日期，格式 YYYY-MM-DD               */
    char   end_date[MAX_STR];     /* 到期日期，格式 YYYY-MM-DD               */
    double amount;                /* 合同金额（单位：元，double 精度）       */
    char   status[MAX_STR];       /* 合同状态（执行中/已完成/已终止）        */
    struct Contract *next;        /* 链表后继指针                             */
} Contract;


/* ============================================================================
 *  [M1] 全局链表头指针
 *  ─────────────────────────────────────────────────────────────────────────
 *  10条独立链表，各自存储一种业务实体。全部使用 static 修饰，限制作用域
 *  为本翻译单元（文件作用域），防止外部代码直接访问，体现封装思想。
 *
 *  为什么使用全局变量而非传递参数？
 *    1. 简化函数签名 —— 10条链表作为参数传递会让每个函数的参数列表爆炸
 *    2. 课程设计规模 —— 单文件架构下，全局变量的副作用可控
 *    3. 生产环境建议 —— 应封装为 Context 结构体，通过指针传递
 * ============================================================================ */

static Customer     *g_cust_head  = NULL;   /* 客户链表头                    */
static Contact      *g_cont_head  = NULL;   /* 联系人链表头                  */
static Employee     *g_emp_head   = NULL;   /* 员工链表头                    */
static WorkLog      *g_log_head   = NULL;   /* 工作日志链表头                */
static Task         *g_task_head  = NULL;   /* 计划任务链表头                */
static LinkRecord   *g_link_head  = NULL;   /* 联系记录链表头                */
static Complaint    *g_comp_head  = NULL;   /* 投诉链表头                    */
static Requirement  *g_req_head   = NULL;   /* 需求链表头                    */
static Project      *g_proj_head  = NULL;   /* 项目链表头                    */
static Contract     *g_cntr_head  = NULL;   /* 合同链表头                    */


/* ============================================================================
 *  [M1] 工具函数区
 *  ─────────────────────────────────────────────────────────────────────────
 *  输入处理、界面绘制、ID自增生成等通用辅助功能。
 *
 *  设计原则：
 *    · 安全输入 —— 全部使用 fgets 替代 gets/scanf("%s")，防止缓冲区溢出
 *    · 统一风格 —— 所有终端输出使用统一的 Unicode 制表符和对齐格式
 *    · DRY 原则 —— ID 生成使用宏批量展开，避免10个几乎相同的函数
 * ============================================================================ */

/**
 * @brief  安全读取一行用户输入
 *
 * 使用 fgets 替代 gets/scanf("%s") 以防止缓冲区溢出攻击。
 * fgets 会保留末尾换行符，本函数自动去除，使后续字符串操作更干净。
 *
 * 注意：如果输入超过 size-1 字符，fgets 会截断并保留剩余部分在 stdin 中。
 * 在本系统中，业务字段长度均 < MAX_LONG(256)，实际使用不会触发截断。
 *
 * @param[in]   prompt  提示信息（直接 printf 输出，可为空串 ""）
 * @param[out]  buf     接收输入的缓冲区（调用方负责分配）
 * @param[in]   size    缓冲区大小（含 '\0' 终止符的空间）
 */
static void read_line(const char *prompt, char *buf, int size)
{
    printf("%s", prompt);
    if (fgets(buf, size, stdin) != NULL) {
        int len = (int)strlen(buf);
        if (len > 0 && buf[len - 1] == '\n')
            buf[len - 1] = '\0';  /* 去除 fgets 读入的换行符 */
    }
}

/**
 * @brief  读取一个整数值
 *
 * 先以字符串形式读取（走 read_line 的安全路径），再用 atoi 转换。
 * atoi 对非法输入返回 0，本系统中菜单选项 0 通常是"返回/退出"，
 * 因此非法输入等价于"不操作"，符合直觉。
 *
 * @param[in]  prompt  提示信息
 * @return     用户输入的整数值；非法输入返回 0
 */
static int read_int(const char *prompt)
{
    char buf[MAX_STR];
    read_line(prompt, buf, MAX_STR);
    return atoi(buf);
}

/**
 * @brief  读取一个浮点数值
 *
 * 用于合同金额等需要小数的字段。atof 对非法输入返回 0.0。
 *
 * @param[in]  prompt  提示信息
 * @return     用户输入的浮点数值；非法输入返回 0.0
 */
static double read_double(const char *prompt)
{
    char buf[MAX_STR];
    read_line(prompt, buf, MAX_STR);
    return atof(buf);
}

/**
 * @brief  暂停，等待用户按回车继续
 *
 * 在菜单操作之间插入间歇，避免上一条操作的输出被下一条菜单刷掉。
 * 使用 read_line 而非 getchar，是为了统一消费 stdin 中的残留字符。
 */
static void press_any_key(void)
{
    char buf[4];
    printf("\n  按回车键继续...");
    read_line("", buf, sizeof(buf));
}

/**
 * @brief  打印一条水平分隔线（Unicode 制表符）
 */
static void print_line(void)
{
    printf("  ────────────────────────────────────────────────────────\n");
}

/**
 * @brief  打印带边框的模块标题栏
 *
 * 使用 Unicode Box Drawing 字符（╔═╗║╚═╝）绘制双线边框，
 * 标题左对齐，固定宽度48字符，视觉效果比纯 ASCII 更专业。
 *
 * @param[in]  title  要显示的标题文字（建议不超过24个汉字/48个ASCII字符）
 */
static void print_title(const char *title)
{
    printf("\n");
    printf("  ╔══════════════════════════════════════════════════════╗\n");
    printf("  ║  %-48s  ║\n", title);
    printf("  ╚══════════════════════════════════════════════════════╝\n");
}


/* ============================================================================
 *  [M1] ID 自动生成宏
 *  ─────────────────────────────────────────────────────────────────────────
 *  使用宏 NEXT_ID_FUNC 批量生成10个 next_xxx_id() 函数，每个函数遍历
 *  对应链表找到当前最大 ID，返回 max_id + 1。
 *
 *  算法思路：
 *    遍历链表 → 记录最大 ID → 返回 max_id + 1
 *    这保证了 ID 严格递增且全局唯一（假设不会有并发写入）。
 *
 *  为什么用宏而非函数指针/泛型？
 *    C99 没有 _Generic，函数指针需要 void* 转型失去类型安全。
 *    宏展开后每个函数都是类型安全的原生代码，编译器可以内联优化。
 *
 *  时间复杂度：O(n)，n 为链表长度（每次插入时调用一次）
 *  空间复杂度：O(1)，仅使用一个局部变量 max_id
 *
 * @param  func_name  生成的函数名（如 next_cust_id）
 * @param  type       链表节点类型（如 Customer）
 * @param  head_var   全局链表头指针变量名（如 g_cust_head）
 * @return            新记录应使用的 ID 值
 * ============================================================================ */

#define NEXT_ID_FUNC(func_name, type, head_var)                     \
    static int func_name(void) {                                    \
        int max_id = 0;                                             \
        for (type *p = (head_var); p != NULL; p = p->next) {        \
            if (p->id > max_id) max_id = p->id;                    \
        }                                                           \
        return max_id + 1;                                          \
    }

/* 展开生成10个 ID 生成函数，每个对应一种业务实体 */
NEXT_ID_FUNC(next_cust_id,  Customer,     g_cust_head)   /* 客户 ID */
NEXT_ID_FUNC(next_cont_id,  Contact,      g_cont_head)   /* 联系人 ID */
NEXT_ID_FUNC(next_emp_id,   Employee,     g_emp_head)    /* 员工 ID */
NEXT_ID_FUNC(next_log_id,   WorkLog,      g_log_head)    /* 日志 ID */
NEXT_ID_FUNC(next_task_id,  Task,         g_task_head)   /* 任务 ID */
NEXT_ID_FUNC(next_link_id,  LinkRecord,   g_link_head)   /* 联系记录 ID */
NEXT_ID_FUNC(next_comp_id,  Complaint,    g_comp_head)   /* 投诉 ID */
NEXT_ID_FUNC(next_req_id,   Requirement,  g_req_head)    /* 需求 ID */
NEXT_ID_FUNC(next_proj_id,  Project,      g_proj_head)   /* 项目 ID */
NEXT_ID_FUNC(next_cntr_id,  Contract,     g_cntr_head)   /* 合同 ID */


/* ============================================================================
 *  [M2] 文件读写函数区（持久化层）
 *  ─────────────────────────────────────────────────────────────────────────
 *  每种实体提供 save_xxx / load_xxx 一对函数，共20个函数。
 *
 *  文件格式设计：
 *    · 纯文本行格式，字段间以 '|' 分隔，行末 '\n'
 *    · 示例：1|华为技术|华南|通信|活跃|A|0755-28780808|深圳市龙岗区
 *
 *  为什么选择文本而非二进制？
 *    1. 可读性 —— 用 cat/vim 即可查看和手动修复数据文件
 *    2. 可移植 —— 不受字节序和结构体对齐影响
 *    3. 调试友好 —— 出问题时能直接看到原始数据
 *
 *  为什么用 '|' 而非 ',' 或 '\t'？
 *    · 逗号在地址、内容等字段中可能出现（如"北京, 海淀"）
 *    · 制表符在用户粘贴的文本中可能出现
 *    · 管道符 '|' 在正常业务数据中极少出现，作为分隔符更安全
 *
 *  load 函数使用 tail 指针尾插法：
 *    保持文件中的记录顺序与链表中的遍历顺序一致。
 *    如果使用头插法，每次加载后顺序会反转。
 * ============================================================================ */

/**
 * @brief  保存客户链表到文件
 *
 * 遍历客户链表，将每个节点序列化为一行文本写入文件。
 * 文件以 "w" 模式打开（覆盖写），确保每次保存都是完整快照。
 *
 * 文件格式：id|name|region|industry|status|grade|phone|address\n
 * 时间复杂度：O(n)，n 为客户数量
 */
static void save_customers(void)
{
    FILE *fp = fopen(FILE_CUST, "w");
    if (!fp) return;  /* 文件打开失败静默返回（权限不足等情况） */
    Customer *p = g_cust_head;
    while (p) {
        fprintf(fp, "%d|%s|%s|%s|%s|%s|%s|%s\n",
            p->id, p->name, p->region, p->industry,
            p->status, p->grade, p->phone, p->address);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief  从文件加载客户数据到链表
 *
 * 使用 tail 指针尾插法，保证文件中的记录顺序在链表中得以保持。
 * 每读一行就 calloc 一个新节点，用 sscanf 解析各字段。
 *
 * 注意：sscanf 的 %[^|] 格式会读取直到遇到 '|' 或达到缓冲区上限。
 * 最后一个字段用 %[^\n] 读取到行尾，避免换行符混入数据。
 *
 * 时间复杂度：O(n)，n 为文件中的记录数
 */
static void load_customers(void)
{
    FILE *fp = fopen(FILE_CUST, "r");
    if (!fp) return;  /* 文件不存在时静默返回（首次运行场景） */
    Customer *tail = NULL;  /* 尾指针，用于 O(1) 尾插 */
    char line[MAX_LONG * 2];  /* 行缓冲区，足够容纳一行所有字段 */
    while (fgets(line, sizeof(line), fp)) {
        Customer *n = (Customer *)calloc(1, sizeof(Customer));
        if (!n) continue;  /* 内存分配失败跳过该行，不中断加载 */
        /* 按 '|' 分隔解析8个字段 */
        sscanf(line, "%d|%[^|]|%[^|]|%[^|]|%[^|]|%[^|]|%[^|]|%[^\n]",
            &n->id, n->name, n->region, n->industry,
            n->status, n->grade, n->phone, n->address);
        n->next = NULL;
        /* 尾插法：维护 tail 指针，避免每次插入都遍历到末尾 */
        if (!g_cust_head) g_cust_head = n;
        else tail->next = n;
        tail = n;
    }
    fclose(fp);
}

/**
 * @brief  保存联系人链表到文件
 * 文件格式：id|cust_id|name|title|phone|email\n
 */
static void save_contacts(void)
{
    FILE *fp = fopen(FILE_CONT, "w");
    if (!fp) return;
    Contact *p = g_cont_head;
    while (p) {
        fprintf(fp, "%d|%d|%s|%s|%s|%s\n",
            p->id, p->cust_id, p->name, p->title, p->phone, p->email);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief  从文件加载联系人数据到链表
 * 使用 tail 指针尾插法保持记录顺序。
 */
static void load_contacts(void)
{
    FILE *fp = fopen(FILE_CONT, "r");
    if (!fp) return;
    Contact *tail = NULL;
    char line[MAX_LONG];
    while (fgets(line, sizeof(line), fp)) {
        Contact *n = (Contact *)calloc(1, sizeof(Contact));
        if (!n) continue;
        sscanf(line, "%d|%d|%[^|]|%[^|]|%[^|]|%[^\n]",
            &n->id, &n->cust_id, n->name, n->title, n->phone, n->email);
        n->next = NULL;
        if (!g_cont_head) g_cont_head = n;
        else tail->next = n;
        tail = n;
    }
    fclose(fp);
}

/**
 * @brief  保存员工链表到文件
 * 文件格式：id|name|dept|position|phone\n
 */
static void save_employees(void)
{
    FILE *fp = fopen(FILE_EMP, "w");
    if (!fp) return;
    Employee *p = g_emp_head;
    while (p) {
        fprintf(fp, "%d|%s|%s|%s|%s\n",
            p->id, p->name, p->dept, p->position, p->phone);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief  从文件加载员工数据到链表
 * 使用 tail 指针尾插法保持记录顺序。
 */
static void load_employees(void)
{
    FILE *fp = fopen(FILE_EMP, "r");
    if (!fp) return;
    Employee *tail = NULL;
    char line[MAX_LONG];
    while (fgets(line, sizeof(line), fp)) {
        Employee *n = (Employee *)calloc(1, sizeof(Employee));
        if (!n) continue;
        sscanf(line, "%d|%[^|]|%[^|]|%[^|]|%[^\n]",
            &n->id, n->name, n->dept, n->position, n->phone);
        n->next = NULL;
        if (!g_emp_head) g_emp_head = n;
        else tail->next = n;
        tail = n;
    }
    fclose(fp);
}

/**
 * @brief  保存工作日志链表到文件
 * 文件格式：id|emp_id|date|content\n
 */
static void save_logs(void)
{
    FILE *fp = fopen(FILE_LOG, "w");
    if (!fp) return;
    WorkLog *p = g_log_head;
    while (p) {
        fprintf(fp, "%d|%d|%s|%s\n", p->id, p->emp_id, p->date, p->content);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief  从文件加载工作日志到链表
 * 使用 tail 指针尾插法保持记录顺序。
 */
static void load_logs(void)
{
    FILE *fp = fopen(FILE_LOG, "r");
    if (!fp) return;
    WorkLog *tail = NULL;
    char line[MAX_LONG * 2];
    while (fgets(line, sizeof(line), fp)) {
        WorkLog *n = (WorkLog *)calloc(1, sizeof(WorkLog));
        if (!n) continue;
        sscanf(line, "%d|%d|%[^|]|%[^\n]", &n->id, &n->emp_id, n->date, n->content);
        n->next = NULL;
        if (!g_log_head) g_log_head = n;
        else tail->next = n;
        tail = n;
    }
    fclose(fp);
}

/**
 * @brief  保存计划任务链表到文件
 * 文件格式：id|emp_id|title|deadline|status\n
 */
static void save_tasks(void)
{
    FILE *fp = fopen(FILE_TASK, "w");
    if (!fp) return;
    Task *p = g_task_head;
    while (p) {
        fprintf(fp, "%d|%d|%s|%s|%s\n",
            p->id, p->emp_id, p->title, p->deadline, p->status);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief  从文件加载计划任务到链表
 * 使用 tail 指针尾插法保持记录顺序。
 */
static void load_tasks(void)
{
    FILE *fp = fopen(FILE_TASK, "r");
    if (!fp) return;
    Task *tail = NULL;
    char line[MAX_LONG];
    while (fgets(line, sizeof(line), fp)) {
        Task *n = (Task *)calloc(1, sizeof(Task));
        if (!n) continue;
        sscanf(line, "%d|%d|%[^|]|%[^|]|%[^\n]",
            &n->id, &n->emp_id, n->title, n->deadline, n->status);
        n->next = NULL;
        if (!g_task_head) g_task_head = n;
        else tail->next = n;
        tail = n;
    }
    fclose(fp);
}

/**
 * @brief  保存联系记录链表到文件
 * 文件格式：id|emp_id|cust_id|date|method|content\n
 */
static void save_links(void)
{
    FILE *fp = fopen(FILE_LINK, "w");
    if (!fp) return;
    LinkRecord *p = g_link_head;
    while (p) {
        fprintf(fp, "%d|%d|%d|%s|%s|%s\n",
            p->id, p->emp_id, p->cust_id, p->date, p->method, p->content);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief  从文件加载联系记录到链表
 * 使用 tail 指针尾插法保持记录顺序。
 */
static void load_links(void)
{
    FILE *fp = fopen(FILE_LINK, "r");
    if (!fp) return;
    LinkRecord *tail = NULL;
    char line[MAX_LONG * 2];
    while (fgets(line, sizeof(line), fp)) {
        LinkRecord *n = (LinkRecord *)calloc(1, sizeof(LinkRecord));
        if (!n) continue;
        sscanf(line, "%d|%d|%d|%[^|]|%[^|]|%[^\n]",
            &n->id, &n->emp_id, &n->cust_id, n->date, n->method, n->content);
        n->next = NULL;
        if (!g_link_head) g_link_head = n;
        else tail->next = n;
        tail = n;
    }
    fclose(fp);
}

/**
 * @brief  保存投诉链表到文件
 * 文件格式：id|cust_id|date|content|status|result\n
 */
static void save_complaints(void)
{
    FILE *fp = fopen(FILE_COMP, "w");
    if (!fp) return;
    Complaint *p = g_comp_head;
    while (p) {
        fprintf(fp, "%d|%d|%s|%s|%s|%s\n",
            p->id, p->cust_id, p->date, p->content, p->status, p->result);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief  从文件加载投诉数据到链表
 * 使用 tail 指针尾插法保持记录顺序。
 */
static void load_complaints(void)
{
    FILE *fp = fopen(FILE_COMP, "r");
    if (!fp) return;
    Complaint *tail = NULL;
    char line[MAX_LONG * 2];
    while (fgets(line, sizeof(line), fp)) {
        Complaint *n = (Complaint *)calloc(1, sizeof(Complaint));
        if (!n) continue;
        sscanf(line, "%d|%d|%[^|]|%[^|]|%[^|]|%[^\n]",
            &n->id, &n->cust_id, n->date, n->content, n->status, n->result);
        n->next = NULL;
        if (!g_comp_head) g_comp_head = n;
        else tail->next = n;
        tail = n;
    }
    fclose(fp);
}

/**
 * @brief  保存需求链表到文件
 * 文件格式：id|cust_id|date|content|status\n
 */
static void save_requirements(void)
{
    FILE *fp = fopen(FILE_REQ, "w");
    if (!fp) return;
    Requirement *p = g_req_head;
    while (p) {
        fprintf(fp, "%d|%d|%s|%s|%s\n",
            p->id, p->cust_id, p->date, p->content, p->status);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief  从文件加载需求数据到链表
 * 使用 tail 指针尾插法保持记录顺序。
 */
static void load_requirements(void)
{
    FILE *fp = fopen(FILE_REQ, "r");
    if (!fp) return;
    Requirement *tail = NULL;
    char line[MAX_LONG * 2];
    while (fgets(line, sizeof(line), fp)) {
        Requirement *n = (Requirement *)calloc(1, sizeof(Requirement));
        if (!n) continue;
        sscanf(line, "%d|%d|%[^|]|%[^|]|%[^\n]",
            &n->id, &n->cust_id, n->date, n->content, n->status);
        n->next = NULL;
        if (!g_req_head) g_req_head = n;
        else tail->next = n;
        tail = n;
    }
    fclose(fp);
}

/**
 * @brief  保存项目链表到文件
 * 文件格式：id|name|cust_id|date|summary\n
 */
static void save_projects(void)
{
    FILE *fp = fopen(FILE_PROJ, "w");
    if (!fp) return;
    Project *p = g_proj_head;
    while (p) {
        fprintf(fp, "%d|%s|%d|%s|%s\n",
            p->id, p->name, p->cust_id, p->date, p->summary);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief  从文件加载项目数据到链表
 * 使用 tail 指针尾插法保持记录顺序。
 */
static void load_projects(void)
{
    FILE *fp = fopen(FILE_PROJ, "r");
    if (!fp) return;
    Project *tail = NULL;
    char line[MAX_LONG * 2];
    while (fgets(line, sizeof(line), fp)) {
        Project *n = (Project *)calloc(1, sizeof(Project));
        if (!n) continue;
        sscanf(line, "%d|%[^|]|%d|%[^|]|%[^\n]",
            &n->id, n->name, &n->cust_id, n->date, n->summary);
        n->next = NULL;
        if (!g_proj_head) g_proj_head = n;
        else tail->next = n;
        tail = n;
    }
    fclose(fp);
}

/**
 * @brief  保存合同链表到文件
 * 文件格式：id|cust_id|title|sign_date|end_date|amount|status\n
 * 注意：amount 使用 %.2f 格式化为两位小数。
 */
static void save_contracts(void)
{
    FILE *fp = fopen(FILE_CNTR, "w");
    if (!fp) return;
    Contract *p = g_cntr_head;
    while (p) {
        fprintf(fp, "%d|%d|%s|%s|%s|%.2f|%s\n",
            p->id, p->cust_id, p->title, p->sign_date,
            p->end_date, p->amount, p->status);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief  从文件加载合同数据到链表
 * 使用 tail 指针尾插法保持记录顺序。
 * amount 字段使用 %lf 格式说明符读取 double 值。
 */
static void load_contracts(void)
{
    FILE *fp = fopen(FILE_CNTR, "r");
    if (!fp) return;
    Contract *tail = NULL;
    char line[MAX_LONG * 2];
    while (fgets(line, sizeof(line), fp)) {
        Contract *n = (Contract *)calloc(1, sizeof(Contract));
        if (!n) continue;
        sscanf(line, "%d|%d|%[^|]|%[^|]|%[^|]|%lf|%[^\n]",
            &n->id, &n->cust_id, n->title, n->sign_date,
            n->end_date, &n->amount, n->status);
        n->next = NULL;
        if (!g_cntr_head) g_cntr_head = n;
        else tail->next = n;
        tail = n;
    }
    fclose(fp);
}


/* ============================================================================
 *  [M2] 批量读写入口
 *  ─────────────────────────────────────────────────────────────────────────
 *  save_all() 和 load_all() 是持久化层的统一入口。
 *  调用时机：
 *    · load_all() —— 程序启动时，从文件恢复所有链表
 *    · save_all() —— 退出程序时、数据变更后，确保数据持久化
 *  设计考量：每次数据变更都 save 对应的单个文件（而非 save_all），
 *  减少 I/O 开销，只在退出时做一次全量保存作为兜底。
 * ============================================================================ */

/**
 * @brief  批量保存全部数据到文件
 * 按实体类型依次调用10个 save_xxx 函数。
 * 在退出程序时调用，确保所有数据持久化。
 */
static void save_all(void)
{
    save_customers(); save_contacts(); save_employees();
    save_logs(); save_tasks(); save_links();
    save_complaints(); save_requirements();
    save_projects(); save_contracts();
}

/**
 * @brief  批量加载全部数据到内存
 * 程序启动时调用一次，从文件恢复所有链表到内存。
 * 如果某个文件不存在（首次运行），对应的 load 函数会静默跳过。
 */
static void load_all(void)
{
    load_customers(); load_contacts(); load_employees();
    load_logs(); load_tasks(); load_links();
    load_complaints(); load_requirements();
    load_projects(); load_contracts();
}


/* ============================================================================
 *  [M1] 辅助查找与打印函数
 *  ─────────────────────────────────────────────────────────────────────────
 *  提供按 ID 线性查找客户/员工节点的能力，以及表格打印辅助函数。
 *
 *  查找算法：简单线性遍历，时间复杂度 O(n)。
 *  对于课程设计的数据规模（通常 < 1000 条），线性查找完全够用。
 *  生产环境可改用哈希表或平衡树实现 O(1)/O(log n) 查找。
 * ============================================================================ */

/**
 * @brief  按 ID 查找客户节点
 *
 * 线性遍历客户链表，返回第一个 id 匹配的节点。
 * 这是最常用的查找操作，被 customer_query/edit/delete 等多个函数调用。
 *
 * @param[in]  id  客户编号
 * @return     匹配的客户节点指针；未找到返回 NULL
 * @complexity O(n)，n 为客户数量
 */
static Customer *find_customer(int id)
{
    Customer *p = g_cust_head;
    while (p) { if (p->id == id) return p; p = p->next; }
    return NULL;
}

/**
 * @brief  按 ID 查找员工节点
 *
 * @param[in]  id  员工编号
 * @return     匹配的员工节点指针；未找到返回 NULL
 * @complexity O(n)，n 为员工数量
 */
static Employee *find_employee(int id)
{
    Employee *p = g_emp_head;
    while (p) { if (p->id == id) return p; p = p->next; }
    return NULL;
}

/**
 * @brief  打印客户简要信息行（表格数据行）
 * 使用固定宽度对齐，与 print_cust_header() 的表头配合使用。
 *
 * @param[in]  c  要打印的客户节点
 */
static void print_cust_brief(Customer *c)
{
    printf("  | %-4d | %-12s | %-8s | %-8s | %-6s | %-4s |\n",
        c->id, c->name, c->region, c->industry, c->status, c->grade);
}

/**
 * @brief  打印客户列表的表头行
 * 与 print_cust_brief() 配合，构成完整的表格输出。
 */
static void print_cust_header(void)
{
    print_line();
    printf("  | %-4s | %-12s | %-8s | %-8s | %-6s | %-4s |\n",
        "编号", "客户名称", "区域", "行业", "状态", "等级");
    print_line();
}


/* ============================================================================
 *  [M7] 登录系统
 *  ─────────────────────────────────────────────────────────────────────────
 *  简单的用户名/密码认证机制，预设账号 admin/123456。
 *  最多允许3次尝试，超过则程序退出。
 *
 *  安全说明：
 *    这是课程设计级别的认证，生产环境应：
 *    1. 密码应使用哈希存储（如 bcrypt），而非明文比对
 *    2. 应支持多用户角色权限控制
 *    3. 登录失败应有延时防暴力破解
 *    4. 应支持密码修改和找回功能
 * ============================================================================ */

/**
 * @brief  用户登录验证
 *
 * 显示登录界面，读取用户名和密码，与预设值比对。
 * 最多允许3次尝试，成功返回1，全部失败返回0。
 *
 * @return  1 = 登录成功；0 = 登录失败（调用方应退出程序）
 */
static int login(void)
{
    char user[MAX_STR], pass[MAX_STR];
    int attempts;

    for (attempts = 0; attempts < 3; attempts++) {
        /* 绘制登录界面 */
        printf("\n");
        printf("  ╔══════════════════════════════════════════════════════╗\n");
        printf("  ║        客 户 关 系 管 理 系 统 · 登 录             ║\n");
        printf("  ╠══════════════════════════════════════════════════════╣\n");
        printf("  ║  用户名: admin          密码: 123456               ║\n");
        printf("  ╚══════════════════════════════════════════════════════╝\n");

        read_line("  请输入用户名: ", user, MAX_STR);
        read_line("  请输入密  码: ", pass, MAX_STR);

        /* 凭证比对（明文比较，课程设计级别） */
        if (strcmp(user, "admin") == 0 && strcmp(pass, "123456") == 0) {
            printf("\n  [OK] 登录成功！欢迎使用客户关系管理系统！\n");
            return 1;
        }
        printf("\n  [X] 用户名或密码错误，请重试！（剩余%d次机会）\n", 2 - attempts);
    }

    printf("\n  [STOP] 登录失败次数过多，程序退出。\n");
    return 0;
}


/* ============================================================================
 *  [M3] 客户管理模块
 *  ─────────────────────────────────────────────────────────────────────────
 *  包含客户 CRUD（增删改查）操作和联系人管理，共8个功能入口。
 *
 *  设计模式：
 *    · 添加操作 —— 尾插法加入链表 + 立即持久化（单文件保存）
 *    · 查询操作 —— 线性遍历 + 表格格式化输出
 *    · 修改操作 —— "空串跳过"策略（直接回车保留原值）
 *    · 删除操作 —— 二次确认 + 前驱指针跳过 + 释放内存
 *
 *  为什么添加后立即保存单个文件而非 save_all()？
 *    减少 I/O 开销。只保存变更的实体文件，其他文件不需要重写。
 * ============================================================================ */

/**
 * @brief  添加新客户
 *
 * 操作流程：
 *   1. 分配新节点（calloc 自动清零）
 *   2. 自动生成唯一 ID
 *   3. 从终端逐字段读取客户信息
 *   4. 尾插法加入链表
 *   5. 立即持久化到文件
 *
 * 使用 calloc 而非 malloc，是因为 calloc 会将内存清零，
 * 确保所有 char 数组字段初始为空串，避免未初始化内存的未定义行为。
 */
static void customer_add(void)
{
    print_title("添加新客户");
    Customer *n = (Customer *)calloc(1, sizeof(Customer));
    if (!n) { printf("  内存分配失败！\n"); return; }

    n->id = next_cust_id();
    read_line("  客户名称: ", n->name, MAX_STR);
    read_line("  区    域: ", n->region, MAX_STR);
    read_line("  行业类型: ", n->industry, MAX_STR);
    read_line("  客户状态: ", n->status, MAX_STR);
    read_line("  客户等级: ", n->grade, MAX_STR);
    read_line("  联系电话: ", n->phone, MAX_STR);
    read_line("  地    址: ", n->address, MAX_LONG);
    n->next = NULL;

    /*--- 尾插法：遍历到链表末尾，将新节点挂在尾部 ---*/
    if (!g_cust_head) {
        g_cust_head = n;  /* 链表为空，新节点即为头节点 */
    } else {
        Customer *t = g_cust_head;
        while (t->next) t = t->next;  /* 遍历到最后一个节点 */
        t->next = n;                  /* 将新节点挂到尾部 */
    }

    save_customers();  /* 立即持久化，防止意外退出丢失数据 */
    printf("\n  [OK] 客户 [%s] 添加成功！编号: %d\n", n->name, n->id);
}

/**
 * @brief  查询并打印所有客户列表
 *
 * 以表格形式展示客户编号、名称、区域、行业、状态、等级。
 * 表格使用 Unicode 制表符（│─）绘制边框，视觉效果清晰。
 * 如果链表为空则提示"暂无数据"。
 */
static void customer_list(void)
{
    print_title("客户列表");
    if (!g_cust_head) { printf("  暂无客户数据。\n"); return; }

    print_cust_header();
    Customer *p = g_cust_head;
    while (p) { print_cust_brief(p); p = p->next; }
    print_line();
}

/**
 * @brief  按 ID 查询客户详情
 *
 * 输入客户编号后显示完整信息，并联动查询该客户的所有联系人。
 * 联动查询通过遍历联系人链表筛选 cust_id 匹配的记录实现。
 * 这体现了关系型数据在链表结构下的"手动 JOIN"操作。
 */
static void customer_query(void)
{
    print_title("查询客户详情");
    int id = read_int("  请输入客户编号: ");
    Customer *c = find_customer(id);
    if (!c) { printf("  [X] 未找到编号为 %d 的客户。\n", id); return; }

    /*--- 展示客户完整信息 ---*/
    print_line();
    printf("  编    号: %d\n", c->id);
    printf("  客户名称: %s\n", c->name);
    printf("  区    域: %s\n", c->region);
    printf("  行业类型: %s\n", c->industry);
    printf("  客户状态: %s\n", c->status);
    printf("  客户等级: %s\n", c->grade);
    printf("  联系电话: %s\n", c->phone);
    printf("  地    址: %s\n", c->address);
    print_line();

    /*--- 联动查询：遍历联系人链表，筛选 cust_id 匹配的记录 ---*/
    printf("  关联联系人:\n");
    Contact *ct = g_cont_head;
    int found = 0;
    while (ct) {
        if (ct->cust_id == id) {
            printf("    [%d] %s - %s - %s\n", ct->id, ct->name, ct->title, ct->phone);
            found = 1;
        }
        ct = ct->next;
    }
    if (!found) printf("    暂无联系人。\n");
}

/**
 * @brief  修改客户信息
 *
 * 采用"空串跳过"策略：显示当前值后逐字段提示输入新值，
 * 用户直接回车（空串）则保留原值，无需重填所有字段。
 * 这种设计大幅降低了修改操作的交互成本。
 *
 * 为什么不用 scanf 的 %s？
 *   scanf("%s") 遇到空格会截断，且无法区分"用户输入空格"和"用户直接回车"。
 *   fgets + strlen 检查可以精确判断用户是否输入了内容。
 */
static void customer_edit(void)
{
    print_title("修改客户信息");
    int id = read_int("  请输入要修改的客户编号: ");
    Customer *c = find_customer(id);
    if (!c) { printf("  [X] 未找到编号为 %d 的客户。\n", id); return; }

    printf("  当前信息 - 名称:%s 区域:%s 行业:%s 状态:%s 等级:%s\n",
        c->name, c->region, c->industry, c->status, c->grade);
    printf("  （直接回车保留原值）\n");

    char buf[MAX_LONG];
    read_line("  新客户名称: ", buf, MAX_STR);
    if (strlen(buf) > 0) strcpy(c->name, buf);
    read_line("  新区    域: ", buf, MAX_STR);
    if (strlen(buf) > 0) strcpy(c->region, buf);
    read_line("  新行业类型: ", buf, MAX_STR);
    if (strlen(buf) > 0) strcpy(c->industry, buf);
    read_line("  新客户状态: ", buf, MAX_STR);
    if (strlen(buf) > 0) strcpy(c->status, buf);
    read_line("  新客户等级: ", buf, MAX_STR);
    if (strlen(buf) > 0) strcpy(c->grade, buf);
    read_line("  新联系电话: ", buf, MAX_STR);
    if (strlen(buf) > 0) strcpy(c->phone, buf);
    read_line("  新地    址: ", buf, MAX_LONG);
    if (strlen(buf) > 0) strcpy(c->address, buf);

    save_customers();  /* 修改后立即持久化 */
    printf("\n  [OK] 客户信息修改成功！\n");
}

/**
 * @brief  删除客户
 *
 * 操作流程：
 *   1. 按 ID 查找目标节点及其前驱节点
 *   2. 显示客户名称，要求用户二次确认（输入 y/Y）
 *   3. 调整链表指针（头节点特殊处理）
 *   4. 释放节点内存
 *   5. 持久化到文件
 *
 * 为什么要二次确认？
 *   删除操作不可逆（没有回收站机制），误删会导致数据丢失。
 *   二次确认是最简单的防误操作手段。
 *
 * 链表删除的指针调整逻辑：
 *   · 目标是头节点：g_cust_head 直接指向下一个节点
 *   · 目标是中间/尾节点：前驱节点的 next 跳过目标节点
 */
static void customer_delete(void)
{
    print_title("删除客户");
    int id = read_int("  请输入要删除的客户编号: ");

    Customer *p = g_cust_head, *prev = NULL;
    /*--- 查找目标节点及其前驱 ---*/
    while (p && p->id != id) { prev = p; p = p->next; }
    if (!p) { printf("  [X] 未找到编号为 %d 的客户。\n", id); return; }

    printf("  确认删除客户 [%s] ? (y/n): ", p->name);
    char ch[MAX_STR];
    read_line("", ch, MAX_STR);
    if (ch[0] != 'y' && ch[0] != 'Y') { printf("  已取消删除。\n"); return; }

    /*--- 调整链表指针 ---*/
    if (!prev) {
        g_cust_head = p->next;   /* 删除的是头节点 */
    } else {
        prev->next = p->next;    /* 前驱跳过目标节点 */
    }
    free(p);  /* 释放节点内存，防止内存泄漏 */

    save_customers();
    printf("  [OK] 客户删除成功！\n");
}

/**
 * @brief  添加联系人
 *
 * 操作流程：
 *   1. 先展示客户列表供用户参考
 *   2. 输入所属客户编号（需验证存在性，防止添加孤儿联系人）
 *   3. 录入联系人详细信息
 *   4. 尾插法加入链表 + 持久化
 *
 * 外键校验是关键：如果 cust_id 不存在，该联系人就成为"孤儿"，
 * 在 customer_query 的联动查询中永远不会被显示。
 */
static void contact_add(void)
{
    print_title("添加联系人");
    customer_list();  /* 展示客户列表，方便用户确认客户编号 */

    Contact *n = (Contact *)calloc(1, sizeof(Contact));
    if (!n) { printf("  内存分配失败！\n"); return; }

    n->id = next_cont_id();
    n->cust_id = read_int("  所属客户编号: ");

    /*--- 外键校验：确保客户编号有效 ---*/
    if (!find_customer(n->cust_id)) {
        printf("  [X] 客户编号不存在！\n"); free(n); return;
    }

    read_line("  联系人姓名: ", n->name, MAX_STR);
    read_line("  职    务: ", n->title, MAX_STR);
    read_line("  电    话: ", n->phone, MAX_STR);
    read_line("  邮    箱: ", n->email, MAX_STR);
    n->next = NULL;

    /*--- 尾插法加入链表 ---*/
    if (!g_cont_head) g_cont_head = n;
    else { Contact *t = g_cont_head; while (t->next) t = t->next; t->next = n; }

    save_contacts();
    printf("\n  [OK] 联系人 [%s] 添加成功！\n", n->name);
}

/**
 * @brief  查询并打印所有联系人列表
 * 以表格形式展示联系人编号、所属客户、姓名、职务、电话、邮箱。
 */
static void contact_list(void)
{
    print_title("联系人列表");
    if (!g_cont_head) { printf("  暂无联系人数据。\n"); return; }

    print_line();
    printf("  | %-4s | %-4s | %-10s | %-8s | %-12s | %-20s |\n",
        "编号", "客户", "姓名", "职务", "电话", "邮箱");
    print_line();

    Contact *p = g_cont_head;
    while (p) {
        printf("  | %-4d | %-4d | %-10s | %-8s | %-12s | %-20s |\n",
            p->id, p->cust_id, p->name, p->title, p->phone, p->email);
        p = p->next;
    }
    print_line();
}

/**
 * @brief  删除联系人
 *
 * 按 ID 查找联系人并删除。注意：删除联系人不影响关联的客户实体。
 * 这是"级联删除"的简化版——课程设计中不做级联，生产环境应考虑。
 */
static void contact_delete(void)
{
    print_title("删除联系人");
    int id = read_int("  请输入要删除的联系人编号: ");

    Contact *p = g_cont_head, *prev = NULL;
    while (p && p->id != id) { prev = p; p = p->next; }
    if (!p) { printf("  [X] 未找到编号为 %d 的联系人。\n", id); return; }

    if (!prev) g_cont_head = p->next;
    else prev->next = p->next;
    free(p);

    save_contacts();
    printf("  [OK] 联系人删除成功！\n");
}

/**
 * @brief  客户管理子菜单
 *
 * 提供客户 CRUD 和联系人管理的8个操作入口。
 * 使用 do-while 循环实现菜单的持续显示，输入 0 退出。
 * 每次操作后调用 press_any_key() 暂停，避免输出被刷掉。
 */
static void menu_customer(void)
{
    int ch;
    do {
        print_title("客户管理模块");
        printf("    1. 添加客户\n");
        printf("    2. 查询客户列表\n");
        printf("    3. 查询客户详情\n");
        printf("    4. 修改客户信息\n");
        printf("    5. 删除客户\n");
        printf("    6. 添加联系人\n");
        printf("    7. 查看联系人列表\n");
        printf("    8. 删除联系人\n");
        printf("    0. 返回主菜单\n");
        print_line();
        ch = read_int("  请选择操作: ");
        switch (ch) {
            case 1: customer_add();    break;
            case 2: customer_list();   break;
            case 3: customer_query();  break;
            case 4: customer_edit();   break;
            case 5: customer_delete(); break;
            case 6: contact_add();     break;
            case 7: contact_list();    break;
            case 8: contact_delete();  break;
            case 0: break;
            default: printf("  [X] 无效选择！\n");
        }
        if (ch != 0) press_any_key();
    } while (ch != 0);
}


/* ============================================================================
 *  [M4] 员工管理模块
 *  ─────────────────────────────────────────────────────────────────────────
 *  包含员工 CRUD、工作日志、计划任务、联系记录管理，共11个功能入口。
 *
 *  本模块是员工日常工作流的数字化支撑：
 *    · 员工基本信息维护（增删改查）
 *    · 工作日志记录（每日工作内容）
 *    · 计划任务管理（任务分配与状态跟踪）
 *    · 联系记录（员工与客户的沟通历史）
 *
 *  设计考量：
 *    工作日志和计划任务关联到员工（而非客户），是因为这些是内部管理工具。
 *    联系记录同时关联员工和客户，是内外部的桥梁。
 * ============================================================================ */

/**
 * @brief  添加新员工
 * 从终端读取员工信息，尾插法加入链表，立即持久化。
 */
static void employee_add(void)
{
    print_title("添加员工");
    Employee *n = (Employee *)calloc(1, sizeof(Employee));
    if (!n) { printf("  内存分配失败！\n"); return; }

    n->id = next_emp_id();
    read_line("  员工姓名: ", n->name, MAX_STR);
    read_line("  部    门: ", n->dept, MAX_STR);
    read_line("  职    位: ", n->position, MAX_STR);
    read_line("  电    话: ", n->phone, MAX_STR);
    n->next = NULL;

    /*--- 尾插法 ---*/
    if (!g_emp_head) g_emp_head = n;
    else { Employee *t = g_emp_head; while (t->next) t = t->next; t->next = n; }

    save_employees();
    printf("\n  [OK] 员工 [%s] 添加成功！编号: %d\n", n->name, n->id);
}

/**
 * @brief  查询并打印所有员工列表
 * 表格展示员工编号、姓名、部门、职位、电话。
 */
static void employee_list(void)
{
    print_title("员工列表");
    if (!g_emp_head) { printf("  暂无员工数据。\n"); return; }

    print_line();
    printf("  | %-4s | %-10s | %-10s | %-10s | %-12s |\n",
        "编号", "姓名", "部门", "职位", "电话");
    print_line();

    Employee *p = g_emp_head;
    while (p) {
        printf("  | %-4d | %-10s | %-10s | %-10s | %-12s |\n",
            p->id, p->name, p->dept, p->position, p->phone);
        p = p->next;
    }
    print_line();
}

/**
 * @brief  修改员工信息
 * 采用"空串跳过"策略，直接回车保留原值（与 customer_edit 同策略）。
 */
static void employee_edit(void)
{
    print_title("修改员工信息");
    int id = read_int("  请输入员工编号: ");
    Employee *e = find_employee(id);
    if (!e) { printf("  [X] 未找到编号为 %d 的员工。\n", id); return; }

    printf("  当前 - 姓名:%s 部门:%s 职位:%s 电话:%s\n",
        e->name, e->dept, e->position, e->phone);
    printf("  （直接回车保留原值）\n");

    char buf[MAX_STR];
    read_line("  新姓名: ", buf, MAX_STR);
    if (strlen(buf) > 0) strcpy(e->name, buf);
    read_line("  新部门: ", buf, MAX_STR);
    if (strlen(buf) > 0) strcpy(e->dept, buf);
    read_line("  新职位: ", buf, MAX_STR);
    if (strlen(buf) > 0) strcpy(e->position, buf);
    read_line("  新电话: ", buf, MAX_STR);
    if (strlen(buf) > 0) strcpy(e->phone, buf);

    save_employees();
    printf("\n  [OK] 员工信息修改成功！\n");
}

/**
 * @brief  删除员工（需二次确认）
 *
 * 删除员工后，该员工关联的工作日志、计划任务、联系记录
 * 仍然保留在系统中（不会级联删除）。
 * 这是课程设计的简化处理，生产环境应考虑级联删除或软删除。
 */
static void employee_delete(void)
{
    print_title("删除员工");
    int id = read_int("  请输入要删除的员工编号: ");

    Employee *p = g_emp_head, *prev = NULL;
    while (p && p->id != id) { prev = p; p = p->next; }
    if (!p) { printf("  [X] 未找到编号为 %d 的员工。\n", id); return; }

    printf("  确认删除员工 [%s] ? (y/n): ", p->name);
    char ch[MAX_STR];
    read_line("", ch, MAX_STR);
    if (ch[0] != 'y' && ch[0] != 'Y') { printf("  已取消删除。\n"); return; }

    if (!prev) g_emp_head = p->next;
    else prev->next = p->next;
    free(p);

    save_employees();
    printf("  [OK] 员工删除成功！\n");
}

/**
 * @brief  添加工作日志
 *
 * 先展示员工列表供参考，验证员工编号有效性后录入日志。
 * 日志内容使用 MAX_LONG 缓冲区（256字符），支持较长的描述。
 */
static void log_add(void)
{
    print_title("添加工作日志");
    employee_list();  /* 展示员工列表，方便确认编号 */

    WorkLog *n = (WorkLog *)calloc(1, sizeof(WorkLog));
    if (!n) { printf("  内存分配失败！\n"); return; }

    n->id = next_log_id();
    n->emp_id = read_int("  员工编号: ");
    /*--- 外键校验 ---*/
    if (!find_employee(n->emp_id)) {
        printf("  [X] 员工编号不存在！\n"); free(n); return;
    }
    read_line("  日志日期 (YYYY-MM-DD): ", n->date, MAX_STR);
    read_line("  日志内容: ", n->content, MAX_LONG);
    n->next = NULL;

    /*--- 尾插法 ---*/
    if (!g_log_head) g_log_head = n;
    else { WorkLog *t = g_log_head; while (t->next) t = t->next; t->next = n; }

    save_logs();
    printf("\n  [OK] 工作日志添加成功！\n");
}

/**
 * @brief  查看所有工作日志列表
 * 表格展示日志编号、所属员工、日期、内容摘要。
 * 内容截断显示30字符（%-30.30s），防止长文本破坏表格对齐。
 */
static void log_list(void)
{
    print_title("工作日志列表");
    if (!g_log_head) { printf("  暂无日志数据。\n"); return; }

    print_line();
    printf("  | %-4s | %-6s | %-12s | %-30s |\n", "编号", "员工", "日期", "内容");
    print_line();

    WorkLog *p = g_log_head;
    while (p) {
        printf("  | %-4d | %-6d | %-12s | %-30.30s |\n",
            p->id, p->emp_id, p->date, p->content);
        p = p->next;
    }
    print_line();
}

/**
 * @brief  添加计划任务
 *
 * 新建任务默认状态为"待处理"，由系统自动设置。
 * 用户只需输入员工编号、任务标题和截止日期。
 */
static void task_add(void)
{
    print_title("添加计划任务");
    employee_list();

    Task *n = (Task *)calloc(1, sizeof(Task));
    if (!n) { printf("  内存分配失败！\n"); return; }

    n->id = next_task_id();
    n->emp_id = read_int("  员工编号: ");
    if (!find_employee(n->emp_id)) {
        printf("  [X] 员工编号不存在！\n"); free(n); return;
    }
    read_line("  任务标题: ", n->title, MAX_STR);
    read_line("  截止日期 (YYYY-MM-DD): ", n->deadline, MAX_STR);
    strcpy(n->status, "待处理");  /* 新任务初始状态 */
    n->next = NULL;

    /*--- 尾插法 ---*/
    if (!g_task_head) g_task_head = n;
    else { Task *t = g_task_head; while (t->next) t = t->next; t->next = n; }

    save_tasks();
    printf("\n  [OK] 计划任务添加成功！\n");
}

/**
 * @brief  查看所有计划任务列表
 * 表格展示任务编号、负责员工、标题、截止日期、状态。
 */
static void task_list(void)
{
    print_title("计划任务列表");
    if (!g_task_head) { printf("  暂无任务数据。\n"); return; }

    print_line();
    printf("  | %-4s | %-6s | %-16s | %-12s | %-8s |\n",
        "编号", "员工", "标题", "截止日期", "状态");
    print_line();

    Task *p = g_task_head;
    while (p) {
        printf("  | %-4d | %-6d | %-16s | %-12s | %-8s |\n",
            p->id, p->emp_id, p->title, p->deadline, p->status);
        p = p->next;
    }
    print_line();
}

/**
 * @brief  更新计划任务状态
 *
 * 支持三种状态流转：待处理 → 进行中 → 已完成
 * 状态值存储为中文字符串，直接 strcpy 覆盖即可。
 * （注意：本系统不做状态流转的合法性校验，用户可任意跳转状态）
 */
static void task_update(void)
{
    print_title("更新任务状态");
    int id = read_int("  请输入任务编号: ");

    Task *p = g_task_head;
    while (p && p->id != id) p = p->next;
    if (!p) { printf("  [X] 未找到编号为 %d 的任务。\n", id); return; }

    printf("  当前状态: %s\n", p->status);
    printf("  1.待处理  2.进行中  3.已完成\n");
    int s = read_int("  选择新状态: ");
    switch (s) {
        case 1: strcpy(p->status, "待处理"); break;
        case 2: strcpy(p->status, "进行中"); break;
        case 3: strcpy(p->status, "已完成"); break;
        default: printf("  [X] 无效选择！\n"); return;
    }

    save_tasks();
    printf("  [OK] 任务状态更新成功！\n");
}

/**
 * @brief  添加联系记录
 *
 * 记录员工与客户之间的沟通情况。
 * 需要双重验证：员工编号和客户编号都必须有效。
 * 联系记录是 CRM 系统的核心数据之一，用于追踪客户沟通历史。
 */
static void link_add(void)
{
    print_title("添加联系记录");
    employee_list();

    LinkRecord *n = (LinkRecord *)calloc(1, sizeof(LinkRecord));
    if (!n) { printf("  内存分配失败！\n"); return; }

    n->id = next_link_id();
    n->emp_id = read_int("  员工编号: ");
    if (!find_employee(n->emp_id)) {
        printf("  [X] 员工编号不存在！\n"); free(n); return;
    }
    n->cust_id = read_int("  客户编号: ");
    if (!find_customer(n->cust_id)) {
        printf("  [X] 客户编号不存在！\n"); free(n); return;
    }
    read_line("  联系日期 (YYYY-MM-DD): ", n->date, MAX_STR);
    read_line("  联系方式 (电话/拜访/邮件): ", n->method, MAX_STR);
    read_line("  联系内容: ", n->content, MAX_LONG);
    n->next = NULL;

    /*--- 尾插法 ---*/
    if (!g_link_head) g_link_head = n;
    else { LinkRecord *t = g_link_head; while (t->next) t = t->next; t->next = n; }

    save_links();
    printf("\n  [OK] 联系记录添加成功！\n");
}

/**
 * @brief  查看所有联系记录列表
 * 表格展示记录编号、员工、客户、日期、联系方式。
 */
static void link_list(void)
{
    print_title("联系记录列表");
    if (!g_link_head) { printf("  暂无联系记录。\n"); return; }

    print_line();
    printf("  | %-4s | %-6s | %-6s | %-12s | %-8s |\n",
        "编号", "员工", "客户", "日期", "方式");
    print_line();

    LinkRecord *p = g_link_head;
    while (p) {
        printf("  | %-4d | %-6d | %-6d | %-12s | %-8s |\n",
            p->id, p->emp_id, p->cust_id, p->date, p->method);
        p = p->next;
    }
    print_line();
}

/**
 * @brief  员工管理子菜单
 *
 * 提供员工 CRUD、日志、任务、联系记录共11个操作入口。
 * 菜单编号 1-11 对应各项功能，0 返回主菜单。
 */
static void menu_employee(void)
{
    int ch;
    do {
        print_title("员工管理模块");
        printf("    1. 添加员工\n");
        printf("    2. 员工列表\n");
        printf("    3. 修改员工信息\n");
        printf("    4. 删除员工\n");
        printf("    5. 添加工作日志\n");
        printf("    6. 查看工作日志\n");
        printf("    7. 添加计划任务\n");
        printf("    8. 查看计划任务\n");
        printf("    9. 更新任务状态\n");
        printf("   10. 添加联系记录\n");
        printf("   11. 查看联系记录\n");
        printf("    0. 返回主菜单\n");
        print_line();
        ch = read_int("  请选择操作: ");
        switch (ch) {
            case 1:  employee_add();    break;
            case 2:  employee_list();   break;
            case 3:  employee_edit();   break;
            case 4:  employee_delete(); break;
            case 5:  log_add();         break;
            case 6:  log_list();        break;
            case 7:  task_add();        break;
            case 8:  task_list();       break;
            case 9:  task_update();     break;
            case 10: link_add();        break;
            case 11: link_list();       break;
            case 0:  break;
            default: printf("  [X] 无效选择！\n");
        }
        if (ch != 0) press_any_key();
    } while (ch != 0);
}


/* ============================================================================
 *  [M5] 客户服务管理模块
 *  ─────────────────────────────────────────────────────────────────────────
 *  包含投诉处理、需求管理、项目总结、合同管理，共11个功能入口。
 *
 *  本模块覆盖客户服务的全生命周期：
 *    · 投诉管理 —— 客户不满 → 工单创建 → 处理 → 关闭
 *    · 需求管理 —— 客户期望 → 需求录入 → 跟进 → 完成
 *    · 项目总结 —— 项目经验的沉淀和复用
 *    · 合同管理 —— 商业合同的签订、执行、终止
 *
 *  投诉与需求的区别：
 *    投诉是"出了问题需要解决"（负向），状态为二态（待处理/已处理）
 *    需求是"希望增加新功能"（正向），状态为三态（待处理/处理中/已完成）
 * ============================================================================ */

/**
 * @brief  添加用户投诉
 *
 * 新投诉默认状态为"待处理"，处理结果为空串。
 * 投诉处理由 complaint_process() 完成，录入结果后自动标记"已处理"。
 */
static void complaint_add(void)
{
    print_title("添加用户投诉");
    customer_list();  /* 展示客户列表供参考 */

    Complaint *n = (Complaint *)calloc(1, sizeof(Complaint));
    if (!n) { printf("  内存分配失败！\n"); return; }

    n->id = next_comp_id();
    n->cust_id = read_int("  客户编号: ");
    if (!find_customer(n->cust_id)) {
        printf("  [X] 客户编号不存在！\n"); free(n); return;
    }
    read_line("  投诉日期 (YYYY-MM-DD): ", n->date, MAX_STR);
    read_line("  投诉内容: ", n->content, MAX_LONG);
    strcpy(n->status, "待处理");   /* 新投诉初始状态 */
    strcpy(n->result, "");         /* 处理结果暂空 */
    n->next = NULL;

    /*--- 尾插法 ---*/
    if (!g_comp_head) g_comp_head = n;
    else { Complaint *t = g_comp_head; while (t->next) t = t->next; t->next = n; }

    save_complaints();
    printf("\n  [OK] 投诉记录添加成功！\n");
}

/**
 * @brief  查看所有投诉列表
 * 表格展示投诉编号、客户、日期、状态、内容摘要。
 */
static void complaint_list(void)
{
    print_title("用户投诉列表");
    if (!g_comp_head) { printf("  暂无投诉数据。\n"); return; }

    print_line();
    printf("  | %-4s | %-6s | %-12s | %-8s | %-20s |\n",
        "编号", "客户", "日期", "状态", "内容");
    print_line();

    Complaint *p = g_comp_head;
    while (p) {
        printf("  | %-4d | %-6d | %-12s | %-8s | %-20.20s |\n",
            p->id, p->cust_id, p->date, p->status, p->content);
        p = p->next;
    }
    print_line();
}

/**
 * @brief  处理投诉
 *
 * 操作流程：
 *   1. 按 ID 查找投诉记录
 *   2. 显示投诉内容和当前状态
 *   3. 输入处理结果
 *   4. 自动将状态更新为"已处理"
 *   5. 持久化
 *
 * 设计思路：录入结果即表示已处理，简化了状态管理流程。
 */
static void complaint_process(void)
{
    print_title("处理投诉");
    int id = read_int("  请输入投诉编号: ");

    Complaint *p = g_comp_head;
    while (p && p->id != id) p = p->next;
    if (!p) { printf("  [X] 未找到编号为 %d 的投诉。\n", id); return; }

    printf("  投诉内容: %s\n", p->content);
    printf("  当前状态: %s\n", p->status);
    read_line("  处理结果: ", p->result, MAX_LONG);
    strcpy(p->status, "已处理");   /* 录入结果后自动标记已处理 */

    save_complaints();
    printf("  [OK] 投诉处理完成！\n");
}

/**
 * @brief  添加新需求
 *
 * 新需求默认状态为"待处理"。
 * 需求与投诉的核心区别：需求是正向的功能期望，投诉是负向的问题反馈。
 */
static void requirement_add(void)
{
    print_title("添加新需求");
    customer_list();

    Requirement *n = (Requirement *)calloc(1, sizeof(Requirement));
    if (!n) { printf("  内存分配失败！\n"); return; }

    n->id = next_req_id();
    n->cust_id = read_int("  客户编号: ");
    if (!find_customer(n->cust_id)) {
        printf("  [X] 客户编号不存在！\n"); free(n); return;
    }
    read_line("  提出日期 (YYYY-MM-DD): ", n->date, MAX_STR);
    read_line("  需求内容: ", n->content, MAX_LONG);
    strcpy(n->status, "待处理");   /* 新需求初始状态 */
    n->next = NULL;

    /*--- 尾插法 ---*/
    if (!g_req_head) g_req_head = n;
    else { Requirement *t = g_req_head; while (t->next) t = t->next; t->next = n; }

    save_requirements();
    printf("\n  [OK] 需求添加成功！\n");
}

/**
 * @brief  查看所有需求列表
 * 表格展示需求编号、客户、日期、状态、内容摘要。
 */
static void requirement_list(void)
{
    print_title("新需求列表");
    if (!g_req_head) { printf("  暂无需求数据。\n"); return; }

    print_line();
    printf("  | %-4s | %-6s | %-12s | %-8s | %-24s |\n",
        "编号", "客户", "日期", "状态", "内容");
    print_line();

    Requirement *p = g_req_head;
    while (p) {
        printf("  | %-4d | %-6d | %-12s | %-8s | %-24.24s |\n",
            p->id, p->cust_id, p->date, p->status, p->content);
        p = p->next;
    }
    print_line();
}

/**
 * @brief  更新需求状态
 *
 * 支持三种状态：待处理 → 处理中 → 已完成
 * 与任务状态更新逻辑相同，但使用不同的状态值。
 */
static void requirement_update(void)
{
    print_title("更新需求状态");
    int id = read_int("  请输入需求编号: ");

    Requirement *p = g_req_head;
    while (p && p->id != id) p = p->next;
    if (!p) { printf("  [X] 未找到编号为 %d 的需求。\n", id); return; }

    printf("  当前状态: %s\n", p->status);
    printf("  1.待处理  2.处理中  3.已完成\n");
    int s = read_int("  选择新状态: ");
    switch (s) {
        case 1: strcpy(p->status, "待处理"); break;
        case 2: strcpy(p->status, "处理中"); break;
        case 3: strcpy(p->status, "已完成"); break;
        default: printf("  [X] 无效选择！\n"); return;
    }

    save_requirements();
    printf("  [OK] 需求状态更新成功！\n");
}

/**
 * @brief  添加项目总结
 *
 * 记录已完成或进行中的项目信息和经验总结。
 * 项目通过 cust_id 关联客户，便于后续按客户维度查询项目历史。
 */
static void project_add(void)
{
    print_title("添加项目总结");

    Project *n = (Project *)calloc(1, sizeof(Project));
    if (!n) { printf("  内存分配失败！\n"); return; }

    n->id = next_proj_id();
    read_line("  项目名称: ", n->name, MAX_STR);
    n->cust_id = read_int("  关联客户编号: ");
    read_line("  日期 (YYYY-MM-DD): ", n->date, MAX_STR);
    read_line("  项目总结: ", n->summary, MAX_LONG);
    n->next = NULL;

    /*--- 尾插法 ---*/
    if (!g_proj_head) g_proj_head = n;
    else { Project *t = g_proj_head; while (t->next) t = t->next; t->next = n; }

    save_projects();
    printf("\n  [OK] 项目总结添加成功！\n");
}

/**
 * @brief  查看所有项目列表
 * 表格展示项目编号、名称、关联客户、日期。
 */
static void project_list(void)
{
    print_title("实施项目列表");
    if (!g_proj_head) { printf("  暂无项目数据。\n"); return; }

    print_line();
    printf("  | %-4s | %-16s | %-6s | %-12s |\n",
        "编号", "项目名称", "客户", "日期");
    print_line();

    Project *p = g_proj_head;
    while (p) {
        printf("  | %-4d | %-16s | %-6d | %-12s |\n",
            p->id, p->name, p->cust_id, p->date);
        p = p->next;
    }
    print_line();
}

/**
 * @brief  添加合同
 *
 * 新合同默认状态为"执行中"。
 * 合同金额使用 double 类型，通过 read_double() 读取。
 * （注意：生产环境中金额应使用整数分或定点数库避免浮点精度问题）
 */
static void contract_add(void)
{
    print_title("添加合同");
    customer_list();  /* 展示客户列表供参考 */

    Contract *n = (Contract *)calloc(1, sizeof(Contract));
    if (!n) { printf("  内存分配失败！\n"); return; }

    n->id = next_cntr_id();
    n->cust_id = read_int("  客户编号: ");
    if (!find_customer(n->cust_id)) {
        printf("  [X] 客户编号不存在！\n"); free(n); return;
    }
    read_line("  合同标题: ", n->title, MAX_STR);
    read_line("  签订日期 (YYYY-MM-DD): ", n->sign_date, MAX_STR);
    read_line("  到期日期 (YYYY-MM-DD): ", n->end_date, MAX_STR);
    n->amount = read_double("  合同金额: ");
    strcpy(n->status, "执行中");   /* 新合同初始状态 */
    n->next = NULL;

    /*--- 尾插法 ---*/
    if (!g_cntr_head) g_cntr_head = n;
    else { Contract *t = g_cntr_head; while (t->next) t = t->next; t->next = n; }

    save_contracts();
    printf("\n  [OK] 合同添加成功！\n");
}

/**
 * @brief  查看所有合同列表
 * 表格展示合同编号、客户、标题、签订/到期日期、金额、状态。
 * 金额使用 %10.2f 格式，右对齐保留两位小数。
 */
static void contract_list(void)
{
    print_title("合同列表");
    if (!g_cntr_head) { printf("  暂无合同数据。\n"); return; }

    print_line();
    printf("  | %-4s | %-6s | %-14s | %-12s | %-12s | %10s | %-6s |\n",
        "编号", "客户", "标题", "签订日期", "到期日期", "金额", "状态");
    print_line();

    Contract *p = g_cntr_head;
    while (p) {
        printf("  | %-4d | %-6d | %-14s | %-12s | %-12s | %10.2f | %-6s |\n",
            p->id, p->cust_id, p->title, p->sign_date,
            p->end_date, p->amount, p->status);
        p = p->next;
    }
    print_line();
}

/**
 * @brief  更新合同状态
 *
 * 支持三种状态：执行中 → 已完成 → 已终止
 * 合同状态流转比任务/需求更严肃，但在课程设计中不做严格校验。
 */
static void contract_update(void)
{
    print_title("更新合同状态");
    int id = read_int("  请输入合同编号: ");

    Contract *p = g_cntr_head;
    while (p && p->id != id) p = p->next;
    if (!p) { printf("  [X] 未找到编号为 %d 的合同。\n", id); return; }

    printf("  当前状态: %s\n", p->status);
    printf("  1.执行中  2.已完成  3.已终止\n");
    int s = read_int("  选择新状态: ");
    switch (s) {
        case 1: strcpy(p->status, "执行中"); break;
        case 2: strcpy(p->status, "已完成"); break;
        case 3: strcpy(p->status, "已终止"); break;
        default: printf("  [X] 无效选择！\n"); return;
    }

    save_contracts();
    printf("  [OK] 合同状态更新成功！\n");
}

/**
 * @brief  客户服务管理子菜单
 *
 * 提供投诉/需求/项目/合同共11个操作入口。
 * 菜单编号 1-11 对应各项功能，0 返回主菜单。
 */
static void menu_service(void)
{
    int ch;
    do {
        print_title("客户服务管理模块");
        printf("    1. 添加用户投诉\n");
        printf("    2. 查看投诉列表\n");
        printf("    3. 处理投诉\n");
        printf("    4. 添加新需求\n");
        printf("    5. 查看需求列表\n");
        printf("    6. 更新需求状态\n");
        printf("    7. 添加项目总结\n");
        printf("    8. 查看项目列表\n");
        printf("    9. 添加合同\n");
        printf("   10. 查看合同列表\n");
        printf("   11. 更新合同状态\n");
        printf("    0. 返回主菜单\n");
        print_line();
        ch = read_int("  请选择操作: ");
        switch (ch) {
            case 1:  complaint_add();      break;
            case 2:  complaint_list();     break;
            case 3:  complaint_process();  break;
            case 4:  requirement_add();    break;
            case 5:  requirement_list();   break;
            case 6:  requirement_update(); break;
            case 7:  project_add();        break;
            case 8:  project_list();       break;
            case 9:  contract_add();       break;
            case 10: contract_list();      break;
            case 11: contract_update();    break;
            case 0:  break;
            default: printf("  [X] 无效选择！\n");
        }
        if (ch != 0) press_any_key();
    } while (ch != 0);
}


/* ============================================================================
 *  [M6] 测试数据初始化
 *  ─────────────────────────────────────────────────────────────────────────
 *  程序首次运行时（无数据文件且链表为空）自动加载一组示例数据。
 *
 *  设计目的：
 *    1. 便于演示 —— 首次运行即可看到完整功能，无需手动录入
 *    2. 便于测试 —— 覆盖各模块的核心功能路径
 *    3. 数据丰富 —— 包含5个客户、4个联系人、3个员工等，足够演示所有功能
 *
 *  触发条件：has_data() 返回 0（客户链表为空）
 *  注意：init_test_data() 内部会调用 save_all() 持久化，下次启动时
 *  load_all() 会从文件加载，不会再触发初始化。
 * ============================================================================ */

/**
 * @brief  检查是否已有数据
 * 通过检查客户链表头指针是否为 NULL 来判断。
 * 这是一个简化的检查——理论上应该检查所有链表，
 * 但客户是核心实体，有客户数据就认为系统已初始化。
 *
 * @return  1 = 已有数据（链表非空）；0 = 无数据
 */
static int has_data(void)
{
    return g_cust_head != NULL;
}

/**
 * @brief  安全内存分配
 *
 * calloc 的封装，在分配失败时打印错误信息到 stderr。
 * 调用方仍需检查返回值（返回 NULL 时不应继续使用）。
 *
 * @param[in]  count  元素个数
 * @param[in]  size   单个元素大小（字节）
 * @return     分配的内存指针（已清零）；失败返回 NULL
 */
static void *safe_calloc(size_t count, size_t size)
{
    void *p = calloc(count, size);
    if (!p) fprintf(stderr, "  [X] 内存分配失败！\n");
    return p;
}

/**
 * @brief  初始化测试数据
 *
 * 仅在链表为空时执行（has_data() == 0），构造一组覆盖所有实体的示例数据：
 *
 *   客户（5个）：
 *     · 华为技术 — 华南/通信/活跃/A级
 *     · 阿里巴巴 — 华东/互联网/活跃/A级
 *     · 腾讯科技 — 华南/互联网/活跃/A级
 *     · 京东集团 — 华北/电商/潜在/B级
 *     · 字节跳动 — 华北/互联网/活跃/A级
 *
 *   联系人（4个）：华为2个 + 阿里1个 + 腾讯1个
 *   员工（3个）：销售部/技术部/客服部各1人
 *   工作日志（2条）、计划任务（3条）、联系记录（2条）
 *   投诉（2条，1条已处理+1条待处理）、需求（2条）
 *   项目（2个）、合同（3份）
 *
 *  构造方式：手动创建节点 → 串联链表 → 设置全局头指针 → save_all() 持久化
 *  这种"硬编码"方式适合课程设计，生产环境应从配置文件或数据库加载。
 */
static void init_test_data(void)
{
    if (has_data()) return;  /* 已有数据则跳过，避免重复初始化 */

    /* ========== 客户数据（5个） ========== */
    Customer *c1 = (Customer *)safe_calloc(1, sizeof(Customer));
    if (!c1) return;
    c1->id = 1; strcpy(c1->name, "华为技术"); strcpy(c1->region, "华南");
    strcpy(c1->industry, "通信"); strcpy(c1->status, "活跃"); strcpy(c1->grade, "A");
    strcpy(c1->phone, "0755-28780808"); strcpy(c1->address, "深圳市龙岗区华为总部");

    Customer *c2 = (Customer *)safe_calloc(1, sizeof(Customer));
    if (!c2) return;
    c2->id = 2; strcpy(c2->name, "阿里巴巴"); strcpy(c2->region, "华东");
    strcpy(c2->industry, "互联网"); strcpy(c2->status, "活跃"); strcpy(c2->grade, "A");
    strcpy(c2->phone, "0571-85022088"); strcpy(c2->address, "杭州市余杭区阿里园区");

    Customer *c3 = (Customer *)safe_calloc(1, sizeof(Customer));
    if (!c3) return;
    c3->id = 3; strcpy(c3->name, "腾讯科技"); strcpy(c3->region, "华南");
    strcpy(c3->industry, "互联网"); strcpy(c3->status, "活跃"); strcpy(c3->grade, "A");
    strcpy(c3->phone, "0755-86013388"); strcpy(c3->address, "深圳市南山区腾讯大厦");

    Customer *c4 = (Customer *)safe_calloc(1, sizeof(Customer));
    if (!c4) return;
    c4->id = 4; strcpy(c4->name, "京东集团"); strcpy(c4->region, "华北");
    strcpy(c4->industry, "电商"); strcpy(c4->status, "潜在"); strcpy(c4->grade, "B");
    strcpy(c4->phone, "010-89128888"); strcpy(c4->address, "北京市亦庄经济开发区");

    Customer *c5 = (Customer *)safe_calloc(1, sizeof(Customer));
    if (!c5) return;
    c5->id = 5; strcpy(c5->name, "字节跳动"); strcpy(c5->region, "华北");
    strcpy(c5->industry, "互联网"); strcpy(c5->status, "活跃"); strcpy(c5->grade, "A");
    strcpy(c5->phone, "010-57655888"); strcpy(c5->address, "北京市海淀区中航广场");

    /* 手动串联5个客户节点 */
    c1->next = c2; c2->next = c3; c3->next = c4; c4->next = c5; c5->next = NULL;
    g_cust_head = c1;

    /* ========== 联系人数据（4个） ========== */
    Contact *ct1 = (Contact *)safe_calloc(1, sizeof(Contact));
    if (!ct1) return;
    ct1->id = 1; ct1->cust_id = 1; strcpy(ct1->name, "张伟");
    strcpy(ct1->title, "技术总监"); strcpy(ct1->phone, "13800138001");
    strcpy(ct1->email, "zhangwei@huawei.com");

    Contact *ct2 = (Contact *)safe_calloc(1, sizeof(Contact));
    if (!ct2) return;
    ct2->id = 2; ct2->cust_id = 1; strcpy(ct2->name, "李娜");
    strcpy(ct2->title, "采购经理"); strcpy(ct2->phone, "13800138002");
    strcpy(ct2->email, "lina@huawei.com");

    Contact *ct3 = (Contact *)safe_calloc(1, sizeof(Contact));
    if (!ct3) return;
    ct3->id = 3; ct3->cust_id = 2; strcpy(ct3->name, "王强");
    strcpy(ct3->title, "项目经理"); strcpy(ct3->phone, "13900139001");
    strcpy(ct3->email, "wangqiang@alibaba.com");

    Contact *ct4 = (Contact *)safe_calloc(1, sizeof(Contact));
    if (!ct4) return;
    ct4->id = 4; ct4->cust_id = 3; strcpy(ct4->name, "刘洋");
    strcpy(ct4->title, "产品总监"); strcpy(ct4->phone, "13700137001");
    strcpy(ct4->email, "liuyang@tencent.com");

    ct1->next = ct2; ct2->next = ct3; ct3->next = ct4; ct4->next = NULL;
    g_cont_head = ct1;

    /* ========== 员工数据（3个） ========== */
    Employee *e1 = (Employee *)safe_calloc(1, sizeof(Employee));
    if (!e1) return;
    e1->id = 1; strcpy(e1->name, "陈明"); strcpy(e1->dept, "销售部");
    strcpy(e1->position, "销售经理"); strcpy(e1->phone, "13600136001");

    Employee *e2 = (Employee *)safe_calloc(1, sizeof(Employee));
    if (!e2) return;
    e2->id = 2; strcpy(e2->name, "赵丽"); strcpy(e2->dept, "技术部");
    strcpy(e2->position, "技术主管"); strcpy(e2->phone, "13600136002");

    Employee *e3 = (Employee *)safe_calloc(1, sizeof(Employee));
    if (!e3) return;
    e3->id = 3; strcpy(e3->name, "孙磊"); strcpy(e3->dept, "客服部");
    strcpy(e3->position, "客服专员"); strcpy(e3->phone, "13600136003");

    e1->next = e2; e2->next = e3; e3->next = NULL;
    g_emp_head = e1;

    /* ========== 工作日志（2条） ========== */
    WorkLog *wl1 = (WorkLog *)safe_calloc(1, sizeof(WorkLog));
    if (!wl1) return;
    wl1->id = 1; wl1->emp_id = 1; strcpy(wl1->date, "2025-03-10");
    strcpy(wl1->content, "拜访华为技术，讨论新项目需求，达成初步合作意向");

    WorkLog *wl2 = (WorkLog *)safe_calloc(1, sizeof(WorkLog));
    if (!wl2) return;
    wl2->id = 2; wl2->emp_id = 2; strcpy(wl2->date, "2025-03-11");
    strcpy(wl2->content, "完成阿里巴巴项目技术方案评审，修改接口设计文档");

    wl1->next = wl2; wl2->next = NULL;
    g_log_head = wl1;

    /* ========== 计划任务（3条） ========== */
    Task *t1 = (Task *)safe_calloc(1, sizeof(Task));
    if (!t1) return;
    t1->id = 1; t1->emp_id = 1; strcpy(t1->title, "跟进华为项目");
    strcpy(t1->deadline, "2025-04-01"); strcpy(t1->status, "进行中");

    Task *t2 = (Task *)safe_calloc(1, sizeof(Task));
    if (!t2) return;
    t2->id = 2; t2->emp_id = 2; strcpy(t2->title, "阿里方案修改");
    strcpy(t2->deadline, "2025-03-20"); strcpy(t2->status, "已完成");

    Task *t3 = (Task *)safe_calloc(1, sizeof(Task));
    if (!t3) return;
    t3->id = 3; t3->emp_id = 3; strcpy(t3->title, "处理腾讯投诉");
    strcpy(t3->deadline, "2025-03-15"); strcpy(t3->status, "待处理");

    t1->next = t2; t2->next = t3; t3->next = NULL;
    g_task_head = t1;

    /* ========== 联系记录（2条） ========== */
    LinkRecord *lr1 = (LinkRecord *)safe_calloc(1, sizeof(LinkRecord));
    if (!lr1) return;
    lr1->id = 1; lr1->emp_id = 1; lr1->cust_id = 1;
    strcpy(lr1->date, "2025-03-10"); strcpy(lr1->method, "拜访");
    strcpy(lr1->content, "现场拜访华为总部，介绍新产品方案");

    LinkRecord *lr2 = (LinkRecord *)safe_calloc(1, sizeof(LinkRecord));
    if (!lr2) return;
    lr2->id = 2; lr2->emp_id = 1; lr2->cust_id = 2;
    strcpy(lr2->date, "2025-03-12"); strcpy(lr2->method, "电话");
    strcpy(lr2->content, "电话沟通阿里巴巴项目进度，确认需求变更");

    lr1->next = lr2; lr2->next = NULL;
    g_link_head = lr1;

    /* ========== 投诉（2条） ========== */
    Complaint *cp1 = (Complaint *)safe_calloc(1, sizeof(Complaint));
    if (!cp1) return;
    cp1->id = 1; cp1->cust_id = 3; strcpy(cp1->date, "2025-03-08");
    strcpy(cp1->content, "系统响应速度慢，影响业务处理效率");
    strcpy(cp1->status, "已处理"); strcpy(cp1->result, "已优化数据库查询，响应时间降低60%");

    Complaint *cp2 = (Complaint *)safe_calloc(1, sizeof(Complaint));
    if (!cp2) return;
    cp2->id = 2; cp2->cust_id = 4; strcpy(cp2->date, "2025-03-15");
    strcpy(cp2->content, "报表导出功能偶尔报错，数据不完整");
    strcpy(cp2->status, "待处理"); strcpy(cp2->result, "");

    cp1->next = cp2; cp2->next = NULL;
    g_comp_head = cp1;

    /* ========== 需求（2条） ========== */
    Requirement *rq1 = (Requirement *)safe_calloc(1, sizeof(Requirement));
    if (!rq1) return;
    rq1->id = 1; rq1->cust_id = 1; strcpy(rq1->date, "2025-03-05");
    strcpy(rq1->content, "希望增加移动端审批功能，支持iOS和Android");
    strcpy(rq1->status, "处理中");

    Requirement *rq2 = (Requirement *)safe_calloc(1, sizeof(Requirement));
    if (!rq2) return;
    rq2->id = 2; rq2->cust_id = 2; strcpy(rq2->date, "2025-03-12");
    strcpy(rq2->content, "需要支持多语言国际化，首先支持英文");
    strcpy(rq2->status, "待处理");

    rq1->next = rq2; rq2->next = NULL;
    g_req_head = rq1;

    /* ========== 项目（2个） ========== */
    Project *pj1 = (Project *)safe_calloc(1, sizeof(Project));
    if (!pj1) return;
    pj1->id = 1; strcpy(pj1->name, "华为ERP升级项目");
    pj1->cust_id = 1; strcpy(pj1->date, "2025-02-28");
    strcpy(pj1->summary, "项目按时交付，客户满意度高，后续将签订运维合同");

    Project *pj2 = (Project *)safe_calloc(1, sizeof(Project));
    if (!pj2) return;
    pj2->id = 2; strcpy(pj2->name, "阿里数据分析平台");
    pj2->cust_id = 2; strcpy(pj2->date, "2025-03-01");
    strcpy(pj2->summary, "一期功能已完成，进入测试阶段，预计4月上线");

    pj1->next = pj2; pj2->next = NULL;
    g_proj_head = pj1;

    /* ========== 合同（3份） ========== */
    Contract *cn1 = (Contract *)safe_calloc(1, sizeof(Contract));
    if (!cn1) return;
    cn1->id = 1; cn1->cust_id = 1; strcpy(cn1->title, "华为ERP服务合同");
    strcpy(cn1->sign_date, "2025-01-15"); strcpy(cn1->end_date, "2026-01-15");
    cn1->amount = 580000.00; strcpy(cn1->status, "执行中");

    Contract *cn2 = (Contract *)safe_calloc(1, sizeof(Contract));
    if (!cn2) return;
    cn2->id = 2; cn2->cust_id = 2; strcpy(cn2->title, "阿里数据分析合同");
    strcpy(cn2->sign_date, "2025-02-01"); strcpy(cn2->end_date, "2025-08-01");
    cn2->amount = 320000.00; strcpy(cn2->status, "执行中");

    Contract *cn3 = (Contract *)safe_calloc(1, sizeof(Contract));
    if (!cn3) return;
    cn3->id = 3; cn3->cust_id = 3; strcpy(cn3->title, "腾讯云服务合同");
    strcpy(cn3->sign_date, "2024-06-01"); strcpy(cn3->end_date, "2025-06-01");
    cn3->amount = 450000.00; strcpy(cn3->status, "已完成");

    cn1->next = cn2; cn2->next = cn3; cn3->next = NULL;
    g_cntr_head = cn1;

    /*--- 首次初始化后立即持久化到文件 ---*/
    save_all();
    printf("  [*] 测试数据已加载（5个客户、4个联系人、3个员工等）\n");
}


/* ============================================================================
 *  [M7] 主控逻辑 — 主菜单 + 程序入口
 *  ─────────────────────────────────────────────────────────────────────────
 *  程序的顶层控制流程：
 *    1. 创建数据目录
 *    2. 从文件加载已有数据
 *    3. 用户登录验证
 *    4. 首次运行时加载测试数据
 *    5. 进入主菜单循环（按模块分发）
 *    6. 退出时保存全部数据
 *
 *  菜单层级设计：
 *    主菜单 → 3个子菜单（客户/员工/服务） → 各功能操作
 *    这种树形结构清晰地划分了业务域，用户不会迷失在过多选项中。
 * ============================================================================ */

/**
 * @brief  显示系统主菜单
 * 展示三大功能模块和退出选项，等待用户选择。
 */
static void show_main_menu(void)
{
    print_title("某软件公司客户关系管理系统");
    printf("    1. 客户管理模块\n");
    printf("    2. 员工管理模块\n");
    printf("    3. 客户服务管理模块\n");
    printf("    0. 退出系统\n");
    print_line();
}

/**
 * @brief  程序入口（main 函数）
 *
 * 执行流程概述：
 *   Step 1: 创建数据目录 data/（使用 system("mkdir -p data")，幂等操作）
 *   Step 2: 从文件加载已有数据（load_all，首次运行时文件不存在会静默跳过）
 *   Step 3: 用户登录验证（最多3次机会，失败则退出）
 *   Step 4: 首次运行无数据时自动加载测试数据（init_test_data）
 *   Step 5: 进入主菜单循环，按模块分发到子菜单
 *   Step 6: 退出时保存全部数据（save_all），确保数据不丢失
 *
 * @return  0 = 正常退出
 */
int main(void)
{
    /*--- Step 1: 创建数据目录（幂等操作，已存在则忽略） ---*/
    system("mkdir -p data");

    /*--- Step 2: 启动时从文件加载已有数据 ---*/
    load_all();

    /*--- Step 3: 登录验证，失败则退出 ---*/
    if (!login()) return 0;

    /*--- Step 4: 首次运行无数据文件时，加载内嵌测试数据 ---*/
    init_test_data();

    /*--- Step 5: 主菜单循环 ---*/
    int choice;
    do {
        show_main_menu();
        choice = read_int("  请选择模块: ");
        switch (choice) {
            case 1: menu_customer(); break;   /* 客户管理模块 */
            case 2: menu_employee(); break;   /* 员工管理模块 */
            case 3: menu_service();  break;   /* 客户服务管理模块 */
            case 0:
                /*--- Step 6: 退出前确保数据持久化 ---*/
                save_all();
                printf("\n  [BYE] 感谢使用，数据已保存，再见！\n\n");
                break;
            default: printf("  [X] 无效选择！\n");
        }
    } while (choice != 0);

    return 0;
}
