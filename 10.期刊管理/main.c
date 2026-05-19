/* ╔══════════════════════════════════════════════════════════════════════════╗
 * ║                        期 刊 管 理 系 统 v1.0                          ║
 * ╠══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                        ║
 * ║  【项目简介】                                                          ║
 * ║  本系统是一个基于C语言实现的期刊借阅管理平台，采用链表作为核心数据       ║
 * ║  结构，支持期刊与读者的增删查改、借阅归还、预约排队、超期检查等         ║
 * ║  完整的图书馆期刊管理业务流程。数据通过文本文件持久化存储。             ║
 * ║                                                                        ║
 * ║  【核心数据结构】                                                      ║
 * ║  ┌─────────────────┐    ┌─────────────────┐                           ║
 * ║  │  JournalNode    │    │  ReaderNode     │                           ║
 * ║  │  (期刊链表节点) │    │  (读者链表节点) │                           ║
 * ║  │  - 基本信息     │    │  - 基本信息     │                           ║
 * ║  │  - 借阅状态     │    │  - 借阅计数     │                           ║
 * ║  │  - 预约队列     │    │                 │                           ║
 * ║  └─────────────────┘    └─────────────────┘                           ║
 * ║          │                      │                                      ║
 * ║          └──────────┬───────────┘                                      ║
 * ║                     ▼                                                  ║
 * ║           ┌─────────────────┐                                         ║
 * ║           │ SystemContext   │                                         ║
 * ║           │ (全局上下文)    │                                         ║
 * ║           └─────────────────┘                                         ║
 * ║                                                                        ║
 * ║  【算法亮点】                                                          ║
 * ║  - 链式队列实现预约排队（FIFO，公平调度）                              ║
 * ║  - 子串匹配实现模糊搜索                                                ║
 * ║  - mktime/strftime 实现跨月跨年的日期计算                              ║
 * ║  - '|' 分隔符文件格式，支持含空格的字段存储                            ║
 * ║                                                                        ║
 * ║  【编译方式】                                                          ║
 * ║  gcc -std=c99 -Wall -Wextra -o journal main.c                         ║
 * ║                                                                        ║
 * ║  @author      惠俊卓║
 * ║  @student  424123888888                                                ║
 * ║  @class    华信竞赛队A部║
 * ║  @date     2025-2026学年第二学期                                        ║
 * ╚══════════════════════════════════════════════════════════════════════════╝ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ======================== 常量定义 ======================== */
/*
 * 这些宏定义了系统中所有字符串字段的最大长度限制。
 * 使用宏而非变量，是为了在编译期确定数组大小，避免运行时开销。
 *
 * 设计考量：
 * - 长度均留有+1的'\0'空间（如 MAX_NAME_LEN=64，实际可存63个字符）
 * - MAX_DATE_LEN=11 对应 "YYYY-MM-DD\0" 格式
 * - BORROW_DAYS=30 是默认借阅期限，可按需调整
 * - MAX_RESERVATIONS=10 限制每本期刊的预约人数上限，防止队列无限增长
 */
#define MAX_NAME_LEN      64                /* 期刊/读者名称最大长度（含\0） */
#define MAX_AUTHOR_LEN    32                /* 作者/编者字段最大长度         */
#define MAX_PUB_LEN       64                /* 出版社字段最大长度             */
#define MAX_ISBN_LEN      20                /* ISBN号最大长度（含\0）         */
#define MAX_PHONE_LEN     16                /* 电话号码最大长度（含\0）       */
#define MAX_DEPT_LEN      32                /* 部门/院系名称最大长度          */
#define MAX_DATE_LEN      11                /* 日期字符串长度 "YYYY-MM-DD\0"  */
#define DATA_FILE         "journal_data.dat" /* 数据持久化文件名              */
#define BORROW_DAYS       30                /* 默认借阅天数（从借出日起算）   */
#define MAX_RESERVATIONS  10                /* 每本期刊最大预约排队人数       */

/* ======================== 枚举类型 ======================== */

/*
 * 【期刊借阅状态枚举】
 *
 * 用于标识期刊当前是否可借。采用枚举而非裸整数，提升代码可读性。
 * 只有两种状态：可借阅(0) 或 已借出(1)。
 * 使用枚举值而非直接使用0/1，可以让条件判断语义更清晰，
 * 例如 if (j->status == STATUS_BORROWED) 比 if (j->status == 1) 更易理解。
 */
typedef enum {
    STATUS_AVAILABLE = 0,   /* 可借阅：期刊在架上，可以被借出 */
    STATUS_BORROWED  = 1    /* 已借出：期刊被读者借走，尚未归还 */
} JournalStatus;

/*
 * 【操作结果码枚举】
 *
 * 统一的函数返回状态码，用于向调用方报告操作结果。
 * 采用枚举而非简单的 int 返回值，有两个好处：
 * 1. 代码自文档化——看到 RESULT_DUPLICATE_ID 就知道发生了什么
 * 2. 编译器可以帮助检查 switch 语句的完备性
 *
 * 典型用法：函数返回 OpResult，调用方用 switch 做分支处理。
 */
typedef enum {
    RESULT_SUCCESS = 0,             /* 操作成功 */
    RESULT_NOT_FOUND,               /* 未找到目标元素 */
    RESULT_ALREADY_BORROWED,        /* 期刊已被他人借出 */
    RESULT_NOT_BORROWED,            /* 期刊当前未被借出 */
    RESULT_RESERVATION_FULL,        /* 预约队列已满，无法继续排队 */
    RESULT_DUPLICATE_ID,            /* 编号重复，违反唯一性约束 */
    RESULT_FILE_ERROR               /* 文件读写操作失败 */
} OpResult;

/* ======================== 数据结构定义 ======================== */

/*
 * 【预约队列节点 — 链式队列的基本单元】
 *
 * 采用链表实现队列（而非循环数组），因为：
 * 1. 预约人数上限虽为10，但实际场景中可能调整，链式结构更灵活
 * 2. 入队/出队操作只需修改指针，无需移动元素
 * 3. 内存按需分配，不会浪费固定数组的空间
 *
 * 每个节点只存储一个 reader_id，通过 next 指针串联成链。
 * 队列遵循 FIFO（先进先出）原则，保证预约的公平性。
 */
typedef struct ReservationNode {
    int                     reader_id;  /* 预约读者的唯一编号 */
    struct ReservationNode *next;       /* 指向下一个预约节点（队列中下一位） */
} ReservationNode;

/*
 * 【预约队列管理结构 — 封装队列的元信息】
 *
 * 使用三元组 (front, rear, count) 管理链式队列：
 * - front: 队头指针，指向最先入队的节点（下一个将被服务的预约）
 * - rear:  队尾指针，指向最后入队的节点（新预约插入位置）
 * - count: 当前队列长度，用于快速判断队满/队空，避免每次遍历计数
 *
 * 为什么需要 rear 指针？
 * 如果只有 front，每次入队都要遍历整个链表找到末尾，时间复杂度 O(n)。
 * 维护 rear 指针后，入队操作可以在 O(1) 时间内完成。
 */
typedef struct {
    ReservationNode *front;     /* 队头指针（最早预约的读者） */
    ReservationNode *rear;      /* 队尾指针（最新预约的读者） */
    int              count;     /* 当前预约人数（O(1)获取队列长度） */
} ReservationQueue;

/*
 * 【期刊信息节点 — 单链表节点，存储一本期刊的全部信息】
 *
 * 这是系统的核心数据结构，每个节点代表一本期刊。
 * 采用单链表而非数组的原因：
 * 1. 期刊数量运行时动态变化，链表天然支持动态增删
 * 2. 插入/删除操作只需修改指针，无需移动其他元素
 *
 * 节点内部嵌入了 ReservationQueue，实现"每本期刊独立的预约队列"，
 * 这是聚合设计——将期刊与其关联的预约信息放在一起，
 * 避免了额外的关联表，简化了数据管理。
 *
 * 字段设计说明：
 * - borrower_id: 借阅人ID，0表示无人借阅（利用读者ID从1开始编号的约定）
 * - borrow_date / return_date: 记录借阅时间窗口，用于超期检查
 * - status: 枚举类型，避免魔法数字
 */
typedef struct JournalNode {
    int                 id;                         /* 期刊唯一编号（主键） */
    char                name[MAX_NAME_LEN];         /* 期刊名称             */
    char                author[MAX_AUTHOR_LEN];     /* 作者/编者            */
    char                publisher[MAX_PUB_LEN];     /* 出版社               */
    char                isbn[MAX_ISBN_LEN];         /* ISBN国际标准书号     */
    JournalStatus       status;                     /* 当前借阅状态         */
    int                 borrower_id;                /* 借阅人ID（0=无人借阅） */
    char                borrow_date[MAX_DATE_LEN];  /* 借出日期 YYYY-MM-DD  */
    char                return_date[MAX_DATE_LEN];  /* 应还日期 YYYY-MM-DD  */
    ReservationQueue    reservation;                /* 该期刊的预约队列     */
    struct JournalNode *next;                       /* 链表中下一个期刊节点 */
} JournalNode;

/*
 * 【读者信息节点 — 单链表节点，存储一位读者的基本信息】
 *
 * 与 JournalNode 类似，采用单链表存储读者信息。
 * borrow_count 字段是一个冗余计数器，记录该读者当前借阅的期刊数量。
 *
 * 为什么需要 borrow_count？
 * 如果没有这个字段，每次想知道"某读者借了几本"，都需要遍历整个期刊链表。
 * 维护这个计数器，可以在 O(1) 时间内获取借阅数，空间换时间。
 *
 * 一致性维护：借阅时 +1，归还时 -1，确保与实际借阅记录一致。
 */
