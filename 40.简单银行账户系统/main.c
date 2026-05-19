/**
 * ==================================================================================
 *  ██████╗  █████╗ ███╗   ██╗██╗  ██╗     █████╗  ██████╗ ██████╗██╗   ██╗███╗   ██╗████████╗
 *  ██╔══██╗██╔══██╗████╗  ██║██║ ██╔╝    ██╔══██╗██╔════╝██╔════╝██║   ██║████╗  ██║╚══██╔══╝
 *  ██████╔╝███████║██╔██╗ ██║█████╔╝     ███████║██║     ██║     ██║   ██║██╔██╗ ██║   ██║
 *  ██╔══██╗██╔══██║██║╚██╗██║██╔═██╗     ██╔══██║██║     ██║     ██║   ██║██║╚██╗██║   ██║
 *  ██████╔╝██║  ██║██║ ╚████║██║  ██╗    ██║  ██║╚██████╗╚██████╗╚██████╔╝██║ ╚████║   ██║
 *  ╚═════╝ ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝  ╚═╝    ╚═╝  ╚═╝ ╚═════╝ ╚═════╝ ╚═════╝ ╚═╝  ╚═══╝   ╚═╝
 * ==================================================================================
 *
 *  @项目名称   简单银行账户管理系统 (Simple Bank Account System)
 *  @版本       1.0
 *  @作者       课程设计项目
 *  @日期       2026
 *  @编译器     GCC (C99 标准)
 *
 * ----------------------------------------------------------------------------------
 *  项目概述
 * ----------------------------------------------------------------------------------
 *  本项目实现了一个功能完整的银行账户管理系统，采用"面向对象"的C语言设计范式。
 *  核心设计思想：通过 结构体嵌入（首位成员） + 函数指针（虚函数表） 模拟C++中
 *  的继承与多态机制，在纯C语言环境下实现了优雅的类型分派。
 *
 *  系统支持两种账户类型：
 *    - 借记卡 (DebitCard)：余额即为全部可用资金，异地交易收千分之一手续费
 *    - 信用卡 (CreditCard)：可用额度 = 余额 + 信用额度，刷卡免手续费，ATM取款收费
 *
 * ----------------------------------------------------------------------------------
 *  架构设计
 * ----------------------------------------------------------------------------------
 *
 *   Account (基类/抽象类)
 *   ├── account_no     : 账户号
 *   ├── balance        : 余额
 *   ├── type           : 类型标识
 *   ├── region         : 开卡地区
 *   ├── records[]      : 交易记录数组
 *   ├── record_count   : 记录计数
 *   ├── [虚函数指针]   : deposit / pay / display / get_balance / summary
 *   └── next           : 链表指针
 *        │
 *        ├── DebitCard (继承Account)
 *        │   └── open_area : 开卡地区
 *        │
 *        └── CreditCard (继承Account)
 *            └── credit_limit : 信用额度
 *
 *  通过将Account作为DebitCard/CreditCard的第一个成员（首位嵌入），
 *  使得Account*与DebitCard*或CreditCard*之间的强制类型转换是安全的。
 *  这是C语言中实现"继承"的经典技巧。
 *
 * ----------------------------------------------------------------------------------
 *  模块列表
 * ----------------------------------------------------------------------------------
 *  | 序号 | 模块             | 说明                                |
 *  |------|------------------|-------------------------------------|
 *  |  1   | 常量与宏定义     | 全局配置参数（手续费率、文件名等）   |
 *  |  2   | 数据结构定义     | Account/DebitCard/CreditCard/交易/设备|
 *  |  3   | 工具函数         | 时间获取、地区判断、UI打印、记录管理  |
 *  |  4   | 借记卡虚函数     | 借记卡的存款/支付/查询/汇总实现      |
 *  |  5   | 信用卡虚函数     | 信用卡的存款/支付/查询/汇总实现      |
 *  |  6   | 账户工厂函数     | create_debit / create_credit 构造    |
 *  |  7   | 链表操作         | 账户的增、查                        |
 *  |  8   | 文件持久化       | 二进制文件的保存与加载               |
 *  |  9   | 内嵌测试数据     | 预置ATM/POS设备和测试账户            |
 *  | 10   | 菜单交互         | 主菜单及各功能入口                   |
 *  | 11   | 登录与主函数     | 管理员认证、程序主循环               |
 *
 * ----------------------------------------------------------------------------------
 *  编译方式
 * ----------------------------------------------------------------------------------
 *  gcc -std=c99 -Wall -Wextra -Wpedantic -o bank main.c
 *
 * ==================================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>


/* ======================== 常量定义与宏 ======================== */

/*
 * 系统全局配置常量。
 * 这些宏定义了系统运行时的核心参数，修改它们可以快速调整系统行为，
 * 而无需改动业务逻辑代码。遵循"配置与逻辑分离"的设计原则。
 */

#define MAX_STR         64      /* 字符串缓冲区最大长度，用于地区名、时间戳等短字符串 */
#define MAX_RECORDS     100     /* 每个账户最大交易记录数，超出后新交易将被丢弃 */
#define DATA_FILE       "bank_data.dat"   /* 数据持久化文件名，二进制格式 */
#define FEE_RATE        0.001   /* 异地交易手续费率：千分之一（0.1%） */
#define ADMIN_USER      "admin" /* 管理员登录用户名 */
#define ADMIN_PASS      "123456"/* 管理员登录密码（明文存储，仅作教学演示） */


/* ======================== 枚举类型定义 ======================== */

/*
 * 账户类型枚举 (AccountType)
 *
 * 用整数值区分两种账户类型，同时作为二进制文件持久化时的类型标识。
 * 选择从1开始编号而非0，是为了避免与未初始化的零值混淆，
 * 增强文件数据的可读性和容错性。
 */
enum AccountType {
    TYPE_DEBIT  = 1,    /* 借记卡：余额 = 可用资金 */
    TYPE_CREDIT = 2     /* 信用卡：可用资金 = 余额 + 信用额度 */
};

/*
 * 交易类型枚举 (TransType)
 *
 * 标识每笔交易记录的操作类型。不同账户类型的汇总统计逻辑不同：
 *   - 借记卡：只关心存款(TRANS_DEPOSIT)和支付(TRANS_PAY)
 *   - 信用卡：额外区分刷卡消费(TRANS_PAY)和ATM取款(TRANS_WITHDRAW)
 *
 * 信用卡ATM取款需要单独的TRANS_WITHDRAW类型，因为：
 *   1. 刷卡消费免手续费，ATM取款收千分之一
 *   2. 汇总报表需要分别统计两种操作的金额
 */
enum TransType {
    TRANS_DEPOSIT  = 1, /* 存款/还款：资金流入 */
    TRANS_PAY      = 2, /* 支付/刷卡消费：资金流出 */
    TRANS_WITHDRAW = 3  /* 信用卡ATM取款：资金流出 + 手续费 */
};


/* ======================== 前向声明与函数指针类型 ======================== */

struct Account;                         /* 前向声明：Account结构体在后面定义 */
typedef struct Account Account;         /* 为struct Account创建简洁的类型别名 */

/*
 * 函数指针类型定义 —— 模拟C++的虚函数表(vtable)
 *
 * 设计思路：
 *   在C++中，基类的虚函数通过vtable实现动态分派。在纯C中，我们用结构体
 *   内嵌的函数指针来达到相同效果。每个派生类在"构造函数"中将自己的实现
 *   函数绑定到这些指针上，调用时通过基类指针自动分派到正确的实现。
 *
 * 这种模式的优势：
 *   1. 新增账户类型只需添加新的实现函数和工厂函数，无需修改现有代码
 *   2. 运行时多态，同一接口调用自动适配不同账户类型
 *   3. 符合"开闭原则"——对扩展开放，对修改关闭
 */
