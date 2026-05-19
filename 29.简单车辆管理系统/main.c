/**
 * @file main.c
 * @brief 简单车辆管理系统 —— 基于单链表的车辆信息管理终端应用
 *
 * ============================================================================
 * 项目名称：简单车辆管理系统 (Simple Vehicle Management System)
 * 功能概述：为某运输公司提供车辆信息的全生命周期管理，包括：
 *           - 车辆信息的增删查与列表展示
 *           - 按类型分类统计（里程、资产、驾驶员）
 *           - 按驾驶员姓名查询所驾车辆
 *           - 按类型批量添加 / 删除车辆
 *           - 基于文本文件的数据持久化
 *           - 登录认证机制（用户名 + 密码，3次重试）
 *
 * 技术栈  ：C99 / 单链表 / 文件I/O / 标准库
 * 编译方式：gcc -std=c99 -Wall -Wextra -Wpedantic -o main main.c
 * 运行环境：任意支持C99的POSIX / Windows终端
 *
 * @author      惠俊卓
 * @version 2.0
 * @date    2026-05-14
 *
 * 版本历史：
 *   v1.0  初始版本，实现基本CRUD与文件存储
 *   v2.0  增加专业注释、完善错误处理、优化代码结构
 *           - 文件头规范化（Doxygen风格）
 *           - 所有函数增加完整文档注释
 *           - 关键算法段落增加设计说明
 *           - 确保 -Wpedantic 零警告
 * ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ============================================================================
 *  第一部分：常量与宏定义
 *
 *  设计说明：
 *    - MAX_STR 统一控制所有字符串缓冲区大小，便于全局调整
 *    - DATA_FILE 采用纯文本 + 竖线分隔格式，兼顾可读性与解析简洁性
 *    - MAX_TYPES / MAX_DRIVERS 为分类统计模块的静态数组上限，
 *      避免动态内存管理的复杂性，适合课程设计规模
 * ============================================================================ */

#define MAX_STR       64              /**< 字符串字段统一最大长度（含 '\0'） */
#define DATA_FILE     "vehicles.dat"  /**< 持久化数据文件名（纯文本格式）   */
#define MAX_TYPES     20              /**< 分类统计：最大车辆类型数         */
#define MAX_DRIVERS   50              /**< 分类统计：每类型最大驾驶员数     */

/* ============================================================================
 *  第二部分：核心数据结构
 *
 *  设计思路：
 *    采用"单链表 + 结构体"的经典组合。每辆车对应一个 Vehicle 节点，
 *    通过 next 指针串联成链表。选择链表而非数组的理由：
 *      1. 车辆数量不确定，链表可按需动态增长，无预分配浪费
 *      2. 插入/删除操作只需调整指针，无需移动大量元素
 *      3. 节点内存独立分配，无碎片化问题
 *      4. 符合课程设计对链表操作的练习要求
 *
 *    TypeStat 辅助结构用于分类统计，采用静态数组 + 去重计数的方式，
 *    避免引入哈希表等额外复杂度。
 * ============================================================================ */

/**
 * @brief 车辆信息节点（单链表）
 *
 * 每个节点存储一辆车的完整信息。链表通过 g_head 全局指针维护，
 * 支持尾部插入（append_vehicle）和任意位置删除（delete_vehicle /
 * delete_by_type）。
 *
 * 内存管理策略：
 *   - 分配：malloc（create_vehicle 函数中）
 *   - 释放：free（delete_vehicle / free_list 函数中）
 *   - 无内存池，适合中小规模数据
 */
typedef struct Vehicle {
    char  id[MAX_STR];            /**< 车辆编号（格式：V001, V002, ...） */
    char  plate[MAX_STR];         /**< 车牌号（如：京A-10001）          */
    char  type[MAX_STR];          /**< 车辆类型（如：重型卡车、冷藏车） */
    char  driver[MAX_STR];        /**< 驾驶员姓名                       */
    float mileage;                /**< 累积行驶里程（单位：万公里）     */
    float value;                  /**< 资产价值（单位：万元）           */
    struct Vehicle *next;         /**< 指向链表下一个节点               */
} Vehicle;

/**
 * @brief 车辆类型统计信息（辅助结构）
 *
 * 用于分类统计功能。对同一类型的车辆聚合计算：
 *   - 总里程、总价值、车辆数量
 *   - 去重后的驾驶员列表及数量
 *
 * 驾驶员去重采用线性扫描 drivers[] 数组（driver_exists），
 * 时间复杂度 O(d)，d 为该类型驾驶员数。因规模较小（MAX_DRIVERS=50），
 * 无需更复杂的数据结构。
 */
typedef struct {
    char  type[MAX_STR];              /**< 类型名称                       */
    float total_mileage;              /**< 该类型累积里程总和             */
    float total_value;                /**< 该类型资产价值总和             */
    int   vehicle_count;              /**< 该类型车辆数量                 */
    int   driver_count;               /**< 该类型去重后驾驶员数量         */
    char  drivers[MAX_DRIVERS][MAX_STR]; /**< 驾驶员姓名列表（用于去重）  */
    int   driver_num;                 /**< drivers[] 数组实际使用长度     */
} TypeStat;

