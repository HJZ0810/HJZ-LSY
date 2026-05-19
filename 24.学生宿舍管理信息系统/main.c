/*
 * ╔══════════════════════════════════════════════════════════════════════╗
 * ║                                                                      ║
 * ║              学 生 宿 舍 管 理 信 息 系 统                            ║
 * ║              Student Dormitory Management System                     ║
 * ║                                                                      ║
 * ╠══════════════════════════════════════════════════════════════════════╣
 * ║                                                                      ║
 * ║  【项目简介】                                                        ║
 * ║      本系统为高校学生宿舍日常管理提供信息化支持，涵盖宿舍信息、       ║
 * ║      学生入住、卫生检查、水电收费、设施报修、外来人员登记六大模块。   ║
 * ║                                                                      ║
 * ║  【数据结构】                                                        ║
 * ║      采用单链表（Singly Linked List）作为核心存储结构，              ║
 * ║      每种业务实体对应一条独立链表，通过全局头指针统一管理。           ║
 * ║      数据持久化采用文本文件（.dat），空格分隔，便于人眼检查。         ║
 * ║                                                                      ║
 * ║  【模块总览】                                                        ║
 * ║      ┌─────────────┬───────────────────────────────────┐             ║
 * ║      │  模块名称    │  功能概要                         │             ║
 * ║      ├─────────────┼───────────────────────────────────┤             ║
 * ║      │  宿舍管理    │  增删改查宿舍信息                 │             ║
 * ║      │  入住管理    │  入住登记、缴费、退房             │             ║
 * ║      │  卫生检查    │  检查录入、记录查看、评比统计     │             ║
 * ║      │  水电收费    │  费用录入、缴纳、记录查看         │             ║
 * ║      │  报修管理    │  报修提交、状态更新、记录查看     │             ║
 * ║      │  外来人员    │  来访登记、离开登记、记录查看     │             ║
 * ║      │  查询统计    │  系统总览、按宿舍综合查询         │             ║
 * ║      └─────────────┴───────────────────────────────────┘             ║
 * ║                                                                      ║
 * ║  【设计决策】                                                        ║
 * ║      1. 选择单链表而非数组：支持动态增删，无需预分配固定容量。       ║
 * ║         课程项目数据量小（百级），链表的遍历开销可忽略。             ║
 * ║      2. 文件格式选用文本而非二进制：便于调试和人工检查数据。         ║
 * ║      3. 采用"变更即保存"策略：每次增删改后立即写文件，               ║
 * ║         避免程序异常退出导致数据丢失，牺牲少量IO换取安全性。         ║
 * ║                                                                      ║
 * ║  【编译方法】                                                        ║
 * ║      gcc -std=c99 -Wall -Wextra -o dorm_mgmt main.c                 ║
 * ║                                                                      ║
 * ║  【运行环境】                                                        ║
 * ║      C99 标准，支持 Linux / macOS / Windows (MinGW)                  ║
 * ║                                                                      ║
 * ╚══════════════════════════════════════════════════════════════════════╝
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>


/* ======================================================================
 *  宏定义 —— 全局常量与文件路径
 *
 *  说明：
 *    - MAX_STR / MAX_DESC 统一管理缓冲区大小，避免"魔法数字"散布各处
 *    - FILE_* 宏集中定义数据文件路径，便于后续迁移到配置文件
 *    - DATA_DIR 用于 ensure_dir() 自动创建目录
 * ====================================================================== */

#define MAX_STR      64       /* 通用字段缓冲区（姓名、编号等短文本）        */
#define MAX_DESC     256      /* 描述性文本缓冲区（备注、问题描述等长文本）   */

#define DATA_DIR     "data/"                    /* 数据文件根目录             */
#define FILE_ROOM    "data/rooms.dat"           /* 宿舍信息持久化文件         */
#define FILE_STU     "data/students.dat"        /* 学生入住记录持久化文件     */
#define FILE_HYGIENE "data/hygiene.dat"         /* 卫生检查记录持久化文件     */
#define FILE_UTILITY "data/utility.dat"         /* 水电收费记录持久化文件     */
#define FILE_REPAIR  "data/repair.dat"          /* 报修记录持久化文件         */
#define FILE_VISITOR "data/visitor.dat"         /* 外来人员登记持久化文件     */


/* ======================================================================
 *  数据结构定义
 *
 *  设计说明：
 *    所有业务实体统一采用"单链表节点"模式：
 *      - 结构体末尾包含 `struct Xxx *next` 指针
 *      - 通过全局头指针 g_xxx 管理整条链表
 *      - 新节点统一使用"头插法"插入（O(1) 时间复杂度）
 *
 *    选择头插法的原因：
 *      1. 无需维护尾指针，代码更简洁
 *      2. 插入操作恒为 O(1)，不随链表长度增长
 *      3. 后加载的数据会排在前面（文件是追加写入的），
 *         但本系统查询场景为遍历全部，顺序无关紧要
 * ====================================================================== */


/* -------------------------------------------------------------------
 *  Room —— 宿舍信息节点
 *
 *  职责：记录每间宿舍的基本属性，是入住、卫生、水电等模块的关联锚点。
 *  唯一标识：id（宿舍编号，如 "A101"）
 *  业务约束：occupied <= capacity，删除宿舍前必须确保 occupied == 0
 * ------------------------------------------------------------------- */
typedef struct Room {
    char id[MAX_STR];          /* 宿舍编号，全局唯一，如 "A101"、"B201"      */
    char building[MAX_STR];    /* 所属楼栋名称，如 "北苑"、"南苑"            */
    int  floor;                /* 楼层号（正整数）                            */
    int  capacity;             /* 总床位数（四人间=4，六人间=6）              */
    int  occupied;             /* 当前已入住人数（入住+1，退房-1）            */
    char type[MAX_STR];        /* 房间类型描述，如 "四人间"、"六人间"         */
    struct Room *next;         /* 链表后继指针（尾节点指向 NULL）             */
} Room;


/* -------------------------------------------------------------------
 *  Student —— 学生入住记录节点
 *
 *  职责：记录学生与宿舍的绑定关系，以及缴费状态。
 *  唯一标识：stu_id（学号）
 *  生命周期：入住时创建 → 退房时设置 check_out 日期（逻辑删除）
 *  设计选择：退房不物理删除节点，而是标记日期，保留历史记录。
 * ------------------------------------------------------------------- */
typedef struct Student {
    char stu_id[MAX_STR];      /* 学号，全局唯一                              */
    char name[MAX_STR];        /* 学生姓名                                    */
    char room_id[MAX_STR];     /* 分配的宿舍编号（外键关联 Room.id）          */
    char phone[MAX_STR];       /* 联系电话                                    */
    char check_in[MAX_STR];    /* 入住日期，格式 "YYYY-MM-DD"                 */
    char check_out[MAX_STR];   /* 退房日期；空串 "" 表示当前在住              */
    double fee;                /* 应缴住宿费用（单位：元）                    */
    int  fee_paid;             /* 缴费状态：0=未缴纳，1=已缴纳                */
    struct Student *next;      /* 链表后继指针                                */
} Student;


/* -------------------------------------------------------------------
 *  Hygiene —— 卫生检查记录节点
 *
 *  职责：记录每次卫生检查的评分结果，支持按宿舍统计平均分。
 *  等级划分标准（由 get_hygiene_level() 自动判定）：
 *      优秀 >= 90  │  良好 >= 80  │  合格 >= 60  │  不合格 < 60
 * ------------------------------------------------------------------- */
typedef struct Hygiene {
    char room_id[MAX_STR];     /* 被检查的宿舍编号                            */
    char date[MAX_STR];        /* 检查日期，格式 "YYYY-MM-DD"                 */
    int  score;                /* 卫生评分（0-100 整数）                      */
    char level[MAX_STR];       /* 等级字符串：优秀/良好/合格/不合格           */
    char remark[MAX_DESC];     /* 检查备注（评语或整改要求）                  */
    struct Hygiene *next;      /* 链表后继指针                                */
} Hygiene;


/* -------------------------------------------------------------------
 *  Utility —— 水电收费记录节点
 *
 *  职责：记录每间宿舍每月的水电费用及缴费状态。
 *  复合唯一键：room_id + month（同一宿舍同月只有一条记录）
 * ------------------------------------------------------------------- */
typedef struct Utility {
    char room_id[MAX_STR];     /* 宿舍编号                                    */
    char month[MAX_STR];       /* 费用所属月份，格式 "YYYY-MM"                */
    double water;              /* 水费金额（单位：元）                        */
    double electric;           /* 电费金额（单位：元）                        */
    int  paid;                 /* 缴费状态：0=未缴纳，1=已缴纳                */
    struct Utility *next;      /* 链表后继指针                                */
} Utility;


/* -------------------------------------------------------------------
 *  Repair —— 报修记录节点
 *
 *  职责：记录宿舍设施报修的全流程（提交 → 处理中 → 已完成）。
 *  唯一标识：id（自增编号，起始值 1000）
 *  状态流转：待处理 → 处理中 → 已完成
 * ------------------------------------------------------------------- */
typedef struct Repair {
    int  id;                   /* 报修编号（自增，从 1000 起）                */
    char room_id[MAX_STR];     /* 报修宿舍编号                                */
    char date[MAX_STR];        /* 报修提交日期                                */
    char desc[MAX_DESC];       /* 问题详细描述                                */
    char status[MAX_STR];      /* 当前状态：待处理/处理中/已完成              */
    struct Repair *next;       /* 链表后继指针                                */
} Repair;