typedef void   (*DepositFunc)(Account *self, double amount, const char *region);
typedef int    (*PayFunc)(Account *self, double amount, const char *region, int is_atm);
typedef void   (*DisplayFunc)(const Account *self);
typedef double (*BalanceFunc)(const Account *self);
typedef void   (*SummaryFunc)(const Account *self);


/* ======================== 核心数据结构定义 ======================== */

/*
 * 交易记录结构体 (Transaction)
 *
 * 记录单笔交易的完整信息。以定长数组形式嵌入Account结构体中，
 * 而非使用动态链表，原因如下：
 *   1. 简化内存管理——无需为每笔交易单独malloc/free
 *   2. 提高缓存局部性——数组连续存储，遍历效率高
 *   3. 简化序列化——整个records数组可以一次性fwrite/fread
 *
 * 缺点是每笔交易占用固定空间（约140字节），MAX_RECORDS=100时
 * 每个账户预留约14KB空间，对于课程设计规模完全足够。
 */
typedef struct {
    int     type;               /* 交易类型，取值参见TransType枚举 */
    double  amount;             /* 交易金额（元），正值 */
    double  fee;                /* 手续费（元），无手续费时为0.0 */
    char    region[MAX_STR];    /* 交易发生地区，如"北京"、"上海" */
    char    time_str[MAX_STR];  /* 交易时间字符串，格式 "YYYY-MM-DD HH:MM:SS" */
} Transaction;


/*
 * 账户基类结构体 (Account) —— 模拟抽象类
 *
 * 这是整个系统的核心数据结构。它包含所有账户类型的公共字段，
 * 以及一组函数指针作为"虚函数接口"。
 *
 * 【继承实现原理】
 *   DebitCard和CreditCard结构体必须将Account作为第一个成员。
 *   这样做保证了：
 *     - DebitCard*的首地址 == Account*的首地址
 *     - 可以安全地将(DebitCard*)强制转换为(Account*)，反之亦然
 *   这是C语言中实现"结构体继承"的经典手法，Linux内核中的
 *   list_head、container_of宏也是同样的设计思路。
 *
 * 【链表管理】
 *   所有账户通过next指针串联成单向链表，由全局变量g_account_list
 *   作为链表头。链表操作包括尾部追加（add_account）和按号查找
 *   （find_account），均采用简单的线性遍历实现。
 */
struct Account {
    /* --- 基础属性（所有账户类型共享） --- */
    int         account_no;             /* 账户号，系统自动分配（从1001开始自增） */
    double      balance;                /* 当前余额（元）：借记卡为可用资金，信用卡可为负数 */
    int         type;                   /* 账户类型标识，取值参见AccountType枚举 */
    char        region[MAX_STR];        /* 开卡地区，用于异地交易判定 */
    Transaction records[MAX_RECORDS];   /* 交易记录数组，定长存储，最多MAX_RECORDS条 */
    int         record_count;           /* 当前已记录的交易笔数（0 ~ MAX_RECORDS） */

    /* --- 虚函数表（由派生类的工厂函数绑定） --- */
    DepositFunc deposit;        /* 存款操作：借记卡直接加余额，信用卡视为还款 */
    PayFunc     pay;            /* 支付操作：含余额/额度校验与手续费计算 */
    DisplayFunc display;        /* 显示账户信息：不同账户类型显示不同字段 */
    BalanceFunc get_balance;    /* 获取可用余额：借记卡=balance，信用卡=balance+credit_limit */
    SummaryFunc summary;        /* 交易汇总报表：分类统计并打印交易明细 */

    /* --- 链表指针 --- */
    Account    *next;           /* 指向链表中的下一个账户，末尾为NULL */
};


/*
 * 借记卡结构体 (DebitCard) —— 继承Account基类
 *
 * 借记卡特点：
 *   - 余额即为全部可用资金，不可透支
 *   - 异地交易（开卡地区 ≠ 交易地区）收取金额的千分之一手续费
 *   - 本地交易免手续费
 *
 * 【设计决策】open_area字段
 *   Account基类中已有region字段存储开卡地区，DebitCard又单独保留了
 *   open_area字段。这是一个冗余设计，目的是方便直接通过DebitCard*
 *   快速访问开卡地区，避免每次都做类型转换。在小规模系统中，
 *   这点冗余换取的代码可读性是值得的。
 */
typedef struct {
    Account     base;               /* 基类实例（必须在首位，保证类型转换安全性） */
    char        open_area[MAX_STR]; /* 开卡地区（与base.region冗余，便于快速访问） */
} DebitCard;


/*
 * 信用卡结构体 (CreditCard) —— 继Account基类
 *
 * 信用卡特点：
 *   - 可用额度 = 当前余额 + 信用额度上限（balance可为负数）
 *   - 刷卡消费：无论本地异地，均免手续费
 *   - ATM取款：收取金额的千分之一手续费
 *   - 还款操作：直接增加balance，等同于借记卡的存款
 *
 * 【手续费设计逻辑】
 *   信用卡刷卡消费免手续费是银行业常见做法（商户承担手续费），
 *   但ATM取款属于"预借现金"，银行会收取较高费用。
 *   本系统简化为千分之一费率，实际银行通常为1%~3%。
 */
typedef struct {
    Account     base;               /* 基类实例（必须在首位，保证类型转换安全性） */
    double      credit_limit;       /* 信用额度上限（元），用户开户时设定 */
} CreditCard;


/*
 * ATM机结构体 (ATM)
 *
 * 记录ATM设备的基本信息。在本系统中，ATM设备主要用于：
 *   1. 异地交易判定——通过比较ATM所在地区与账户开卡地区
 *   2. 设备管理功能——查看、添加ATM设备
 *
 * 系统最多支持10台ATM设备（由全局数组g_atms大小决定）。
 */
typedef struct {
    int     id;                 /* ATM编号，唯一标识 */
    char    region[MAX_STR];    /* ATM所在地区，如"北京"、"上海" */
} ATM;


/*
 * 刷卡机（POS机）结构体 (POSMachine)
 *
 * 记录POS终端设备信息。与ATM类似，用于异地交易判定和设备管理。
 * 在实际银行系统中，POS机还涉及商户信息、交易流水等，
 * 本系统作为教学演示进行了简化。
 */
typedef struct {
    int     id;                 /* 刷卡机编号，唯一标识 */
    char    region[MAX_STR];    /* 刷卡机所在地区 */
} POSMachine;


/* ======================== 全局变量 ======================== */

/*
 * 全局状态管理。
 *
 * 使用static修饰限制作用域在本文件内，避免命名冲突和意外修改。
 * 这些变量管理系统的运行时状态，包括：
 *   - 账户链表：所有已开户账户的管理
 *   - 账户号分配器：保证账户号唯一且自增
 *   - 设备数据：ATM和POS终端的信息
 *   - 会话标志：控制每种卡每次会话只能开一张
 */

static Account   *g_account_list = NULL;     /* 账户链表头指针，NULL表示无账户 */
static int        g_next_account_no = 1001;  /* 下一个可分配的账户号（从1001开始） */

static ATM        g_atms[10];               /* ATM设备数组，最多存储10台 */
static POSMachine g_pos[10];                /* POS设备数组，最多存储10台 */
static int        g_atm_count = 0;          /* 当前已注册的ATM设备数量 */
static int        g_pos_count = 0;          /* 当前已注册的POS设备数量 */

/*
 * 会话级开卡限制标志。
 * 每次程序运行（一次会话）中，借记卡和信用卡各只能开一张。
 * 这是课程设计的简化约束，实际银行系统无此限制。
 * 通过save_data/load_data持久化后，这些标志不会被保存，
 * 因此重新运行程序后可以再次开卡。
 */
static int        g_opened_debit  = 0;      /* 本次会话是否已开借记卡（1=已开） */
static int        g_opened_credit = 0;      /* 本次会话是否已开信用卡（1=已开） */