/* ============================================================================
 *  第三部分：全局变量
 *
 *  g_head 是整个系统的数据核心——单链表头指针。
 *  所有链表操作（增删查改）均通过此指针进行。
 *  程序退出前调用 free_list() 释放全部节点。
 * ============================================================================ */

static Vehicle *g_head = NULL;    /**< 链表头指针，NULL 表示空链表 */

/* ============================================================================
 *  第四部分：工具函数
 *
 *  提供终端 I/O 的基础辅助功能，包括：
 *    - 输入缓冲区清理（防止 scanf 残留影响后续 fgets）
 *    - 格式化输出（分隔线、居中标题）
 *    - 安全的行读取（自动去除换行符）
 * ============================================================================ */

/**
 * @brief 清除标准输入缓冲区中的残留字符
 *
 * 使用场景：在 scanf 之后调用，防止换行符或其他残留字符
 *           被后续的 fgets/safe_gets 误读。
 *
 * 算法：逐字符读取直到遇到换行符或 EOF。
 *
 * @note 这是处理 C 语言混合使用 scanf + fgets 的标准技巧。
 */
static void clear_input_buffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
        /* 持续消费缓冲区字符，无需处理 */
    }
}

/**
 * @brief 打印指定字符重复 len 次的分隔线
 *
 * @param ch   分隔字符（如 '-', '=', '*'）
 * @param len  重复次数
 */
static void print_line(char ch, int len)
{
    int i;
    for (i = 0; i < len; i++)
        putchar(ch);
    putchar('\n');
}

/**
 * @brief 打印居中标题（用等号包围）
 *
 * 示例输出：===================== 标题文本 =====================
 *
 * @param title  标题字符串
 *
 * @note 总宽度固定为60字符。若标题过长则不居中但仍正常输出。
 */
static void print_title(const char *title)
{
    int total  = 60;
    int tlen   = (int)strlen(title);
    int pad    = (total - tlen - 2) / 2;  /* 两侧填充字符数 */
    int i;

    if (pad < 0) pad = 0;

    for (i = 0; i < pad; i++)
        putchar('=');
    printf(" %s ", title);
    for (i = 0; i < pad; i++)
        putchar('=');
    putchar('\n');
}

/**
 * @brief 安全读取一行字符串（去除末尾换行符）
 *
 * 对 fgets 的封装：
 *   - 自动去除末尾 '\n'
 *   - 缓冲区首字符预置 '\0'（确保读取失败时为空串）
 *   - 通过 size 参数严格限制读取长度，防止缓冲区溢出
 *
 * @param[out] buf   目标缓冲区
 * @param[in]  size  缓冲区大小（含 '\0'）
 */
static void safe_gets(char *buf, int size)
{
    buf[0] = '\0';
    if (fgets(buf, size, stdin)) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n')
            buf[len - 1] = '\0';
    }
}

/* ============================================================================
 *  第五部分：链表核心操作
 *
 *  三个基础操作构成整个系统的数据层：
 *    1. create_vehicle  —— 节点创建（分配内存 + 填充字段）
 *    2. append_vehicle  —— 尾部插入（维护链表有序性）
 *    3. free_list       —— 全表释放（程序退出前清理内存）
 *
 *  设计决策：
 *    - 采用尾部插入而非头部插入，保证链表顺序与录入顺序一致
 *    - create_vehicle 内部做 malloc 失败检查，失败则直接 exit
 *    - 所有字符串拷贝使用 strncpy + 手动补 '\0'，防止溢出
 * ============================================================================ */

/**
 * @brief 创建一个新的车辆节点
 *
 * 分配 sizeof(Vehicle) 字节内存，拷贝所有字段，next 置 NULL。
 * 字符串拷贝使用 strncpy 限定长度，末尾手动补 '\0' 确保安全。
 *
 * @param[in] id       车辆编号
 * @param[in] plate    车牌号
 * @param[in] type     车辆类型
 * @param[in] driver   驾驶员姓名
 * @param[in] mileage  累积行驶里程（万公里）
 * @param[in] value    资产价值（万元）
 *
 * @return 新分配的 Vehicle 节点指针（永不为 NULL，分配失败则 exit）
 *
 * @note 内存分配失败时打印错误信息并调用 exit(1) 终止程序。
 *       这是一种"fail-fast"策略，适用于课程设计规模。
 */
static Vehicle *create_vehicle(const char *id, const char *plate,
    const char *type, const char *driver, float mileage, float value)
{
    Vehicle *v = (Vehicle *)malloc(sizeof(Vehicle));
    if (!v) {
        printf("内存分配失败！\n");
        exit(1);
    }

    /* 安全拷贝：strncpy 不会自动补 '\0'，需手动设置 */
    strncpy(v->id,     id,     MAX_STR - 1); v->id[MAX_STR - 1]     = '\0';
    strncpy(v->plate,  plate,  MAX_STR - 1); v->plate[MAX_STR - 1]  = '\0';
    strncpy(v->type,   type,   MAX_STR - 1); v->type[MAX_STR - 1]   = '\0';
    strncpy(v->driver, driver, MAX_STR - 1); v->driver[MAX_STR - 1] = '\0';
    v->mileage = mileage;
    v->value   = value;
    v->next    = NULL;

    return v;
}

