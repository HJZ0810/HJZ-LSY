/**
 * ╔══════════════════════════════════════════════════════════════════════════╗
 * ║                                                                        ║
 * ║              学 校 超 市 选 址 问 题 — 数 据 结 构 课 程 设 计          ║
 * ║                                                                        ║
 * ╠══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                        ║
 * ║  【问题背景】                                                          ║
 * ║    校园内有多座建筑（教学楼、宿舍、办公楼等），建筑之间由道路连接。     ║
 * ║    需要在某一座建筑处设立超市，使得所有建筑到超市的"加权距离之和"       ║
 * ║    最小——权重为各建筑的"购买力"，体现不同人群的消费频次差异。          ║
 * ║                                                                        ║
 * ║  【核心算法】                                                          ║
 * ║    1. 将校园建模为无向加权图（邻接矩阵存储）                           ║
 * ║    2. Floyd-Warshall 算法求所有顶点对之间的最短路径                     ║
 * ║    3. 对每个候选顶点 i，计算 cost(i) = Σ dist[i][j] × weight[j]       ║
 * ║    4. 选取 cost 最小的顶点作为超市最优选址                             ║
 * ║                                                                        ║
 * ║  【数据结构】                                                          ║
 * ║    Building   — 楼房信息（名称、购买力、类型、有效标志）               ║
 * ║    Graph      — 邻接矩阵 + 最短路径矩阵 + 前驱矩阵                    ║
 * ║                                                                        ║
 * ║  【模块划分】                                                          ║
 * ║    ┌─────────────────────┬──────────────────────────────────────┐      ║
 * ║    │ 常量与数据结构       │ 宏定义、Building、Graph 结构体      │      ║
 * ║    │ 工具函数             │ 格式化输出、清屏、暂停等通用辅助    │      ║
 * ║    │ 图初始化与持久化     │ graph_init / save_data / load_data  │      ║
 * ║    │ 内嵌测试数据         │ load_default_data（12座楼、28条路） │      ║
 * ║    │ Floyd 最短路径       │ floyd 算法核心实现                  │      ║
 * ║    │ 楼房管理             │ 查看/添加/修改/删除楼房             │      ║
 * ║    │ 道路管理             │ 查看/添加/修改/删除道路             │      ║
 * ║    │ 选址分析             │ 最优选址、分析详情、最短路径矩阵    │      ║
 * ║    │ 登录与主菜单         │ 身份验证、主菜单循环                │      ║
 * ║    └─────────────────────┴──────────────────────────────────────┘      ║
 * ║                                                                        ║
 * ║  【编译方式】                                                          ║
 * ║    gcc -std=c99 -Wall -Wextra -Wpedantic -o main main.c               ║
 * ║                                                                        ║
 * ║  【运行环境】C99 标准，支持 Linux / macOS / Windows (MinGW)            ║
 * ║                                                                        ║
 * ╚══════════════════════════════════════════════════════════════════════════╝
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>


/* ═══════════════════════════════════════════════════════════════════════════
 *  第一部分：常量定义
 *
 *  说明：集中管理所有魔法数字，便于后续维护与参数调优。
 *        INF 的选择需保证 Floyd 算法中两数相加不会溢出 int 范围。
 * ═══════════════════════════════════════════════════════════════════════════ */

#define MAX_VERTICES  50                /* 楼房数组的最大容量                */
#define MAX_NAME_LEN  32                /* 楼房名称最大长度（含 '\0' 终止符）*/
#define INF           999999            /* 无穷大：表示两顶点不可达          */
                                        /* 注意：选择 999999 而非 INT_MAX，  */
                                        /*       避免 Floyd 中相加时溢出      */
#define DATA_FILE     "campus_data.dat" /* 数据持久化文件名                  */
#define LOGIN_USER    "admin"           /* 系统登录用户名                    */
#define LOGIN_PASS    "123456"          /* 系统登录密码                      */
#define MAX_ATTEMPTS  3                 /* 登录最大尝试次数                  */


/* ═══════════════════════════════════════════════════════════════════════════
 *  第二部分：数据结构定义
 *
 *  核心设计思想：
 *    - Building 结构体封装单个建筑的全部属性，valid 字段实现"逻辑删除"
 *    - Graph 结构体使用邻接矩阵存储图，同时维护三张二维矩阵：
 *        adj[][]  — 原始邻接矩阵（用户直接编辑的道路距离）
 *        dist[][] — Floyd 计算后的最短路径矩阵（派生数据）
 *        path[][] — 前驱矩阵（用于路径还原，本程序暂未使用还原功能）
 *
 *  空间开销分析（n = MAX_VERTICES = 50）：
 *    - buildings[]: 50 × sizeof(Building) ≈ 50 × 44 = 2200 字节
 *    - adj/dist/path: 3 × 50 × 50 × 4 = 30000 字节
 *    - 总计约 32 KB，对现代系统而言非常轻量
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief 楼房信息结构体
 *
 * 采用"逻辑删除"策略：删除楼房时仅将 valid 置 0，不移动数组元素，
 * 从而保持索引稳定性——邻接矩阵中的边不受删除操作影响（仅清除该楼
 * 的关联边）。
 */
typedef struct {
    char  name[MAX_NAME_LEN];  /* 楼房名称（最长 31 个字符 + '\0'）       */
    int   weight;              /* 购买力权重（正整数，越大表示消费越频繁） */
    int   type;                /* 类型编号: 0-教学 1-宿舍 2-办公 3-其他    */
    int   valid;               /* 有效标志: 1-有效  0-已逻辑删除           */
} Building;

/**
 * @brief 校园图结构（邻接矩阵表示法）
 *
 * 邻接矩阵表示法的优缺点：
 *   优点：查询/修改两点间距离 O(1)；Floyd 算法天然适配
 *   缺点：空间 O(n?)，稀疏图浪费空间
 *
 * 本项目中 n ≤ 50，邻接矩阵完全够用，且 Floyd 实现简洁。
 */
typedef struct {
    Building buildings[MAX_VERTICES];              /* 楼房信息数组          */
    int      adj[MAX_VERTICES][MAX_VERTICES];      /* 原始邻接矩阵          */
    int      dist[MAX_VERTICES][MAX_VERTICES];     /* Floyd 最短路径矩阵     */
    int      path[MAX_VERTICES][MAX_VERTICES];     /* 最短路径前驱矩阵       */
    int      count;                                /* 当前有效楼房数量       */
} Graph;