/* ======================== 工具函数 ======================== */

/*
 * get_time_str - 获取当前系统时间的格式化字符串
 *
 * 将当前时间格式化为"YYYY-MM-DD HH:MM:SS"格式，用于交易记录的时间戳。
 * 使用C标准库的localtime获取本地时间，strftime进行格式化。
 *
 * @param[out] buf   输出缓冲区，函数将格式化后的时间字符串写入此缓冲区
 * @param[in]  size  缓冲区大小（字节），建议至少20字节以容纳完整时间字符串
 *
 * @note 使用localtime()返回的是静态内部缓冲区，非线程安全。
 *       如需线程安全版本，可改用localtime_r()（POSIX扩展）。
 */
static void get_time_str(char *buf, int size)
{
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    strftime(buf, size, "%Y-%m-%d %H:%M:%S", tm_info);
}


/*
 * is_same_region - 判断两个地区是否相同（本地/异地判定）
 *
 * 通过字符串比较判断两个地区名称是否一致，用于手续费计算中的
 * "本地/异地"判定逻辑。这是整个手续费系统的基础判断函数。
 *
 * @param[in] r1  地区1名称字符串
 * @param[in] r2  地区2名称字符串
 * @return 1=相同地区（本地交易），0=不同地区（异地交易）
 *
 * @note 地区比较是精确匹配，"北京"和"北京市"会被视为不同地区。
 *       如需模糊匹配，可扩展为包含省市映射表。
 */
static int is_same_region(const char *r1, const char *r2)
{
    return (strcmp(r1, r2) == 0);
}


/*
 * print_line / print_title - UI辅助打印函数
 *
 * 用于在控制台输出格式化的UI分隔线和标题栏，提升界面的可读性和美观度。
 * 使用Unicode制表符(─)和星号(★)装饰，增强视觉层次感。
 *
 * @param[in] title (print_title) 标题文字内容
 */
static void print_line(void)
{
    printf("  ─────────────────────────────────────────────────\n");
}

static void print_title(const char *title)
{
    printf("\n");
    print_line();
    printf("  ★  %s\n", title);
    print_line();
}


/*
 * add_record - 向账户追加一条交易记录
 *
 * 在指定账户的交易记录数组末尾追加一条新记录。记录包含交易类型、
 * 金额、手续费、地区和当前时间戳。
 *
 * 【设计决策】满容量处理策略
 *   当记录数达到MAX_RECORDS上限时，打印警告并丢弃新记录，
 *   而非覆盖旧记录或动态扩容。这样做的原因是：
 *     1. 覆盖旧记录会导致交易历史丢失，影响汇总准确性
 *     2. 动态扩容会增加内存管理复杂度
 *     3. 对于课程设计，100条记录的上限已足够
 *
 * @param[in,out] acc     目标账户指针，记录将追加到该账户的records数组
 * @param[in]     type    交易类型（取值参见TransType枚举）
 * @param[in]     amount  交易金额（元），应为正数
 * @param[in]     fee     手续费（元），无手续费时传入0.0
 * @param[in]     region  交易发生地区的名称字符串
 */
static void add_record(Account *acc, int type, double amount,
                       double fee, const char *region)
{
    if (acc->record_count >= MAX_RECORDS) {
        printf("  ? 交易记录已满！\n");
        return;
    }

    /*--- 填充交易记录字段 ---*/
    Transaction *rec = &acc->records[acc->record_count];
    rec->type   = type;
    rec->amount = amount;
    rec->fee    = fee;
    strncpy(rec->region, region, MAX_STR - 1);
    get_time_str(rec->time_str, MAX_STR);

    acc->record_count++;
}


/* ======================== 借记卡虚函数实现 ======================== */

/*
 * debit_deposit - 借记卡存款实现
 *
 * 直接增加账户余额，无手续费。这是借记卡最基本的操作。
 * 存款操作不受地区限制，任何地区存款均免费。
 *
 * 【算法】
 *   1. 校验金额必须为正数
 *   2. 余额 += 存款金额
 *   3. 追加存款交易记录（手续费为0）
 *   4. 输出操作结果
 *
 * @param[in,out] self    账户指针（运行时实际指向DebitCard结构体）
 * @param[in]     amount  存款金额（元），必须 > 0
 * @param[in]     region  存款所在地区
 */
static void debit_deposit(Account *self, double amount, const char *region)
{
    if (amount <= 0) {
        printf("  ? 存款金额必须大于0！\n");
        return;
    }
    self->balance += amount;
    add_record(self, TRANS_DEPOSIT, amount, 0.0, region);
    printf("  ? 存款成功！存入 %.2f 元，当前余额 %.2f 元\n",
           amount, self->balance);
}


/*
 * debit_pay - 借记卡支付实现（支持刷卡支付和ATM取款）
 *
 * 手续费规则：
 *   - 本地交易（开卡地区 = 交易地区）：免手续费
 *   - 异地交易（开卡地区 ≠ 交易地区）：收取金额 × 千分之一
 *
 * 支付前校验：余额必须 >= 金额 + 手续费，否则拒绝交易。
 *
 * 【算法步骤】
 *   1. 校验金额合法性（必须 > 0）
 *   2. 判断是否为异地交易，计算手续费
 *   3. 检查余额是否充足（金额 + 手续费 <= 余额）
 *   4. 扣减余额（balance -= amount + fee）
 *   5. 追加交易记录
 *   6. 输出交易结果
 *
 * @param[in,out] self    账户指针（运行时实际指向DebitCard结构体）
 * @param[in]     amount  支付金额（元），必须 > 0
 * @param[in]     region  交易发生地区
 * @param[in]     is_atm  操作类型标志：1=ATM取款，0=刷卡支付（影响提示信息）
 * @return 1=支付成功，0=支付失败（金额非法或余额不足）
 */
static int debit_pay(Account *self, double amount,
                     const char *region, int is_atm)
{
    double fee = 0.0;
    const char *op = is_atm ? "取款" : "刷卡支付";

    if (amount <= 0) {
        printf("  ? 支付金额必须大于0！\n");
        return 0;
    }

    /*--- 异地手续费计算 ---*/
    /* 开卡地区与交易地区不同时，按千分之一费率收取手续费 */
    if (!is_same_region(self->region, region)) {
        fee = amount * FEE_RATE;
        printf("  ? 异地%s，手续费 %.2f 元\n", op, fee);
    }

    /*--- 余额充足性校验 ---*/
    /* 必须同时满足：本金 + 手续费 <= 当前余额 */
    if (amount + fee > self->balance) {
        printf("  ? 余额不足！需要 %.2f 元（含手续费），当前余额 %.2f 元\n",
               amount + fee, self->balance);
        return 0;
    }

    /*--- 执行扣款 ---*/
    self->balance -= (amount + fee);
    add_record(self, TRANS_PAY, amount, fee, region);
    printf("  ? %s成功！支付 %.2f 元，手续费 %.2f 元，余额 %.2f 元\n",
           op, amount, fee, self->balance);
    return 1;
}


/*
 * debit_display - 借记卡信息显示
 *
 * 以格式化方式输出借记卡的基本信息，包括类型、账号、余额和开卡地区。
 * 该函数通过函数指针被Account基类的display成员调用，实现多态显示。
 *
 * @param[in] self  账户指针（只读，不修改账户状态）
 */
static void debit_display(const Account *self)
{
    printf("  │ 类型: 借记卡\n");
    printf("  │ 账号: %06d\n", self->account_no);
    printf("  │ 余额: %.2f 元\n", self->balance);
    printf("  │ 开卡地区: %s\n", self->region);
}


/*
 * debit_get_balance - 获取借记卡可用余额
 *
 * 借记卡的可用余额就是当前余额本身，不存在信用额度的概念。
 * 该函数通过虚函数接口被调用，为不同账户类型提供统一的余额查询入口。
 *
 * @param[in] self  账户指针
 * @return 当前余额（元），借记卡余额即全部可用资金
 */
