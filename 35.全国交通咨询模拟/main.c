/*
 *  ╔══════════════════════════════════════════════════════════════════════════╗
 *  ║                                                                        ║
 *  ║               全 国 交 通 咨 询 模 拟 系 统                             ║
 *  ║               National Traffic Consultation System                      ║
 *  ║                                                                        ║
 *  ╠══════════════════════════════════════════════════════════════════════════╣
 *  ║                                                                        ║
 *  ║  【项目概述】                                                           ║
 *  ║    本系统模拟全国范围内的交通咨询，为旅客提供两种最优出行决策：           ║
 *  ║      1. 最快到达 —— 以总旅行时间（含中转等候时间）为优化目标             ║
 *  ║      2. 最省钱到达 —— 以总票价为优化目标                                ║
 *  ║                                                                        ║
 *  ║  【核心数据结构】                                                       ║
 *  ║    ? 邻接表（Adjacency List）—— 用链表存储交通网络的图结构              ║
 *  ║    ? 城市节点 CityNode[]  —— 邻接表头结点数组，每个城市维护一条边链表   ║
 *  ║    ? 边存储池 edge_pool[] —— 静态数组存储所有边，避免动态内存分配       ║
 *  ║    ? 边节点 Edge          —— 代表一条交通路线（火车/飞机）              ║
 *  ║                                                                        ║
 *  ║  【核心算法】                                                           ║
 *  ║    ? Dijkstra 单源最短路径算法 —— 求解从源城市到目标城市的最优路线      ║
 *  ║    ? 时间模式：权重 = 路程时间 + 中转等候时间（跨天自动处理）           ║
 *  ║    ? 费用模式：权重 = 票价                                              ║
 *  ║    ? 路径回溯：通过 prev_e[] 和 prev_c[] 数组重建完整路径              ║
 *  ║                                                                        ║
 *  ║  【支持的交通方式】                                                     ║
 *  ║    ? 火车（高铁 G 字头列车）                                            ║
 *  ║    ? 飞机（CA/MU/CZ/HU 等航空公司航班）                                ║
 *  ║                                                                        ║
 *  ║  【功能模块清单】                                                       ║
 *  ║    ┌─────────────────┬──────────────────────────────────────────┐       ║
 *  ║    │ 模块             │ 功能描述                                │       ║
 *  ║    ├─────────────────┼──────────────────────────────────────────┤       ║
 *  ║    │ 常量与数据结构   │ 宏定义、Edge/CityNode 结构体             │       ║
 *  ║    │ 工具函数         │ 输入清理、字符串处理、时间转换           │       ║
 *  ║    │ 图操作           │ 邻接表的增删改查                        │       ║
 *  ║    │ Dijkstra 算法    │ 最短路径求解、路径回溯与展示            │       ║
 *  ║    │ 数据文件 IO      │ 持久化读写 traffic_data.txt             │       ║
 *  ║    │ 内嵌测试数据     │ 8 城市 / 15 火车 / 10 航班              │       ║
 *  ║    │ 城市管理 CRUD    │ 城市的增删改查                          │       ║
 *  ║    │ 火车管理 CRUD    │ 列车时刻表的增删改查                    │       ║
 *  ║    │ 飞机管理 CRUD    │ 航班信息的增删改查                      │       ║
 *  ║    │ 查询功能         │ 交互式最优路线查询                      │       ║
 *  ║    │ 登录与主函数     │ 管理员登录、主菜单循环                   │       ║
 *  ║    └─────────────────┴──────────────────────────────────────────┘       ║
 *  ║                                                                        ║
 *  ║  【编译方式】                                                           ║
 *  ║    gcc -std=c99 -Wall -Wextra -Wpedantic -o main main.c               ║
 *  ║                                                                        ║
 *  ║  【运行方式】                                                           ║
 *  ║    ./main                                                              ║
 *  ║    默认管理员账号：admin / 123456                                       ║
 *  ║                                                                        ║
 *  ║  @author      惠俊卓║
 *  ║  @date    2024                                                         ║
 *  ║                                                                        ║
 *  ╚══════════════════════════════════════════════════════════════════════════╝
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>


/* ==========================================================================
 *  第一部分：常量定义
 *
 *  说明：
 *    这些宏定义了系统运行时的关键边界值和配置参数。
 *    使用宏而非变量的原因：
 *      1. 编译时确定值，零运行时开销
 *      2. 集中管理便于调整系统容量
 *      3. 语义清晰，代码可读性高
 *
 *    设计权衡：
 *      - MAX_CITIES = 64：覆盖全国主要城市绰绰有余，数组不会过大
 *      - MAX_EDGES = 512：支持约 500 条交通路线，满足课程设计需求
 *      - INF = 999999999：足够大的"无穷大"，即使累加也不会溢出 int
 *      - 静态数组而非动态分配：简化内存管理，避免内存泄漏风险
 * ========================================================================== */

#define MAX_CITIES      64              /* 最大城市数量 */
#define MAX_NAME        32              /* 城市名称最大长度（含 '\0'） */
#define MAX_EDGES       512             /* 最大交通路线数量 */
#define MAX_ROUTE_NUM   16              /* 车次号/航班号最大长度 */
#define MAX_TIME_STR    8               /* 时间字符串 "HH:MM" 的缓冲区大小 */
#define INF             999999999       /* 无穷大，用于 Dijkstra 初始化距离 */
#define DATA_FILE       "traffic_data.txt"  /* 数据持久化文件名 */
#define TRAIN           1               /* 交通工具类型：火车 */
#define PLANE           2               /* 交通工具类型：飞机 */


/* ==========================================================================
 *  第二部分：数据结构定义
 *
 *  本系统的图模型：
 *    交通网络被建模为一个 **有向加权图** G = (V, E)：
 *      - 顶点集 V：城市（每个城市有唯一名称和索引）
 *      - 边集 E：交通路线（每条边包含车次/航班号、时间、票价等属性）
 *      - 权重：取决于优化模式（时间 or 费用）
 *
 *  存储方案：邻接表（Adjacency List）
 *    - cities[] 数组：每个元素是一个 CityNode，包含城市名称和边链表头指针
 *    - edge_pool[] 数组：静态存储所有边，通过 next 指针串联成链表
 *    - 选择邻接表而非邻接矩阵的原因：
 *        1. 交通网络是稀疏图（大多数城市之间没有直达路线）
 *        2. 邻接表空间复杂度 O(V+E)，远优于邻接矩阵的 O(V?)
 *        3. 遍历某城市的所有出发路线时，只扫描实际存在的边
 * ========================================================================== */

/**
 * @brief 边结点 —— 代表一条交通路线（火车或飞机）
 *
 * 使用邻接表组织：每个城市维护一条边链表，存储从该城市出发的所有路线。
 * 边存储在静态数组 edge_pool[] 中，通过 next 指针串联成链表。
 *
 * 设计要点：
 *   - type 字段区分火车和飞机，便于分类显示和管理
 *   - dep_time/arr_time 存储为字符串 "HH:MM"，方便直接显示
 *   - duration 由 dep/arr 自动计算，避免手动输入错误
 *   - next 指针实现邻接表的链式存储，头插法保证 O(1) 插入
 */
typedef struct Edge {
    int     type;                       /* 交通工具类型：TRAIN(1) 或 PLANE(2) */
    char    route_num[MAX_ROUTE_NUM];   /* 车次号或航班号，如 "G101"、"CA101" */
    int     from;                       /* 出发城市在 cities[] 中的索引 */
    int     to;                         /* 到达城市在 cities[] 中的索引 */
    char    dep_time[MAX_TIME_STR];     /* 出发时间，格式 "HH:MM" */
    char    arr_time[MAX_TIME_STR];     /* 到达时间，格式 "HH:MM" */
    int     duration;                   /* 路程时间（分钟），由 dep/arr 计算得出 */
    int     cost;                       /* 票价（元） */
    struct Edge *next;                  /* 邻接表中同一出发城市的下一条边 */
} Edge;

/**
 * @brief 邻接表头结点 —— 代表一个城市
 *
 * 每个城市对应一个 CityNode，head 指向从该城市出发的第一条边。
 * cities[] 数组按城市编号（0 ~ city_count-1）索引。
 *
 * 注意：head 为 NULL 表示该城市没有出发的路线（可能是孤立节点，
 * 或者只有到达该城市的路线而没有从该城市出发的路线）。
 */
typedef struct {
    char    name[MAX_NAME];     /* 城市名称，如 "北京"、"上海" */
    Edge   *head;               /* 从该城市出发的边链表头指针 */
} CityNode;