/* ═══════════════════════════════════════════════════════════════════════════
 *  第三部分：工具函数
 *
 *  这些函数提供格式化输出、清屏、暂停等通用辅助功能，
 *  与核心业务逻辑解耦，可复用于类似终端交互程序。
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  获取楼房类型对应的中文名称
 *
 * @param  type  类型编号（取值 0~3）
 *               0 = 教学楼  1 = 宿舍楼  2 = 办公楼  3 = 其他
 * @return 指向静态字符串的指针；越界时返回 "未知"
 *
 * @note   返回值指向静态存储，调用方无需释放
 */
static const char* get_type_name(int type)
{
    /* 类型名称查找表——利用数组下标直接映射，避免 switch-case */
    static const char* names[] = {
        "教学楼", "宿舍楼", "办公楼", "其他"
    };
    if (type >= 0 && type <= 3) return names[type];
    return "未知";
}

/**
 * @brief  打印一行分隔线（68 个 '-'）
 */
static void print_line(void)
{
    printf("--------------------------------------------"
           "---------------------\n");
}

/**
 * @brief  打印带装饰的标题栏
 *
 * @param  title  标题文本（建议不超过 50 个字符以保持美观）
 */
static void print_title(const char *title)
{
    printf("\n");
    print_line();
    printf("  * %s\n", title);
    print_line();
}

/**
 * @brief  暂停程序，等待用户按 Enter 键继续
 *
 * 设计要点：先清空输入缓冲区中的残留字符（如上次 scanf 未消费的换行符），
 * 再等待用户输入新换行符，避免跳过等待。
 */
static void pause_screen(void)
{
    int c;
    printf("\n  按 Enter 键继续...");
    /* 逐字符读取直到遇到换行符或 EOF，从而清空缓冲区 */
    while ((c = getchar()) != '\n' && c != EOF) { /* 清空残留输入 */ }
}

/**
 * @brief  跨平台清屏
 *
 * Windows 使用 "cls"，Unix/Linux/macOS 使用 "clear"。
 * 通过预处理器宏 _WIN32 自动判断编译平台。
 */
static void clear_screen(void)
{
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}


/* ═══════════════════════════════════════════════════════════════════════════
 *  第四部分：图的初始化与文件持久化
 *
 *  数据持久化采用二进制格式，读写效率高于文本格式。
 *  文件结构：[count:int][buildings[]:Building×50][adj[]:int×2500]
 *
 *  设计权衡：
 *    - 保存完整 buildings[50] 而仅保存前 count 个，是为了保持索引一致
 *    - 读取时校验 count 范围，防止文件损坏导致越界访问
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  初始化图结构
 *
 * 将 Graph 结构体恢复到"空图"状态：
 *   - count = 0
 *   - 所有楼房标记为无效
 *   - 邻接矩阵对角线为 0（自身到自身距离为零），其余为 INF
 *
 * @param  g  指向待初始化的 Graph 结构体（调用方保证非空）
 */
static void graph_init(Graph *g)
{
    int i, j;
    g->count = 0;

    for (i = 0; i < MAX_VERTICES; i++) {
        /* 逐字段初始化楼房信息，避免 memset 的平台依赖问题 */
        g->buildings[i].valid   = 0;
        g->buildings[i].weight  = 0;
        g->buildings[i].type    = 0;
        g->buildings[i].name[0] = '\0';

        /* 初始化邻接矩阵的第 i 行：对角线 0，其余 INF */
        for (j = 0; j < MAX_VERTICES; j++) {
            g->adj[i][j] = (i == j) ? 0 : INF;
        }
    }
}

/**
 * @brief  将图数据持久化到二进制文件
 *
 * 写入顺序严格按 count → buildings[] → adj[][] 排列，
 * load_data 按相同顺序对称读取，保证数据一致性。
 *
 * @param  g  指向待保存的 Graph 结构体（调用方保证非空）
 * @return 1 = 保存成功，0 = 写入失败（文件不可写或磁盘满）
 */
static int save_data(const Graph *g)
{
    FILE *fp = fopen(DATA_FILE, "wb");
    if (!fp) {
        printf("  [错误] 无法打开文件进行保存！\n");
        return 0;
    }

    /*--- 写入楼房数量 ---*/
    if (fwrite(&g->count, sizeof(int), 1, fp) != 1) {
        fclose(fp);
        return 0;
    }

    /*
     * 写入完整 buildings 数组（含无效槽位）
     * 为什么保存全部 50 个而不是仅保存前 count 个？
     * 因为有效楼房可能分散在数组中间（被删除的槽位 valid=0），
     * 保存全部可保持索引不变，邻接矩阵无需调整。
     */
    if (fwrite(g->buildings, sizeof(Building), MAX_VERTICES, fp)
        != (size_t)MAX_VERTICES) {
        fclose(fp);
        return 0;
    }

    /*--- 写入邻接矩阵（50×50 = 2500 个 int） ---*/
    if (fwrite(g->adj, sizeof(int), MAX_VERTICES * MAX_VERTICES, fp)
        != (size_t)(MAX_VERTICES * MAX_VERTICES)) {
        fclose(fp);
        return 0;
    }

    fclose(fp);
    printf("  [成功] 数据已保存到 %s\n", DATA_FILE);
    return 1;
}

/**
 * @brief  从二进制文件加载图数据
 *
 * 与 save_data 对称，按 count → buildings[] → adj[][] 顺序读取。
 * 文件不存在时返回 0，由调用方决定是否加载默认数据。
 *
 * @param  g  指向目标 Graph 结构体（调用方保证非空）
 * @return 1 = 加载成功，0 = 文件不存在或数据损坏
 */
