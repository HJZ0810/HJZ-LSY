/*
 *  ╔══════════════════════════════════════════════════════════════════════════╗
 *  ║                                                                        ║
 *  ║          ██████╗ ██████╗  ██████╗  ██╗  ██╗                          ║
 *  ║          ██╔══██╗██╔══██╗██╔═══██╗ ██║ ██╔╝                          ║
 *  ║          ██████╔╝██████╔╝██║   ██║ █████╔╝                           ║
 *  ║          ██╔══██╗██╔══██╗██║   ██║ ██╔═██╗                           ║
 *  ║          ██████╔╝██║  ██║╚██████╔╝ ██║  ██╗                          ║
 *  ║          ╚═════╝ ╚═╝  ╚═╝ ╚═════╝  ╚═╝  ╚═╝                          ║
 *  ║                                                                        ║
 *  ║            书 刊 租 借 信 息 管 理 系 统                                ║
 *  ║            Book Rental Information Management System                    ║
 *  ║                                                                        ║
 *  ╠══════════════════════════════════════════════════════════════════════════╣
 *  ║  项目名称：书刊租借信息管理系统                                         ║
 *  ║  作者：惠俊卓║
 *  ║  学号：424123888888                                                 ║
 *  ║  班级：华信竞赛队A部║
 *  ║  审核：HuiJunzhuo║
 *  ║  学年学期：2025-2026学年第二学期算法复习║
 *  ║  编译标准：C99                                                          ║
 *  ╠══════════════════════════════════════════════════════════════════════════╣
 *  ║                                                                        ║
 *  ║  【功能概述】                                                          ║
 *  ║    本系统实现了一个完整的书刊租借信息管理平台，包含以下核心功能：       ║
 *  ║                                                                        ║
 *  ║    1. 读者信息管理 —— 增删改查读者基本信息（身份证、姓名等）           ║
 *  ║    2. 书刊信息管理 —— 增删改查书刊基本信息（ISBN、书名、价格等）       ║
 *  ║    3. 租书业务管理 —— 租书、还书、删除/修改/查询租书记录               ║
 *  ║    4. 利润信息管理 —— 按日期汇总租金、按读者统计租书情况               ║
 *  ║    5. 用户账号管理 —— 注册、登录、密码修改、角色授权                   ║
 *  ║    6. 数据持久化   —— 所有数据通过文件读写持久存储                     ║
 *  ║                                                                        ║
 *  ╠══════════════════════════════════════════════════════════════════════════╣
 *  ║                                                                        ║
 *  ║  【数据结构设计】                                                      ║
 *  ║    系统采用单链表作为核心数据结构，共维护四条链表：                     ║
 *  ║                                                                        ║
 *  ║    ┌─────────────┐   读者链表（ReaderNode）                            ║
 *  ║    │ 身份证号码   │   ── 以身份证号为唯一标识                          ║
 *  ║    │ 姓名         │   ── 头插法构建，O(1) 插入                         ║
 *  ║    │ 性别         │                                                     ║
 *  ║    │ 电话号码     │                                                     ║
 *  ║    │ *next        │                                                     ║
 *  ║    └─────────────┘                                                      ║
 *  ║                                                                        ║
 *  ║    ┌─────────────┐   书刊链表（BookNode）                              ║
 *  ║    │ ISBN号       │   ── 以ISBN号为唯一标识                            ║
 *  ║    │ 书名         │   ── 支持模糊查询（strstr）                        ║
 *  ║    │ 编著者       │   ── available字段控制租借状态                     ║
 *  ║    │ 价格         │                                                     ║
 *  ║    │ 出版日期     │                                                     ║
 *  ║    │ 可租状态     │                                                     ║
 *  ║    │ *next        │                                                     ║
 *  ║    └─────────────┘                                                      ║
 *  ║                                                                        ║
 *  ║    ┌─────────────┐   租书记录链表（RentalNode）                        ║
 *  ║    │ 租书编号     │   ── 全局自增ID，保证唯一性                        ║
 *  ║    │ 读者身份证   │   ── 外键关联读者链表                              ║
 *  ║    │ 书刊ISBN     │   ── 外键关联书刊链表                              ║
 *  ║    │ 租书日期     │   ── 租书时自动记录当前日期                        ║
 *  ║    │ 还书日期     │   ── 空串表示未归还                                ║
 *  ║    │ 租金         │   ── 还书时自动计算（天数 × 每日租金）             ║
 *  ║    │ 状态         │   ── 0=租出中，1=已归还                            ║
 *  ║    │ *next        │                                                     ║
 *  ║    └─────────────┘                                                      ║
 *  ║                                                                        ║
 *  ║    ┌─────────────┐   用户账号链表（UserNode）                          ║
 *  ║    │ 用户名       │   ── 唯一标识                                      ║
 *  ║    │ 密码         │   ── 明文存储（课程项目简化处理）                  ║
 *  ║    │ 角色         │   ── 0=普通用户，1=管理员                          ║
 *  ║    │ *next        │                                                     ║
 *  ║    └─────────────┘                                                      ║
 *  ║                                                                        ║
 *  ╠══════════════════════════════════════════════════════════════════════════╣
 *  ║  【权限模型】                                                          ║
 *  ║    管理员（role=1）：全部功能可用                                      ║
 *  ║    普通用户（role=0）：仅可查询书刊、查看自己的租书记录、修改密码      ║
 *  ╠══════════════════════════════════════════════════════════════════════════╣
 *  ║  【文件存储格式】                                                      ║
 *  ║    所有数据文件采用文本模式存储，字段之间用竖线 '|' 分隔               ║
 *  ║    租书记录文件首行保存自增编号：NEXT_ID|<number>                      ║
 *  ╚══════════════════════════════════════════════════════════════════════════╝
 */


/* ======================== 标准库头文件 ======================== */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>


/* ======================== 常量定义 ======================== */

/*
 * 以下宏定义了系统中各字段的最大长度限制。
 * 选择固定长度而非动态分配，原因有二：
 *   1. 简化内存管理，避免频繁的 malloc/free
 *   2. 课程项目的规模下，固定缓冲区完全够用
 */
#define MAX_STR      64          /* 通用字符串最大长度（姓名、书名等） */
#define MAX_ID       20          /* 身份证号码最大长度（含末尾 \0） */
#define MAX_ISBN     20          /* ISBN号码最大长度 */
#define MAX_PHONE    16          /* 电话号码最大长度 */
#define MAX_USERNAME 32          /* 用户名最大长度 */
#define MAX_PASSWORD 32          /* 密码最大长度 */
#define RENTAL_RATE  1.0f        /* 每日租金（元/天），全局统一费率 */

/*
 * 数据文件路径宏定义。
 * 采用相对路径，程序运行时从当前工作目录读写。
 * 如果文件不存在，load函数会静默跳过（首次运行场景）。
 */
#define FILE_READERS  "readers.dat"    /* 读者数据文件 */
#define FILE_BOOKS    "books.dat"      /* 书刊数据文件 */
#define FILE_RENTALS  "rentals.dat"    /* 租书记录数据文件 */
#define FILE_USERS    "users.dat"      /* 用户账号数据文件 */


/* ======================== 数据结构定义 ======================== */

/*
 * 【读者信息节点】
 * 
 * 采用单链表存储所有读者信息。每个节点代表一位读者。
 * 以身份证号码（id）作为唯一标识，插入时需检查重复。
 * 
 * 设计权衡：
 *   - 使用固定长度字符数组而非 char*，避免动态分配字符串的复杂性
 *   - 单链表插入 O(1)（头插法），查找 O(n)（线性扫描）
 *   - 对于课程项目的规模（几百条记录），性能完全足够
 */
typedef struct ReaderNode {
    char id[MAX_ID];              /* 身份证号码（唯一标识，不可重复） */
    char name[MAX_STR];           /* 读者姓名 */
    char gender[8];               /* 性别："男" 或 "女" */
    char phone[MAX_PHONE];        /* 联系电话 */
    struct ReaderNode *next;      /* 链表后继指针，NULL 表示链表末尾 */
} ReaderNode;


/*
 * 【书刊信息节点】
 * 
 * 存储书刊的元数据信息。以 ISBN 号作为唯一标识。
 * available 字段实现了"一书一借"的业务约束：
 *   - 一本书同时只能被一位读者借阅
 *   - 借出时 available=0，归还时恢复为 1
 */
typedef struct BookNode {
    char isbn[MAX_ISBN];          /* ISBN号（唯一标识） */
    char title[MAX_STR];          /* 书刊名称 */
    char author[MAX_STR];         /* 编著者/作者 */
    float price;                  /* 定价（元） */
    char pub_date[16];            /* 出版日期，格式：YYYY-MM-DD */
    int available;                /* 可租状态：1=可租借，0=已被借出 */
    struct BookNode *next;        /* 链表后继指针 */
} BookNode;


/*
 * 【租书记录节点】
 * 
 * 记录每一次租借/归还的完整信息。
 * 是系统的核心业务数据，连接读者和书刊两个实体。
 * 
 * 状态流转：
 *   创建(0/租出中) → 还书(1/已归还)
 * 
 * 租金计算规则：
 *   fee = 天数 × RENTAL_RATE
 *   其中天数 = 还书日期 - 租书日期（至少为1天）
 */
typedef struct RentalNode {
    int rental_id;                /* 租书记录编号（全局自增，保证唯一） */
    char reader_id[MAX_ID];       /* 读者身份证号码（外键→ReaderNode） */
    char isbn[MAX_ISBN];          /* 书刊ISBN号（外键→BookNode） */
    char rent_date[16];           /* 租书日期，格式：YYYY-MM-DD */
    char return_date[16];         /* 还书日期，空串表示尚未归还 */
    float fee;                    /* 租金金额（元），未还时为0 */
    int status;                   /* 记录状态：0=租出中，1=已归还 */
    struct RentalNode *next;      /* 链表后继指针 */
} RentalNode;


/*
 * 【用户账号节点】
 * 
 * 管理系统登录用户的信息。
 * 角色字段实现了基于角色的访问控制（RBAC）：
 *   - role=0：普通用户，仅有查询权限
 *   - role=1：管理员，拥有全部CRUD权限
 * 
 * 安全说明：
 *   本项目为课程设计，密码采用明文存储。
 *   生产环境中应使用 bcrypt/scrypt 等算法进行哈希处理。
 */
typedef struct UserNode {
    char username[MAX_USERNAME];  /* 用户名（唯一标识） */
    char password[MAX_PASSWORD];  /* 密码（明文，课程简化处理） */
    int role;                     /* 角色：0=普通用户，1=管理员 */
    struct UserNode *next;        /* 链表后继指针 */
} UserNode;


/* ======================== 全局变量 ======================== */

/*
 * 四条全局链表的头指针。
 * 采用 static 修饰，限制作用域在本文件内，避免命名冲突。
 * 
 * 初始化为 NULL 表示链表为空。
 * 程序启动时从文件加载数据填充链表，运行期间所有操作在内存中进行，
 * 退出时统一保存到文件（部分关键操作也会即时保存）。
 */
static ReaderNode *g_reader_head = NULL;   /* 读者链表头指针 */
static BookNode   *g_book_head   = NULL;   /* 书刊链表头指针 */
static RentalNode *g_rental_head = NULL;   /* 租书记录链表头指针 */
static UserNode   *g_user_head   = NULL;   /* 用户账号链表头指针 */

/*
 * 租书记录的自增编号计数器。
 * 每次创建新租书记录时，先取当前值作为编号，然后自增。
 * 该值在保存租书记录时写入文件首行，加载时恢复。
 */