static double debit_get_balance(const Account *self)
{
    return self->balance;
}


/*
 * debit_summary - 借记卡交易汇总报表
 *
 * 遍历账户的所有交易记录，分类统计存款合计、支付合计和手续费合计，
 * 然后逐条打印交易明细。这是借记卡账户的完整财务报表。
 *
 * 【报表内容】
 *   - 账户基本信息（账号、开卡地区、当前余额）
 *   - 逐条交易明细（时间、类型、金额、手续费、地区）
 *   - 汇总统计（存款合计、支付合计、手续费合计）
 *
 * 【算法】
 *   时间复杂度：O(n)，n为交易记录数
 *   空间复杂度：O(1)，仅使用3个累加器变量
 *
 * @param[in] self  账户指针（只读操作）
 */
static void debit_summary(const Account *self)
{
    double total_dep = 0, total_pay = 0, total_fee = 0;
    int i;

    /*--- 报表头部：账户基本信息 ---*/
    print_title("借记卡交易汇总");
    printf("  │ 账号: %06d  开卡地区: %s\n", self->account_no, self->region);
    printf("  │ 当前余额: %.2f 元\n", self->balance);
    print_line();

    /*--- 遍历交易记录：分类统计 + 逐条打印 ---*/
    for (i = 0; i < self->record_count; i++) {
        const Transaction *r = &self->records[i];

        /* 按交易类型累加统计金额 */
        if (r->type == TRANS_DEPOSIT) total_dep += r->amount;
        if (r->type == TRANS_PAY) {
            total_pay += r->amount;
            total_fee += r->fee;
        }

        /* 打印单条交易记录的详细信息 */
        printf("  │ %s  ", r->time_str);
        if (r->type == TRANS_DEPOSIT)
            printf("存款 +%.2f", r->amount);
        else if (r->type == TRANS_PAY)
            printf("支付 -%.2f 手续费 %.2f [%s]", r->amount, r->fee, r->region);
        printf("\n");
    }

    /*--- 报表尾部：汇总统计 ---*/
    print_line();
    printf("  │ 存款合计: %.2f  支付合计: %.2f  手续费合计: %.2f\n",
           total_dep, total_pay, total_fee);
    print_line();
}


/* ======================== 信用卡虚函数实现 ======================== */

/*
 * credit_deposit - 信用卡存款（还款）实现
 *
 * 在信用卡系统中，"存款"操作等同于"还款"——向信用卡账户补充资金。
 * 直接增加余额，无手续费，无地区限制。
 *
 * @param[in,out] self    账户指针（运行时实际指向CreditCard结构体）
 * @param[in]     amount  还款金额（元），必须 > 0
 * @param[in]     region  还款所在地区
 */
static void credit_deposit(Account *self, double amount, const char *region)
{
    if (amount <= 0) {
        printf("  ? 存款金额必须大于0！\n");
        return;
    }
    self->balance += amount;
    add_record(self, TRANS_DEPOSIT, amount, 0.0, region);
    printf("  ? 还款成功！存入 %.2f 元，当前余额 %.2f 元\n",
           amount, self->balance);
}


/*
 * credit_pay - 信用卡支付实现（支持刷卡消费和ATM取款）
 *
 * 手续费规则（与借记卡不同）：
 *   - 刷卡消费：无论本地异地，均免手续费（商户承担）
 *   - ATM取款（预借现金）：收取金额 × 千分之一手续费
 *
 * 额度校验：可用额度 = 当前余额 + 信用额度上限。
 *   注意：balance可以为负数（表示已透支），此时可用额度 = 信用额度 - |balance|
 *
 * 【与借记卡支付的关键区别】
 *   1. 手续费规则不同：借记卡按本地/异地判定，信用卡按操作类型判定
 *   2. 额度计算不同：借记卡只看balance，信用卡看balance + credit_limit
 *   3. 交易记录类型不同：信用卡ATM取款记录为TRANS_WITHDRAW而非TRANS_PAY
 *
 * @param[in,out] self    账户指针（运行时实际指向CreditCard结构体）
 * @param[in]     amount  支付金额（元），必须 > 0
 * @param[in]     region  交易发生地区
 * @param[in]     is_atm  操作类型标志：1=ATM取款（收费），0=刷卡消费（免费）
 * @return 1=支付成功，0=支付失败（金额非法或额度不足）
 */
static int credit_pay(Account *self, double amount,
                      const char *region, int is_atm)
{
    /*--- 向下转型为CreditCard*以访问credit_limit字段 ---*/
    CreditCard *cc = (CreditCard *)self;
    double fee = 0.0;

    if (amount <= 0) {
        printf("  ? 支付金额必须大于0！\n");
        return 0;
    }

    /*--- 信用卡手续费计算 ---*/
    /* 与借记卡不同：刷卡免费，ATM取款收费（千分之一） */
    if (is_atm) {
        fee = amount * FEE_RATE;
        printf("  ? 信用卡取款，手续费 %.2f 元\n", fee);
    } else {
        printf("  ? 信用卡刷卡，免手续费\n");
    }

    /*--- 可用额度校验 ---*/
    /* 可用额度 = 当前余额（可为负） + 信用额度上限 */
    if (amount + fee > self->balance + cc->credit_limit) {
        printf("  ? 额度不足！需要 %.2f 元，可用额度 %.2f 元\n",
               amount + fee, self->balance + cc->credit_limit);
        return 0;
    }

    /*--- 执行扣款 ---*/
    self->balance -= (amount + fee);

    /* 根据操作类型选择不同的交易记录类型，便于汇总时区分统计 */
    int ttype = is_atm ? TRANS_WITHDRAW : TRANS_PAY;
    add_record(self, ttype, amount, fee, region);
    printf("  ? 信用卡%s成功！%.2f 元，手续费 %.2f 元，余额 %.2f 元\n",
           is_atm ? "取款" : "刷卡", amount, fee, self->balance);
    return 1;
}


/*
 * credit_display - 信用卡信息显示
 *
 * 除基本信息外，额外显示信用额度和可用额度（余额 + 信用额度），
 * 帮助用户直观了解信用卡的使用状况。
 *
 * @param[in] self  账户指针（只读）
 */
static void credit_display(const Account *self)
{
    CreditCard *cc = (CreditCard *)self;
    printf("  │ 类型: 信用卡\n");
    printf("  │ 账号: %06d\n", self->account_no);
    printf("  │ 余额: %.2f 元\n", self->balance);
    printf("  │ 信用额度: %.2f 元\n", cc->credit_limit);
    printf("  │ 可用额度: %.2f 元\n", self->balance + cc->credit_limit);
    printf("  │ 开卡地区: %s\n", self->region);
}


/*
 * credit_get_balance - 获取信用卡可用额度
 *
 * 信用卡的"可用余额"与借记卡不同，它等于当前余额加上信用额度上限。
 * 当balance为负数时（已透支），可用额度 = 信用额度 - 已透支金额。
 *
 * @param[in] self  账户指针
 * @return 可用额度（元），可能为负数（极端超额情况）
 */
static double credit_get_balance(const Account *self)
{
    CreditCard *cc = (CreditCard *)self;
    return self->balance + cc->credit_limit;
}


/*
 * credit_summary - 信用卡交易汇总报表
 *
 * 比借记卡汇总更复杂，需要区分三种交易类型：
 *   - 还款 (TRANS_DEPOSIT)：资金流入
 *   - 刷卡消费 (TRANS_PAY)：资金流出，免手续费
 *   - ATM取款 (TRANS_WITHDRAW)：资金流出 + 手续费
 *
 * 【报表内容】
 *   - 账户基本信息（账号、开卡地区、余额、信用额度、可用额度）
 *   - 逐条交易明细（时间、类型、金额、手续费、地区）
 *   - 汇总统计（还款合计、刷卡合计、取款合计、手续费合计）
 *
 * @param[in] self  账户指针（只读操作）
 */