/* ==========================================================================
 *  第三部分：全局变量
 *
 *  使用 static 修饰符的原因：
 *    1. 限制作用域为本文件，避免命名冲突
 *    2. 明确标识这些变量是模块内部状态
 *
 *  静态分配策略：
 *    - cities[] 和 edge_pool[] 都在编译时分配固定大小的数组
 *    - 好处：无需手动 malloc/free，不存在内存泄漏风险
 *    - 代价：有容量上限，但对于课程设计项目绰绰有余
 * ========================================================================== */

static CityNode  cities[MAX_CITIES];    /* 城市数组（邻接表头结点） */
static int       city_count = 0;        /* 当前城市数量 */
static Edge      edge_pool[MAX_EDGES];  /* 边存储池（静态分配，避免 malloc） */
static int       edge_count = 0;        /* 当前已使用的边数量 */


/* ==========================================================================
 *  第四部分：工具函数
 *
 *  这些是系统各模块共用的基础工具函数，提供：
 *    - 输入缓冲区管理（clear_input）
 *    - 字符串处理（trim）
 *    - 界面排版（print_line, print_title, pause_screen）
 *    - 时间转换（time_to_min, calc_duration）
 *    - 城市查找（find_city）
 *    - 类型转换（type_str）
 * ========================================================================== */

/**
 * @brief 清除标准输入缓冲区中的残留字符
 *
 * 在 scanf 读取后调用，丢弃缓冲区中剩余的换行符或其他字符，
 * 防止影响后续输入操作。这是处理 C 语言 scanf 的常见陷阱：
 *   - scanf("%d", &n) 读取数字后，换行符 '\n' 留在缓冲区
 *   - 下次 fgets 或 scanf("%s") 会立即读到这个换行符
 *   - 调用 clear_input() 可以清空到下一行
 */
static void clear_input(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { }
}

/**
 * @brief 去除字符串首尾的空白字符
 * @param s 待处理的字符串（原地修改，不分配新内存）
 *
 * 处理逻辑：
 *   1. 先从尾部向前剥离换行符、回车符、空格、制表符
 *   2. 再从头部跳过空格和制表符
 *   3. 用 memmove 将有效内容前移（memmove 而非 memcpy，因为可能重叠）
 *
 * 安全性：处理 NULL 指针或空串时安全返回，不会崩溃。
 */
static void trim(char *s)
{
    char *p;
    if (!s || !*s) return;

    /*--- 步骤1：从尾部向前剥离空白字符 ---*/
    p = s + strlen(s) - 1;
    while (p >= s && (*p == '\n' || *p == '\r'
           || *p == ' ' || *p == '\t')) { *p = '\0'; p--; }

    /*--- 步骤2：从头部跳过空白字符，用 memmove 前移 ---*/
    p = s;
    while (*p && (*p == ' ' || *p == '\t')) p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
}

/**
 * @brief 打印一条水平分隔线（用于菜单排版）
 */
static void print_line(void)
{
    printf("  ────────────────────────────────────────────────\n");
}

/**
 * @brief 打印带装饰的居中标题
 * @param title 标题文本
 */
static void print_title(const char *title)
{
    printf("\n");
    print_line();
    printf("         ★ %s ★\n", title);
    print_line();
}

/**
 * @brief 暂停程序，等待用户按 Enter 键继续
 *
 * 在每个操作完成后调用，给用户查看结果的时间，
 * 避免菜单刷新过快导致信息被冲掉。
 */
static void pause_screen(void)
{
    printf("\n  按 Enter 键继续...");
    clear_input();
}

/**
 * @brief 将 "HH:MM" 格式的时间字符串转换为从零点起的分钟数
 * @param t 时间字符串，格式 "HH:MM"，如 "08:30"
 * @return 分钟数（如 510），格式无效时返回 0
 *
 * 转换公式：minutes = hour * 60 + minute
 * 例如："08:30" → 8*60+30 = 510 分钟
 */
static int time_to_min(const char *t)
{
    int h = 0, m = 0;
    if (!t || strlen(t) < 4) return 0;
    sscanf(t, "%d:%d", &h, &m);
    return h * 60 + m;
}

/**
 * @brief 计算两个时间点之间的路程时长（分钟），自动处理跨天
 * @param dep 出发时间 "HH:MM"
 * @param arr 到达时间 "HH:MM"
 * @return 路程时长（分钟）。若到达早于出发（跨天），自动加 1440 分钟
 *
 * 跨天处理逻辑：
 *   当到达时间早于出发时间时，说明列车/航班跨越了午夜（如 23:00→06:00）。
 *   此时 diff 为负数，加上 1440（24小时×60分钟）即可得到正确的时长。
 *   1440 分钟 = 24 小时，这是一个安全的假设：单程交通不会超过 24 小时。
 */
static int calc_duration(const char *dep, const char *arr)
{
    int d = time_to_min(dep), a = time_to_min(arr);
    int diff = a - d;
    if (diff <= 0) diff += 1440;  /* 跨天处理：加 24 小时 */
    return diff;
}

/**
 * @brief 按名称查找城市
 * @param name 城市名称
 * @return 城市在 cities[] 中的索引，未找到返回 -1
 *
 * 简单线性查找，时间复杂度 O(n)。对于 MAX_CITIES=64 的规模，
 * 线性查找完全足够，无需更复杂的数据结构。
 */
static int find_city(const char *name)
{
    int i;
    for (i = 0; i < city_count; i++) {
        if (strcmp(cities[i].name, name) == 0) return i;
    }
    return -1;
}

/**
 * @brief 获取交通工具类型的中文名称
 * @param type 交通工具类型常量（TRAIN=1 或 PLANE=2）
 * @return "火车" 或 "飞机"
 */
static const char *type_str(int type)
{
    return (type == TRAIN) ? "火车" : "飞机";
}


/* ==========================================================================
 *  第五部分：图操作函数 —— 邻接表的增删改查
 *
 *  这部分实现了邻接表的核心操作：
 *    - add_edge()    ：向邻接表添加一条边（头插法，O(1)）
 *    - add_city()    ：添加城市（去重检查，O(n)）
 *    - detach_edge() ：从链表中摘除指定边（不释放内存）
 *    - compact_edge()：用末尾元素覆盖被删位置，保持数组紧凑
 *    - remove_edge() ：完整的删除操作（摘除 + 紧凑 + 计数递减）
 *
 *  设计亮点 —— 边的删除策略：
 *    边存储在静态数组 edge_pool[] 中，删除时不能留空洞（否则数组越界）。
 *    采用"末尾覆盖"策略：将数组最后一个元素复制到被删位置，
 *    然后重新挂载该元素的链表指针。这样 edge_count-- 后数组依然紧凑。
 * ========================================================================== */

/**
 * @brief 向邻接表中添加一条交通路线（边）
 * @param type     交通工具类型（TRAIN=1 / PLANE=2）
 * @param rnum     车次号或航班号，如 "G101"、"CA101"
 * @param from     出发城市在 cities[] 中的索引（0 ~ city_count-1）
 * @param to       到达城市在 cities[] 中的索引（0 ~ city_count-1）
 * @param dep      出发时间 "HH:MM"
 * @param arr      到达时间 "HH:MM"
 * @param dur      路程时长（分钟）
 * @param cost     票价（元）
 *
 * 插入策略：头插法
 *   新边插入到 cities[from].head 的链表头部。
 *   头插法的优点是 O(1) 时间复杂度，缺点是遍历顺序与插入顺序相反。
 *   对于本系统而言，遍历顺序不影响 Dijkstra 算法的正确性。
 */
static void add_edge(int type, const char *rnum, int from, int to,
                     const char *dep, const char *arr, int dur, int cost)
{
    Edge *e;
    if (edge_count >= MAX_EDGES) {
        printf("  [错误] 边数量已达上限！\n"); return;
    }
    e = &edge_pool[edge_count];
    e->type = type;
    strncpy(e->route_num, rnum, MAX_ROUTE_NUM - 1);
    e->route_num[MAX_ROUTE_NUM - 1] = '\0';
    e->from = from;  e->to = to;
    strncpy(e->dep_time, dep, MAX_TIME_STR - 1);
    e->dep_time[MAX_TIME_STR - 1] = '\0';
    strncpy(e->arr_time, arr, MAX_TIME_STR - 1);
    e->arr_time[MAX_TIME_STR - 1] = '\0';
    e->duration = dur;  e->cost = cost;

    /*--- 头插法：新边挂到链表头部 ---*/
    e->next = cities[from].head;
    cities[from].head = e;
    edge_count++;
}

/**
 * @brief 添加一个城市（若已存在则直接返回其索引）
 * @param name 城市名称
 * @return 城市在 cities[] 中的索引，添加失败返回 -1
 *
 * 幂等设计：如果城市已存在，不会重复添加，直接返回已有索引。
 * 这使得调用方无需每次都先检查城市是否存在。
 */