/**
 * @brief 将节点插入链表尾部
 *
 * 算法：
 *   1. 若链表为空（g_head == NULL），直接设为头节点
 *   2. 否则遍历至最后一个节点，将其 next 指向新节点
 *
 * 时间复杂度：O(n)，n 为链表长度
 *
 * @param[in] node  待插入的 Vehicle 节点（next 字段会被忽略）
 *
 * @note 选择尾部插入是为了保持数据录入顺序与显示顺序一致。
 *       若需频繁头部插入可改为 O(1)，但会打乱顺序。
 */
static void append_vehicle(Vehicle *node)
{
    if (!g_head) {
        g_head = node;
        return;
    }

    Vehicle *p = g_head;
    while (p->next)
        p = p->next;
    p->next = node;
}

/**
 * @brief 释放整个链表的所有节点
 *
 * 遍历链表，逐个 free 节点内存，最后将 g_head 置 NULL。
 * 使用 tmp 指针保存当前节点，避免 free 后访问已释放内存。
 *
 * 时间复杂度：O(n)
 *
 * @note 程序退出前必须调用，防止内存泄漏。
 */
static void free_list(void)
{
    Vehicle *p = g_head;
    while (p) {
        Vehicle *tmp = p;
        p = p->next;
        free(tmp);
    }
    g_head = NULL;
}

/* ============================================================================
 *  第六部分：文件持久化
 *
 *  数据格式：纯文本，每行一条记录，字段用 '|' 分隔
 *  示例行  ：V001|京A-10001|重型卡车|张伟|12.50|85.00
 *
 *  设计决策：
 *    - 文本格式而非二进制：可读性强，便于调试和手动编辑
 *    - '|' 分隔符而非逗号：车牌号可能含 '-'，但不含 '|'
 *    - 浮点数用 %.2f 格式：保证两位小数精度，解析可靠
 *    - 文件不存在时静默跳过（首次运行场景）
 * ============================================================================ */

/**
 * @brief 将链表数据保存到文件
 *
 * 遍历链表，将每个节点的字段按 '|' 分隔格式写入 DATA_FILE。
 * 使用 "w" 模式打开（覆盖写），确保每次保存都是完整快照。
 *
 * @note 若文件打开失败，仅打印警告不退出（数据仍在内存中）。
 */
static void save_to_file(void)
{
    FILE *fp = fopen(DATA_FILE, "w");
    if (!fp) {
        printf("无法打开文件保存数据！\n");
        return;
    }

    Vehicle *p = g_head;
    while (p) {
        fprintf(fp, "%s|%s|%s|%s|%.2f|%.2f\n",
            p->id, p->plate, p->type, p->driver, p->mileage, p->value);
        p = p->next;
    }

    fclose(fp);
}

/**
 * @brief 从文件加载数据到链表
 *
 * 逐行读取 DATA_FILE，使用 sscanf 的 %63[^|] 格式解析各字段。
 * 只有当 sscanf 返回 6（全部字段解析成功）时才创建节点，
 * 否则跳过该行（容错处理）。
 *
 * @note 若文件不存在（fopen 返回 NULL），静默返回——这是首次运行的正常场景。
 */
static void load_from_file(void)
{
    FILE *fp = fopen(DATA_FILE, "r");
    if (!fp)
        return;  /* 文件不存在，静默跳过（首次运行） */

    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        char id[MAX_STR], plate[MAX_STR], type[MAX_STR], driver[MAX_STR];
        float mileage, value;

        /* %63[^|] 表示读取最多63个非'|'字符，防止缓冲区溢出 */
        if (sscanf(line, "%63[^|]|%63[^|]|%63[^|]|%63[^|]|%f|%f",
            id, plate, type, driver, &mileage, &value) == 6) {
            append_vehicle(create_vehicle(id, plate, type, driver, mileage, value));
        }
    }

    fclose(fp);
}

/* ============================================================================
 *  第七部分：内嵌测试数据
 *
 *  初始化 15 辆测试车辆，覆盖 5 种类型、8 名驾驶员：
 *    - 重型卡车（3辆）：张伟、李强、王磊
 *    - 轻型货车（3辆）：赵刚、刘洋、陈杰
 *    - 冷藏车  （3辆）：周涛、吴斌、张伟（注意：张伟跨类型）
 *    - 油罐车  （3辆）：李强、王磊、赵刚（注意：李强、王磊跨类型）
 *    - 客车    （3辆）：刘洋、陈杰、周涛（注意：刘洋、陈杰跨类型）
 *
 *  设计说明：
 *    部分驾驶员驾驶多种类型车辆，使"按驾驶员查询"功能有更真实的测试场景。
 *    测试数据在首次运行且无数据文件时自动初始化。
 * ============================================================================ */

/**
 * @brief 初始化15辆车的测试数据并保存到文件
 *
 * 直接调用 create_vehicle + append_vehicle 构建链表，
 * 然后 save_to_file 持久化。后续启动时 load_from_file 即可恢复。
 */