static int load_data(Graph *g)
{
    FILE *fp = fopen(DATA_FILE, "rb");
    int count;

    if (!fp) return 0;  /* 文件不存在，返回失败由调用方处理 */

    /*--- 读取并校验楼房数量，防止损坏文件导致越界 ---*/
    if (fread(&count, sizeof(int), 1, fp) != 1) {
        fclose(fp);
        return 0;
    }
    if (count < 0 || count > MAX_VERTICES) {
        fclose(fp);
        return 0;  /* 数据非法，拒绝加载 */
    }
    g->count = count;

    /*--- 读取楼房信息数组 ---*/
    if (fread(g->buildings, sizeof(Building), MAX_VERTICES, fp)
        != (size_t)MAX_VERTICES) {
        fclose(fp);
        return 0;
    }

    /*--- 读取邻接矩阵 ---*/
    if (fread(g->adj, sizeof(int), MAX_VERTICES * MAX_VERTICES, fp)
        != (size_t)(MAX_VERTICES * MAX_VERTICES)) {
        fclose(fp);
        return 0;
    }

    fclose(fp);
    printf("  [成功] 已从 %s 加载 %d 座楼房数据\n", DATA_FILE, g->count);
    return 1;
}


/* ═══════════════════════════════════════════════════════════════════════════
 *  第五部分：内嵌测试数据
 *
 *  提供一组精心设计的校园地图数据（12 座楼房、28 条道路），
 *  用于程序首次运行时的演示与验证。
 *
 *  图的拓扑特征：
 *    - 12 个顶点、28 条无向边，构成连通图
 *    - 距离范围 100~500 米，模拟真实校园尺度
 *    - 购买力权重范围 40~200，宿舍楼权重最高（学生消费主力）
 *    - 建筑类型覆盖教学、宿舍、办公、其他四类
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  加载默认测试数据到图结构
 *
 * 硬编码 12 座楼房的基本信息和 28 条双向道路，
 * 构成一个连通的校园无向图，可直接用于算法验证。
 *
 * @param  g  指向目标 Graph 结构体（调用方保证非空）
 */
static void load_default_data(Graph *g)
{
    /*--- 12 座楼房的名称、购买力权重、类型 ---*/
    const char *names[] = {
        "第一教学楼", "第二教学楼", "第三教学楼",
        "学生宿舍1号", "学生宿舍2号", "学生宿舍3号",
        "行政办公楼", "图书馆", "实验楼",
        "体育馆", "食堂", "学生活动中心"
    };
    const int weights[] = {
        80, 70, 75,     /* 教学楼：中等权重 */
        200, 180, 190,  /* 宿舍楼：最高权重（学生消费主力） */
        50,             /* 办公楼：较低权重 */
        120, 60,        /* 图书馆、实验楼 */
        40, 150, 90     /* 体育馆、食堂、活动中心 */
    };
    const int types[]   = {
        0, 0, 0,  /* 教学楼 */
        1, 1, 1,  /* 宿舍楼 */
        2,        /* 办公楼 */
        3, 0,     /* 图书馆(其他)、实验楼(教学) */
        3, 3, 3   /* 体育馆、食堂、活动中心(其他) */
    };

    int i, j, n = 12;

    /*
     * 道路连接表：每行 {起点索引, 终点索引, 距离(米)}
     * 共 28 条道路，构成连通图
     */
    const int roads[][3] = {
        {0, 1, 200},  {0, 3, 350},  {0, 7, 300},  {0, 10, 500},
        {1, 2, 180},  {1, 4, 400},  {1, 7, 250},
        {2, 5, 350},  {2, 8, 150},  {2, 7, 400},
        {3, 4, 120},  {3, 10, 200}, {3, 11, 300},
        {4, 5, 100},  {4, 10, 250}, {4, 9, 450},
        {5, 8, 280},  {5, 9, 300},  {5, 10, 350},
        {6, 0, 400},  {6, 1, 350},  {6, 7, 200},
        {7, 10, 450}, {7, 11, 350},
        {8, 9, 350},  {9, 11, 200},
        {10, 11, 150}, {6, 11, 500}
    };
    int road_count = (int)(sizeof(roads) / sizeof(roads[0]));

    /*--- 步骤 1：初始化图结构 ---*/
    graph_init(g);
    g->count = n;

    /*--- 步骤 2：填充楼房属性信息 ---*/
    for (i = 0; i < n; i++) {
        strncpy(g->buildings[i].name, names[i], MAX_NAME_LEN - 1);
        g->buildings[i].name[MAX_NAME_LEN - 1] = '\0';  /* 确保终止符 */
        g->buildings[i].weight = weights[i];
        g->buildings[i].type   = types[i];
        g->buildings[i].valid  = 1;
    }

    /*--- 步骤 3：初始化邻接矩阵（对角线 0，其余 INF） ---*/
    for (i = 0; i < n; i++)
        for (j = 0; j < n; j++)
            g->adj[i][j] = (i == j) ? 0 : INF;

    /*--- 步骤 4：填入双向道路（无向图，矩阵对称赋值） ---*/
    for (i = 0; i < road_count; i++) {
        int u = roads[i][0], v = roads[i][1], d = roads[i][2];
        g->adj[u][v] = d;
        g->adj[v][u] = d;  /* 无向图：u→v 与 v→u 距离相同 */
    }

    printf("  [成功] 已加载默认测试数据（12座楼房）\n");
}


/* ═══════════════════════════════════════════════════════════════════════════
 *  第六部分：Floyd-Warshall 全源最短路径算法
 *
 *  这是本项目的核心算法，用于计算图中任意两点之间的最短路径。
 *
 *  【算法原理】
 *    基于动态规划思想，设 dist[k][i][j] 表示"只经过前 k 个顶点作为
 *    中转时，从 i 到 j 的最短路径"，则有状态转移方程：
 *
 *      dist[k][i][j] = min(dist[k-1][i][j],
 *                          dist[k-1][i][k] + dist[k-1][k][j])
 *
 *    由于 dist[k] 只依赖 dist[k-1]，可以原地更新（滚动数组），
 *    从而将三维数组压缩为二维，即本代码中的 dist[][]。
 *
 *  【算法步骤】
 *    1. 初始化：dist = adj（直接距离），path 记录直接前驱
 *    2. 三重循环：外层枚举中转点 k，内层枚举起点 i 和终点 j
 *    3. 松弛操作：若 i→k→j 比 i→j 更短，则更新 dist[i][j]
 *    4. 更新前驱：path[i][j] = path[k][j]（j 的前驱变为 k 路径上的前驱）
 *
 *  【复杂度分析】
 *    时间复杂度：O(n?) — 三重嵌套循环，每层 n 次
 *    空间复杂度：O(n?) — 三张 n×n 矩阵（adj/dist/path）
 *
 *  【适用场景】
 *    稠密图（边数接近 n?）时效率最佳；稀疏图可考虑 Dijkstra × n 次。
 *    本项目 n ≤ 50，Floyd 的 O(n?) = 125,000 次操作，完全可接受。
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  Floyd-Warshall 全源最短路径算法
 *
 * 执行后 Graph 中的 dist[][] 和 path[][] 矩阵将被更新为最短路径结果。
 *
 * @param  g  指向 Graph 结构体（调用方保证非空，且 count > 0）
 *
 * @note   时间复杂度 O(n?)，空间复杂度 O(n?)
 * @note   path[][] 中存储的是"前驱顶点"，可用于路径还原
 *         （本程序仅展示距离，未实现路径还原功能）
 */