/* -------------------------------------------------------------------
 *  Visitor —— 外来人员登记节点
 *
 *  职责：记录外来人员进出宿舍区的登记信息，用于安全管理。
 *  唯一标识：id（自增编号，起始值 2000）
 *  leave_time 为 "未离开" 时表示该访客仍在楼内
 * ------------------------------------------------------------------- */
typedef struct Visitor {
    int  id;                   /* 登记编号（自增，从 2000 起）                */
    char name[MAX_STR];        /* 来访人姓名                                  */
    char id_card[MAX_STR];     /* 来访人身份证号                              */
    char visit_room[MAX_STR];  /* 访问的宿舍编号                              */
    char reason[MAX_DESC];     /* 来访事由                                    */
    char date[MAX_STR];        /* 来访日期时间，格式 "YYYY-MM-DD HH:MM"       */
    char leave_time[MAX_STR];  /* 离开时间；"未离开" 表示当前在访             */
    struct Visitor *next;      /* 链表后继指针                                */
} Visitor;


/* ======================================================================
 *  全局变量
 *
 *  说明：
 *    - g_rooms ~ g_visitors：六条链表的头指针，初始为 NULL（空链表）
 *    - g_repair_id / g_visitor_id：自增编号计数器
 *      程序启动时从文件加载数据后，会扫描已有最大编号并更新计数器，
 *      确保新分配的编号不会与历史数据冲突。
 *
 *  为什么用 static：
 *    限制全局变量的链接作用域为本翻译单元（单文件项目中等价于文件作用域），
 *    避免与其他潜在编译单元产生命名冲突——这是一个良好的工程习惯。
 * ====================================================================== */

/* --- 链表头指针 --- */
static Room    *g_rooms    = NULL;    /* 宿舍链表        */
static Student *g_students = NULL;    /* 学生链表        */
static Hygiene *g_hygiene  = NULL;    /* 卫生检查链表    */
static Utility *g_utility  = NULL;    /* 水电记录链表    */
static Repair  *g_repairs  = NULL;    /* 报修记录链表    */
static Visitor *g_visitors = NULL;    /* 访客记录链表    */

/* --- 自增编号计数器 --- */
static int g_repair_id  = 1000;       /* 报修编号起始值  */
static int g_visitor_id = 2000;       /* 访客编号起始值  */


/* ======================================================================
 *  工具函数（Utility Functions）
 *
 *  提供 UI 输出、用户输入、时间获取等通用能力，
 *  被各业务模块共享调用，避免重复代码。
 * ====================================================================== */


/**
 * print_line - 打印由重复字符组成的水平分隔线
 *
 * @ch:   用于填充的字符，如 '-'、'='、'*'
 * @len:  分隔线长度（字符个数）
 *
 * 用途：在表格前后、标题下方打印视觉分隔线，提升终端可读性。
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
 * @title: 标题文本字符串
 *
 * 输出效果示例：
 *   ==================================================
 *                    宿舍信息管理
 *   ==================================================
 *
 * 设计说明：固定宽度 50 字符居中对齐，视觉上整齐统一。
 */
static void print_title(const char *title)
{
    int len = 50;
    int tlen = (int)strlen(title);
    int pad = (len - tlen) / 2;

    print_line('=', len);
    for (int i = 0; i < pad; i++) {
        putchar(' ');
    }
    printf("%s\n", title);
    print_line('=', len);
}


/**
 * read_line - 安全读取一行用户输入
 *
 * @prompt: 提示文本（直接打印，不自动换行）
 * @buf:    目标缓冲区
 * @size:   缓冲区大小（含 '\0' 终止符）
 *
 * 处理逻辑：
 *   1. 打印提示文本
 *   2. 用 fgets() 读取一行（最多 size-1 个字符）
 *   3. 去除末尾的 '\n' 换行符
 *
 * 注意：若输入超过 size-1 字符，多余部分会残留在 stdin 缓冲区。
 *       本系统字段长度充足（64/256），正常使用不会触发此问题。
 */
static void read_line(const char *prompt, char *buf, int size)
{
    printf("%s", prompt);
    if (fgets(buf, size, stdin)) {
        int len = (int)strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';
        }
    }
}


/**
 * get_today - 获取当前日期的字符串表示
 *
 * @buf:  输出缓冲区
 * @size: 缓冲区大小
 *
 * 输出格式：YYYY-MM-DD（如 "2026-05-14"）
 * 用途：入住登记、退房登记、报修提交时自动填充日期。
 */
static void get_today(char *buf, int size)
{
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    strftime(buf, size, "%Y-%m-%d", tm);
}


/**
 * get_now - 获取当前日期时间的字符串表示
 *
 * @buf:  输出缓冲区
 * @size: 缓冲区大小
 *
 * 输出格式：YYYY-MM-DD HH:MM（如 "2026-05-14 18:30"）
 * 用途：外来人员登记时记录精确到分钟的来访/离开时间。
 */
static void get_now(char *buf, int size)
{
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    strftime(buf, size, "%Y-%m-%d %H:%M", tm);
}


/**
 * pause_screen - 暂停屏幕，等待用户按 Enter 键继续
 *
 * 用途：在每个操作完成后暂停，让用户查看结果后再返回菜单。
 *       避免信息一闪而过，提升交互体验。
 */
static void pause_screen(void)
{
    printf("\n按 Enter 键继续...");
    getchar();
}


/* ======================================================================
 *  文件操作模块（File I/O Module）
 *
 *  持久化策略：
 *    - 采用"变更即保存"模式：每次增删改操作后立即写文件
 *    - 文件格式为空格分隔的纯文本，方便人工检查和调试
 *    - 程序启动时批量加载所有文件到内存链表
 *
 *  文件与实体的对应关系：
 *    rooms.dat    → Room 链表      students.dat → Student 链表
 *    hygiene.dat  → Hygiene 链表   utility.dat  → Utility 链表
 *    repair.dat   → Repair 链表    visitor.dat  → Visitor 链表
 *
 *  设计权衡：
 *    "变更即保存" vs "退出时统一保存"
 *    选择前者是因为：课程项目中学生可能直接关闭终端窗口，
 *    前者能最大程度防止数据丢失。代价是频繁的文件IO，
 *    但在数据量为百级时完全可接受。
 * ====================================================================== */


/**
 * ensure_dir - 确保数据目录存在
 *
 * 在程序启动时由 load_all() 调用，通过 shell 命令创建 data/ 目录。
 * 使用 "mkdir -p" 保证目录已存在时不会报错。
 */
static void ensure_dir(void)
{
    system("mkdir -p data");
}


/* ======================== 宿舍数据读写 ======================== */

/**
 * save_rooms - 将宿舍链表数据持久化到文件
 *
 * 文件格式（每行一条记录，空格分隔）：
 *   编号 楼栋 楼层 床位数 已住人数 类型
 *
 * 示例：
 *   A101 北苑 1 4 3 四人间
 */
static void save_rooms(void)
{
    FILE *fp = fopen(FILE_ROOM, "w");
    if (!fp) return;

    for (Room *p = g_rooms; p; p = p->next) {
        fprintf(fp, "%s %s %d %d %d %s\n",
                p->id, p->building, p->floor,
                p->capacity, p->occupied, p->type);
    }
    fclose(fp);
}


/**
 * load_rooms - 从文件加载宿舍数据到内存链表
 *
 * 加载策略：头插法——文件最后一行会成为链表的第一个节点。
 * 这不会影响业务逻辑，因为查询场景都是遍历全部记录。
 */
static void load_rooms(void)
{
    FILE *fp = fopen(FILE_ROOM, "r");
    if (!fp) return;

    Room tmp;
    while (fscanf(fp, "%s %s %d %d %d %s",
                  tmp.id, tmp.building, &tmp.floor,
                  &tmp.capacity, &tmp.occupied, tmp.type) == 6) {
        Room *n = (Room *)calloc(1, sizeof(Room));
        if (!n) break;
        *n = tmp;
        n->next = g_rooms;
        g_rooms = n;
    }
    fclose(fp);
}


/* ======================== 学生数据读写 ======================== */

/**
 * load_students - 从文件加载学生数据到内存链表
 *
 * 特殊处理：
 *   退房日期字段在文件中用 "-" 占位表示"空值"（即在住状态）。
 *   加载时将 "-" 转换为空串 ""，保持内存中的数据语义一致。
 *
 * 设计原因：
 *   fscanf 的 %s 遇到空格停止，无法直接读取空字段，
 *   因此用 "-" 作为哨兵值（sentinel）来表示空。
 */
static void load_students(void)
{
    FILE *fp = fopen(FILE_STU, "r");
    if (!fp) return;

    Student tmp;
    char checkout_buf[MAX_STR];

    while (fscanf(fp, "%s %s %s %s %s %s %lf %d",
                  tmp.stu_id, tmp.name, tmp.room_id, tmp.phone,
                  tmp.check_in, checkout_buf, &tmp.fee, &tmp.fee_paid) == 8) {
        /* 将占位符 "-" 转换为空串，表示该学生当前在住 */
        if (strcmp(checkout_buf, "-") == 0) {
            tmp.check_out[0] = '\0';
        } else {
            strncpy(tmp.check_out, checkout_buf, MAX_STR - 1);
            tmp.check_out[MAX_STR - 1] = '\0';
        }

        Student *n = (Student *)calloc(1, sizeof(Student));
        if (!n) break;
        *n = tmp;
        n->next = g_students;
        g_students = n;
    }
    fclose(fp);
}