static void init_test_data(void)
{
    /*
     * 数据表：每行 {编号, 车牌号, 类型, 驾驶员, 里程(万km), 价值(万元)}
     * 里程和价值以字符串存储，后续通过 atof 转换为 float
     */
    const char *data[][6] = {
        {"V001", "京A-10001", "重型卡车", "张伟", "12.50", "85.00"},
        {"V002", "京A-10002", "重型卡车", "李强", "15.30", "92.00"},
        {"V003", "京A-10003", "重型卡车", "王磊", "8.70",  "78.50"},
        {"V004", "京B-20001", "轻型货车", "赵刚", "6.20",  "35.00"},
        {"V005", "京B-20002", "轻型货车", "刘洋", "4.80",  "32.50"},
        {"V006", "京B-20003", "轻型货车", "陈杰", "7.10",  "38.00"},
        {"V007", "京C-30001", "冷藏车",   "周涛", "9.60",  "65.00"},
        {"V008", "京C-30002", "冷藏车",   "吴斌", "11.20", "72.00"},
        {"V009", "京C-30003", "冷藏车",   "张伟", "5.40",  "58.00"},
        {"V010", "京D-40001", "油罐车",   "李强", "18.90", "120.00"},
        {"V011", "京D-40002", "油罐车",   "王磊", "14.60", "110.00"},
        {"V012", "京D-40003", "油罐车",   "赵刚", "20.30", "135.00"},
        {"V013", "京E-50001", "客车",     "刘洋", "22.00", "55.00"},
        {"V014", "京E-50002", "客车",     "陈杰", "19.50", "48.00"},
        {"V015", "京E-50003", "客车",     "周涛", "16.80", "52.00"},
    };

    int i, n = 15;
    for (i = 0; i < n; i++) {
        append_vehicle(create_vehicle(
            data[i][0], data[i][1], data[i][2], data[i][3],
            (float)atof(data[i][4]), (float)atof(data[i][5])));
    }

    save_to_file();
    printf("已初始化 %d 条测试数据。\n", n);
}

/* ============================================================================
 *  第八部分：业务功能模块
 *
 *  各功能模块均遵循统一模式：
 *    1. 用户输入（如有）
 *    2. 遍历链表处理
 *    3. 格式化输出结果
 *
 *  所有函数为 static，限制在本文件作用域内，避免命名冲突。
 * ============================================================================ */

/* --------------------------------------------------------------------------
 *  功能1：显示所有车辆信息
 *
 *  遍历整个链表，以表格形式展示每辆车的完整信息。
 *  使用固定宽度格式化（%-6s, %10.2f 等）保证列对齐。
 * -------------------------------------------------------------------------- */

/**
 * @brief 以表格形式显示所有车辆信息
 *
 * 输出格式：
 *   编号   车牌号      类型      驾驶员    里程(万km)  价值(万元)
 *   --------------------------------------------------------------
 *   V001   京A-10001   重型卡车   张伟       12.50       85.00
 *   ...
 *   --------------------------------------------------------------
 *   共 N 条记录
 *
 * 时间复杂度：O(n)
 */
static void display_all(void)
{
    Vehicle *p = g_head;
    int count = 0;

    print_title("车辆信息列表");
    printf("%-6s %-12s %-10s %-8s %10s %10s\n",
        "编号", "车牌号", "类型", "驾驶员", "里程(万km)", "价值(万元)");
    print_line('-', 62);

    while (p) {
        printf("%-6s %-12s %-10s %-8s %10.2f %10.2f\n",
            p->id, p->plate, p->type, p->driver, p->mileage, p->value);
        p = p->next;
        count++;
    }

    print_line('-', 62);
    printf("共 %d 条记录\n", count);
}

/* --------------------------------------------------------------------------
 *  功能2：分类统计
 *
 *  核心算法：
 *    1. 遍历链表，对每个车辆按 type 字段归类
 *    2. 使用 TypeStat 静态数组存储各类别的聚合数据
 *    3. 驾驶员去重：对每个车辆的 driver，在该类别的 drivers[] 数组中
 *       线性查找，不存在则追加并 driver_count++
 *
 *  时间复杂度：O(n × t × d)，其中 n=车辆数, t=类型数, d=平均驾驶员数
 *  对于课程设计规模（n<1000, t<20, d<50），性能完全足够
 * -------------------------------------------------------------------------- */

/**
 * @brief 检查驾驶员是否已存在于统计结构的去重列表中
 *
 * @param[in] ts    类型统计结构指针
 * @param[in] name  待检查的驾驶员姓名
 *
 * @return 1 表示已存在，0 表示不存在
 */
static int driver_exists(TypeStat *ts, const char *name)
{
    int i;
    for (i = 0; i < ts->driver_num; i++) {
        if (strcmp(ts->drivers[i], name) == 0)
            return 1;
    }
    return 0;
}