static void floyd(Graph *g)
{
    int i, j, k, n = g->count;

    /*
     * 步骤 1：初始化
     *   - dist[][] 复制邻接矩阵的原始距离
     *   - path[][] 记录直接前驱：若 i→j 有边，则 j 的前驱为 i
     */
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            g->dist[i][j] = g->adj[i][j];
            g->path[i][j] = (i != j && g->adj[i][j] < INF) ? i : -1;
        }
    }

    /*
     * 步骤 2：核心松弛——三重循环
     *
     *   外层循环枚举中转顶点 k（从 0 到 n-1）
     *   内层双循环枚举所有顶点对 (i, j)
     *
     *   对于每一对 (i, j)，检查"经过 k 中转"是否比"当前最短路径"更短：
     *     若 dist[i][k] + dist[k][j] < dist[i][j]
     *     则更新 dist[i][j]，并将 j 的前驱更新为 k 路径上的前驱
     *
     *   为什么先判断 dist[i][k] < INF && dist[k][j] < INF？
     *   防止两个 INF 相加导致整数溢出（虽然本例 INF=999999 不会溢出，
     *   但这是良好的防御性编程习惯）
     */
    for (k = 0; k < n; k++) {
        for (i = 0; i < n; i++) {
            for (j = 0; j < n; j++) {
                if (g->dist[i][k] < INF && g->dist[k][j] < INF) {
                    int new_dist = g->dist[i][k] + g->dist[k][j];
                    if (new_dist < g->dist[i][j]) {
                        g->dist[i][j] = new_dist;
                        g->path[i][j] = g->path[k][j];
                        /*
                         * 前驱更新逻辑：
                         *   更新后 i→j 的最短路径为 i→...→k→...→j
                         *   j 的直接前驱变为"k→j 路径上 j 的前驱"
                         */
                    }
                }
            }
        }
    }
}


/* ═══════════════════════════════════════════════════════════════════════════
 *  第七部分：楼房索引查找
 *
 *  由于采用"逻辑删除"策略，有效楼房在 buildings[] 中不连续分布。
 *  用户界面使用"编号"（从 1 开始的连续序号），而内部存储使用数组
 *  下标（0-based）。此函数负责两者之间的映射。
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  根据用户编号查找有效楼房的内部数组索引
 *
 * 遍历 buildings 数组，跳过已删除的楼房（valid == 0），
 * 计数第 id 个有效楼房并返回其数组下标。
 *
 * @param  g   指向 Graph 结构体（调用方保证非空）
 * @param  id  用户编号（1-based，即第 1 座楼、第 2 座楼...）
 * @return 有效楼房的数组索引（0-based），未找到返回 -1
 *
 * @note   时间复杂度 O(n)，n 为 MAX_VERTICES
 */
static int find_building_index(const Graph *g, int id)
{
    int i, count = 0;
    for (i = 0; i < MAX_VERTICES; i++) {
        if (g->buildings[i].valid) {
            count++;
            if (count == id) return i;  /* 找到第 id 个有效楼房 */
        }
    }
    return -1;  /* 编号超出有效楼房数量 */
}


/* ═══════════════════════════════════════════════════════════════════════════
 *  第八部分：菜单 1 —— 查看所有楼房
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  以表格形式显示所有有效楼房的信息
 *
 * 输出列：编号（用户视角的 1-based 序号）、名称、类型、购买力权重
 *
 * @param  g  指向 Graph 结构体（调用方保证非空）
 */
static void show_buildings(const Graph *g)
{
    int i, idx = 0;
    print_title("所有楼房信息");
    printf("  %-4s  %-16s  %-8s  %-8s\n", "编号", "名称", "类型", "购买力");
    print_line();

    /*
     * 遍历整个数组，仅输出 valid == 1 的楼房。
     * idx 作为用户可见的连续编号，与内部索引 i 解耦。
     */
    for (i = 0; i < MAX_VERTICES; i++) {
        if (g->buildings[i].valid) {
            idx++;
            printf("  %-4d  %-16s  %-8s  %d\n",
                   idx,
                   g->buildings[i].name,
                   get_type_name(g->buildings[i].type),
                   g->buildings[i].weight);
        }
    }

    print_line();
    printf("  共 %d 座楼房\n", g->count);
}


/* ═══════════════════════════════════════════════════════════════════════════
 *  第九部分：菜单 2 —— 查看所有道路
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  显示图中所有有效的道路（边）
 *
 * 由于是无向图，只遍历邻接矩阵上三角（j > i），每条边仅显示一次。
 *
 * @param  g  指向 Graph 结构体（调用方保证非空）
 */
static void show_roads(const Graph *g)
{
    int i, j, count = 0;
    print_title("所有道路信息");
    printf("  %-16s  <->  %-16s  距离(米)\n", "起点", "终点");
    print_line();

    /*
     * 遍历上三角矩阵（j > i），避免无向图的边重复显示。
     * 判断条件：
     *   - 两端楼房均有效（valid == 1）
     *   - 距离 > 0 且 < INF（排除对角线和不可达）
     */
    for (i = 0; i < g->count; i++) {
        for (j = i + 1; j < g->count; j++) {
            if (g->buildings[i].valid && g->buildings[j].valid &&
                g->adj[i][j] > 0 && g->adj[i][j] < INF) {
                printf("  %-16s  <->  %-16s  %d\n",
                       g->buildings[i].name,
                       g->buildings[j].name,
                       g->adj[i][j]);
                count++;
            }
        }
    }

    print_line();
    printf("  共 %d 条道路\n", count);
}