typedef struct ReaderNode {
    int                 id;                     /* 读者唯一编号（主键） */
    char                name[MAX_NAME_LEN];     /* 读者姓名             */
    char                dept[MAX_DEPT_LEN];     /* 所在部门/院系        */
    char                phone[MAX_PHONE_LEN];   /* 联系电话             */
    int                 borrow_count;           /* 当前借阅数量（冗余计数） */
    struct ReaderNode  *next;                   /* 链表中下一个读者节点 */
} ReaderNode;

/*
 * 【系统全局上下文 — 持有所有运行时数据的根结构】
 *
 * 将系统的所有状态聚合在一个结构体中，而非使用全局变量。
 * 这样做的好处：
 * 1. 数据流向清晰——所有函数都通过 ctx 参数访问数据
 * 2. 便于测试——可以创建多个独立的上下文实例
 * 3. 避免全局变量的命名污染和隐式耦合
 *
 * journal_list / reader_list 分别是两条单链表的头指针，
 * journal_count / reader_count 是各自链表的长度，避免每次遍历计数。
 */
typedef struct {
    JournalNode *journal_list;      /* 期刊链表头指针（链表入口） */
    ReaderNode  *reader_list;       /* 读者链表头指针（链表入口） */
    int          journal_count;     /* 期刊总数（维护的冗余计数） */
    int          reader_count;      /* 读者总数（维护的冗余计数） */
} SystemContext;

/* ======================== 工具函数 ======================== */
/*
 * 这组函数提供基础的 I/O 辅助和日期计算能力。
 * 它们与业务逻辑无关，被上层函数广泛复用。
 */

/**
 * clear_input_buffer - 清空标准输入缓冲区
 *
 * 【设计背景】
 * C语言的 scanf 在读取数字后会留下换行符'\n'在缓冲区中。
 * 如果不清空，后续的 fgets/safe_gets 会直接读到这个残留的换行符，
 * 导致"跳过输入"的 bug。这是C语言初学者最常见的坑之一。
 *
 * 【实现方式】
 * 逐字符读取并丢弃，直到遇到换行符或EOF为止。
 * 使用 getchar() 而非 fflush(stdin)，因为后者在C标准中是未定义行为。
 */
static void clear_input_buffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
        /* 逐字符丢弃，不做任何处理 */
    }
}

/**
 * safe_gets - 安全读取一行输入（去除末尾换行符）
 * @buf:   目标缓冲区
 * @size:  缓冲区大小（含'\0'空间）
 *
 * 【设计背景】
 * 标准的 gets() 函数已被C11废弃，因为它不检查缓冲区边界，存在缓冲区
 * 溢出风险。本函数基于 fgets() 封装，保留了长度检查的安全性，
 * 同时处理了 fgets() 的两个特殊行为：
 * 1. fgets() 会保留行末的'\n'，需要手动去除
 * 2. 当输入超过缓冲区大小时，剩余字符残留在缓冲区中，需要清空
 *
 * 【安全性保证】
 * - 缓冲区溢出：fgets() 限制了最大读取长度
 * - 未初始化内存：fgets() 返回 NULL 时（遇到EOF），缓冲区被置为空串
 */
static void safe_gets(char *buf, int size)
{
    if (fgets(buf, size, stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';    /* 去除行末换行符 */
        } else {
            /* 输入超过缓冲区大小，换行符仍在缓冲区中，清空之 */
            clear_input_buffer();
        }
    } else {
        /* fgets 返回 NULL（遇到EOF），确保缓冲区为空串 */
        buf[0] = '\0';
    }
}

/**
 * get_current_date - 获取当前系统日期
 * @buf: 目标缓冲区（至少需要 MAX_DATE_LEN=11 字节）
 *
 * 【实现原理】
 * 使用标准库的 time()/localtime() 获取当前时间，再用 sprintf 格式化为
 * "YYYY-MM-DD" 格式。这种格式可以直接用 strcmp 进行字典序比较，
 * 等价于日期大小比较（因为年份在高位，月份次之，日期在低位）。
 */
static void get_current_date(char *buf)
{
    time_t     now = time(NULL);
    struct tm *t   = localtime(&now);
    sprintf(buf, "%04d-%02d-%02d",
            t->tm_year + 1900,  /* struct tm 的年份从1900起算，需加回 */
            t->tm_mon + 1,      /* struct tm 的月份从0起算，需+1      */
            t->tm_mday);
}

/**
 * add_days - 计算日期加上指定天数后的日期
 * @buf:       目标缓冲区，存储结果日期
 * @base_date: 基准日期（"YYYY-MM-DD"格式）
 * @days:      要加的天数（支持负数，表示往前推算）
 *
 * 【算法思路】
 * 1. 将日期字符串解析为 struct tm 结构
 * 2. 用 mktime() 转换为 time_t（自1970-01-01的秒数）
 * 3. 加上 days * 86400 秒（86400 = 24小时 * 60分钟 * 60秒）
 * 4. 用 localtime() 转回 struct tm
 * 5. 格式化输出
 *
 * 【关键点】
 * mktime() 会自动处理溢出：例如1月32日会被自动修正为2月1日。
 * 这意味着跨月、跨年、甚至闰年的计算都是自动正确的，无需手动处理。
 *
 * 时间复杂度: O(1)
 * 空间复杂度: O(1)
 */
static void add_days(char *buf, const char *base_date, int days)
{
    struct tm t = {0};

    /* 步骤1：解析日期字符串到 struct tm */
    sscanf(base_date, "%d-%d-%d", &t.tm_year, &t.tm_mon, &t.tm_mday);
    t.tm_year -= 1900;  /* struct tm 的年份字段：实际年份 - 1900 */
    t.tm_mon  -= 1;     /* struct tm 的月份字段：0-11（一月为0）  */

    /* 步骤2：转换为 epoch 秒数并加上偏移量 */
    time_t epoch = mktime(&t);
    epoch += (time_t)days * 86400;  /* 86400秒 = 1天 */

    /* 步骤3：转换回日期结构并格式化输出 */
    struct tm *result = localtime(&epoch);
    sprintf(buf, "%04d-%02d-%02d",
            result->tm_year + 1900, result->tm_mon + 1, result->tm_mday);
}

/**
 * date_compare - 比较两个日期字符串的大小
 * @a: 日期字符串A（"YYYY-MM-DD"格式）
 * @b: 日期字符串B（"YYYY-MM-DD"格式）
 *
 * 返回值: <0 表示 a 早于 b, 0 表示相等, >0 表示 a 晚于 b
 *
 * 【设计巧妙之处】
 * "YYYY-MM-DD" 格式的设计使得字典序比较（strcmp）等价于日期大小比较。
 * 例如："2025-03-15" < "2025-04-01" 在字典序中成立，在时间序中也成立。
 * 这避免了手动解析年月日分别比较的繁琐逻辑。
 */
static int date_compare(const char *a, const char *b)
{
    return strcmp(a, b);
}

/**
 * print_separator - 打印水平分隔线
 *
 * 使用 Unicode 制表符 "─" 绘制，比纯ASCII的 "---" 更美观。
 */
static void print_separator(void)
{
    printf("────────────────────────────────────────────────────────────\n");
}

/**
 * print_title - 打印带装饰的章节标题
 * @title: 标题文本
 *
 * 输出效果示例：
 *   ──────────────────────────────────
 *     借阅期刊
 *   ──────────────────────────────────
 */
static void print_title(const char *title)
{
    printf("\n");
    print_separator();
    printf("  %s\n", title);
    print_separator();
}

/**
 * pause_screen - 暂停屏幕，等待用户按回车继续
 *
 * 【使用场景】
 * 在显示查询结果等长输出后调用，让用户有时间阅读，
 * 防止菜单界面刷新后内容被冲掉。
 *
 * 【实现细节】
 * 先调用 clear_input_buffer() 清空之前 scanf 残留的换行符，
 * 再用 getchar() 等待用户新的输入。
 */
static void pause_screen(void)
{
    printf("\n按 Enter 键继续...");
    clear_input_buffer();
}

/* ======================== 预约队列操作 ======================== */
/*
 * 预约队列采用链式队列（Linked Queue）实现，支持 FIFO 的预约排队。
 *
 * 队列操作的完整语义：
 * - enqueue（入队）：新预约者排到队尾
 * - dequeue（出队）：从队头取出最先预约的读者
 * - peek（查看队头）：不取出，只查看谁是下一个
 * - clear（清空）：释放所有节点，用于内存清理
 *
 * 入队前会检查两个约束：
 * 1. 队列是否已满（count >= MAX_RESERVATIONS）
 * 2. 是否重复预约（遍历查找相同 reader_id）
 */

/**
 * queue_init - 初始化预约队列
 * @q: 队列指针
 *
 * 将队列的三个字段全部置零/置空，表示空队列。
 * 这个函数在创建新期刊节点时被调用，确保预约队列处于已知的初始状态。
 */
static void queue_init(ReservationQueue *q)
{
    q->front = NULL;
    q->rear  = NULL;
    q->count = 0;
}

/**
 * queue_is_empty - 判断队列是否为空
 * @q: 队列指针
 * 返回: 1=空队列, 0=非空
 *
 * 直接检查 count 字段，O(1) 时间复杂度。
 * 如果没有 count 字段，就需要检查 front == NULL，同样 O(1)，
 * 但 count 在其他场景（如判断队满、显示位置）中更有用。
 */
static int queue_is_empty(const ReservationQueue *q)
{
    return q->count == 0;
}