/**
 * @brief 在统计数组中查找指定类型，不存在则创建新条目
 *
 * 线性扫描 stats[] 数组，匹配 type 字段。若未找到且未达上限，
 * 则在数组末尾新建一个 TypeStat 条目并初始化所有字段。
 *
 * @param[in,out] stats   TypeStat 数组
 * @param[in,out] count   当前数组有效长度（新建时自增）
 * @param[in]     type    待查找的车辆类型名称
 *
 * @return 匹配或新建的 TypeStat 指针
 *
 * @note 当类型数超过 MAX_TYPES 时，返回最后一个条目作为安全回退，
 *       并打印警告信息。
 */
static TypeStat *find_or_create_stat(TypeStat *stats, int *count, const char *type)
{
    int i;
    for (i = 0; i < *count; i++) {
        if (strcmp(stats[i].type, type) == 0)
            return &stats[i];
    }

    /* 边界保护：防止静态数组越界 */
    if (*count >= MAX_TYPES) {
        printf("警告：类型数量超出上限 %d！\n", MAX_TYPES);
        return &stats[MAX_TYPES - 1];
    }

    /* 初始化新条目 */
    TypeStat *ts = &stats[*count];
    strncpy(ts->type, type, MAX_STR - 1);
    ts->type[MAX_STR - 1] = '\0';
    ts->total_mileage  = 0;
    ts->total_value    = 0;
    ts->vehicle_count  = 0;
    ts->driver_count   = 0;
    ts->driver_num     = 0;
    (*count)++;

    return ts;
}

/**
 * @brief 按车辆类型进行分类统计并输出结果
 *
 * 遍历链表，将每辆车归入对应 TypeStat 条目，累加里程和价值，
 * 并通过 driver_exists 去重统计驾驶员数量。
 *
 * 输出表格：
 *   类型       数量   总里程(万km)   总价值(万元)   驾驶员
 *   ----------------------------------------------------
 *   重型卡车      3          36.50         255.50        3
 *   ...
 */
static void classify_statistics(void)
{
    TypeStat stats[MAX_TYPES];
    int type_count = 0;

    /* 第一遍遍历：聚合统计 */
    Vehicle *p = g_head;
    while (p) {
        TypeStat *ts = find_or_create_stat(stats, &type_count, p->type);
        ts->total_mileage += p->mileage;
        ts->total_value   += p->value;
        ts->vehicle_count++;

        /* 驾驶员去重：线性查找 + 追加 */
        if (!driver_exists(ts, p->driver)) {
            if (ts->driver_num < MAX_DRIVERS) {
                strncpy(ts->drivers[ts->driver_num], p->driver, MAX_STR - 1);
                ts->drivers[ts->driver_num][MAX_STR - 1] = '\0';
                ts->driver_num++;
            }
            ts->driver_count++;
        }

        p = p->next;
    }

    /* 格式化输出统计表格 */
    print_title("分类统计信息");
    printf("%-10s %6s %12s %12s %6s\n",
        "类型", "数量", "总里程(万km)", "总价值(万元)", "驾驶员");
    print_line('-', 52);

    int i;
    for (i = 0; i < type_count; i++) {
        printf("%-10s %6d %12.2f %12.2f %6d\n",
            stats[i].type, stats[i].vehicle_count,
            stats[i].total_mileage, stats[i].total_value,
            stats[i].driver_count);
    }

    print_line('-', 52);
}

/* --------------------------------------------------------------------------
 *  功能3：按驾驶员查询
 *
 *  遍历链表，匹配 driver 字段与用户输入的姓名。
 *  输出该驾驶员驾驶的所有车辆信息及总数。
 *
 *  时间复杂度：O(n)
 * -------------------------------------------------------------------------- */

/**
 * @brief 按驾驶员姓名查询并显示其驾驶的所有车辆
 *
 * 交互流程：
 *   1. 提示用户输入驾驶员姓名
 *   2. 遍历链表，逐一比较 driver 字段
 *   3. 匹配成功则输出该节点信息，计数器自增
 *   4. 遍历结束后输出统计信息或"未找到"提示
 */
static void search_by_driver(void)
{
    char name[MAX_STR];
    Vehicle *p = g_head;
    int count = 0;

    printf("请输入驾驶员姓名：");
    safe_gets(name, MAX_STR);

    print_title("驾驶员查询结果");
    printf("%-6s %-12s %-10s %-8s %10s %10s\n",
        "编号", "车牌号", "类型", "驾驶员", "里程(万km)", "价值(万元)");
    print_line('-', 62);

    while (p) {
        if (strcmp(p->driver, name) == 0) {
            printf("%-6s %-12s %-10s %-8s %10.2f %10.2f\n",
                p->id, p->plate, p->type, p->driver,
                p->mileage, p->value);
            count++;
        }
        p = p->next;
    }

    print_line('-', 62);
    if (count == 0)
        printf("未找到驾驶员 [%s] 的车辆信息。\n", name);
    else
        printf("驾驶员 [%s] 共驾驶 %d 辆车。\n", name, count);
}

/* --------------------------------------------------------------------------
 *  功能4：车辆总数统计
 *
 *  复用 find_or_create_stat 进行类型归类，
 *  仅统计 vehicle_count，不涉及里程和价值。
 *
 *  时间复杂度：O(n × t)
 * -------------------------------------------------------------------------- */

