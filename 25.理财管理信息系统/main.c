/* ╔══════════════════════════════════════════════════════════════════════════════╗
 * ║                                                                            ║
 * ║      ██████╗ ██████╗  ██████╗      ██╗███████╗ ██████╗████████╗           ║
 * ║      ██╔══██╗██╔══██╗██╔═══██╗     ██║██╔════╝██╔════╝╚══██╔══╝           ║
 * ║      ██████╔╝██████╔╝██║   ██║     ██║█████╗  ██║        ██║              ║
 * ║      ██╔═══╝ ██╔══██╗██║   ██║██   ██║██╔══╝  ██║        ██║              ║
 * ║      ██║     ██║  ██║╚██████╔╝╚█████╔╝███████╗╚██████╗   ██║              ║
 * ║      ╚═╝     ╚═╝  ╚═╝ ╚═════╝  ╚════╝ ╚══════╝ ╚═════╝   ╚═╝              ║
 * ║                                                                            ║
 * ║          ╔═══════════════════════════════════════════╗                     ║
 * ║          ║     理 财 管 理 信 息 系 统 v1.0         ║                     ║
 * ║          ║     Family Financial Management System    ║                     ║
 * ║          ╚═══════════════════════════════════════════╝                     ║
 * ║                                                                            ║
 * ║  项目描述：                                                                 ║
 * ║      一个基于C语言的控制台家庭理财管理系统，提供完整的家庭财务              ║
 * ║      管理功能，涵盖成员管理、收支分类、收支记录、储蓄账户、               ║
 * ║      借还钱跟踪以及多维度理财分析报表。                                    ║
 * ║                                                                            ║
 * ║  核心技术：                                                                 ║
 * ║      - 数据结构：单链表（Singly Linked List）                              ║
 * ║      - 持久化：定长结构体二进制文件读写（fwrite/fread）                    ║
 * ║      - ID管理：自增主键 + 加载时同步计数器，保证全局唯一                   ║
 * ║      - 内存管理：动态分配（malloc）+ 退出前统一释放（free_all）            ║
 * ║                                                                            ║
 * ║  模块划分：                                                                 ║
 * ║      ┌──────────────────────────────────────────────────────────────┐      ║
 * ║      │  模块名称          │  数据文件          │  核心功能          │      ║
 * ║      ├──────────────────────────────────────────────────────────────┤      ║
 * ║      │  登录验证          │  (硬编码)          │  身份认证          │      ║
 * ║      │  家庭成员管理      │  members.dat       │  成员CRUD          │      ║
 * ║      │  收支类别管理      │  categories.dat    │  类别CRUD          │      ║
 * ║      │  收支记录管理      │  records.dat       │  记录CRUD          │      ║
 * ║      │  储蓄账户管理      │  savings.dat       │  账户+存取款        │      ║
 * ║      │  借还钱管理        │  loans.dat         │  借贷+还款          │      ║
 * ║      │  理财分析报表      │  (内存计算)        │  多维度统计        │      ║
 * ║      └──────────────────────────────────────────────────────────────┘      ║
 * ║                                                                            ║
 * ║  编译方式：gcc -std=c99 -Wall -Wextra -o main main.c -lm                  ║
 * ║  运行平台：Windows / Linux / macOS                                         ║
 * ║                                                                            ║
 * ╚══════════════════════════════════════════════════════════════════════════════╝ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ======================== 宏定义与全局常量 ========================
 *
 * 设计说明：
 *   - MAX_STR (64字节)：用于姓名、角色、银行名等短字符串
 *   - MAX_DESC (128字节)：用于备注描述等较长文本
 *   - 文件名常量：5个数据文件对应5个管理模块，使用 .dat 二进制格式
 *   - LINE：UI装饰分隔线，统一视觉风格
 *
 * 选择64/128字节的原因：
 *   - 中文字符在UTF-8编码下占3字节，64字节可容纳约20个中文字符
 *   - 覆盖绝大多数实际场景（姓名、银行名等一般不超过10个字）
 *   - 避免过度浪费内存（定长结构体中每个字段都占用固定空间）
 */

#define MAX_STR       64      /* 通用字符串缓冲区大小（姓名、角色等） */
#define MAX_DESC      128     /* 备注描述缓冲区大小（较长文本字段）   */
#define FILE_MEMBERS  "members.dat"     /* 成员数据持久化文件路径   */
#define FILE_CATS     "categories.dat"  /* 类别数据持久化文件路径   */
#define FILE_RECORDS  "records.dat"     /* 收支记录持久化文件路径   */
#define FILE_SAVINGS  "savings.dat"     /* 储蓄账户持久化文件路径   */
#define FILE_LOANS    "loans.dat"       /* 借贷记录持久化文件路径   */
#define LINE          "────────────────────────────────────────────────────────"

/* ======================== 数据结构定义 ========================
 *
 * 架构设计：
 *   本系统采用"每个功能模块一个独立单链表"的设计模式，共5条链表。
 *   每个节点包含：
 *     - 数据域：id（自增主键）+ 业务字段 + char数组
 *     - 指针域：next 指向同类型下一个节点
 *
 * 为什么选择单链表而非数组：
 *   1. 动态大小：无需预先估计最大记录数，按需分配内存
 *   2. 插入/删除高效：O(1) 头插法插入，O(n) 删除（需遍历查找）
 *   3. 课程教学价值：链表是C语言数据结构教学的核心内容
 *
 * 文件存储策略：
 *   - 使用 fwrite/fread 进行定长结构体的二进制I/O
 *   - 保存时忽略 next 指针（它在文件中无意义）
 *   - 加载时从文件读取数据，尾插法重建链表，同时同步ID计数器
 *   - 注意：此方法依赖于结构体内存布局的一致性，不跨平台安全
 *     （不同编译器的对齐策略可能导致 sizeof 不同，仅供学习使用）
 */

/* ─── 家庭成员节点 ───
 * 功能：记录每个家庭成员的基本信息
 * 关联：被 Record 结构体通过 member_id 引用（外键关系）
 */
typedef struct Member {
    int    id;                      /* 成员编号（主键，自增，从1开始） */
    char   name[MAX_STR];           /* 姓名（如：张父、张母）         */
    char   role[MAX_STR];           /* 角色（如：父亲、母亲、子女）   */
    struct Member *next;            /* 链表下一节点指针（尾节点为NULL）*/
} Member;

/* ─── 收支类别节点 ───
 * 功能：定义收入/支出的分类体系，如"工资"属于收入类，"餐饮"属于支出类
 * 关联：被 Record 结构体通过 category_id 引用（外键关系）
 */
typedef struct Category {
    int    id;                      /* 类别编号（主键，自增，从1开始） */
    char   name[MAX_STR];           /* 类别名称（如：工资、餐饮）     */
    int    type;                    /* 类型标识：0=支出, 1=收入        */
    struct Category *next;          /* 链表下一节点指针                 */
} Category;

/* ─── 收支记录节点 ───
 * 功能：记录家庭的每一笔收入或支出明细，是系统的核心数据实体
 * 关联：member_id → Member.id, category_id → Category.id（外键）
 * 注意：此处未做外键约束检查，依赖用户输入正确的编号
 */
typedef struct Record {
    int    id;                      /* 记录编号（主键，自增，从1开始） */
    char   date[MAX_STR];           /* 日期，格式严格为 "yyyy-mm-dd"   */
    int    member_id;               /* 关联成员编号（外键→Member.id）  */
    int    category_id;             /* 关联类别编号（外键→Category.id）*/
    int    type;                    /* 类型标识：0=支出, 1=收入        */
    double amount;                  /* 金额（单位：元，保留两位小数）  */
    char   desc[MAX_DESC];          /* 备注说明（如：一月工资）        */
    struct Record *next;            /* 链表下一节点指针                 */
} Record;

/* ─── 储蓄账户节点 ───
 * 功能：管理家庭的银行储蓄账户信息，支持活期/定期两种类型
 * 设计：将账户信息与余额合并存储，简化数据模型
 */
typedef struct Saving {
    int    id;                      /* 账户编号（主键，自增，从1开始） */
    char   bank[MAX_STR];           /* 银行名称（如：工商银行）        */
    char   account[MAX_STR];        /* 账号（脱敏显示，如：6222-XXXX） */
    int    type;                    /* 账户类型：0=活期, 1=定期        */
    double balance;                 /* 当前余额（单位：元）            */
    double rate;                    /* 年利率（单位：%，如2.25）       */
    char   date[MAX_STR];           /* 开户/存入日期，格式 yyyy-mm-dd  */
    struct Saving *next;            /* 链表下一节点指针                 */
} Saving;