static int add_city(const char *name)
{
    int idx = find_city(name);
    if (idx >= 0) return idx;  /* 已存在，直接返回 */
    if (city_count >= MAX_CITIES) {
        printf("  [错误] 城市数量已达上限！\n"); return -1;
    }
    strncpy(cities[city_count].name, name, MAX_NAME - 1);
    cities[city_count].name[MAX_NAME - 1] = '\0';
    cities[city_count].head = NULL;
    city_count++;
    return city_count - 1;
}

/**
 * @brief 从指定城市的邻接链表中摘除目标边指针
 * @param city_idx 城市索引
 * @param target   要摘除的边指针
 *
 * 遍历 cities[city_idx].head 链表，找到 target 后将其从链表中移除。
 * 不释放内存（边存储在静态数组中，由 compact_edge 管理物理空间）。
 *
 * 注意：此函数只负责链表的指针操作，不修改 edge_pool[] 数组本身。
 */
static void detach_edge(int city_idx, Edge *target)
{
    Edge *cur = cities[city_idx].head, *prev = NULL;
    while (cur) {
        if (cur == target) {
            if (prev) prev->next = cur->next;
            else cities[city_idx].head = cur->next;
            return;
        }
        prev = cur;  cur = cur->next;
    }
}

/**
 * @brief 用 edge_pool 末尾元素紧凑覆盖被删除的边，并重新挂链
 * @param idx 被删除边在 edge_pool[] 中的索引
 *
 * 核心思路 —— "末尾覆盖"策略：
 *   1. 将数组最后一个元素（last）从其原链表中摘除
 *   2. 将 last 复制到被删位置（覆盖 idx）
 *   3. 将复制后的元素头插到其出发城市的链表中
 *
 *   这样 edge_pool[edge_count-1] 就成了"空闲"位置，
 *   edge_count-- 后数组依然紧凑，无空洞。
 *
 * 特殊情况：如果删除的就是末尾元素，直接清零即可，无需覆盖。
 */
static void compact_edge(int idx)
{
    Edge *e = &edge_pool[idx];
    Edge *last = &edge_pool[edge_count - 1];

    /*--- 如果删除的就是末尾元素，直接清零即可 ---*/
    if (idx >= edge_count - 1) { memset(e, 0, sizeof(Edge)); return; }

    /*--- 步骤1：将末尾边从其原链表中摘除 ---*/
    detach_edge(last->from, last);

    /*--- 步骤2：将末尾边复制到被删位置 ---*/
    *e = *last;

    /*--- 步骤3：头插法重新挂到新位置对应城市的链表 ---*/
    e->next = cities[e->from].head;
    cities[e->from].head = e;
}

/**
 * @brief 删除指定索引的边
 * @param idx 边在 edge_pool[] 中的索引
 *
 * 完整的删除流程：
 *   1. 边界检查（idx 合法性）
 *   2. 从邻接链表中摘除该边（detach_edge）
 *   3. 用末尾元素紧凑覆盖空洞（compact_edge）
 *   4. 边计数递减（edge_count--）
 */
static void remove_edge(int idx)
{
    if (idx < 0 || idx >= edge_count) return;
    detach_edge(edge_pool[idx].from, &edge_pool[idx]);
    compact_edge(idx);
    edge_count--;
}


/* ==========================================================================
 *  第六部分：Dijkstra 核心算法 —— 最短路径求解
 *
 *  算法概述：
 *    Dijkstra 算法是一种贪心算法，用于求解带权有向图的单源最短路径。
 *    本系统使用 Dijkstra 算法的两种变体：
 *      - 模式 0（最快）：边权重 = 路程时间 + 中转等候时间
 *      - 模式 1（最省钱）：边权重 = 票价
 *
 *  时间复杂度：O(V?)，V 为城市数量
 *    每轮从 V 个顶点中找最小距离顶点需要 O(V)，共 V 轮。
 *    对于 MAX_CITIES=64 的规模，O(V?) = O(4096) 完全可接受。
 *
 *  中转等候时间的处理：
 *    这是本算法的特殊之处。在时间模式下，如果从城市 A 经城市 B 中转到 C，
 *    中转等候时间 = B→C 的出发时间 - A→B 的到达时间。
 *    跨天时自动加 1440 分钟。这个等待时间被累加到总旅行时间中。
 *
 *  实现方式：
 *    由于 Dijkstra 需要访问前驱边的时间信息来计算中转等候，
 *    使用 prev_e[] 数组记录每个顶点的前驱边索引（在 edge_pool 中），
 *    而不仅仅是前驱顶点。这是对标准 Dijkstra 的一个巧妙扩展。
 * ========================================================================== */

/**
 * @brief Dijkstra 算法的初始化阶段
 * @param src     源城市索引（起点）
 * @param dist    距离数组（输出），dist[i] 表示从 src 到 i 的当前最短距离
 * @param vis     访问标记数组（输出），vis[i]=1 表示顶点 i 已确定最短路径
 * @param prev_e  前驱边索引数组（输出），prev_e[i] 表示到 i 的最短路径上的最后一条边
 * @param prev_c  前驱城市索引数组（输出），prev_c[i] 表示到 i 的最短路径上的前一个城市
 *
 * 初始化规则：
 *   - 源点 dist[src] = 0（到自身的距离为 0）
 *   - 其余顶点 dist[i] = INF（初始假设不可达）
 *   - 所有顶点 vis[i] = 0（均未确定最短路径）
 *   - 所有前驱 prev_e[i] = prev_c[i] = -1（无前驱）
 */
static void dijkstra_init(int src, int *dist, int *vis,
                          int *prev_e, int *prev_c)
{
    int i;
    for (i = 0; i < city_count; i++) {
        dist[i] = INF;  vis[i] = 0;
        prev_e[i] = -1;  prev_c[i] = -1;
    }
    dist[src] = 0;
}

/**
 * @brief 计算边的松弛权重
 * @param e           待计算的边
 * @param mode        优化模式：0=最快（时间），1=最省钱（费用）
 * @param prev_edge_u 当前顶点 u 的前驱边索引（用于计算中转等候），
 *                    如果 u 是源点（无前驱），传入 -1
 * @return 边的权重值
 *
 * 权重计算逻辑：
 *   - 时间模式 (mode=0)：
 *       权重 = 路程时间(duration) + 中转等候时间(wait)
 *       中转等候 = 本班出发时间 - 上一班到达时间
 *       如果为负数（跨天），加 1440 分钟
 *   - 费用模式 (mode=1)：
 *       权重 = 票价(cost)，不含中转成本
 *
 * 为什么时间模式要加入中转等候？
 *   因为旅客关心的是"总旅行时间"，包括在中转站等待的时间。
 *   如果只计算路程时间，可能会推荐一个"路程短但等待久"的方案，
 *   这对旅客来说并不是最优的。
 */
static int edge_weight(Edge *e, int mode, int prev_edge_u)
{
    int w = (mode == 0) ? e->duration : e->cost;

    /*--- 时间模式下，计算中转等候时间并加入权重 ---*/
    if (mode == 0 && prev_edge_u >= 0) {
        int arr_u = time_to_min(edge_pool[prev_edge_u].arr_time);
        int dep_e = time_to_min(e->dep_time);
        int wait = dep_e - arr_u;
        if (wait < 0) wait += 1440;  /* 跨天等候 */
        w += wait;
    }
    return w;
}

/**
 * @brief Dijkstra 主循环 —— 松弛操作求最短路径
 * @param dst     目标城市索引（提前终止条件）
 * @param mode    优化模式：0=最快，1=最省钱
 * @param dist    距离数组
 * @param vis     访问标记数组
 * @param prev_e  前驱边索引数组
 * @param prev_c  前驱城市索引数组
 *
 * 算法步骤（经典 Dijkstra，O(V?) 实现）：
 *   1. 重复 V 次（或提前终止）：
 *      a. 贪心选择：从未访问顶点中找距离最小者 u
 *      b. 若 u 不存在（所有可达顶点已访问）或 u == dst，终止
 *      c. 标记 u 为已访问（vis[u] = 1）
 *      d. 松弛 u 的所有邻接边：
 *         对 u→v 的每条边 e，如果 dist[u] + weight(e) < dist[v]，
 *         则更新 dist[v]，并记录 v 的前驱信息
 *
 * 提前终止优化：
 *   当选出的顶点 u == dst 时，说明 dst 的最短路径已经确定，
 *   可以立即终止而无需处理剩余顶点。
 */