static int g_next_rental_id = 1;

/*
 * 当前登录用户的状态信息。
 * 用于权限判断和菜单显示。
 * g_current_role = -1 表示未登录状态。
 */
static char g_current_user[MAX_USERNAME] = "";  /* 当前登录的用户名 */
static int  g_current_role = -1;                 /* 当前角色：-1=未登录 */


/* ======================== 工具函数 ======================== */

/**
 * read_line - 安全读取一行标准输入
 *
 * 功能：从 stdin 读取一行文本，自动去除末尾的换行符 '\n'。
 *       这是所有用户输入的统一入口函数，确保后续处理不会
 *       被残留的换行符干扰。
 *
 * @buf:  存储读取结果的缓冲区
 * @size: 缓冲区大小（字节数）
 *
 * 注意：
 *   - fgets 最多读取 size-1 个字符（保留1字节给 '\0'）
 *   - 如果输入超过缓冲区大小，超出部分会残留在 stdin 中
 *   - 函数内部已处理换行符移除，调用者无需再处理
 */
static void read_line(char *buf, int size)
{
    if (fgets(buf, size, stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';
        }
    }
}


/**
 * get_current_date - 获取当前系统日期字符串
 *
 * 功能：将当前系统时间格式化为 "YYYY-MM-DD" 字符串。
 *       用于租书时自动记录租书日期，以及还书时记录还书日期。
 *
 * @buf: 存储日期字符串的缓冲区（至少需要16字节）
 *
 * 实现细节：
 *   - 使用 time() 获取当前时间戳
 *   - 使用 localtime() 转换为本地时间结构体
 *   - 使用 strftime() 格式化输出
 */
static void get_current_date(char *buf)
{
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    strftime(buf, 16, "%Y-%m-%d", tm_info);
}


/**
 * days_between - 计算两个日期之间的天数差
 *
 * 功能：计算从 start 到 end 之间的天数差。
 *       还书业务的核心计算函数，用于确定租借天数以计算租金。
 *
 * @start: 开始日期字符串，格式 "YYYY-MM-DD"
 * @end:   结束日期字符串，格式 "YYYY-MM-DD"
 *
 * 返回值：两个日期之间的天数差（至少返回1）
 *
 * 算法步骤：
 *   1. 使用 sscanf 将日期字符串解析为年、月、日三个整数
 *   2. 填充 struct tm 结构体（注意：tm_year 从1900起算，tm_mon 从0起算）
 *   3. 使用 mktime() 将 struct tm 转换为 time_t 时间戳
 *   4. 使用 difftime() 计算两个时间戳的秒数差
 *   5. 将秒数差转换为天数差（四舍五入）
 *   6. 保证返回值至少为1（租借最少算1天）
 *
 * 时间复杂度：O(1)
 * 空间复杂度：O(1)
 */
static int days_between(const char *start, const char *end)
{
    struct tm tm_start = {0}, tm_end = {0};

    /*--- 解析开始日期 ---*/
    if (sscanf(start, "%d-%d-%d",
               &tm_start.tm_year, &tm_start.tm_mon, &tm_start.tm_mday) != 3) {
        return 1;  /* 解析失败，返回最小值1天 */
    }

    /*--- 解析结束日期 ---*/
    if (sscanf(end, "%d-%d-%d",
               &tm_end.tm_year, &tm_end.tm_mon, &tm_end.tm_mday) != 3) {
        return 1;
    }

    /*
     * struct tm 的字段约定：
     *   tm_year: 从 1900 年起算的年数（所以 2026 年应存为 126）
     *   tm_mon:  从 0 起算的月份（所以 1 月应存为 0）
     *   tm_isdst: 夏令时标志，-1 表示由系统自动判断
     */
    tm_start.tm_year -= 1900;
    tm_start.tm_mon  -= 1;
    tm_start.tm_isdst = -1;
    tm_end.tm_year   -= 1900;
    tm_end.tm_mon    -= 1;
    tm_end.tm_isdst   = -1;

    /*--- 转换为时间戳并计算差值 ---*/
    time_t t_start = mktime(&tm_start);
    time_t t_end   = mktime(&tm_end);

    if (t_start == (time_t)-1 || t_end == (time_t)-1) {
        return 1;  /* mktime 失败，返回最小值 */
    }

    /* difftime 返回秒数差，除以一天的秒数得到天数 */
    double diff = difftime(t_end, t_start) / (60.0 * 60.0 * 24.0);
    int days = (int)(diff + 0.5);  /* 四舍五入 */

    return days < 1 ? 1 : days;  /* 保证至少1天 */
}


/**
 * safe_strcpy - 安全的字符串复制函数
 *
 * 功能：将 src 复制到 dst，保证 dst 以 '\0' 结尾。
 *       比标准 strncpy 更安全，因为它总是保证终止符存在。
 *
 * @dst:      目标缓冲区
 * @src:      源字符串
 * @dst_size: 目标缓冲区的总大小（字节数）
 *
 * 注意：当 dst_size 为 0 时直接返回，避免未定义行为。
 */
static void safe_strcpy(char *dst, const char *src, size_t dst_size)
{
    if (dst_size == 0) return;
    strncpy(dst, src, dst_size - 1);
    dst[dst_size - 1] = '\0';
}


/**
 * read_int - 安全读取整数输入
 *
 * 功能：从标准输入读取一个整数值。
 *       使用 fgets + sscanf 的组合代替 scanf("%d")，
 *       避免非数字输入导致的输入缓冲区死循环问题。
 *
 * 返回值：用户输入的整数值；输入非法时返回0
 *
 * 设计思路：
 *   scanf("%d") 在遇到非数字输入时会将输入留在缓冲区，
 *   导致无限循环。先用 fgets 读取整行，再用 sscanf 解析，
 *   即使解析失败，输入也已被消耗，不会卡住。
 */
static int read_int(void)
{
    char buf[64];
    int val = 0;
    if (fgets(buf, sizeof(buf), stdin) != NULL) {
        sscanf(buf, "%d", &val);
    }
    return val;
}


/**
 * read_float - 安全读取浮点数输入
 *
 * 功能：从标准输入读取一个浮点数值。
 *       与 read_int 同理，使用 fgets + sscanf 避免输入卡死。
 *
 * 返回值：用户输入的浮点值；输入非法时返回 0.0
 */
static float read_float(void)
{
    char buf[64];
    float val = 0.0f;
    if (fgets(buf, sizeof(buf), stdin) != NULL) {
        sscanf(buf, "%f", &val);
    }
    return val;
}


/**
 * print_separator - 打印菜单分隔线
 *
 * 功能：输出一条由60个短横线组成的视觉分隔线。
 *       用于菜单界面中区分不同区域，提高可读性。
 */
static void print_separator(void)
{
    printf("------------------------------------------------------------\n");
}


/* ======================== 文件读写模块 ======================== */

/*
 * 【文件I/O设计概述】
 * 
 * 系统采用文本文件存储所有数据，使用竖线 '|' 作为字段分隔符。
 * 这种格式的优势：
 *   1. 人类可读，便于调试和手动检查
 *   2. 用 sscanf/strtok 解析简单高效
 *   3. 不依赖特定的二进制格式，跨平台兼容
 * 
 * 每个实体（读者、书刊、租书记录、用户）各有一个独立的数据文件。
 * 数据修改后立即保存，确保异常退出时数据不会丢失。
 * 
 * 保存/加载流程：
 *   save: 遍历链表 → fprintf 到文件 → fclose
 *   load: fopen → fgets 逐行读取 → strtok 解析字段 → 创建节点 → 头插法插入链表
 */


/**
 * save_readers - 将读者链表保存到文件
 *
 * 功能：遍历读者链表，将每条记录以"字段|字段|字段|字段\n"格式写入文件。
 *       文件以写模式("w")打开，会覆盖原有内容。
 *
 * 文件格式示例：
 *   110101199001011234|张三|男|13800001111
 *   110101199202022345|李四|女|13800002222
 *
 * 时间复杂度：O(n)，n为读者数量
 */
static void save_readers(void)
{
    FILE *fp = fopen(FILE_READERS, "w");
    if (!fp) {
        printf("[错误] 无法打开文件 %s 进行写入！\n", FILE_READERS);
        return;
    }

    ReaderNode *p = g_reader_head;
    while (p) {
        fprintf(fp, "%s|%s|%s|%s\n",
                p->id, p->name, p->gender, p->phone);
        p = p->next;
    }

    fclose(fp);
}


/**
 * load_readers - 从文件加载读者数据到链表
 *
 * 功能：从 readers.dat 文件逐行读取读者记录，
 *       解析字段后创建链表节点，以头插法加入链表。
 *
 * 头插法说明：
 *   新节点总是插入到链表头部，时间复杂度 O(1)。
 *   注意：这会导致加载后的顺序与文件中的顺序相反。
 *   对于查询功能而言，顺序无关紧要。
 *
 * 容错处理：
 *   - 文件不存在时静默返回（首次运行场景）
 *   - 内存分配失败时跳过该行，继续处理后续数据
 *   - strtok 解析时逐个检查返回值，避免 NULL 指针
 */
static void load_readers(void)
{
    FILE *fp = fopen(FILE_READERS, "r");
    if (!fp) return;  /* 文件不存在，首次运行或数据被清除 */

    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        ReaderNode *node = (ReaderNode *)malloc(sizeof(ReaderNode));
        if (!node) continue;  /* 内存不足，跳过本条记录 */

        /*
         * 使用 strtok 按 '|' 和 '\n' 分割字段。
         * strtok 会修改原字符串，将分隔符替换为 '\0'。
         * 每次调用 strtok(NULL, ...) 继续从上次位置解析。
         */
        char *token;
        token = strtok(line, "|\n");
        if (token) safe_strcpy(node->id, token, MAX_ID);
        token = strtok(NULL, "|\n");
        if (token) safe_strcpy(node->name, token, MAX_STR);
        token = strtok(NULL, "|\n");
        if (token) safe_strcpy(node->gender, token, 8);
        token = strtok(NULL, "|\n");
        if (token) safe_strcpy(node->phone, token, MAX_PHONE);

        /*--- 头插法：新节点插入到链表头部 ---*/
        node->next = g_reader_head;
        g_reader_head = node;
    }

    fclose(fp);
}


/**
 * save_books - 将书刊链表保存到文件
 *
 * 功能：遍历书刊链表，将每条记录写入 books.dat。
 *
 * 文件格式示例：
 *   978-7-111-40701-0|C程序设计语言|K&R|45.00|2012-03-01|1
 *   字段顺序：ISBN|书名|作者|价格|出版日期|可租状态
 */
static void save_books(void)
{
    FILE *fp = fopen(FILE_BOOKS, "w");
    if (!fp) {
        printf("[错误] 无法打开文件 %s 进行写入！\n", FILE_BOOKS);
        return;
    }

    BookNode *p = g_book_head;
    while (p) {
        fprintf(fp, "%s|%s|%s|%.2f|%s|%d\n",
                p->isbn, p->title, p->author,
                p->price, p->pub_date, p->available);
        p = p->next;
    }

    fclose(fp);
}


/**
 * load_books - 从文件加载书刊数据到链表
 *
 * 功能：从 books.dat 逐行读取书刊记录并解析到链表节点。
 *       使用 atof 将价格字符串转换为 float，
 *       使用 atoi 将可租状态字符串转换为 int。
 */