/* ─── 借贷记录节点 ───
 * 功能：记录借出/借入的资金信息，跟踪还款进度
 * 设计要点：
 *   - amount：借贷时的总金额
 *   - remaining：随还款递减，初始值 = amount
 *   - settled：当 remaining ≤ 0.001 时自动置1（浮点数epsilon比较）
 */
typedef struct Loan {
    int    id;                      /* 记录编号（主键，自增，从1开始） */
    char   person[MAX_STR];         /* 对方姓名（如：李明、王芳）     */
    int    type;                    /* 借贷方向：0=借出, 1=借入        */
    double amount;                  /* 借贷总金额（单位：元）          */
    double remaining;               /* 剩余未还金额（随还款递减）      */
    char   date[MAX_STR];           /* 借贷日期，格式 yyyy-mm-dd       */
    int    settled;                 /* 结清状态：0=未结清, 1=已结清    */
    struct Loan *next;              /* 链表下一节点指针                 */
} Loan;


/* ======================== 全局变量 ========================
 *
 * 设计说明：
 *   使用5个静态全局链表头指针管理5类数据，5个ID计数器保证主键唯一性。
 *
 * 为什么使用全局变量：
 *   1. 简化函数间数据传递——所有模块函数直接访问链表头指针
 *   2. 适合本项目的规模和复杂度（课程设计级别）
 *   3. static 限制作用域为本文件，避免命名冲突
 *
 * ID计数器策略：
 *   - 初始值为1，每次分配新节点时先使用当前值，再自增（g_mid++）
 *   - 从文件加载时，扫描所有节点的id，取 max(id)+1 同步计数器
 *   - 这保证了即使删除中间节点，新分配的ID也不会与已有ID冲突
 */

static Member   *g_members   = NULL;    /* 成员链表头指针     */
static Category *g_cats      = NULL;    /* 类别链表头指针     */
static Record   *g_records   = NULL;    /* 收支记录链表头指针 */
static Saving   *g_savings   = NULL;    /* 储蓄账户链表头指针 */
static Loan     *g_loans     = NULL;    /* 借贷记录链表头指针 */

static int g_mid = 1;   /* 成员ID自增计数器（下一个可用ID） */
static int g_cid = 1;   /* 类别ID自增计数器                 */
static int g_rid = 1;   /* 记录ID自增计数器                 */
static int g_sid = 1;   /* 储蓄ID自增计数器                 */
static int g_lid = 1;   /* 借贷ID自增计数器                 */


/* ======================== 工具函数模块 ========================
 *
 * 本模块提供系统所需的通用基础设施函数：
 *   - 字符串安全操作（防止缓冲区溢出）
 *   - 输入输出辅助（安全读取、界面装饰）
 *   - 链表查找辅助（根据ID反查名称）
 *
 * 设计原则：
 *   所有工具函数均为 static，仅在本文件内可见，
 *   避免对外暴露实现细节。
 */

/*
 * safe_strcpy - 安全字符串拷贝
 *
 * 功能：将 src 拷贝到 dst，最多拷贝 size-1 个字符，并确保 dst 以 '\0' 结尾。
 *       这是对标准 strncpy 的封装，解决了 strncpy 不自动追加终止符的问题。
 *
 * 参数：
 *   dst  - 目标缓冲区（不可为NULL）
 *   src  - 源字符串（不可为NULL）
 *   size - 目标缓冲区的总大小（含 '\0' 空间）
 *
 * 安全性：即使 src 长度 ≥ size，也能保证 dst 不会越界且以 '\0' 结尾。
 */
static void safe_strcpy(char *dst, const char *src, int size)
{
    strncpy(dst, src, size - 1);
    dst[size - 1] = '\0';
}

/*
 * clear_buf - 清空标准输入缓冲区
 *
 * 功能：读取并丢弃 stdin 中当前行的剩余所有字符，
 *       直到遇到换行符 '\n' 或文件结束符 EOF。
 *
 * 使用场景：
 *   scanf 读取后缓冲区可能残留 '\n' 或其他字符，
 *   若不清空，后续 fgets 会读到残留数据导致输入异常。
 *
 * 注意：此函数会阻塞直到遇到换行符，在交互式程序中是预期行为。
 */
static void clear_buf(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;   /* 持续读取并丢弃，直到行尾或EOF */
}

/*
 * print_line - 打印装饰分隔线
 *
 * 功能：在控制台输出一条视觉分隔线，用于美化界面层次感。
 */
static void print_line(void)
{
    printf("  %s\n", LINE);
}

/*
 * print_title - 打印带装饰的模块标题
 *
 * 功能：以 "分隔线 + ★ 标题 ★ + 分隔线" 的格式输出醒目标题栏，
 *       为每个功能模块提供清晰的视觉标识。
 *
 * 参数：
 *   title - 标题文本（中文字符串）
 */
static void print_title(const char *title)
{
    printf("\n");
    print_line();
    printf("  ★  %s  ★\n", title);
    print_line();
}

/*
 * pause_wait - 暂停等待用户按回车继续
 *
 * 功能：清空输入缓冲区中的残留字符，然后等待用户按下回车键。
 *       用于在显示列表后给用户足够时间阅读，按回车返回菜单。
 *
 * 实现细节：先 clear_buf() 清除残留，再通过 getchar() 等待新的回车。
 */
static void pause_wait(void)
{
    printf("\n  按回车键继续...");
    clear_buf();
}

/*
 * read_int - 安全读取整数
 *
 * 功能：循环提示用户输入，直到成功读取一个有效的 int 值。
 *       输入无效时清空缓冲区并重新提示，不会因非法输入而死循环。
 *
 * 参数：
 *   prompt - 提示文本（如 "请选择操作: "）
 *
 * 返回值：用户输入的有效整数
 */
static int read_int(const char *prompt)
{
    int val;
    printf("  %s", prompt);
    while (scanf("%d", &val) != 1) {
        printf("  输入无效，请重新输入: ");
        clear_buf();    /* 丢弃非法输入 */
    }
    clear_buf();        /* 丢弃行尾的 '\n' */
    return val;
}

/*
 * read_double - 安全读取浮点数
 *
 * 功能：循环提示用户输入，直到成功读取一个有效的 double 值。
 *       用于金额、利率等需要小数的输入场景。
 *
 * 参数：
 *   prompt - 提示文本（如 "请输入金额: "）
 *
 * 返回值：用户输入的浮点数值
 */
static double read_double(const char *prompt)
{
    double val;
    printf("  %s", prompt);
    while (scanf("%lf", &val) != 1) {
        printf("  输入无效，请重新输入: ");
        clear_buf();
    }
    clear_buf();
    return val;
}

/*
 * read_str - 安全读取一行字符串
 *
 * 功能：从 stdin 读取一行文本，自动去除末尾的换行符 '\n'。
 *       若用户直接按回车（空输入），buf[0] 为 '\0'（空字符串）。
 *       若 fgets 返回 NULL（如 EOF），同样保证 buf 为空字符串。
 *
 * 参数：
 *   prompt - 提示文本
 *   buf    - 接收缓冲区（由调用方分配）
 *   size   - 缓冲区大小
 */
static void read_str(const char *prompt, char *buf, int size)
{
    printf("  %s", prompt);
    if (fgets(buf, size, stdin) != NULL) {
        int len = (int)strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';    /* 去除末尾换行符 */
        }
    } else {
        buf[0] = '\0';  /* fgets 失败时确保缓冲区为空字符串 */
    }
}

/*
 * find_member_name - 根据成员ID查找姓名
 *
 * 功能：遍历成员链表，返回匹配ID的成员姓名字符串指针。
 *       未找到则返回常量字符串 "未知"。
 *
 * 参数：
 *   id - 要查找的成员编号
 *
 * 返回值：成员姓名字符串指针（链表节点内部的name字段，无需释放）
 *         若未找到返回 "未知"
 *
 * 时间复杂度：O(n)，n = 成员链表长度
 */
static const char *find_member_name(int id)
{
    for (Member *p = g_members; p; p = p->next) {
        if (p->id == id) return p->name;
    }
    return "未知";
}

/*
 * find_cat_name - 根据类别ID查找类别名称
 *
 * 功能：遍历类别链表，返回匹配ID的类别名称字符串指针。
 *       未找到则返回常量字符串 "未知"。
 *
 * 参数：
 *   id - 要查找的类别编号
 *
 * 返回值：类别名称字符串指针，若未找到返回 "未知"
 *
 * 时间复杂度：O(n)，n = 类别链表长度
 */