static void dijkstra_core(int dst, int mode,
                          int *dist, int *vis,
                          int *prev_e, int *prev_c)
{
    int i, j, u, v, min_d, w;
    Edge *e;

    for (i = 0; i < city_count; i++) {
        /*--- 贪心选择：从未访问顶点中找距离最小者 ---*/
        u = -1; min_d = INF;
        for (j = 0; j < city_count; j++) {
            if (!vis[j] && dist[j] < min_d) { min_d = dist[j]; u = j; }
        }

        /*--- 所有可达顶点已访问，或已到达目标 ---*/
        if (u < 0 || u == dst) break;

        vis[u] = 1;

        /*--- 松弛 u 的所有邻接边 ---*/
        e = cities[u].head;
        while (e) {
            v = e->to;
            if (!vis[v]) {
                w = edge_weight(e, mode, prev_e[u]);
                if (dist[u] + w < dist[v]) {
                    dist[v] = dist[u] + w;
                    prev_e[v] = (int)(e - edge_pool);  /* 记录前驱边（指针算术转索引） */
                    prev_c[v] = u;                      /* 记录前驱城市 */
                }
            }
            e = e->next;
        }
    }
}

/**
 * @brief 从目标回溯到源，重建最短路径
 * @param src     源城市索引
 * @param dst     目标城市索引
 * @param prev_c  前驱城市索引数组
 * @param path    路径数组（输出），存放从目标到源的城市索引序列
 * @return 路径长度（经过的城市数）
 *
 * 回溯过程：
 *   从 dst 开始，沿 prev_c[] 数组向前追溯，直到回到 src。
 *   path[] 中的顺序是 **逆序**（dst → ... → src），
 *   调用方需要反向遍历才能得到从源到目标的正序路径。
 *
 * 为什么不直接存正序？
 *   因为 Dijkstra 算法天然记录的是"从哪来的"（前驱），
 *   而不是"往哪去的"（后继）。逆序存储更自然，且反向遍历的代价可以忽略。
 */
static int trace_path(int src, int dst, int *prev_c, int *path)
{
    int len = 0, v = dst;
    while (v != src && v >= 0) { path[len++] = v; v = prev_c[v]; }
    path[len++] = src;
    return len;
}

/**
 * @brief 打印路径概览（城市名称序列）
 * @param path 城市索引数组（逆序：目标→源）
 * @param len  路径长度
 *
 * 输出格式：北京 → 武汉 → 广州（从源到目标的正序）
 * 由于 path 是逆序存储，所以从 len-1 开始反向遍历。
 */
static void print_route_overview(int *path, int len)
{
    int i;
    printf("  路线概览：");
    for (i = len - 1; i >= 0; i--) {
        printf("%s", cities[path[i]].name);
        if (i > 0) printf(" → ");
    }
    printf("\n\n");
}

/**
 * @brief 打印单段路线的详细信息
 * @param seg_no   段号（从 1 开始）
 * @param ei       该段边在 edge_pool[] 中的索引
 * @param wait_min 中转等候时间（分钟），首段为 0
 *
 * 显示内容包括：出发站→到达站、交通工具类型、车次/航班号、
 * 出发/到达时间、路程时间、票价，以及中转等候时间（非首段时）。
 */
static void print_segment(int seg_no, int ei, int wait_min)
{
    Edge *pe = &edge_pool[ei];
    printf("  第%d段：%s → %s\n", seg_no,
           cities[pe->from].name, cities[pe->to].name);
    printf("    交通工具：%s  车次/航班：%s\n",
           type_str(pe->type), pe->route_num);
    printf("    出发时间：%s    到达时间：%s\n",
           pe->dep_time, pe->arr_time);
    printf("    路程时间：%d分钟    票价：%d元\n",
           pe->duration, pe->cost);
    if (wait_min > 0) printf("    中转等候：%d分钟\n", wait_min);
    printf("\n");
}

/**
 * @brief 打印完整路径的详细信息，计算总时间和总费用
 * @param path    城市索引数组（逆序：目标→源）
 * @param plen    路径长度（经过的城市数）
 * @param prev_e  前驱边索引数组
 * @param total_t 输出：总旅行时间（分钟），含中转等候时间
 * @param total_c 输出：总票价（元）
 *
 * 遍历逻辑：
 *   path[] 是逆序（dst→src），从 i=plen-2 到 i=0 遍历，
 *   每次处理 path[i+1]→path[i] 这一段（实际上是正序的 src→...→dst）。
 *
 * 中转等候计算：
 *   非首段时，等候时间 = 当前段出发时间 - 前一段到达时间
 *   跨天时自动加 1440 分钟。等候时间累加到总时间中。
 */
static void print_path_detail(int *path, int plen,
                              int *prev_e, int *total_t, int *total_c)
{
    int i, ei, wait;
    *total_t = 0;  *total_c = 0;

    /*--- 从源到目标遍历（path 是逆序，所以倒着走） ---*/
    for (i = plen - 2; i >= 0; i--) {
        ei = prev_e[path[i]];
        wait = 0;

        /*--- 非首段：计算与前一段的中转等候时间 ---*/
        if (i < plen - 2) {
            int prev_arr = time_to_min(edge_pool[prev_e[path[i + 1]]].arr_time);
            int cur_dep  = time_to_min(edge_pool[ei].dep_time);
            wait = cur_dep - prev_arr;
            if (wait < 0) wait += 1440;  /* 跨天 */
            *total_t += wait;
        }

        print_segment(plen - 1 - i, ei, wait);
        *total_t += edge_pool[ei].duration;
        *total_c += edge_pool[ei].cost;
    }
}

/**
 * @brief Dijkstra 最短路径算法入口（完整流程封装）
 * @param src  源城市索引
 * @param dst  目标城市索引
 * @param mode 优化模式：0=最快到达，1=最省钱到达
 *
 * 完整流程：
 *   1. 初始化距离数组、访问标记、前驱数组（dijkstra_init）
 *   2. 执行 Dijkstra 核心求解（dijkstra_core）
 *   3. 检查可达性（dist[dst] >= INF 表示不可达）
 *   4. 回溯重建路径（trace_path）
 *   5. 格式化输出路线概览和详细信息
 *   6. 汇总输出总时间和总费用
 */
static void dijkstra(int src, int dst, int mode)
{
    int dist[MAX_CITIES], vis[MAX_CITIES];
    int prev_e[MAX_CITIES], prev_c[MAX_CITIES];
    int path[MAX_CITIES], plen, total_t, total_c;

    dijkstra_init(src, dist, vis, prev_e, prev_c);
    dijkstra_core(dst, mode, dist, vis, prev_e, prev_c);

    /*--- 不可达判断 ---*/
    if (dist[dst] >= INF) {
        printf("\n  ? 从 %s 到 %s 没有可用的%s路线！\n",
               cities[src].name, cities[dst].name,
               (mode == 0) ? "最快" : "最省钱");
        return;
    }

    /*--- 输出方案标题 ---*/
    printf("\n  ╔══════════════════════════════════════════════╗\n");
    if (mode == 0)
        printf("  ║  ? 最快到达方案：%-8s → %-8s       ║\n",
               cities[src].name, cities[dst].name);
    else
        printf("  ║  ? 最省钱方案：%-8s → %-8s          ║\n",
               cities[src].name, cities[dst].name);
    printf("  ╚══════════════════════════════════════════════╝\n\n");

    /*--- 路径回溯与输出 ---*/
    plen = trace_path(src, dst, prev_c, path);
    print_route_overview(path, plen);
    print_path_detail(path, plen, prev_e, &total_t, &total_c);

    /*--- 汇总信息 ---*/
    print_line();
    printf("  ? 汇总：总费用 = %d元 | 总时间 = %d小时%d分钟\n",
           total_c, total_t / 60, total_t % 60);
    print_line();
}


/* ==========================================================================
 *  第七部分：数据文件读写 —— 持久化存储
 *
 *  数据持久化方案：
 *    使用简单的文本文件（traffic_data.txt）存储所有数据。
 *    文件格式为纯文本，便于人工查看和调试。
 *
 *  文件格式：
 *    第1行：城市数量 N
 *    接下来 N 行：每行一个城市名称
 *    下一行：路线数量 M
 *    接下来 M 行：每行一条路线的完整信息
 *        格式：type route_num from to dep arr duration cost
 *        示例：1 G101 0 1 08:00 12:30 270 553
 *
 *  设计权衡：
 *    - 文本格式而非二进制：可读性好，便于调试，但文件体积稍大
 *    - 存储城市索引而非名称：节省空间，但要求城市顺序一致
 *    - 保存和加载使用相同的格式，保证往返一致性
 * ========================================================================== */