/* ═══════════════════════════════════════════════════════════════════════════
 *  第十部分：菜单 3 —— 添加楼房
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  交互式添加一座新楼房
 *
 * 操作流程：
 *   1. 检查楼房数量是否已达上限
 *   2. 线性查找第一个空闲槽位（valid == 0）
 *   3. 读取用户输入的名称、类型、购买力
 *   4. 校验参数合法性
 *   5. 写入槽位，count++，自动保存
 *
 * @param  g  指向 Graph 结构体（调用方保证非空）
 */
static void add_building(Graph *g)
{
    int type, weight;
    char name[MAX_NAME_LEN];
    int slot = -1, i;

    print_title("添加新楼房");

    /*--- 容量检查 ---*/
    if (g->count >= MAX_VERTICES) {
        printf("  [错误] 楼房数量已达上限 %d！\n", MAX_VERTICES);
        return;
    }

    /*
     * 线性查找空闲槽位
     * 逻辑删除策略下，空闲槽位可能出现在数组任意位置
     * （例如删除了第 3 座楼后，索引 2 处变为 valid=0）
     */
    for (i = 0; i < MAX_VERTICES; i++) {
        if (!g->buildings[i].valid) {
            slot = i;
            break;
        }
    }

    /*--- 读取用户输入 ---*/
    printf("  请输入楼房名称: ");
    if (scanf("%31s", name) != 1) {
        printf("  [错误] 输入无效！\n");
        return;
    }
    printf("  请输入楼房类型 (0-教学楼 1-宿舍楼 2-办公楼 3-其他): ");
    if (scanf("%d", &type) != 1) {
        printf("  [错误] 输入无效！\n");
        return;
    }
    printf("  请输入购买力权重 (正整数): ");
    if (scanf("%d", &weight) != 1) {
        printf("  [错误] 输入无效！\n");
        return;
    }

    /*--- 参数校验 ---*/
    if (type < 0 || type > 3 || weight <= 0) {
        printf("  [错误] 输入参数无效！\n");
        return;
    }

    /*--- 写入楼房数据 ---*/
    strncpy(g->buildings[slot].name, name, MAX_NAME_LEN - 1);
    g->buildings[slot].name[MAX_NAME_LEN - 1] = '\0';
    g->buildings[slot].type   = type;
    g->buildings[slot].weight = weight;
    g->buildings[slot].valid  = 1;
    g->count++;

    printf("  [成功] 已添加楼房: %s\n", name);
    save_data(g);  /* 自动持久化，防止数据丢失 */
}


/* ═══════════════════════════════════════════════════════════════════════════
 *  第十一部分：菜单 4 —— 修改楼房
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  交互式修改已有楼房的信息
 *
 * 支持修改名称、类型、购买力三项属性。
 * 输入 "-1" 表示保持原值不变，提供灵活的局部更新能力。
 *
 * @param  g  指向 Graph 结构体（调用方保证非空）
 */
static void modify_building(Graph *g)
{
    int id, idx, type, weight;
    char name[MAX_NAME_LEN];

    /* 先展示当前楼房列表，方便用户选择编号 */
    show_buildings(g);
    print_title("修改楼房信息");

    printf("  请输入要修改的楼房编号: ");
    if (scanf("%d", &id) != 1) return;
    idx = find_building_index(g, id);
    if (idx < 0) {
        printf("  [错误] 编号无效！\n");
        return;
    }

    /*--- 修改名称 ---*/
    printf("  当前名称: %s\n", g->buildings[idx].name);
    printf("  请输入新名称 (输入 -1 保持不变): ");
    if (scanf("%31s", name) != 1) return;
    if (strcmp(name, "-1") != 0) {
        strncpy(g->buildings[idx].name, name, MAX_NAME_LEN - 1);
        g->buildings[idx].name[MAX_NAME_LEN - 1] = '\0';
    }

    /*--- 修改类型 ---*/
    printf("  当前类型: %s\n", get_type_name(g->buildings[idx].type));
    printf("  请输入新类型 (0-3, 输入-1保持不变): ");
    if (scanf("%d", &type) != 1) return;
    if (type >= 0 && type <= 3) g->buildings[idx].type = type;

    /*--- 修改购买力 ---*/
    printf("  当前购买力: %d\n", g->buildings[idx].weight);
    printf("  请输入新购买力 (输入-1保持不变): ");
    if (scanf("%d", &weight) != 1) return;
    if (weight > 0) g->buildings[idx].weight = weight;

    printf("  [成功] 楼房信息已更新！\n");
    save_data(g);
}


/* ═══════════════════════════════════════════════════════════════════════════
 *  第十二部分：菜单 5 —— 删除楼房
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  交互式删除一座楼房
 *
 * 删除操作包含三个关键步骤：
 *   1. 清除该楼房在邻接矩阵中的所有关联边（防止孤立边残留）
 *   2. 将 valid 标志置 0（逻辑删除，保持索引稳定）
 *   3. count-- 并自动保存
 *
 * 为什么要清除关联边？
 *   若不清除，Floyd 算法仍会通过这些"幽灵边"计算路径，
 *   导致结果错误（一条边的某一端已不存在，但距离仍然有效）。
 *
 * @param  g  指向 Graph 结构体（调用方保证非空）
 */
static void delete_building(Graph *g)
{
    int id, idx, confirm, i;

    show_buildings(g);
    print_title("删除楼房");

    printf("  请输入要删除的楼房编号: ");
    if (scanf("%d", &id) != 1) return;
    idx = find_building_index(g, id);
    if (idx < 0) {
        printf("  [错误] 编号无效！\n");
        return;
    }

    /*--- 二次确认，防止误删 ---*/
    printf("  确认删除 [%s]？(1-确认 / 0-取消): ",
           g->buildings[idx].name);
    if (scanf("%d", &confirm) != 1) return;
    if (confirm != 1) {
        printf("  已取消删除。\n");
        return;
    }

    printf("  [成功] 已删除楼房: %s\n", g->buildings[idx].name);

    /*
     * 清除关联边：将该楼在邻接矩阵中的整行整列置为 INF
     * 同时恢复对角线为 0（自身到自身距离为零）
     */
    for (i = 0; i < MAX_VERTICES; i++) {
        g->adj[idx][i] = INF;
        g->adj[i][idx] = INF;
    }
    g->adj[idx][idx] = 0;

    /* 逻辑删除：仅标记无效，不移动数组元素 */
    g->buildings[idx].valid = 0;
    g->count--;

    save_data(g);
}