/**
 * @brief 统计车辆总数及各类型数量
 *
 * 输出格式：
 *   车辆总数：15 辆
 *
 *   车辆类型         数量
 *   ------------------------------
 *   重型卡车          3 辆
 *   ...
 *   ------------------------------
 */
static void count_vehicles(void)
{
    TypeStat stats[MAX_TYPES];
    int type_count = 0;
    int total = 0;

    /* 遍历链表，按类型归类计数 */
    Vehicle *p = g_head;
    while (p) {
        TypeStat *ts = find_or_create_stat(stats, &type_count, p->type);
        ts->vehicle_count++;
        total++;
        p = p->next;
    }

    /* 格式化输出 */
    print_title("车辆统计");
    printf("车辆总数：%d 辆\n\n", total);
    printf("%-15s %s\n", "车辆类型", "数量");
    print_line('-', 30);

    int i;
    for (i = 0; i < type_count; i++)
        printf("%-15s %d 辆\n", stats[i].type, stats[i].vehicle_count);

    print_line('-', 30);
}

/* --------------------------------------------------------------------------
 *  功能5：添加车辆（单辆）
 *
 *  交互流程：
 *    1. 自动生成编号（next_vehicle_id）
 *    2. 显示已有类型供参考
 *    3. 用户逐项输入车辆信息
 *    4. 创建节点并追加到链表尾部
 *    5. 保存到文件
 * -------------------------------------------------------------------------- */

/**
 * @brief 根据现有链表生成下一个车辆编号
 *
 * 算法：
 *   1. 遍历链表，用 sscanf 解析每个 id 的数字部分（V%d 格式）
 *   2. 维护 max_num 记录最大编号
 *   3. 最终生成 max_num + 1，格式化为 "V%03d"（如 V016）
 *
 * @param[out] buf  至少 5 字节的缓冲区，接收生成的编号
 *
 * @note 若链表为空，max_num=0，生成 V001。
 *       仅支持 V + 纯数字格式，其他格式的编号会被忽略。
 */
static void next_vehicle_id(char *buf)
{
    int max_num = 0;
    Vehicle *p = g_head;

    while (p) {
        int num = 0;
        if (sscanf(p->id, "V%d", &num) == 1 && num > max_num)
            max_num = num;
        p = p->next;
    }

    sprintf(buf, "V%03d", max_num + 1);
}

/**
 * @brief 交互式添加一辆新车
 *
 * 交互流程：
 *   1. 自动生成编号并显示
 *   2. 列出已有车辆类型供参考
 *   3. 用户输入车牌号、类型、驾驶员、里程、价值
 *   4. 创建节点 → 尾部插入 → 保存文件
 *
 * @note scanf 读取 float 后需 clear_input_buffer 清除残留换行符。
 */
static void add_vehicle(void)
{
    char plate[MAX_STR], type[MAX_STR], driver[MAX_STR];
    char id[MAX_STR];
    float mileage, value;

    next_vehicle_id(id);

    /* 显示当前已有车辆类型供用户参考，避免输入错误的类型名 */
    printf("当前车辆类型：\n");
    {
        TypeStat stats[MAX_TYPES];
        int type_count = 0;
        Vehicle *p = g_head;
        while (p) {
            find_or_create_stat(stats, &type_count, p->type);
            p = p->next;
        }
        int i;
        for (i = 0; i < type_count; i++)
            printf("  %d. %s\n", i + 1, stats[i].type);
    }

    printf("请输入车牌号：");          safe_gets(plate, MAX_STR);
    printf("请输入车辆类型：");        safe_gets(type, MAX_STR);
    printf("请输入驾驶员姓名：");      safe_gets(driver, MAX_STR);
    printf("请输入行驶里程（万公里）："); scanf("%f", &mileage);
    printf("请输入资产价值（万元）：");   scanf("%f", &value);
    clear_input_buffer();

    append_vehicle(create_vehicle(id, plate, type, driver, mileage, value));
    save_to_file();
    printf("\n车辆 [%s - %s] 添加成功！\n", id, plate);
}

/* --------------------------------------------------------------------------
 *  功能6：删除车辆（按车牌号）
 *
 *  使用经典的"prev + curr"双指针遍历链表：
 *    - 找到目标节点后，调整 prev->next 跳过当前节点
 *    - 若目标是头节点（prev == NULL），直接更新 g_head
 *    - 删除前要求用户确认，防止误操作
 *
 *  时间复杂度：O(n)
 * -------------------------------------------------------------------------- */

/**
 * @brief 按车牌号删除指定车辆
 *
 * 交互流程：
 *   1. 提示用户输入车牌号
 *   2. 遍历链表查找匹配节点
 *   3. 找到后显示车辆信息，要求用户确认 (y/n)
 *   4. 确认则删除节点并保存文件
 *
 * @note 删除操作使用 prev 指针处理头节点和中间节点两种情况。
 */