/**
 * @brief 将所有城市和路线数据保存到文件
 *
 * 写入顺序：
 *   1. 城市数量 → 2. 城市名称列表 → 3. 路线数量 → 4. 路线信息列表
 *
 * 路线信息格式：type route_num from_idx to_idx dep_time arr_time duration cost
 * 使用城市索引而非名称，节省空间且避免中文编码问题。
 */
static void save_data(void)
{
    FILE *fp;  int i;  Edge *e;
    fp = fopen(DATA_FILE, "w");
    if (!fp) { printf("  [错误] 无法写入文件！\n"); return; }

    /*--- 写入城市数据 ---*/
    fprintf(fp, "%d\n", city_count);
    for (i = 0; i < city_count; i++) fprintf(fp, "%s\n", cities[i].name);

    /*--- 写入路线数据 ---*/
    fprintf(fp, "%d\n", edge_count);
    for (i = 0; i < edge_count; i++) {
        e = &edge_pool[i];
        fprintf(fp, "%d %s %d %d %s %s %d %d\n",
                e->type, e->route_num, e->from, e->to,
                e->dep_time, e->arr_time, e->duration, e->cost);
    }
    fclose(fp);
}

/**
 * @brief 从文件加载城市和路线数据
 * @return 1=加载成功，0=文件不存在或格式错误
 *
 * 解析 save_data() 写入的文本格式。
 * 文件不存在时返回 0，调用方可选择加载内嵌测试数据。
 *
 * 错误处理：
 *   - 文件不存在 → 返回 0（正常情况，首次运行时）
 *   - 格式错误（fscanf 返回值不符）→ 提前终止，返回部分数据
 */
static int load_data(void)
{
    FILE *fp;  int i, n, type, from, to, dur, cost;
    char rnum[MAX_ROUTE_NUM], dep[MAX_TIME_STR], arr[MAX_TIME_STR];
    char name[MAX_NAME];
    fp = fopen(DATA_FILE, "r");
    if (!fp) return 0;

    /*--- 读取城市 ---*/
    if (fscanf(fp, "%d", &n) != 1) { fclose(fp); return 0; }
    city_count = 0;
    for (i = 0; i < n && i < MAX_CITIES; i++) {
        if (fscanf(fp, "%s", name) != 1) break;
        add_city(name);
    }

    /*--- 读取路线 ---*/
    if (fscanf(fp, "%d", &n) != 1) { fclose(fp); return 1; }
    edge_count = 0;
    for (i = 0; i < n && i < MAX_EDGES; i++) {
        if (fscanf(fp, "%d %s %d %d %s %s %d %d",
                   &type, rnum, &from, &to, dep, arr,
                   &dur, &cost) != 8) break;
        add_edge(type, rnum, from, to, dep, arr, dur, cost);
    }
    fclose(fp);
    return 1;
}


/* ==========================================================================
 *  第八部分：内嵌测试数据 —— 默认覆盖 8 城市 / 15 火车 / 10 航班
 *
 *  设计目的：
 *    首次运行程序时，数据文件不存在，此时自动加载内嵌测试数据，
 *    让用户可以直接体验系统的查询功能，无需手动录入数据。
 *
 *  测试数据设计：
 *    - 8 个中国主要城市：北京、上海、广州、成都、西安、武汉、南京、杭州
 *    - 15 条高铁线路：覆盖主要城市间的高铁连接
 *    - 10 条航班线路：涵盖国航、东航、南航、海航等航空公司
 *    - 时间和票价数据参考实际高铁/航班信息，但并非实时数据
 *
 *  城市索引映射（供参考）：
 *    0=北京, 1=上海, 2=广州, 3=成都, 4=西安, 5=武汉, 6=南京, 7=杭州
 * ========================================================================== */

/**
 * @brief 初始化 8 个测试城市
 *
 * 覆盖中国主要交通枢纽：北京、上海、广州、成都、西安、武汉、南京、杭州。
 * 这 8 个城市地理位置分布均匀，能够测试各种中转场景。
 */
static void init_test_cities(void)
{
    add_city("北京");   add_city("上海");   add_city("广州");
    add_city("成都");   add_city("西安");   add_city("武汉");
    add_city("南京");   add_city("杭州");
}

/**
 * @brief 初始化 15 条火车线路（高铁 G 字头）
 *
 * 覆盖主要城市间的高铁连接，包含不同时间段和票价。
 * 线路设计考虑了：
 *   - 直达线路（如北京→上海、北京→广州）
 *   - 中转枢纽（如武汉是南北中转的关键节点）
 *   - 区域线路（如南京?杭州、上海?杭州）
 */
static void init_test_trains(void)
{
    add_edge(TRAIN, "G101", 0, 1, "08:00", "12:30", 270, 553);  /* 北京→上海 */
    add_edge(TRAIN, "G103", 0, 1, "09:30", "14:10", 280, 553);  /* 北京→上海 */
    add_edge(TRAIN, "G201", 0, 2, "07:00", "14:30", 450, 862);  /* 北京→广州 */
    add_edge(TRAIN, "G301", 0, 4, "08:30", "12:00", 210, 515);  /* 北京→西安 */
    add_edge(TRAIN, "G303", 0, 5, "10:00", "14:20", 260, 520);  /* 北京→武汉 */
    add_edge(TRAIN, "G401", 1, 2, "08:00", "13:20", 320, 793);  /* 上海→广州 */
    add_edge(TRAIN, "G403", 1, 6, "09:00", "10:30",  90, 135);  /* 上海→南京 */
    add_edge(TRAIN, "G501", 2, 3, "09:00", "19:30", 630, 1280); /* 广州→成都 */
    add_edge(TRAIN, "G503", 2, 5, "08:30", "12:00", 210, 463);  /* 广州→武汉 */
    add_edge(TRAIN, "G601", 3, 4, "08:00", "12:30", 270, 263);  /* 成都→西安 */
    add_edge(TRAIN, "G701", 4, 5, "09:00", "13:00", 240, 458);  /* 西安→武汉 */
    add_edge(TRAIN, "G801", 5, 6, "08:00", "11:30", 210, 348);  /* 武汉→南京 */
    add_edge(TRAIN, "G803", 5, 7, "09:30", "14:00", 270, 428);  /* 武汉→杭州 */
    add_edge(TRAIN, "G901", 6, 7, "08:00", "09:00",  60,  89);  /* 南京→杭州 */
    add_edge(TRAIN, "G105", 1, 7, "10:00", "11:20",  80,  73);  /* 上海→杭州 */
}

/**
 * @brief 初始化 10 条航班线路
 *
 * 涵盖 CA（国航）、MU（东航）、CZ（南航）、HU（海航）等航空公司。
 * 航班线路与火车线路形成互补，提供更多出行选择。
 */
static void init_test_flights(void)
{
    add_edge(PLANE, "CA101", 0, 1, "07:00", "09:10", 130, 800);  /* 北京→上海 */
    add_edge(PLANE, "CA201", 0, 2, "08:00", "11:00", 180, 1200); /* 北京→广州 */
    add_edge(PLANE, "CA301", 0, 3, "09:00", "11:30", 150, 1100); /* 北京→成都 */
    add_edge(PLANE, "MU101", 1, 2, "07:30", "10:00", 150, 950);  /* 上海→广州 */
    add_edge(PLANE, "MU201", 1, 3, "08:00", "11:00", 180, 1050); /* 上海→成都 */
    add_edge(PLANE, "CZ101", 2, 3, "09:00", "11:30", 150, 880);  /* 广州→成都 */
    add_edge(PLANE, "CZ201", 2, 5, "08:00", "09:40", 100, 650);  /* 广州→武汉 */
    add_edge(PLANE, "HU101", 0, 5, "10:00", "12:00", 120, 750);  /* 北京→武汉 */
    add_edge(PLANE, "HU201", 3, 4, "09:00", "10:30",  90, 580);  /* 成都→西安 */
    add_edge(PLANE, "MU301", 1, 7, "11:00", "12:10",  70, 480);  /* 上海→杭州 */
}

/**
 * @brief 加载全部内嵌测试数据并保存到文件
 *
 * 当数据文件不存在时自动调用，确保程序首次运行有可用数据。
 * 加载完成后立即保存到文件，下次启动时直接从文件加载。
 */
static void init_test_data(void)
{
    init_test_cities();
    init_test_trains();
    init_test_flights();
    printf("  ? 测试数据已加载：%d个城市、%d条火车线路、%d条航班\n",
           city_count, 15, 10);
    save_data();
}