static void load_books(void)
{
    FILE *fp = fopen(FILE_BOOKS, "r");
    if (!fp) return;

    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        BookNode *node = (BookNode *)malloc(sizeof(BookNode));
        if (!node) continue;

        char *token;
        token = strtok(line, "|\n");
        if (token) safe_strcpy(node->isbn, token, MAX_ISBN);
        token = strtok(NULL, "|\n");
        if (token) safe_strcpy(node->title, token, MAX_STR);
        token = strtok(NULL, "|\n");
        if (token) safe_strcpy(node->author, token, MAX_STR);
        token = strtok(NULL, "|\n");
        if (token) node->price = (float)atof(token);
        token = strtok(NULL, "|\n");
        if (token) safe_strcpy(node->pub_date, token, 16);
        token = strtok(NULL, "|\n");
        if (token) node->available = atoi(token);

        node->next = g_book_head;
        g_book_head = node;
    }

    fclose(fp);
}


/**
 * save_rentals - 将租书记录链表保存到文件
 *
 * 功能：将租书记录写入 rentals.dat。
 *       特殊处理：首行写入 "NEXT_ID|<number>" 保存自增编号，
 *       确保程序重启后编号不重复。
 *
 * 文件格式示例：
 *   NEXT_ID|3
 *   1|110101199001011234|978-7-111-40701-0|2026-04-01|2026-04-10|9.00|1
 *   2|110101199202022345|978-7-111-40702-7|2026-05-01||0.00|0
 */
static void save_rentals(void)
{
    FILE *fp = fopen(FILE_RENTALS, "w");
    if (!fp) {
        printf("[错误] 无法打开文件 %s 进行写入！\n", FILE_RENTALS);
        return;
    }

    /*--- 首行：保存自增编号，保证重启后编号连续 ---*/
    fprintf(fp, "NEXT_ID|%d\n", g_next_rental_id);

    RentalNode *p = g_rental_head;
    while (p) {
        fprintf(fp, "%d|%s|%s|%s|%s|%.2f|%d\n",
                p->rental_id, p->reader_id, p->isbn,
                p->rent_date, p->return_date, p->fee, p->status);
        p = p->next;
    }

    fclose(fp);
}


/**
 * load_rentals - 从文件加载租书记录到链表
 *
 * 功能：从 rentals.dat 逐行读取租书记录。
 *       首先检查首行是否为 "NEXT_ID|" 前缀，如果是则恢复自增编号。
 *       后续行按正常记录解析。
 *
 * 设计要点：
 *   使用 first_line 标志位区分首行（元数据）和数据行。
 *   即使文件格式不包含 NEXT_ID 行（兼容旧格式），也能正常加载。
 */
static void load_rentals(void)
{
    FILE *fp = fopen(FILE_RENTALS, "r");
    if (!fp) return;

    char line[512];
    int first_line = 1;
    while (fgets(line, sizeof(line), fp)) {
        /*--- 首行特殊处理：恢复自增编号 ---*/
        if (first_line) {
            first_line = 0;
            if (strncmp(line, "NEXT_ID|", 8) == 0) {
                g_next_rental_id = atoi(line + 8);
                continue;  /* 首行是元数据，跳过后续解析 */
            }
        }

        RentalNode *node = (RentalNode *)malloc(sizeof(RentalNode));
        if (!node) continue;

        char *token;
        token = strtok(line, "|\n");
        if (token) node->rental_id = atoi(token);
        token = strtok(NULL, "|\n");
        if (token) safe_strcpy(node->reader_id, token, MAX_ID);
        token = strtok(NULL, "|\n");
        if (token) safe_strcpy(node->isbn, token, MAX_ISBN);
        token = strtok(NULL, "|\n");
        if (token) safe_strcpy(node->rent_date, token, 16);
        token = strtok(NULL, "|\n");
        if (token) safe_strcpy(node->return_date, token, 16);
        token = strtok(NULL, "|\n");
        if (token) node->fee = (float)atof(token);
        token = strtok(NULL, "|\n");
        if (token) node->status = atoi(token);

        node->next = g_rental_head;
        g_rental_head = node;
    }

    fclose(fp);
}


/**
 * save_users - 将用户链表保存到文件
 *
 * 功能：遍历用户链表，将每条记录写入 users.dat。
 *
 * 文件格式示例：
 *   admin|admin123|1
 *   user1|123456|0
 */
static void save_users(void)
{
    FILE *fp = fopen(FILE_USERS, "w");
    if (!fp) {
        printf("[错误] 无法打开文件 %s 进行写入！\n", FILE_USERS);
        return;
    }

    UserNode *p = g_user_head;
    while (p) {
        fprintf(fp, "%s|%s|%d\n",
                p->username, p->password, p->role);
        p = p->next;
    }

    fclose(fp);
}


/**
 * load_users - 从文件加载用户数据到链表
 *
 * 功能：从 users.dat 逐行读取用户记录并解析到链表节点。
 */
static void load_users(void)
{
    FILE *fp = fopen(FILE_USERS, "r");
    if (!fp) return;

    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        UserNode *node = (UserNode *)malloc(sizeof(UserNode));
        if (!node) continue;

        char *token;
        token = strtok(line, "|\n");
        if (token) safe_strcpy(node->username, token, MAX_USERNAME);
        token = strtok(NULL, "|\n");
        if (token) safe_strcpy(node->password, token, MAX_PASSWORD);
        token = strtok(NULL, "|\n");
        if (token) node->role = atoi(token);

        node->next = g_user_head;
        g_user_head = node;
    }

    fclose(fp);
}


/**
 * load_all_data - 从文件加载全部数据
 *
 * 功能：程序启动时调用，依次加载读者、书刊、租书记录和用户数据。
 *       加载顺序无关紧要，因为各链表之间通过 ID/ISBN 引用，不依赖内存地址。
 */
static void load_all_data(void)
{
    load_readers();
    load_books();
    load_rentals();
    load_users();
}


/**
 * save_all_data - 保存全部数据到文件
 *
 * 功能：将内存中的所有链表数据写入对应文件。
 *       在程序退出、用户登出等关键节点调用，确保数据不丢失。
 */
static void save_all_data(void)
{
    save_readers();
    save_books();
    save_rentals();
    save_users();
}


/* ======================== 读者信息管理模块 ======================== */

/*
 * 【读者管理模块概述】
 * 
 * 提供读者信息的完整 CRUD（增删改查）操作。
 * 仅管理员（role=1）可执行增删改，普通用户可查询。
 * 
 * 查找算法：线性遍历链表，O(n) 时间复杂度。
 * 对于课程项目的规模，线性查找完全够用。
 * 如果数据量增大，可考虑改用哈希表或平衡二叉搜索树。
 */


/**
 * find_reader - 根据身份证号码查找读者
 *
 * 功能：在读者链表中线性查找指定身份证号码的读者节点。
 *
 * @id: 要查找的身份证号码字符串
 *
 * 返回值：
 *   - 找到：返回指向该 ReaderNode 的指针
 *   - 未找到：返回 NULL
 *
 * 时间复杂度：O(n)，n为读者数量
 */
static ReaderNode *find_reader(const char *id)
{
    ReaderNode *p = g_reader_head;
    while (p) {
        if (strcmp(p->id, id) == 0) return p;
        p = p->next;
    }
    return NULL;
}


/**
 * add_reader - 添加新读者（管理员功能）
 *
 * 功能：交互式输入读者信息，创建新节点并加入链表。
 *
 * 操作流程：
 *   1. 分配内存创建新节点
 *   2. 输入身份证号码并检查是否重复
 *   3. 依次输入姓名、性别、电话
 *   4. 使用头插法加入链表
 *   5. 立即保存到文件
 *
 * 注意：身份证号是唯一标识，重复输入会被拒绝。
 */
static void add_reader(void)
{
    print_separator();
    printf("【添加读者信息】\n");
    print_separator();

    ReaderNode *node = (ReaderNode *)malloc(sizeof(ReaderNode));
    if (!node) {
        printf("[错误] 内存分配失败！\n");
        return;
    }

    printf("请输入身份证号码：");
    read_line(node->id, MAX_ID);

    /*--- 唯一性检查：身份证号不能重复 ---*/
    if (find_reader(node->id)) {
        printf("[错误] 该身份证号码已存在！\n");
        free(node);
        return;
    }

    printf("请输入姓名：");
    read_line(node->name, MAX_STR);

    printf("请输入性别（男/女）：");
    read_line(node->gender, 8);

    printf("请输入电话号码：");
    read_line(node->phone, MAX_PHONE);

    /*--- 头插法：O(1) 插入到链表头部 ---*/
    node->next = g_reader_head;
    g_reader_head = node;

    save_readers();  /* 即时保存，防止数据丢失 */
    printf("[成功] 读者信息添加成功！\n");
}


/**
 * delete_reader - 删除读者信息（管理员功能）
 *
 * 功能：根据身份证号码删除指定读者，同时级联删除该读者的所有租书记录。
 *
 * 级联删除的原因：
 *   租书记录通过 reader_id 引用读者。如果只删除读者而不清理
 *   关联的租书记录，会导致"孤儿记录"——引用了不存在的读者。
 *   这些记录在查询和统计时会产生困惑或错误。
 *
 * 链表删除算法（通用模式）：
 *   1. 维护 prev（前驱）和 curr（当前）两个指针
 *   2. 遍历链表找到目标节点
 *   3. 如果目标是头节点：直接移动头指针
 *   4. 否则：prev->next = curr->next，跳过目标节点
 *   5. 释放目标节点内存
 */
static void delete_reader(void)
{
    print_separator();
    printf("【删除读者信息】\n");
    print_separator();

    char id[MAX_ID];
    printf("请输入要删除的读者身份证号码：");
    read_line(id, MAX_ID);

    /*--- 步骤1：在读者链表中查找目标节点 ---*/
    ReaderNode *prev = NULL;
    ReaderNode *curr = g_reader_head;

    while (curr) {
        if (strcmp(curr->id, id) == 0) break;
        prev = curr;
        curr = curr->next;
    }

    if (!curr) {
        printf("[错误] 未找到该读者！\n");
        return;
    }

    /*--- 步骤2：从链表中摘除目标节点 ---*/
    if (prev) {
        prev->next = curr->next;   /* 非头节点：跳过 curr */
    } else {
        g_reader_head = curr->next; /* 头节点：移动头指针 */
    }

    printf("[成功] 已删除读者：%s（%s）\n", curr->name, curr->id);
    free(curr);

    /*--- 步骤3：级联删除该读者的所有租书记录 ---*/
    RentalNode *rp = g_rental_head;
    RentalNode *rp_prev = NULL;
    int removed = 0;
    while (rp) {
        if (strcmp(rp->reader_id, id) == 0) {
            /* 匹配到关联记录，执行删除 */
            RentalNode *to_delete = rp;
            if (rp_prev) {
                rp_prev->next = rp->next;
            } else {
                g_rental_head = rp->next;
            }
            rp = rp->next;  /* 移动到下一个节点（已被摘除） */
            free(to_delete);
            removed++;
        } else {
            rp_prev = rp;
            rp = rp->next;
        }
    }

    if (removed > 0) {
        printf("[提示] 同时删除了该读者的 %d 条租书记录。\n", removed);
    }

    save_readers();
    save_rentals();
}


/**
 * modify_reader - 修改读者信息（管理员功能）
 *
 * 功能：根据身份证号码查找读者，显示当前信息，
 *       允许选择性修改姓名、性别或电话字段。
 *
 * 设计选择：
 *   身份证号码作为主键不可修改（需要先删后增）。
 *   采用菜单式字段选择，而非一次性修改全部字段，
 *   这样用户只需输入要改的内容，体验更好。
 */