/* ═══════════════════════════════════════════════════════════════════════════
 *  第十三部分：菜单 6 —— 修改道路距离
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  交互式管理道路（支持添加、修改、删除三种操作）
 *
 * 操作说明：
 *   - "add"    ：新增一条道路（若已存在则覆盖）
 *   - "modify" ：修改已有道路的距离值
 *   - "delete" ：删除一条道路（将距离置为 INF）
 *
 * 由于是无向图，每次操作都对 adj[u][v] 和 adj[v][u] 对称赋值。
 *
 * @param  g  指向 Graph 结构体（调用方保证非空）
 */
static void modify_road(Graph *g)
{
    int u_id, v_id, u_idx, v_idx, dist;
    char action[16];

    show_roads(g);
    print_title("修改道路距离");

    printf("  操作 (add/modify/delete): ");
    if (scanf("%15s", action) != 1) return;

    if (strcmp(action, "add") == 0 || strcmp(action, "modify") == 0) {
        /*--- 添加 / 修改道路 ---*/
        show_buildings(g);
        printf("  请输入起点编号: ");
        if (scanf("%d", &u_id) != 1) return;
        printf("  请输入终点编号: ");
        if (scanf("%d", &v_id) != 1) return;
        printf("  请输入距离 (米): ");
        if (scanf("%d", &dist) != 1) return;

        u_idx = find_building_index(g, u_id);
        v_idx = find_building_index(g, v_id);

        /* 参数校验：编号有效、不能自环、距离必须为正 */
        if (u_idx < 0 || v_idx < 0 || u_idx == v_idx || dist <= 0) {
            printf("  [错误] 输入无效！\n");
            return;
        }

        /* 无向图：对称赋值 */
        g->adj[u_idx][v_idx] = dist;
        g->adj[v_idx][u_idx] = dist;
        printf("  [成功] 已设置 %s <-> %s 距离为 %d 米\n",
               g->buildings[u_idx].name,
               g->buildings[v_idx].name, dist);

    } else if (strcmp(action, "delete") == 0) {
        /*--- 删除道路 ---*/
        show_buildings(g);
        printf("  请输入起点编号: ");
        if (scanf("%d", &u_id) != 1) return;
        printf("  请输入终点编号: ");
        if (scanf("%d", &v_id) != 1) return;

        u_idx = find_building_index(g, u_id);
        v_idx = find_building_index(g, v_id);
        if (u_idx < 0 || v_idx < 0) {
            printf("  [错误] 编号无效！\n");
            return;
        }

        /* 删除道路：距离置为 INF（不可达），无向图对称清除 */
        g->adj[u_idx][v_idx] = INF;
        g->adj[v_idx][u_idx] = INF;
        printf("  [成功] 已删除 %s <-> %s 之间的道路\n",
               g->buildings[u_idx].name,
               g->buildings[v_idx].name);

    } else {
        printf("  [错误] 未知操作！\n");
        return;
    }

    save_data(g);
}


/* ═══════════════════════════════════════════════════════════════════════════
 *  第十四部分：菜单 7 —— 求最优选址（核心业务逻辑）
 *
 *  【选址模型】
 *    目标函数：cost(i) = Σ dist[i][j] × weight[j]  （对所有 j ≠ i）
 *
 *    其中：
 *      dist[i][j] = 从顶点 i 到顶点 j 的最短路径距离（由 Floyd 计算）
 *      weight[j]  = 顶点 j 的购买力权重
 *
 *    含义：若超市建在 i 处，所有其他建筑 j 的人来超市的"出行成本"
 *    为 dist[i][j] × weight[j]（距离越远、购买力越高，成本越大）。
 *    选取 cost 最小的 i 即为最优选址。
 *
 *  【不可达惩罚】
 *    若 i 到 j 不可达（dist[i][j] ≥ INF），施加 1e12 的惩罚值，
 *    确保全连通图的候选位置优先于存在不可达顶点的位置。
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  计算加权距离之和最小的最优超市选址
 *
 * 遍历所有有效顶点，计算每个顶点的加权距离和，返回最小值对应的索引。
 *
 * @param  g         指向 Graph 结构体（dist[][] 需已通过 floyd() 计算）
 * @param  min_cost  输出参数：最优加权距离和（可为 NULL 表示不关心）
 * @return 最优顶点的内部数组索引；无有效数据时返回 -1
 *
 * @note   时间复杂度 O(n?)，空间复杂度 O(1)
 */
static int find_best_location(const Graph *g, double *min_cost)
{
    int i, j, best = -1;
    double min_sum = 1e18;  /* 初始化为极大值，确保首次比较必定更新 */

    for (i = 0; i < g->count; i++) {
        double sum = 0.0;
        if (!g->buildings[i].valid) continue;  /* 跳过已删除的顶点 */

        /*
         * 计算顶点 i 的加权距离和：
         *   cost(i) = Σ dist[i][j] × weight[j]  (j ≠ i)
         *
         * 不可达时施加大额惩罚（1e12），使全连通图优先
         */
        for (j = 0; j < g->count; j++) {
            if (!g->buildings[j].valid || i == j) continue;
            if (g->dist[i][j] >= INF) {
                sum += 1e12;  /* 不可达惩罚 */
            } else {
                sum += (double)g->dist[i][j] * g->buildings[j].weight;
            }
        }

        if (sum < min_sum) {
            min_sum = sum;
            best = i;
        }
    }

    if (min_cost) *min_cost = min_sum;
    return best;
}

/**
 * @brief  菜单 7 入口：执行 Floyd 算法并展示最优选址结果
 *
 * 流程：调用 floyd() → 调用 find_best_location() → 格式化输出推荐框
 *
 * @param  g  指向 Graph 结构体（调用方保证非空）
 */