/**
 * save_students_with_placeholder - 保存学生数据（带退房日期占位符）
 *
 * 保存规则：
 *   - 退房日期为空串 → 写入 "-"
 *   - 退房日期非空   → 写入实际日期
 *
 * 函数命名加 "_with_placeholder" 后缀，是为了与纯逻辑保存区分开，
 * 提醒调用者此函数会做占位符转换。
 */
static void save_students_with_placeholder(void)
{
    FILE *fp = fopen(FILE_STU, "w");
    if (!fp) return;

    for (Student *p = g_students; p; p = p->next) {
        const char *co = (p->check_out[0] != '\0') ? p->check_out : "-";
        fprintf(fp, "%s %s %s %s %s %s %.2f %d\n",
                p->stu_id, p->name, p->room_id, p->phone,
                p->check_in, co, p->fee, p->fee_paid);
    }
    fclose(fp);
}


/* ======================== 卫生检查数据读写 ======================== */

/**
 * save_hygiene - 将卫生检查链表数据写入文件
 *
 * 文件格式：宿舍编号 日期 分数 等级 备注
 * 示例：A101 2026-05-01 92 优秀 整洁
 */
static void save_hygiene(void)
{
    FILE *fp = fopen(FILE_HYGIENE, "w");
    if (!fp) return;

    for (Hygiene *p = g_hygiene; p; p = p->next) {
        fprintf(fp, "%s %s %d %s %s\n",
                p->room_id, p->date, p->score, p->level, p->remark);
    }
    fclose(fp);
}


/**
 * load_hygiene - 从文件加载卫生检查数据
 */
static void load_hygiene(void)
{
    FILE *fp = fopen(FILE_HYGIENE, "r");
    if (!fp) return;

    Hygiene tmp;
    while (fscanf(fp, "%s %s %d %s %s",
                  tmp.room_id, tmp.date, &tmp.score,
                  tmp.level, tmp.remark) == 5) {
        Hygiene *n = (Hygiene *)calloc(1, sizeof(Hygiene));
        if (!n) break;
        *n = tmp;
        n->next = g_hygiene;
        g_hygiene = n;
    }
    fclose(fp);
}


/* ======================== 水电数据读写 ======================== */

/**
 * save_utility - 将水电链表数据写入文件
 *
 * 文件格式：宿舍编号 月份 水费 电费 缴费状态
 * 示例：A101 2026-04 25.50 68.00 1
 */
static void save_utility(void)
{
    FILE *fp = fopen(FILE_UTILITY, "w");
    if (!fp) return;

    for (Utility *p = g_utility; p; p = p->next) {
        fprintf(fp, "%s %s %.2f %.2f %d\n",
                p->room_id, p->month, p->water, p->electric, p->paid);
    }
    fclose(fp);
}


/**
 * load_utility - 从文件加载水电数据
 */
static void load_utility(void)
{
    FILE *fp = fopen(FILE_UTILITY, "r");
    if (!fp) return;

    Utility tmp;
    while (fscanf(fp, "%s %s %lf %lf %d",
                  tmp.room_id, tmp.month, &tmp.water,
                  &tmp.electric, &tmp.paid) == 5) {
        Utility *n = (Utility *)calloc(1, sizeof(Utility));
        if (!n) break;
        *n = tmp;
        n->next = g_utility;
        g_utility = n;
    }
    fclose(fp);
}


/* ======================== 报修数据读写 ======================== */

/**
 * save_repairs - 将报修链表数据写入文件
 *
 * 文件格式：编号 宿舍 日期 状态 描述
 * 注意：描述字段可能含空格，使用 %[^\n] 读取整行
 */
static void save_repairs(void)
{
    FILE *fp = fopen(FILE_REPAIR, "w");
    if (!fp) return;

    for (Repair *p = g_repairs; p; p = p->next) {
        fprintf(fp, "%d %s %s %s %s\n",
                p->id, p->room_id, p->date, p->status, p->desc);
    }
    fclose(fp);
}


/**
 * load_repairs - 从文件加载报修数据
 *
 * 额外逻辑：扫描已加载记录的最大编号，更新 g_repair_id 计数器，
 * 确保程序运行期间新分配的编号不会与历史数据冲突。
 *
 * 编号维护算法：
 *   遍历每条记录，若其 id >= 当前 g_repair_id，则将计数器更新为 id + 1。
 *   遍历完成后，g_repair_id 即为下一个可用编号。
 */
static void load_repairs(void)
{
    FILE *fp = fopen(FILE_REPAIR, "r");
    if (!fp) return;

    Repair tmp;
    while (fscanf(fp, "%d %s %s %s %[^\n]",
                  &tmp.id, tmp.room_id, tmp.date,
                  tmp.status, tmp.desc) == 5) {
        Repair *n = (Repair *)calloc(1, sizeof(Repair));
        if (!n) break;
        *n = tmp;
        n->next = g_repairs;
        g_repairs = n;
        /* 维护自增编号：确保计数器始终大于已存在的最大编号 */
        if (tmp.id >= g_repair_id) {
            g_repair_id = tmp.id + 1;
        }
    }
    fclose(fp);
}


/* ======================== 访客数据读写 ======================== */

/**
 * save_visitors - 将访客链表数据写入文件
 *
 * 文件格式：编号 姓名 身份证 宿舍 来访时间 离开时间 原因
 */
static void save_visitors(void)
{
    FILE *fp = fopen(FILE_VISITOR, "w");
    if (!fp) return;

    for (Visitor *p = g_visitors; p; p = p->next) {
        fprintf(fp, "%d %s %s %s %s %s %s\n",
                p->id, p->name, p->id_card, p->visit_room,
                p->date, p->leave_time, p->reason);
    }
    fclose(fp);
}


/**
 * load_visitors - 从文件加载访客数据
 *
 * 同 load_repairs()，加载时同步维护 g_visitor_id 计数器。
 */
static void load_visitors(void)
{
    FILE *fp = fopen(FILE_VISITOR, "r");
    if (!fp) return;

    Visitor tmp;
    while (fscanf(fp, "%d %s %s %s %s %s %[^\n]",
                  &tmp.id, tmp.name, tmp.id_card, tmp.visit_room,
                  tmp.date, tmp.leave_time, tmp.reason) == 7) {
        Visitor *n = (Visitor *)calloc(1, sizeof(Visitor));
        if (!n) break;
        *n = tmp;
        n->next = g_visitors;
        g_visitors = n;
        if (tmp.id >= g_visitor_id) {
            g_visitor_id = tmp.id + 1;
        }
    }
    fclose(fp);
}


/* ======================== 批量加载与保存 ======================== */

/**
 * load_all - 程序启动时批量加载所有数据文件
 *
 * 调用顺序：
 *   1. ensure_dir()    —— 确保 data/ 目录存在
 *   2. load_rooms()    —— 加载宿舍（其他模块依赖宿舍数据做校验）
 *   3. load_students() —— 加载学生
 *   4. load_hygiene()  —— 加载卫生检查
 *   5. load_utility()  —— 加载水电
 *   6. load_repairs()  —— 加载报修（含编号计数器维护）
 *   7. load_visitors() —— 加载访客（含编号计数器维护）
 *
 * 注意：宿舍必须先加载，因为其他模块的输入校验会调用 find_room()。
 */
static void load_all(void)
{
    ensure_dir();
    load_rooms();
    load_students();
    load_hygiene();
    load_utility();
    load_repairs();
    load_visitors();
}


/**
 * save_all - 程序退出前保存所有数据到文件
 *
 * 说明：学生数据使用带占位符的保存函数，
 *       处理退房日期为空时写入 "-" 的特殊需求。
 */
static void save_all(void)
{
    save_rooms();
    save_students_with_placeholder();
    save_hygiene();
    save_utility();
    save_repairs();
    save_visitors();
}


/* ======================================================================
 *  登录模块（Login Module）
 *
 *  功能：简单的用户名/密码认证，防止未授权访问。
 *
 *  安全说明：
 *    本系统为课程设计项目，采用硬编码凭据（admin/admin），
 *    最多重试 3 次。生产环境应改为加密存储 + 数据库校验。
 * ====================================================================== */


/**
 * login - 用户登录验证
 *
 * 认证逻辑：
 *   1. 显示系统标题和默认凭据提示
 *   2. 循环最多 3 次读取用户名和密码
 *   3. 与硬编码凭据 "admin" / "admin" 比对
 *   4. 成功返回 1，3 次失败返回 0
 *
 * 返回值：1=登录成功，0=登录失败（主函数会据此退出程序）
 */
static int login(void)
{
    char user[MAX_STR], pass[MAX_STR];

    print_title("学生宿舍管理信息系统");
    printf("  用户名: admin  密码: admin\n");
    print_line('-', 50);

    for (int i = 0; i < 3; i++) {
        read_line("  用户名: ", user, MAX_STR);
        read_line("  密  码: ", pass, MAX_STR);

        if (strcmp(user, "admin") == 0 && strcmp(pass, "admin") == 0) {
            printf("\n  ? 登录成功！欢迎使用宿舍管理系统\n");
            return 1;
        }
        printf("  ? 用户名或密码错误，还剩 %d 次机会\n", 2 - i);
    }

    printf("  ? 登录失败，程序退出\n");
    return 0;
}