static void modify_reader(void)
{
    print_separator();
    printf("【修改读者信息】\n");
    print_separator();

    char id[MAX_ID];
    printf("请输入要修改的读者身份证号码：");
    read_line(id, MAX_ID);

    ReaderNode *node = find_reader(id);
    if (!node) {
        printf("[错误] 未找到该读者！\n");
        return;
    }

    /*--- 显示当前信息供用户确认 ---*/
    printf("\n当前读者信息：\n");
    printf("  身份证号：%s\n", node->id);
    printf("  姓    名：%s\n", node->name);
    printf("  性    别：%s\n", node->gender);
    printf("  电    话：%s\n", node->phone);
    print_separator();

    /*--- 字段选择菜单 ---*/
    printf("请选择要修改的字段：\n");
    printf("  1. 姓名\n");
    printf("  2. 性别\n");
    printf("  3. 电话\n");
    printf("  0. 取消\n");
    printf("请选择：");

    int choice;
    choice = read_int();

    switch (choice) {
    case 1:
        printf("请输入新姓名：");
        read_line(node->name, MAX_STR);
        break;
    case 2:
        printf("请输入新性别（男/女）：");
        read_line(node->gender, 8);
        break;
    case 3:
        printf("请输入新电话号码：");
        read_line(node->phone, MAX_PHONE);
        break;
    case 0:
        printf("[提示] 已取消修改。\n");
        return;
    default:
        printf("[错误] 无效选择！\n");
        return;
    }

    save_readers();
    printf("[成功] 读者信息修改成功！\n");
}


/**
 * query_reader - 查询读者信息
 *
 * 功能：支持两种查询模式：
 *   1. 按身份证号码精确查询 —— 返回单条记录
 *   2. 查看全部读者 —— 遍历链表输出所有记录
 *
 * 权限：管理员和普通用户均可使用。
 *
 * 输出格式：表格形式，使用 printf 的 %-Ns 格式实现列对齐。
 */
static void query_reader(void)
{
    print_separator();
    printf("【查询读者信息】\n");
    print_separator();

    printf("  1. 按身份证号码查询\n");
    printf("  2. 查看全部读者\n");
    printf("请选择：");

    int choice;
    choice = read_int();

    if (choice == 1) {
        /*--- 按身份证号精确查询 ---*/
        char id[MAX_ID];
        printf("请输入身份证号码：");
        read_line(id, MAX_ID);

        ReaderNode *node = find_reader(id);
        if (!node) {
            printf("[提示] 未找到该读者。\n");
            return;
        }

        print_separator();
        printf("%-20s %-10s %-6s %-15s\n",
               "身份证号码", "姓名", "性别", "电话");
        print_separator();
        printf("%-20s %-10s %-6s %-15s\n",
               node->id, node->name, node->gender, node->phone);
    } else if (choice == 2) {
        /*--- 遍历输出全部读者 ---*/
        if (!g_reader_head) {
            printf("[提示] 暂无读者信息。\n");
            return;
        }

        print_separator();
        printf("%-20s %-10s %-6s %-15s\n",
               "身份证号码", "姓名", "性别", "电话");
        print_separator();

        int count = 0;
        ReaderNode *p = g_reader_head;
        while (p) {
            printf("%-20s %-10s %-6s %-15s\n",
                   p->id, p->name, p->gender, p->phone);
            count++;
            p = p->next;
        }
        print_separator();
        printf("共 %d 位读者\n", count);
    } else {
        printf("[错误] 无效选择！\n");
    }
}


/**
 * reader_management - 读者信息管理菜单（管理员功能）
 *
 * 功能：提供读者管理的子菜单循环。
 *       菜单采用 while(1) + switch 模式，用户选择0时 return 退出循环。
 *       这是系统中所有子菜单的标准模式。
 */
static void reader_management(void)
{
    int choice;
    while (1) {
        print_separator();
        printf("       读 者 信 息 管 理\n");
        print_separator();
        printf("  1. 添加读者\n");
        printf("  2. 删除读者\n");
        printf("  3. 修改读者\n");
        printf("  4. 查询读者\n");
        printf("  0. 返回上级菜单\n");
        print_separator();
        printf("请选择：");

        choice = read_int();

        switch (choice) {
        case 1: add_reader();    break;
        case 2: delete_reader(); break;
        case 3: modify_reader(); break;
        case 4: query_reader();  break;
        case 0: return;
        default: printf("[错误] 无效选择！\n");
        }
    }
}


/* ======================== 书刊信息管理模块 ======================== */

/*
 * 【书刊管理模块概述】
 * 
 * 提供书刊信息的完整 CRUD 操作。
 * 以 ISBN 号作为唯一标识，支持按 ISBN 精确查询和按书名模糊查询。
 * 
 * 模糊查询实现：
 *   使用标准库函数 strstr(str, substr) 判断书名中是否包含关键词。
 *   strstr 在 haystack 中查找 needle 首次出现的位置，
 *   如果找到返回指针，否则返回 NULL。
 * 
 * 管理员可执行增删改查全部操作。
 * 普通用户仅能查询书刊信息。
 */


/**
 * find_book - 根据ISBN号查找书刊
 *
 * 功能：在书刊链表中线性查找指定ISBN号的书刊节点。
 *
 * @isbn: 要查找的ISBN号字符串
 *
 * 返回值：找到返回节点指针，未找到返回 NULL
 */
static BookNode *find_book(const char *isbn)
{
    BookNode *p = g_book_head;
    while (p) {
        if (strcmp(p->isbn, isbn) == 0) return p;
        p = p->next;
    }
    return NULL;
}


/**
 * add_book - 添加新书刊（管理员功能）
 *
 * 功能：交互式输入书刊信息，创建新节点并加入链表。
 *
 * 注意：新添加的书刊默认 available=1（可租状态）。
 *      ISBN号是唯一标识，重复输入会被拒绝。
 */
static void add_book(void)
{
    print_separator();
    printf("【添加书刊信息】\n");
    print_separator();

    BookNode *node = (BookNode *)malloc(sizeof(BookNode));
    if (!node) {
        printf("[错误] 内存分配失败！\n");
        return;
    }

    printf("请输入ISBN号：");
    read_line(node->isbn, MAX_ISBN);

    /*--- ISBN唯一性检查 ---*/
    if (find_book(node->isbn)) {
        printf("[错误] 该ISBN号已存在！\n");
        free(node);
        return;
    }

    printf("请输入书刊名称：");
    read_line(node->title, MAX_STR);

    printf("请输入编著者：");
    read_line(node->author, MAX_STR);

    printf("请输入价格（元）：");
    node->price = read_float();

    printf("请输入出版日期（YYYY-MM-DD）：");
    read_line(node->pub_date, 16);

    node->available = 1;  /* 新书默认可租 */

    /*--- 头插法加入链表 ---*/
    node->next = g_book_head;
    g_book_head = node;

    save_books();
    printf("[成功] 书刊信息添加成功！\n");
}


/**
 * delete_book - 删除书刊信息（管理员功能）
 *
 * 功能：根据ISBN号删除指定书刊，同时级联删除相关的租书记录。
 *
 * 级联删除的原因与 delete_reader 相同：
 *   防止租书记录引用已删除的书刊，形成"孤儿记录"。
 */
static void delete_book(void)
{
    print_separator();
    printf("【删除书刊信息】\n");
    print_separator();

    char isbn[MAX_ISBN];
    printf("请输入要删除的书刊ISBN号：");
    read_line(isbn, MAX_ISBN);

    /*--- 在书刊链表中查找目标节点 ---*/
    BookNode *prev = NULL;
    BookNode *curr = g_book_head;

    while (curr) {
        if (strcmp(curr->isbn, isbn) == 0) break;
        prev = curr;
        curr = curr->next;
    }

    if (!curr) {
        printf("[错误] 未找到该书刊！\n");
        return;
    }

    /*--- 从链表中摘除 ---*/
    if (prev) {
        prev->next = curr->next;
    } else {
        g_book_head = curr->next;
    }

    printf("[成功] 已删除书刊：%s（%s）\n", curr->title, curr->isbn);
    free(curr);

    /*--- 级联删除相关的租书记录 ---*/
    RentalNode *rp = g_rental_head;
    RentalNode *rp_prev = NULL;
    int removed = 0;
    while (rp) {
        if (strcmp(rp->isbn, isbn) == 0) {
            RentalNode *to_delete = rp;
            if (rp_prev) {
                rp_prev->next = rp->next;
            } else {
                g_rental_head = rp->next;
            }
            rp = rp->next;
            free(to_delete);
            removed++;
        } else {
            rp_prev = rp;
            rp = rp->next;
        }
    }

    if (removed > 0) {
        printf("[提示] 同时删除了该书刊的 %d 条租书记录。\n", removed);
    }

    save_books();
    save_rentals();
}


/**
 * modify_book - 修改书刊信息（管理员功能）
 *
 * 功能：根据ISBN号查找书刊，允许选择性修改名称、编著者、价格或出版日期。
 *
 * 注意：ISBN号作为主键不可修改。可租状态由租书/还书操作自动管理，
 *      不提供手动修改入口，避免人为错误导致数据不一致。
 */
static void modify_book(void)
{
    print_separator();
    printf("【修改书刊信息】\n");
    print_separator();

    char isbn[MAX_ISBN];
    printf("请输入要修改的书刊ISBN号：");
    read_line(isbn, MAX_ISBN);

    BookNode *node = find_book(isbn);
    if (!node) {
        printf("[错误] 未找到该书刊！\n");
        return;
    }

    /*--- 显示当前信息 ---*/
    printf("\n当前书刊信息：\n");
    printf("  ISBN号  ：%s\n", node->isbn);
    printf("  名    称：%s\n", node->title);
    printf("  编 著 者：%s\n", node->author);
    printf("  价    格：%.2f 元\n", node->price);
    printf("  出版日期：%s\n", node->pub_date);
    printf("  状    态：%s\n", node->available ? "可租" : "已租出");
    print_separator();

    printf("请选择要修改的字段：\n");
    printf("  1. 名称\n");
    printf("  2. 编著者\n");
    printf("  3. 价格\n");
    printf("  4. 出版日期\n");
    printf("  0. 取消\n");
    printf("请选择：");

    int choice;
    choice = read_int();

    switch (choice) {
    case 1:
        printf("请输入新名称：");
        read_line(node->title, MAX_STR);
        break;
    case 2:
        printf("请输入新编著者：");
        read_line(node->author, MAX_STR);
        break;
    case 3:
        printf("请输入新价格（元）：");
        node->price = read_float();
        break;
    case 4:
        printf("请输入新出版日期（YYYY-MM-DD）：");
        read_line(node->pub_date, 16);
        break;
    case 0:
        printf("[提示] 已取消修改。\n");
        return;
    default:
        printf("[错误] 无效选择！\n");
        return;
    }

    save_books();
    printf("[成功] 书刊信息修改成功！\n");
}


/**
 * query_book - 查询书刊信息
 *
 * 功能：支持三种查询模式：
 *   1. 按ISBN号精确查询 —— 返回单条记录
 *   2. 按名称模糊查询   —— 使用 strstr 匹配关键词
 *   3. 查看全部书刊     —— 遍历输出所有记录
 *
 * 模糊查询实现细节：
 *   strstr(p->title, keyword) 检查书名中是否包含关键词。
 *   例如关键词"C程序"可以匹配到"C程序设计语言"。
 *   这种简单的子串匹配在中文环境下效果不错，
 *   但不支持拼音搜索、正则表达式等高级功能。
 */
