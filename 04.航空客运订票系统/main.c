/*
 * ╔══════════════════════════════════════════════════════════════════════════════╗
 * ║                                                                            ║
 * ║      ██████╗ ██╗  ██╗██╗  ██╗   ██╗██╗   ██╗ █████╗ ███╗   ██╗           ║
 * ║     ██╔════╝ ██║  ██║██║  ████╗ ███║██║   ██║██╔══██╗████╗  ██║           ║
 * ║     ██║  ███╗███████║██║  ██╔████╔██║██║   ██║███████║██╔██╗ ██║           ║
 * ║     ██║   ██║██╔══██║██║  ██║╚██╔╝██║╚██╗ ██╔╝██╔══██║██║╚██╗██║           ║
 * ║     ╚██████╔╝██║  ██║██║  ██║ ╚═╝ ██║ ╚████╔╝ ██║  ██║██║ ╚████║           ║
 * ║      ╚═════╝ ╚═╝  ╚═╝╚═╝  ╚═╝     ╚═╝  ╚═══╝  ╚═╝  ╚═╝╚═╝  ╚═══╝           ║
 * ║                                                                            ║
 * ║     ████████╗██╗██╗  ██╗██╗███████╗████████╗                              ║
 * ║     ╚══██╔══╝██║██║ ██╔╝██║██╔════╝╚══██╔══╝                              ║
 * ║        ██║   ██║█████╔╝ ██║█████╗     ██║                                 ║
 * ║        ██║   ██║██╔═██╗ ██║██╔══╝     ██║                                 ║
 * ║        ██║   ██║██║  ██╗██║███████╗   ██║                                 ║
 * ║        ╚═╝   ╚═╝╚═╝  ╚═╝╚═╝╚══════╝   ╚═╝                                 ║
 * ║                                                                            ║
 * ╠══════════════════════════════════════════════════════════════════════════════╣
 * ║  项目名称  ：航空客运订票系统                                                ║
 * ║  课程名称  ：数据结构课程设计                                                ║
 * ║  学生姓名  ：惠俊卓                                                        ║
 * ║  学号：424123888888                                                  ║
 * ║  班级：华信竞赛队A部║
 * ║  审核：HuiJunzhuo                                                        ║
 * ║  学年学期  ：2025-2026学年第二学期                                          ║
 * ╠══════════════════════════════════════════════════════════════════════════════╣
 * ║                                                                            ║
 * ║  【系统概述】                                                               ║
 * ║  本系统模拟航空客运订票的完整业务流程，提供航班信息管理、航线查询、           ║
 * ║  客票预订、退票处理等核心功能。系统采用多种数据结构协同工作：               ║
 * ║                                                                            ║
 * ║  ● 航班顺序表（数组）  ：按航班号升序存储所有航班信息，支持快速查找         ║
 * ║  ● 已订票客户有序链表  ：每个航班维护一个按姓名排序的客户链表               ║
 * ║  ● 等候替补链式队列    ：航班满员时，客户可排队等候，退票后自动处理         ║
 * ║                                                                            ║
 * ║  【数据结构设计】                                                           ║
 * ║                                                                            ║
 * ║  1. Flight（航班结构体）                                                    ║
 * ║     ├── dest[30]        终点站名                                           ║
 * ║     ├── flightNo[12]    航班号（全局唯一标识）                              ║
 * ║     ├── planeNo[12]     飞机号                                             ║
 * ║     ├── weekday         飞行周日（1=周一 ~ 7=周日）                         ║
 * ║     ├── capacity        乘员定额（最大座位数）                              ║
 * ║     ├── remaining       余票量（实时更新）                                  ║
 * ║     ├── *customers      已订票客户有序链表头指针                            ║
 * ║     └── waitQueue       等候替补链式队列                                    ║
 * ║                                                                            ║
 * ║  2. CustomerNode（客户节点 - 有序链表）                                     ║
 * ║     ├── name[20]        客户姓名                                           ║
 * ║     ├── ticketCount     订票数量                                           ║
 * ║     ├── seatStart       起始座位号                                         ║
 * ║     └── *next           指向下一个客户节点                                  ║
 * ║                                                                            ║
 * ║  3. WaitNode / WaitQueue（候补节点 / 链式队列）                             ║
 * ║     ├── name[20]        客户姓名                                           ║
 * ║     ├── ticketCount     所需票数                                           ║
 * ║     └── *next           指向下一个候补节点                                  ║
 * ║                                                                            ║
 * ║  【功能清单】                                                               ║
 * ║  1. 录入航班信息     - 新增航班到顺序表                                     ║
 * ║  2. 查询航线         - 按终点站查找航班                                     ║
 * ║  3. 客票预订         - 订票 / 候补排队                                      ║
 * ║  4. 退票处理         - 退票 + 自动处理候补队列                              ║
 * ║  5. 查看所有航班     - 遍历顺序表展示航班列表                               ║
 * ║  6. 查看客户名单     - 展示指定航班已订票客户                               ║
 * ║  7. 加载测试数据     - 预置5条航班用于快速验证                              ║
 * ║                                                                            ║
 * ║  【编译方式】                                                               ║
 * ║  gcc -std=c99 -o airline main.c                                            ║
 * ║                                                                            ║
 * ╚══════════════════════════════════════════════════════════════════════════════╝
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ======================== 常量与宏定义 ======================== */

/*
 * 系统容量常量
 *
 * 设计说明：
 *   - MAX_FLIGHTS  ：采用静态数组存储航班，50条足够课程设计规模
 *   - MAX_NAME_LEN ：中文姓名通常不超过10个汉字（20字节）
 *   - MAX_DEST_LEN ：终点站名预留30字节，覆盖国内主要城市名
 *   - MAX_FLIGHT_NO：航班号格式如"CA1234"，12字节含'\0'足够
 *   - MAX_PLANE_NO  ：飞机注册号如"B-2301"，12字节含'\0'足够
 *   - DATA_FILE     ：二进制数据文件名，与程序同目录
 */
#define MAX_FLIGHTS      50
#define MAX_NAME_LEN     20
#define MAX_DEST_LEN     30
#define MAX_FLIGHT_NO    12
#define MAX_PLANE_NO     12
#define DATA_FILE        "airline_data.dat"

/* ======================== 数据结构定义 ======================== */

/*
 * CustomerNode - 已订票客户节点（有序链表）
 *
 * 设计思路：
 *   每个航班维护一条客户链表，按客户姓名的字典序升序排列。
 *   有序链表的设计使得：
 *   (1) 遍历输出客户名单时天然有序，无需额外排序
 *   (2) 插入操作只需 O(n) 时间，无需排序开销
 *   (3) 按姓名查找/删除操作也是 O(n)
 *
 * 字段说明：
 *   name       - 客户姓名，最长19个有效字符 + 1个'\0'
 *   ticketCount- 该客户订票数量
 *   seatStart  - 起始座位号（座位号 = capacity - remaining + 1 开始分配）
 *   next       - 链表指针，指向下一个客户节点
 */
typedef struct CustomerNode {
    char name[MAX_NAME_LEN];
    int  ticketCount;
    int  seatStart;
    struct CustomerNode *next;
} CustomerNode;

/*
 * WaitNode - 等候替补客户节点
 *
 * 设计思路：
 *   当航班余票不足或已满员时，客户可选择加入候补队列。
 *   采用链式队列（FIFO）结构，保证先到先服务的公平性。
 *   当有退票释放座位时，系统自动从队头开始处理候补客户。
 *
 * 字段说明：
 *   name       - 候补客户姓名
 *   ticketCount- 客户需要的票数
 *   next       - 队列指针，指向下一个候补节点
 */
typedef struct WaitNode {
    char name[MAX_NAME_LEN];
    int  ticketCount;
    struct WaitNode *next;
} WaitNode;

/*
 * WaitQueue - 等候替补队列（链式队列结构体）
 *
 * 设计思路：
 *   使用 front/rear 双指针实现链式队列：
 *   - front 指向队头（下一个将被处理的候补客户）
 *   - rear  指向队尾（最新加入的候补客户）
 *   入队操作在 rear 端进行，出队操作在 front 端进行，
 *   两者均为 O(1) 时间复杂度。
 */
typedef struct WaitQueue {
    WaitNode *front;
    WaitNode *rear;
} WaitQueue;