/* ======================================================================
 *  宿舍管理模块（Room Management Module）
 *
 *  功能：宿舍信息的完整 CRUD（增删改查）
 *  数据结构：Room 单链表，以 id（宿舍编号）为唯一标识
 *
 *  操作清单：
 *    - view_rooms()    查看所有宿舍
 *    - add_room()      添加新宿舍（编号查重 + 头插法）
 *    - modify_room()   修改宿舍信息（支持跳过不想改的字段）
 *    - delete_room()   删除宿舍（二级指针法，有入住则禁止删除）
 *    - search_room()   按编号精确查询
 * ====================================================================== */


/**
 * find_room - 按宿舍编号查找节点
 *
 * @id: 宿舍编号字符串（如 "A101"）
 *
 * 返回值：找到则返回节点指针，未找到返回 NULL
 * 时间复杂度：O(n)，n 为链表长度
 */
static Room *find_room(const char *id)
{
    for (Room *p = g_rooms; p; p = p->next) {
        if (strcmp(p->id, id) == 0) return p;
    }
    return NULL;
}


/**
 * print_room_header - 打印宿舍信息表格的表头
 */
static void print_room_header(void)
{
    printf("  %-8s %-8s %-6s %-6s %-6s %-10s\n",
           "编号", "楼栋", "楼层", "床位", "已住", "类型");
    print_line('-', 50);
}


/**
 * print_room - 打印单条宿舍信息（格式化对齐输出）
 *
 * @r: 宿舍节点指针
 */
static void print_room(const Room *r)
{
    printf("  %-8s %-8s %-6d %-6d %-6d %-10s\n",
           r->id, r->building, r->floor,
           r->capacity, r->occupied, r->type);
}


/**
 * view_rooms - 遍历并显示所有宿舍信息
 *
 * 输出：表头 + 全部记录 + 统计总数
 */
static void view_rooms(void)
{
    print_title("宿舍信息列表");

    if (!g_rooms) {
        printf("  暂无宿舍数据\n");
        return;
    }

    print_room_header();
    int count = 0;
    for (Room *p = g_rooms; p; p = p->next) {
        print_room(p);
        count++;
    }
    print_line('-', 50);
    printf("  共 %d 条记录\n", count);
}


/**
 * add_room - 添加新宿舍
 *
 * 操作流程：
 *   1. 输入宿舍编号 → 查重（find_room）
 *   2. 输入楼栋、楼层、床位数、类型
 *   3. 初始化 occupied = 0（新宿舍无人入住）
 *   4. 头插法加入 g_rooms 链表
 *   5. 立即保存到文件
 *
 * 边界处理：
 *   - 编号已存在 → 拒绝并释放内存
 *   - 内存分配失败 → 提示错误并返回
 */
static void add_room(void)
{
    print_title("添加宿舍");

    Room *r = (Room *)calloc(1, sizeof(Room));
    if (!r) { printf("  ? 内存分配失败\n"); return; }

    read_line("  宿舍编号: ", r->id, MAX_STR);

    if (find_room(r->id)) {
        printf("  ? 编号已存在！\n");
        free(r);
        return;
    }

    read_line("  楼栋: ", r->building, MAX_STR);

    printf("  楼层: ");
    scanf("%d", &r->floor);
    printf("  床位数: ");
    scanf("%d", &r->capacity);
    getchar();  /* 消耗 scanf 留下的换行符，防止影响后续 fgets */

    read_line("  类型(四人间/六人间): ", r->type, MAX_STR);

    r->occupied = 0;

    /* 头插法：新节点指向当前头节点，然后头指针指向新节点 */
    r->next = g_rooms;
    g_rooms = r;

    save_rooms();
    printf("  ? 添加成功！\n");
}


/**
 * modify_room - 修改宿舍信息
 *
 * 修改策略：选择性更新——输入新值则更新，输入 0 或直接回车则跳过。
 * 这种设计避免了"改一个字段要重新输入所有字段"的繁琐体验。
 *
 * 可修改字段：楼栋、楼层、床位数
 * 不可修改字段：编号（主键）、已住人数（由入住/退房操作自动维护）
 */
static void modify_room(void)
{
    print_title("修改宿舍");

    char id[MAX_STR];
    read_line("  输入要修改的宿舍编号: ", id, MAX_STR);

    Room *r = find_room(id);
    if (!r) {
        printf("  ? 未找到该宿舍\n");
        return;
    }

    /* 先展示当前信息，方便用户决定改什么 */
    print_room_header();
    print_room(r);

    read_line("  新楼栋(回车跳过): ", r->building, MAX_STR);

    printf("  新楼层(0跳过): ");
    int f;
    scanf("%d", &f);
    getchar();
    if (f > 0) r->floor = f;

    printf("  新床位数(0跳过): ");
    int c;
    scanf("%d", &c);
    getchar();
    if (c > 0) r->capacity = c;

    save_rooms();
    printf("  ? 修改成功！\n");
}


/**
 * delete_room - 删除宿舍
 *
 * 算法：二级指针法（pointer-to-pointer）遍历链表
 *
 * 二级指针法说明：
 *   传统链表删除需要区分"头节点"和"中间节点"两种情况，
 *   二级指针法通过让 pp 指向"指向当前节点的那个指针"，
 *   统一了两种情况，代码更简洁优雅。
 *
 *   伪代码：
 *     Room **pp = &g_rooms;       // pp 指向头指针
 *     while (*pp 且 *pp 不是目标) {
 *         pp = &((*pp)->next);    // pp 移到下一个节点的 next 字段
 *     }
 *     // 此时 *pp 就是指向目标节点的指针
 *     tmp = *pp;                  // 保存目标节点
 *     *pp = tmp->next;            // 从链表中摘除
 *     free(tmp);                  // 释放内存
 *
 * 业务约束：有学生入住的宿舍（occupied > 0）不可删除。
 */
static void delete_room(void)
{
    print_title("删除宿舍");

    char id[MAX_STR];
    read_line("  输入要删除的宿舍编号: ", id, MAX_STR);

    /* 二级指针法：pp 始终指向"指向当前节点的指针" */
    Room **pp = &g_rooms;
    while (*pp && strcmp((*pp)->id, id) != 0) {
        pp = &(*pp)->next;
    }

    if (!*pp) {
        printf("  ? 未找到该宿舍\n");
        return;
    }

    if ((*pp)->occupied > 0) {
        printf("  ? 该宿舍有学生入住，不能删除\n");
        return;
    }

    /* 摘除节点并释放内存 */
    Room *tmp = *pp;
    *pp = tmp->next;
    free(tmp);

    save_rooms();
    printf("  ? 删除成功！\n");
}


/**
 * search_room - 按编号精确查询宿舍
 */
static void search_room(void)
{
    print_title("查询宿舍");

    char id[MAX_STR];
    read_line("  输入宿舍编号: ", id, MAX_STR);

    Room *r = find_room(id);
    if (!r) {
        printf("  ? 未找到该宿舍\n");
        return;
    }

    print_room_header();
    print_room(r);
}


/**
 * room_menu - 宿舍管理子菜单循环
 *
 * 菜单循环模式（贯穿所有模块）：
 *   do {
 *       显示菜单 → 读取选择 → switch 分发 → 暂停
 *   } while (选择 != 0);
 *
 * 这是经典的 C 语言终端菜单模式，简单直接。
 */
static void room_menu(void)
{
    int ch;
    do {
        print_title("宿舍信息管理");
        printf("  1. 查看所有宿舍\n");
        printf("  2. 添加宿舍\n");
        printf("  3. 修改宿舍\n");
        printf("  4. 删除宿舍\n");
        printf("  5. 查询宿舍\n");
        printf("  0. 返回主菜单\n");
        print_line('-', 50);
        printf("  请选择: ");
        scanf("%d", &ch);
        getchar();

        switch (ch) {
            case 1: view_rooms();   break;
            case 2: add_room();     break;
            case 3: modify_room();  break;
            case 4: delete_room();  break;
            case 5: search_room();  break;
            case 0: break;
            default: printf("  ? 无效选择\n");
        }

        if (ch != 0) pause_screen();
    } while (ch != 0);
}


/* ======================================================================
 *  学生入住管理模块（Student Check-in Module）
 *
 *  功能：入住登记、缴费管理、退房处理
 *
 *  核心业务规则：
 *    - 入住时：宿舍 occupied + 1
 *    - 退房时：宿舍 occupied - 1
 *    - 退房采用"逻辑删除"：设置 check_out 日期而非删除节点
 *    - 缴费状态独立管理，不影响入住/退房流程
 * ====================================================================== */


/**
 * find_student - 按学号查找学生节点
 *
 * @id: 学号字符串
 * 返回值：找到返回节点指针，未找到返回 NULL
 */
static Student *find_student(const char *id)
{
    for (Student *p = g_students; p; p = p->next) {
        if (strcmp(p->stu_id, id) == 0) return p;
    }
    return NULL;
}


/**
 * print_stu_header - 打印学生信息表格表头
 */
static void print_stu_header(void)
{
    printf("  %-10s %-8s %-8s %-12s %-12s %-8s %-6s\n",
           "学号", "姓名", "宿舍", "入住日期", "退房日期", "费用", "缴费");
    print_line('-', 72);
}


/**
 * print_student - 打印单条学生信息
 *
 * @s: 学生节点指针
 *
 * 特殊显示逻辑：
 *   - 退房日期为空串时显示"在住"
 *   - 缴费状态显示"已缴"/"未缴"
 */