static const char *find_cat_name(int id)
{
    for (Category *p = g_cats; p; p = p->next) {
        if (p->id == id) return p->name;
    }
    return "未知";
}


/* ======================== 文件读写模块 ========================
 *
 * 持久化策略说明：
 *
 *   本系统使用"定长结构体二进制读写"实现数据持久化，即：
 *
 *   【保存流程】 save_xxx()
 *     1. 以 "wb"（写二进制）模式打开文件
 *     2. 遍历链表，对每个节点执行 fwrite(node, sizeof(Struct), 1, fp)
 *     3. 关闭文件
 *     4. 注意：next 指针也会被写入，但加载时会被覆盖
 *
 *   【加载流程】 load_xxx()
 *     1. 以 "rb"（读二进制）模式打开文件
 *     2. 循环 fread 到临时变量 tmp
 *     3. 为新节点 malloc 内存，拷贝 tmp 数据，next 置 NULL
 *     4. 使用尾插法追加到链表末尾（保持原始存储顺序）
 *     5. 同步更新 ID 计数器：g_xxx = max(g_xxx, node->id + 1)
 *     6. 关闭文件
 *
 *   为什么选择尾插法（而非头插法）：
 *     头插法会导致加载后的顺序与保存时相反。
 *     尾插法保持数据的原始顺序，使显示列表与用户输入顺序一致。
 *
 *   为什么加载时要同步ID计数器：
 *     假设保存时ID到了10，重启后计数器重置为1。
 *     若不同步，新添加的节点会分配到已被使用的ID（1~10），
 *     导致主键冲突和数据覆盖问题。
 *
 *   此方法的局限性：
 *     - 不跨平台安全（不同编译器/平台的结构体对齐策略可能不同）
 *     - 结构体变更后旧数据文件无法兼容
 *     - 仅适合学习和小型项目，生产环境应使用JSON/CSV/SQLite等
 */

/* ─── 保存成员链表到文件 ─── */
static void save_members(void)
{
    FILE *fp = fopen(FILE_MEMBERS, "wb");
    if (!fp) return;    /* 打开失败时静默返回（如权限不足） */
    for (Member *p = g_members; p; p = p->next) {
        fwrite(p, sizeof(Member), 1, fp);
    }
    fclose(fp);
}

/* ─── 从文件加载成员链表 ───
 * 尾插法重建链表，保持原始存储顺序
 * 同步 g_mid 计数器防止ID冲突
 */
static void load_members(void)
{
    FILE *fp = fopen(FILE_MEMBERS, "rb");
    if (!fp) return;    /* 文件不存在时静默返回（首次运行） */
    Member tmp;
    while (fread(&tmp, sizeof(Member), 1, fp) == 1) {
        Member *n = (Member *)malloc(sizeof(Member));
        if (!n) break;  /* 内存分配失败则停止加载，已有数据不丢失 */
        *n = tmp;
        n->next = NULL; /* 清除文件中的脏指针 */
        /* 尾插法：找到链表末尾，追加新节点 */
        if (!g_members) {
            g_members = n;          /* 链表为空，新节点即为头节点 */
        } else {
            Member *t = g_members;
            while (t->next) t = t->next;
            t->next = n;            /* 追加到末尾 */
        }
        /* 同步ID计数器：取当前值与新节点id+1的较大者 */
        if (n->id >= g_mid) g_mid = n->id + 1;
    }
    fclose(fp);
}

/* ─── 保存类别链表到文件 ─── */
static void save_categories(void)
{
    FILE *fp = fopen(FILE_CATS, "wb");
    if (!fp) return;
    for (Category *p = g_cats; p; p = p->next) {
        fwrite(p, sizeof(Category), 1, fp);
    }
    fclose(fp);
}

/* ─── 从文件加载类别链表 ─── */
static void load_categories(void)
{
    FILE *fp = fopen(FILE_CATS, "rb");
    if (!fp) return;
    Category tmp;
    while (fread(&tmp, sizeof(Category), 1, fp) == 1) {
        Category *n = (Category *)malloc(sizeof(Category));
        if (!n) break;
        *n = tmp;
        n->next = NULL;
        if (!g_cats) {
            g_cats = n;
        } else {
            Category *t = g_cats;
            while (t->next) t = t->next;
            t->next = n;
        }
        if (n->id >= g_cid) g_cid = n->id + 1;
    }
    fclose(fp);
}

/* ─── 保存收支记录到文件 ─── */
static void save_records(void)
{
    FILE *fp = fopen(FILE_RECORDS, "wb");
    if (!fp) return;
    for (Record *p = g_records; p; p = p->next) {
        fwrite(p, sizeof(Record), 1, fp);
    }
    fclose(fp);
}

/* ─── 从文件加载收支记录 ─── */
static void load_records(void)
{
    FILE *fp = fopen(FILE_RECORDS, "rb");
    if (!fp) return;
    Record tmp;
    while (fread(&tmp, sizeof(Record), 1, fp) == 1) {
        Record *n = (Record *)malloc(sizeof(Record));
        if (!n) break;
        *n = tmp;
        n->next = NULL;
        if (!g_records) {
            g_records = n;
        } else {
            Record *t = g_records;
            while (t->next) t = t->next;
            t->next = n;
        }
        if (n->id >= g_rid) g_rid = n->id + 1;
    }
    fclose(fp);
}

/* ─── 保存储蓄账户到文件 ─── */
static void save_savings(void)
{
    FILE *fp = fopen(FILE_SAVINGS, "wb");
    if (!fp) return;
    for (Saving *p = g_savings; p; p = p->next) {
        fwrite(p, sizeof(Saving), 1, fp);
    }
    fclose(fp);
}

/* ─── 从文件加载储蓄账户 ─── */
static void load_savings(void)
{
    FILE *fp = fopen(FILE_SAVINGS, "rb");
    if (!fp) return;
    Saving tmp;
    while (fread(&tmp, sizeof(Saving), 1, fp) == 1) {
        Saving *n = (Saving *)malloc(sizeof(Saving));
        if (!n) break;
        *n = tmp;
        n->next = NULL;
        if (!g_savings) {
            g_savings = n;
        } else {
            Saving *t = g_savings;
            while (t->next) t = t->next;
            t->next = n;
        }
        if (n->id >= g_sid) g_sid = n->id + 1;
    }
    fclose(fp);
}

/* ─── 保存借贷记录到文件 ─── */
static void save_loans(void)
{
    FILE *fp = fopen(FILE_LOANS, "wb");
    if (!fp) return;
    for (Loan *p = g_loans; p; p = p->next) {
        fwrite(p, sizeof(Loan), 1, fp);
    }
    fclose(fp);
}

/* ─── 从文件加载借贷记录 ─── */
static void load_loans(void)
{
    FILE *fp = fopen(FILE_LOANS, "rb");
    if (!fp) return;
    Loan tmp;
    while (fread(&tmp, sizeof(Loan), 1, fp) == 1) {
        Loan *n = (Loan *)malloc(sizeof(Loan));
        if (!n) break;
        *n = tmp;
        n->next = NULL;
        if (!g_loans) {
            g_loans = n;
        } else {
            Loan *t = g_loans;
            while (t->next) t = t->next;
            t->next = n;
        }
        if (n->id >= g_lid) g_lid = n->id + 1;
    }
    fclose(fp);
}

/*
 * load_all - 加载全部数据文件
 *
 * 功能：程序启动时调用，依次从5个数据文件加载所有链表数据。
 *       若文件不存在（首次运行），对应链表保持为空（NULL）。
 */
static void load_all(void)
{
    load_members();
    load_categories();
    load_records();
    load_savings();
    load_loans();
}

/*
 * save_all - 保存全部数据文件
 *
 * 功能：将5个链表的当前状态持久化到对应的数据文件。
 *       在以下时机调用：
 *         1. 每次增删改操作后立即保存（保证数据不丢失）
 *         2. 程序正常退出前（兜底保存）
 */
static void save_all(void)
{
    save_members();
    save_categories();
    save_records();
    save_savings();
    save_loans();
}


/* ======================== 内嵌测试数据模块 ========================
 *
 * 设计目的：
 *   首次运行时（所有数据文件均不存在），自动初始化一组真实的测试数据，
 *   让用户无需手动录入即可体验系统的全部功能。
 *
 * 测试数据规模：
 *   - 4个家庭成员：张父（父亲）、张母（母亲）、张小明（儿子）、张小红（女儿）
 *   - 12个收支类别：4个收入类 + 8个支出类
 *   - 16条收支记录：覆盖2026年1月至4月，模拟真实家庭收支场景
 *   - 3个储蓄账户：工行定期、建行活期、招行定期
 *   - 3条借贷记录：借出未结清、借入未结清、借出已结清
 *
 * 初始化策略：
 *   使用头插法（简单高效），加载后顺序与录入顺序相反，
 *   但对测试数据而言不影响使用体验。
 */