/**
 * queue_enqueue - 入队操作（添加预约）
 * @q:          队列指针
 * @reader_id:  要预约的读者ID
 *
 * 返回:
 *   RESULT_SUCCESS           - 预约成功
 *   RESULT_RESERVATION_FULL  - 队列已满（超过 MAX_RESERVATIONS 人）
 *   RESULT_DUPLICATE_ID      - 该读者已预约过此期刊
 *
 * 【算法步骤】
 * 1. 检查队列是否已满（count >= MAX_RESERVATIONS）
 * 2. 遍历队列，检查是否重复预约（线性查找）
 * 3. 分配新节点，初始化 reader_id 和 next
 * 4. 如果队列为空，新节点同时是 front 和 rear
 * 5. 否则，链接到 rear->next，更新 rear 指针
 * 6. count++
 *
 * 时间复杂度: O(n)，n为当前预约人数（因为需要检查重复）
 * 空间复杂度: O(1)（除了新分配的节点）
 */
static OpResult queue_enqueue(ReservationQueue *q, int reader_id)
{
    /*--- 约束检查1：队列容量上限 ---*/
    if (q->count >= MAX_RESERVATIONS) {
        return RESULT_RESERVATION_FULL;
    }

    /*--- 约束检查2：防止同一读者重复预约 ---*/
    ReservationNode *p = q->front;
    while (p != NULL) {
        if (p->reader_id == reader_id) {
            return RESULT_DUPLICATE_ID;
        }
        p = p->next;
    }

    /*--- 创建新节点并执行入队 ---*/
    ReservationNode *node = (ReservationNode *)malloc(sizeof(ReservationNode));
    if (node == NULL) {
        printf("错误：内存分配失败！\n");
        exit(EXIT_FAILURE);
    }
    node->reader_id = reader_id;
    node->next      = NULL;

    if (q->rear == NULL) {
        /* 队列为空：新节点同时是队头和队尾 */
        q->front = node;
    } else {
        /* 队列非空：将新节点链接到队尾后面 */
        q->rear->next = node;
    }
    q->rear = node;     /* 更新队尾指针 */
    q->count++;

    return RESULT_SUCCESS;
}

/**
 * queue_dequeue - 出队操作（取出队头预约）
 * @q: 队列指针
 * 返回: 队头预约的读者ID，队列为空时返回-1
 *
 * 【算法步骤】
 * 1. 检查队列是否为空
 * 2. 保存 front 节点的 reader_id
 * 3. 将 front 指针后移到 next
 * 4. 如果队列变空（front == NULL），同时清空 rear
 * 5. 释放原 front 节点的内存
 * 6. count--
 *
 * 注意：步骤4很重要，如果不将 rear 也置空，下次入队时
 * rear 会指向已释放的内存，导致悬空指针（dangling pointer）。
 *
 * 时间复杂度: O(1)
 */
static int queue_dequeue(ReservationQueue *q)
{
    if (queue_is_empty(q)) {
        return -1;
    }

    ReservationNode *node = q->front;
    int reader_id = node->reader_id;

    /* 将队头指针后移一位 */
    q->front = node->next;

    /* 如果队列变空，rear 也必须置空（避免悬空指针） */
    if (q->front == NULL) {
        q->rear = NULL;
    }
    q->count--;

    free(node);     /* 释放已出队节点的内存 */
    return reader_id;
}

/**
 * queue_peek - 查看队头元素（不移除）
 * @q: 队列指针
 * 返回: 队头预约的读者ID，队列为空时返回-1
 *
 * 与 dequeue 的区别：peek 只是"偷看"，不修改队列结构。
 * 用于"归还期刊时提醒管理员下一个预约者是谁"的场景。
 */
static int queue_peek(const ReservationQueue *q)
{
    if (queue_is_empty(q)) {
        return -1;
    }
    return q->front->reader_id;
}

/**
 * queue_clear - 清空队列并释放所有节点内存
 * @q: 队列指针
 *
 * 实现方式：反复调用 dequeue 直到队列为空。
 * 虽然可以用一次遍历+free 完成，但复用 dequeue 逻辑更安全，
 * 因为 dequeue 内部已经正确处理了 front/rear 指针的更新。
 *
 * 调用场景：程序退出前的内存清理，防止内存泄漏。
 */
static void queue_clear(ReservationQueue *q)
{
    while (!queue_is_empty(q)) {
        queue_dequeue(q);
    }
}

/* ======================== 期刊链表操作 ======================== */
/*
 * 期刊链表是系统的核心数据结构，存储所有期刊的信息。
 * 采用无头节点的单链表，头指针为 ctx->journal_list。
 *
 * 设计决策：
 * - 使用尾插法（而非头插法）添加新节点，保持节点在链表中的顺序
 *   与录入顺序一致，方便用户按编号顺序浏览
 * - 查找操作为线性扫描 O(n)，对于课程设计的数据规模足够
 * - 所有操作通过 SystemContext 指针访问数据，避免全局变量
 */

/**
 * journal_create - 创建新的期刊节点
 * @id:         期刊编号（唯一标识）
 * @name:       期刊名称
 * @author:     作者/编者
 * @publisher:  出版社
 * @isbn:       ISBN号
 *
 * 返回: 新创建的期刊节点指针（堆上分配，调用方负责释放）
 *
 * 【实现细节】
 * 使用 calloc 而非 malloc，因为 calloc 会将内存清零，
 * 确保所有 char 数组字段初始化为 '\0'，数字字段初始化为 0。
 * 这比手动逐个字段初始化更安全、更简洁。
 *
 * strncpy 的长度参数用 MAX_XXX_LEN - 1，保留最后一位给 '\0'，
 * 防止超长输入导致缓冲区溢出。
 */
static JournalNode *journal_create(int id, const char *name, const char *author,
                                    const char *publisher, const char *isbn)
{
    JournalNode *node = (JournalNode *)calloc(1, sizeof(JournalNode));
    if (node == NULL) {
        printf("错误：内存分配失败！\n");
        exit(EXIT_FAILURE);
    }

    node->id = id;
    strncpy(node->name,      name,      MAX_NAME_LEN - 1);
    strncpy(node->author,    author,    MAX_AUTHOR_LEN - 1);
    strncpy(node->publisher, publisher, MAX_PUB_LEN - 1);
    strncpy(node->isbn,      isbn,      MAX_ISBN_LEN - 1);
    node->status      = STATUS_AVAILABLE;   /* 新创建的期刊默认可借阅 */
    node->borrower_id = 0;                  /* 0 表示无人借阅 */
    node->borrow_date[0] = '\0';
    node->return_date[0] = '\0';
    queue_init(&node->reservation);         /* 初始化预约队列为空 */
    node->next = NULL;

    return node;
}

/**
 * journal_find_by_id - 按编号精确查找期刊
 * @ctx: 系统上下文
 * @id:  要查找的期刊编号
 * 返回: 找到的节点指针，未找到返回 NULL
 *
 * 简单的线性遍历，时间复杂度 O(n)。
 * 对于课程设计规模（几十到几百条数据）完全够用。
 * 如果数据量增大，可考虑使用哈希表或平衡树优化。
 */
static JournalNode *journal_find_by_id(const SystemContext *ctx, int id)
{
    JournalNode *p = ctx->journal_list;
    while (p != NULL) {
        if (p->id == id) {
            return p;
        }
        p = p->next;
    }
    return NULL;
}

/**
 * journal_find_by_name - 按名称模糊查找期刊（返回第一个匹配项）
 * @ctx:  系统上下文
 * @name: 要搜索的名称关键词
 * 返回: 第一个名称中包含 name 的期刊节点，未找到返回 NULL
 *
 * 使用 strstr() 进行子串匹配，实现"模糊搜索"。
 * 例如输入"计算机"可以匹配到"计算机学报"。
 *
 * 注意：此函数返回第一个匹配项，如需多个结果，
 * 应在调用方循环遍历链表（参考 func_query_journal 中的实现）。
 *
 * __attribute__((unused)) 标记消除编译器警告，
 * 因为此函数虽然声明但未被直接调用（功能在 func_query_journal 中内联实现）。
 */
static JournalNode *journal_find_by_name(const SystemContext *ctx, const char *name)
    __attribute__((unused));
static JournalNode *journal_find_by_name(const SystemContext *ctx, const char *name)
{
    JournalNode *p = ctx->journal_list;
    while (p != NULL) {
        if (strstr(p->name, name) != NULL) {
            return p;
        }
        p = p->next;
    }
    return NULL;
}

/**
 * journal_add - 在期刊链表尾部添加新节点
 * @ctx:  系统上下文
 * @node: 要添加的期刊节点（已创建但未链接）
 * 返回: RESULT_SUCCESS 或 RESULT_DUPLICATE_ID
 *
 * 【算法步骤】
 * 1. 先检查 ID 是否已存在（保证唯一性约束）
 * 2. 如果链表为空，直接将头指针指向新节点
 * 3. 否则遍历到链表末尾，将最后一个节点的 next 指向新节点（尾插法）
 * 4. 更新期刊计数器
 *
 * 为什么用尾插法而非头插法？
 * 头插法虽然 O(1)，但会导致链表顺序与录入顺序相反。
 * 尾插法保持了顺序的一致性，用户浏览时更自然。
 * 代价是每次插入需要遍历到末尾 O(n)，但对于不频繁的录入操作可接受。
 */