static void credit_summary(const Account *self)
{
    CreditCard *cc = (CreditCard *)self;
    double total_dep = 0, total_pay = 0, total_wd = 0, total_fee = 0;
    int i;

    /*--- 报表头部：信用卡特有信息（含信用额度） ---*/
    print_title("信用卡交易汇总");
    printf("  │ 账号: %06d  开卡地区: %s\n", self->account_no, self->region);
    printf("  │ 余额: %.2f  信用额度: %.2f  可用: %.2f\n",
           self->balance, cc->credit_limit, self->balance + cc->credit_limit);
    print_line();

    /*--- 遍历交易记录：三种类型分别统计 ---*/
    for (i = 0; i < self->record_count; i++) {
        const Transaction *r = &self->records[i];

        /* 分类累加统计 */
        if (r->type == TRANS_DEPOSIT)  total_dep += r->amount;
        if (r->type == TRANS_PAY)      total_pay += r->amount;
        if (r->type == TRANS_WITHDRAW) {
            total_wd  += r->amount;
            total_fee += r->fee;
        }

        /* 打印单条交易记录 */
        printf("  │ %s  ", r->time_str);
        if (r->type == TRANS_DEPOSIT)
            printf("还款 +%.2f", r->amount);
        else if (r->type == TRANS_PAY)
            printf("刷卡 -%.2f [%s]", r->amount, r->region);
        else if (r->type == TRANS_WITHDRAW)
            printf("取款 -%.2f 手续费 %.2f [%s]", r->amount, r->fee, r->region);
        printf("\n");
    }

    /*--- 报表尾部：四维度汇总 ---*/
    print_line();
    printf("  │ 还款合计: %.2f  刷卡合计: %.2f  取款合计: %.2f  手续费: %.2f\n",
           total_dep, total_pay, total_wd, total_fee);
    print_line();
}


/* ======================== 账户工厂函数（模拟构造函数） ======================== */

/*
 * create_debit - 创建借记卡账户（工厂函数）
 *
 * 这是借记卡的"构造函数"，完成以下工作：
 *   1. 分配DebitCard结构体内存（使用calloc自动清零）
 *   2. 初始化基类字段（账号、余额、类型、地区）
 *   3. 绑定借记卡专用的虚函数表（关键步骤！）
 *   4. 返回基类Account*指针（向上转型）
 *
 * 【为什么使用calloc而非malloc】
 *   calloc会将分配的内存全部清零，确保所有字段的初始值为0/NULL，
 *   避免未初始化内存导致的未定义行为。虽然calloc略慢于malloc，
 *   但对于初始化整个结构体来说，安全性的收益远大于性能的损耗。
 *
 * @param[in] no      账户号，由g_next_account_no分配
 * @param[in] region  开卡地区名称
 * @return Account* 基类指针，可安全转换回DebitCard*；内存分配失败返回NULL
 */
static Account *create_debit(int no, const char *region)
{
    DebitCard *dc = (DebitCard *)calloc(1, sizeof(DebitCard));
    if (!dc) return NULL;

    /*--- 初始化基类字段 ---*/
    dc->base.account_no = no;
    dc->base.balance    = 0.0;
    dc->base.type       = TYPE_DEBIT;
    strncpy(dc->base.region, region, MAX_STR - 1);

    /*--- 初始化派生类特有字段 ---*/
    strncpy(dc->open_area, region, MAX_STR - 1);

    /*
     * 【核心】绑定虚函数表 —— 这是实现多态的关键步骤
     * 将每个函数指针指向借记卡的具体实现函数。
     * 之后通过Account*调用deposit/pay等函数时，
     * 会自动分派到debit_deposit/debit_pay等实现。
     */
    dc->base.deposit     = debit_deposit;
    dc->base.pay         = debit_pay;
    dc->base.display     = debit_display;
    dc->base.get_balance = debit_get_balance;
    dc->base.summary     = debit_summary;
    dc->base.next        = NULL;

    return (Account *)dc;  /* 向上转型：DebitCard* → Account* */
}


/*
 * create_credit - 创建信用卡账户（工厂函数）
 *
 * 信用卡的"构造函数"，与create_debit类似，但额外初始化信用额度字段，
 * 并绑定信用卡专用的虚函数实现。
 *
 * @param[in] no      账户号
 * @param[in] region  开卡地区名称
 * @param[in] limit   信用额度上限（元），必须 > 0
 * @return Account* 基类指针；内存分配失败返回NULL
 */
static Account *create_credit(int no, const char *region, double limit)
{
    CreditCard *cc = (CreditCard *)calloc(1, sizeof(CreditCard));
    if (!cc) return NULL;

    /*--- 初始化基类字段 ---*/
    cc->base.account_no = no;
    cc->base.balance    = 0.0;
    cc->base.type       = TYPE_CREDIT;
    strncpy(cc->base.region, region, MAX_STR - 1);

    /*--- 初始化信用卡特有字段 ---*/
    cc->credit_limit    = limit;

    /*--- 绑定信用卡虚函数表 ---*/
    cc->base.deposit     = credit_deposit;
    cc->base.pay         = credit_pay;
    cc->base.display     = credit_display;
    cc->base.get_balance = credit_get_balance;
    cc->base.summary     = credit_summary;
    cc->base.next        = NULL;

    return (Account *)cc;  /* 向上转型：CreditCard* → Account* */
}


/* ======================== 链表操作 ======================== */

/*
 * add_account - 将账户添加到全局链表尾部
 *
 * 采用尾部追加策略，保证链表中账户的顺序与开户顺序一致。
 * 时间复杂度：O(n)，n为当前链表长度。
 *
 * @param[in,out] acc  待添加的账户指针，其next字段会被设为NULL
 */
static void add_account(Account *acc)
{
    if (!g_account_list) {
        /* 链表为空，新账户直接成为头节点 */
        g_account_list = acc;
        return;
    }

    /*--- 遍历到链表末尾，将新账户挂在尾部 ---*/
    Account *p = g_account_list;
    while (p->next) p = p->next;
    p->next = acc;
}


/*
 * find_account - 按账户号查找账户
 *
 * 线性遍历全局账户链表，匹配account_no字段。
 * 这是系统中使用最频繁的查找操作（几乎所有业务操作都需要先查找账户）。
 *
 * 【性能分析】
 *   时间复杂度：O(n)，n为账户总数
 *   空间复杂度：O(1)
 *
 *   对于课程设计规模（通常 < 100个账户），线性查找完全足够。
 *   如需优化，可改用哈希表或平衡二叉树，将查找降至O(1)或O(log n)。
 *
 * @param[in] no  要查找的账户号
 * @return 匹配的Account*指针，未找到返回NULL
 */
static Account *find_account(int no)
{
    Account *p = g_account_list;
    while (p) {
        if (p->account_no == no) return p;
        p = p->next;
    }
    return NULL;
}


/* ======================== 文件持久化 ======================== */

/*
 * save_data - 将全部账户数据保存到二进制文件
 *
 * 按以下顺序将系统状态序列化到磁盘：
 *   [1] 全局计数器：g_next_account_no、g_atm_count、g_pos_count
 *   [2] 设备数据：ATM数组、POS数组
 *   [3] 账户总数
 *   [4] 各账户数据（逐个序列化）：
 *       - 基础字段：account_no, balance, type, region, record_count
 *       - 交易记录：records数组（按record_count写入实际数量）
 *       - 信用卡特有：credit_limit（仅当type == TYPE_CREDIT时写入）
 *
 * 【文件格式】
 *   采用二进制格式（fwrite直接写入），优点是速度快、文件小，
 *   缺点是跨平台兼容性差（不同平台的struct大小可能不同）。
 *   对于课程设计的单机使用场景，这是合理的选择。
 *
 * 【设计权衡】
 *   信用卡的credit_limit字段采用"条件写入"策略——只在账户类型为
 *   信用卡时才写入。这节省了借记卡的存储空间，但增加了读取时的
 *   类型判断逻辑。对于少量数据的场景，这种权衡是可接受的。
 */