/*
 * Flight - 航班信息结构体
 *
 * 设计思路：
 *   这是系统的核心数据结构，每个 Flight 实例代表一条航线。
 *   每个航班同时维护两条链式数据结构：
 *   (1) customers  - 已订票客户有序链表（按姓名排序）
 *   (2) waitQueue  - 等候替补链式队列（FIFO）
 *
 *   航班信息存储在静态数组 flights[] 中，按航班号升序排列。
 *   这种设计兼顾了顺序查找的简单性和有序存储的便利性。
 *
 * 字段说明：
 *   dest       - 终点站名（如"上海"、"广州"）
 *   flightNo   - 航班号（全局唯一，如"CA1001"）
 *   planeNo    - 飞机注册号（如"B2301"）
 *   weekday    - 飞行周日（1=周一, 2=周二, ..., 7=周日）
 *   capacity   - 乘员定额（该航班最大座位数）
 *   remaining  - 当前余票量（实时更新：订票时减少，退票时增加）
 *   customers  - 已订票客户有序链表头指针
 *   waitQueue  - 等候替补链式队列
 */
typedef struct Flight {
    char dest[MAX_DEST_LEN];
    char flightNo[MAX_FLIGHT_NO];
    char planeNo[MAX_PLANE_NO];
    int  weekday;
    int  capacity;
    int  remaining;
    CustomerNode *customers;
    WaitQueue    waitQueue;
} Flight;

/* ======================== 全局数据 ======================== */

/*
 * 全局变量说明：
 *
 * flights[]    - 航班顺序表（静态数组）
 *                采用静态数组而非动态分配，原因：
 *                (1) 课程设计规模固定，50条航班足够
 *                (2) 简化内存管理，避免复杂的 realloc 逻辑
 *                (3) 顺序表按下标访问，O(1) 随机访问
 *
 * flightCount  - 当前航班数量
 *                作为数组的有效长度标记，
 *                同时也是航班号有序序列的元素计数
 */
static Flight flights[MAX_FLIGHTS];
static int   flightCount = 0;

/* ======================== 函数前向声明 ======================== */

/* --- 工具函数 --- */
void clearInput(void);                          /* 清空输入缓冲区           */
int  getWeekday(char *dayStr);                  /* 星期字符串 → 数字        */
const char *weekdayName(int wd);                /* 数字 → 中文星期名        */
void pressEnter(void);                          /* 等待用户按回车           */

/* --- 等候队列操作（链式队列） --- */
void initQueue(WaitQueue *q);                   /* 初始化队列               */
int  isQueueEmpty(WaitQueue *q);                /* 判断队列是否为空         */
void enqueue(WaitQueue *q, const char *name,    /* 入队                     */
             int count);
int  dequeue(WaitQueue *q, char *name,          /* 出队                     */
             int *count);
void freeQueue(WaitQueue *q);                   /* 释放队列所有节点         */

/* --- 客户链表操作（有序链表） --- */
CustomerNode *insertCustomer(CustomerNode *head, /* 有序插入客户节点        */
                             const char *name,
                             int count, int seatStart);
CustomerNode *removeCustomer(CustomerNode *head, /* 删除指定客户节点        */
                             const char *name);
CustomerNode *findCustomer(CustomerNode *head,   /* 按姓名查找客户          */
                           const char *name);
void freeCustomerList(CustomerNode *head);       /* 释放整个客户链表        */

/* --- 航班顺序表操作 --- */
int  findFlightIndex(const char *flightNo);      /* 按航班号查找下标        */
int  insertFlightSorted(Flight f);               /* 有序插入航班            */
void removeFlightAt(int idx);                    /* 删除指定位置航班        */

/* --- 核心业务功能 --- */
void loadFlights(void);                          /* 从文件加载数据          */
void saveFlights(void);                          /* 保存数据到文件          */
void inputFlight(void);                          /* 录入航班信息            */
void queryRoute(void);                           /* 查询航线                */
void bookTicket(void);                           /* 客票预订                */
void refundTicket(void);                         /* 退票处理                */
void showAllFlights(void);                       /* 显示所有航班            */
void showCustomers(int idx);                     /* 显示航班客户名单        */
void loadTestData(void);                         /* 加载测试数据            */

/* --- 菜单 --- */
void showMenu(void);                             /* 显示主菜单              */

/* ======================== 工具函数实现 ======================== */

/*
 * clearInput - 清空标准输入缓冲区
 *
 * 功能说明：
 *   逐字符读取并丢弃 stdin 中的剩余字符，直到遇到换行符或 EOF。
 *   这是处理 scanf 系列函数残留输入的标准做法。
 *
 * 使用场景：
 *   scanf("%d", &x) 读取整数后，缓冲区中可能残留 '\n' 或其他字符，
 *   如果不清空，后续的 getchar() / fgets() 会读到残留数据导致逻辑错误。
 *
 * 实现原理：
 *   getchar() 是阻塞式读取，每次从 stdin 取一个字符。
 *   循环条件 c != '\n' && c != EOF 确保：
 *   (1) 遇到换行符时停止（正常情况）
 *   (2) 遇到 EOF 时停止（输入流结束或重定向场景）
 */