static OpResult journal_add(SystemContext *ctx, JournalNode *node)
{
    /*--- 唯一性检查：编号不能重复 ---*/
    if (journal_find_by_id(ctx, node->id) != NULL) {
        return RESULT_DUPLICATE_ID;
    }

    /*--- 尾插法：遍历到链表末尾再链接 ---*/
    if (ctx->journal_list == NULL) {
        ctx->journal_list = node;
    } else {
        JournalNode *p = ctx->journal_list;
        while (p->next != NULL) {
            p = p->next;
        }
        p->next = node;
    }
    ctx->journal_count++;
    return RESULT_SUCCESS;
}

/**
 * journal_print - 打印单个期刊的详细信息
 * @j:   期刊节点
 * @ctx: 系统上下文（用于查找借阅人/预约人的姓名）
 *
 * 输出包含三个层次的信息：
 * 1. 基本信息：编号、名称、作者、出版社、ISBN
 * 2. 借阅状态：可借阅/已借出（含借阅人和日期信息）
 * 3. 预约队列：显示所有预约者的姓名和ID
 *
 * 为了显示借阅人/预约人的姓名（而非只显示ID），需要遍历读者链表查找。
 * 虽然这是 O(n) 操作，但仅用于显示，不影响业务逻辑的正确性。
 */
static void journal_print(const JournalNode *j, const SystemContext *ctx)
{
    printf("  编号: %-6d | 名称: %s\n", j->id, j->name);
    printf("  作者: %s\n", j->author);
    printf("  ISBN: %-15s\n", j->isbn);

    if (j->status == STATUS_AVAILABLE) {
        printf("  状态: [OK] 可借阅\n");
    } else {
        /*--- 查找借阅人姓名（从ID到姓名的反查） ---*/
        const char *borrower_name = "未知";
        ReaderNode *r = ctx->reader_list;
        while (r != NULL) {
            if (r->id == j->borrower_id) {
                borrower_name = r->name;
                break;
            }
            r = r->next;
        }
        printf("  状态: [ERR] 已借出 | 借阅人: %s(ID:%d)\n",
               borrower_name, j->borrower_id);
        printf("  借出日期: %s | 应还日期: %s\n",
               j->borrow_date, j->return_date);
    }

    /*--- 显示预约队列（如有） ---*/
    if (!queue_is_empty(&j->reservation)) {
        printf("  预约队列: ");
        ReservationNode *rn = j->reservation.front;
        while (rn != NULL) {
            /* 查找预约读者的姓名 */
            const char *rname = "未知";
            ReaderNode *r = ctx->reader_list;
            while (r != NULL) {
                if (r->id == rn->reader_id) {
                    rname = r->name;
                    break;
                }
                r = r->next;
            }
            printf("%s(ID:%d)", rname, rn->reader_id);
            if (rn->next != NULL) {
                printf(" -> ");     /* 用箭头表示队列顺序 */
            }
            rn = rn->next;
        }
        printf("\n");
    }
}

/**
 * journal_print_all - 打印所有期刊信息
 * @ctx: 系统上下文
 *
 * 遍历整个期刊链表，逐个调用 journal_print 显示详情。
 * 如果链表为空，显示友好提示而非空白。
 */
static void journal_print_all(const SystemContext *ctx)
{
    if (ctx->journal_count == 0) {
        printf("  暂无期刊信息。\n");
        return;
    }

    JournalNode *p = ctx->journal_list;
    int idx = 1;
    while (p != NULL) {
        printf("  ── 期刊 %d ──\n", idx++);
        journal_print(p, ctx);
        printf("\n");
        p = p->next;
    }
}

/**
 * journal_destroy_all - 释放整个期刊链表的内存
 * @ctx: 系统上下文
 *
 * 【内存释放策略】
 * 遍历链表，对每个节点执行两步清理：
 * 1. queue_clear() — 释放该期刊的预约队列中所有节点
 * 2. free()        — 释放期刊节点本身
 *
 * 使用 "保存next指针再释放当前节点" 的经典模式，
 * 避免释放当前节点后无法访问 next。
 *
 * 释放完成后，将链表头指针和计数器归零，
 * 防止悬空指针被意外访问。
 */
static void journal_destroy_all(SystemContext *ctx)
{
    JournalNode *p = ctx->journal_list;
    while (p != NULL) {
        JournalNode *next = p->next;    /* 先保存下一个节点的地址 */
        queue_clear(&p->reservation);   /* 第1步：释放预约队列 */
        free(p);                        /* 第2步：释放期刊节点 */
        p = next;                       /* 移动到下一个节点 */
    }
    ctx->journal_list  = NULL;
    ctx->journal_count = 0;
}

/* ======================== 读者链表操作 ======================== */
/*
 * 读者链表与期刊链表结构类似，也是无头节点的单链表。
 * 操作逻辑更简单，因为读者节点不嵌套预约队列。
 */

/**
 * reader_create - 创建新读者节点
 * @id:     读者编号（唯一标识）
 * @name:   读者姓名
 * @dept:   所在部门/院系
 * @phone:  联系电话
 * 返回: 新创建的读者节点指针
 *
 * 使用 calloc 保证零初始化，borrow_count 默认为 0。
 */
static ReaderNode *reader_create(int id, const char *name,
                                  const char *dept, const char *phone)
{
    ReaderNode *node = (ReaderNode *)calloc(1, sizeof(ReaderNode));
    if (node == NULL) {
        printf("错误：内存分配失败！\n");
        exit(EXIT_FAILURE);
    }

    node->id = id;
    strncpy(node->name,  name,  MAX_NAME_LEN - 1);
    strncpy(node->dept,  dept,  MAX_DEPT_LEN - 1);
    strncpy(node->phone, phone, MAX_PHONE_LEN - 1);
    node->borrow_count = 0;
    node->next = NULL;

    return node;
}

/**
 * reader_find_by_id - 按编号精确查找读者
 * @ctx: 系统上下文
 * @id:  读者编号
 * 返回: 找到的节点指针，未找到返回 NULL
 */
static ReaderNode *reader_find_by_id(const SystemContext *ctx, int id)
{
    ReaderNode *p = ctx->reader_list;
    while (p != NULL) {
        if (p->id == id) {
            return p;
        }
        p = p->next;
    }
    return NULL;
}

/**
 * reader_add - 在读者链表尾部添加新节点
 * @ctx:  系统上下文
 * @node: 要添加的读者节点
 * 返回: RESULT_SUCCESS 或 RESULT_DUPLICATE_ID
 *
 * 逻辑与 journal_add 一致：先检查唯一性，再尾插。
 */
static OpResult reader_add(SystemContext *ctx, ReaderNode *node)
{
    if (reader_find_by_id(ctx, node->id) != NULL) {
        return RESULT_DUPLICATE_ID;
    }

    if (ctx->reader_list == NULL) {
        ctx->reader_list = node;
    } else {
        ReaderNode *p = ctx->reader_list;
        while (p->next != NULL) {
            p = p->next;
        }
        p->next = node;
    }
    ctx->reader_count++;
    return RESULT_SUCCESS;
}

/**
 * reader_print - 打印单个读者的详细信息
 * @r: 读者节点
 */
static void reader_print(const ReaderNode *r)
{
    printf("  编号: %-6d | 姓名: %s\n", r->id, r->name);
    printf("  部门: %-10s | 电话: %s\n", r->dept, r->phone);
    printf("  当前借阅数: %d\n", r->borrow_count);
}

/**
 * reader_print_all - 打印所有读者信息
 * @ctx: 系统上下文
 */
static void reader_print_all(const SystemContext *ctx)
{
    if (ctx->reader_count == 0) {
        printf("  暂无读者信息。\n");
        return;
    }

    ReaderNode *p = ctx->reader_list;
    int idx = 1;
    while (p != NULL) {
        printf("  ── 读者 %d ──\n", idx++);
        reader_print(p);
        printf("\n");
        p = p->next;
    }
}

/**
 * reader_destroy_all - 释放整个读者链表的内存
 * @ctx: 系统上下文
 *
 * 遍历链表，逐个释放节点。比期刊链表的释放更简单，
 * 因为读者节点不包含嵌套的动态内存结构。
 */
static void reader_destroy_all(SystemContext *ctx)
{
    ReaderNode *p = ctx->reader_list;
    while (p != NULL) {
        ReaderNode *next = p->next;
        free(p);
        p = next;
    }
    ctx->reader_list  = NULL;
    ctx->reader_count = 0;
}

/* ======================== 文件读写操作 ======================== */
/*
 * 数据持久化是本系统的关键功能——程序退出后数据不会丢失。
 *
 * 【文件格式设计】
 * 使用 '|' 作为字段分隔符（而非空格），因为期刊名称、作者等字段
 * 可能包含空格。如果用空格作分隔符，"计算机 学报"会被错误地拆分成
 * 两个字段。'|' 是一个在正常文本中极少出现的字符，作为分隔符更安全。
 *
 * 文件结构（共三段）：
 *   第1行：期刊数量|读者数量（元信息）
 *   期刊数据块：每个期刊占2行
 *     行1：id|name|author|publisher|isbn|status|borrower_id|borrow_date|return_date
 *     行2：预约数量 [reader_id1 reader_id2 ...]
 *   读者数据块：每个读者占1行
 *     行：id|name|dept|phone|borrow_count
 *
 * 【格式化字符串说明】
 * 写入用 fprintf，读取用 fscanf + %[^|] 匹配不含'|'的字符串。
 * %63[^|] 表示"最多读63个非'|'字符"，防止缓冲区溢出。
 */