/* ==========================================================================
 *  第九部分：城市管理 CRUD
 *
 *  提供城市的增删改查功能：
 *    - show_cities()  ：表格形式展示所有城市
 *    - city_add()     ：添加城市（自动去重）
 *    - city_modify()  ：修改城市名称（自动检查冲突）
 *    - city_delete()  ：删除城市（级联删除相关路线）
 *    - city_menu()    ：子菜单循环
 *
 *  删除城市的级联处理：
 *    删除一个城市时，必须同时删除所有经过该城市的路线（入边和出边）。
 *    采用倒序遍历 edge_pool[] 的方式，避免 remove_edge 导致索引跳过。
 *    删除城市本身后，末尾城市会移到被删位置，需要更新所有边中的索引引用。
 * ========================================================================== */

/**
 * @brief 以表格形式显示所有城市信息
 */
static void show_cities(void)
{
    int i;
    print_title("城市列表");
    if (city_count == 0) { printf("  （暂无城市数据）\n"); return; }
    printf("  %-6s %-20s\n", "编号", "城市名称");
    print_line();
    for (i = 0; i < city_count; i++)
        printf("  %-6d %-20s\n", i + 1, cities[i].name);
    printf("  共 %d 个城市\n", city_count);
}

/**
 * @brief 交互式添加城市
 *
 * 流程：输入名称 → 检查重名 → 调用 add_city() → 自动保存
 */
static void city_add(void)
{
    char name[MAX_NAME];
    print_title("添加城市");
    printf("  请输入城市名称：");
    if (scanf("%s", name) != 1) { clear_input(); return; }
    clear_input();  trim(name);
    if (find_city(name) >= 0) {
        printf("  [提示] 城市 \"%s\" 已存在！\n", name); return;
    }
    if (add_city(name) >= 0) {
        printf("  ? 成功添加城市：\"%s\"（编号：%d）\n", name, city_count);
        save_data();
    }
}

/**
 * @brief 交互式修改城市名称
 *
 * 流程：输入原名称 → 查找 → 输入新名称 → 检查冲突 → 原地更新
 */
static void city_modify(void)
{
    char old_name[MAX_NAME], new_name[MAX_NAME];
    int idx;
    print_title("修改城市");
    printf("  请输入要修改的城市名称：");
    if (scanf("%s", old_name) != 1) { clear_input(); return; }
    clear_input();
    idx = find_city(old_name);
    if (idx < 0) { printf("  [错误] 未找到城市 \"%s\"！\n", old_name); return; }
    printf("  请输入新名称：");
    if (scanf("%s", new_name) != 1) { clear_input(); return; }
    clear_input();  trim(new_name);
    if (find_city(new_name) >= 0) {
        printf("  [错误] 城市 \"%s\" 已存在！\n", new_name); return;
    }
    strncpy(cities[idx].name, new_name, MAX_NAME - 1);
    cities[idx].name[MAX_NAME - 1] = '\0';
    printf("  ? 城市 \"%s\" 已修改为 \"%s\"\n", old_name, new_name);
    save_data();
}

/**
 * @brief 更新边中被删城市的索引引用
 * @param old_idx 被删除城市在 cities[] 中的索引
 *
 * 当城市数组中间位置被删除时，末尾城市会移到该位置（末尾覆盖策略）。
 * 此函数将所有边中引用末尾城市（原 city_count-1）的索引更新为 old_idx，
 * 确保图的拓扑结构在删除后依然正确。
 *
 * 注意：调用此函数时，cities[old_idx] 已经被末尾城市覆盖，
 * 所以这里实际上是把原来指向 city_count-1 的引用改指向 old_idx。
 */
static void update_city_refs(int old_idx)
{
    int i;
    for (i = 0; i < edge_count; i++) {
        if (edge_pool[i].from == old_idx) edge_pool[i].from = city_count - 1;
        if (edge_pool[i].to   == old_idx) edge_pool[i].to   = city_count - 1;
    }
}

/**
 * @brief 交互式删除城市
 *
 * 删除流程：
 *   1. 查找城市索引
 *   2. 倒序遍历 edge_pool[]，删除所有与该城市相关的边
 *      （倒序遍历是为了避免 remove_edge 导致索引跳过）
 *   3. 末尾城市覆盖被删位置
 *   4. 更新所有边中对末尾城市的引用
 *   5. 城市计数递减
 */
static void city_delete(void)
{
    char name[MAX_NAME];  int idx, i, removed = 0;
    print_title("删除城市");
    printf("  请输入要删除的城市名称：");
    if (scanf("%s", name) != 1) { clear_input(); return; }
    clear_input();
    idx = find_city(name);
    if (idx < 0) { printf("  [错误] 未找到城市 \"%s\"！\n", name); return; }

    /*--- 步骤1：先删除与该城市相关的所有边（倒序遍历避免索引错乱） ---*/
    for (i = edge_count - 1; i >= 0; i--) {
        if (edge_pool[i].from == idx || edge_pool[i].to == idx) {
            remove_edge(i);  removed++;
        }
    }

    /*--- 步骤2：末尾城市覆盖被删位置，更新引用 ---*/
    if (idx < city_count - 1) {
        cities[idx] = cities[city_count - 1];
        update_city_refs(idx);
    }
    city_count--;
    printf("  ? 城市 \"%s\" 已删除，同时移除了 %d 条相关路线\n",
           name, removed);
    save_data();
}

/**
 * @brief 城市管理子菜单循环
 *
 * 提供查看、添加、修改、删除城市的交互式菜单。
 * 输入 0 返回主菜单。
 */
static void city_menu(void)
{
    int choice;
    while (1) {
        print_title("城市管理");
        printf("  1. 查看所有城市\n  2. 添加城市\n");
        printf("  3. 修改城市\n  4. 删除城市\n  0. 返回主菜单\n");
        print_line();
        printf("  请选择操作：");
        if (scanf("%d", &choice) != 1) {
            if (feof(stdin)) return;
            clear_input(); choice = -1;
        } else clear_input();
        switch (choice) {
            case 1: show_cities(); break;
            case 2: city_add(); break;
            case 3: city_modify(); break;
            case 4: city_delete(); break;
            case 0: return;
            default: printf("  [提示] 无效选项，请重新输入！\n");
        }
        pause_screen();
    }
}


/* ==========================================================================
 *  第十部分：火车时刻表 CRUD
 *
 *  提供火车线路的增删改查功能：
 *    - show_trains()    ：表格形式展示所有火车线路
 *    - train_add()      ：添加火车线路
 *    - train_delete()   ：按车次号批量删除
 *    - train_modify()   ：按车次号查找并更新时间/票价
 *    - train_menu()     ：子菜单循环
 *
 *  注意：添加和修改操作共用 read_route_input() 输入函数，
 *  火车和航班也共用此函数，减少代码重复。
 * ========================================================================== */

/**
 * @brief 以表格形式显示所有火车线路
 */
static void show_trains(void)
{
    int i, cnt = 0;  Edge *e;
    print_title("列车时刻表");
    printf("  %-8s %-8s %-8s %-8s %-8s %-6s %-6s\n",
           "车次", "出发站", "到达站", "出发", "到达", "耗时", "票价");
    print_line();
    for (i = 0; i < edge_count; i++) {
        e = &edge_pool[i];
        if (e->type != TRAIN) continue;
        printf("  %-8s %-8s %-8s %-8s %-8s %3d分  %4d元\n",
               e->route_num, cities[e->from].name,
               cities[e->to].name, e->dep_time, e->arr_time,
               e->duration, e->cost);
        cnt++;
    }
    printf("  共 %d 条火车线路\n", cnt);
}

/**
 * @brief 读取交通路线的通用输入信息
 * @param rnum      输出：车次号/航班号
 * @param from_name 输出：出发城市名
 * @param to_name   输出：到达城市名
 * @param dep       输出：出发时间
 * @param arr       输出：到达时间
 * @param cost      输出：票价
 * @param from      输出：出发城市索引（由 from_name 查找得到）
 * @param to        输出：到达城市索引（由 to_name 查找得到）
 * @return 1=输入成功，0=输入失败（城市名无效）
 *
 * 火车和航班的添加操作共用此输入函数，遵循 DRY 原则。
 */
static int read_route_input(char *rnum, char *from_name, char *to_name,
                            char *dep, char *arr, int *cost, int *from, int *to)
{
    printf("  车次/航班号："); scanf("%s", rnum); clear_input();
    printf("  出发城市："); scanf("%s", from_name); clear_input();
    printf("  到达城市："); scanf("%s", to_name); clear_input();
    *from = find_city(from_name);  *to = find_city(to_name);
    if (*from < 0 || *to < 0) {
        printf("  [错误] 城市名无效！\n"); return 0;
    }
    printf("  出发时间(HH:MM)："); scanf("%s", dep); clear_input();
    printf("  出达时间(HH:MM)："); scanf("%s", arr); clear_input();
    printf("  票价(元)："); scanf("%d", cost); clear_input();
    return 1;
}