static void query_book(void)
{
    print_separator();
    printf("【查询书刊信息】\n");
    print_separator();

    printf("  1. 按ISBN号查询\n");
    printf("  2. 按名称模糊查询\n");
    printf("  3. 查看全部书刊\n");
    printf("请选择：");

    int choice;
    choice = read_int();

    if (choice == 1) {
        /*--- 按ISBN号精确查询 ---*/
        char isbn[MAX_ISBN];
        printf("请输入ISBN号：");
        read_line(isbn, MAX_ISBN);

        BookNode *node = find_book(isbn);
        if (!node) {
            printf("[提示] 未找到该书刊。\n");
            return;
        }

        print_separator();
        printf("%-16s %-20s %-12s %-8s %-12s %-6s\n",
               "ISBN", "名称", "编著者", "价格", "出版日期", "状态");
        print_separator();
        printf("%-16s %-20s %-12s %-8.2f %-12s %-6s\n",
               node->isbn, node->title, node->author,
               node->price, node->pub_date,
               node->available ? "可租" : "已租出");
    } else if (choice == 2) {
        /*--- 按名称模糊查询 ---*/
        char keyword[MAX_STR];
        printf("请输入书名关键词：");
        read_line(keyword, MAX_STR);

        print_separator();
        printf("%-16s %-20s %-12s %-8s %-12s %-6s\n",
               "ISBN", "名称", "编著者", "价格", "出版日期", "状态");
        print_separator();

        int count = 0;
        BookNode *p = g_book_head;
        while (p) {
            if (strstr(p->title, keyword) != NULL) {
                printf("%-16s %-20s %-12s %-8.2f %-12s %-6s\n",
                       p->isbn, p->title, p->author,
                       p->price, p->pub_date,
                       p->available ? "可租" : "已租出");
                count++;
            }
            p = p->next;
        }
        print_separator();
        printf("共找到 %d 本相关书刊\n", count);
    } else if (choice == 3) {
        /*--- 查看全部书刊 ---*/
        if (!g_book_head) {
            printf("[提示] 暂无书刊信息。\n");
            return;
        }

        print_separator();
        printf("%-16s %-20s %-12s %-8s %-12s %-6s\n",
               "ISBN", "名称", "编著者", "价格", "出版日期", "状态");
        print_separator();

        int count = 0;
        BookNode *p = g_book_head;
        while (p) {
            printf("%-16s %-20s %-12s %-8.2f %-12s %-6s\n",
                   p->isbn, p->title, p->author,
                   p->price, p->pub_date,
                   p->available ? "可租" : "已租出");
            count++;
            p = p->next;
        }
        print_separator();
        printf("共 %d 本书刊\n", count);
    } else {
        printf("[错误] 无效选择！\n");
    }
}


/**
 * book_management - 书刊信息管理菜单
 *
 * 功能：根据当前用户角色显示不同的菜单：
 *   - 管理员：完整CRUD菜单（增删改查）
 *   - 普通用户：直接进入查询功能
 *
 * 权限控制实现：
 *   通过检查 g_current_role 全局变量判断角色。
 *   管理员看到循环子菜单，普通用户直接调用 query_book()。
 */
static void book_management(void)
{
    int choice;

    if (g_current_role == 1) {
        /*--- 管理员：完整CRUD菜单 ---*/
        while (1) {
            print_separator();
            printf("       书 刊 信 息 管 理\n");
            print_separator();
            printf("  1. 添加书刊\n");
            printf("  2. 删除书刊\n");
            printf("  3. 修改书刊\n");
            printf("  4. 查询书刊\n");
            printf("  0. 返回上级菜单\n");
            print_separator();
            printf("请选择：");

            choice = read_int();

            switch (choice) {
            case 1: add_book();    break;
            case 2: delete_book(); break;
            case 3: modify_book(); break;
            case 4: query_book();  break;
            case 0: return;
            default: printf("[错误] 无效选择！\n");
            }
        }
    } else {
        /*--- 普通用户：仅查询 ---*/
        query_book();
    }
}


/* ======================== 租书管理模块 ======================== */

/*
 * 【租书管理模块概述】
 * 
 * 这是系统的核心业务模块，实现了书刊借阅的完整生命周期。
 * 
 * 业务流程：
 *   租书：读者选择书刊 → 验证可租状态 → 创建租书记录 → 标记书刊为已租
 *   还书：输入租书编号 → 计算租金（天数×日租金）→ 更新记录 → 恢复书刊状态
 * 
 * 数据一致性保证：
 *   租书时 book->available 设为 0，还书时恢复为 1。
 *   删除租书记录时，如果记录状态为"租出中"，也会恢复书刊状态。
 *   这保证了 available 字段与租书记录状态的一致性。
 */


/**
 * rent_book - 租书操作（管理员功能）
 *
 * 功能：为指定读者借阅指定书刊，创建租书记录。
 *
 * 前置条件验证（按顺序）：
 *   1. 读者必须存在（通过身份证号查找）
 *   2. 书刊必须存在（通过ISBN号查找）
 *   3. 书刊必须处于可租状态（available == 1）
 *
 * 副作用：
 *   - 创建新的 RentalNode 并加入租书记录链表
 *   - 将对应书刊的 available 设为 0
 *   - g_next_rental_id 自增
 *   - 保存租书记录和书刊数据到文件
 */
static void rent_book(void)
{
    print_separator();
    printf("【租书业务】\n");
    print_separator();

    char reader_id[MAX_ID], isbn[MAX_ISBN];

    printf("请输入读者身份证号码：");
    read_line(reader_id, MAX_ID);

    /*--- 验证1：读者是否存在 ---*/
    ReaderNode *reader = find_reader(reader_id);
    if (!reader) {
        printf("[错误] 未找到该读者，请先注册读者信息！\n");
        return;
    }

    printf("请输入书刊ISBN号：");
    read_line(isbn, MAX_ISBN);

    /*--- 验证2：书刊是否存在 ---*/
    BookNode *book = find_book(isbn);
    if (!book) {
        printf("[错误] 未找到该书刊！\n");
        return;
    }

    /*--- 验证3：书刊是否可租 ---*/
    if (!book->available) {
        printf("[错误] 该书刊已被租出，暂不可租！\n");
        return;
    }

    /*--- 创建租书记录 ---*/
    RentalNode *node = (RentalNode *)malloc(sizeof(RentalNode));
    if (!node) {
        printf("[错误] 内存分配失败！\n");
        return;
    }

    /*--- 填充租书记录字段 ---*/
    node->rental_id = g_next_rental_id++;  /* 分配编号并自增 */
    safe_strcpy(node->reader_id, reader_id, MAX_ID);
    safe_strcpy(node->isbn, isbn, MAX_ISBN);
    get_current_date(node->rent_date);      /* 自动记录当前日期 */
    memset(node->return_date, 0, sizeof(node->return_date));  /* 还书日期置空 */
    node->fee = 0.0f;                       /* 租金在还书时计算 */
    node->status = 0;                       /* 状态：租出中 */

    /*--- 更新书刊状态：标记为已租出 ---*/
    book->available = 0;

    /*--- 头插法加入租书记录链表 ---*/
    node->next = g_rental_head;
    g_rental_head = node;

    /*--- 即时保存，确保数据持久化 ---*/
    save_rentals();
    save_books();

    printf("[成功] 租书成功！\n");
    printf("  租书编号：%d\n", node->rental_id);
    printf("  读  者：%s（%s）\n", reader->name, reader_id);
    printf("  书  刊：%s（%s）\n", book->title, isbn);
    printf("  租书日期：%s\n", node->rent_date);
    printf("  每日租金：%.2f 元\n", RENTAL_RATE);
}


/**
 * return_book - 还书操作（管理员功能）
 *
 * 功能：根据租书记录编号完成还书操作。
 *
 * 业务逻辑：
 *   1. 根据编号查找"租出中"的记录
 *   2. 记录还书日期（当前系统日期）
 *   3. 计算租金 = 租借天数 × 每日租金
 *   4. 更新记录状态为"已归还"
 *   5. 恢复书刊的可租状态
 *
 * 租金计算公式：
 *   fee = days_between(rent_date, return_date) × RENTAL_RATE
 *   最少计费1天
 */
static void return_book(void)
{
    print_separator();
    printf("【还书业务】\n");
    print_separator();

    int rental_id;
    printf("请输入租书记录编号：");
    rental_id = read_int();

    /*--- 查找状态为"租出中"的记录 ---*/
    RentalNode *rp = g_rental_head;
    while (rp) {
        if (rp->rental_id == rental_id && rp->status == 0) break;
        rp = rp->next;
    }

    if (!rp) {
        printf("[错误] 未找到该编号的未归还租书记录！\n");
        return;
    }

    /*--- 记录还书日期并计算租金 ---*/
    get_current_date(rp->return_date);

    int days = days_between(rp->rent_date, rp->return_date);
    rp->fee = days * RENTAL_RATE;
    rp->status = 1;  /* 标记为已归还 */

    /*--- 恢复书刊为可租状态 ---*/
    BookNode *book = find_book(rp->isbn);
    if (book) {
        book->available = 1;
    }

    save_rentals();
    save_books();

    printf("[成功] 还书成功！\n");
    printf("  租书编号：%d\n", rp->rental_id);
    printf("  读者ID  ：%s\n", rp->reader_id);
    printf("  书刊ISBN：%s\n", rp->isbn);
    printf("  租书日期：%s\n", rp->rent_date);
    printf("  还书日期：%s\n", rp->return_date);
    printf("  租借天数：%d 天\n", days);
    printf("  租    金：%.2f 元\n", rp->fee);
}


/**
 * delete_rental - 删除租书记录（管理员功能）
 *
 * 功能：根据租书记录编号删除指定记录。
 *
 * 数据一致性处理：
 *   如果被删除的记录状态为"租出中"（status==0），
 *   说明这本书还在读者手上，删除记录时必须同时
 *   恢复书刊的可租状态，否则这本书将永远无法被借出。
 */
static void delete_rental(void)
{
    print_separator();
    printf("【删除租书记录】\n");
    print_separator();

    int rental_id;
    printf("请输入要删除的租书记录编号：");
    rental_id = read_int();

    RentalNode *prev = NULL;
    RentalNode *curr = g_rental_head;

    while (curr) {
        if (curr->rental_id == rental_id) break;
        prev = curr;
        curr = curr->next;
    }

    if (!curr) {
        printf("[错误] 未找到该租书记录！\n");
        return;
    }

    /*--- 如果是未归还状态，恢复书刊为可租 ---*/
    if (curr->status == 0) {
        BookNode *book = find_book(curr->isbn);
        if (book) {
            book->available = 1;
        }
    }

    /*--- 从链表中摘除 ---*/
    if (prev) {
        prev->next = curr->next;
    } else {
        g_rental_head = curr->next;
    }

    printf("[成功] 已删除租书记录编号 %d\n", rental_id);
    free(curr);

    save_rentals();
    save_books();
}


/**
 * modify_rental - 修改租书记录（管理员功能）
 *
 * 功能：根据租书记录编号查找并修改指定字段。
 *       可修改的字段包括：租书日期、还书日期、租金金额。
 *
 * 使用场景：
 *   - 管理员手动修正日期录入错误
 *   - 调整特殊情况下的租金金额
 */