/* ─── 初始化测试成员数据 ───
 * 创建4个典型家庭成员，使用头插法快速构建链表
 */
static void init_test_members(void)
{
    const char *names[] = {"张父", "张母", "张小明", "张小红"};
    const char *roles[] = {"父亲", "母亲", "儿子", "女儿"};
    for (int i = 0; i < 4; i++) {
        Member *n = (Member *)malloc(sizeof(Member));
        if (!n) return;
        n->id = g_mid++;
        safe_strcpy(n->name, names[i], MAX_STR);
        safe_strcpy(n->role, roles[i], MAX_STR);
        n->next = g_members;    /* 头插法：新节点指向当前头节点 */
        g_members = n;           /* 更新头指针 */
    }
}

/* ─── 初始化测试类别数据 ───
 * 创建12个收支类别：4个收入类（工资/奖金/投资收益/兼职）+ 8个支出类
 * 使用匿名结构体数组一次性定义，简洁高效
 */
static void init_test_categories(void)
{
    struct { const char *name; int type; } cats[] = {
        {"工资", 1},     {"奖金", 1},     {"投资收益", 1}, {"兼职", 1},
        {"餐饮", 0},     {"交通", 0},     {"购物", 0},     {"教育", 0},
        {"医疗", 0},     {"水电费", 0},   {"娱乐", 0},     {"通讯", 0}
    };
    for (int i = 0; i < 12; i++) {
        Category *n = (Category *)malloc(sizeof(Category));
        if (!n) return;
        n->id = g_cid++;
        safe_strcpy(n->name, cats[i].name, MAX_STR);
        n->type = cats[i].type;
        n->next = g_cats;
        g_cats = n;
    }
}

/* ─── 初始化测试收支记录数据 ───
 * 创建16条收支记录，覆盖2026年1月至4月
 * 模拟真实场景：每月工资、日常消费、教育支出等
 * member_id 和 category_id 引用前面创建的成员和类别
 */
static void init_test_records(void)
{
    struct {
        const char *dt;         /* 日期 */
        int mid, cid, tp;       /* 成员ID, 类别ID, 类型 */
        double amt;             /* 金额 */
        const char *dsc;        /* 备注 */
    } recs[] = {
        {"2026-01-05", 1, 1,  1, 15000.00, "一月工资"},
        {"2026-01-06", 1, 5,  0,  1200.00, "家庭聚餐"},
        {"2026-01-10", 2, 7,  0,   800.00, "购买年货"},
        {"2026-01-15", 1, 3,  1,  2000.00, "基金分红"},
        {"2026-01-20", 3, 8,  0,   500.00, "补习班费用"},
        {"2026-02-05", 1, 1,  1, 15000.00, "二月工资"},
        {"2026-02-14", 2, 7,  0,   600.00, "情人节礼物"},
        {"2026-02-20", 1, 6,  0,   300.00, "打车费"},
        {"2026-03-05", 1, 1,  1, 15000.00, "三月工资"},
        {"2026-03-10", 2, 2,  1,  5000.00, "季度奖金"},
        {"2026-03-15", 1, 9,  0,   200.00, "感冒看诊"},
        {"2026-03-20", 4, 4,  1,  1500.00, "兼职收入"},
        {"2026-04-05", 1, 1,  1, 15000.00, "四月工资"},
        {"2026-04-10", 1, 10, 0,   350.00, "水电燃气"},
        {"2026-04-15", 3, 11, 0,   200.00, "电影票"},
        {"2026-04-20", 2, 12, 0,   150.00, "手机话费"},
    };
    for (int i = 0; i < 16; i++) {
        Record *n = (Record *)malloc(sizeof(Record));
        if (!n) return;
        n->id = g_rid++;
        safe_strcpy(n->date, recs[i].dt, MAX_STR);
        n->member_id   = recs[i].mid;
        n->category_id = recs[i].cid;
        n->type        = recs[i].tp;
        n->amount      = recs[i].amt;
        safe_strcpy(n->desc, recs[i].dsc, MAX_DESC);
        n->next = g_records;
        g_records = n;
    }
}

/* ─── 初始化测试储蓄账户数据 ───
 * 创建3个储蓄账户：工行定期(5万)、建行活期(1.2万)、招行定期(3万)
 * 涵盖活期/定期两种类型，利率参照2026年实际水平
 */
static void init_test_savings(void)
{
    struct {
        const char *bank, *acc;         /* 银行名、账号 */
        int tp;                         /* 类型：0=活期 1=定期 */
        double bal, rate;               /* 余额、年利率(%) */
        const char *dt;                 /* 存入日期 */
    } savs[] = {
        {"工商银行", "6222-XXXX-0001", 1, 50000.00, 2.25, "2025-06-01"},
        {"建设银行", "6227-XXXX-0002", 0, 12000.00, 0.35, "2025-01-15"},
        {"招商银行", "6214-XXXX-0003", 1, 30000.00, 2.50, "2026-01-10"},
    };
    for (int i = 0; i < 3; i++) {
        Saving *n = (Saving *)malloc(sizeof(Saving));
        if (!n) return;
        n->id = g_sid++;
        safe_strcpy(n->bank, savs[i].bank, MAX_STR);
        safe_strcpy(n->account, savs[i].acc, MAX_STR);
        n->type    = savs[i].tp;
        n->balance = savs[i].bal;
        n->rate    = savs[i].rate;
        safe_strcpy(n->date, savs[i].dt, MAX_STR);
        n->next = g_savings;
        g_savings = n;
    }
}

/* ─── 初始化测试借贷记录数据 ───
 * 创建3条借贷记录，覆盖三种典型状态：
 *   1. 借出给李明5000元，已还2000，剩余3000（未结清）
 *   2. 向王芳借入20000元，尚未还款（未结清）
 *   3. 借出给赵刚10000元，已全部还清（已结清）
 */
static void init_test_loans(void)
{
    struct {
        const char *person;             /* 对方姓名 */
        int tp, st;                     /* 类型、结清状态 */
        double amt, rem;                /* 总金额、剩余未还 */
        const char *dt;                 /* 借贷日期 */
    } lns[] = {
        {"李明", 0, 0,  5000.00,  3000.00, "2025-12-01"},
        {"王芳", 1, 0, 20000.00, 20000.00, "2026-01-20"},
        {"赵刚", 0, 1, 10000.00,     0.00, "2025-08-15"},
    };
    for (int i = 0; i < 3; i++) {
        Loan *n = (Loan *)malloc(sizeof(Loan));
        if (!n) return;
        n->id = g_lid++;
        safe_strcpy(n->person, lns[i].person, MAX_STR);
        n->type      = lns[i].tp;
        n->amount    = lns[i].amt;
        n->remaining = lns[i].rem;
        safe_strcpy(n->date, lns[i].dt, MAX_STR);
        n->settled   = lns[i].st;
        n->next = g_loans;
        g_loans = n;
    }
}

/*
 * init_test_data - 初始化全部测试数据
 *
 * 功能：仅在首次运行时（g_members 为空）调用，初始化所有测试数据
 *       并立即持久化到文件。之后的运行将从文件加载，不再重复初始化。
 *
 * 调用条件：load_all() 之后，若所有数据文件均不存在，链表为空
 */
static void init_test_data(void)
{
    if (g_members) return;  /* 已有数据则跳过，防止重复初始化 */
    init_test_members();
    init_test_categories();
    init_test_records();
    init_test_savings();
    init_test_loans();
    save_all();             /* 立即持久化，确保下次启动可加载 */
    printf("  ? 已加载测试数据\n");
}


/* ======================== 登录验证模块 ========================
 *
 * 功能：在系统启动时进行身份验证，防止未授权访问。
 *
 * 实现方案：
 *   - 使用硬编码的用户名/密码（admin/123456）
 *   - 提供3次尝试机会，全部失败则程序退出
 *   - 比对使用 strcmp，完全匹配才通过
 *
 * 安全性说明（课程设计层面）：
 *   - 生产环境应使用哈希加密存储密码（如 bcrypt）
 *   - 应支持密码修改和多用户
 *   - 此处仅为演示登录验证的基本逻辑
 */

/*
 * login - 用户登录验证
 *
 * 功能：提示输入用户名和密码，与预设值比对。
 *       允许最多3次尝试机会，全部失败则返回0（调用方据此退出程序）。
 *
 * 返回值：
 *   1 - 登录成功
 *   0 - 登录失败（3次均错误）
 */