/**
 * @brief 交互式添加火车线路
 */
static void train_add(void)
{
    char rnum[MAX_ROUTE_NUM], from_name[MAX_NAME], to_name[MAX_NAME];
    char dep[MAX_TIME_STR], arr[MAX_TIME_STR];
    int from, to, dur, cost;
    print_title("添加火车线路");
    if (!read_route_input(rnum, from_name, to_name, dep, arr, &cost, &from, &to))
        return;
    dur = calc_duration(dep, arr);
    add_edge(TRAIN, rnum, from, to, dep, arr, dur, cost);
    printf("  ? 成功添加：%s %s→%s %s-%s %d元\n",
           rnum, from_name, to_name, dep, arr, cost);
    save_data();
}

/**
 * @brief 交互式删除火车线路（按车次号批量删除）
 *
 * 同一车次号可能对应多条线路（如 G101 可能有多个班次），
 * 删除时会删除该车次号的所有线路。
 * 倒序遍历避免 remove_edge 导致索引跳过。
 */
static void train_delete(void)
{
    char rnum[MAX_ROUTE_NUM];  int i, found = 0;
    print_title("删除火车线路");
    printf("  请输入要删除的车次号：");
    scanf("%s", rnum); clear_input();
    /*--- 倒序遍历，避免 remove_edge 导致索引跳过 ---*/
    for (i = edge_count - 1; i >= 0; i--) {
        if (edge_pool[i].type == TRAIN
            && strcmp(edge_pool[i].route_num, rnum) == 0) {
            remove_edge(i); found++;
        }
    }
    if (found) printf("  ? 已删除车次 %s 的 %d 条线路\n", rnum, found);
    else printf("  [错误] 未找到车次 %s！\n", rnum);
    save_data();
}

/**
 * @brief 交互式修改火车线路（按车次号查找并更新时间/票价）
 *
 * 按车次号查找所有匹配的线路，逐条更新出发时间、到达时间和票价。
 * 路程时长会根据新的出发/到达时间自动重新计算。
 */
static void train_modify(void)
{
    char rnum[MAX_ROUTE_NUM], dep[MAX_TIME_STR], arr[MAX_TIME_STR];
    int i, cost, found = 0;
    print_title("修改火车线路");
    printf("  请输入要修改的车次号：");
    scanf("%s", rnum); clear_input();
    for (i = 0; i < edge_count; i++) {
        if (edge_pool[i].type != TRAIN
            || strcmp(edge_pool[i].route_num, rnum) != 0) continue;
        printf("  当前：%s→%s %s-%s %d元\n",
               cities[edge_pool[i].from].name, cities[edge_pool[i].to].name,
               edge_pool[i].dep_time, edge_pool[i].arr_time, edge_pool[i].cost);
        printf("  新出发时间(HH:MM)："); scanf("%s", dep); clear_input();
        printf("  新到达时间(HH:MM)："); scanf("%s", arr); clear_input();
        printf("  新票价(元)："); scanf("%d", &cost); clear_input();
        strncpy(edge_pool[i].dep_time, dep, MAX_TIME_STR - 1);
        edge_pool[i].dep_time[MAX_TIME_STR - 1] = '\0';
        strncpy(edge_pool[i].arr_time, arr, MAX_TIME_STR - 1);
        edge_pool[i].arr_time[MAX_TIME_STR - 1] = '\0';
        edge_pool[i].duration = calc_duration(dep, arr);
        edge_pool[i].cost = cost;
        printf("  ? 修改成功！\n"); found++;
    }
    if (!found) printf("  [错误] 未找到车次 %s！\n", rnum);
    save_data();
}

/**
 * @brief 火车管理子菜单循环
 */
static void train_menu(void)
{
    int choice;
    while (1) {
        print_title("列车时刻表管理");
        printf("  1. 查看所有列车\n  2. 添加列车线路\n");
        printf("  3. 修改列车线路\n  4. 删除列车线路\n  0. 返回主菜单\n");
        print_line();
        printf("  请选择操作：");
        if (scanf("%d", &choice) != 1) {
            if (feof(stdin)) return;
            clear_input(); choice = -1;
        } else clear_input();
        switch (choice) {
            case 1: show_trains(); break;
            case 2: train_add(); break;
            case 3: train_modify(); break;
            case 4: train_delete(); break;
            case 0: return;
            default: printf("  [提示] 无效选项，请重新输入！\n");
        }
        pause_screen();
    }
}


/* ==========================================================================
 *  第十一部分：飞机航班 CRUD
 *
 *  提供航班信息的增删改查功能，结构与火车管理类似：
 *    - show_flights()    ：表格形式展示所有航班
 *    - flight_add()      ：添加航班
 *    - flight_delete()   ：按航班号批量删除
 *    - flight_modify()   ：按航班号查找并更新时间/票价
 *    - flight_menu()     ：子菜单循环
 * ========================================================================== */

/**
 * @brief 以表格形式显示所有航班信息
 */
static void show_flights(void)
{
    int i, cnt = 0;  Edge *e;
    print_title("飞机航班表");
    printf("  %-8s %-8s %-8s %-8s %-8s %-6s %-6s\n",
           "航班", "出发城市", "到达城市", "起飞", "降落", "耗时", "票价");
    print_line();
    for (i = 0; i < edge_count; i++) {
        e = &edge_pool[i];
        if (e->type != PLANE) continue;
        printf("  %-8s %-8s %-8s %-8s %-8s %3d分  %4d元\n",
               e->route_num, cities[e->from].name,
               cities[e->to].name, e->dep_time, e->arr_time,
               e->duration, e->cost);
        cnt++;
    }
    printf("  共 %d 条航班\n", cnt);
}

/**
 * @brief 交互式添加航班
 */
static void flight_add(void)
{
    char rnum[MAX_ROUTE_NUM], from_name[MAX_NAME], to_name[MAX_NAME];
    char dep[MAX_TIME_STR], arr[MAX_TIME_STR];
    int from, to, dur, cost;
    print_title("添加航班");
    if (!read_route_input(rnum, from_name, to_name, dep, arr, &cost, &from, &to))
        return;
    dur = calc_duration(dep, arr);
    add_edge(PLANE, rnum, from, to, dep, arr, dur, cost);
    printf("  ? 成功添加：%s %s→%s %s-%s %d元\n",
           rnum, from_name, to_name, dep, arr, cost);
    save_data();
}

/**
 * @brief 交互式删除航班（按航班号批量删除）
 */
static void flight_delete(void)
{
    char rnum[MAX_ROUTE_NUM];  int i, found = 0;
    print_title("删除航班");
    printf("  请输入要删除的航班号：");
    scanf("%s", rnum); clear_input();
    for (i = edge_count - 1; i >= 0; i--) {
        if (edge_pool[i].type == PLANE
            && strcmp(edge_pool[i].route_num, rnum) == 0) {
            remove_edge(i); found++;
        }
    }
    if (found) printf("  ? 已删除航班 %s 的 %d 条线路\n", rnum, found);
    else printf("  [错误] 未找到航班 %s！\n", rnum);
    save_data();
}

/**
 * @brief 交互式修改航班（按航班号查找并更新时间/票价）
 */
static void flight_modify(void)
{
    char rnum[MAX_ROUTE_NUM], dep[MAX_TIME_STR], arr[MAX_TIME_STR];
    int i, cost, found = 0;
    print_title("修改航班");
    printf("  请输入要修改的航班号：");
    scanf("%s", rnum); clear_input();
    for (i = 0; i < edge_count; i++) {
        if (edge_pool[i].type != PLANE
            || strcmp(edge_pool[i].route_num, rnum) != 0) continue;
        printf("  当前：%s→%s %s-%s %d元\n",
               cities[edge_pool[i].from].name, cities[edge_pool[i].to].name,
               edge_pool[i].dep_time, edge_pool[i].arr_time, edge_pool[i].cost);
        printf("  新起飞时间(HH:MM)："); scanf("%s", dep); clear_input();
        printf("  新降落时间(HH:MM)："); scanf("%s", arr); clear_input();
        printf("  新票价(元)："); scanf("%d", &cost); clear_input();
        strncpy(edge_pool[i].dep_time, dep, MAX_TIME_STR - 1);
        edge_pool[i].dep_time[MAX_TIME_STR - 1] = '\0';
        strncpy(edge_pool[i].arr_time, arr, MAX_TIME_STR - 1);
        edge_pool[i].arr_time[MAX_TIME_STR - 1] = '\0';
        edge_pool[i].duration = calc_duration(dep, arr);
        edge_pool[i].cost = cost;
        printf("  ? 修改成功！\n"); found++;
    }
    if (!found) printf("  [错误] 未找到航班 %s！\n", rnum);
    save_data();
}