/**
 * save_data - 保存所有数据到文件
 * @ctx: 系统上下文
 *
 * 【写入顺序】
 * 1. 写入元信息（期刊数和读者数）
 * 2. 遍历期刊链表，逐个写入期刊信息和预约队列
 * 3. 遍历读者链表，逐个写入读者信息
 *
 * 使用 "w" 模式打开文件（覆盖写入），确保每次保存都是完整快照，
 * 而非增量追加。这样即使文件损坏，也只影响最后一次保存。
 */
static void save_data(const SystemContext *ctx)
{
    FILE *fp = fopen(DATA_FILE, "w");
    if (fp == NULL) {
        printf("错误：无法打开文件 %s 进行写入！\n", DATA_FILE);
        return;
    }

    /*--- 写入元信息：期刊总数和读者总数 ---*/
    fprintf(fp, "%d|%d\n", ctx->journal_count, ctx->reader_count);

    /*--- 遍历期刊链表，逐个序列化 ---*/
    JournalNode *j = ctx->journal_list;
    while (j != NULL) {
        /* 行1：期刊基本信息 + 借阅状态 */
        fprintf(fp, "%d|%s|%s|%s|%s|%d|%d|%s|%s\n",
                j->id, j->name, j->author, j->publisher, j->isbn,
                (int)j->status, j->borrower_id,
                j->borrow_date, j->return_date);

        /* 行2：预约队列（预约数 + 各读者ID，空格分隔） */
        fprintf(fp, "%d", j->reservation.count);
        ReservationNode *rn = j->reservation.front;
        while (rn != NULL) {
            fprintf(fp, " %d", rn->reader_id);
            rn = rn->next;
        }
        fprintf(fp, "\n");

        j = j->next;
    }

    /*--- 遍历读者链表，逐个序列化 ---*/
    ReaderNode *r = ctx->reader_list;
    while (r != NULL) {
        fprintf(fp, "%d|%s|%s|%s|%d\n",
                r->id, r->name, r->dept, r->phone, r->borrow_count);
        r = r->next;
    }

    fclose(fp);
    printf("  数据已保存到 %s\n", DATA_FILE);
}

/**
 * load_data - 从文件加载数据
 * @ctx: 系统上下文
 * 返回: 1=加载成功, 0=文件不存在或格式错误
 *
 * 【错误处理策略】
 * - 文件不存在：返回0，调用方决定是报错还是以空数据启动
 * - 格式错误：尽量读取已有数据，遇到错误时 break 跳出循环
 *   而非直接退出，体现了"尽力加载"的容错思想
 *
 * 【fscanf 格式字符串解析】
 * %d|%63[^|]|%31[^|]|%63[^|]|%19[^|]|%d|%d|%10[^|]|%10[^\n]
 *  ^    ^        ^        ^        ^      ^   ^       ^
 *  |    |        |        |        |      |   |       └ 应还日期（最多10字符，不含\n）
 *  |    |        |        |        |      |   └ 借出日期（最多10字符，不含|）
 *  |    |        |        |        |      └ 借阅人ID
 *  |    |        |        |        └ 借阅状态
 *  |    |        |        └ ISBN（最多19字符）
 *  |    |        └ 出版社（最多63字符）
 *  |    └ 作者（最多31字符）
 *  └ 期刊ID
 */
static int load_data(SystemContext *ctx)
{
    FILE *fp = fopen(DATA_FILE, "r");
    if (fp == NULL) {
        /* 文件不存在，首次运行属于正常情况 */
        return 0;
    }

    int jcount = 0, rcount = 0;
    if (fscanf(fp, "%d|%d", &jcount, &rcount) != 2) {
        fclose(fp);
        return 0;
    }
    fgetc(fp);  /* 消耗第一行末尾的换行符 */

    /*--- 读取期刊数据 ---*/
    for (int i = 0; i < jcount; i++) {
        int id, status_int, borrower_id;
        char name[MAX_NAME_LEN], author[MAX_AUTHOR_LEN];
        char publisher[MAX_PUB_LEN], isbn[MAX_ISBN_LEN];
        char borrow_date[MAX_DATE_LEN], return_date[MAX_DATE_LEN];

        /* 使用 %[^|] 读取含空格的字段 */
        if (fscanf(fp, "%d|%63[^|]|%31[^|]|%63[^|]|%19[^|]|%d|%d|%10[^|]|%10[^\n]",
                   &id, name, author, publisher, isbn,
                   &status_int, &borrower_id,
                   borrow_date, return_date) != 9) {
            break;  /* 格式错误，停止加载 */
        }
        fgetc(fp);  /* 消耗行末换行符 */

        /* 构造期刊节点并恢复借阅状态 */
        JournalNode *node = journal_create(id, name, author, publisher, isbn);
        node->status      = (JournalStatus)status_int;
        node->borrower_id = borrower_id;
        strncpy(node->borrow_date, borrow_date, MAX_DATE_LEN - 1);
        strncpy(node->return_date, return_date, MAX_DATE_LEN - 1);

        /* 读取预约队列数据 */
        int res_count = 0;
        if (fscanf(fp, "%d", &res_count) == 1) {
            for (int j = 0; j < res_count; j++) {
                int rid = 0;
                if (fscanf(fp, " %d", &rid) == 1) {
                    queue_enqueue(&node->reservation, rid);
                }
            }
        }
        fgetc(fp);  /* 消耗预约行末换行符 */

        journal_add(ctx, node);
    }

    /*--- 读取读者数据 ---*/
    for (int i = 0; i < rcount; i++) {
        int id, borrow_count;
        char name[MAX_NAME_LEN], dept[MAX_DEPT_LEN], phone[MAX_PHONE_LEN];

        if (fscanf(fp, "%d|%63[^|]|%31[^|]|%15[^|]|%d",
                   &id, name, dept, phone, &borrow_count) != 5) {
            break;
        }
        fgetc(fp);

        ReaderNode *node = reader_create(id, name, dept, phone);
        node->borrow_count = borrow_count;
        reader_add(ctx, node);
    }

    fclose(fp);
    printf("  已从 %s 加载 %d 个期刊、%d 个读者。\n",
           DATA_FILE, ctx->journal_count, ctx->reader_count);
    return 1;
}

/* ======================== 核心业务功能 ======================== */
/*
 * 以下函数实现了系统的9大功能模块，每个函数对应菜单中的一个选项。
 * 所有函数都遵循统一的模式：
 *   1. 打印标题
 *   2. 获取用户输入
 *   3. 执行业务逻辑
 *   4. 输出结果
 *   5. 必要时保存数据
 *
 * 错误处理：使用 scanf 的返回值检查输入合法性，
 * 遇到非法输入时提示用户并安全返回，而非崩溃。
 */

/**
 * func_add_journal - 功能1：录入新期刊
 * @ctx: 系统上下文
 *
 * 【业务流程】
 * 1. 获取用户输入的期刊信息（编号、名称、作者、出版社、ISBN）
 * 2. 创建期刊节点
 * 3. 尝试添加到链表（检查编号唯一性）
 * 4. 成功则保存数据到文件
 *
 * 【输入处理】
 * 编号使用 scanf("%d") 读取整数，之后调用 clear_input_buffer() 清空残留。
 * 其他字段使用 safe_gets() 读取，支持含空格的输入（如"计算机 学报"）。
 */
static void func_add_journal(SystemContext *ctx)
{
    print_title("录入新期刊");

    int id;
    char name[MAX_NAME_LEN], author[MAX_AUTHOR_LEN];
    char publisher[MAX_PUB_LEN], isbn[MAX_ISBN_LEN];

    printf("  请输入期刊编号: ");
    if (scanf("%d", &id) != 1) {
        clear_input_buffer();
        printf("  [ERR] 无效输入，请输入数字编号。\n");
        return;
    }
    clear_input_buffer();

    printf("  请输入期刊名称: ");
    safe_gets(name, MAX_NAME_LEN);

    printf("  请输入作者/编者: ");
    safe_gets(author, MAX_AUTHOR_LEN);

    printf("  请输入出版社: ");
    safe_gets(publisher, MAX_PUB_LEN);

    printf("  请输入ISBN号: ");
    safe_gets(isbn, MAX_ISBN_LEN);

    JournalNode *node = journal_create(id, name, author, publisher, isbn);
    OpResult res = journal_add(ctx, node);

    if (res == RESULT_DUPLICATE_ID) {
        printf("  [ERR] 错误：编号 %d 已存在！\n", id);
        free(node);     /* 添加失败，释放已分配的节点 */
    } else {
        printf("  [OK] 期刊 \"%s\" (ID:%d) 录入成功！\n", name, id);
        save_data(ctx); /* 持久化保存 */
    }
}

/**
 * func_add_reader - 功能2：录入新读者
 * @ctx: 系统上下文
 *
 * 与 func_add_journal 逻辑对称，获取读者信息后创建节点并添加。
 */
static void func_add_reader(SystemContext *ctx)
{
    print_title("录入新读者");

    int id;
    char name[MAX_NAME_LEN], dept[MAX_DEPT_LEN], phone[MAX_PHONE_LEN];

    printf("  请输入读者编号: ");
    if (scanf("%d", &id) != 1) {
        clear_input_buffer();
        printf("  [ERR] 无效输入，请输入数字编号。\n");
        return;
    }
    clear_input_buffer();

    printf("  请输入读者姓名: ");
    safe_gets(name, MAX_NAME_LEN);

    printf("  请输入所在部门/院系: ");
    safe_gets(dept, MAX_DEPT_LEN);

    printf("  请输入联系电话: ");
    safe_gets(phone, MAX_PHONE_LEN);

    ReaderNode *node = reader_create(id, name, dept, phone);
    OpResult res = reader_add(ctx, node);

    if (res == RESULT_DUPLICATE_ID) {
        printf("  [ERR] 错误：编号 %d 已存在！\n", id);
        free(node);
    } else {
        printf("  [OK] 读者 \"%s\" (ID:%d) 录入成功！\n", name, id);
        save_data(ctx);
    }
}