static void print_student(const Student *s)
{
    printf("  %-10s %-8s %-8s %-12s %-12s %-8.0f %-6s\n",
           s->stu_id, s->name, s->room_id,
           s->check_in,
           s->check_out[0] ? s->check_out : "在住",
           s->fee,
           s->fee_paid ? "已缴" : "未缴");
}


/**
 * student_checkin - 学生入住登记
 *
 * 完整流程：
 *   1. 输入宿舍编号 → 验证宿舍存在且有空位
 *   2. 输入学生信息（学号查重、姓名、电话）
 *   3. 自动设置入住日期为当天
 *   4. 输入应缴费用
 *   5. 头插法加入链表
 *   6. 宿舍 occupied + 1
 *   7. 保存宿舍和学生两个文件
 *
 * 数据一致性：
 *   入住操作同时修改了 Room 和 Student 两条链表，
 *   必须在同一次操作中保存两个文件，避免部分更新。
 */
static void student_checkin(void)
{
    print_title("学生入住登记");

    char rid[MAX_STR];
    read_line("  宿舍编号: ", rid, MAX_STR);

    Room *r = find_room(rid);
    if (!r) {
        printf("  ? 宿舍不存在\n");
        return;
    }
    if (r->occupied >= r->capacity) {
        printf("  ? 该宿舍已满（%d/%d）\n", r->occupied, r->capacity);
        return;
    }

    Student *s = (Student *)calloc(1, sizeof(Student));
    if (!s) { printf("  ? 内存分配失败\n"); return; }

    read_line("  学号: ", s->stu_id, MAX_STR);

    if (find_student(s->stu_id)) {
        printf("  ? 学号已存在\n");
        free(s);
        return;
    }

    read_line("  姓名: ", s->name, MAX_STR);
    read_line("  电话: ", s->phone, MAX_STR);

    strncpy(s->room_id, rid, MAX_STR - 1);
    s->room_id[MAX_STR - 1] = '\0';

    get_today(s->check_in, MAX_STR);
    s->check_out[0] = '\0';  /* 空串表示在住 */

    printf("  应缴费用: ");
    scanf("%lf", &s->fee);
    getchar();

    s->fee_paid = 0;  /* 默认未缴费 */

    s->next = g_students;
    g_students = s;

    r->occupied++;

    /* 同时保存两个文件，确保数据一致性 */
    save_rooms();
    save_students_with_placeholder();
    printf("  ? 入住登记成功！\n");
}


/**
 * student_pay - 学生缴费
 *
 * 流程：查找学生 → 显示信息 → 确认缴费 → 更新状态
 */
static void student_pay(void)
{
    print_title("学生缴费");

    char id[MAX_STR];
    read_line("  输入学号: ", id, MAX_STR);

    Student *s = find_student(id);
    if (!s) {
        printf("  ? 未找到该学生\n");
        return;
    }

    print_stu_header();
    print_student(s);

    if (s->fee_paid) {
        printf("  ? 该学生已缴费\n");
        return;
    }

    printf("  确认缴费 %.2f 元？(1确认): ", s->fee);
    int ok;
    scanf("%d", &ok);
    getchar();

    if (ok == 1) {
        s->fee_paid = 1;
        save_students_with_placeholder();
        printf("  ? 缴费成功！\n");
    }
}


/**
 * student_checkout - 学生退房
 *
 * 流程：
 *   1. 按学号查找学生
 *   2. 检查是否已退房（check_out 非空）
 *   3. 设置退房日期为当天
 *   4. 对应宿舍 occupied - 1
 *   5. 保存宿舍和学生文件
 *
 * 设计说明：退房不删除学生节点，保留历史记录供查询统计。
 */
static void student_checkout(void)
{
    print_title("学生退房");

    char id[MAX_STR];
    read_line("  输入学号: ", id, MAX_STR);

    Student *s = find_student(id);
    if (!s) {
        printf("  ? 未找到该学生\n");
        return;
    }

    if (s->check_out[0]) {
        printf("  ? 该学生已退房\n");
        return;
    }

    get_today(s->check_out, MAX_STR);

    Room *r = find_room(s->room_id);
    if (r && r->occupied > 0) {
        r->occupied--;
    }

    save_rooms();
    save_students_with_placeholder();
    printf("  ? 退房成功！\n");
}


/**
 * view_students - 查看所有学生入住信息
 */
static void view_students(void)
{
    print_title("学生入住信息");

    if (!g_students) {
        printf("  暂无数据\n");
        return;
    }

    print_stu_header();
    int count = 0;
    for (Student *p = g_students; p; p = p->next) {
        print_student(p);
        count++;
    }
    print_line('-', 72);
    printf("  共 %d 条记录\n", count);
}


/**
 * student_menu - 学生入住管理子菜单循环
 */
static void student_menu(void)
{
    int ch;
    do {
        print_title("学生入住管理");
        printf("  1. 查看所有学生\n");
        printf("  2. 学生入住登记\n");
        printf("  3. 学生缴费\n");
        printf("  4. 学生退房\n");
        printf("  0. 返回主菜单\n");
        print_line('-', 50);
        printf("  请选择: ");
        scanf("%d", &ch);
        getchar();

        switch (ch) {
            case 1: view_students();      break;
            case 2: student_checkin();    break;
            case 3: student_pay();        break;
            case 4: student_checkout();   break;
            case 0: break;
            default: printf("  ? 无效选择\n");
        }

        if (ch != 0) pause_screen();
    } while (ch != 0);
}


/* ======================================================================
 *  卫生检查管理模块（Hygiene Inspection Module）
 *
 *  功能：卫生检查录入、记录查看、评比统计
 *
 *  等级划分标准：
 *      ┌────────────┬──────────┐
 *      │  等级名称   │  分数区间 │
 *      ├────────────┼──────────┤
 *      │  优秀      │  90-100  │
 *      │  良好      │  80-89   │
 *      │  合格      │  60-79   │
 *      │  不合格    │  0-59    │
 *      └────────────┴──────────┘
 * ====================================================================== */


/**
 * get_hygiene_level - 根据分数自动确定卫生等级
 *
 * @score: 卫生评分（0-100）
 * @level: 输出缓冲区，写入等级字符串
 */
static void get_hygiene_level(int score, char *level)
{
    if (score >= 90)      strcpy(level, "优秀");
    else if (score >= 80) strcpy(level, "良好");
    else if (score >= 60) strcpy(level, "合格");
    else                  strcpy(level, "不合格");
}


/**
 * print_hyg_header - 打印卫生检查表格表头
 */
static void print_hyg_header(void)
{
    printf("  %-8s %-12s %-6s %-10s %-20s\n",
           "宿舍", "日期", "分数", "等级", "备注");
    print_line('-', 60);
}


/**
 * do_hygiene_check - 录入卫生检查记录
 *
 * 流程：
 *   1. 输入宿舍编号 → 验证宿舍存在
 *   2. 输入检查日期和分数（0-100 校验）
 *   3. 根据分数自动计算等级
 *   4. 输入备注（可为空，默认填"无"）
 *   5. 头插法加入链表 → 保存
 */
static void do_hygiene_check(void)
{
    print_title("卫生检查录入");

    Hygiene *h = (Hygiene *)calloc(1, sizeof(Hygiene));
    if (!h) { printf("  ? 内存分配失败\n"); return; }

    read_line("  宿舍编号: ", h->room_id, MAX_STR);

    if (!find_room(h->room_id)) {
        printf("  ? 宿舍不存在\n");
        free(h);
        return;
    }

    read_line("  检查日期(如 2026-05-14): ", h->date, MAX_STR);

    printf("  分数(0-100): ");
    scanf("%d", &h->score);
    getchar();

    if (h->score < 0 || h->score > 100) {
        printf("  ? 分数无效，应在 0-100 之间\n");
        free(h);
        return;
    }

    /* 自动根据分数判定等级，无需手动输入 */
    get_hygiene_level(h->score, h->level);

    read_line("  备注(可为空): ", h->remark, MAX_DESC);
    if (h->remark[0] == '\0') {
        strcpy(h->remark, "无");
    }

    h->next = g_hygiene;
    g_hygiene = h;

    save_hygiene();
    printf("  ? 检查记录已录入！等级: %s\n", h->level);
}


/**
 * view_hygiene - 查看所有卫生检查记录
 */
static void view_hygiene(void)
{
    print_title("卫生检查记录");

    if (!g_hygiene) {
        printf("  暂无数据\n");
        return;
    }

    print_hyg_header();
    int count = 0;
    for (Hygiene *p = g_hygiene; p; p = p->next) {
        printf("  %-8s %-12s %-6d %-10s %-20s\n",
               p->room_id, p->date, p->score, p->level, p->remark);
        count++;
    }
    print_line('-', 60);
    printf("  共 %d 条记录\n", count);
}


/**
 * hygiene_ranking - 卫生评比统计（按宿舍分组求平均分）
 *
 * 算法思路：
 *   1. 使用临时数组 Avg[] 作为"分组聚合器"
 *   2. 遍历卫生检查链表，对每条记录：
 *      - 在 Avg[] 中查找该宿舍编号
 *      - 找到则累加分数和计数
 *      - 未找到则新增一个分组条目
 *   3. 遍历 Avg[]，计算每组的平均分和等级
 *
 * 时间复杂度：O(n × m)
 *   n = 卫生检查记录总数
 *   m = 不同宿舍数量（受 Avg[200] 上限约束）
 *
 * 空间复杂度：O(m)，m <= 200
 *
 * 设计权衡：
 *   课程项目规模（百级记录）下，简单的线性查找足够高效。
 *   生产环境可改用哈希表将复杂度降至 O(n)。
 */