/**
 * @brief 航班管理子菜单循环
 */
static void flight_menu(void)
{
    int choice;
    while (1) {
        print_title("飞机航班管理");
        printf("  1. 查看所有航班\n  2. 添加航班\n");
        printf("  3. 修改航班\n  4. 删除航班\n  0. 返回主菜单\n");
        print_line();
        printf("  请选择操作：");
        if (scanf("%d", &choice) != 1) {
            if (feof(stdin)) return;
            clear_input(); choice = -1;
        } else clear_input();
        switch (choice) {
            case 1: show_flights(); break;
            case 2: flight_add(); break;
            case 3: flight_modify(); break;
            case 4: flight_delete(); break;
            case 0: return;
            default: printf("  [提示] 无效选项，请重新输入！\n");
        }
        pause_screen();
    }
}


/* ==========================================================================
 *  第十二部分：查询功能 —— 最优路线交互式查询
 *
 *  这是系统的核心用户功能：
 *    1. 用户输入出发城市和到达城市
 *    2. 选择优化模式（最快 / 最省钱）
 *    3. 系统调用 Dijkstra 算法求解最优路线
 *    4. 展示路线概览、每段详细信息、总时间和总费用
 * ========================================================================== */

/**
 * @brief 显示当前系统中所有可用城市名称
 *
 * 在查询前显示，帮助用户了解有哪些城市可选。
 */
static void show_available_cities(void)
{
    int i;
    printf("  可用城市：");
    for (i = 0; i < city_count; i++) {
        printf("%s", cities[i].name);
        if (i < city_count - 1) printf("、");
    }
    printf("\n\n");
}

/**
 * @brief 读取路线查询的用户输入
 * @param src 输出：出发城市索引
 * @param dst 输出：到达城市索引
 * @return 查询模式：1=最快，2=最省钱，0=取消/输入无效
 */
static int read_query_input(int *src, int *dst)
{
    char src_name[MAX_NAME], dst_name[MAX_NAME];
    int mode;
    printf("  请输入出发城市：");
    if (scanf("%s", src_name) != 1) { clear_input(); return 0; }
    clear_input();
    printf("  请输入到达城市：");
    if (scanf("%s", dst_name) != 1) { clear_input(); return 0; }
    clear_input();
    *src = find_city(src_name);  *dst = find_city(dst_name);
    if (*src < 0 || *dst < 0) {
        printf("  [错误] 城市名无效！\n"); return 0;
    }
    if (*src == *dst) {
        printf("  [提示] 出发城市与到达城市相同！\n"); return 0;
    }
    printf("\n  请选择查询方式：\n  1. 最快到达\n  2. 最省钱到达\n  请选择：");
    if (scanf("%d", &mode) != 1) { clear_input(); return 0; }
    clear_input();
    return mode;
}

/**
 * @brief 交互式最优路线查询入口
 *
 * 引导用户输入出发/到达城市和优化模式（最快/最省钱），
 * 然后调用 Dijkstra 算法求解并输出结果。
 */
static void query_route(void)
{
    int src, dst, mode;
    print_title("交通咨询查询");
    show_available_cities();
    mode = read_query_input(&src, &dst);
    if (mode == 1) {
        printf("\n  ? 正在计算最快路线（含中转等候时间）...\n");
        dijkstra(src, dst, 0);
    } else if (mode == 2) {
        printf("\n  ? 正在计算最省钱路线...\n");
        dijkstra(src, dst, 1);
    } else if (mode != 0) {
        printf("  [提示] 无效选项！\n");
    }
}


/* ==========================================================================
 *  第十三部分：登录系统与主函数
 *
 *  系统入口流程：
 *    1. login()      —— 管理员登录验证（默认 admin/123456，最多 3 次尝试）
 *    2. init_data()  —— 初始化数据（优先从文件加载，否则加载测试数据）
 *    3. 主菜单循环   —— show_main_menu() + handle_main_choice()
 *    4. 退出前保存   —— handle_main_choice(0) 会调用 save_data()
 * ========================================================================== */

/**
 * @brief 管理员登录验证
 * @return 1=登录成功，0=失败（超过最大尝试次数）
 *
 * 默认凭据：admin / 123456，最多允许 3 次尝试。
 * 注意：这是课程设计项目的简化实现，生产环境应使用加密存储和更安全的认证机制。
 */
static int login(void)
{
    char user[MAX_NAME], pass[MAX_NAME];  int attempts = 3;
    print_title("全国交通咨询模拟系统");
    printf("  管理员登录（默认：admin / 123456）\n\n");
    while (attempts > 0) {
        printf("  用户名：");
        if (scanf("%s", user) != 1) { clear_input(); continue; }
        clear_input();
        printf("  密  码：");
        if (scanf("%s", pass) != 1) { clear_input(); continue; }
        clear_input();
        if (strcmp(user, "admin") == 0 && strcmp(pass, "123456") == 0) {
            printf("\n  ? 登录成功！欢迎使用全国交通咨询系统！\n");
            return 1;
        }
        attempts--;
        printf("  ? 用户名或密码错误！还剩 %d 次机会\n\n", attempts);
    }
    printf("  ? 登录失败次数过多，程序退出。\n");
    return 0;
}

/**
 * @brief 显示主菜单并获取用户选择
 * @return 用户选择的菜单项编号，EOF 时返回 0，无效输入返回 -1
 */
static int show_main_menu(void)
{
    int choice;
    printf("\n");
    print_line();
    printf("  ╔═══════════════════════════════════════╗\n");
    printf("  ║    ? 全国交通咨询模拟系统 ?         ║\n");
    printf("  ╠═══════════════════════════════════════╣\n");
    printf("  ║  1. 城市信息管理                      ║\n");
    printf("  ║  2. 列车时刻表管理                    ║\n");
    printf("  ║  3. 飞机航班管理                      ║\n");
    printf("  ║  4. 交通咨询查询                      ║\n");
    printf("  ║  5. 查看交通网络                      ║\n");
    printf("  ║  0. 退出系统                          ║\n");
    printf("  ╚═══════════════════════════════════════╝\n");
    print_line();
    printf("  请选择操作：");
    if (scanf("%d", &choice) != 1) {
        if (feof(stdin)) return 0;
        clear_input(); return -1;
    }
    clear_input();
    return choice;
}

/**
 * @brief 处理主菜单选择
 * @param choice 用户选择的菜单项编号
 * @return 1=继续运行，0=退出程序
 *
 * 菜单项 0（退出）时会自动保存数据，确保不会丢失修改。
 */
static int handle_main_choice(int choice)
{
    switch (choice) {
        case 1: city_menu(); break;
        case 2: train_menu(); break;
        case 3: flight_menu(); break;
        case 4: query_route(); break;
        case 5: show_cities(); show_trains(); show_flights(); break;
        case 0: save_data();
                printf("\n  ? 感谢使用，再见！\n\n"); return 0;
        default: printf("  [提示] 无效选项，请重新输入！\n");
    }
    if (choice < 1 || choice > 3) pause_screen();
    return 1;
}

/**
 * @brief 初始化系统数据
 *
 * 初始化策略（按优先级）：
 *   1. 尝试从 traffic_data.txt 加载数据
 *   2. 若文件不存在或格式错误，加载内嵌测试数据（8城市/15火车/10航班）
 *   3. 加载测试数据后会自动保存到文件，下次启动直接读取
 */
static void init_data(void)
{
    if (!load_data()) {
        printf("\n  ? 未找到数据文件，正在初始化测试数据...\n");
        init_test_data();
    } else {
        printf("  ? 已从文件加载 %d 个城市、%d 条路线\n",
               city_count, edge_count);
    }
}

/**
 * @brief 程序主入口
 * @return 0 正常退出
 *
 * 整体流程概述：
 *   ┌──────────┐    ┌──────────┐    ┌──────────────┐    ┌──────────┐
 *   │ 管理员登录 │───→│ 数据初始化 │───→│ 主菜单循环    │───→│ 保存退出 │
 *   └──────────┘    └──────────┘    └──────────────┘    └──────────┘
 *
 *   1. login()：验证管理员身份（admin/123456，最多 3 次尝试）
 *   2. init_data()：从文件加载数据，或首次运行时加载测试数据
 *   3. 主循环：显示菜单 → 获取选择 → 执行对应功能 → 循环
 *   4. 退出前：自动保存所有数据到文件
 */
int main(void)
{
    int choice;
    if (!login()) return 0;
    init_data();
    while (1) {
        choice = show_main_menu();
        if (!handle_main_choice(choice)) break;
    }
    return 0;
}