static int login(void)
{
    char user[MAX_STR], pass[MAX_STR];
    int attempts = 3;

    print_title("理财管理信息系统 - 用户登录");
    while (attempts-- > 0) {
        read_str("请输入用户名: ", user, MAX_STR);
        read_str("请输入密  码: ", pass, MAX_STR);
        if (strcmp(user, "admin") == 0 && strcmp(pass, "123456") == 0) {
            printf("\n  ? 登录成功！欢迎使用理财管理系统\n");
            return 1;
        }
        printf("  ? 用户名或密码错误，剩余%d次机会\n", attempts);
    }
    printf("  ? 登录失败，程序退出\n");
    return 0;
}


/* ======================== 家庭成员管理模块 ========================
 *
 * 功能：管理家庭成员的基本信息（增删改查）。
 *
 * 数据模型：Member 链表，每个节点包含 id、name、role
 *
 * 操作说明：
 *   - 查看：遍历链表，以表格形式显示所有成员
 *   - 添加：头插法插入新节点，自动分配ID
 *   - 修改：按ID查找，支持选择性修改（回车保持原值）
 *   - 删除：二级指针删除法，无需额外维护前驱指针
 *
 * 删除算法说明（二级指针法）：
 *   使用 Member **pp = &g_members 作为"指向指针的指针"，
 *   遍历时 pp 始终指向"当前节点的前驱的next域"（或头指针本身）。
 *   找到目标后，直接 *pp = tmp->next 即可完成删除，
 *   无需判断是否为头节点——这是一种优雅且高效的链表删除技巧。
 */

/* ─── 显示所有家庭成员列表 ─── */
static void show_members(void)
{
    print_title("家庭成员列表");
    printf("  %-6s %-12s %-12s\n", "编号", "姓名", "角色");
    print_line();
    for (Member *p = g_members; p; p = p->next) {
        printf("  %-6d %-12s %-12s\n", p->id, p->name, p->role);
    }
}

/* ─── 添加新成员 ───
 * 使用头插法（O(1)），新成员显示在列表最前面
 * 添加后立即 save_members() 持久化，防止意外退出丢失数据
 */
static void add_member(void)
{
    print_title("添加家庭成员");
    Member *n = (Member *)malloc(sizeof(Member));
    if (!n) { printf("  ? 内存分配失败\n"); return; }
    n->id = g_mid++;
    read_str("请输入姓名: ", n->name, MAX_STR);
    read_str("请输入角色(父亲/母亲/子女等): ", n->role, MAX_STR);
    n->next = g_members;
    g_members = n;
    save_members();
    printf("  ? 成员 [%s] 添加成功，编号: %d\n", n->name, n->id);
}

/* ─── 删除指定编号的成员 ───
 * 使用二级指针删除法，优雅处理头节点和中间节点的删除
 * 删除后立即持久化
 */
static void del_member(void)
{
    show_members();
    int id = read_int("请输入要删除的成员编号: ");
    Member **pp = &g_members;   /* 二级指针，初始指向头指针 */
    while (*pp) {
        if ((*pp)->id == id) {
            Member *tmp = *pp;
            *pp = tmp->next;    /* 将前驱的next域指向下一个节点 */
            printf("  ? 已删除成员 [%s]\n", tmp->name);
            free(tmp);          /* 释放被删除节点的内存 */
            save_members();
            return;
        }
        pp = &((*pp)->next);    /* 移动到下一个节点的next域 */
    }
    printf("  ? 未找到编号为 %d 的成员\n", id);
}

/*
 * edit_member - 修改成员信息
 *
 * 功能：按编号查找成员，支持修改姓名和角色字段。
 *       采用"回车保持不变"的交互模式——用户直接按回车则保留原值，
 *       输入新值则覆盖。这种设计减少了用户的操作负担。
 *
 * 参数：无（通过控制台交互获取）
 * 返回值：无
 */
static void edit_member(void)
{
    show_members();
    int id = read_int("请输入要修改的成员编号: ");
    for (Member *p = g_members; p; p = p->next) {
        if (p->id == id) {
            char buf[MAX_STR];
            printf("  当前姓名: %s, 角色: %s\n", p->name, p->role);
            read_str("新姓名(回车保持不变): ", buf, MAX_STR);
            if (strlen(buf) > 0) safe_strcpy(p->name, buf, MAX_STR);
            read_str("新角色(回车保持不变): ", buf, MAX_STR);
            if (strlen(buf) > 0) safe_strcpy(p->role, buf, MAX_STR);
            save_members();
            printf("  ? 成员信息已更新\n");
            return;
        }
    }
    printf("  ? 未找到编号为 %d 的成员\n", id);
}

/* ─── 成员管理子菜单 ───
 * 典型的 do-while + switch 菜单循环模式
 * 选择0时 break 退出循环，返回上一级菜单
 */
static void member_menu(void)
{
    int choice;
    do {
        print_title("家庭成员管理");
        printf("  1. 查看成员列表\n");
        printf("  2. 添加成员\n");
        printf("  3. 修改成员\n");
        printf("  4. 删除成员\n");
        printf("  0. 返回主菜单\n");
        print_line();
        choice = read_int("请选择操作: ");
        switch (choice) {
        case 1: show_members(); pause_wait(); break;
        case 2: add_member();   pause_wait(); break;
        case 3: edit_member();  pause_wait(); break;
        case 4: del_member();   pause_wait(); break;
        case 0: break;
        default: printf("  ? 无效选择\n");
        }
    } while (choice != 0);
}


/* ======================== 收支类别管理模块 ========================
 *
 * 功能：管理收支分类体系（增删查）。
 *
 * 设计说明：
 *   - 类别分为两大类型：收入(1)和支出(0)
 *   - 系统预置12个常用类别（见测试数据）
 *   - 用户可自由添加新类别或删除不需要的类别
 *   - 注意：删除类别不会级联删除引用该类别的收支记录
 *     （这在生产系统中是不安全的，但对课程设计足够）
 */

/* ─── 显示所有收支类别 ─── */
static void show_categories(void)
{
    print_title("收支类别列表");
    printf("  %-6s %-16s %-8s\n", "编号", "类别名称", "类型");
    print_line();
    for (Category *p = g_cats; p; p = p->next) {
        printf("  %-6d %-16s %-8s\n", p->id, p->name,
               p->type ? "收入" : "支出");
    }
}

/* ─── 添加新类别 ─── */
static void add_category(void)
{
    print_title("添加收支类别");
    Category *n = (Category *)malloc(sizeof(Category));
    if (!n) { printf("  ? 内存分配失败\n"); return; }
    n->id = g_cid++;
    read_str("请输入类别名称: ", n->name, MAX_STR);
    n->type = read_int("类型(0=支出, 1=收入): ");
    n->next = g_cats;
    g_cats = n;
    save_categories();
    printf("  ? 类别 [%s] 添加成功\n", n->name);
}

/* ─── 删除指定编号的类别 ───
 * 同样使用二级指针删除法
 */
static void del_category(void)
{
    show_categories();
    int id = read_int("请输入要删除的类别编号: ");
    Category **pp = &g_cats;
    while (*pp) {
        if ((*pp)->id == id) {
            Category *tmp = *pp;
            *pp = tmp->next;
            printf("  ? 已删除类别 [%s]\n", tmp->name);
            free(tmp);
            save_categories();
            return;
        }
        pp = &((*pp)->next);
    }
    printf("  ? 未找到编号为 %d 的类别\n", id);
}

/* ─── 类别管理子菜单 ─── */
static void category_menu(void)
{
    int choice;
    do {
        print_title("收支类别管理");
        printf("  1. 查看类别列表\n");
        printf("  2. 添加类别\n");
        printf("  3. 删除类别\n");
        printf("  0. 返回主菜单\n");
        print_line();
        choice = read_int("请选择操作: ");
        switch (choice) {
        case 1: show_categories(); pause_wait(); break;
        case 2: add_category();    pause_wait(); break;
        case 3: del_category();    pause_wait(); break;
        case 0: break;
        default: printf("  ? 无效选择\n");
        }
    } while (choice != 0);
}


/* ======================== 收支记录管理模块 ========================
 *
 * 功能：管理家庭的每一笔收入/支出明细记录（增删改查）。
 *
 * 数据关系：
 *   Record 通过 member_id 和 category_id 分别关联 Member 和 Category，
 *   显示时通过 find_member_name() 和 find_cat_name() 反查名称，
 *   实现了类似关系数据库中 JOIN 的效果（在应用层实现）。
 *
 * 交互设计：
 *   添加记录前，先显示成员列表和类别列表供用户参考编号，
 *   降低用户记忆负担，提升操作效率。
 */