static void save_data(void)
{
    FILE *fp = fopen(DATA_FILE, "wb");
    if (!fp) {
        printf("  ? 保存数据失败！\n");
        return;
    }

    /*--- 写入全局状态 ---*/
    fwrite(&g_next_account_no, sizeof(int), 1, fp);
    fwrite(&g_atm_count, sizeof(int), 1, fp);
    fwrite(&g_pos_count, sizeof(int), 1, fp);
    fwrite(g_atms, sizeof(ATM), g_atm_count, fp);
    fwrite(g_pos, sizeof(POSMachine), g_pos_count, fp);

    /*--- 统计链表中的账户总数 ---*/
    int count = 0;
    Account *p = g_account_list;
    while (p) { count++; p = p->next; }
    fwrite(&count, sizeof(int), 1, fp);

    /*--- 逐个序列化账户数据 ---*/
    p = g_account_list;
    while (p) {
        fwrite(&p->account_no, sizeof(int), 1, fp);
        fwrite(&p->balance, sizeof(double), 1, fp);
        fwrite(&p->type, sizeof(int), 1, fp);
        fwrite(p->region, sizeof(char), MAX_STR, fp);
        fwrite(&p->record_count, sizeof(int), 1, fp);
        fwrite(p->records, sizeof(Transaction), p->record_count, fp);

        /* 信用卡需要额外持久化信用额度字段 */
        if (p->type == TYPE_CREDIT) {
            CreditCard *cc = (CreditCard *)p;
            fwrite(&cc->credit_limit, sizeof(double), 1, fp);
        }
        p = p->next;
    }

    fclose(fp);
    printf("  ? 数据已保存到 %s\n", DATA_FILE);
}


/*
 * load_data - 从二进制文件加载账户数据
 *
 * 按save_data()的保存顺序进行反序列化。加载流程：
 *   1. 读取全局计数器和设备数据
 *   2. 读取账户总数
 *   3. 逐个读取账户数据：
 *      a. 读取基础字段到局部变量
 *      b. 读取交易记录到临时缓冲区tmp_recs
 *      c. 根据type调用对应的工厂函数创建账户对象
 *      d. 将读取的数据拷贝到新创建的账户对象中
 *      e. 将账户加入全局链表
 *
 * 【关键设计：先读后建】
 *   交易记录先读入临时缓冲区tmp_recs，而非直接读入Account对象，
 *   因为此时Account对象尚未创建。创建对象后再用memcpy将记录拷贝过去。
 *   这种"先读后建"的策略避免了在读取过程中需要维护复杂的对象状态。
 *
 * @note 如果文件不存在（首次运行），打印提示信息并返回，
 *       由main函数检测g_account_list是否为空来决定是否创建测试数据。
 */
static void load_data(void)
{
    FILE *fp = fopen(DATA_FILE, "rb");
    if (!fp) {
        printf("  ? 未找到数据文件，将使用内置测试数据\n");
        return;
    }

    /*--- 读取全局状态 ---*/
    fread(&g_next_account_no, sizeof(int), 1, fp);
    fread(&g_atm_count, sizeof(int), 1, fp);
    fread(&g_pos_count, sizeof(int), 1, fp);
    fread(g_atms, sizeof(ATM), g_atm_count, fp);
    fread(g_pos, sizeof(POSMachine), g_pos_count, fp);

    /*--- 读取账户总数 ---*/
    int count = 0;
    fread(&count, sizeof(int), 1, fp);

    /*--- 逐个反序列化账户 ---*/
    int i;
    for (i = 0; i < count; i++) {
        int no, type, rc;
        double bal;
        char region[MAX_STR];

        /* 按保存顺序读取基础字段 */
        fread(&no, sizeof(int), 1, fp);
        fread(&bal, sizeof(double), 1, fp);
        fread(&type, sizeof(int), 1, fp);
        fread(region, sizeof(char), MAX_STR, fp);
        fread(&rc, sizeof(int), 1, fp);

        /* 交易记录先读入临时缓冲区（账户对象此时还未创建） */
        Transaction tmp_recs[MAX_RECORDS];
        fread(tmp_recs, sizeof(Transaction), rc, fp);

        /* 根据账户类型调用对应的工厂函数 */
        Account *acc = NULL;
        if (type == TYPE_DEBIT) {
            acc = create_debit(no, region);
        } else {
            /* 信用卡需要额外读取信用额度字段 */
            double limit = 0.0;
            fread(&limit, sizeof(double), 1, fp);
            acc = create_credit(no, region, limit);
        }

        /* 将读取的数据写入新创建的账户对象 */
        if (acc) {
            acc->balance = bal;
            acc->record_count = rc;
            memcpy(acc->records, tmp_recs, sizeof(Transaction) * rc);
            add_account(acc);
        }
    }

    fclose(fp);
    printf("  ? 从 %s 加载了 %d 个账户\n", DATA_FILE, count);
}


/* ======================== 内嵌测试数据 ======================== */

/*
 * init_test_devices - 初始化测试用ATM和POS设备
 *
 * 预置3台ATM和3台POS终端，分别位于北京、上海、广州三个城市。
 * 这些设备用于演示异地交易手续费的计算逻辑。
 *
 * 设备分布：
 *   ATM#1 / POS#1 → 北京
 *   ATM#2 / POS#2 → 上海
 *   ATM#3 / POS#3 → 广州
 */
static void init_test_devices(void)
{
    /*--- 初始化ATM设备（3台，分布在三个城市） ---*/
    g_atm_count = 3;
    g_atms[0].id = 1; strncpy(g_atms[0].region, "北京", MAX_STR - 1);
    g_atms[1].id = 2; strncpy(g_atms[1].region, "上海", MAX_STR - 1);
    g_atms[2].id = 3; strncpy(g_atms[2].region, "广州", MAX_STR - 1);

    /*--- 初始化POS设备（3台，分布在三个城市） ---*/
    g_pos_count = 3;
    g_pos[0].id = 1; strncpy(g_pos[0].region, "北京", MAX_STR - 1);
    g_pos[1].id = 2; strncpy(g_pos[1].region, "上海", MAX_STR - 1);
    g_pos[2].id = 3; strncpy(g_pos[2].region, "广州", MAX_STR - 1);
}


/*
 * create_test_accounts - 创建内置测试账户
 *
 * 创建3个测试账户用于系统演示：
 *   [1] 借记卡 #1001（北京，初始余额 10000 元）
 *   [2] 借记卡 #1002（上海，初始余额 5000 元）
 *   [3] 信用卡 #1003（北京，信用额度 50000 元，初始余额 0 元）
 *
 * 每个测试账户都预置了一条初始存款交易记录（借记卡），
 * 确保首次运行时交易汇总功能有数据可展示。
 *
 * 该函数在以下情况被调用：
 *   - 首次运行（无bank_data.dat文件）
 *   - 数据文件损坏或为空
 */