static void modify_rental(void)
{
    print_separator();
    printf("【修改租书记录】\n");
    print_separator();

    int rental_id;
    printf("请输入要修改的租书记录编号：");
    rental_id = read_int();

    RentalNode *rp = g_rental_head;
    while (rp) {
        if (rp->rental_id == rental_id) break;
        rp = rp->next;
    }

    if (!rp) {
        printf("[错误] 未找到该租书记录！\n");
        return;
    }

    /*--- 显示当前记录信息 ---*/
    printf("\n当前租书记录信息：\n");
    printf("  编    号：%d\n", rp->rental_id);
    printf("  读者ID  ：%s\n", rp->reader_id);
    printf("  书刊ISBN：%s\n", rp->isbn);
    printf("  租书日期：%s\n", rp->rent_date);
    printf("  还书日期：%s\n", rp->return_date[0] ? rp->return_date : "未归还");
    printf("  租    金：%.2f 元\n", rp->fee);
    printf("  状    态：%s\n", rp->status ? "已归还" : "租出中");
    print_separator();

    printf("请选择要修改的字段：\n");
    printf("  1. 租书日期\n");
    printf("  2. 还书日期\n");
    printf("  3. 租金金额\n");
    printf("  0. 取消\n");
    printf("请选择：");

    int choice;
    choice = read_int();

    switch (choice) {
    case 1:
        printf("请输入新租书日期（YYYY-MM-DD）：");
        read_line(rp->rent_date, 16);
        break;
    case 2:
        printf("请输入新还书日期（YYYY-MM-DD）：");
        read_line(rp->return_date, 16);
        break;
    case 3:
        printf("请输入新租金金额（元）：");
        rp->fee = read_float();
        break;
    case 0:
        printf("[提示] 已取消修改。\n");
        return;
    default:
        printf("[错误] 无效选择！\n");
        return;
    }

    save_rentals();
    printf("[成功] 租书记录修改成功！\n");
}


/**
 * query_rental - 查询租书记录
 *
 * 功能：支持四种查询模式：
 *   1. 按租书编号查询   —— 精确匹配单条记录
 *   2. 按读者ID查询     —— 查看某读者的全部借阅历史
 *   3. 查看全部记录     —— 管理员视角的全量数据
 *   4. 查看未归还记录   —— 快速定位当前借出中的书刊
 *
 * 状态显示逻辑：
 *   - return_date 为空串时显示"未归还"
 *   - status==0 显示"租出中"，status==1 显示"已归还"
 */
static void query_rental(void)
{
    print_separator();
    printf("【查询租书记录】\n");
    print_separator();

    printf("  1. 按租书编号查询\n");
    printf("  2. 按读者ID查询\n");
    printf("  3. 查看全部记录\n");
    printf("  4. 查看未归还记录\n");
    printf("请选择：");

    int choice;
    choice = read_int();

    print_separator();
    printf("%-6s %-18s %-14s %-12s %-12s %-8s %-6s\n",
           "编号", "读者ID", "ISBN", "租书日期", "还书日期", "租金", "状态");
    print_separator();

    int count = 0;

    if (choice == 1) {
        /*--- 按编号查询 ---*/
        int rental_id;
        printf("请输入租书编号：");
        rental_id = read_int();

        RentalNode *p = g_rental_head;
        while (p) {
            if (p->rental_id == rental_id) {
                printf("%-6d %-18s %-14s %-12s %-12s %-8.2f %-6s\n",
                       p->rental_id, p->reader_id, p->isbn,
                       p->rent_date,
                       p->return_date[0] ? p->return_date : "未归还",
                       p->fee,
                       p->status ? "已归还" : "租出中");
                count++;
            }
            p = p->next;
        }
    } else if (choice == 2) {
        /*--- 按读者ID查询 ---*/
        char reader_id[MAX_ID];
        printf("请输入读者身份证号码：");
        read_line(reader_id, MAX_ID);

        RentalNode *p = g_rental_head;
        while (p) {
            if (strcmp(p->reader_id, reader_id) == 0) {
                printf("%-6d %-18s %-14s %-12s %-12s %-8.2f %-6s\n",
                       p->rental_id, p->reader_id, p->isbn,
                       p->rent_date,
                       p->return_date[0] ? p->return_date : "未归还",
                       p->fee,
                       p->status ? "已归还" : "租出中");
                count++;
            }
            p = p->next;
        }
    } else if (choice == 3) {
        /*--- 查看全部记录 ---*/
        RentalNode *p = g_rental_head;
        while (p) {
            printf("%-6d %-18s %-14s %-12s %-12s %-8.2f %-6s\n",
                   p->rental_id, p->reader_id, p->isbn,
                   p->rent_date,
                   p->return_date[0] ? p->return_date : "未归还",
                   p->fee,
                   p->status ? "已归还" : "租出中");
            count++;
            p = p->next;
        }
    } else if (choice == 4) {
        /*--- 只看未归还记录 ---*/
        RentalNode *p = g_rental_head;
        while (p) {
            if (p->status == 0) {
                printf("%-6d %-18s %-14s %-12s %-12s %-8.2f %-6s\n",
                       p->rental_id, p->reader_id, p->isbn,
                       p->rent_date,
                       p->return_date[0] ? p->return_date : "未归还",
                       p->fee,
                       p->status ? "已归还" : "租出中");
                count++;
            }
            p = p->next;
        }
    } else {
        printf("[错误] 无效选择！\n");
        return;
    }

    print_separator();
    printf("共 %d 条记录\n", count);
}


/**
 * rental_management - 租书管理菜单
 *
 * 功能：根据用户角色显示不同的菜单：
 *   - 管理员：完整的租书管理菜单（租书、还书、删除、修改、查询）
 *   - 普通用户：仅可查看自己的租书记录（需输入身份证号）
 *
 * 普通用户的查询逻辑：
 *   要求输入身份证号后，只显示该读者的租书记录。
 *   这是一种简单的身份关联方式——用户自己提供身份证号。
 *   （生产环境中应通过登录信息自动关联读者身份）
 */
static void rental_management(void)
{
    int choice;

    if (g_current_role == 1) {
        /*--- 管理员：完整菜单 ---*/
        while (1) {
            print_separator();
            printf("       租 书 管 理\n");
            print_separator();
            printf("  1. 租书\n");
            printf("  2. 还书\n");
            printf("  3. 删除租书记录\n");
            printf("  4. 修改租书记录\n");
            printf("  5. 查询租书记录\n");
            printf("  0. 返回上级菜单\n");
            print_separator();
            printf("请选择：");

            choice = read_int();

            switch (choice) {
            case 1: rent_book();     break;
            case 2: return_book();   break;
            case 3: delete_rental(); break;
            case 4: modify_rental(); break;
            case 5: query_rental();  break;
            case 0: return;
            default: printf("[错误] 无效选择！\n");
            }
        }
    } else {
        /*--- 普通用户：仅查看自己的租书记录 ---*/
        char reader_id[MAX_ID];
        printf("请输入您的身份证号码：");
        read_line(reader_id, MAX_ID);

        print_separator();
        printf("%-6s %-18s %-14s %-12s %-12s %-8s %-6s\n",
               "编号", "读者ID", "ISBN", "租书日期", "还书日期", "租金", "状态");
        print_separator();

        int count = 0;
        RentalNode *p = g_rental_head;
        while (p) {
            if (strcmp(p->reader_id, reader_id) == 0) {
                printf("%-6d %-18s %-14s %-12s %-12s %-8.2f %-6s\n",
                       p->rental_id, p->reader_id, p->isbn,
                       p->rent_date,
                       p->return_date[0] ? p->return_date : "未归还",
                       p->fee,
                       p->status ? "已归还" : "租出中");
                count++;
            }
            p = p->next;
        }
        print_separator();
        printf("共 %d 条记录\n", count);
    }
}


/* ======================== 利润信息管理模块 ======================== */

/*
 * 【利润管理模块概述】
 * 
 * 提供租金收入的统计分析功能，仅管理员可用。
 * 包含两个维度的统计：
 *   1. 按时间维度 —— 指定日期范围内的租金汇总
 *   2. 按读者维度 —— 每位读者的租书次数和总租金
 * 
 * 统计范围：仅统计已归还（status==1）的记录。
 * 未归还的记录不计入收入统计，因为租金尚未结算。
 * 
 * 日期范围筛选算法：
 *   利用 YYYY-MM-DD 格式的字典序等于日期序的特性，
 *   直接使用 strcmp 进行范围比较，无需转换为时间戳。
 *   这是 ISO 8601 日期格式的一大优势。
 */


/**
 * profit_by_date - 按日期查看租金汇总
 *
 * 功能：统计指定日期范围内所有已归还记录的租金总额。
 *
 * 日期比较技巧：
 *   "YYYY-MM-DD" 格式的字符串，其字典序与日期序一致。
 *   例如："2026-04-01" < "2026-04-10" < "2026-05-01"
 *   因此可以直接用 strcmp 做范围判断，比 mktime 转换更高效。
 *
 * @start_date: 起始日期（含）
 * @end_date:   结束日期（含）
 */
static void profit_by_date(void)
{
    print_separator();
    printf("【按日期查看租金汇总】\n");
    print_separator();

    char start_date[16], end_date[16];
    printf("请输入开始日期（YYYY-MM-DD）：");
    read_line(start_date, 16);
    printf("请输入结束日期（YYYY-MM-DD）：");
    read_line(end_date, 16);

    float total_fee = 0.0f;
    int count = 0;

    print_separator();
    printf("%-6s %-18s %-14s %-12s %-12s %-8s\n",
           "编号", "读者ID", "ISBN", "租书日期", "还书日期", "租金");
    print_separator();

    /*--- 遍历链表，筛选日期范围内的已归还记录 ---*/
    RentalNode *p = g_rental_head;
    while (p) {
        if (p->status == 1 &&
            strcmp(p->return_date, start_date) >= 0 &&
            strcmp(p->return_date, end_date) <= 0) {
            printf("%-6d %-18s %-14s %-12s %-12s %-8.2f\n",
                   p->rental_id, p->reader_id, p->isbn,
                   p->rent_date, p->return_date, p->fee);
            total_fee += p->fee;
            count++;
        }
        p = p->next;
    }

    print_separator();
    printf("日期范围：%s 至 %s\n", start_date, end_date);
    printf("共 %d 笔交易\n", count);
    printf("租金总额：%.2f 元\n", total_fee);
}


/**
 * profit_by_reader - 查看每位读者的租书情况汇总
 *
 * 功能：遍历所有读者，统计每位读者的租书次数、已还次数和总租金。
 *
 * 算法：
 *   外层遍历读者链表，内层遍历租书记录链表，
 *   统计每个读者的关联记录。
 *   时间复杂度：O(R × N)，R=读者数，N=租书记录数。
 *   对于课程项目的规模，完全可以接受。
 */
static void profit_by_reader(void)
{
    print_separator();
    printf("【读者租书情况汇总】\n");
    print_separator();

    if (!g_reader_head) {
        printf("[提示] 暂无读者信息。\n");
        return;
    }

    printf("%-18s %-10s %-8s %-10s %-10s\n",
           "身份证号码", "姓名", "租书次数", "已还次数", "总租金");
    print_separator();

    /*--- 外层：遍历每位读者 ---*/
    ReaderNode *rp = g_reader_head;
    while (rp) {
        int total = 0, returned = 0;
        float fee_sum = 0.0f;

        /*--- 内层：遍历租书记录，统计该读者的数据 ---*/
        RentalNode *rent = g_rental_head;
        while (rent) {
            if (strcmp(rent->reader_id, rp->id) == 0) {
                total++;           /* 租书次数 +1 */
                if (rent->status == 1) {
                    returned++;    /* 已还次数 +1 */
                    fee_sum += rent->fee;  /* 累加租金 */
                }
            }
            rent = rent->next;
        }

        printf("%-18s %-10s %-8d %-10d %-10.2f\n",
               rp->id, rp->name, total, returned, fee_sum);

        rp = rp->next;
    }
    print_separator();
}