/**
 * func_query_journal - 功能3：查询期刊
 * @ctx: 系统上下文
 *
 * 【两种查询模式】
 * 模式1（管理员）：显示所有期刊的完整信息
 * 模式2（读者）：按名称关键词模糊搜索
 *
 * 模糊搜索使用 strstr() 进行子串匹配，
 * 遍历整个链表收集所有匹配结果，而非只返回第一个。
 * 这比 journal_find_by_name() 更实用——用户通常想看到所有匹配项。
 */
static void func_query_journal(SystemContext *ctx)
{
    print_title("期刊查询");
    printf("  1. 查询所有期刊（管理员）\n");
    printf("  2. 按名称查询期刊（读者）\n");
    printf("  请选择: ");

    int choice;
    if (scanf("%d", &choice) != 1) {
        clear_input_buffer();
        printf("  [ERR] 无效输入。\n");
        return;
    }
    clear_input_buffer();

    if (choice == 1) {
        /*--- 模式1：管理员查看全部期刊 ---*/
        printf("\n");
        print_title("所有期刊信息");
        journal_print_all(ctx);
        pause_screen();
    } else if (choice == 2) {
        /*--- 模式2：按关键词模糊搜索 ---*/
        char keyword[MAX_NAME_LEN];
        printf("  请输入期刊名称关键词: ");
        safe_gets(keyword, MAX_NAME_LEN);

        printf("\n  搜索结果:\n");
        JournalNode *p = ctx->journal_list;
        int found = 0;
        while (p != NULL) {
            if (strstr(p->name, keyword) != NULL) {
                printf("  ──────────────\n");
                journal_print(p, ctx);
                printf("\n");
                found++;
            }
            p = p->next;
        }

        if (found == 0) {
            printf("  未找到包含 \"%s\" 的期刊。\n", keyword);
        } else {
            printf("  共找到 %d 个匹配结果。\n", found);
        }
        pause_screen();
    } else {
        printf("  [ERR] 无效选择。\n");
    }
}

/**
 * func_query_reader - 功能4：查询读者信息
 * @ctx: 系统上下文
 *
 * 【两种查询模式】
 * 模式1：显示所有读者基本信息
 * 模式2：按编号查询单个读者，并额外显示其当前借阅的所有期刊
 *
 * 模式2的"借阅记录"是通过遍历期刊链表反查实现的：
 * 对每本已借出的期刊，检查 borrower_id 是否等于目标读者ID。
 * 虽然是 O(m) 的操作（m=期刊总数），但对于查询功能可接受。
 */
static void func_query_reader(SystemContext *ctx)
{
    print_title("读者信息查询");
    printf("  1. 查询所有读者\n");
    printf("  2. 按编号查询读者\n");
    printf("  请选择: ");

    int choice;
    if (scanf("%d", &choice) != 1) {
        clear_input_buffer();
        printf("  [ERR] 无效输入。\n");
        return;
    }
    clear_input_buffer();

    if (choice == 1) {
        printf("\n");
        print_title("所有读者信息");
        reader_print_all(ctx);
        pause_screen();
    } else if (choice == 2) {
        int id;
        printf("  请输入读者编号: ");
        if (scanf("%d", &id) != 1) {
            clear_input_buffer();
            printf("  [ERR] 无效输入。\n");
            return;
        }
        clear_input_buffer();

        ReaderNode *r = reader_find_by_id(ctx, id);
        if (r == NULL) {
            printf("  [ERR] 未找到编号为 %d 的读者。\n", id);
        } else {
            printf("\n");
            reader_print(r);

            /*--- 反查该读者当前借阅的所有期刊 ---*/
            printf("  借阅的期刊:\n");
            JournalNode *j = ctx->journal_list;
            int has_borrow = 0;
            while (j != NULL) {
                if (j->status == STATUS_BORROWED && j->borrower_id == id) {
                    printf("    - %s (ID:%d, 应还: %s)\n",
                           j->name, j->id, j->return_date);
                    has_borrow = 1;
                }
                j = j->next;
            }
            if (!has_borrow) {
                printf("    （无借阅记录）\n");
            }
        }
        pause_screen();
    } else {
        printf("  [ERR] 无效选择。\n");
    }
}

/**
 * func_borrow_journal - 功能5：借阅期刊
 * @ctx: 系统上下文
 *
 * 【借阅流程】
 *   输入期刊ID和读者ID
 *       │
 *       ▼
 *   查找期刊是否存在？ ──── 否 ──→ 报错返回
 *       │ 是
 *       ▼
 *   查找读者是否存在？ ──── 否 ──→ 报错返回
 *       │ 是
 *       ▼
 *   期刊是否可借？ ──────── 否 ──→ 提示已被借出，建议预约
 *       │ 是
 *       ▼
 *   修改期刊状态为"已借出"
 *   记录借阅人ID、借出日期、应还日期
 *   读者借阅计数 +1
 *       │
 *       ▼
 *   保存数据到文件
 *
 * 【日期计算】
 * 应还日期 = 当前日期 + BORROW_DAYS(30天)
 * 使用 add_days() 函数自动处理跨月跨年。
 */
static void func_borrow_journal(SystemContext *ctx)
{
    print_title("借阅期刊");

    int journal_id, reader_id;
    printf("  请输入期刊编号: ");
    if (scanf("%d", &journal_id) != 1) {
        clear_input_buffer();
        printf("  [ERR] 无效输入。\n");
        return;
    }
    printf("  请输入读者编号: ");
    if (scanf("%d", &reader_id) != 1) {
        clear_input_buffer();
        printf("  [ERR] 无效输入。\n");
        return;
    }
    clear_input_buffer();

    /*--- 步骤1：验证期刊存在性 ---*/
    JournalNode *j = journal_find_by_id(ctx, journal_id);
    if (j == NULL) {
        printf("  [ERR] 未找到编号为 %d 的期刊。\n", journal_id);
        return;
    }

    /*--- 步骤2：验证读者存在性 ---*/
    ReaderNode *r = reader_find_by_id(ctx, reader_id);
    if (r == NULL) {
        printf("  [ERR] 未找到编号为 %d 的读者。\n", reader_id);
        return;
    }

    /*--- 步骤3：检查期刊是否可借 ---*/
    if (j->status == STATUS_BORROWED) {
        ReaderNode *cur = reader_find_by_id(ctx, j->borrower_id);
        const char *cur_name = (cur != NULL) ? cur->name : "未知";
        printf("  [ERR] 期刊 \"%s\" 已被借出（借阅人: %s），无法借阅。\n",
               j->name, cur_name);
        printf("  [TIP] 提示：您可以选择预定期刊。\n");
        return;
    }

    /*--- 步骤4：执行借阅操作 ---*/
    j->status      = STATUS_BORROWED;
    j->borrower_id = reader_id;
    get_current_date(j->borrow_date);
    add_days(j->return_date, j->borrow_date, BORROW_DAYS);
    r->borrow_count++;

    printf("  [OK] 借阅成功！\n");
    printf("  期刊: %s (ID:%d)\n", j->name, j->id);
    printf("  读者: %s (ID:%d)\n", r->name, r->id);
    printf("  借出日期: %s\n", j->borrow_date);
    printf("  应还日期: %s（%d天后）\n", j->return_date, BORROW_DAYS);

    save_data(ctx);
}

/**
 * func_return_journal - 功能6：归还期刊
 * @ctx: 系统上下文
 *
 * 【归还流程】
 *   输入期刊ID
 *       │
 *       ▼
 *   期刊是否存在？ ──── 否 ──→ 报错返回
 *       │ 是
 *       ▼
 *   期刊是否已借出？ ── 否 ──→ 提示无需归还
 *       │ 是
 *       ▼
 *   检查是否超期（当前日期 > 应还日期）
 *       │
 *       ▼
 *   清除借阅状态，归还人借阅计数 -1
 *       │
 *       ▼
 *   检查预约队列 ──── 有人预约 ──→ 提醒管理员
 *       │                              │
 *       │                          管理员选择是否自动办理借阅
 *       │                              │ 是
 *       │                              ▼
 *       │                          出队，为预约者办理借阅
 *       ▼
 *   保存数据到文件
 *
 * 【预约联动设计】
 * 当期刊归还时，如果有预约者在排队，系统会提醒管理员。
 * 管理员可以选择立即为队头预约者办理借阅，实现"归还-预约-借阅"的自动流转。
 * 这是队列数据结构在实际业务中的典型应用。
 */