static void delete_vehicle(void)
{
    char plate[MAX_STR];
    Vehicle *p = g_head, *prev = NULL;

    printf("请输入要删除的车牌号：");
    safe_gets(plate, MAX_STR);

    while (p) {
        if (strcmp(p->plate, plate) == 0) {
            printf("确认删除 [%s - %s - %s]？(y/n)：",
                p->id, p->plate, p->type);
            char ch = (char)getchar();
            clear_input_buffer();

            if (ch == 'y' || ch == 'Y') {
                /* 调整前驱节点的 next 指针（或更新头指针） */
                if (prev)
                    prev->next = p->next;
                else
                    g_head = p->next;
                free(p);
                save_to_file();
                printf("删除成功！\n");
            } else {
                printf("已取消删除。\n");
            }
            return;
        }
        prev = p;
        p = p->next;
    }

    printf("未找到车牌号为 [%s] 的车辆。\n", plate);
}

/* --------------------------------------------------------------------------
 *  功能7：按类型批量添加
 *
 *  用户指定类型和数量，循环交互输入每辆车的信息。
 *  类型字段自动填充，减少重复输入。
 * -------------------------------------------------------------------------- */

/**
 * @brief 按指定类型批量添加车辆
 *
 * 交互流程：
 *   1. 用户输入车辆类型和添加数量
 *   2. 循环 count 次，每次自动编号并提示输入其余字段
 *   3. 所有车辆添加完成后统一保存文件
 *
 * @note 输入校验：数量必须为正整数，否则提示错误并返回。
 */
static void add_by_type(void)
{
    char type[MAX_STR];
    int count;

    printf("请输入要添加的车辆类型：");
    safe_gets(type, MAX_STR);

    printf("请输入要添加的数量：");
    if (scanf("%d", &count) != 1 || count <= 0) {
        clear_input_buffer();
        printf("输入无效，数量必须为正整数！\n");
        return;
    }
    clear_input_buffer();

    int i;
    for (i = 0; i < count; i++) {
        printf("\n--- 第 %d/%d 辆 ---\n", i + 1, count);

        char id[MAX_STR], plate[MAX_STR], driver[MAX_STR];
        float mileage, value;

        next_vehicle_id(id);
        printf("编号：%s（自动生成）\n", id);
        printf("请输入车牌号：");          safe_gets(plate, MAX_STR);
        printf("请输入驾驶员姓名：");      safe_gets(driver, MAX_STR);
        printf("请输入行驶里程（万公里）："); scanf("%f", &mileage);
        printf("请输入资产价值（万元）：");   scanf("%f", &value);
        clear_input_buffer();

        append_vehicle(create_vehicle(id, plate, type, driver, mileage, value));
    }

    save_to_file();
    printf("\n成功添加 %d 辆 [%s] 类型车辆！\n", count, type);
}

/* --------------------------------------------------------------------------
 *  功能8：按类型批量删除
 *
 *  核心算法：二级指针（Vehicle **pp）遍历技巧
 *
 *  传统方法需要维护 prev 指针来处理删除操作，且需区分头节点。
 *  二级指针方法通过 pp = &g_head 起步，*pp 始终指向"当前待检查节点"：
 *    - 删除时：*pp = (*pp)->next，直接修改上一个节点的 next（或 g_head）
 *    - 不删除时：pp = &((*pp)->next)，前进到下一个链接点
 *
 *  优势：
 *    - 无需特殊处理头节点删除
 *    - 代码更简洁，逻辑统一
 *    - 一次遍历完成所有删除（无需多次扫描）
 *
 *  时间复杂度：O(n)
 * -------------------------------------------------------------------------- */

/**
 * @brief 按车辆类型批量删除所有匹配车辆
 *
 * 交互流程：
 *   1. 用户输入车辆类型
 *   2. 先遍历列出该类型所有车辆（预览）
 *   3. 若无匹配则直接返回
 *   4. 用户确认后，使用二级指针技巧一次性删除所有匹配节点
 *   5. 保存文件并输出删除数量
 *
 * @note 二级指针技巧是本项目的亮点算法之一。
 */
static void delete_by_type(void)
{
    char type[MAX_STR];
    Vehicle *p = g_head;
    int count = 0;

    printf("请输入要删除的车辆类型：");
    safe_gets(type, MAX_STR);

    /* 预览：列出该类型所有车辆，供用户确认 */
    printf("\n类型 [%s] 的车辆列表：\n", type);
    print_line('-', 40);
    while (p) {
        if (strcmp(p->type, type) == 0) {
            printf("  %s - %s - %s\n", p->id, p->plate, p->driver);
            count++;
        }
        p = p->next;
    }

    if (count == 0) {
        printf("未找到 [%s] 类型的车辆。\n", type);
        return;
    }

    printf("共 %d 辆\n", count);
    printf("确认删除全部 %d 辆 [%s] 类型车辆？(y/n)：", count, type);
    {
        char ch = (char)getchar();
        clear_input_buffer();
        if (ch != 'y' && ch != 'Y') {
            printf("已取消删除。\n");
            return;
        }
    }

    /*
     * 二级指针删除技巧：
     *   pp 指向"指向当前节点的指针"（初始指向 g_head）
     *   *pp 就是当前节点本身
     *   删除时：*pp = (*pp)->next，等价于"让上一个节点跳过当前节点"
     *   不删除时：pp = &((*pp)->next)，前进到下一个链接点
     *
     *   这样头节点和中间节点的删除逻辑完全统一，无需特殊处理。
     */
    {
        Vehicle **pp = &g_head;
        int deleted = 0;
        while (*pp) {
            if (strcmp((*pp)->type, type) == 0) {
                Vehicle *tmp = *pp;
                *pp = tmp->next;
                free(tmp);
                deleted++;
            } else {
                pp = &((*pp)->next);
            }
        }
        save_to_file();
        printf("成功删除 %d 辆 [%s] 类型车辆！\n", deleted, type);
    }
}