/* ─── 显示所有收支记录 ───
 * 表格形式展示，自动将 member_id 和 category_id 转换为可读名称
 */
static void show_records(void)
{
    print_title("收支记录列表");
    printf("  %-5s %-12s %-8s %-10s %-6s %-12s %-s\n",
           "编号", "日期", "成员", "类别", "类型", "金额", "备注");
    print_line();
    for (Record *p = g_records; p; p = p->next) {
        printf("  %-5d %-12s %-8s %-10s %-6s %-12.2f %s\n",
               p->id, p->date, find_member_name(p->member_id),
               find_cat_name(p->category_id),
               p->type ? "收入" : "支出",
               p->amount, p->desc);
    }
}

/* ─── 添加新收支记录 ───
 * 先展示成员和类别列表（辅助用户确认编号），再逐项输入
 * 添加后立即持久化
 */
static void add_record(void)
{
    print_title("添加收支记录");
    show_members();
    show_categories();
    Record *n = (Record *)malloc(sizeof(Record));
    if (!n) { printf("  ? 内存分配失败\n"); return; }
    n->id = g_rid++;
    read_str("请输入日期(yyyy-mm-dd): ", n->date, MAX_STR);
    n->member_id   = read_int("请输入成员编号: ");
    n->category_id = read_int("请输入类别编号: ");
    n->type        = read_int("类型(0=支出, 1=收入): ");
    n->amount      = read_double("请输入金额: ");
    read_str("请输入备注: ", n->desc, MAX_DESC);
    n->next = g_records;
    g_records = n;
    save_records();
    printf("  ? 收支记录添加成功，编号: %d\n", n->id);
}

/* ─── 删除指定编号的收支记录 ───
 * 二级指针删除法
 */
static void del_record(void)
{
    show_records();
    int id = read_int("请输入要删除的记录编号: ");
    Record **pp = &g_records;
    while (*pp) {
        if ((*pp)->id == id) {
            Record *tmp = *pp;
            *pp = tmp->next;
            printf("  ? 已删除记录 #%d\n", tmp->id);
            free(tmp);
            save_records();
            return;
        }
        pp = &((*pp)->next);
    }
    printf("  ? 未找到编号为 %d 的记录\n", id);
}

/*
 * edit_record - 修改收支记录
 *
 * 功能：按编号查找记录，支持修改日期、金额和备注三个字段。
 *       交互规则：
 *         - 日期/备注：回车保持不变，输入新值则覆盖
 *         - 金额：输入0保持不变，输入正数则覆盖
 *       这种"空输入=不变"的模式让用户可以只修改需要改的字段。
 */
static void edit_record(void)
{
    show_records();
    int id = read_int("请输入要修改的记录编号: ");
    for (Record *p = g_records; p; p = p->next) {
        if (p->id == id) {
            char buf[MAX_DESC];
            printf("  当前: 日期=%s 金额=%.2f 备注=%s\n",
                   p->date, p->amount, p->desc);
            read_str("新日期(回车不变): ", buf, MAX_STR);
            if (strlen(buf) > 0) safe_strcpy(p->date, buf, MAX_STR);
            double amt = read_double("新金额(输入0不变): ");
            if (amt > 0) p->amount = amt;
            read_str("新备注(回车不变): ", buf, MAX_DESC);
            if (strlen(buf) > 0) safe_strcpy(p->desc, buf, MAX_DESC);
            save_records();
            printf("  ? 记录已更新\n");
            return;
        }
    }
    printf("  ? 未找到编号为 %d 的记录\n", id);
}

/* ─── 收支记录管理子菜单 ─── */
static void record_menu(void)
{
    int choice;
    do {
        print_title("收支记录管理");
        printf("  1. 查看所有记录\n");
        printf("  2. 添加记录\n");
        printf("  3. 修改记录\n");
        printf("  4. 删除记录\n");
        printf("  0. 返回主菜单\n");
        print_line();
        choice = read_int("请选择操作: ");
        switch (choice) {
        case 1: show_records(); pause_wait(); break;
        case 2: add_record();   pause_wait(); break;
        case 3: edit_record();  pause_wait(); break;
        case 4: del_record();   pause_wait(); break;
        case 0: break;
        default: printf("  ? 无效选择\n");
        }
    } while (choice != 0);
}


/* ======================== 储蓄管理模块 ========================
 *
 * 功能：管理家庭的银行储蓄账户，支持查看、添加、删除账户
 *       以及存款/取款操作。
 *
 * 存取款逻辑：
 *   - 存款：直接累加余额
 *   - 取款：先检查余额是否充足（amt <= balance），充足则扣减
 *   - 操作后立即持久化
 *
 * 设计局限：
 *   - 不记录存取款流水（仅更新余额）
 *   - 不计算利息增长（利率字段仅作展示）
 *   - 余额以 double 存储，存在浮点精度问题
 */

/* ─── 显示所有储蓄账户信息 ─── */
static void show_savings(void)
{
    print_title("储蓄账户列表");
    printf("  %-4s %-10s %-18s %-6s %-12s %-6s %-12s\n",
           "编号", "银行", "账号", "类型", "余额", "利率%", "存入日期");
    print_line();
    for (Saving *p = g_savings; p; p = p->next) {
        printf("  %-4d %-10s %-18s %-6s %-12.2f %-6.2f %-12s\n",
               p->id, p->bank, p->account,
               p->type ? "定期" : "活期",
               p->balance, p->rate, p->date);
    }
}

/* ─── 添加新储蓄账户 ─── */
static void add_saving(void)
{
    print_title("添加储蓄账户");
    Saving *n = (Saving *)malloc(sizeof(Saving));
    if (!n) { printf("  ? 内存分配失败\n"); return; }
    n->id = g_sid++;
    read_str("请输入银行名称: ", n->bank, MAX_STR);
    read_str("请输入账号: ", n->account, MAX_STR);
    n->type    = read_int("类型(0=活期, 1=定期): ");
    n->balance = read_double("请输入余额: ");
    n->rate    = read_double("请输入年利率(%): ");
    read_str("请输入存入日期(yyyy-mm-dd): ", n->date, MAX_STR);
    n->next = g_savings;
    g_savings = n;
    save_savings();
    printf("  ? 储蓄账户添加成功，编号: %d\n", n->id);
}

/* ─── 删除指定编号的储蓄账户 ───
 * 二级指针删除法
 */
static void del_saving(void)
{
    show_savings();
    int id = read_int("请输入要删除的账户编号: ");
    Saving **pp = &g_savings;
    while (*pp) {
        if ((*pp)->id == id) {
            Saving *tmp = *pp;
            *pp = tmp->next;
            printf("  ? 已删除账户 [%s]\n", tmp->bank);
            free(tmp);
            save_savings();
            return;
        }
        pp = &((*pp)->next);
    }
    printf("  ? 未找到编号为 %d 的账户\n", id);
}

/*
 * update_saving - 存取款操作
 *
 * 功能：对指定储蓄账户执行存款或取款操作。
 *       存款直接累加余额；取款前检查余额是否充足，
 *       余额不足则拒绝操作并提示用户。
 *
 * 交互流程：
 *   1. 展示所有账户 → 用户输入账户编号
 *   2. 显示当前余额 → 用户选择存款/取款
 *   3. 输入金额 → 校验 → 执行 → 持久化
 */
static void update_saving(void)
{
    show_savings();
    int id = read_int("请输入账户编号: ");
    for (Saving *p = g_savings; p; p = p->next) {
        if (p->id == id) {
            printf("  当前余额: %.2f\n", p->balance);
            int op = read_int("操作(1=存款, 2=取款): ");
            double amt = read_double("请输入金额: ");
            if (op == 1) {
                p->balance += amt;
                printf("  ? 存款成功，新余额: %.2f\n", p->balance);
            } else if (op == 2 && amt <= p->balance) {
                p->balance -= amt;
                printf("  ? 取款成功，新余额: %.2f\n", p->balance);
            } else {
                printf("  ? 余额不足或操作无效\n");
            }
            save_savings();
            return;
        }
    }
    printf("  ? 未找到编号为 %d 的账户\n", id);
}

/* ─── 储蓄管理子菜单 ─── */
static void saving_menu(void)
{
    int choice;
    do {
        print_title("储蓄管理");
        printf("  1. 查看所有账户\n");
        printf("  2. 添加账户\n");
        printf("  3. 存取款操作\n");
        printf("  4. 删除账户\n");
        printf("  0. 返回主菜单\n");
        print_line();
        choice = read_int("请选择操作: ");
        switch (choice) {
        case 1: show_savings();  pause_wait(); break;
        case 2: add_saving();    pause_wait(); break;
        case 3: update_saving(); pause_wait(); break;
        case 4: del_saving();    pause_wait(); break;
        case 0: break;
        default: printf("  ? 无效选择\n");
        }
    } while (choice != 0);
}