static void solve_best_location(Graph *g)
{
    int best_idx;
    double min_cost;

    print_title("最优超市选址分析");
    printf("  正在计算最短路径（Floyd算法）...\n");

    /*--- 步骤 1：运行 Floyd 算法，计算全源最短路径 ---*/
    floyd(g);

    printf("  正在计算各楼加权距离之和...\n\n");

    /*--- 步骤 2：遍历所有候选位置，找到最优解 ---*/
    best_idx = find_best_location(g, &min_cost);
    if (best_idx < 0) {
        printf("  [错误] 没有有效楼房数据！\n");
        return;
    }

    /*--- 步骤 3：以醒目框体展示推荐结果 ---*/
    printf("  +-------------------------------------------+\n");
    printf("  |        *** 最优选址结果 ***               |\n");
    printf("  |                                           |\n");
    printf("  |  推荐位置: %-29s|\n", g->buildings[best_idx].name);
    printf("  |  楼房类型: %-29s|\n",
           get_type_name(g->buildings[best_idx].type));
    printf("  |  购买力权重: %-27d|\n",
           g->buildings[best_idx].weight);
    printf("  |  加权距离和: %-27.0f|\n", min_cost);
    printf("  |                                           |\n");
    printf("  +-------------------------------------------+\n");
}


/* ═══════════════════════════════════════════════════════════════════════════
 *  第十五部分：菜单 8 —— 选址分析详情
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  展示完整的选址分析报告
 *
 * 包含两部分：
 *   1. 所有候选位置按加权距离排序的排名表（选择排序）
 *   2. 最优位置到各楼的最短距离明细
 *
 * @param  g  指向 Graph 结构体（调用方保证非空）
 */
static void show_analysis_detail(Graph *g)
{
    int i, j, best_idx;
    double min_cost;
    double costs[MAX_VERTICES];  /* 每个顶点的加权距离和 */

    print_title("选址分析详情");

    /*--- 步骤 1：运行 Floyd 算法 ---*/
    floyd(g);

    /*--- 步骤 2：找到最优位置 ---*/
    best_idx = find_best_location(g, &min_cost);
    if (best_idx < 0) {
        printf("  [错误] 没有有效楼房数据！\n");
        return;
    }

    /*--- 步骤 3：计算每个有效顶点的加权距离和 ---*/
    for (i = 0; i < g->count; i++) {
        costs[i] = 0.0;
        if (!g->buildings[i].valid) continue;
        for (j = 0; j < g->count; j++) {
            if (!g->buildings[j].valid || i == j) continue;
            costs[i] += (g->dist[i][j] < INF) ?
                (double)g->dist[i][j] * g->buildings[j].weight : 1e12;
        }
    }

    /*
     * 步骤 4：输出排名表
     *
     * 使用简单选择排序：每轮从未使用的顶点中选取 cost 最小者输出。
     * 数据规模 n ≤ 50，选择排序 O(n?) 完全够用，无需更复杂的排序算法。
     */
    printf("  %-4s  %-16s  %-8s  %-10s  %-14s  %-4s\n",
           "排名", "楼房名称", "类型", "购买力", "加权距离和", "推荐");
    print_line();

    {
        int used[MAX_VERTICES] = {0};  /* 标记已输出的顶点 */
        int rank;

        for (rank = 1; rank <= g->count; rank++) {
            int best_i = -1;
            double best_val = 1e18;

            /* 在未使用的有效顶点中找 cost 最小者 */
            for (i = 0; i < g->count; i++) {
                if (!g->buildings[i].valid || used[i]) continue;
                if (costs[i] < best_val) {
                    best_val = costs[i];
                    best_i = i;
                }
            }
            if (best_i < 0) break;

            used[best_i] = 1;
            printf("  %-4d  %-16s  %-8s  %-10d  %-14.0f  %s\n",
                   rank,
                   g->buildings[best_i].name,
                   get_type_name(g->buildings[best_i].type),
                   g->buildings[best_i].weight,
                   costs[best_i],
                   (best_i == best_idx) ? "***" : "");
        }
    }

    /*
     * 步骤 5：输出最优位置到各楼的距离明细
     *
     * 展示最短距离、购买力、加权距离三项数据，
     * 帮助用户理解最优解的"为什么"——哪些楼贡献了大部分加权距离。
     */
    print_line();
    printf("\n  最优位置 [%s] 到各楼的最短距离:\n\n",
           g->buildings[best_idx].name);
    printf("  %-16s  %-12s  %-10s  %-14s\n",
           "目标楼房", "最短距离(米)", "购买力", "加权距离");
    print_line();

    for (j = 0; j < g->count; j++) {
        if (!g->buildings[j].valid || j == best_idx) continue;
        if (g->dist[best_idx][j] < INF) {
            printf("  %-16s  %-12d  %-10d  %-14.0f\n",
                   g->buildings[j].name,
                   g->dist[best_idx][j],
                   g->buildings[j].weight,
                   (double)g->dist[best_idx][j] * g->buildings[j].weight);
        } else {
            printf("  %-16s  不可达        %-10d  --\n",
                   g->buildings[j].name,
                   g->buildings[j].weight);
        }
    }

    print_line();
    printf("  加权距离总和: %.0f\n", min_cost);
}


/* ═══════════════════════════════════════════════════════════════════════════
 *  第十六部分：菜单 9 —— 最短路径矩阵
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  打印 Floyd 算法计算后的全源最短路径距离矩阵
 *
 * 输出为 n×n 的方阵，行号为起点编号，列号为终点编号。
 * INF 显示为 "INF"，表示两顶点之间不可达。
 *
 * @param  g  指向 Graph 结构体（调用方保证非空）
 */
static void show_dist_matrix(Graph *g)
{
    int i, j;
    print_title("所有顶点间最短路径矩阵");

    /*--- 运行 Floyd 算法，确保 dist[][] 为最新结果 ---*/
    floyd(g);

    /*--- 打印列标题（顶点编号） ---*/
    printf("  %8s", "");
    for (j = 0; j < g->count; j++)
        printf("  %4d", j + 1);
    printf("\n");

    /*--- 打印矩阵内容 ---*/
    for (i = 0; i < g->count; i++) {
        printf("  %4d%-4s", i + 1, "");  /* 行标题 */
        for (j = 0; j < g->count; j++) {
            if (g->dist[i][j] >= INF)
                printf("    INF");
            else
                printf("  %4d", g->dist[i][j]);
        }
        printf("\n");
    }
}