/* ============================================================================
 *  第九部分：登录认证模块
 *
 *  简单的用户名 + 密码认证，硬编码 admin / 123456。
 *  支持最多 3 次重试，超出则程序退出。
 *
 *  设计说明：
 *    - 课程设计场景下，硬编码凭据足够
 *    - 生产环境应使用加密存储 + 盐值哈希
 *    - 密码输入为明文（终端不回显需 termios 支持，此处简化处理）
 * ============================================================================ */

/**
 * @brief 登录认证（admin / 123456，最多3次尝试）
 *
 * @return 1 登录成功，0 登录失败（程序应退出）
 */
static int login(void)
{
    char user[MAX_STR], pass[MAX_STR];
    int attempts;

    print_line('*', 50);
    printf("*        欢迎使用车辆管理系统          *\n");
    print_line('*', 50);

    for (attempts = 0; attempts < 3; attempts++) {
        printf("用户名："); safe_gets(user, MAX_STR);
        printf("密  码："); safe_gets(pass, MAX_STR);

        if (strcmp(user, "admin") == 0 && strcmp(pass, "123456") == 0) {
            printf("\n登录成功！欢迎您，管理员。\n");
            return 1;
        }
        printf("用户名或密码错误！还剩 %d 次机会。\n\n", 2 - attempts);
    }

    printf("登录失败次数过多，程序退出。\n");
    return 0;
}

/* ============================================================================
 *  第十部分：主菜单与程序入口
 *
 *  主循环采用 while(1) + switch-case 经典模式：
 *    - 显示菜单 → 读取选择 → 分发到对应功能函数 → 循环
 *    - case 0 保存数据并退出
 *    - default 提示无效选择
 *    - scanf 返回值校验防止非法输入导致死循环
 * ============================================================================ */

/**
 * @brief 显示主菜单
 *
 * 菜单项：
 *   1. 显示所有车辆信息
 *   2. 分类统计信息
 *   3. 按驾驶员查询车辆
 *   4. 车辆总数统计
 *   5. 添加车辆
 *   6. 删除车辆
 *   7. 按类型批量添加
 *   8. 按类型批量删除
 *   0. 退出系统
 */
static void show_menu(void)
{
    printf("\n");
    print_line('=', 50);
    printf("          车辆管理系统 - 主菜单\n");
    print_line('=', 50);
    printf("  1. 显示所有车辆信息\n");
    printf("  2. 分类统计信息\n");
    printf("  3. 按驾驶员查询车辆\n");
    printf("  4. 车辆总数统计\n");
    printf("  5. 添加车辆\n");
    printf("  6. 删除车辆\n");
    printf("  7. 按类型批量添加\n");
    printf("  8. 按类型批量删除\n");
    printf("  0. 退出系统\n");
    print_line('-', 50);
    printf("请选择操作 [0-8]：");
}

/**
 * @brief 程序入口
 *
 * 执行流程：
 *   1. login()       —— 登录认证（失败则退出）
 *   2. load_from_file() —— 从文件加载已有数据
 *   3. 若无数据则 init_test_data() 初始化测试数据
 *   4. 进入主菜单循环
 *   5. 退出前 save_to_file() + free_list() 清理资源
 *
 * @return 0 正常退出，1 登录失败退出
 */
int main(void)
{
    /* 步骤1：登录认证 */
    if (!login())
        return 1;

    /* 步骤2：从文件加载已有数据 */
    load_from_file();

    /* 步骤3：首次运行时初始化测试数据 */
    if (!g_head) {
        printf("检测到无数据文件，正在初始化测试数据...\n");
        init_test_data();
    }

    /* 步骤4：主菜单循环 */
    int choice;
    while (1) {
        show_menu();

        /* scanf 返回值校验：防止非数字输入导致死循环 */
        if (scanf("%d", &choice) != 1) {
            clear_input_buffer();
            printf("输入无效，请输入数字！\n");
            continue;
        }
        clear_input_buffer();

        switch (choice) {
            case 1: display_all();         break;
            case 2: classify_statistics(); break;
            case 3: search_by_driver();    break;
            case 4: count_vehicles();      break;
            case 5: add_vehicle();         break;
            case 6: delete_vehicle();      break;
            case 7: add_by_type();         break;
            case 8: delete_by_type();      break;
            case 0:
                /* 退出前保存数据并释放内存 */
                save_to_file();
                free_list();
                print_line('*', 50);
                printf("  感谢使用车辆管理系统，再见！\n");
                print_line('*', 50);
                return 0;
            default:
                printf("无效选择，请重新输入！\n");
        }
    }

    return 0;
}