void clearInput(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

/*
 * getWeekday - 将星期字符串转换为数字
 *
 * 参数说明：
 *   dayStr - 星期字符串，支持以下格式：
 *            数字：  "1" ~ "7"
 *            中文：  "周一" ~ "周日"，"周一" ~ "周天"
 *            英文：  "Monday" ~ "Sunday"，"Mon" ~ "Sun"（不区分大小写）
 *
 * 返回值：
 *   1 ~ 7  对应 周一 ~ 周日
 *   0      无法识别的输入
 *
 * 设计思路：
 *   采用三级匹配策略，优先级从高到低：
 *   (1) 数字解析：直接用 atoi() 转换，最简单高效
 *   (2) 中文匹配：用 strstr() 检查关键字符（"一"~"日"/"天"）
 *   (3) 英文匹配：先转小写，再用 strstr() 检查前缀（"mon"~"sun"）
 *
 *   为什么不直接用 strcmp 精确匹配？
 *   因为用户可能输入 "周一至周五" 这样的复合字符串，
 *   strstr 的子串匹配更加灵活包容。
 *
 * 时间复杂度：O(n)，n 为输入字符串长度
 */
int getWeekday(char *dayStr)
{
    /*--- 第一级：尝试解析为数字 ---*/
    int num = atoi(dayStr);
    if (num >= 1 && num <= 7) return num;

    /*--- 第二级：中文星期匹配 ---*/
    /* 使用 strstr 进行子串匹配，兼容"周一"、"星期一"等多种输入格式 */
    if (strstr(dayStr, "一") || strcmp(dayStr, "周一") == 0) return 1;
    if (strstr(dayStr, "二") || strcmp(dayStr, "周二") == 0) return 2;
    if (strstr(dayStr, "三") || strcmp(dayStr, "周三") == 0) return 3;
    if (strstr(dayStr, "四") || strcmp(dayStr, "周四") == 0) return 4;
    if (strstr(dayStr, "五") || strcmp(dayStr, "周五") == 0) return 5;
    if (strstr(dayStr, "六") || strcmp(dayStr, "周六") == 0) return 6;
    if (strstr(dayStr, "日") || strstr(dayStr, "天") ||
        strcmp(dayStr, "周日") == 0 || strcmp(dayStr, "周天") == 0) return 7;

    /*--- 第三级：英文星期匹配 ---*/
    /* 先将输入转为小写，再用前缀匹配（"mon"/"tue"/...），兼容各种大小写 */
    char lower[20];
    int i;
    for (i = 0; dayStr[i] && i < 19; i++)
        lower[i] = (char)tolower((unsigned char)dayStr[i]);
    lower[i] = '\0';

    if (strstr(lower, "mon")) return 1;
    if (strstr(lower, "tue")) return 2;
    if (strstr(lower, "wed")) return 3;
    if (strstr(lower, "thu")) return 4;
    if (strstr(lower, "fri")) return 5;
    if (strstr(lower, "sat")) return 6;
    if (strstr(lower, "sun")) return 7;

    return 0;  /* 无法识别 */
}

/*
 * weekdayName - 将数字星期转换为中文名称
 *
 * 参数说明：
 *   wd - 星期数字，取值范围 1 ~ 7
 *
 * 返回值：
 *   指向静态字符串常量的指针（"周一" ~ "周日"）
 *   若 wd 超出范围，返回 "???"
 *
 * 实现说明：
 *   使用静态常量字符串数组，索引 0 位置存放无效标记 "???"，
 *   索引 1 ~ 7 对应周一到周日。这种设计避免了 switch-case 的冗长，
 *   通过数组下标直接映射，O(1) 时间复杂度。
 */
const char *weekdayName(int wd)
{
    static const char *names[] = {
        "???", "周一", "周二", "周三", "周四", "周五", "周六", "周日"
    };
    if (wd >= 1 && wd <= 7) return names[wd];
    return names[0];
}

/*
 * pressEnter - 等待用户按回车继续
 *
 * 功能说明：
 *   在关键操作完成后暂停程序，等待用户确认后继续。
 *   先调用 clearInput() 清空输入缓冲区中的残留字符，
 *   再通过 getchar() 阻塞等待用户按下回车键。
 *
 * 设计权衡：
 *   为什么不直接用 system("pause")？
 *   (1) system("pause") 是 Windows 特有的，不可移植
 *   (2) 按回车继续是更通用的交互方式
 */
void pressEnter(void)
{
    printf("\n按回车键继续...");
    clearInput();
}

/* ======================== 等候队列操作（链式队列） ======================== */

/*
 * 【链式队列设计说明】
 *
 * 等候替补队列采用链式队列（Linked Queue）实现，具有以下特点：
 *
 * 1. 结构组成：
 *    - WaitQueue 结构体包含 front（队头）和 rear（队尾）两个指针
 *    - WaitNode 节点通过 next 指针形成单向链表
 *
 * 2. FIFO 特性：
 *    - 入队（enqueue）：在 rear 端追加新节点，O(1)
 *    - 出队（dequeue）：从 front 端取出节点，O(1)
 *    - 保证先排队的客户先被服务，符合公平原则
 *
 * 3. 空队列处理：
 *    - 空队列时 front == rear == NULL
 *    - 出队后若队列变空，需同步更新 rear 为 NULL
 *
 * 4. 使用场景：
 *    当航班满员或余票不足时，客户可选择加入候补队列。
 *    退票发生时，系统自动从队头开始处理候补客户。
 */

/*
 * initQueue - 初始化等候替补队列
 *
 * 参数说明：
 *   q - 指向 WaitQueue 结构体的指针
 *
 * 功能说明：
 *   将队列的 front 和 rear 指针都置为 NULL，表示空队列。
 *   在航班数据初始化时调用，确保队列处于合法的空状态。
 */
void initQueue(WaitQueue *q)
{
    q->front = NULL;
    q->rear  = NULL;
}

/*
 * isQueueEmpty - 判断等候队列是否为空
 *
 * 参数说明：
 *   q - 指向 WaitQueue 结构体的指针
 *
 * 返回值：
 *   1 - 队列为空（front == NULL）
 *   0 - 队列非空
 *
 * 实现说明：
 *   只需检查 front 指针即可判断队列是否为空。
 *   维护不变式：队列为空时，front 和 rear 同时为 NULL。
 */
int isQueueEmpty(WaitQueue *q)
{
    return q->front == NULL;
}

/*
 * enqueue - 将客户加入等候替补队列（入队操作）
 *
 * 参数说明：
 *   q     - 指向 WaitQueue 结构体的指针
 *   name  - 客户姓名字符串
 *   count - 客户需要的票数
 *
 * 算法步骤：
 *   1. 分配新的 WaitNode 节点内存
 *   2. 复制客户姓名和票数到新节点
 *   3. 设置新节点的 next 为 NULL（它是新的队尾）
 *   4. 若队列为空，新节点同时是队头和队尾
 *   5. 否则，将新节点链接到当前队尾的后面，更新 rear 指针
 *
 * 时间复杂度：O(1)
 * 空间复杂度：O(1)（单个节点分配）
 */
void enqueue(WaitQueue *q, const char *name, int count)
{
    WaitNode *node = (WaitNode *)malloc(sizeof(WaitNode));
    if (!node) {
        printf("错误：内存分配失败！\n");
        return;
    }
    strncpy(node->name, name, MAX_NAME_LEN - 1);
    node->name[MAX_NAME_LEN - 1] = '\0';  /* 确保字符串以 '\0' 结尾 */
    node->ticketCount = count;
    node->next = NULL;

    /*--- 入队操作：在队尾追加新节点 ---*/
    if (isQueueEmpty(q)) {
        q->front = node;  /* 队列为空，新节点既是队头也是队尾 */
        q->rear  = node;
    } else {
        q->rear->next = node;  /* 链接到当前队尾后面 */
        q->rear = node;         /* 更新 rear 指针指向新队尾 */
    }
}

/*
 * dequeue - 从等候队列中取出队头客户（出队操作）
 *
 * 参数说明：
 *   q     - 指向 WaitQueue 结构体的指针
 *   name  - 输出参数，用于存放出队客户的姓名
 *   count - 输出参数，用于存放出队客户所需票数
 *
 * 返回值：
 *   1 - 成功出队，name 和 count 已填充有效数据
 *   0 - 队列为空，出队失败
 *
 * 算法步骤：
 *   1. 检查队列是否为空
 *   2. 保存队头节点的数据到输出参数
 *   3. 将 front 指针后移到下一个节点
 *   4. 若队列变空（front == NULL），同步更新 rear 为 NULL
 *   5. 释放原队头节点的内存
 *
 * 时间复杂度：O(1)
 */
int dequeue(WaitQueue *q, char *name, int *count)
{
    if (isQueueEmpty(q)) return 0;

    WaitNode *node = q->front;

    /*--- 保存出队节点的数据 ---*/
    strncpy(name, node->name, MAX_NAME_LEN - 1);
    name[MAX_NAME_LEN - 1] = '\0';
    *count = node->ticketCount;

    /*--- 更新队头指针 ---*/
    q->front = node->next;

    /* 关键：若出队后队列变空，rear 也必须置为 NULL */
    if (q->front == NULL)
        q->rear = NULL;

    free(node);
    return 1;
}

/*
 * freeQueue - 释放等候队列中的所有节点
 *
 * 参数说明：
 *   q - 指向 WaitQueue 结构体的指针
 *
 * 功能说明：
 *   遍历队列中的每个节点并逐一释放内存，
 *   最后将 front 和 rear 都置为 NULL。
 *   在航班数据清理或程序退出时调用，防止内存泄漏。
 *
 * 时间复杂度：O(n)，n 为队列中的节点数
 */
void freeQueue(WaitQueue *q)
{
    WaitNode *cur = q->front;
    while (cur) {
        WaitNode *tmp = cur;
        cur = cur->next;
        free(tmp);
    }
    q->front = NULL;
    q->rear  = NULL;
}

/* ======================== 客户链表操作（有序链表） ======================== */

/*
 * 【有序链表设计说明】
 *
 * 每个航班维护一条已订票客户链表，按客户姓名的字典序升序排列。
 *
 * 为何选择有序链表而非无序链表？
 *   (1) 输出客户名单时天然有序，无需额外排序操作
 *   (2) 插入操作虽然需要 O(n) 查找位置，但保证了数据的有序性
 *   (3) 课程设计要求展示有序链表的使用
 *
 * 为何选择链表而非数组？
 *   (1) 客户数量不确定，链表可以动态增长
 *   (2) 退票时需要删除节点，链表删除操作更灵活
 *   (3) 不需要随机访问，链表的顺序访问特性足够
 *
 * 有序链表的维护不变式：
 *   对于链表中任意相邻节点 A 和 B，始终满足 A.name <= B.name
 */

/*
 * insertCustomer - 在已订票客户有序链表中插入新客户
 *
 * 参数说明：
 *   head      - 有序链表头指针（可能为 NULL）
 *   name      - 新客户姓名
 *   count     - 订票数量
 *   seatStart - 起始座位号
 *
 * 返回值：
 *   新的链表头指针（可能因插入位置不同而改变头指针）
 *
 * 算法步骤：
 *   1. 创建新节点并填充数据
 *   2. 若链表为空或新客户姓名 < 头节点姓名，插入到头部
 *   3. 否则，从头遍历找到第一个 name > 新客户姓名的位置
 *   4. 将新节点插入到该位置的前面
 *
 * 时间复杂度：O(n)，n 为链表长度（需要查找插入位置）
 * 空间复杂度：O(1)（仅分配单个节点）
 */
CustomerNode *insertCustomer(CustomerNode *head, const char *name,
                             int count, int seatStart)
{
    CustomerNode *node = (CustomerNode *)malloc(sizeof(CustomerNode));
    if (!node) {
        printf("错误：内存分配失败！\n");
        return head;
    }
    strncpy(node->name, name, MAX_NAME_LEN - 1);
    node->name[MAX_NAME_LEN - 1] = '\0';
    node->ticketCount = count;
    node->seatStart = seatStart;
    node->next = NULL;

    /*--- 情况1：插入到链表头部 ---*/
    /* 适用条件：链表为空，或新客户姓名排在头节点之前 */
    if (!head || strcmp(name, head->name) < 0) {
        node->next = head;
        return node;  /* 新节点成为新的头指针 */
    }

    /*--- 情况2：插入到链表中间或尾部 ---*/
    /* 从头遍历，找到最后一个 name <= 新客户姓名的节点 */
    CustomerNode *cur = head;
    while (cur->next && strcmp(cur->next->name, name) < 0)
        cur = cur->next;

    /* 将新节点插入到 cur 之后 */
    node->next = cur->next;
    cur->next = node;
    return head;
}

/*
 * removeCustomer - 从已订票客户链表中删除指定客户
 *
 * 参数说明：
 *   head - 链表头指针
 *   name - 要删除的客户姓名
 *
 * 返回值：
 *   新的链表头指针（若删除的是头节点，头指针会改变）
 *
 * 算法步骤：
 *   1. 若链表为空，直接返回 NULL
 *   2. 若删除的是头节点，保存下一个节点，释放头节点，返回新头
 *   3. 否则，遍历链表找到目标节点的前驱节点
 *   4. 修改前驱节点的 next 指针，跳过目标节点
 *   5. 释放目标节点的内存
 *
 * 时间复杂度：O(n)，n 为链表长度
 */
CustomerNode *removeCustomer(CustomerNode *head, const char *name)
{
    if (!head) return NULL;

    /*--- 情况1：删除头节点 ---*/
    if (strcmp(head->name, name) == 0) {
        CustomerNode *tmp = head->next;
        free(head);
        return tmp;  /* 原来的第二个节点成为新头 */
    }

    /*--- 情况2：删除中间或尾部节点 ---*/
    /* 找到目标节点的前驱节点 cur */
    CustomerNode *cur = head;
    while (cur->next && strcmp(cur->next->name, name) != 0)
        cur = cur->next;

    /* 若找到了目标节点（cur->next 不为 NULL） */
    if (cur->next) {
        CustomerNode *tmp = cur->next;
        cur->next = tmp->next;  /* 跳过目标节点 */
        free(tmp);               /* 释放内存 */
    }

    return head;
}

/*
 * findCustomer - 在客户链表中查找指定客户
 *
 * 参数说明：
 *   head - 链表头指针
 *   name - 要查找的客户姓名
 *
 * 返回值：
 *   找到 - 返回该客户节点的指针
 *   未找到 - 返回 NULL
 *
 * 实现说明：
 *   线性遍历链表，逐一比较客户姓名。
 *   由于链表按姓名有序，理论上可以在发现 name < 目标时提前终止，
 *   但当前实现使用完整遍历以保持代码简洁。
 *
 * 时间复杂度：O(n)
 */
CustomerNode *findCustomer(CustomerNode *head, const char *name)
{
    CustomerNode *cur = head;
    while (cur) {
        if (strcmp(cur->name, name) == 0)
            return cur;
        cur = cur->next;
    }
    return NULL;
}

/*
 * freeCustomerList - 释放客户链表中的所有节点
 *
 * 参数说明：
 *   head - 链表头指针
 *
 * 功能说明：
 *   遍历链表并逐一释放每个节点的内存。
 *   在航班数据清理或程序退出时调用，防止内存泄漏。
 *   使用"保存下一个再释放当前"的经典模式。
 *
 * 时间复杂度：O(n)
 */
void freeCustomerList(CustomerNode *head)
{
    while (head) {
        CustomerNode *tmp = head;
        head = head->next;
        free(tmp);
    }
}

/* ======================== 航班顺序表操作 ======================== */

/*
 * 【顺序表设计说明】
 *
 * 航班信息存储在静态数组 flights[] 中，按航班号（flightNo）升序排列。
 *
 * 为何选择顺序表（数组）而非链表？
 *   (1) 航班数量相对固定且有限（最多50条），数组空间足够
 *   (2) 数组按下标访问，O(1) 随机访问性能优于链表
 *   (3) 顺序存储便于二分查找优化（当前使用线性查找，可扩展）
 *   (4) 内存连续，缓存友好
 *
 * 有序存储的优势：
 *   (1) 航班列表输出时天然有序
 *   (2) 为后续二分查找优化预留了基础
 *   (3) 插入时维护有序性，避免排序开销
 *
 * 不足与改进方向：
 *   (1) 插入/删除需要移动元素，时间复杂度 O(n)
 *   (2) 可考虑使用二分查找将查找优化为 O(log n)
 */

/*
 * findFlightIndex - 按航班号在顺序表中查找航班
 *
 * 参数说明：
 *   flightNo - 航班号字符串（如 "CA1001"）
 *
 * 返回值：
 *   找到 - 返回航班在 flights[] 数组中的下标（0 ~ flightCount-1）
 *   未找到 - 返回 -1
 *
 * 实现说明：
 *   当前采用线性查找，逐一遍历比较航班号。
 *   由于顺序表按航班号有序存储，理论上可用二分查找优化到 O(log n)，
 *   但航班数量较少（≤50），线性查找的性能差异可忽略。
 *
 * 时间复杂度：O(n)，n 为航班数量
 */
int findFlightIndex(const char *flightNo)
{
    int i;
    for (i = 0; i < flightCount; i++) {
        if (strcmp(flights[i].flightNo, flightNo) == 0)
            return i;
    }
    return -1;
}

/*
 * insertFlightSorted - 将航班信息按航班号有序插入顺序表
 *
 * 参数说明：
 *   f - 航班信息结构体（值传递，复制一份）
 *
 * 返回值：
 *   1 - 插入成功
 *   0 - 插入失败（表已满或航班号重复）
 *
 * 算法步骤：
 *   1. 检查顺序表是否已满（flightCount >= MAX_FLIGHTS）
 *   2. 检查航班号是否重复（调用 findFlightIndex）
 *   3. 从头遍历找到第一个 flightNo > 新航班号的位置 pos
 *   4. 将 pos 之后的所有元素后移一位（从尾部开始后移，避免覆盖）
 *   5. 将新航班放入 pos 位置
 *   6. 初始化该航班的客户链表和候补队列
 *   7. flightCount++
 *
 * 时间复杂度：O(n)（查找位置 + 移动元素）
 * 空间复杂度：O(1)（原地操作）
 */
int insertFlightSorted(Flight f)
{
    if (flightCount >= MAX_FLIGHTS) {
        printf("错误：航班数量已达上限(%d)！\n", MAX_FLIGHTS);
        return 0;
    }

    /*--- 检查航班号是否重复 ---*/
    if (findFlightIndex(f.flightNo) >= 0) {
        printf("错误：航班号 %s 已存在！\n", f.flightNo);
        return 0;
    }

    /*--- 查找有序插入位置 ---*/
    /* 找到第一个航班号大于新航班号的位置 */
    int pos = flightCount;  /* 默认插入到末尾 */
    int i;
    for (i = 0; i < flightCount; i++) {
        if (strcmp(f.flightNo, flights[i].flightNo) < 0) {
            pos = i;
            break;
        }
    }

    /*--- 元素后移（从尾部开始，避免覆盖） ---*/
    for (i = flightCount; i > pos; i--)
        flights[i] = flights[i - 1];

    /*--- 插入新航班 ---*/
    flights[pos] = f;
    flights[pos].customers = NULL;        /* 初始化客户链表为空 */
    initQueue(&flights[pos].waitQueue);   /* 初始化候补队列为空 */
    flightCount++;

    return 1;
}

/*
 * removeFlightAt - 从顺序表中删除指定位置的航班
 *
 * 参数说明：
 *   idx - 要删除的航班在 flights[] 数组中的下标
 *
 * 功能说明：
 *   1. 边界检查（idx 是否在有效范围内）
 *   2. 释放该航班的客户链表和候补队列的所有节点内存
 *   3. 将 idx 之后的元素前移一位，填补空位
 *   4. flightCount--
 *
 * 时间复杂度：O(n)（释放链表 + 移动元素）
 */
void removeFlightAt(int idx)
{
    if (idx < 0 || idx >= flightCount) return;

    /*--- 释放该航班关联的所有动态内存 ---*/
    freeCustomerList(flights[idx].customers);
    freeQueue(&flights[idx].waitQueue);

    /*--- 元素前移，填补空位 ---*/
    int i;
    for (i = idx; i < flightCount - 1; i++)
        flights[i] = flights[i + 1];

    flightCount--;
}

/* ======================== 核心业务功能 ======================== */

/*
 * 【文件持久化设计说明】
 *
 * 数据文件采用自定义的二进制格式存储，格式如下：
 *
 * ┌─────────────────────────────────────────────┐
 * │  flightCount (int)                           │  航班总数
 * ├─────────────────────────────────────────────┤
 * │  航班1基本信息                               │
 * │  ├── dest[30] (char array)                   │
 * │  ├── flightNo[12] (char array)               │
 * │  ├── planeNo[12] (char array)                │
 * │  ├── weekday (int)                           │
 * │  ├── capacity (int)                          │
 * │  └── remaining (int)                         │
 * │  custCount (int)                             │  客户数量
 * │  客户1数据 {name[20], ticketCount, seatStart}│
 * │  客户2数据 {...}                             │
 * │  waitCount (int)                             │  候补数量
 * │  候补1数据 {name[20], ticketCount}           │
 * │  候补2数据 {...}                             │
 * ├─────────────────────────────────────────────┤
 * │  航班2信息 ...                               │
 * ├─────────────────────────────────────────────┤
 * │  ...                                         │
 * └─────────────────────────────────────────────┘
 *
 * 选择二进制而非文本格式的原因：
 *   (1) 二进制读写更高效，无需格式转换
 *   (2) 数据量小，二进制文件体积更紧凑
 *   (3) 字符串字段使用固定长度，简化读写逻辑
 */

/*
 * loadFlights - 从文件加载航班数据
 *
 * 功能说明：
 *   程序启动时调用，从 DATA_FILE 读取所有航班信息。
 *   包括航班基本信息、已订票客户链表、等候替补队列。
 *
 * 算法步骤：
 *   1. 以二进制只读模式打开文件
 *   2. 读取航班总数 flightCount
 *   3. 循环读取每条航班：
 *      a. 读取航班基本信息（终点站、航班号、飞机号等）
 *      b. 读取客户数量，逐个读取客户数据并重建有序链表
 *      c. 读取候补数量，逐个读取候补数据并重建队列
 *   4. 关闭文件
 *
 * 容错设计：
 *   - 文件不存在时给出提示，从空白数据开始（首次运行场景）
 *   - 任何 fread 失败都提前终止加载，避免读取脏数据
 */
void loadFlights(void)
{
    FILE *fp = fopen(DATA_FILE, "rb");
    if (!fp) {
        printf("提示：未找到数据文件，将从空白数据开始。\n");
        return;
    }

    /*--- 读取航班总数 ---*/
    int count = 0;
    if (fread(&count, sizeof(int), 1, fp) != 1) {
        fclose(fp);
        return;
    }

    /*--- 逐条读取航班信息 ---*/
    int i;
    for (i = 0; i < count && i < MAX_FLIGHTS; i++) {
        Flight f;
        memset(&f, 0, sizeof(Flight));

        /* 读取航班基本信息，任一字段读取失败则终止加载 */
        if (fread(f.dest,      sizeof(char), MAX_DEST_LEN,  fp) != MAX_DEST_LEN  ||
            fread(f.flightNo,  sizeof(char), MAX_FLIGHT_NO, fp) != MAX_FLIGHT_NO ||
            fread(f.planeNo,   sizeof(char), MAX_PLANE_NO,  fp) != MAX_PLANE_NO  ||
            fread(&f.weekday,  sizeof(int),  1, fp) != 1 ||
            fread(&f.capacity, sizeof(int),  1, fp) != 1 ||
            fread(&f.remaining,sizeof(int),  1, fp) != 1) {
            break;
        }

        /* 初始化客户链表和候补队列 */
        f.customers = NULL;
        initQueue(&f.waitQueue);

        /*--- 重建已订票客户有序链表 ---*/
        int custCount = 0;
        if (fread(&custCount, sizeof(int), 1, fp) != 1) break;
        int j;
        for (j = 0; j < custCount; j++) {
            char name[MAX_NAME_LEN];
            int cnt, seat;
            if (fread(name, sizeof(char), MAX_NAME_LEN, fp) != MAX_NAME_LEN ||
                fread(&cnt, sizeof(int), 1, fp) != 1 ||
                fread(&seat, sizeof(int), 1, fp) != 1) {
                break;
            }
            f.customers = insertCustomer(f.customers, name, cnt, seat);
        }

        /*--- 重建等候替补队列 ---*/
        int waitCount = 0;
        if (fread(&waitCount, sizeof(int), 1, fp) != 1) break;
        for (j = 0; j < waitCount; j++) {
            char name[MAX_NAME_LEN];
            int cnt;
            if (fread(name, sizeof(char), MAX_NAME_LEN, fp) != MAX_NAME_LEN ||
                fread(&cnt, sizeof(int), 1, fp) != 1) {
                break;
            }
            enqueue(&f.waitQueue, name, cnt);
        }

        flights[flightCount++] = f;
    }

    fclose(fp);
    printf("成功加载 %d 条航班数据。\n", flightCount);
}

/*
 * saveFlights - 将航班数据保存到文件
 *
 * 功能说明：
 *   将所有航班信息、已订票客户链表、等候队列序列化写入 DATA_FILE。
 *   在录入航班、订票成功、退票成功、退出程序等关键操作后自动调用。
 *
 * 算法步骤：
 *   1. 以二进制写模式打开文件（覆盖已有内容）
 *   2. 写入航班总数 flightCount
 *   3. 循环写入每条航班：
 *      a. 写入航班基本信息
 *      b. 遍历客户链表，先计数再逐个写入
 *      c. 遍历候补队列，先计数再逐个写入
 *   4. 关闭文件
 *
 * 注意事项：
 *   - 使用 "wb" 模式，每次保存都是全量写入（非增量）
 *   - 客户链表和队列需要先遍历计数，再写入数量，最后逐个写入数据
 */
void saveFlights(void)
{
    FILE *fp = fopen(DATA_FILE, "wb");
    if (!fp) {
        printf("错误：无法打开文件进行保存！\n");
        return;
    }

    /*--- 写入航班总数 ---*/
    fwrite(&flightCount, sizeof(int), 1, fp);

    int i;
    for (i = 0; i < flightCount; i++) {
        Flight *f = &flights[i];

        /*--- 写入航班基本信息 ---*/
        fwrite(f->dest,      sizeof(char), MAX_DEST_LEN,  fp);
        fwrite(f->flightNo,  sizeof(char), MAX_FLIGHT_NO, fp);
        fwrite(f->planeNo,   sizeof(char), MAX_PLANE_NO,  fp);
        fwrite(&f->weekday,  sizeof(int),  1, fp);
        fwrite(&f->capacity, sizeof(int),  1, fp);
        fwrite(&f->remaining,sizeof(int),  1, fp);

        /*--- 写入已订票客户链表 ---*/
        /* 第一遍遍历：统计客户数量 */
        int custCount = 0;
        CustomerNode *c = f->customers;
        while (c) { custCount++; c = c->next; }
        fwrite(&custCount, sizeof(int), 1, fp);

        /* 第二遍遍历：逐个写入客户数据 */
        c = f->customers;
        while (c) {
            fwrite(c->name,         sizeof(char), MAX_NAME_LEN, fp);
            fwrite(&c->ticketCount, sizeof(int),  1, fp);
            fwrite(&c->seatStart,   sizeof(int),  1, fp);
            c = c->next;
        }

        /*--- 写入等候替补队列 ---*/
        /* 第一遍遍历：统计候补数量 */
        int waitCount = 0;
        WaitNode *w = f->waitQueue.front;
        while (w) { waitCount++; w = w->next; }
        fwrite(&waitCount, sizeof(int), 1, fp);

        /* 第二遍遍历：逐个写入候补数据 */
        w = f->waitQueue.front;
        while (w) {
            fwrite(w->name,         sizeof(char), MAX_NAME_LEN, fp);
            fwrite(&w->ticketCount, sizeof(int),  1, fp);
            w = w->next;
        }
    }

    fclose(fp);
}

/*
 * inputFlight - 录入航班信息
 *
 * 功能说明：
 *   从终端读取一条新的航班信息，经过数据验证后插入到航线顺序表中。
 *   插入成功后自动保存到文件。
 *
 * 输入项：
 *   - 终点站名  ：字符串，如"上海"
 *   - 航班号    ：字符串，如"CA1001"（系统内唯一）
 *   - 飞机号    ：字符串，如"B2301"
 *   - 飞行周日  ：1-7 或 中文/英文星期名
 *   - 乘员定额  ：正整数
 *   - 余票量    ：0 ~ capacity 之间的整数
 *
 * 数据验证规则：
 *   - 航班号不能重复
 *   - 星期必须在 1-7 范围内
 *   - 乘员定额必须大于 0
 *   - 余票量必须在 [0, capacity] 范围内
 */
void inputFlight(void)
{
    if (flightCount >= MAX_FLIGHTS) {
        printf("错误：航班数量已达上限！\n");
        return;
    }

    Flight f;
    memset(&f, 0, sizeof(Flight));

    printf("\n===== 录入航班信息 =====\n");

    printf("请输入终点站名：");
    scanf("%19s", f.dest);

    printf("请输入航班号：");
    scanf("%11s", f.flightNo);

    printf("请输入飞机号：");
    scanf("%11s", f.planeNo);

    printf("请输入飞行周日（1-7，或输入周一~周日）：");
    char dayStr[20];
    scanf("%19s", dayStr);
    f.weekday = getWeekday(dayStr);
    if (f.weekday < 1 || f.weekday > 7) {
        printf("错误：无效的星期输入！\n");
        return;
    }

    printf("请输入乘员定额：");
    scanf("%d", &f.capacity);
    if (f.capacity <= 0) {
        printf("错误：乘员定额必须大于0！\n");
        return;
    }

    printf("请输入余票量：");
    scanf("%d", &f.remaining);
    if (f.remaining < 0 || f.remaining > f.capacity) {
        printf("错误：余票量无效！\n");
        return;
    }

    /*--- 插入到有序顺序表 ---*/
    if (insertFlightSorted(f)) {
        printf("航班 %s 录入成功！\n", f.flightNo);
        saveFlights();  /* 录入成功后立即保存 */
    }
}

/*
 * queryRoute - 查询航线信息
 *
 * 功能说明：
 *   根据终点站名查询并输出所有到达该站的航班信息。
 *   支持多个航班到达同一终点站的场景。
 *
 * 输出内容：
 *   - 航班号、飞机号、飞行周日
 *   - 余票额、乘员定额
 *
 * 时间复杂度：O(n)，需要遍历所有航班进行匹配
 */
void queryRoute(void)
{
    char dest[MAX_DEST_LEN];
    printf("\n===== 查询航线 =====\n");
    printf("请输入终点站名：");
    scanf("%29s", dest);

    int found = 0;
    int i;
    for (i = 0; i < flightCount; i++) {
        if (strcmp(flights[i].dest, dest) == 0) {
            printf("\n  航班号：%-10s  飞机号：%-10s  飞行日：%s\n",
                   flights[i].flightNo, flights[i].planeNo,
                   weekdayName(flights[i].weekday));
            printf("  余票额：%-5d  乘员定额：%-5d\n",
                   flights[i].remaining, flights[i].capacity);
            found = 1;
        }
    }

    if (!found) {
        printf("未找到终点站为 \"%s\" 的航班。\n", dest);
    }
}

/*
 * bookTicket - 客票预订
 *
 * 功能说明：
 *   根据航班号和订票数量进行订票操作，是系统的核心业务功能。
 *
 * 业务流程：
 *   ┌─────────────────────────────────────────────────────┐
 *   │  1. 输入航班号 → 查找航班                            │
 *   │  2. 输入客户姓名 → 检查是否重复订票                  │
 *   │  3. 输入订票数量 → 数据验证                          │
 *   │  4. 判断余票情况：                                    │
 *   │     ├── 余票充足 → 分配座位号，订票成功              │
 *   │     ├── 余票不足 → 询问是否加入候补队列              │
 *   │     └── 已满员   → 询问是否加入候补队列              │
 *   └─────────────────────────────────────────────────────┘
 *
 * 座位号分配规则：
 *   座位号 = capacity - remaining + 1 开始连续分配
 *   例如：capacity=5, remaining=3 → 新客户座位号从 3 开始
 *
 * 候补排队规则：
 *   使用 FIFO 队列，先到先服务，退票时自动从队头开始处理
 */
void bookTicket(void)
{
    char flightNo[MAX_FLIGHT_NO];
    char name[MAX_NAME_LEN];
    int count;

    printf("\n===== 客票预订 =====\n");
    printf("请输入航班号：");
    scanf("%11s", flightNo);

    /*--- 步骤1：查找航班 ---*/
    int idx = findFlightIndex(flightNo);
    if (idx < 0) {
        printf("错误：未找到航班号 %s！\n", flightNo);
        return;
    }

    /*--- 步骤2：输入客户信息并检查重复 ---*/
    printf("请输入客户姓名：");
    scanf("%19s", name);

    if (findCustomer(flights[idx].customers, name)) {
        printf("提示：该客户已在此航班订票，无需重复订票。\n");
        return;
    }

    /*--- 步骤3：输入订票数量 ---*/
    printf("请输入订票数量：");
    scanf("%d", &count);
    if (count <= 0) {
        printf("错误：订票数量必须大于0！\n");
        return;
    }

    Flight *f = &flights[idx];

    /*--- 步骤4：根据余票情况处理订票 ---*/

    if (f->remaining >= count) {
        /*
         * 情况A：余票充足
         * 直接分配座位号，更新余票量，将客户插入有序链表
         */
        int seatStart = f->capacity - f->remaining + 1;
        f->remaining -= count;
        f->customers = insertCustomer(f->customers, name, count, seatStart);

        printf("\n** 订票成功！ **\n");
        printf("客户：%s\n", name);
        printf("航班：%s（%s → %s）\n", f->flightNo, f->planeNo, f->dest);
        printf("订票数：%d 张\n", count);
        printf("座位号：%d ~ %d\n", seatStart, seatStart + count - 1);
        saveFlights();

    } else if (f->remaining > 0 && count > f->remaining) {
        /*
         * 情况B：余票不足但不为零
         * 提示用户余票不足，询问是否加入候补队列
         */
        printf("余票不足！当前余票 %d 张，您需要 %d 张。\n",
               f->remaining, count);
        printf("是否加入等候替补队列？(y/n): ");
        char ch;
        scanf(" %c", &ch);
        if (ch == 'y' || ch == 'Y') {
            enqueue(&f->waitQueue, name, count);
            /* 计算排队位置（遍历队列找到该客户的位置） */
            int pos = 0;
            WaitNode *w = f->waitQueue.front;
            while (w) {
                pos++;
                if (strcmp(w->name, name) == 0) break;
                w = w->next;
            }
            printf("已加入等候替补队列，排队位置：%d\n", pos);
            saveFlights();
        } else {
            printf("已取消订票。\n");
        }

    } else {
        /*
         * 情况C：已满员（remaining == 0）
         * 提示用户航班已满，询问是否加入候补队列
         */
        printf("抱歉，航班 %s 已满员！\n", f->flightNo);
        printf("是否加入等候替补队列？(y/n): ");
        char ch;
        scanf(" %c", &ch);
        if (ch == 'y' || ch == 'Y') {
            enqueue(&f->waitQueue, name, count);
            int pos = 0;
            WaitNode *w = f->waitQueue.front;
            while (w) {
                pos++;
                if (strcmp(w->name, name) == 0) break;
                w = w->next;
            }
            printf("已加入等候替补队列，排队位置：%d\n", pos);
            saveFlights();
        } else {
            printf("已取消订票。\n");
        }
    }
}

/*
 * refundTicket - 退票处理
 *
 * 功能说明：
 *   根据航班号和客户姓名办理退票，退票后自动处理候补队列。
 *   这是系统中最复杂的业务功能，涉及多个数据结构的联动操作。
 *
 * 业务流程：
 *   ┌─────────────────────────────────────────────────────────────┐
 *   │  1. 输入航班号和客户姓名                                    │
 *   │  2. 查找航班和客户，验证订票记录                            │
 *   │  3. 退票：增加余票量，从客户链表中删除该客户               │
 *   │  4. 自动处理候补队列（循环直到队列空或余票用完）：         │
 *   │     ├── 余票 >= 队头客户所需票数                            │
 *   │     │   → 直接为候补客户办理订票，出队                      │
 *   │     └── 0 < 余票 < 队头客户所需票数                        │
 *   │         → 询问是否接受部分订票                              │
 *   │           ├── 接受 → 部分订票，出队                        │
 *   │           └── 拒绝 → 将该客户移到队尾，等待下次机会        │
 *   │  5. 保存数据到文件                                          │
 *   └─────────────────────────────────────────────────────────────┘
 *
 * 设计亮点：
 *   退票后自动处理候补队列，体现了系统的智能化。
 *   候补客户可以选择接受部分订票或保留下次机会，增强了用户体验。
 *
 * 注意事项：
 *   删除客户节点前必须先保存客户信息（票数、座位号），
 *   否则释放节点后再访问会导致悬空指针（Use After Free）。
 */
void refundTicket(void)
{
    char flightNo[MAX_FLIGHT_NO];
    char name[MAX_NAME_LEN];

    printf("\n===== 退票处理 =====\n");
    printf("请输入航班号：");
    scanf("%11s", flightNo);

    /*--- 步骤1：查找航班 ---*/
    int idx = findFlightIndex(flightNo);
    if (idx < 0) {
        printf("错误：未找到航班号 %s！\n", flightNo);
        return;
    }

    /*--- 步骤2：查找客户 ---*/
    printf("请输入客户姓名：");
    scanf("%19s", name);

    Flight *f = &flights[idx];
    CustomerNode *cust = findCustomer(f->customers, name);
    if (!cust) {
        printf("错误：该客户未在航班 %s 上订票！\n", flightNo);
        return;
    }

    /*--- 步骤3：执行退票 ---*/
    /* 先保存客户信息，再删除节点（避免 Use After Free） */
    int refundCount = cust->ticketCount;
    int refundSeat  = cust->seatStart;
    f->remaining += refundCount;                          /* 恢复余票 */
    f->customers = removeCustomer(f->customers, name);    /* 删除客户节点 */

    printf("\n** 退票成功！ **\n");
    printf("客户：%s，退票 %d 张，座位号 %d ~ %d\n",
           name, refundCount, refundSeat,
           refundSeat + refundCount - 1);
    printf("航班 %s 当前余票：%d 张\n", f->flightNo, f->remaining);

    /*--- 步骤4：自动处理候补队列 ---*/
    /*
     * 循环处理逻辑：
     * 每次退票释放的座位可能满足多个候补客户的需求，
     * 因此需要循环处理直到：(1) 候补队列为空 或 (2) 余票用完
     */
    while (!isQueueEmpty(&f->waitQueue) && f->remaining > 0) {
        WaitNode *head = f->waitQueue.front;

        if (f->remaining >= head->ticketCount) {
            /*
             * 情况A：余票充足，直接为候补客户办理订票
             * 出队 → 分配座位 → 更新余票 → 插入客户链表
             */
            char wName[MAX_NAME_LEN];
            int wCount;
            dequeue(&f->waitQueue, wName, &wCount);

            int seatStart = f->capacity - f->remaining + 1;
            f->remaining -= wCount;
            f->customers = insertCustomer(f->customers, wName,
                                          wCount, seatStart);

            printf("\n>> 候补客户 %s 自动订票成功！\n", wName);
            printf("   订票数：%d 张，座位号：%d ~ %d\n",
                   wCount, seatStart, seatStart + wCount - 1);
        } else {
            /*
             * 情况B：余票不足，询问候补客户是否接受部分订票
             * 用户可以选择：
             *   (1) 接受 - 用剩余票数完成订票
             *   (2) 拒绝 - 将该客户移到队尾，保留下次机会
             */
            printf("\n候补客户 %s 需要 %d 张票，当前余票 %d 张。",
                   head->name, head->ticketCount, f->remaining);
            printf("\n是否接受部分订票（%d 张）？(y/n): ", f->remaining);
            char ch;
            scanf(" %c", &ch);
            if (ch == 'y' || ch == 'Y') {
                char wName[MAX_NAME_LEN];
                int wCount;
                dequeue(&f->waitQueue, wName, &wCount);

                int seatStart = f->capacity - f->remaining + 1;
                int bookCount = f->remaining;  /* 实际订票数 = 当前余票 */
                f->remaining = 0;
                f->customers = insertCustomer(f->customers, wName,
                                              bookCount, seatStart);

                printf("客户 %s 部分订票成功，订票 %d 张，座位号 %d ~ %d\n",
                       wName, bookCount, seatStart,
                       seatStart + bookCount - 1);
            } else {
                printf("客户 %s 放弃本次候补，保留下次机会。\n", head->name);
                /* 将拒绝的客户移到队尾（出队再入队） */
                char wName[MAX_NAME_LEN];
                int wCount;
                dequeue(&f->waitQueue, wName, &wCount);
                enqueue(&f->waitQueue, wName, wCount);
            }
            break;  /* 余票不足以满足队头，终止处理 */
        }
    }

    saveFlights();  /* 退票处理完成后保存数据 */
}

/*
 * showAllFlights - 显示所有航班信息
 *
 * 功能说明：
 *   遍历顺序表，以表格形式输出所有航班的详细信息。
 *   包括：航班号、飞机号、终点站、飞行日、定额、余票。
 */
void showAllFlights(void)
{
    printf("\n===== 所有航班信息 =====\n");
    if (flightCount == 0) {
        printf("暂无航班数据。\n");
        return;
    }

    printf("%-10s %-10s %-10s %-6s %-6s %-6s\n",
           "航班号", "飞机号", "终点站", "飞行日", "定额", "余票");
    printf("--------------------------------------------------------\n");

    int i;
    for (i = 0; i < flightCount; i++) {
        printf("%-10s %-10s %-10s %-6s %-6d %-6d\n",
               flights[i].flightNo,
               flights[i].planeNo,
               flights[i].dest,
               weekdayName(flights[i].weekday),
               flights[i].capacity,
               flights[i].remaining);
    }
}

/*
 * showCustomers - 显示指定航班的已订票客户名单
 *
 * 参数说明：
 *   idx - 航班在 flights[] 数组中的下标
 *
 * 功能说明：
 *   遍历该航班的客户有序链表，输出所有已订票客户的
 *   姓名、票数和起始座位号。由于链表按姓名有序，输出天然排序。
 */
void showCustomers(int idx)
{
    if (idx < 0 || idx >= flightCount) {
        printf("错误：无效的航班索引！\n");
        return;
    }

    Flight *f = &flights[idx];
    printf("\n===== 航班 %s 已订票客户名单 =====\n", f->flightNo);

    CustomerNode *c = f->customers;
    if (!c) {
        printf("暂无已订票客户。\n");
        return;
    }

    printf("%-15s %-8s %-15s\n", "姓名", "票数", "座位号");
    printf("-----------------------------------\n");
    while (c) {
        printf("%-15s %-8d %-15d\n",
               c->name, c->ticketCount, c->seatStart);
        c = c->next;
    }
}

/*
 * loadTestData - 加载测试数据
 *
 * 功能说明：
 *   预置一组测试数据，用于快速验证系统各项功能。
 *   包含5条航班、5位已订票客户、1个等候替补队列。
 *
 * 测试数据设计：
 *   - 航班1（CA1001）：北京→上海，5座余3，已有2位客户
 *   - 航班2（CZ2002）：北京→广州，4座余0（满员），已有2位客户 + 1位候补
 *   - 航班3（MU3003）：上海→深圳，6座余6（空航班）
 *   - 航班4（HU4004）：广州→成都，3座余1，已有1位客户
 *   - 航班5（CA5005）：深圳→北京，4座余4（空航班）
 *
 * 覆盖场景：
 *   - 正常订票、满员候补、退票后自动处理候补
 *   - 有空航班、满员航班、部分售出航班
 */
void loadTestData(void)
{
    /*--- 清空现有数据，释放所有动态内存 ---*/
    int i;
    for (i = 0; i < flightCount; i++) {
        freeCustomerList(flights[i].customers);
        freeQueue(&flights[i].waitQueue);
    }
    flightCount = 0;

    /*--- 航班1：北京 → 上海（5座，余3，已有2位客户） ---*/
    Flight f1;
    memset(&f1, 0, sizeof(Flight));
    strcpy(f1.dest, "上海");
    strcpy(f1.flightNo, "CA1001");
    strcpy(f1.planeNo, "B2301");
    f1.weekday = 1;       /* 周一 */
    f1.capacity = 5;
    f1.remaining = 3;
    insertFlightSorted(f1);
    /* 插入已订票客户（使用 findFlightIndex 避免硬编码下标） */
    i = findFlightIndex("CA1001");
    flights[i].customers = insertCustomer(flights[i].customers, "张三", 1, 1);
    flights[i].customers = insertCustomer(flights[i].customers, "李四", 1, 2);

    /*--- 航班2：北京 → 广州（4座，满员，2位客户 + 1位候补） ---*/
    Flight f2;
    memset(&f2, 0, sizeof(Flight));
    strcpy(f2.dest, "广州");
    strcpy(f2.flightNo, "CZ2002");
    strcpy(f2.planeNo, "B5601");
    f2.weekday = 3;       /* 周三 */
    f2.capacity = 4;
    f2.remaining = 0;     /* 满员 */
    insertFlightSorted(f2);
    i = findFlightIndex("CZ2002");
    flights[i].customers = insertCustomer(flights[i].customers, "王五", 2, 1);
    flights[i].customers = insertCustomer(flights[i].customers, "赵六", 2, 3);
    /* 候补队列：孙七需要1张票 */
    enqueue(&flights[i].waitQueue, "孙七", 1);

    /*--- 航班3：上海 → 深圳（6座，全空） ---*/
    Flight f3;
    memset(&f3, 0, sizeof(Flight));
    strcpy(f3.dest, "深圳");
    strcpy(f3.flightNo, "MU3003");
    strcpy(f3.planeNo, "A1201");
    f3.weekday = 5;       /* 周五 */
    f3.capacity = 6;
    f3.remaining = 6;     /* 全空 */
    insertFlightSorted(f3);

    /*--- 航班4：广州 → 成都（3座，余1，已有1位客户） ---*/
    Flight f4;
    memset(&f4, 0, sizeof(Flight));
    strcpy(f4.dest, "成都");
    strcpy(f4.flightNo, "HU4004");
    strcpy(f4.planeNo, "B7801");
    f4.weekday = 7;       /* 周日 */
    f4.capacity = 3;
    f4.remaining = 1;
    insertFlightSorted(f4);
    i = findFlightIndex("HU4004");
    flights[i].customers = insertCustomer(flights[i].customers, "周八", 2, 1);

    /*--- 航班5：深圳 → 北京（4座，全空） ---*/
    Flight f5;
    memset(&f5, 0, sizeof(Flight));
    strcpy(f5.dest, "北京");
    strcpy(f5.flightNo, "CA5005");
    strcpy(f5.planeNo, "B9901");
    f5.weekday = 2;       /* 周二 */
    f5.capacity = 4;
    f5.remaining = 4;     /* 全空 */
    insertFlightSorted(f5);

    /*--- 输出测试数据摘要 ---*/
    printf("\n已加载测试数据：\n");
    printf("  - 5条航班信息\n");
    printf("  - 5位已订票客户\n");
    printf("  - 1个等候替补队列\n");
    showAllFlights();

    saveFlights();  /* 保存到文件 */
}

/* ======================== 菜单界面 ======================== */

/*
 * showMenu - 显示系统主菜单
 *
 * 功能说明：
 *   使用 Unicode 制表符绘制精美的菜单边框，
 *   展示系统名称和所有功能选项。
 *
 * 菜单选项：
 *   1. 录入航班信息
 *   2. 查询航线
 *   3. 客票预订
 *   4. 退票处理
 *   5. 查看所有航班
 *   6. 查看航班客户名单
 *   7. 加载测试数据
 *   0. 退出系统
 */
void showMenu(void)
{
    printf("\n");
    printf("╔══════════════════════════════════════════╗\n");
    printf("║       航空客运订票系统 v1.0              ║\n");
    printf("╠══════════════════════════════════════════╣\n");
    printf("║  1. 录入航班信息                         ║\n");
    printf("║  2. 查询航线                             ║\n");
    printf("║  3. 客票预订                             ║\n");
    printf("║  4. 退票处理                             ║\n");
    printf("║  5. 查看所有航班                         ║\n");
    printf("║  6. 查看航班客户名单                     ║\n");
    printf("║  7. 加载测试数据                         ║\n");
    printf("║  0. 退出系统                             ║\n");
    printf("╚══════════════════════════════════════════╝\n");
    printf("请选择功能（0-7）：");
}

/* ======================== 主函数 ======================== */

/*
 * main - 程序主入口
 *
 * 功能概述：
 *   航空客运订票系统的主控制流程。
 *   负责系统初始化、菜单循环、功能分发和数据保存。
 *
 * 主流程：
 *   ┌─────────────────────────────────────────────┐
 *   │  1. 显示系统欢迎信息                        │
 *   │  2. 尝试从文件加载已保存的航班数据          │
 *   │  3. 进入主菜单循环：                        │
 *   │     a. 显示菜单选项                         │
 *   │     b. 读取用户选择                         │
 *   │     c. 根据选择分发到对应功能函数           │
 *   │     d. 选择0时保存数据并退出                │
 *   └─────────────────────────────────────────────┘
 *
 * 输入处理：
 *   - 使用 scanf 读取菜单选择
 *   - 输入非数字时清空缓冲区并提示重新输入
 *   - 无效选项给出提示后重新显示菜单
 *
 * 数据持久化：
 *   - 程序启动时自动加载已保存的数据
 *   - 关键操作（录入、订票、退票）后自动保存
 *   - 退出程序时保存数据
 */
int main(void)
{
    /*--- 系统欢迎信息 ---*/
    printf("======================================\n");
    printf("    航空客运订票系统\n");
    printf("    学生：惠俊卓  学号：424123888888\n");
    printf("======================================\n");

    /*--- 初始化：加载已保存的数据 ---*/
    loadFlights();

    /*--- 主菜单循环 ---*/
    int choice;
    while (1) {
        showMenu();
        if (scanf("%d", &choice) != 1) {
            clearInput();
            printf("输入无效，请输入数字！\n");
            continue;
        }

        switch (choice) {
        case 1:
            inputFlight();      /* 录入航班信息 */
            break;
        case 2:
            queryRoute();       /* 查询航线 */
            break;
        case 3:
            bookTicket();       /* 客票预订 */
            break;
        case 4:
            refundTicket();     /* 退票处理 */
            break;
        case 5:
            showAllFlights();   /* 查看所有航班 */
            break;
        case 6: {
            /* 查看指定航班的客户名单 */
            char fno[MAX_FLIGHT_NO];
            printf("请输入航班号：");
            scanf("%11s", fno);
            int idx = findFlightIndex(fno);
            if (idx < 0)
                printf("错误：未找到航班号 %s！\n", fno);
            else
                showCustomers(idx);
            break;
        }
        case 7:
            loadTestData();     /* 加载测试数据 */
            break;
        case 0:
            /* 退出前保存数据 */
            saveFlights();
            printf("数据已保存，感谢使用，再见！\n");
            return 0;
        default:
            printf("无效选择，请重新输入！\n");
        }
    }

    return 0;  /* 理论上不会执行到这里 */
}