/* ======================== 借贷管理模块 ========================
 *
 * 功能：记录和管理家庭的借出/借入资金，跟踪还款进度。
 *
 * 数据模型：
 *   - type=0：借出（别人欠我们的钱）
 *   - type=1：借入（我们欠别人的钱）
 *   - remaining：随还款递减，初始值 = amount
 *   - settled：当 remaining ≤ 0.001 时自动标记为已结清
 *
 * 浮点数比较策略：
 *   由于 double 存在精度误差（如 0.1 + 0.2 ≠ 0.3），
 *   不能用 remaining == 0 判断是否结清，而是使用 epsilon 比较：
 *     if (remaining <= 0.001) → 视为结清
 *   0.001 是一个合理的精度阈值，对应"分"级别的精度。
 */

/* ─── 显示所有借贷记录 ─── */
static void show_loans(void)
{
    print_title("借贷记录列表");
    printf("  %-4s %-10s %-6s %-12s %-12s %-12s %-6s\n",
           "编号", "对方", "类型", "金额", "剩余未还", "日期", "状态");
    print_line();
    for (Loan *p = g_loans; p; p = p->next) {
        printf("  %-4d %-10s %-6s %-12.2f %-12.2f %-12s %-6s\n",
               p->id, p->person, p->type ? "借入" : "借出",
               p->amount, p->remaining, p->date,
               p->settled ? "已结清" : "未结清");
    }
}

/* ─── 添加新借贷记录 ───
 * 新记录默认：remaining = amount（全额未还），settled = 0（未结清）
 */
static void add_loan(void)
{
    print_title("添加借贷记录");
    Loan *n = (Loan *)malloc(sizeof(Loan));
    if (!n) { printf("  ? 内存分配失败\n"); return; }
    n->id = g_lid++;
    read_str("请输入对方姓名: ", n->person, MAX_STR);
    n->type      = read_int("类型(0=借出, 1=借入): ");
    n->amount    = read_double("请输入金额: ");
    n->remaining = n->amount;   /* 初始剩余未还 = 总金额 */
    read_str("请输入日期(yyyy-mm-dd): ", n->date, MAX_STR);
    n->settled   = 0;           /* 新记录默认未结清 */
    n->next = g_loans;
    g_loans = n;
    save_loans();
    printf("  ? 借贷记录添加成功，编号: %d\n", n->id);
}

/*
 * repay_loan - 还款操作
 *
 * 功能：对指定的未结清借贷记录执行还款操作。
 *
 * 算法步骤：
 *   1. 用户输入记录编号
 *   2. 查找该记录且确认未结清
 *   3. 用户输入还款金额
 *   4. 校验：还款金额 ≤ 剩余未还金额
 *   5. 扣减：remaining -= amount
 *   6. 判断结清：若 remaining ≤ 0.001，标记 settled = 1
 *   7. 持久化
 *
 * 浮点数epsilon比较：使用 0.001 作为阈值避免精度误差
 */
static void repay_loan(void)
{
    show_loans();
    int id = read_int("请输入记录编号: ");
    for (Loan *p = g_loans; p; p = p->next) {
        if (p->id == id && !p->settled) {
            printf("  剩余未还: %.2f\n", p->remaining);
            double amt = read_double("请输入还款金额: ");
            if (amt > p->remaining) {
                printf("  ? 金额超出剩余未还额\n");
                return;
            }
            p->remaining -= amt;
            /* 浮点数epsilon比较：remaining ≤ 0.001 视为已结清 */
            if (p->remaining <= 0.001) {
                p->remaining = 0;
                p->settled   = 1;
                printf("  ? 已全部结清！\n");
            } else {
                printf("  ? 还款成功，剩余: %.2f\n", p->remaining);
            }
            save_loans();
            return;
        }
    }
    printf("  ? 未找到有效记录\n");
}

/* ─── 删除指定编号的借贷记录 ───
 * 二级指针删除法
 */
static void del_loan(void)
{
    show_loans();
    int id = read_int("请输入要删除的记录编号: ");
    Loan **pp = &g_loans;
    while (*pp) {
        if ((*pp)->id == id) {
            Loan *tmp = *pp;
            *pp = tmp->next;
            printf("  ? 已删除借贷记录\n");
            free(tmp);
            save_loans();
            return;
        }
        pp = &((*pp)->next);
    }
    printf("  ? 未找到编号为 %d 的记录\n", id);
}

/* ─── 借贷管理子菜单 ─── */
static void loan_menu(void)
{
    int choice;
    do {
        print_title("借还钱管理");
        printf("  1. 查看所有借贷记录\n");
        printf("  2. 添加借贷记录\n");
        printf("  3. 还款操作\n");
        printf("  4. 删除记录\n");
        printf("  0. 返回主菜单\n");
        print_line();
        choice = read_int("请选择操作: ");
        switch (choice) {
        case 1: show_loans(); pause_wait(); break;
        case 2: add_loan();   pause_wait(); break;
        case 3: repay_loan(); pause_wait(); break;
        case 4: del_loan();   pause_wait(); break;
        case 0: break;
        default: printf("  ? 无效选择\n");
        }
    } while (choice != 0);
}


/* ======================== 理财分析模块 ========================
 *
 * 功能：提供多维度的收支统计和资产总览报表，帮助用户
 *       全面了解家庭财务状况。
 *
 * 包含4种分析视角：
 *   1. 按类别统计：各类别的收支总额和笔数
 *   2. 月度报告：按月份汇总收入、支出、结余
 *   3. 按成员统计：每个家庭成员的收支情况
 *   4. 资产总览：储蓄 + 借出 - 借入 = 净资产
 *
 * 算法复杂度：
 *   - 类别统计：O(C × R)，C=类别数，R=记录数（双重遍历）
 *   - 月度统计：O(M × R) + O(M?)，M=月份数（冒泡排序）
 *   - 成员统计：O(M × R)，M=成员数
 *   - 资产总览：O(S + L)，S=储蓄数，L=借贷数
 */

/*
 * analyze_by_category - 按类别统计收支
 *
 * 功能：对每个收支类别，遍历所有记录，累加金额并计数。
 *       仅显示有记录的类别，避免空行干扰。
 *
 * 算法：双重循环，外层遍历类别，内层遍历记录
 * 时间复杂度：O(C × R)，C=类别数，R=记录数
 */
static void analyze_by_category(void)
{
    print_title("按类别统计收支");
    for (Category *c = g_cats; c; c = c->next) {
        double total = 0;
        int count = 0;
        for (Record *r = g_records; r; r = r->next) {
            if (r->category_id == c->id) {
                total += r->amount;
                count++;
            }
        }
        if (count > 0) {
            printf("  %-12s  %-4s  笔数:%-4d  合计: %.2f 元\n",
                   c->name, c->type ? "收入" : "支出", count, total);
        }
    }
    print_line();
}

/*
 * analyze_by_month - 月度收支报告
 *
 * 功能：按年月分组统计所有收支记录，展示每月的收入、支出和结余。
 *
 * 算法步骤（两遍扫描法）：
 *   第一遍：收集所有出现的年月（去重），存入 months[] 数组
 *   第二遍：对每个年月，遍历记录累加收入和支出
 *   最后：冒泡排序使月份按时间顺序排列
 *
 * 月份匹配策略：
 *   使用 strncmp(r->date, months[i], 7) 比较日期的前7个字符
 *   （即 "yyyy-mm" 部分），精确匹配年月
 *
 * 时间复杂度：O(R? + M? + M×R)
 *   - 第一遍去重：O(R?)，R=记录数
 *   - 冒泡排序：O(M?)，M=月份数（最多24）
 *   - 第二遍统计：O(M×R)
 */