static void func_return_journal(SystemContext *ctx)
{
    print_title("归还期刊");

    int journal_id;
    printf("  请输入期刊编号: ");
    if (scanf("%d", &journal_id) != 1) {
        clear_input_buffer();
        printf("  [ERR] 无效输入。\n");
        return;
    }
    clear_input_buffer();

    JournalNode *j = journal_find_by_id(ctx, journal_id);
    if (j == NULL) {
        printf("  [ERR] 未找到编号为 %d 的期刊。\n", journal_id);
        return;
    }

    if (j->status == STATUS_AVAILABLE) {
        printf("  [ERR] 期刊 \"%s\" 当前未被借出，无需归还。\n", j->name);
        return;
    }

    /*--- 获取原借阅人信息 ---*/
    ReaderNode *r = reader_find_by_id(ctx, j->borrower_id);

    /*--- 超期检查 ---*/
    char today[MAX_DATE_LEN];
    get_current_date(today);
    if (date_compare(today, j->return_date) > 0) {
        printf("  [WARN]  该期刊已超期！应还日期: %s，当前日期: %s\n",
               j->return_date, today);
    }

    printf("  [OK] 期刊 \"%s\" 已归还！\n", j->name);
    if (r != NULL) {
        printf("  原借阅人: %s (ID:%d)\n", r->name, r->id);
        r->borrow_count--;
    }

    /*--- 清除借阅状态 ---*/
    j->status      = STATUS_AVAILABLE;
    j->borrower_id = 0;
    j->borrow_date[0] = '\0';
    j->return_date[0] = '\0';

    /*--- 预约队列联动处理 ---*/
    if (!queue_is_empty(&j->reservation)) {
        int next_reader_id = queue_peek(&j->reservation);
        ReaderNode *nr = reader_find_by_id(ctx, next_reader_id);
        printf("\n  [NOTE] 预约提醒：\n");
        if (nr != NULL) {
            printf("  读者 \"%s\" (ID:%d) 预约了此期刊，请通知其前来借阅。\n",
                   nr->name, nr->id);
        } else {
            printf("  读者 (ID:%d) 预约了此期刊，请通知其前来借阅。\n",
                   next_reader_id);
        }
        printf("  是否现在为其办理借阅？(1-是 / 0-否): ");

        int auto_borrow;
        if (scanf("%d", &auto_borrow) != 1) {
            auto_borrow = 0;    /* 输入无效时默认不自动办理 */
        }
        clear_input_buffer();

        if (auto_borrow == 1) {
            /*--- 出队并为预约者办理借阅 ---*/
            queue_dequeue(&j->reservation);

            j->status      = STATUS_BORROWED;
            j->borrower_id = next_reader_id;
            get_current_date(j->borrow_date);
            add_days(j->return_date, j->borrow_date, BORROW_DAYS);

            if (nr != NULL) {
                nr->borrow_count++;
                printf("  [OK] 已为读者 \"%s\" 办理借阅，应还日期: %s\n",
                       nr->name, j->return_date);
            }
        }
    }

    save_data(ctx);
}

/**
 * func_reserve_journal - 功能7：预定期刊
 * @ctx: 系统上下文
 *
 * 【预约规则】
 * 1. 只有已借出的期刊才能预约（可借阅的应直接借阅）
 * 2. 每本期刊最多 MAX_RESERVATIONS(10) 人预约
 * 3. 同一读者不能重复预约同一本期刊
 * 4. 预约遵循 FIFO 队列，先预约者先被服务
 *
 * 【业务流程】
 * 验证期刊和读者存在性 → 检查期刊是否已借出 → 尝试入队 → 反馈结果
 */
static void func_reserve_journal(SystemContext *ctx)
{
    print_title("预定期刊");

    int journal_id, reader_id;
    printf("  请输入期刊编号: ");
    if (scanf("%d", &journal_id) != 1) {
        clear_input_buffer();
        printf("  [ERR] 无效输入。\n");
        return;
    }
    printf("  请输入读者编号: ");
    if (scanf("%d", &reader_id) != 1) {
        clear_input_buffer();
        printf("  [ERR] 无效输入。\n");
        return;
    }
    clear_input_buffer();

    JournalNode *j = journal_find_by_id(ctx, journal_id);
    if (j == NULL) {
        printf("  [ERR] 未找到编号为 %d 的期刊。\n", journal_id);
        return;
    }

    ReaderNode *r = reader_find_by_id(ctx, reader_id);
    if (r == NULL) {
        printf("  [ERR] 未找到编号为 %d 的读者。\n", reader_id);
        return;
    }

    /*--- 预约前提：期刊必须已被借出 ---*/
    if (j->status == STATUS_AVAILABLE) {
        printf("  [ERR] 期刊 \"%s\" 当前可借阅，请直接借阅，无需预约。\n", j->name);
        return;
    }

    /*--- 尝试入队 ---*/
    OpResult res = queue_enqueue(&j->reservation, reader_id);
    switch (res) {
    case RESULT_SUCCESS:
        printf("  [OK] 预约成功！\n");
        printf("  期刊: %s (ID:%d)\n", j->name, j->id);
        printf("  读者: %s (ID:%d)\n", r->name, r->id);
        printf("  当前预约位置: 第 %d 位\n", j->reservation.count);
        printf("  [TIP] 该期刊归还后将自动通知您。\n");
        save_data(ctx);
        break;
    case RESULT_RESERVATION_FULL:
        printf("  [ERR] 抱歉，该期刊预约队列已满（最多%d人）。\n",
               MAX_RESERVATIONS);
        break;
    case RESULT_DUPLICATE_ID:
        printf("  [ERR] 您已预约过此期刊，请勿重复预约。\n");
        break;
    default:
        printf("  [ERR] 预约失败。\n");
        break;
    }
}

/**
 * func_statistics - 功能8：统计信息
 * @ctx: 系统上下文
 *
 * 【统计维度】
 * 1. 期刊借阅率：已借出数 / 总数 * 100%
 * 2. 读者活跃度：找到借阅数量最多的读者
 * 3. 预约队列总长度：所有期刊预约数之和
 *
 * 通过一次遍历完成所有统计，时间复杂度 O(n+m)，
 * n=期刊数，m=读者数。
 */
static void func_statistics(SystemContext *ctx)
{
    print_title("统计信息");

    /*--- 期刊借阅统计 ---*/
    int total     = ctx->journal_count;
    int borrowed  = 0;
    int available = 0;

    JournalNode *j = ctx->journal_list;
    while (j != NULL) {
        if (j->status == STATUS_BORROWED) {
            borrowed++;
        } else {
            available++;
        }
        j = j->next;
    }

    printf("  [STAT] 期刊统计:\n");
    printf("     总数: %d\n", total);
    printf("     已借出: %d\n", borrowed);
    printf("     可借阅: %d\n", available);
    if (total > 0) {
        printf("     借阅率: %.1f%%\n", (double)borrowed / total * 100);
    }

    /*--- 读者统计：找出最活跃读者 ---*/
    printf("\n  [STAT] 读者统计:\n");
    printf("     读者总数: %d\n", ctx->reader_count);

    ReaderNode *most_active = NULL;
    int max_borrow = 0;
    ReaderNode *r = ctx->reader_list;
    while (r != NULL) {
        if (r->borrow_count > max_borrow) {
            max_borrow = r->borrow_count;
            most_active = r;
        }
        r = r->next;
    }
    if (most_active != NULL && max_borrow > 0) {
        printf("     最活跃读者: %s (ID:%d, 借阅%d本)\n",
               most_active->name, most_active->id, max_borrow);
    }

    /*--- 预约统计 ---*/
    int total_reservations = 0;
    j = ctx->journal_list;
    while (j != NULL) {
        total_reservations += j->reservation.count;
        j = j->next;
    }
    printf("\n  [STAT] 预约统计:\n");
    printf("     待处理预约: %d\n", total_reservations);

    pause_screen();
}

/**
 * func_check_overdue - 功能9：检查超期借阅
 * @ctx: 系统上下文
 *
 * 【算法思路】
 * 遍历所有期刊，筛选出满足以下两个条件的记录：
 *   1. status == STATUS_BORROWED（已被借出）
 *   2. 当前日期 > 应还日期（已超期）
 *
 * 日期比较利用了 "YYYY-MM-DD" 格式的字典序与时间序一致的特性。
 *
 * 时间复杂度: O(n)，n=期刊总数
 * 空间复杂度: O(1)
 */
static void func_check_overdue(SystemContext *ctx)
{
    print_title("超期借阅检查");

    char today[MAX_DATE_LEN];
    get_current_date(today);

    printf("  当前日期: %s\n\n", today);

    JournalNode *j = ctx->journal_list;
    int overdue_count = 0;

    while (j != NULL) {
        if (j->status == STATUS_BORROWED &&
            date_compare(today, j->return_date) > 0) {
            /*--- 找到超期期刊，显示详情 ---*/
            ReaderNode *r = reader_find_by_id(ctx, j->borrower_id);
            printf("  [WARN]  超期期刊: %s (ID:%d)\n", j->name, j->id);
            printf("     借阅人: %s (ID:%d)\n",
                   r ? r->name : "未知", j->borrower_id);
            printf("     应还日期: %s\n\n", j->return_date);
            overdue_count++;
        }
        j = j->next;
    }

    if (overdue_count == 0) {
        printf("  [OK] 当前没有超期借阅。\n");
    } else {
        printf("  共有 %d 本期刊超期未还。\n", overdue_count);
    }

    pause_screen();
}

/* ======================== 测试数据 ======================== */
/*
 * 本函数预置了一组测试数据，用于快速验证系统功能。
 * 测试数据包括：
 * - 8本学术期刊（覆盖计算机、电子、通信、AI、物联网等领域）
 * - 5名读者（来自不同学院）
 * - 2个借阅场景（张三借计算机学报，李四借软件学报）
 * - 1个预约场景（王五预约被张三借走的计算机学报）
 *
 * 加载测试数据后会自动保存到文件，后续可选择"正常模式"继续操作。
 */

/**
 * load_test_data - 加载预置测试数据
 * @ctx: 系统上下文
 *
 * 【测试场景设计】
 * 场景覆盖了系统的核心业务流程：
 * 1. 期刊和读者的批量录入
 * 2. 借阅操作（两本期刊分别被两人借走）
 * 3. 预约操作（王五预约已被张三借走的期刊）
 * 这些数据足以让用户快速体验系统的所有主要功能。
 */