static void create_test_accounts(void)
{
    Account *a1 = create_debit(1001, "北京");
    Account *a2 = create_debit(1002, "上海");
    Account *a3 = create_credit(1003, "北京", 50000.0);

    /*--- 初始化借记卡 #1001：北京，余额 10000 ---*/
    if (a1) {
        a1->balance = 10000.0;
        add_record(a1, TRANS_DEPOSIT, 10000.0, 0.0, "北京");
        add_account(a1);
    }

    /*--- 初始化借记卡 #1002：上海，余额 5000 ---*/
    if (a2) {
        a2->balance = 5000.0;
        add_record(a2, TRANS_DEPOSIT, 5000.0, 0.0, "上海");
        add_account(a2);
    }

    /*--- 初始化信用卡 #1003：北京，额度 50000，余额 0 ---*/
    if (a3) {
        a3->balance = 0.0;
        add_account(a3);
    }

    /* 更新全局账户号分配器，避免与测试账户冲突 */
    g_next_account_no = 1004;
    printf("  ? 已创建3个测试账户（借记卡1001/1002，信用卡1003）\n");
}


/* ======================== 菜单功能实现 ======================== */

/*
 * show_menu - 显示主菜单
 *
 * 打印系统所有可用功能选项。菜单设计为编号列表，
 * 用户输入对应编号即可执行相应功能。
 */
static void show_menu(void)
{
    print_title("银行账户管理系统 - 主菜单");
    printf("  │  1. 开借记卡          2. 开信用卡\n");
    printf("  │  3. 借记卡存款        4. 借记卡支付（刷卡/ATM）\n");
    printf("  │  5. 信用卡支付（刷卡/取款）\n");
    printf("  │  6. 查询余额          7. 交易记录汇总\n");
    printf("  │  8. 查看所有账户      9. ATM机管理\n");
    printf("  │ 10. 刷卡机管理       11. 保存数据\n");
    printf("  │  0. 退出系统\n");
    print_line();
    printf("  请输入选项: ");
}


/*
 * do_open_debit - 开借记卡操作
 *
 * 交互式引导用户完成借记卡开户。会话级限制：每次运行只能开一张借记卡。
 * 开户成功后自动分配账户号并加入全局链表。
 */
static void do_open_debit(void)
{
    if (g_opened_debit) {
        printf("  ? 本次操作已开过借记卡，不能重复开卡！\n");
        return;
    }

    char region[MAX_STR];
    printf("  请输入开卡地区: ");
    scanf("%s", region);

    Account *acc = create_debit(g_next_account_no, region);
    if (!acc) {
        printf("  ? 开卡失败！内存分配错误\n");
        return;
    }
    add_account(acc);
    g_opened_debit = 1;  /* 设置会话级开卡标志 */

    printf("  ? 借记卡开户成功！\n");
    printf("  │ 账号: %06d\n", acc->account_no);
    printf("  │ 开卡地区: %s\n", region);
    g_next_account_no++;  /* 递增账户号分配器 */
}


/*
 * do_open_credit - 开信用卡操作
 *
 * 交互式引导用户完成信用卡开户。需要额外输入信用额度。
 * 会话级限制：每次运行只能开一张信用卡。
 */
static void do_open_credit(void)
{
    if (g_opened_credit) {
        printf("  ? 本次操作已开过信用卡，不能重复开卡！\n");
        return;
    }

    char region[MAX_STR];
    double limit;

    printf("  请输入开卡地区: ");
    scanf("%s", region);
    printf("  请输入信用额度: ");
    scanf("%lf", &limit);

    if (limit <= 0) {
        printf("  ? 信用额度必须大于0！\n");
        return;
    }

    Account *acc = create_credit(g_next_account_no, region, limit);
    if (!acc) {
        printf("  ? 开卡失败！内存分配错误\n");
        return;
    }
    add_account(acc);
    g_opened_credit = 1;  /* 设置会话级开卡标志 */

    printf("  ? 信用卡开户成功！\n");
    printf("  │ 账号: %06d\n", acc->account_no);
    printf("  │ 信用额度: %.2f 元\n", limit);
    printf("  │ 开卡地区: %s\n", region);
    g_next_account_no++;
}


/*
 * do_debit_deposit - 借记卡存款操作入口
 *
 * 交互式输入账号、金额、地区，通过虚函数指针调用借记卡存款实现。
 * 这是"多态调用"的典型示例：acc->deposit()会自动分派到debit_deposit()。
 */
static void do_debit_deposit(void)
{
    int no;
    double amount;
    char region[MAX_STR];

    printf("  请输入借记卡账号: ");
    scanf("%d", &no);
    Account *acc = find_account(no);

    if (!acc || acc->type != TYPE_DEBIT) {
        printf("  ? 未找到该借记卡账户！\n");
        return;
    }
    printf("  请输入存款金额: ");
    scanf("%lf", &amount);
    printf("  请输入存款地区: ");
    scanf("%s", region);

    /* 多态调用：通过函数指针自动分派到debit_deposit */
    acc->deposit(acc, amount, region);
}


/*
 * do_debit_pay - 借记卡支付操作入口
 *
 * 支持两种操作模式：
 *   [1] ATM取款
 *   [2] 刷卡支付
 * 两种模式的手续费规则相同（本地免费，异地千分之一）。
 */
static void do_debit_pay(void)
{
    int no, choice;
    double amount;
    char region[MAX_STR];

    printf("  请输入借记卡账号: ");
    scanf("%d", &no);
    Account *acc = find_account(no);

    if (!acc || acc->type != TYPE_DEBIT) {
        printf("  ? 未找到该借记卡账户！\n");
        return;
    }
    printf("  请选择操作: 1.ATM取款  2.刷卡支付: ");
    scanf("%d", &choice);
    printf("  请输入金额: ");
    scanf("%lf", &amount);
    printf("  请输入操作地区: ");
    scanf("%s", region);

    int is_atm = (choice == 1) ? 1 : 0;
    acc->pay(acc, amount, region, is_atm);
}


/*
 * do_credit_pay - 信用卡支付操作入口
 *
 * 支持两种操作模式（手续费规则与借记卡不同）：
 *   [1] ATM取款（预借现金）：收取千分之一手续费
 *   [2] 刷卡消费：免手续费
 */
static void do_credit_pay(void)
{
    int no, choice;
    double amount;
    char region[MAX_STR];

    printf("  请输入信用卡账号: ");
    scanf("%d", &no);
    Account *acc = find_account(no);

    if (!acc || acc->type != TYPE_CREDIT) {
        printf("  ? 未找到该信用卡账户！\n");
        return;
    }
    printf("  请选择操作: 1.ATM取款（有手续费）  2.刷卡消费（免手续费）: ");
    scanf("%d", &choice);
    printf("  请输入金额: ");
    scanf("%lf", &amount);
    printf("  请输入操作地区: ");
    scanf("%s", region);

    int is_atm = (choice == 1) ? 1 : 0;
    acc->pay(acc, amount, region, is_atm);
}


/*
 * do_query_balance - 余额查询操作入口
 *
 * 通过虚函数display显示账户的详细信息。不同账户类型显示不同内容：
 *   - 借记卡：类型、账号、余额、开卡地区
 *   - 信用卡：额外显示信用额度和可用额度
 */
static void do_query_balance(void)
{
    int no;
    printf("  请输入账号: ");
    scanf("%d", &no);
    Account *acc = find_account(no);

    if (!acc) {
        printf("  ? 未找到该账户！\n");
        return;
    }
    print_title("账户信息");
    acc->display(acc);
    print_line();
}


/*
 * do_summary - 交易汇总操作入口
 *
 * 通过虚函数summary打印指定账户的完整交易明细与统计报表。
 * 借记卡和信用卡的汇总格式不同（参见debit_summary/credit_summary）。
 */
static void do_summary(void)
{
    int no;
    printf("  请输入账号: ");
    scanf("%d", &no);
    Account *acc = find_account(no);

    if (!acc) {
        printf("  ? 未找到该账户！\n");
        return;
    }
    acc->summary(acc);
}


/*
 * do_list_accounts - 列出所有账户信息
 *
 * 遍历全局账户链表，以列表形式展示每个账户的类型、账号、余额和地区。
 * 信用卡账户额外显示信用额度信息。
 */