static void analyze_by_month(void)
{
    print_title("月度收支报告");

    /* --- 第一遍扫描：收集所有出现的年月（去重） --- */
    char months[24][8];     /* 最多存储24个不同的年月 */
    int month_count = 0;

    for (Record *r = g_records; r; r = r->next) {
        if (strlen(r->date) < 7) continue;  /* 日期格式不合法则跳过 */
        int found = 0;
        for (int j = 0; j < month_count; j++) {
            if (strncmp(months[j], r->date, 7) == 0) {
                found = 1;  /* 该年月已存在 */
                break;
            }
        }
        if (!found && month_count < 24) {
            strncpy(months[month_count], r->date, 7);
            months[month_count][7] = '\0';
            month_count++;
        }
    }

    /* --- 冒泡排序：使月份按时间先后排列（字符串比较即可） --- */
    for (int i = 0; i < month_count - 1; i++) {
        for (int j = 0; j < month_count - 1 - i; j++) {
            if (strcmp(months[j], months[j + 1]) > 0) {
                char tmp[8];
                strncpy(tmp, months[j], 8);
                strncpy(months[j], months[j + 1], 8);
                strncpy(months[j + 1], tmp, 8);
            }
        }
    }

    /* --- 第二遍扫描：按月份统计收入和支出 --- */
    printf("  %-10s %-14s %-14s %-14s\n", "月份", "收入", "支出", "结余");
    print_line();
    for (int i = 0; i < month_count; i++) {
        double income = 0, expense = 0;
        for (Record *r = g_records; r; r = r->next) {
            if (strncmp(r->date, months[i], 7) == 0) {
                if (r->type) income  += r->amount;
                else         expense += r->amount;
            }
        }
        if (income > 0 || expense > 0) {
            printf("  %-10s %-14.2f %-14.2f %-14.2f\n",
                   months[i], income, expense, income - expense);
        }
    }
    print_line();
}

/*
 * analyze_by_member - 按成员统计收支
 *
 * 功能：对每个家庭成员，遍历所有记录，分别累加收入和支出，
 *       并计算结余（收入 - 支出）。
 *
 * 时间复杂度：O(M × R)，M=成员数，R=记录数
 */
static void analyze_by_member(void)
{
    print_title("按成员统计收支");
    for (Member *m = g_members; m; m = m->next) {
        double income = 0, expense = 0;
        for (Record *r = g_records; r; r = r->next) {
            if (r->member_id == m->id) {
                if (r->type) income  += r->amount;
                else         expense += r->amount;
            }
        }
        printf("  %-8s  收入: %-12.2f  支出: %-12.2f  结余: %-12.2f\n",
               m->name, income, expense, income - expense);
    }
    print_line();
}

/*
 * asset_overview - 资产总览
 *
 * 功能：汇总计算家庭的净资产状况。
 *
 * 计算公式：
 *   净资产 = 储蓄总额 + 借出未收回 - 借入未偿还
 *
 *   - 储蓄总额：所有储蓄账户余额之和
 *   - 借出未收回：所有 type=0（借出）且未结清的 remaining 之和
 *   - 借入未偿还：所有 type=1（借入）且未结清的 remaining 之和
 *
 * 注意：remaining 在已结清记录中为0，不影响求和结果。
 */
static void asset_overview(void)
{
    print_title("资产总览");
    double total_saving = 0, total_lend = 0, total_borrow = 0;

    /* 累加所有储蓄账户余额 */
    for (Saving *p = g_savings; p; p = p->next) {
        total_saving += p->balance;
    }

    /* 按借贷方向分别累加剩余未还金额 */
    for (Loan *p = g_loans; p; p = p->next) {
        if (p->type == 0) total_lend   += p->remaining;  /* 借出 → 别人欠我们 */
        else              total_borrow += p->remaining;   /* 借入 → 我们欠别人 */
    }

    printf("  储蓄总额:     %12.2f 元\n", total_saving);
    printf("  借出未收回:   %12.2f 元\n", total_lend);
    printf("  借入未偿还:   %12.2f 元\n", total_borrow);
    printf("  净资产:       %12.2f 元\n",
           total_saving + total_lend - total_borrow);
    print_line();
}

/* ─── 理财分析子菜单 ─── */
static void analysis_menu(void)
{
    int choice;
    do {
        print_title("理财分析");
        printf("  1. 按类别统计收支\n");
        printf("  2. 月度收支报告\n");
        printf("  3. 按成员统计收支\n");
        printf("  4. 资产总览\n");
        printf("  0. 返回主菜单\n");
        print_line();
        choice = read_int("请选择操作: ");
        switch (choice) {
        case 1: analyze_by_category(); pause_wait(); break;
        case 2: analyze_by_month();    pause_wait(); break;
        case 3: analyze_by_member();   pause_wait(); break;
        case 4: asset_overview();      pause_wait(); break;
        case 0: break;
        default: printf("  ? 无效选择\n");
        }
    } while (choice != 0);
}


/* ======================== 主菜单与程序入口 ========================
 *
 * 程序整体流程：
 *
 *   ┌─────────────────────────────────────────────────────────────┐
 *   │                         main()                              │
 *   │    1. load_all()        ← 从文件加载所有数据               │
 *   │    2. init_test_data()  ← 首次运行时加载测试数据           │
 *   │    3. login()           ← 身份验证（3次机会）              │
 *   │    4. main_menu()       ← 进入主菜单循环                   │
 *   │    5. free_all()        ← 释放所有动态内存                 │
 *   └─────────────────────────────────────────────────────────────┘
 *
 *   main_menu() 内部：
 *   ┌─────────────────────────────────────────────────────────────┐
 *   │  do {                                                       │
 *   │      显示功能菜单（6个子模块 + 退出）                       │
 *   │      switch(choice) 调度到对应子模块的 menu 函数            │
 *   │      子模块内部也是 do-while + switch 循环                  │
 *   │  } while (choice != 0);                                     │
 *   │  退出前调用 save_all() 兜底保存                             │
 *   └─────────────────────────────────────────────────────────────┘
 */

/*
 * main_menu - 主菜单循环
 *
 * 功能：显示系统主功能列表，根据用户选择调度到各子模块。
 *       选择0时退出系统，退出前执行 save_all() 确保数据不丢失。
 */
static void main_menu(void)
{
    int choice;
    do {
        print_title("理财管理信息系统 v1.0");
        printf("  1. 家庭成员管理\n");
        printf("  2. 收支类别管理\n");
        printf("  3. 收支记录管理\n");
        printf("  4. 储蓄账户管理\n");
        printf("  5. 借还钱管理\n");
        printf("  6. 理财分析报表\n");
        printf("  0. 退出系统\n");
        print_line();
        choice = read_int("请选择功能: ");
        switch (choice) {
        case 1: member_menu();   break;
        case 2: category_menu(); break;
        case 3: record_menu();   break;
        case 4: saving_menu();   break;
        case 5: loan_menu();     break;
        case 6: analysis_menu(); break;
        case 0:
            save_all();     /* 退出前兜底保存所有数据 */
            printf("\n  感谢使用理财管理系统，再见！\n\n");
            break;
        default: printf("  ? 无效选择，请重新输入\n");
        }
    } while (choice != 0);
}

/*
 * free_all - 释放所有链表内存
 *
 * 功能：程序退出前调用，遍历5条链表逐个释放节点，
 *       防止内存泄漏。
 *
 * 释放策略：头删法——每次保存头指针，将头指针移到下一个节点，
 *           然后释放原头节点，直到链表为空。
 *
 * 注意：虽然操作系统会在进程退出时回收所有内存，
 *       但显式释放是良好的编程习惯，也有助于使用 Valgrind 等工具检测泄漏。
 */
static void free_all(void)
{
    Member   *m; while (g_members) { m = g_members; g_members = m->next; free(m); }
    Category *c; while (g_cats)    { c = g_cats;    g_cats    = c->next; free(c); }
    Record   *r; while (g_records) { r = g_records; g_records = r->next; free(r); }
    Saving   *s; while (g_savings) { s = g_savings; g_savings = s->next; free(s); }
    Loan     *l; while (g_loans)   { l = g_loans;   g_loans   = l->next; free(l); }
}

/*
 * main - 程序入口函数
 *
 * 整体流程：
 *   1. load_all()       - 从5个数据文件加载所有链表数据
 *   2. init_test_data() - 若所有链表为空（首次运行），初始化测试数据
 *   3. login()          - 身份验证，失败则退出（返回码1）
 *   4. main_menu()      - 进入主菜单循环，直到用户选择退出
 *   5. free_all()       - 释放所有动态分配的内存
 *
 * 返回值：
 *   0 - 正常退出
 *   1 - 登录失败退出
 */
int main(void)
{
    load_all();         /* 从文件加载已有数据（首次运行时文件不存在，链表为空） */
    init_test_data();   /* 首次运行时自动初始化测试数据并持久化               */

    if (!login()) {     /* 登录验证，3次失败则退出                               */
        free_all();
        return 1;
    }

    main_menu();        /* 进入主菜单循环（核心业务逻辑）                       */
    free_all();         /* 释放所有动态内存，防止内存泄漏                       */
    return 0;
}