/* ═══════════════════════════════════════════════════════════════════════════
 *  第十七部分：登录系统
 *
 *  简单的身份验证机制，防止未授权用户操作系统数据。
 *  支持最多 MAX_ATTEMPTS 次尝试，超限后程序自动退出。
 *
 *  安全说明：密码以明文存储和比对，仅适用于课程设计演示场景，
 *  生产环境应使用哈希加密存储。
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  用户身份验证
 *
 * 支持最多 MAX_ATTEMPTS（3）次尝试，验证通过返回 1。
 * 用户名和密码分别与宏 LOGIN_USER、LOGIN_PASS 比较。
 *
 * @return 1 = 登录成功，0 = 登录失败（超限或输入错误）
 */
static int login(void)
{
    char user[64], pass[64];
    int attempt;

    clear_screen();
    printf("\n");
    printf("  +===========================================+\n");
    printf("  |     学校超市选址系统 - 用户登录           |\n");
    printf("  +===========================================+\n\n");

    for (attempt = 0; attempt < MAX_ATTEMPTS; attempt++) {
        printf("  用户名: ");
        if (scanf("%63s", user) != 1) return 0;
        printf("  密  码: ");
        if (scanf("%63s", pass) != 1) return 0;

        if (strcmp(user, LOGIN_USER) == 0 &&
            strcmp(pass, LOGIN_PASS) == 0) {
            printf("\n  [成功] 登录成功！欢迎使用系统。\n");
            pause_screen();
            return 1;
        }
        printf("  [错误] 用户名或密码错误！还剩 %d 次机会\n\n",
               MAX_ATTEMPTS - attempt - 1);
    }

    printf("  [错误] 登录失败次数过多，系统退出。\n");
    return 0;
}


/* ═══════════════════════════════════════════════════════════════════════════
 *  第十八部分：主菜单
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  显示主菜单界面
 *
 * 包含 10 个选项（0~9），覆盖楼房管理、道路管理、选址分析等全部功能。
 */
static void show_menu(void)
{
    clear_screen();
    printf("\n");
    printf("  +=============================================+\n");
    printf("  |     学校超市选址问题 - 数据结构课程设计     |\n");
    printf("  +=============================================+\n");
    printf("  |   1. 查看所有楼房                           |\n");
    printf("  |   2. 查看所有道路                           |\n");
    printf("  |   3. 添加楼房                               |\n");
    printf("  |   4. 修改楼房信息                           |\n");
    printf("  |   5. 删除楼房                               |\n");
    printf("  |   6. 修改道路距离                           |\n");
    printf("  |   7. 求最优选址                             |\n");
    printf("  |   8. 选址分析详情                           |\n");
    printf("  |   9. 显示最短路径矩阵                       |\n");
    printf("  |   0. 退出系统                               |\n");
    printf("  +=============================================+\n");
    printf("  请输入选项 (0-9): ");
}


/* ═══════════════════════════════════════════════════════════════════════════
 *  第十九部分：主函数 —— 程序入口
 *
 *  整体流程概述：
 *    ┌──────────────────────────────────────────────────────┐
 *    │  1. 登录验证（最多 3 次尝试）                        │
 *    │       ↓                                              │
 *    │  2. 初始化图结构 → 尝试加载文件数据                  │
 *    │       ↓ （文件不存在时）                              │
 *    │  3. 加载默认测试数据（12 座楼、28 条路）             │
 *    │       ↓                                              │
 *    │  4. 进入主菜单循环（switch-case 分发）               │
 *    │       ↓                                              │
 *    │  5. 退出时自动保存数据                               │
 *    └──────────────────────────────────────────────────────┘
 * ═══════════════════════════════════════════════════════════════════════════ */

/**
 * @brief  程序入口
 *
 * @return 0 = 正常退出，1 = 登录失败退出
 */
int main(void)
{
    Graph g;       /* 全局唯一的图结构实例 */
    int choice;    /* 用户菜单选择 */

    /*--- 步骤 1：登录验证 ---*/
    if (!login()) return 1;

    /*--- 步骤 2：初始化并加载数据 ---*/
    graph_init(&g);

    /*
     * 数据加载策略：优先从文件加载，文件不存在时使用默认测试数据。
     * 这样设计的好处：
     *   - 首次运行自动填充示例数据，用户可直接体验功能
     *   - 后续运行自动恢复上次保存的数据，保证数据连续性
     */
    if (!load_data(&g)) load_default_data(&g);

    /*--- 步骤 3：主菜单循环 ---*/
    while (1) {
        show_menu();

        if (scanf("%d", &choice) != 1) {
            /*
             * 输入非数字时的防御处理：
             *   scanf 返回 0 表示匹配失败，此时输入缓冲区中残留的
             *   非数字字符会导致后续 scanf 持续失败（死循环）。
             *   因此必须手动清空缓冲区。
             */
            while (getchar() != '\n') { /* 跳过所有非换行字符 */ }
            printf("  [错误] 请输入数字！\n");
            pause_screen();
            continue;
        }

        switch (choice) {
            case 1: show_buildings(&g);        pause_screen(); break;
            case 2: show_roads(&g);            pause_screen(); break;
            case 3: add_building(&g);          pause_screen(); break;
            case 4: modify_building(&g);       pause_screen(); break;
            case 5: delete_building(&g);       pause_screen(); break;
            case 6: modify_road(&g);           pause_screen(); break;
            case 7: solve_best_location(&g);   pause_screen(); break;
            case 8: show_analysis_detail(&g);  pause_screen(); break;
            case 9: show_dist_matrix(&g);      pause_screen(); break;
            case 0:
                /*--- 退出前保存数据，确保用户操作不丢失 ---*/
                save_data(&g);
                printf("  再见！感谢使用本系统。\n");
                return 0;
            default:
                printf("  [错误] 无效选项，请重新输入！\n");
                pause_screen();
                break;
        }
    }

    return 0;  /* 理论上不可达，但保持良好的编码习惯 */
}