static void do_list_accounts(void)
{
    Account *p = g_account_list;
    int count = 0;

    print_title("所有账户列表");
    while (p) {
        printf("  │ [%d] ", ++count);

        /* 根据账户类型输出中文标签 */
        if (p->type == TYPE_DEBIT)
            printf("借记卡");
        else
            printf("信用卡");

        printf("  账号: %06d  余额: %.2f  地区: %s",
               p->account_no, p->balance, p->region);

        /* 信用卡额外显示信用额度 */
        if (p->type == TYPE_CREDIT) {
            CreditCard *cc = (CreditCard *)p;
            printf("  额度: %.2f", cc->credit_limit);
        }
        printf("\n");
        p = p->next;
    }

    if (count == 0)
        printf("  │ 暂无账户\n");
    print_line();
}


/*
 * do_atm_manage - ATM机管理子菜单
 *
 * 提供ATM设备的查看和添加功能。
 * 系统最多支持10台ATM设备（由g_atms数组大小限制）。
 */
static void do_atm_manage(void)
{
    int choice;
    print_title("ATM机管理");
    printf("  │ 1. 查看所有ATM  2. 添加ATM  3. 返回\n");
    printf("  请选择: ");
    scanf("%d", &choice);

    if (choice == 1) {
        /* 遍历并显示所有已注册的ATM设备 */
        int i;
        for (i = 0; i < g_atm_count; i++)
            printf("  │ ATM#%d - %s\n", g_atms[i].id, g_atms[i].region);
        if (g_atm_count == 0)
            printf("  │ 暂无ATM机\n");
    } else if (choice == 2 && g_atm_count < 10) {
        /* 添加新ATM设备（数组未满时） */
        printf("  请输入ATM编号和地区: ");
        scanf("%d %s", &g_atms[g_atm_count].id, g_atms[g_atm_count].region);
        g_atm_count++;
        printf("  ? ATM添加成功！\n");
    }
}


/*
 * do_pos_manage - 刷卡机管理子菜单
 *
 * 提供POS终端设备的查看和添加功能。
 * 系统最多支持10台POS设备（由g_pos数组大小限制）。
 */
static void do_pos_manage(void)
{
    int choice;
    print_title("刷卡机管理");
    printf("  │ 1. 查看所有刷卡机  2. 添加刷卡机  3. 返回\n");
    printf("  请选择: ");
    scanf("%d", &choice);

    if (choice == 1) {
        /* 遍历并显示所有已注册的POS设备 */
        int i;
        for (i = 0; i < g_pos_count; i++)
            printf("  │ POS#%d - %s\n", g_pos[i].id, g_pos[i].region);
        if (g_pos_count == 0)
            printf("  │ 暂无刷卡机\n");
    } else if (choice == 2 && g_pos_count < 10) {
        /* 添加新POS设备（数组未满时） */
        printf("  请输入刷卡机编号和地区: ");
        scanf("%d %s", &g_pos[g_pos_count].id, g_pos[g_pos_count].region);
        g_pos_count++;
        printf("  ? 刷卡机添加成功！\n");
    }
}


/* ======================== 登录与主函数 ======================== */

/*
 * do_login - 管理员登录验证
 *
 * 简单的用户名/密码认证机制，最多允许3次尝试。
 * 登录成功后进入系统主菜单，失败则程序退出。
 *
 * 【安全说明】
 *   本系统使用明文密码比对（ADMIN_USER/ADMIN_PASS），仅作教学演示。
 *   生产环境应使用加密存储（如bcrypt哈希）和更安全的认证机制。
 *
 * @return 1=登录成功，0=登录失败（尝试次数耗尽）
 */
static int do_login(void)
{
    char user[MAX_STR], pass[MAX_STR];
    int attempts = 3;

    print_title("银行账户管理系统 - 登录");
    while (attempts > 0) {
        printf("  用户名: ");
        scanf("%s", user);
        printf("  密  码: ");
        scanf("%s", pass);

        if (strcmp(user, ADMIN_USER) == 0 &&
            strcmp(pass, ADMIN_PASS) == 0) {
            printf("  ? 登录成功！欢迎使用银行账户管理系统\n");
            return 1;
        }
        attempts--;
        printf("  ? 用户名或密码错误！剩余尝试次数: %d\n", attempts);
    }
    printf("  ? 登录失败，程序退出\n");
    return 0;
}


/*
 * free_all - 释放所有账户内存
 *
 * 遍历全局账户链表，逐个释放Account对象占用的堆内存。
 * 这是程序退出前的清理操作，防止内存泄漏。
 *
 * 【内存管理注意事项】
 *   - 使用calloc分配的DebitCard/CreditCard对象必须通过free释放
 *   - 由于DebitCard/CreditCard的首位成员是Account，
 *     free(Account*)可以正确释放整个派生类对象的内存
 *   - 释放后将g_account_list置为NULL，避免悬空指针
 */
static void free_all(void)
{
    Account *p = g_account_list;
    while (p) {
        Account *next = p->next;  /* 先保存下一个节点指针 */
        free(p);                   /* 释放当前节点 */
        p = next;                  /* 移动到下一个节点 */
    }
    g_account_list = NULL;  /* 链表头置空，防止悬空指针 */
}


/*
 * ==================================================================================
 *  main - 程序主函数
 * ==================================================================================
 *
 * 程序的整体执行流程分为三个阶段：
 *
 *   阶段1：身份验证
 *     → 调用do_login()进行管理员登录，失败则直接退出
 *
 *   阶段2：数据初始化
 *     → 尝试从bank_data.dat加载历史数据
 *     → 若文件不存在（首次运行），创建内置测试数据
 *
 *   阶段3：主菜单循环
 *     → 循环显示菜单，接收用户输入，分派到对应功能函数
 *     → 选择"0 退出"时保存数据并释放内存，正常退出
 *
 * @return 0=正常退出，1=登录失败退出
 */
int main(void)
{
    int choice;

    /* ==================== 阶段1：管理员登录验证 ==================== */
    if (!do_login()) return 1;

    /* ==================== 阶段2：数据初始化 ==================== */
    /*
     * 优先尝试从文件恢复上次的系统状态。
     * 若文件不存在（首次运行），load_data会打印提示并返回，
     * 此时g_account_list仍为NULL，于是创建内置测试数据。
     */
    load_data();
    if (!g_account_list) {
        init_test_devices();
        create_test_accounts();
    }

    /* ==================== 阶段3：主菜单循环 ==================== */
    /*
     * 无限循环，直到用户选择"0 退出"。
     * 每次循环：显示菜单 → 读取选项 → 执行对应功能。
     * switch-case实现菜单分发，每个case调用独立的功能函数。
     */
    while (1) {
        show_menu();
        scanf("%d", &choice);

        switch (choice) {
        case 1:  do_open_debit();       break;   /* 开借记卡 */
        case 2:  do_open_credit();      break;   /* 开信用卡 */
        case 3:  do_debit_deposit();    break;   /* 借记卡存款 */
        case 4:  do_debit_pay();        break;   /* 借记卡支付 */
        case 5:  do_credit_pay();       break;   /* 信用卡支付 */
        case 6:  do_query_balance();    break;   /* 查询余额 */
        case 7:  do_summary();          break;   /* 交易记录汇总 */
        case 8:  do_list_accounts();    break;   /* 查看所有账户 */
        case 9:  do_atm_manage();       break;   /* ATM机管理 */
        case 10: do_pos_manage();       break;   /* 刷卡机管理 */
        case 11: save_data();           break;   /* 手动保存数据 */
        case 0:
            /*--- 退出流程：保存数据 → 释放内存 → 打印告别信息 ---*/
            save_data();
            free_all();
            printf("\n  ? 感谢使用银行账户管理系统，再见！\n\n");
            return 0;
        default:
            printf("  ? 无效选项，请重新输入\n");
        }
    }

    return 0;
}