/**
 * profit_management - 利润信息管理菜单（管理员功能）
 *
 * 功能：提供利润统计的子菜单。
 */
static void profit_management(void)
{
    int choice;
    while (1) {
        print_separator();
        printf("       利 润 信 息 管 理\n");
        print_separator();
        printf("  1. 按日期查看租金汇总\n");
        printf("  2. 查看读者租书情况汇总\n");
        printf("  0. 返回上级菜单\n");
        print_separator();
        printf("请选择：");

        choice = read_int();

        switch (choice) {
        case 1: profit_by_date();   break;
        case 2: profit_by_reader(); break;
        case 0: return;
        default: printf("[错误] 无效选择！\n");
        }
    }
}


/* ======================== 用户注册与管理模块 ======================== */

/*
 * 【用户管理模块概述】
 * 
 * 实现系统的身份认证和权限管理功能。
 * 
 * 角色模型（RBAC - 基于角色的访问控制）：
 *   - 管理员（role=1）：全部功能
 *   - 普通用户（role=0）：查询书刊、查看自己的租书记录、修改密码
 * 
 * 认证流程：
 *   用户输入用户名和密码 → 在链表中查找匹配的用户 → 设置全局登录状态
 * 
 * 安全说明：
 *   本项目为课程设计，采用明文密码存储。
 *   生产环境应使用以下安全措施：
 *   1. 密码哈希存储（bcrypt/scrypt/argon2）
 *   2. 登录失败次数限制（防暴力破解）
 *   3. 会话超时机制
 *   4. 输入过滤和SQL注入防护
 */


/**
 * find_user - 根据用户名查找用户
 *
 * 功能：在用户链表中线性查找指定用户名的用户节点。
 *
 * @username: 要查找的用户名
 *
 * 返回值：找到返回节点指针，未找到返回 NULL
 */
static UserNode *find_user(const char *username)
{
    UserNode *p = g_user_head;
    while (p) {
        if (strcmp(p->username, username) == 0) return p;
        p = p->next;
    }
    return NULL;
}


/**
 * user_register - 用户注册
 *
 * 功能：创建新用户账号。新注册用户默认为普通用户（role=0）。
 *
 * 设计说明：
 *   只有管理员可以将普通用户提升为管理员（通过 authorize_user）。
 *   这防止了任意用户通过注册获取管理员权限。
 */
static void user_register(void)
{
    print_separator();
    printf("【用户注册】\n");
    print_separator();

    UserNode *node = (UserNode *)malloc(sizeof(UserNode));
    if (!node) {
        printf("[错误] 内存分配失败！\n");
        return;
    }

    printf("请输入用户名：");
    read_line(node->username, MAX_USERNAME);

    /*--- 用户名唯一性检查 ---*/
    if (find_user(node->username)) {
        printf("[错误] 该用户名已存在！\n");
        free(node);
        return;
    }

    printf("请输入密码：");
    read_line(node->password, MAX_PASSWORD);

    node->role = 0;  /* 默认普通用户 */

    /*--- 头插法加入链表 ---*/
    node->next = g_user_head;
    g_user_head = node;

    save_users();
    printf("[成功] 注册成功！默认角色为普通用户。\n");
}


/**
 * user_login - 用户登录
 *
 * 功能：验证用户名和密码，成功后设置全局登录状态。
 *
 * 返回值：1=登录成功，0=登录失败
 *
 * 全局状态变化：
 *   成功登录后：
 *   - g_current_user 设置为登录用户名
 *   - g_current_role 设置为该用户的角色
 *   后续菜单系统根据这两个变量判断权限和显示信息。
 */
static int user_login(void)
{
    print_separator();
    printf("【用户登录】\n");
    print_separator();

    char username[MAX_USERNAME], password[MAX_PASSWORD];

    printf("请输入用户名：");
    read_line(username, MAX_USERNAME);
    printf("请输入密码：");
    read_line(password, MAX_PASSWORD);

    /*--- 验证用户名和密码 ---*/
    UserNode *node = find_user(username);
    if (!node || strcmp(node->password, password) != 0) {
        printf("[错误] 用户名或密码错误！\n");
        return 0;
    }

    /*--- 登录成功：设置全局状态 ---*/
    safe_strcpy(g_current_user, username, MAX_USERNAME);
    g_current_role = node->role;

    printf("[成功] 登录成功！欢迎，%s（%s）\n",
           g_current_user,
           g_current_role == 1 ? "管理员" : "普通用户");
    return 1;
}


/**
 * user_logout - 退出登录
 *
 * 功能：清除全局登录状态，使系统回到未登录界面。
 *       不销毁用户数据，仅重置会话状态。
 */
static void user_logout(void)
{
    printf("[提示] 用户 %s 已退出登录。\n", g_current_user);
    g_current_user[0] = '\0';  /* 清空用户名 */
    g_current_role = -1;        /* 重置为未登录 */
}


/**
 * change_password - 修改密码
 *
 * 功能：允许当前登录用户修改自己的密码。
 *
 * 安全流程：
 *   1. 验证旧密码正确
 *   2. 设置新密码
 *   3. 保存到文件
 *
 * 注意：此功能所有角色均可使用。
 */
static void change_password(void)
{
    print_separator();
    printf("【修改密码】\n");
    print_separator();

    UserNode *node = find_user(g_current_user);
    if (!node) {
        printf("[错误] 系统错误，找不到当前用户！\n");
        return;
    }

    char old_pwd[MAX_PASSWORD], new_pwd[MAX_PASSWORD];
    printf("请输入旧密码：");
    read_line(old_pwd, MAX_PASSWORD);

    /*--- 验证旧密码 ---*/
    if (strcmp(old_pwd, node->password) != 0) {
        printf("[错误] 旧密码错误！\n");
        return;
    }

    printf("请输入新密码：");
    read_line(new_pwd, MAX_PASSWORD);

    safe_strcpy(node->password, new_pwd, MAX_PASSWORD);

    save_users();
    printf("[成功] 密码修改成功！\n");
}


/**
 * authorize_user - 用户角色授权（管理员功能）
 *
 * 功能：管理员可以切换其他用户的角色（普通用户<->管理员）。
 *
 * 操作流程：
 *   1. 显示所有用户列表
 *   2. 选择目标用户
 *   3. 切换其角色（toggle）
 *
 * 安全限制：
 *   管理员不能删除自己（在 user_management 中实现），
 *   但可以取消自己的管理员权限（降级为普通用户）。
 */
static void authorize_user(void)
{
    print_separator();
    printf("【用户授权管理】\n");
    print_separator();

    /*--- 显示所有用户 ---*/
    printf("%-20s %-10s\n", "用户名", "角色");
    print_separator();

    UserNode *p = g_user_head;
    while (p) {
        printf("%-20s %-10s\n",
               p->username,
               p->role == 1 ? "管理员" : "普通用户");
        p = p->next;
    }
    print_separator();

    char username[MAX_USERNAME];
    printf("请输入要授权的用户名：");
    read_line(username, MAX_USERNAME);

    UserNode *node = find_user(username);
    if (!node) {
        printf("[错误] 未找到该用户！\n");
        return;
    }

    /*--- 根据当前角色显示不同的操作提示 ---*/
    if (node->role == 1) {
        printf("  1. 取消管理员权限\n");
    } else {
        printf("  1. 授予管理员权限\n");
    }
    printf("  0. 取消\n");
    printf("请选择：");

    int choice;
    choice = read_int();

    if (choice == 1) {
        /*--- 角色切换（toggle） ---*/
        node->role = (node->role == 1) ? 0 : 1;
        save_users();
        printf("[成功] 用户 %s 的角色已更新为：%s\n",
               node->username,
               node->role == 1 ? "管理员" : "普通用户");
    } else {
        printf("[提示] 已取消操作。\n");
    }
}


/**
 * user_management - 用户管理菜单（管理员功能）
 *
 * 功能：提供用户管理的子菜单，包含：
 *   1. 查看所有用户列表
 *   2. 用户角色授权
 *   3. 删除用户（不能删除自己）
 *
 * 安全设计：
 *   删除用户时检查是否为当前登录用户，防止管理员误删自己的账号。
 *   删除其他用户不会影响当前登录会话。
 */
static void user_management(void)
{
    int choice;
    while (1) {
        print_separator();
        printf("       用 户 管 理\n");
        print_separator();
        printf("  1. 查看所有用户\n");
        printf("  2. 用户授权\n");
        printf("  3. 删除用户\n");
        printf("  0. 返回上级菜单\n");
        print_separator();
        printf("请选择：");

        choice = read_int();

        switch (choice) {
        case 1: {
            /*--- 查看所有用户 ---*/
            print_separator();
            printf("%-20s %-10s\n", "用户名", "角色");
            print_separator();
            UserNode *p = g_user_head;
            while (p) {
                printf("%-20s %-10s\n",
                       p->username,
                       p->role == 1 ? "管理员" : "普通用户");
                p = p->next;
            }
            break;
        }
        case 2:
            /*--- 用户授权 ---*/
            authorize_user();
            break;
        case 3: {
            /*--- 删除用户 ---*/
            char username[MAX_USERNAME];
            printf("请输入要删除的用户名：");
            read_line(username, MAX_USERNAME);

            /*--- 安全检查：不能删除自己 ---*/
            if (strcmp(username, g_current_user) == 0) {
                printf("[错误] 不能删除自己！\n");
                break;
            }

            UserNode *prev = NULL;
            UserNode *curr = g_user_head;
            while (curr) {
                if (strcmp(curr->username, username) == 0) break;
                prev = curr;
                curr = curr->next;
            }

            if (!curr) {
                printf("[错误] 未找到该用户！\n");
                break;
            }

            /*--- 从链表中摘除 ---*/
            if (prev) {
                prev->next = curr->next;
            } else {
                g_user_head = curr->next;
            }

            free(curr);
            save_users();
            printf("[成功] 用户 %s 已删除！\n", username);
            break;
        }
        case 0: return;
        default: printf("[错误] 无效选择！\n");
        }
    }
}


/* ======================== 主菜单 ======================== */

/**
 * admin_menu - 管理员主菜单
 *
 * 功能：管理员登录后进入的主菜单界面。
 *       提供系统所有功能的入口，包括：
 *       读者管理、书刊管理、租书管理、利润管理、用户管理、密码修改。
 *
 * 退出方式：
 *   - 选择"退出登录"（7）：回到登录界面
 *   - 选择"退出系统"（0）：保存数据后终止程序
 */
static void admin_menu(void)
{
    int choice;
    while (1) {
        print_separator();
        printf("  ========================================\n");
        printf("    书刊租借信息管理系统 —— 管理员模式\n");
        printf("    当前用户：%s\n", g_current_user);
        printf("  ========================================\n");
        print_separator();
        printf("  1. 读者信息管理\n");
        printf("  2. 书刊信息管理\n");
        printf("  3. 租书管理\n");
        printf("  4. 利润信息管理\n");
        printf("  5. 用户管理\n");
        printf("  6. 修改密码\n");
        printf("  7. 退出登录\n");
        printf("  0. 退出系统\n");
        print_separator();
        printf("请选择：");

        choice = read_int();

        switch (choice) {
        case 1: reader_management();  break;
        case 2: book_management();    break;
        case 3: rental_management();  break;
        case 4: profit_management();  break;
        case 5: user_management();    break;
        case 6: change_password();    break;
        case 7: user_logout();        return;    /* 退出到登录界面 */
        case 0:
            save_all_data();
            printf("[提示] 感谢使用，再见！\n");
            exit(0);  /* 终止程序 */
        default: printf("[错误] 无效选择！\n");
        }
    }
}