static void hygiene_ranking(void)
{
    print_title("卫生评比统计");

    if (!g_hygiene) {
        printf("  暂无数据\n");
        return;
    }

    /* 临时分组结构：记录每个宿舍的分数总和与检查次数 */
    typedef struct {
        char id[MAX_STR];  /* 宿舍编号         */
        int  total;        /* 分数累加总和     */
        int  cnt;          /* 检查记录次数     */
    } Avg;

    Avg avg[200];  /* 最多支持 200 个不同宿舍的分组统计 */
    int n = 0;     /* 当前已记录的不同宿舍数量           */

    /* 第一遍遍历：按宿舍编号分组累加 */
    for (Hygiene *p = g_hygiene; p; p = p->next) {
        int found = 0;
        for (int i = 0; i < n; i++) {
            if (strcmp(avg[i].id, p->room_id) == 0) {
                avg[i].total += p->score;
                avg[i].cnt++;
                found = 1;
                break;
            }
        }
        if (!found && n < 200) {
            strncpy(avg[n].id, p->room_id, MAX_STR - 1);
            avg[n].id[MAX_STR - 1] = '\0';
            avg[n].total = p->score;
            avg[n].cnt = 1;
            n++;
        }
    }

    /* 输出统计结果 */
    printf("  %-8s %-8s %-8s %-10s\n", "宿舍", "检查次数", "平均分", "等级");
    print_line('-', 40);

    for (int i = 0; i < n; i++) {
        int avg_score = avg[i].total / avg[i].cnt;
        char lv[MAX_STR];
        get_hygiene_level(avg_score, lv);
        printf("  %-8s %-8d %-8d %-10s\n",
               avg[i].id, avg[i].cnt, avg_score, lv);
    }
}


/**
 * hygiene_menu - 卫生检查管理子菜单循环
 */
static void hygiene_menu(void)
{
    int ch;
    do {
        print_title("卫生检查管理");
        printf("  1. 卫生检查录入\n");
        printf("  2. 查看检查记录\n");
        printf("  3. 卫生评比统计\n");
        printf("  0. 返回主菜单\n");
        print_line('-', 50);
        printf("  请选择: ");
        scanf("%d", &ch);
        getchar();

        switch (ch) {
            case 1: do_hygiene_check();  break;
            case 2: view_hygiene();      break;
            case 3: hygiene_ranking();   break;
            case 0: break;
            default: printf("  ? 无效选择\n");
        }

        if (ch != 0) pause_screen();
    } while (ch != 0);
}


/* ======================================================================
 *  水电收费管理模块（Utility Billing Module）
 *
 *  功能：水电费录入、缴纳、记录查看
 *
 *  设计说明：
 *    水费和电费分开记录（而非合并为"总费用"），
 *    便于后续扩展分项统计和单价调整功能。
 * ====================================================================== */


/**
 * print_util_header - 打印水电费表格表头
 */
static void print_util_header(void)
{
    printf("  %-8s %-10s %-10s %-10s %-8s\n",
           "宿舍", "月份", "水费", "电费", "缴费状态");
    print_line('-', 50);
}


/**
 * add_utility - 录入水电费
 *
 * 流程：验证宿舍 → 输入月份和费用 → 默认未缴费 → 保存
 */
static void add_utility(void)
{
    print_title("水电费录入");

    Utility *u = (Utility *)calloc(1, sizeof(Utility));
    if (!u) { printf("  ? 内存分配失败\n"); return; }

    read_line("  宿舍编号: ", u->room_id, MAX_STR);

    if (!find_room(u->room_id)) {
        printf("  ? 宿舍不存在\n");
        free(u);
        return;
    }

    read_line("  月份(如 2026-05): ", u->month, MAX_STR);

    printf("  水费(元): ");
    scanf("%lf", &u->water);
    printf("  电费(元): ");
    scanf("%lf", &u->electric);
    getchar();

    u->paid = 0;

    u->next = g_utility;
    g_utility = u;

    save_utility();
    printf("  ? 录入成功！合计: %.2f 元\n", u->water + u->electric);
}


/**
 * pay_utility - 缴纳水电费
 *
 * 定位策略：按 宿舍编号 + 月份 复合键查找记录
 * 注意：同一宿舍同月可能只有一条记录（业务假设）
 */
static void pay_utility(void)
{
    print_title("水电费缴纳");

    char rid[MAX_STR], mon[MAX_STR];
    read_line("  宿舍编号: ", rid, MAX_STR);
    read_line("  月份: ", mon, MAX_STR);

    for (Utility *p = g_utility; p; p = p->next) {
        if (strcmp(p->room_id, rid) == 0 && strcmp(p->month, mon) == 0) {
            if (p->paid) {
                printf("  ? 该记录已缴费\n");
                return;
            }
            p->paid = 1;
            save_utility();
            printf("  ? 缴费成功！金额: %.2f 元\n", p->water + p->electric);
            return;
        }
    }

    printf("  ? 未找到该记录\n");
}


/**
 * view_utility - 查看所有水电费记录
 */
static void view_utility(void)
{
    print_title("水电费记录");

    if (!g_utility) {
        printf("  暂无数据\n");
        return;
    }

    print_util_header();
    int count = 0;
    for (Utility *p = g_utility; p; p = p->next) {
        printf("  %-8s %-10s %-10.2f %-10.2f %-8s\n",
               p->room_id, p->month, p->water, p->electric,
               p->paid ? "已缴" : "未缴");
        count++;
    }
    print_line('-', 50);
    printf("  共 %d 条记录\n", count);
}


/**
 * utility_menu - 水电收费管理子菜单循环
 */
static void utility_menu(void)
{
    int ch;
    do {
        print_title("水电收费管理");
        printf("  1. 录入水电费\n");
        printf("  2. 缴纳水电费\n");
        printf("  3. 查看水电记录\n");
        printf("  0. 返回主菜单\n");
        print_line('-', 50);
        printf("  请选择: ");
        scanf("%d", &ch);
        getchar();

        switch (ch) {
            case 1: add_utility();   break;
            case 2: pay_utility();   break;
            case 3: view_utility();  break;
            case 0: break;
            default: printf("  ? 无效选择\n");
        }

        if (ch != 0) pause_screen();
    } while (ch != 0);
}


/* ======================================================================
 *  报修管理模块（Repair Request Module）
 *
 *  功能：报修提交、状态更新、记录查看
 *
 *  编号规则：从 1000 开始自增，程序启动时从文件恢复计数器。
 *  状态流转：待处理 → 处理中 → 已完成
 * ====================================================================== */


/**
 * print_repair_header - 打印报修表格表头
 */
static void print_repair_header(void)
{
    printf("  %-6s %-8s %-12s %-10s %-20s\n",
           "编号", "宿舍", "日期", "状态", "描述");
    print_line('-', 60);
}


/**
 * add_repair - 提交报修
 *
 * 流程：分配自增编号 → 验证宿舍 → 自动记录日期 → 保存
 */
static void add_repair(void)
{
    print_title("提交报修");

    Repair *r = (Repair *)calloc(1, sizeof(Repair));
    if (!r) { printf("  ? 内存分配失败\n"); return; }

    r->id = g_repair_id++;

    read_line("  宿舍编号: ", r->room_id, MAX_STR);

    if (!find_room(r->room_id)) {
        printf("  ? 宿舍不存在\n");
        free(r);
        /* 回退编号计数器，避免编号空洞 */
        g_repair_id--;
        return;
    }

    get_today(r->date, MAX_STR);

    read_line("  问题描述: ", r->desc, MAX_DESC);
    strcpy(r->status, "待处理");

    r->next = g_repairs;
    g_repairs = r;

    save_repairs();
    printf("  ? 报修已提交！编号: %d\n", r->id);
}


/**
 * update_repair - 更新报修状态
 *
 * 流程：按编号查找 → 显示当前详情 → 选择新状态 → 保存
 */
static void update_repair(void)
{
    print_title("更新报修状态");

    int id;
    printf("  报修编号: ");
    scanf("%d", &id);
    getchar();

    for (Repair *p = g_repairs; p; p = p->next) {
        if (p->id == id) {
            print_repair_header();
            printf("  %-6d %-8s %-12s %-10s %-20s\n",
                   p->id, p->room_id, p->date, p->status, p->desc);

            printf("  新状态(1待处理 2处理中 3已完成): ");
            int s;
            scanf("%d", &s);
            getchar();

            switch (s) {
                case 1: strcpy(p->status, "待处理"); break;
                case 2: strcpy(p->status, "处理中"); break;
                case 3: strcpy(p->status, "已完成"); break;
                default:
                    printf("  ? 无效状态选择\n");
                    return;
            }

            save_repairs();
            printf("  ? 状态已更新！\n");
            return;
        }
    }

    printf("  ? 未找到该报修记录\n");
}


/**
 * view_repairs - 查看所有报修记录
 */