static void load_test_data(SystemContext *ctx)
{
    printf("  正在加载测试数据...\n");

    /*--- 添加测试期刊（8本） ---*/
    /* 使用结构体数组批量定义，比逐个调用更紧凑 */
    struct {
        int id;
        const char *name, *author, *publisher, *isbn;
    } test_journals[] = {
        { 1001, "计算机学报",   "中科院计算所", "科学出版社",    "978-7-03-000001-1" },
        { 1002, "软件学报",     "中科院软件所", "科学出版社",    "978-7-03-000002-2" },
        { 1003, "电子学报",     "中国电子学会", "电子工业出版社", "978-7-121-00003-3" },
        { 1004, "通信学报",     "中国通信学会", "人民邮电出版社", "978-7-115-00004-4" },
        { 1005, "人工智能学报", "中国AI学会",  "清华大学出版社", "978-7-302-00005-5" },
        { 1006, "数据科学期刊", "数据科学协会", "机械工业出版社", "978-7-111-00006-6" },
        { 1007, "物联网技术",   "工信部",      "电子工业出版社", "978-7-121-00007-7" },
        { 1008, "网络安全学报", "国家安全部",  "国防工业出版社", "978-7-118-00008-8" },
    };

    int jcount = sizeof(test_journals) / sizeof(test_journals[0]);
    for (int i = 0; i < jcount; i++) {
        JournalNode *node = journal_create(
            test_journals[i].id,
            test_journals[i].name,
            test_journals[i].author,
            test_journals[i].publisher,
            test_journals[i].isbn
        );
        journal_add(ctx, node);
    }

    /*--- 添加测试读者（5人） ---*/
    struct {
        int id;
        const char *name, *dept, *phone;
    } test_readers[] = {
        { 2001, "张三", "计算机学院", "13800001111" },
        { 2002, "李四", "电子学院",   "13800002222" },
        { 2003, "王五", "通信学院",   "13800003333" },
        { 2004, "赵六", "自动化学院", "13800004444" },
        { 2005, "钱七", "物联网学院", "13800005555" },
    };

    int rcount = sizeof(test_readers) / sizeof(test_readers[0]);
    for (int i = 0; i < rcount; i++) {
        ReaderNode *node = reader_create(
            test_readers[i].id,
            test_readers[i].name,
            test_readers[i].dept,
            test_readers[i].phone
        );
        reader_add(ctx, node);
    }

    /*--- 模拟借阅场景 ---*/
    /* 张三(ID:2001)借阅「计算机学报」(ID:1001) */
    /* 李四(ID:2002)借阅「软件学报」(ID:1002)     */
    JournalNode *j1 = journal_find_by_id(ctx, 1001);
    JournalNode *j2 = journal_find_by_id(ctx, 1002);
    if (j1 && j2) {
        j1->status      = STATUS_BORROWED;
        j1->borrower_id = 2001;
        get_current_date(j1->borrow_date);
        add_days(j1->return_date, j1->borrow_date, BORROW_DAYS);

        j2->status      = STATUS_BORROWED;
        j2->borrower_id = 2002;
        get_current_date(j2->borrow_date);
        add_days(j2->return_date, j2->borrow_date, BORROW_DAYS);

        ReaderNode *r1 = reader_find_by_id(ctx, 2001);
        ReaderNode *r2 = reader_find_by_id(ctx, 2002);
        if (r1) r1->borrow_count = 1;
        if (r2) r2->borrow_count = 1;
    }

    /*--- 模拟预约场景 ---*/
    /* 王五(ID:2003)预约「计算机学报」(当前被张三借走） */
    if (j1) {
        queue_enqueue(&j1->reservation, 2003);
    }

    printf("  [OK] 测试数据加载完成：%d个期刊，%d个读者\n",
           ctx->journal_count, ctx->reader_count);
    printf("  其中：张三借阅「计算机学报」，李四借阅「软件学报」\n");
    printf("        王五预约了「计算机学报」\n");

    save_data(ctx);
}

/* ======================== 菜单系统 ======================== */
/*
 * 菜单系统采用经典的"打印菜单 → 读取选择 → 分发执行"循环模式。
 * 使用 Unicode 边框字符绘制菜单框，提升视觉效果。
 */

/**
 * print_menu - 打印主菜单界面
 *
 * 使用 Unicode 制表符（┌─┐│└─┘）绘制边框，
 * 比纯ASCII的 [+---+] 更加美观。
 * 选项编号 1-9 对应功能，0 退出。
 */
static void print_menu(void)
{
    print_title("期刊管理系统 v1.0");
    printf("  ┌─────────────────────────────────────┐\n");
    printf("  │  1. 录入期刊                         │\n");
    printf("  │  2. 录入读者                         │\n");
    printf("  │  3. 查询期刊                         │\n");
    printf("  │  4. 查询读者                         │\n");
    printf("  │  5. 借阅期刊                         │\n");
    printf("  │  6. 归还期刊                         │\n");
    printf("  │  7. 预定期刊                         │\n");
    printf("  │  8. 统计信息                         │\n");
    printf("  │  9. 超期检查                         │\n");
    printf("  │  0. 退出系统                         │\n");
    printf("  └─────────────────────────────────────┘\n");
    printf("  请选择功能 [0-9]: ");
}

/**
 * main_menu - 主菜单事件循环
 * @ctx: 系统上下文
 *
 * 【事件循环模式】
 * 这是一个典型的事件驱动循环（Event Loop）：
 *   while (running) {
 *       显示菜单 → 读取用户输入 → 分发到对应处理函数
 *   }
 * 每次循环处理一个用户请求，直到用户选择退出（choice == 0）。
 *
 * 退出前会调用 save_data() 确保最新数据被持久化，
 * 即使用户忘记手动保存也不会丢失数据。
 */
static void main_menu(SystemContext *ctx)
{
    int running = 1;

    while (running) {
        print_menu();

        int choice;
        if (scanf("%d", &choice) != 1) {
            clear_input_buffer();
            printf("  [ERR] 请输入有效数字！\n");
            continue;
        }
        clear_input_buffer();

        switch (choice) {
        case 1:  func_add_journal(ctx);     break;
        case 2:  func_add_reader(ctx);      break;
        case 3:  func_query_journal(ctx);   break;
        case 4:  func_query_reader(ctx);    break;
        case 5:  func_borrow_journal(ctx);  break;
        case 6:  func_return_journal(ctx);  break;
        case 7:  func_reserve_journal(ctx); break;
        case 8:  func_statistics(ctx);      break;
        case 9:  func_check_overdue(ctx);   break;
        case 0:
            save_data(ctx);
            printf("\n  [BYE] 感谢使用期刊管理系统，再见！\n\n");
            running = 0;
            break;
        default:
            printf("  [ERR] 无效选择，请输入 0-9。\n");
            break;
        }
    }
}

/* ======================== 程序入口 ======================== */
/*
 * main 函数是程序的起点，负责：
 * 1. 初始化系统上下文
 * 2. 显示欢迎信息
 * 3. 让用户选择启动模式（测试/正常）
 * 4. 进入主菜单循环
 * 5. 退出前释放所有动态内存
 *
 * 【启动模式设计】
 * - 测试模式：加载预置数据，适合首次体验或演示
 * - 正常模式：从文件加载历史数据，适合日常使用
 *
 * 选择测试模式会自动保存数据到文件，之后可以切换到正常模式继续操作。
 */

/**
 * main - 程序入口函数
 *
 * 【程序生命周期】
 *   初始化上下文 → 欢迎界面 → 选择启动模式 → 加载数据
 *       → 进入菜单循环 → 退出时保存数据 → 释放内存 → 返回
 *
 * 返回: 0 表示正常退出
 */
int main(void)
{
    /*--- 初始化系统上下文 ---*/
    /* 使用显式赋值而非 memset，意图更明确 */
    SystemContext ctx;
    ctx.journal_list  = NULL;
    ctx.reader_list   = NULL;
    ctx.journal_count = 0;
    ctx.reader_count  = 0;

    /*--- 显示欢迎信息 ---*/
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════╗\n");
    printf("║            欢迎使用 期刊管理系统 v1.0                    ║\n");
    printf("║  作者：惠俊卓║\n");
    printf("╚══════════════════════════════════════════════════════════╝\n");
    printf("\n");

    /*--- 选择启动模式 ---*/
    printf("  请选择启动模式:\n");
    printf("  1. 测试模式（加载预置测试数据）\n");
    printf("  2. 正常模式（从文件加载数据）\n");
    printf("  请选择 [1/2]: ");

    int mode;
    if (scanf("%d", &mode) != 1) {
        mode = 2;   /* 输入无效时默认正常模式，保证系统可正常启动 */
    }
    clear_input_buffer();

    if (mode == 1) {
        /*--- 测试模式：加载预置数据用于演示和验证 ---*/
        load_test_data(&ctx);
    } else {
        /*--- 正常模式：从持久化文件恢复历史数据 ---*/
        if (!load_data(&ctx)) {
            printf("  未找到数据文件，将以空数据启动。\n");
            printf("  请先录入期刊和读者信息。\n");
        }
    }

    printf("\n");

    /*--- 进入主菜单事件循环 ---*/
    main_menu(&ctx);

    /*--- 程序退出：释放所有动态分配的内存 ---*/
    /* 虽然操作系统会在进程退出时回收内存，但显式释放是良好的编程习惯，
     * 有助于检测内存泄漏（配合 Valgrind 等工具） */
    journal_destroy_all(&ctx);
    reader_destroy_all(&ctx);

    return 0;
}