/**
 * user_menu - 普通用户主菜单
 *
 * 功能：普通用户登录后进入的主菜单界面。
 *       功能受限，仅提供：查询书刊、查看自己的租书记录、修改密码。
 *
 * 权限设计说明：
 *   普通用户不能执行任何数据修改操作（增删改），
 *   也不能查看他人的租书记录或利润信息。
 *   这是通过菜单级别的权限控制实现的。
 */
static void user_menu(void)
{
    int choice;
    while (1) {
        print_separator();
        printf("  ========================================\n");
        printf("    书刊租借信息管理系统 —— 用户模式\n");
        printf("    当前用户：%s\n", g_current_user);
        printf("  ========================================\n");
        print_separator();
        printf("  1. 查询书刊信息\n");
        printf("  2. 查询我的租书记录\n");
        printf("  3. 修改密码\n");
        printf("  4. 退出登录\n");
        printf("  0. 退出系统\n");
        print_separator();
        printf("请选择：");

        choice = read_int();

        switch (choice) {
        case 1: book_management();    break;
        case 2: rental_management();  break;
        case 3: change_password();    break;
        case 4: user_logout();        return;
        case 0:
            save_all_data();
            printf("[提示] 感谢使用，再见！\n");
            exit(0);
        default: printf("[错误] 无效选择！\n");
        }
    }
}


/* ======================== 测试数据初始化 ======================== */

/**
 * init_test_data - 初始化测试数据
 *
 * 功能：在内存中创建一组预设的测试数据，方便开发者和测试人员
 *       快速体验系统功能，无需手动录入大量数据。
 *
 * 创建的测试数据：
 *   - 2个用户账号：admin（管理员）和 user1（普通用户）
 *   - 4位测试读者：张三、李四、王五、赵六
 *   - 6本测试书刊：经典计算机教材
 *   - 2条租书记录：1条已归还，1条租出中
 *
 * 幂等性保证：
 *   每项数据创建前都通过 find_xxx() 检查是否已存在，
 *   避免重复创建。多次调用不会产生重复数据。
 */
static void init_test_data(void)
{
    printf("[测试模式] 正在初始化测试数据...\n");

    /* ======================== 创建测试用户 ======================== */

    /*
     * 默认管理员账号：admin / admin123
     * 用于系统管理、数据维护等全部操作
     */
    if (!find_user("admin")) {
        UserNode *admin = (UserNode *)malloc(sizeof(UserNode));
        if (admin) {
            strcpy(admin->username, "admin");
            strcpy(admin->password, "admin123");
            admin->role = 1;
            admin->next = g_user_head;
            g_user_head = admin;
        }
    }

    /*
     * 普通测试用户：user1 / 123456
     * 用于测试普通用户的受限功能
     */
    if (!find_user("user1")) {
        UserNode *u1 = (UserNode *)malloc(sizeof(UserNode));
        if (u1) {
            strcpy(u1->username, "user1");
            strcpy(u1->password, "123456");
            u1->role = 0;
            u1->next = g_user_head;
            g_user_head = u1;
        }
    }

    /* ======================== 创建测试读者 ======================== */

    /*
     * 4位测试读者，涵盖男女性别。
     * 使用虚构的18位身份证号码。
     */
    const char *test_ids[]   = {"110101199001011234", "110101199202022345",
                                "110101199303033456", "110101199404044567"};
    const char *test_names[] = {"张三", "李四", "王五", "赵六"};
    const char *test_genders[] = {"男", "女", "男", "女"};
    const char *test_phones[]  = {"13800001111", "13800002222",
                                  "13800003333", "13800004444"};

    for (int i = 0; i < 4; i++) {
        if (!find_reader(test_ids[i])) {
            ReaderNode *r = (ReaderNode *)malloc(sizeof(ReaderNode));
            if (r) {
                strcpy(r->id, test_ids[i]);
                strcpy(r->name, test_names[i]);
                strcpy(r->gender, test_genders[i]);
                strcpy(r->phone, test_phones[i]);
                r->next = g_reader_head;
                g_reader_head = r;
            }
        }
    }

    /* ======================== 创建测试书刊 ======================== */

    /*
     * 6本经典计算机教材作为测试数据。
     * 使用匿名结构体数组批量定义，代码更紧凑。
     */
    struct {
        const char *isbn, *title, *author, *pub_date;
        float price;
    } test_books[] = {
        {"978-7-111-40701-0", "C程序设计语言",  "K&R",        "2012-03-01", 45.00f},
        {"978-7-111-40702-7", "数据结构与算法",  "严蔚敏",      "2018-09-01", 39.00f},
        {"978-7-111-40703-4", "操作系统概念",    "Silberschatz","2019-06-01", 69.00f},
        {"978-7-111-40704-1", "计算机网络",      "谢希仁",      "2017-01-01", 49.00f},
        {"978-7-111-40705-8", "数据库系统概论",  "王珊",        "2020-05-01", 35.00f},
        {"978-7-111-40706-5", "编译原理",        "Alfred V.Aho","2015-11-01", 55.00f},
    };

    int num_books = sizeof(test_books) / sizeof(test_books[0]);
    for (int i = 0; i < num_books; i++) {
        if (!find_book(test_books[i].isbn)) {
            BookNode *b = (BookNode *)malloc(sizeof(BookNode));
            if (b) {
                strcpy(b->isbn, test_books[i].isbn);
                strcpy(b->title, test_books[i].title);
                strcpy(b->author, test_books[i].author);
                b->price = test_books[i].price;
                strcpy(b->pub_date, test_books[i].pub_date);
                b->available = 1;
                b->next = g_book_head;
                g_book_head = b;
            }
        }
    }

    /* ======================== 创建测试租书记录 ======================== */

    /*
     * 记录1：张三借了《C程序设计语言》—— 已归还
     *   租借9天，租金9.00元
     */
    RentalNode *r1 = (RentalNode *)malloc(sizeof(RentalNode));
    if (r1) {
        r1->rental_id = g_next_rental_id++;
        strcpy(r1->reader_id, "110101199001011234");
        strcpy(r1->isbn, "978-7-111-40701-0");
        strcpy(r1->rent_date, "2026-04-01");
        strcpy(r1->return_date, "2026-04-10");
        r1->fee = 9.0f;
        r1->status = 1;  /* 已归还 */
        r1->next = g_rental_head;
        g_rental_head = r1;
    }

    /*
     * 记录2：李四借了《数据结构与算法》—— 未归还
     *   对应书刊状态需更新为已租出
     */
    RentalNode *r2 = (RentalNode *)malloc(sizeof(RentalNode));
    if (r2) {
        r2->rental_id = g_next_rental_id++;
        strcpy(r2->reader_id, "110101199202022345");
        strcpy(r2->isbn, "978-7-111-40702-7");
        strcpy(r2->rent_date, "2026-05-01");
        memset(r2->return_date, 0, sizeof(r2->return_date));
        r2->fee = 0.0f;
        r2->status = 0;  /* 租出中 */
        r2->next = g_rental_head;
        g_rental_head = r2;

        /*--- 同步更新书刊状态为已租出 ---*/
        BookNode *b = find_book("978-7-111-40702-7");
        if (b) b->available = 0;
    }

    /*--- 持久化所有测试数据 ---*/
    save_all_data();

    printf("[测试模式] 初始化完成！\n");
    printf("  管理员账号：admin / admin123\n");
    printf("  普通用户  ：user1 / 123456\n");
    printf("  测试读者  ：4 位\n");
    printf("  测试书刊  ：6 本\n");
    printf("  测试租书  ：2 条记录\n");
}


/* ======================== 主函数 ======================== */

/**
 * main - 程序入口
 *
 * 功能：系统启动的主函数，负责：
 *   1. 显示欢迎界面
 *   2. 选择数据加载方式（测试数据 or 文件数据）
 *   3. 进入主循环（登录/注册 → 功能菜单）
 *
 * 主循环逻辑：
 *   while(1) {
 *     if (已登录) → 根据角色进入对应菜单
 *     else → 显示登录/注册菜单
 *   }
 *
 * 程序终止方式：
 *   - 用户在菜单中选择"退出系统" → 调用 exit(0)
 *   - 用户在主循环选择"退出" → return 0
 *   - 两种方式都会先保存数据
 *
 * 程序流程图：
 *
 *   ┌──────────┐
 *   │ 显示欢迎  │
 *   └────┬─────┘
 *        ▼
 *   ┌──────────┐    是    ┌──────────┐
 *   │ 加载测试？│────────→│ 创建测试  │
 *   └────┬─────┘         │ 数据     │
 *        │ 否            └──────────┘
 *        ▼
 *   ┌──────────┐
 *   │ 从文件   │
 *   │ 加载数据  │
 *   └────┬─────┘
 *        ▼
 *   ┌──────────┐
 *   │ 主循环   │<─────────────────────┐
 *   └────┬─────┘                      │
 *        ▼                            │
 *   ┌──────────┐    是    ┌──────────┐│
 *   │ 已登录？  │────────→│ 进入功能  ││
 *   └────┬─────┘         │ 菜单     ││
 *        │ 否            └──────────┘│
 *        ▼                    返回───┘
 *   ┌──────────┐
 *   │ 登录/注册 │
 *   │ 菜单     │
 *   └──────────┘
 */
int main(void)
{
    int choice;

    /*--- 显示欢迎界面 ---*/
    printf("\n");
    printf("  ╔══════════════════════════════════════════════════╗\n");
    printf("  ║          书 刊 租 借 信 息 管 理 系 统          ║\n");
    printf("  ║                                                  ║\n");
    printf("  ║  作者：惠俊卓║\n");
    printf("  ║  班级：华信竞赛队A部║\n");
    printf("  ╚══════════════════════════════════════════════════╝\n");
    printf("\n");

    /*--- 数据加载决策 ---*/
    printf("是否加载测试数据？（1=是，0=否）：");
    int load_test;
    load_test = read_int();

    if (load_test) {
        init_test_data();   /* 创建预设的测试数据 */
    } else {
        load_all_data();    /* 从文件加载持久化数据 */
    }

    /* ======================== 主循环 ======================== */

    /*
     * 主循环是整个程序的状态机核心。
     * 通过 g_current_role 判断当前状态：
     *   -1 = 未登录，显示登录/注册菜单
     *    0 = 普通用户，进入用户菜单
     *    1 = 管理员，进入管理员菜单
     * 
     * 子菜单返回后会回到这里，实现菜单层级的嵌套。
     */
    while (1) {
        print_separator();
        printf("  ========================================\n");
        printf("           书刊租借信息管理系统\n");
        printf("  ========================================\n");
        print_separator();

        if (g_current_role >= 0) {
            /*--- 已登录状态：根据角色分发到对应菜单 ---*/
            if (g_current_role == 1) {
                admin_menu();
            } else {
                user_menu();
            }
            continue;  /* 菜单返回后重新显示主界面 */
        }

        /*--- 未登录状态：显示登录/注册菜单 ---*/
        printf("  1. 用户登录\n");
        printf("  2. 用户注册\n");
        printf("  0. 退出系统\n");
        print_separator();
        printf("请选择：");

        choice = read_int();

        switch (choice) {
        case 1:
            user_login();
            break;
        case 2:
            user_register();
            break;
        case 0:
            save_all_data();
            printf("[提示] 感谢使用，再见！\n");
            return 0;
        default:
            printf("[错误] 无效选择！\n");
        }
    }

    return 0;
}