static void view_repairs(void)
{
    print_title("报修记录");

    if (!g_repairs) {
        printf("  暂无数据\n");
        return;
    }

    print_repair_header();
    int count = 0;
    for (Repair *p = g_repairs; p; p = p->next) {
        printf("  %-6d %-8s %-12s %-10s %-20s\n",
               p->id, p->room_id, p->date, p->status, p->desc);
        count++;
    }
    print_line('-', 60);
    printf("  共 %d 条记录\n", count);
}


/**
 * repair_menu - 报修管理子菜单循环
 */
static void repair_menu(void)
{
    int ch;
    do {
        print_title("报修管理");
        printf("  1. 提交报修\n");
        printf("  2. 更新报修状态\n");
        printf("  3. 查看报修记录\n");
        printf("  0. 返回主菜单\n");
        print_line('-', 50);
        printf("  请选择: ");
        scanf("%d", &ch);
        getchar();

        switch (ch) {
            case 1: add_repair();     break;
            case 2: update_repair();  break;
            case 3: view_repairs();   break;
            case 0: break;
            default: printf("  ? 无效选择\n");
        }

        if (ch != 0) pause_screen();
    } while (ch != 0);
}


/* ======================================================================
 *  外来人员登记模块（Visitor Registration Module）
 *
 *  功能：来访登记、离开登记、记录查看
 *
 *  编号规则：从 2000 开始自增，程序启动时从文件恢复计数器。
 *  安全管理：leave_time 为 "未离开" 表示该访客仍在楼内，
 *            便于安保人员快速定位当前在访人员。
 * ====================================================================== */


/**
 * print_visitor_header - 打印访客表格表头
 */
static void print_visitor_header(void)
{
    printf("  %-6s %-8s %-12s %-8s %-14s %-14s %-15s\n",
           "编号", "姓名", "身份证", "宿舍", "来访时间", "离开时间", "原因");
    print_line('-', 80);
}


/**
 * add_visitor - 登记外来来访人员
 *
 * 流程：分配自增编号 → 输入访客信息 → 自动记录当前时间 → 保存
 */
static void add_visitor(void)
{
    print_title("外来人员登记");

    Visitor *v = (Visitor *)calloc(1, sizeof(Visitor));
    if (!v) { printf("  ? 内存分配失败\n"); return; }

    v->id = g_visitor_id++;

    read_line("  来访人姓名: ", v->name, MAX_STR);
    read_line("  身份证号: ", v->id_card, MAX_STR);
    read_line("  访问宿舍: ", v->visit_room, MAX_STR);
    read_line("  来访原因: ", v->reason, MAX_DESC);

    get_now(v->date, MAX_STR);
    strcpy(v->leave_time, "未离开");

    v->next = g_visitors;
    g_visitors = v;

    save_visitors();
    printf("  ? 登记成功！编号: %d\n", v->id);
}


/**
 * visitor_leave - 登记访客离开
 *
 * 流程：按编号查找 → 更新离开时间为当前时刻 → 保存
 */
static void visitor_leave(void)
{
    print_title("访客离开登记");

    int id;
    printf("  登记编号: ");
    scanf("%d", &id);
    getchar();

    for (Visitor *p = g_visitors; p; p = p->next) {
        if (p->id == id) {
            get_now(p->leave_time, MAX_STR);
            save_visitors();
            printf("  ? 已登记离开！\n");
            return;
        }
    }

    printf("  ? 未找到该访客\n");
}


/**
 * view_visitors - 查看所有访客记录
 */
static void view_visitors(void)
{
    print_title("外来人员记录");

    if (!g_visitors) {
        printf("  暂无数据\n");
        return;
    }

    print_visitor_header();
    int count = 0;
    for (Visitor *p = g_visitors; p; p = p->next) {
        printf("  %-6d %-8s %-12s %-8s %-14s %-14s %-15s\n",
               p->id, p->name, p->id_card, p->visit_room,
               p->date, p->leave_time, p->reason);
        count++;
    }
    print_line('-', 80);
    printf("  共 %d 条记录\n", count);
}


/**
 * visitor_menu - 外来人员管理子菜单循环
 */
static void visitor_menu(void)
{
    int ch;
    do {
        print_title("外来人员管理");
        printf("  1. 来访登记\n");
        printf("  2. 离开登记\n");
        printf("  3. 查看来访记录\n");
        printf("  0. 返回主菜单\n");
        print_line('-', 50);
        printf("  请选择: ");
        scanf("%d", &ch);
        getchar();

        switch (ch) {
            case 1: add_visitor();    break;
            case 2: visitor_leave();  break;
            case 3: view_visitors();  break;
            case 0: break;
            default: printf("  ? 无效选择\n");
        }

        if (ch != 0) pause_screen();
    } while (ch != 0);
}


/* ======================================================================
 *  查询统计模块（Query & Statistics Module）
 *
 *  功能：系统数据总览、按宿舍综合查询
 *
 *  设计说明：
 *    统计模块遍历所有链表汇总数据，提供全局视角。
 *    按宿舍查询则以宿舍为入口，聚合展示关联的多维信息。
 * ====================================================================== */


/**
 * show_statistics - 系统数据统计总览
 *
 * 统计指标：
 *   - 宿舍总数、学生记录总数
 *   - 当前在住人数、未缴费学生数
 *   - 待处理报修数、当前在访人员数
 *
 * 实现：分别遍历各链表，按条件累加计数。
 */
static void show_statistics(void)
{
    print_title("系统数据统计");

    int rooms = 0, students = 0, in_use = 0, unpaid = 0;
    int repairs_pending = 0, visitors_in = 0;

    for (Room *p = g_rooms; p; p = p->next) rooms++;

    for (Student *p = g_students; p; p = p->next) {
        students++;
        if (!p->check_out[0]) in_use++;
        if (!p->fee_paid) unpaid++;
    }

    for (Repair *p = g_repairs; p; p = p->next) {
        if (strcmp(p->status, "待处理") == 0) repairs_pending++;
    }

    for (Visitor *p = g_visitors; p; p = p->next) {
        if (strcmp(p->leave_time, "未离开") == 0) visitors_in++;
    }

    printf("  ? 宿舍总数:       %d\n", rooms);
    printf("  ? 学生记录总数:   %d\n", students);
    printf("  ? 当前在住人数:   %d\n", in_use);
    printf("  ? 未缴费学生:     %d\n", unpaid);
    printf("  ? 待处理报修:     %d\n", repairs_pending);
    printf("  ? 在访人员:       %d\n", visitors_in);
    print_line('=', 50);
}


/**
 * query_by_room - 按宿舍编号综合查询
 *
 * 功能：以宿舍为入口，聚合展示该宿舍的：
 *   1. 基本信息（楼栋、楼层、床位等）
 *   2. 入住学生列表
 *   3. 卫生检查记录
 *
 * 设计意图：提供"一站式"查询，避免用户在多个模块间切换。
 */
static void query_by_room(void)
{
    print_title("按宿舍查询");

    char id[MAX_STR];
    read_line("  输入宿舍编号: ", id, MAX_STR);

    Room *r = find_room(id);
    if (!r) {
        printf("  ? 宿舍不存在\n");
        return;
    }

    /* 展示宿舍基本信息 */
    printf("\n  【宿舍信息】\n");
    print_room_header();
    print_room(r);

    /* 遍历学生链表，筛选该宿舍的入住记录 */
    printf("\n  【入住学生】\n");
    int cnt = 0;
    for (Student *p = g_students; p; p = p->next) {
        if (strcmp(p->room_id, id) == 0) {
            print_student(p);
            cnt++;
        }
    }
    if (!cnt) printf("  无入住记录\n");

    /* 遍历卫生链表，筛选该宿舍的检查记录 */
    printf("\n  【卫生检查】\n");
    cnt = 0;
    for (Hygiene *p = g_hygiene; p; p = p->next) {
        if (strcmp(p->room_id, id) == 0) {
            printf("  %s 分数:%d 等级:%s\n", p->date, p->score, p->level);
            cnt++;
        }
    }
    if (!cnt) printf("  无检查记录\n");
}


/**
 * query_menu - 查询统计子菜单循环
 */
static void query_menu(void)
{
    int ch;
    do {
        print_title("查询统计");
        printf("  1. 系统数据统计总览\n");
        printf("  2. 按宿舍查询所有信息\n");
        printf("  0. 返回主菜单\n");
        print_line('-', 50);
        printf("  请选择: ");
        scanf("%d", &ch);
        getchar();

        switch (ch) {
            case 1: show_statistics();  break;
            case 2: query_by_room();    break;
            case 0: break;
            default: printf("  ? 无效选择\n");
        }

        if (ch != 0) pause_screen();
    } while (ch != 0);
}


/* ======================================================================
 *  测试数据初始化模块（Test Data Initialization）
 *
 *  设计目的：
 *    首次运行程序时，数据文件尚不存在，链表为空。
 *    此模块自动加载一组内嵌的测试数据，让用户无需手动录入
 *    即可体验系统全部功能。
 *
 *  加载条件：仅当 g_rooms 链表为空时执行（即无持久化数据时）。
 *
 *  测试数据规模：
 *    宿舍 10 间 | 学生 8 人 | 卫生记录 7 条
 *    水电记录 5 条 | 报修 3 条 | 访客 2 条
 * ====================================================================== */


/**
 * init_test_data - 初始化内嵌测试数据
 *
 * 注意：
 *   - 仅在宿舍链表为空时执行（防止重复加载覆盖用户数据）
 *   - 测试数据采用"字符串数组 + 循环解析"模式，代码紧凑易维护
 *   - 退房日期用 "-" 占位，与文件存储格式保持一致
 */
static void init_test_data(void)
{
    if (g_rooms) return;  /* 已有数据则跳过，避免覆盖 */

    /* ======================== 宿舍数据（10间） ======================== */
    const char *room_data[] = {
        "A101 北苑 1 4 4 四人间", "A102 北苑 1 4 3 四人间",
        "A201 北苑 2 6 5 六人间", "A202 北苑 2 6 6 六人间",
        "B101 南苑 1 4 2 四人间", "B102 南苑 1 4 4 四人间",
        "B201 南苑 2 6 3 六人间", "B202 南苑 2 6 6 六人间",
        "C101 东苑 1 4 1 四人间", "C201 东苑 2 6 4 六人间",
        NULL
    };
    for (int i = 0; room_data[i]; i++) {
        Room *r = (Room *)calloc(1, sizeof(Room));
        if (!r) break;
        sscanf(room_data[i], "%s %s %d %d %d %s",
               r->id, r->building, &r->floor,
               &r->capacity, &r->occupied, r->type);
        r->next = g_rooms;
        g_rooms = r;
    }
    save_rooms();


    /* ======================== 学生数据（8人） ========================
     * 退房日期用 "-" 占位表示在住状态
     * 格式：学号 姓名 宿舍 电话 入住日期 退房日期 费用 缴费状态
     * ================================================================== */
    const char *stu_data[] = {
        "2024001 张三 A101 13800001111 2024-09-01 - 1200 1",
        "2024002 李四 A101 13800002222 2024-09-01 - 1200 1",
        "2024003 王五 A101 13800003333 2024-09-01 - 1200 0",
        "2024004 赵六 A102 13800004444 2024-09-02 - 1200 1",
        "2024005 钱七 A201 13800005555 2024-09-01 - 1000 1",
        "2024006 孙八 B101 13800006666 2024-09-03 - 1200 0",
        "2024007 周九 B102 13800007777 2024-09-01 - 1200 1",
        "2024008 吴十 C101 13800008888 2024-09-02 - 1200 1",
        NULL
    };
    for (int i = 0; stu_data[i]; i++) {
        Student *s = (Student *)calloc(1, sizeof(Student));
        if (!s) break;
        char checkout_buf[MAX_STR];
        sscanf(stu_data[i], "%s %s %s %s %s %s %lf %d",
               s->stu_id, s->name, s->room_id, s->phone,
               s->check_in, checkout_buf, &s->fee, &s->fee_paid);
        if (strcmp(checkout_buf, "-") == 0) {
            s->check_out[0] = '\0';
        } else {
            strncpy(s->check_out, checkout_buf, MAX_STR - 1);
            s->check_out[MAX_STR - 1] = '\0';
        }
        s->next = g_students;
        g_students = s;
    }
    save_students_with_placeholder();


    /* ======================== 卫生检查数据（7条） ========================
     * 格式：宿舍 日期 分数 等级 备注
     * ==================================================================== */
    const char *hyg_data[] = {
        "A101 2026-05-01 92 优秀 整洁",
        "A102 2026-05-01 78 合格 需改进",
        "B101 2026-05-01 88 良好 不错",
        "B102 2026-05-01 95 优秀 模范",
        "A201 2026-05-08 85 良好 一般",
        "A101 2026-05-08 90 优秀 保持",
        "C101 2026-05-08 55 不合格 需整改",
        NULL
    };
    for (int i = 0; hyg_data[i]; i++) {
        Hygiene *h = (Hygiene *)calloc(1, sizeof(Hygiene));
        if (!h) break;
        sscanf(hyg_data[i], "%s %s %d %s %s",
               h->room_id, h->date, &h->score, h->level, h->remark);
        h->next = g_hygiene;
        g_hygiene = h;
    }
    save_hygiene();


    /* ======================== 水电数据（5条） ========================
     * 格式：宿舍 月份 水费 电费 缴费状态
     * ================================================================= */
    const char *util_data[] = {
        "A101 2026-04 25.50 68.00 1",
        "A102 2026-04 30.00 75.50 0",
        "B101 2026-04 20.00 55.00 1",
        "A101 2026-05 28.00 72.00 0",
        "B102 2026-05 22.00 60.00 0",
        NULL
    };
    for (int i = 0; util_data[i]; i++) {
        Utility *u = (Utility *)calloc(1, sizeof(Utility));
        if (!u) break;
        sscanf(util_data[i], "%s %s %lf %lf %d",
               u->room_id, u->month, &u->water, &u->electric, &u->paid);
        u->next = g_utility;
        g_utility = u;
    }
    save_utility();


    /* ======================== 报修数据（3条） ======================== */
    {
        Repair *rp1 = (Repair *)calloc(1, sizeof(Repair));
        if (rp1) {
            rp1->id = g_repair_id++;
            strcpy(rp1->room_id, "A101");
            strcpy(rp1->date, "2026-05-10");
            strcpy(rp1->desc, "水龙头漏水");
            strcpy(rp1->status, "已完成");
            rp1->next = g_repairs;
            g_repairs = rp1;
        }

        Repair *rp2 = (Repair *)calloc(1, sizeof(Repair));
        if (rp2) {
            rp2->id = g_repair_id++;
            strcpy(rp2->room_id, "B201");
            strcpy(rp2->date, "2026-05-12");
            strcpy(rp2->desc, "灯管损坏");
            strcpy(rp2->status, "处理中");
            rp2->next = g_repairs;
            g_repairs = rp2;
        }

        Repair *rp3 = (Repair *)calloc(1, sizeof(Repair));
        if (rp3) {
            rp3->id = g_repair_id++;
            strcpy(rp3->room_id, "C101");
            strcpy(rp3->date, "2026-05-13");
            strcpy(rp3->desc, "窗户关不严");
            strcpy(rp3->status, "待处理");
            rp3->next = g_repairs;
            g_repairs = rp3;
        }
    }
    save_repairs();


    /* ======================== 访客数据（2条） ======================== */
    {
        Visitor *v1 = (Visitor *)calloc(1, sizeof(Visitor));
        if (v1) {
            v1->id = g_visitor_id++;
            strcpy(v1->name, "张父");
            strcpy(v1->id_card, "320102199001011234");
            strcpy(v1->visit_room, "A101");
            strcpy(v1->reason, "探望学生");
            strcpy(v1->date, "2026-05-10 09:00");
            strcpy(v1->leave_time, "2026-05-10 17:00");
            v1->next = g_visitors;
            g_visitors = v1;
        }

        Visitor *v2 = (Visitor *)calloc(1, sizeof(Visitor));
        if (v2) {
            v2->id = g_visitor_id++;
            strcpy(v2->name, "李母");
            strcpy(v2->id_card, "320102199202022345");
            strcpy(v2->visit_room, "A102");
            strcpy(v2->reason, "送生活用品");
            strcpy(v2->date, "2026-05-13 14:00");
            strcpy(v2->leave_time, "未离开");
            v2->next = g_visitors;
            g_visitors = v2;
        }
    }
    save_visitors();

    printf("  ? 已加载测试数据\n");
}


/* ======================================================================
 *  主菜单与主函数
 * ====================================================================== */


/**
 * show_main_menu - 显示系统主菜单
 *
 * 菜单项对应六大业务模块 + 查询统计 + 退出。
 * 使用 emoji 星标（?）增强视觉辨识度。
 */
static void show_main_menu(void)
{
    print_title("学生宿舍管理信息系统");
    printf("  ? 1. 宿舍信息管理\n");
    printf("  ? 2. 学生入住管理\n");
    printf("  ? 3. 卫生检查管理\n");
    printf("  ? 4. 水电收费管理\n");
    printf("  ? 5. 报修管理\n");
    printf("  ? 6. 外来人员管理\n");
    printf("  ? 7. 查询统计\n");
    printf("  ? 0. 退出系统\n");
    print_line('*', 50);
}


/**
 * main - 程序入口
 *
 * 执行流程：
 *   ┌──────────────────────────────────────────────┐
 *   │  1. login()         登录验证（3次重试）       │
 *   │  2. load_all()      从文件加载所有持久化数据   │
 *   │  3. init_test_data() 若无数据则加载测试数据    │
 *   │  4. 主菜单循环       用户选择功能模块          │
 *   │  5. save_all()      退出前保存所有数据         │
 *   └──────────────────────────────────────────────┘
 *
 * 返回值：0=正常退出，1=登录失败
 */
int main(void)
{
    /* 步骤 1：登录验证 */
    if (!login()) return 1;

    /* 步骤 2：加载持久化数据 */
    load_all();

    /* 步骤 3：首次运行时加载测试数据 */
    init_test_data();

    pause_screen();

    /* 步骤 4：主菜单循环 */
    int ch;
    do {
        show_main_menu();
        printf("  请选择功能: ");
        scanf("%d", &ch);
        getchar();

        switch (ch) {
            case 1: room_menu();     break;
            case 2: student_menu();  break;
            case 3: hygiene_menu();  break;
            case 4: utility_menu();  break;
            case 5: repair_menu();   break;
            case 6: visitor_menu();  break;
            case 7: query_menu();    break;
            case 0:
                /* 步骤 5：退出前保存所有数据 */
                save_all();
                print_title("感谢使用，再见！");
                break;
            default:
                printf("  ? 无效选择，请重新输入\n");
        }
    } while (ch != 0);

    return 0;
}
