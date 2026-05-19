/*
 * ╔══════════════════════════════════════════════════════════════════════════╗
 * ║                                                                        ║
 * ║          ██████╗ ██████╗ ██╗████████╗██╗ ██████╗ █████╗ ██╗            ║
 * ║         ██╔════╝ ██╔══██╗██║╚══██╔══╝██║██╔════╝██╔══██╗██║            ║
 * ║         ██║      ██████╔╝██║   ██║   ██║██║     ███████║██║            ║
 * ║         ██║      ██╔═══╝ ██║   ██║   ██║██║     ██╔══██║██║            ║
 * ║         ╚██████╗ ██║     ██║   ██║   ██║╚██████╗██║  ██║███████╗       ║
 * ║          ╚═════╝ ╚═╝     ╚═╝   ╚═╝   ╚═╝ ╚═════╝╚═╝  ╚═╝╚══════╝       ║
 * ║                                                                        ║
 * ║              关 键 路 径 分 析 系 统  (Critical Path Method)             ║
 * ║                                                                        ║
 * ╠══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                        ║
 * ║  【项目名称】关键路径分析系统 (Project_36_CriticalPath)                  ║
 * ║                                                                        ║
 * ║  【功能描述】基于 AOE 网（Activity On Edge Network）的工程关键路径求解    ║
 * ║              系统。通过拓扑排序检测环路、计算事件最早/最迟发生时间，       ║
 * ║              进而求得关键活动与关键路径，为工程进度优化提供决策依据。       ║
 * ║                                                                        ║
 * ║  【核心算法】关键路径法（CPM - Critical Path Method）                    ║
 * ║              四步求解：正向拓扑求 etv → 逆向遍历求 ltv →                ║
 * ║              计算 ete/lte → ete==lte 即为关键活动                       ║
 * ║                                                                        ║
 * ║  【数据结构】邻接表存储的 AOE 网                                        ║
 * ║              - 顶点（VNode）：表示事件，含事件名称和出弧链表头指针         ║
 * ║              - 弧（ArcNode）：表示活动，含权值、名称和链式指针            ║
 * ║              - 图（AOEGraph）：顶点数组 + 顶点数 + 弧数                  ║
 * ║                                                                        ║
 * ║  【时间复杂度】拓扑排序 O(V+E)，关键路径求解 O(V+E)                     ║
 * ║  【空间复杂度】O(V)（入度数组 + 辅助栈 + etv/ltv 数组）                 ║
 * ║                                                                        ║
 * ║  【编译方式】                                                           ║
 * ║    gcc -std=c99 -Wall -Wextra -Wpedantic -o main main.c                ║
 * ║                                                                        ║
 * ║  【作者】惠俊卓                                                          ║
 * ║  【日期】课程设计                                                        ║
 * ║                                                                        ║
 * ╠══════════════════════════════════════════════════════════════════════════╣
 * ║  模块列表：                                                             ║
 * ║    1. 常量与宏定义       2. 数据结构定义       3. 全局变量               ║
 * ║    4. 内存管理模块       5. 工具函数模块       6. 图操作模块              ║
 * ║    7. 测试数据模块       8. 文件持久化模块     9. 核心算法模块            ║
 * ║   10. 数据管理交互模块  11. 登录与菜单模块    12. 主函数                 ║
 * ╚══════════════════════════════════════════════════════════════════════════╝
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* ===========================================================================
 *                          第一部分：常量与宏定义
 * ===========================================================================
 *
 * 这里定义了系统运行所需的核心常量：
 *   - MAX_VERTEX：AOE 网支持的最大顶点数，决定了系统的处理上限
 *   - MAX_NAME  ：名称字符串的最大长度，用于事件名和活动名的存储
 *   - DATA_FILE ：数据持久化文件路径，工程数据在磁盘上的落盘位置
 *
 * 设计权衡：MAX_VERTEX 设为 100，兼顾了内存开销和一般工程规模需求。
 * 如需处理更大规模工程，可直接修改此常量重新编译。
 * =========================================================================== */

#define MAX_VERTEX  100                     /* AOE 网最大顶点数（事件数上限） */
#define MAX_NAME     32                     /* 名称字符串最大长度（含 '\0'）  */
#define DATA_FILE   "project36_data.txt"    /* 数据持久化文件路径              */


/* ===========================================================================
 *                          第二部分：数据结构定义
 * ===========================================================================
 *
 * 本系统采用邻接表存储 AOE 网，核心数据结构有三个：
 *
 * ┌─────────────────────────────────────────────────────────────┐
 * │  ArcNode（弧结点 / 活动）                                    │
 * │  ┌──────────┬────────┬────────────┬──────────┐              │
 * │  │ adjvex   │ weight │ name[32]   │ *next    │              │
 * │  │ 弧头顶点 │ 权值   │ 活动名称   │ 下一弧   │              │
 * │  └──────────┴────────┴────────────┴──────────┘              │
 * │                                                             │
 * │  VNode（顶点结点 / 事件）                                    │
 * │  ┌────────────┬──────────────┐                              │
 * │  │ name[32]   │ *firstarc    │                              │
 * │  │ 事件名称   │ 首弧指针     │                              │
 * │  └────────────┴──────────────┘                              │
 * │                                                             │
 * │  AOEGraph（AOE 网）                                         │
 * │  ┌────────────────────────┬─────────┬─────────┐             │
 * │  │ vertices[MAX_VERTEX]   │ vexnum  │ arcnum  │             │
 * │  │ 顶点数组               │ 顶点数  │ 弧数    │             │
 * │  └────────────────────────┴─────────┴─────────┘             │
 * └─────────────────────────────────────────────────────────────┘
 *
 * 为什么选择邻接表而非邻接矩阵？
 *   - AOE 网通常较为稀疏（边数远小于 V?），邻接表空间效率更高
 *   - 遍历某顶点的所有出弧时，邻接表只访问实际存在的弧
 *   - 头插法插入新弧的时间复杂度为 O(1)
 * =========================================================================== */

/**
 * @brief 邻接表边结点（活动 / 弧）
 *
 * 表示 AOE 网中的一条有向弧，即工程中的一个活动。
 * 采用链式存储，同一顶点的多条出弧通过 next 指针串成单链表。
 *
 * 字段说明：
 *   adjvex - 弧头顶点在顶点数组中的下标（0-based）
 *   weight - 活动持续时间（弧的权值），必须为正整数
 *   name   - 活动名称字符串（如 "a1", "a2"），用于人机交互和文件存储
 *   next   - 指向同一起点的下一条出弧，构成链式结构
 */
typedef struct ArcNode {
    int             adjvex;         /* 弧头顶点下标（终点）        */
    int             weight;         /* 活动持续时间（弧权值）      */
    char            name[MAX_NAME]; /* 活动名称（如 "a1"）         */
    struct ArcNode *next;           /* 同一起点的下一条出弧        */
} ArcNode;

/**
 * @brief 顶点结点（事件）
 *
 * 表示 AOE 网中的一个事件节点。事件是工程中的里程碑，
 * 标志着某些活动的完成和其他活动的开始。
 *
 * 字段说明：
 *   name      - 事件名称字符串（如 "V0", "V1"）
 *   firstarc  - 以该事件为起点的第一条出弧指针
 *               所有出弧通过 next 指针串成单链表
 */
typedef struct {
    char     name[MAX_NAME]; /* 事件名称（如 "V0"）              */
    ArcNode *firstarc;       /* 出弧链表头指针                   */
} VNode;

/**
 * @brief AOE 网（邻接表存储结构）
 *
 * 使用邻接表表示的 AOE（Activity On Edge）网。
 * 顶点表示事件（工程里程碑），弧表示活动（工程任务）。
 *
 * 适用场景：
 *   - 关键路径求解（本系统核心功能）
 *   - 拓扑排序（检测工程是否存在环路）
 *   - 工程工期估算
 *
 * 字段说明：
 *   vertices[] - 顶点数组，下标即为顶点编号（0 ~ vexnum-1）
 *   vexnum     - 当前顶点数（事件数），范围 [1, MAX_VERTEX]
 *   arcnum     - 当前弧数（活动数），范围 [0, vexnum*(vexnum-1)/2]
 */
typedef struct {
    VNode vertices[MAX_VERTEX]; /* 顶点数组                       */
    int   vexnum;               /* 当前顶点数（事件数）           */
    int   arcnum;               /* 当前弧数（活动数）             */
} AOEGraph;


/* ===========================================================================
 *                          第三部分：全局变量
 * ===========================================================================
 *
 * 使用全局变量 g 作为唯一的 AOE 网实例。
 * 所有功能模块共享此图结构，简化了函数间的数据传递。
 *
 * 为什么用全局变量而非局部传递？
 *   - 本系统为单用户单工程设计，全局唯一实例即可满足需求
 *   - 避免了在多个函数间反复传递指针的繁琐
 *   - 注意：在多线程或模块化要求更高的场景中，应改为参数传递
 * =========================================================================== */

static AOEGraph g;  /* 全局 AOE 网实例，所有操作共享此图 */


/* ===========================================================================
 *                          第四部分：内存管理模块
 * ===========================================================================
 *
 * 本模块负责 AOE 网的动态内存回收。
 * 由于弧结点（ArcNode）采用 malloc 动态分配，退出前必须逐一释放，
 * 否则会导致内存泄漏。
 *
 * 管理策略：
 *   - free_graph()：遍历每个顶点的出弧链表，逐个 free
 *   - 释放后将 vexnum/arcnum 清零，firstarc 指针置 NULL
 *   - 调用者可在释放后重新 init_graph 初始化使用
 * =========================================================================== */

/**
 * @brief 释放 AOE 网中所有弧结点的动态内存
 *
 * 遍历每个顶点的邻接表，逐个释放 ArcNode 结点，
 * 并将顶点数和弧数清零，所有 firstarc 指针置为 NULL。
 *
 * 算法步骤：
 *   1. 遍历顶点数组 [0, vexnum)
 *   2. 对每个顶点，沿 firstarc 链表逐个释放 ArcNode
 *   3. 将 firstarc 置为 NULL，防止悬挂指针
 *   4. 将 vexnum 和 arcnum 清零
 *
 * @param[in,out] graph  指向待释放的 AOE 网
 *
 * @note 释放后图处于"空状态"，可重新调用 init_graph 初始化使用。
 * @note 若 graph 为 NULL，行为未定义（调用者需保证指针有效）。
 *
 * 时间复杂度：O(V + E)，其中 V 为顶点数，E 为弧数
 * 空间复杂度：O(1)，仅使用临时指针
 */
static void free_graph(AOEGraph *graph)
{
    int i;
    for (i = 0; i < graph->vexnum; i++) {
        ArcNode *p = graph->vertices[i].firstarc;
        while (p) {
            ArcNode *tmp = p;
            p = p->next;
            free(tmp);
        }
        graph->vertices[i].firstarc = NULL;
    }
    graph->vexnum = 0;
    graph->arcnum = 0;
}


/* ===========================================================================
 *                          第五部分：工具函数模块
 * ===========================================================================
 *
 * 提供三个简单的格式化输出函数，用于美化控制台界面。
 * 统一的分隔线风格使输出结果层次分明、易于阅读。
 * =========================================================================== */

/** @brief 打印短横线分隔线（67 字符宽），用于分隔数据行 */
static void print_line(void)
{
    printf("-------------------------------------------------------------------\n");
}

/** @brief 打印等号装饰线（67 字符宽），用于模块标题分隔 */
static void print_equal(void)
{
    printf("===================================================================\n");
}

/** @brief 打印星号装饰线（67 字符宽），用于重要区域标记 */
static void print_star(void)
{
    printf("*******************************************************************\n");
}


/* ===========================================================================
 *                          第六部分：图操作模块
 * ===========================================================================
 *
 * 本模块提供 AOE 网的基本操作：初始化和添加弧。
 * 这是整个系统的数据基础层，所有上层功能都依赖这些操作。
 *
 * 设计要点：
 *   - init_graph()：将图重置为空状态，所有指针置 NULL
 *   - add_arc()   ：使用头插法添加弧，O(1) 时间复杂度
 *
 * 头插法 vs 尾插法：
 *   - 头插法：O(1) 插入，但遍历时弧的顺序与插入顺序相反
 *   - 尾插法：O(n) 插入（或需维护尾指针），遍历顺序与插入顺序一致
 *   - 本系统选择头插法，因为弧的遍历顺序不影响关键路径计算结果
 * =========================================================================== */

/**
 * @brief 初始化 AOE 网
 *
 * 将图的顶点数和弧数清零，所有顶点的 firstarc 置为 NULL，
 * 名称字段清空。初始化后的图为空图，可以添加顶点和弧。
 *
 * @param[out] graph  指向待初始化的 AOE 网
 *
 * @note 调用此函数前，若图中已有弧结点，应先调用 free_graph() 释放内存。
 * @note 初始化后 vexnum = 0, arcnum = 0, 所有 firstarc = NULL。
 */
static void init_graph(AOEGraph *graph)
{
    int i;
    graph->vexnum = 0;
    graph->arcnum = 0;
    for (i = 0; i < MAX_VERTEX; i++) {
        graph->vertices[i].firstarc = NULL;
        memset(graph->vertices[i].name, 0, MAX_NAME);
    }
}

/**
 * @brief 向邻接表中添加一条弧（头插法）
 *
 * 创建一个新的 ArcNode 结点，将其插入 from 顶点的邻接表头部。
 * 头插法保证 O(1) 的插入时间复杂度。
 *
 * 算法步骤：
 *   1. malloc 分配新的 ArcNode 结点
 *   2. 设置 adjvex（终点）、weight（权值）、name（活动名称）
 *   3. 新结点的 next 指向原 firstarc（头插法核心）
 *   4. 更新 firstarc 指向新结点
 *   5. arcnum 自增 1
 *
 * @param[in,out] graph   目标 AOE 网
 * @param[in]     from    弧尾顶点下标（起点），范围 [0, graph->vexnum)
 * @param[in]     to      弧头顶点下标（终点），范围 [0, graph->vexnum)
 * @param[in]     weight  活动持续时间（权值），应为正整数
 * @param[in]     name    活动名称字符串，长度不超过 MAX_NAME-1
 *
 * @note 成功时 graph->arcnum 自增 1。若 malloc 失败则打印错误并返回（不修改图）。
 *
 * 时间复杂度：O(1)
 * 空间复杂度：O(1)（每个弧结点的大小固定）
 */
static void add_arc(AOEGraph *graph, int from, int to,
                    int weight, const char *name)
{
    ArcNode *arc = (ArcNode *)malloc(sizeof(ArcNode));
    if (!arc) { printf("内存分配失败!\n"); return; }
    arc->adjvex = to;
    arc->weight = weight;
    strncpy(arc->name, name, MAX_NAME - 1);
    arc->name[MAX_NAME - 1] = '\0';
    arc->next = graph->vertices[from].firstarc;  /* 头插法：新结点指向原首结点 */
    graph->vertices[from].firstarc = arc;         /* 更新首结点为新结点         */
    graph->arcnum++;
}


/* ===========================================================================
 *                          第七部分：测试数据模块
 * ===========================================================================
 *
 * 提供一组经典的 AOE 网测试用例，用于快速验证系统功能。
 *
 * 测试用例参数：
 *   - 事件数：10 个（V0 ~ V9）
 *   - 活动数：16 条（a1 ~ a16）
 *   - 关键路径：V0 → V2 → V3 → V6 → V7 → V8 → V9
 *   - 工程最短工期：31
 *
 * 这组测试用例覆盖了关键路径求解的各种场景：
 *   - 多条并行路径（V0 到 V3 有 3 条不同路径）
 *   - 非关键活动的松弛量（slack > 0）
 *   - 关键活动的零松弛量（slack = 0）
 * =========================================================================== */

/**
 * @brief 加载内置测试数据（10 个事件、16 条活动）
 *
 * 使用经典的 AOE 网测试用例，直接构建邻接表结构。
 * 调用前会先释放旧数据并重新初始化图。
 *
 * 测试数据拓扑结构：
 * @code
 *   V0 --a1(6)--> V1 --a4(5)--> V3
 *   V0 --a2(4)--> V2 --a5(8)--> V3
 *   V0 --a3(5)--> V3              V3 --a7(2)--> V5
 *   V2 --a6(3)--> V4              V3 --a8(7)--> V6
 *   V4 --a9(4)--> V5              V4 --a10(3)--> V7
 *   V5 --a11(4)--> V7             V6 --a12(5)--> V7
 *   V6 --a13(3)--> V9             V7 --a14(4)--> V8
 *   V7 --a15(5)--> V9             V8 --a16(3)--> V9
 * @endcode
 *
 * @param[out] graph  指向目标 AOE 网，原有数据会被清除
 *
 * @note 调用前会先 free_graph 释放旧数据，再 init_graph 重新初始化。
 * @note 加载完成后打印确认信息，包含事件数和活动数。
 */
static void load_test_data(AOEGraph *graph)
{
    /*--- 边定义数组：{起点下标, 终点下标, 权值} ---*/
    int edges[][3] = {
        {0,1,6}, {0,2,4}, {0,3,5}, {1,3,5}, {2,3,8},
        {2,4,3}, {3,5,2}, {3,6,7}, {4,5,4}, {4,7,3},
        {5,7,4}, {6,7,5}, {6,9,3}, {7,8,4}, {7,9,5},
        {8,9,3}
    };
    /*--- 活动名称数组，与 edges 一一对应 ---*/
    const char *enames[] = {
        "a1","a2","a3","a4","a5","a6","a7","a8",
        "a9","a10","a11","a12","a13","a14","a15","a16"
    };
    /*--- 事件名称数组 ---*/
    const char *vnames[] = {
        "V0","V1","V2","V3","V4","V5","V6","V7","V8","V9"
    };
    int n_edges = 16, i;

    /* 先释放旧数据，再重新初始化 */
    free_graph(graph);
    init_graph(graph);
    graph->vexnum = 10;

    /* 设置各事件名称 */
    for (i = 0; i < graph->vexnum; i++) {
        strncpy(graph->vertices[i].name, vnames[i], MAX_NAME - 1);
        graph->vertices[i].name[MAX_NAME - 1] = '\0';
    }

    /* 逐条添加活动弧 */
    for (i = 0; i < n_edges; i++) {
        add_arc(graph, edges[i][0], edges[i][1],
                edges[i][2], enames[i]);
    }

    printf("[OK] 已加载测试数据：%d个事件，%d条活动\n",
           graph->vexnum, graph->arcnum);
}


/* ===========================================================================
 *                          第八部分：文件持久化模块
 * ===========================================================================
 *
 * 本模块实现工程数据的磁盘读写功能，使用户输入的数据不会因程序退出而丢失。
 *
 * 文件格式（文本模式）：
 *   ┌──────────────────────────────────────────┐
 *   │ 第 1 行：顶点数 弧数                       │
 *   │ 第 2~N+1 行：各事件名称（每行一个）          │
 *   │ 后续行：起点名 终点名 权值 活动名（每行一条） │
 *   └──────────────────────────────────────────┘
 *
 * 为什么选择文本格式而非二进制？
 *   - 文本格式可读性强，便于调试和手动编辑
 *   - 跨平台兼容性好，不受字节序影响
 *   - 对于本系统的数据规模，文本格式的体积差异可忽略不计
 * =========================================================================== */

/**
 * @brief 保存工程数据到文件
 *
 * 将 AOE 网的顶点信息和弧信息写入文本文件。
 * 文件路径由 DATA_FILE 宏定义（默认 "project36_data.txt"）。
 *
 * 写入格式：
 *   1. 第一行：顶点数 弧数
 *   2. 接下来 vexnum 行：各事件名称
 *   3. 接下来 arcnum 行：起点名 终点名 权值 活动名
 *
 * @param[in] graph  指向待保存的 AOE 网（const 只读，不修改图结构）
 *
 * @note 若文件打开失败，打印错误信息并返回，不中断程序运行。
 * @note 保存完成后打印确认信息。
 */
static void save_to_file(const AOEGraph *graph)
{
    FILE *fp;
    int i;
    ArcNode *p;

    fp = fopen(DATA_FILE, "w");
    if (!fp) { printf("[错误] 无法打开文件写入!\n"); return; }

    /*--- 写入图的基本信息 ---*/
    fprintf(fp, "%d %d\n", graph->vexnum, graph->arcnum);

    /*--- 写入各事件名称 ---*/
    for (i = 0; i < graph->vexnum; i++) {
        fprintf(fp, "%s\n", graph->vertices[i].name);
    }

    /*--- 遍历邻接表，写入各活动信息 ---*/
    for (i = 0; i < graph->vexnum; i++) {
        p = graph->vertices[i].firstarc;
        while (p) {
            fprintf(fp, "%s %s %d %s\n",
                    graph->vertices[i].name,           /* 起点名 */
                    graph->vertices[p->adjvex].name,   /* 终点名 */
                    p->weight,                         /* 权值   */
                    p->name);                          /* 活动名 */
            p = p->next;
        }
    }

    fclose(fp);
    printf("[OK] 数据已保存到 %s\n", DATA_FILE);
}

/**
 * @brief 从文件加载工程数据
 *
 * 从 project36_data.txt 读取 AOE 网数据并重建邻接表。
 * 通过事件名称匹配来定位顶点下标，支持任意顺序的弧定义。
 *
 * 加载流程：
 *   1. 打开文件，读取顶点数和弧数
 *   2. 读取各事件名称，填入顶点数组
 *   3. 逐行读取弧信息，通过名称查找起点/终点下标
 *   4. 调用 add_arc 构建邻接表
 *
 * @param[out] graph  指向目标 AOE 网，原有数据会被清除
 *
 * @retval 1  加载成功
 * @retval 0  加载失败（文件不存在或格式错误）
 *
 * @note 文件不存在时打印提示并返回 0，不视为严重错误（首次运行时正常）。
 * @note 名称查找使用线性扫描，对于 MAX_VERTEX=100 的规模足够高效。
 */
static int load_from_file(AOEGraph *graph)
{
    FILE *fp;
    int i, vn, an, w;
    char from[MAX_NAME], to[MAX_NAME], aname[MAX_NAME];

    fp = fopen(DATA_FILE, "r");
    if (!fp) { printf("[提示] 未找到数据文件\n"); return 0; }

    /* 先释放旧数据，再重新初始化 */
    free_graph(graph);
    init_graph(graph);

    /*--- 读取图的基本信息 ---*/
    if (fscanf(fp, "%d %d", &vn, &an) != 2) {
        fclose(fp); return 0;
    }
    graph->vexnum = vn;

    /*--- 读取各事件名称 ---*/
    for (i = 0; i < vn; i++) {
        if (fscanf(fp, "%31s", graph->vertices[i].name) != 1) {
            fclose(fp); return 0;
        }
    }

    /*--- 逐行读取弧信息，通过名称匹配顶点下标 ---*/
    while (fscanf(fp, "%31s %31s %d %31s", from, to, &w, aname) == 4) {
        int fi = -1, ti = -1;
        for (i = 0; i < vn; i++) {
            if (strcmp(graph->vertices[i].name, from) == 0) fi = i;
            if (strcmp(graph->vertices[i].name, to) == 0)   ti = i;
        }
        if (fi >= 0 && ti >= 0) add_arc(graph, fi, ti, w, aname);
    }

    fclose(fp);
    printf("[OK] 已从文件加载：%d个事件，%d条活动\n",
           graph->vexnum, graph->arcnum);
    return 1;
}


/* ===========================================================================
 *                          第九部分：核心算法模块
 * ===========================================================================
 *
 * 本模块是整个系统的灵魂，实现了关键路径法（CPM）的核心求解逻辑。
 *
 * ┌──────────────────────────────────────────────────────────────────────┐
 * │                    关键路径求解四步法                                  │
 * │                                                                      │
 * │  步骤 1：正向拓扑排序                                                  │
 * │    → 使用 Kahn 算法（基于入度的贪心策略）                               │
 * │    → 同步计算 etv（事件最早发生时间）                                   │
 * │    → etv[w] = max(etv[w], etv[v] + weight(v,w))                     │
 * │                                                                      │
 * │  步骤 2：逆向遍历拓扑序                                                │
 * │    → 从汇点（最后一个事件）开始逆向遍历                                  │
 * │    → 计算 ltv（事件最迟发生时间）                                       │
 * │    → ltv[v] = min(ltv[v], ltv[w] - weight(v,w))                     │
 * │    → 初始值：所有 ltv 设为汇点的 etv（工程总工期）                       │
 * │                                                                      │
 * │  步骤 3：计算活动时间参数                                              │
 * │    → ete（最早开始时间）= etv[弧尾]                                    │
 * │    → lte（最迟开始时间）= ltv[弧头] - 权值                              │
 * │                                                                      │
 * │  步骤 4：识别关键活动                                                  │
 * │    → ete == lte 的活动即为关键活动（松弛量为 0）                        │
 * │    → 关键活动串联形成关键路径                                           │
 * │    → 关键路径长度 = 工程最短工期                                       │
 * └──────────────────────────────────────────────────────────────────────┘
 *
 * 核心思想：
 *   etv（最早时间）取所有前驱路径中的最大值 → "最晚完成的前驱决定了最早开始"
 *   ltv（最迟时间）取所有后继路径中的最小值 → "最早完成的后继决定了最迟开始"
 *   当最早 == 最迟 时，该活动没有松弛余地，必须按时完成 → 关键活动
 * =========================================================================== */

/**
 * @brief 拓扑排序（同时计算事件最早发生时间 etv）
 *
 * 使用基于栈的 Kahn 算法进行拓扑排序。
 * 在排序过程中同步计算每个事件的最早发生时间。
 *
 * 算法步骤（编号列表）：
 *   1. 遍历所有弧，统计每个顶点的入度
 *   2. 将所有入度为 0 的顶点压入栈（AOE 网的源点）
 *   3. 循环弹栈：
 *      a. 将弹出的顶点加入拓扑序列
 *      b. 遍历该顶点的所有出弧
 *      c. 对每个后继顶点 w：执行松弛操作 etv[w] = max(etv[w], etv[v] + weight)
 *      d. 后继顶点入度减 1，若变为 0 则入栈
 *   4. 检查拓扑序列长度：若 < 顶点总数，说明存在环路
 *
 * 松弛操作的含义：
 *   etv[w] 表示事件 w 最早可以发生的时间。
 *   它必须等待所有前驱活动都完成，因此取所有前驱路径中的最大值。
 *   公式：etv[w] = max{ etv[v] + weight(v,w) | 对所有入弧 (v,w) }
 *
 * @param[in]  graph       指向 AOE 网
 * @param[out] etv         长度为 MAX_VERTEX 的数组，存放各事件最早发生时间
 * @param[out] topo_order  长度为 MAX_VERTEX 的数组，存放拓扑序列（顶点下标）
 * @param[out] cnt         拓扑序列中的顶点数量
 *
 * @retval 1  排序成功（无环路）
 * @retval 0  存在环路，无法完成排序
 *
 * @note etv 数组初始化为 0，这是最早发生时间的下界（工程起始时刻）。
 * @note 使用数组模拟栈（stack[] + top），避免了动态内存分配。
 *
 * 时间复杂度：O(V + E)，每个顶点和每条弧各访问一次
 * 空间复杂度：O(V)，入度数组 + 辅助栈
 */
static int topological_sort(AOEGraph *graph, int *etv,
                            int *topo_order, int *cnt)
{
    int in_degree[MAX_VERTEX] = {0};  /* 各顶点入度数组                   */
    int stack[MAX_VERTEX], top = -1;  /* 辅助栈（数组模拟，避免 malloc）    */
    int i, count = 0;
    ArcNode *p;

    /*--- 第一步：统计各顶点的入度 ---*/
    for (i = 0; i < graph->vexnum; i++) {
        p = graph->vertices[i].firstarc;
        while (p) { in_degree[p->adjvex]++; p = p->next; }
    }

    /*--- 初始化 etv 数组为 0（最早发生时间的下界 = 工程起始时刻） ---*/
    for (i = 0; i < graph->vexnum; i++) etv[i] = 0;

    /*--- 将所有入度为 0 的顶点入栈（AOE 网的源点） ---*/
    for (i = 0; i < graph->vexnum; i++) {
        if (in_degree[i] == 0) stack[++top] = i;
    }

    /*--- 主循环：逐个处理入度为 0 的顶点 ---*/
    while (top >= 0) {
        int v = stack[top--];             /* 弹出栈顶顶点                 */
        topo_order[count++] = v;          /* 加入拓扑序列                 */

        /* 遍历 v 的所有出弧，对后继顶点执行松弛操作 */
        p = graph->vertices[v].firstarc;
        while (p) {
            int w = p->adjvex;
            /*
             * 松弛操作：etv[w] = max(etv[w], etv[v] + weight)
             * 含义：事件 w 的最早发生时间 = 所有前驱路径中的最大值
             * 只有当所有前驱活动都完成时，事件 w 才能发生
             */
            if (etv[v] + p->weight > etv[w])
                etv[w] = etv[v] + p->weight;

            /* 入度减 1，若变为 0 则说明所有前驱已处理完毕，可以入栈 */
            if (--in_degree[w] == 0) stack[++top] = w;

            p = p->next;
        }
    }

    *cnt = count;

    /*--- 检测环路：若拓扑序列不完整，说明图中存在环 ---*/
    if (count < graph->vexnum) {
        printf("[错误] 工程中存在环路，无法求关键路径!\n");
        return 0;
    }
    return 1;
}

/**
 * @brief 环路检测功能
 *
 * 对当前全局 AOE 网执行拓扑排序，检测是否存在环路。
 * 若无环路，同时输出拓扑序列供用户参考。
 *
 * @note 依赖全局变量 g。若图为空则提示用户先加载数据。
 */
static void check_cycle(void)
{
    int etv[MAX_VERTEX], topo[MAX_VERTEX], cnt;

    print_equal();
    printf("  ★ 环路检测\n");
    print_equal();

    if (g.vexnum == 0) {
        printf("[提示] 请先输入或加载工程信息！\n");
        return;
    }

    if (topological_sort(&g, etv, topo, &cnt)) {
        printf("[OK] 工程中不存在环路，拓扑排序成功！\n");
        printf("  拓扑序列：%s", g.vertices[topo[0]].name);
        { int j; for (j = 1; j < cnt; j++)
            printf(" -> %s", g.vertices[topo[j]].name); }
        printf("\n");
    }
}

/**
 * @brief 打印事件最早发生时间表（etv）
 *
 * 以表格形式输出每个事件的最早发生时间。
 *
 * @param[in] graph  指向 AOE 网
 * @param[in] etv    各事件的最早发生时间数组
 */
static void print_etv(AOEGraph *graph, int *etv)
{
    int i;
    printf("\n[1] 事件最早发生时间(etv):\n");
    print_line();
    for (i = 0; i < graph->vexnum; i++)
        printf("  %-6s etv=%-4d\n", graph->vertices[i].name, etv[i]);
}

/**
 * @brief 打印事件最迟发生时间表（ltv）
 *
 * 以表格形式输出每个事件的最迟发生时间。
 *
 * @param[in] graph  指向 AOE 网
 * @param[in] ltv    各事件的最迟发生时间数组
 */
static void print_ltv(AOEGraph *graph, int *ltv)
{
    int i;
    printf("\n[2] 事件最迟发生时间(ltv):\n");
    print_line();
    for (i = 0; i < graph->vexnum; i++)
        printf("  %-6s ltv=%-4d\n", graph->vertices[i].name, ltv[i]);
}

/**
 * @brief 打印活动详情并统计关键活动数量
 *
 * 遍历所有弧，计算每条活动的 ete（最早开始时间）和 lte（最迟开始时间），
 * 标记 ete == lte 的活动为关键活动，并打印详细表格。
 *
 * 公式说明：
 *   ete = etv[弧尾]                    → 活动最早可以在弧尾事件发生后立即开始
 *   lte = ltv[弧头] - 权值             → 活动最迟必须在弧头事件的最迟发生时间之前完成
 *   ete == lte → 松弛量为 0 → 关键活动  → 必须按时完成，否则延误工期
 *
 * @param[in] graph  指向 AOE 网
 * @param[in] etv    事件最早发生时间数组
 * @param[in] ltv    事件最迟发生时间数组
 *
 * @return 关键活动的数量
 */
static int print_activities(AOEGraph *graph, int *etv, int *ltv)
{
    int i, crit_count = 0;
    printf("\n[3] 活动详情及关键活动:\n");
    print_line();
    printf("  %-6s %-6s->%-6s %-4s %-4s %-4s %-6s\n",
           "活动", "起点", "终点", "权值", "ete", "lte", "状态");
    print_line();

    for (i = 0; i < graph->vexnum; i++) {
        ArcNode *p = graph->vertices[i].firstarc;
        while (p) {
            int j = p->adjvex;
            int ete_val = etv[i];                      /* ete = etv[弧尾]       */
            int lte_val = ltv[j] - p->weight;          /* lte = ltv[弧头] - 权值 */
            int is_crit = (ete_val == lte_val) ? 1 : 0; /* ete==lte 即关键活动   */

            printf("  %-6s %-6s->%-6s %-4d %-4d %-4d %s\n",
                   p->name, graph->vertices[i].name,
                   graph->vertices[j].name, p->weight,
                   ete_val, lte_val, is_crit ? "*关键*" : "");
            if (is_crit) crit_count++;
            p = p->next;
        }
    }
    print_line();
    return crit_count;
}

/**
 * @brief 打印关键路径序列
 *
 * 按拓扑序遍历，依次输出关键活动（ete == lte 的弧），
 * 形成完整的关键路径。输出格式为：V0 --a1(6)--> V1 --a4(5)--> V3 ...
 *
 * @param[in] graph  指向 AOE 网
 * @param[in] etv    事件最早发生时间数组
 * @param[in] ltv    事件最迟发生时间数组
 * @param[in] topo   拓扑序列
 * @param[in] cnt    拓扑序列长度
 *
 * @note 假设源点为 topo[0]（即第一个入度为 0 的顶点）。
 * @note 关键路径可能不唯一（当存在多条等长最长路径时）。
 */
static void print_critical_seq(AOEGraph *graph, int *etv,
                               int *ltv, int *topo, int cnt)
{
    int i;
    printf("\n[4] 关键路径: V0");

    for (i = 0; i < cnt; i++) {
        int v = topo[i];
        ArcNode *p = graph->vertices[v].firstarc;
        while (p) {
            int j = p->adjvex;
            /* 判定关键活动：ete(v) == ltv[j] - weight */
            if (etv[v] == ltv[j] - p->weight)
                printf(" --%s(%d)--> %s", p->name, p->weight,
                       graph->vertices[j].name);
            p = p->next;
        }
    }
    printf("\n");
}

/**
 * @brief 求关键路径（主算法函数）
 *
 * 完整的关键路径求解流程，是整个系统的核心功能。
 *
 * 执行步骤：
 *   1. 拓扑排序 → 获取拓扑序列 + 计算 etv（最早发生时间）
 *   2. 逆向遍历拓扑序 → 计算 ltv（最迟发生时间）
 *   3. 输出分析结果：etv 表、ltv 表、活动详情、关键路径
 *   4. 统计关键活动数和工程最短工期
 *   5. 将数据保存到文件（持久化）
 *
 * ltv 的逆向计算公式：
 *   ltv[v] = min{ ltv[w] - weight(v,w) | 对所有出弧 (v,w) }
 *   初始时所有 ltv 设为汇点的 etv 值（工程总工期），即最迟不能超过总工期。
 *
 * @note 依赖全局变量 g。若图为空则提示用户先加载数据。
 * @note 拓扑排序失败（存在环路）时直接返回，不进行后续计算。
 */
static void critical_path(void)
{
    int etv[MAX_VERTEX], ltv[MAX_VERTEX];
    int topo[MAX_VERTEX], cnt, i, crit_count;

    print_equal();
    printf("  ★ 关键路径分析\n");
    print_equal();

    if (g.vexnum == 0) {
        printf("[提示] 请先输入或加载工程信息！\n"); return;
    }

    /*--- 步骤 1：拓扑排序，同时计算 etv ---*/
    if (!topological_sort(&g, etv, topo, &cnt)) return;

    /*
     *--- 步骤 2：逆向计算 ltv ---
     *
     * 初始值：所有 ltv 设为汇点（最后一个事件）的 etv 值。
     * 这表示所有事件最迟不能超过工程总工期。
     *
     * 然后从拓扑序列末尾开始逆向遍历：
     *   ltv[v] = min(ltv[v], ltv[w] - weight(v,w))
     * 含义：事件 v 的最迟发生时间 = 所有后继约束中的最小值
     */
    for (i = 0; i < g.vexnum; i++) ltv[i] = etv[topo[cnt - 1]];

    for (i = cnt - 1; i >= 0; i--) {
        int v = topo[i];
        ArcNode *p = g.vertices[v].firstarc;
        while (p) {
            /* 逆向松弛：ltv[v] = min(ltv[v], ltv[w] - weight) */
            if (ltv[p->adjvex] - p->weight < ltv[v])
                ltv[v] = ltv[p->adjvex] - p->weight;
            p = p->next;
        }
    }

    /*--- 步骤 3：输出分析结果 ---*/
    print_etv(&g, etv);
    print_ltv(&g, ltv);
    crit_count = print_activities(&g, etv, ltv);
    print_critical_seq(&g, etv, ltv, topo, cnt);

    printf("\n  关键活动数: %d\n", crit_count);
    printf("  工程最短工期: %d\n", etv[topo[cnt - 1]]);

    /*--- 步骤 4：持久化数据 ---*/
    save_to_file(&g);
}


/* ===========================================================================
 *                          第十部分：数据管理交互模块
 * ===========================================================================
 *
 * 本模块提供人机交互功能，允许用户手动输入、修改和查看工程数据。
 * 所有修改操作完成后会自动保存到文件，确保数据不丢失。
 *
 * 交互设计要点：
 *   - 输入工程信息：引导式输入，逐步采集事件和活动数据
 *   - 添加活动：增量式添加，不影响已有数据
 *   - 修改活动：按名称查找，支持修改权值
 *   - 查看所有：表格形式展示，一目了然
 * =========================================================================== */

/**
 * @brief 交互式输入工程信息
 *
 * 引导用户依次输入事件个数、各事件名称、活动个数及各活动详情。
 * 输入完成后自动保存到文件。
 *
 * 输入流程：
 *   1. 输入事件个数 n（范围 [1, MAX_VERTEX]）
 *   2. 依次输入 n 个事件名称
 *   3. 输入活动个数 m
 *   4. 依次输入 m 条活动：起点下标 终点下标 权值 活动名称
 *   5. 自动保存到文件
 *
 * @note 事件个数范围：1 ~ MAX_VERTEX。输入超限时打印错误并返回。
 * @note 活动的起点/终点以数组下标（0-based）表示，而非事件名称。
 * @note 输入无效的活动（下标越界或权值为负）会被跳过并打印警告。
 */
static void input_project(void)
{
    int i, n, m, from, to, w;
    char aname[MAX_NAME];

    print_equal();
    printf("  ★ 输入工程信息\n");
    print_equal();

    free_graph(&g);
    init_graph(&g);

    /*--- 输入事件信息 ---*/
    printf("请输入事件个数: ");
    scanf("%d", &n);
    if (n <= 0 || n > MAX_VERTEX) {
        printf("[错误] 事件个数需在1~%d之间!\n", MAX_VERTEX); return;
    }
    g.vexnum = n;
    for (i = 0; i < n; i++) {
        printf("  事件%d名称: ", i);
        scanf("%31s", g.vertices[i].name);
    }

    /*--- 输入活动信息 ---*/
    printf("请输入活动个数: ");
    scanf("%d", &m);
    for (i = 0; i < m; i++) {
        printf("  活动%d (起点下标 终点下标 权值 名称): ", i + 1);
        scanf("%d %d %d %31s", &from, &to, &w, aname);
        /* 输入合法性检查 */
        if (from < 0 || from >= n || to < 0 || to >= n || w < 0) {
            printf("  [警告] 输入无效，已跳过!\n"); continue;
        }
        add_arc(&g, from, to, w, aname);
    }

    save_to_file(&g);
    printf("[OK] 工程信息录入完成!\n");
}

/**
 * @brief 添加一条新活动
 *
 * 向当前 AOE 网中添加一条新弧。添加后自动保存到文件。
 *
 * @note 权值必须为正整数，起点/终点下标必须在合法范围内。
 * @note 若图为空则提示用户先加载数据。
 */
static void add_activity(void)
{
    int from, to, w;
    char aname[MAX_NAME];

    print_equal();
    printf("  ★ 添加活动\n");
    print_equal();

    if (g.vexnum == 0) {
        printf("[提示] 请先输入或加载工程信息！\n"); return;
    }

    printf("  起点下标 终点下标 权值 活动名称: ");
    scanf("%d %d %d %31s", &from, &to, &w, aname);
    if (from < 0 || from >= g.vexnum || to < 0 || to >= g.vexnum || w <= 0) {
        printf("[错误] 输入无效!\n"); return;
    }

    add_arc(&g, from, to, w, aname);
    save_to_file(&g);
    printf("[OK] 活动 %s (%s->%s) 已添加!\n",
           aname, g.vertices[from].name, g.vertices[to].name);
}

/**
 * @brief 按名称修改活动的权值
 *
 * 遍历邻接表查找指定名称的活动，找到后更新其权值并保存文件。
 * 若存在同名活动，仅修改第一个匹配项。
 *
 * @note 新权值必须为正整数。
 * @note 查找使用线性扫描邻接表，时间复杂度 O(V + E)。
 */
static void modify_activity(void)
{
    char target[MAX_NAME];
    int new_w, found = 0, i;
    ArcNode *p;

    print_equal();
    printf("  ★ 修改活动\n");
    print_equal();

    if (g.vexnum == 0) {
        printf("[提示] 请先输入或加载工程信息！\n"); return;
    }

    printf("  请输入要修改的活动名称: ");
    scanf("%31s", target);
    printf("  请输入新的权值: ");
    scanf("%d", &new_w);
    if (new_w <= 0) { printf("[错误] 权值必须为正整数!\n"); return; }

    /*--- 遍历邻接表查找目标活动 ---*/
    for (i = 0; i < g.vexnum && !found; i++) {
        p = g.vertices[i].firstarc;
        while (p) {
            if (strcmp(p->name, target) == 0) {
                printf("[OK] 活动 %s: 权值 %d -> %d\n",
                       target, p->weight, new_w);
                p->weight = new_w;
                found = 1; break;
            }
            p = p->next;
        }
    }

    if (found) save_to_file(&g);
    else printf("[错误] 未找到活动 %s!\n", target);
}

/**
 * @brief 显示当前工程的所有活动信息
 *
 * 以表格形式列出 AOE 网中所有弧（活动）的起点、终点和权值，
 * 并在末尾统计活动总数。
 */
static void show_all(void)
{
    int i, total = 0;
    ArcNode *p;

    print_equal();
    printf("  ★ 当前工程信息（共%d个事件，%d条活动）\n",
           g.vexnum, g.arcnum);
    print_equal();

    if (g.vexnum == 0) {
        printf("[提示] 暂无数据！\n"); return;
    }

    printf("  %-6s %-8s->%-8s %-6s\n", "活动", "起点", "终点", "权值");
    print_line();

    for (i = 0; i < g.vexnum; i++) {
        p = g.vertices[i].firstarc;
        while (p) {
            printf("  %-6s %-8s->%-8s %-6d\n",
                   p->name, g.vertices[i].name,
                   g.vertices[p->adjvex].name, p->weight);
            total++;
            p = p->next;
        }
    }

    print_line();
    printf("  共计 %d 条活动\n", total);
}


/* ===========================================================================
 *                          第十一部分：登录与菜单模块
 * ===========================================================================
 *
 * 本模块提供系统的入口界面，包括用户登录验证和功能菜单展示。
 *
 * 安全设计：
 *   - 登录最多允许 3 次尝试，超过后程序自动退出
 *   - 凭据使用硬编码方式（admin/123456），适用于课程设计场景
 *
 * 菜单设计：
 *   - 9 个功能选项（0~8），覆盖数据管理全流程
 *   - 输入非整数时自动清空缓冲区，防止死循环
 *   - 选择 0 时释放资源并优雅退出
 * =========================================================================== */

/**
 * @brief 用户登录验证
 *
 * 提示输入用户名和密码，与硬编码的凭据比对。
 *
 * @retval 1  登录成功（用户名和密码匹配）
 * @retval 0  登录失败（用户名或密码不匹配）
 *
 * @note 硬编码凭据：admin / 123456（仅适用于课程设计演示）
 * @note 密码以明文输入，生产环境应使用加密存储和传输
 */
static int login(void)
{
    char user[32], pass[32];

    print_star();
    printf("     关键路径分析系统 —— 登录\n");
    print_star();
    printf("  用户名: "); scanf("%31s", user);
    printf("  密  码: "); scanf("%31s", pass);

    if (strcmp(user, "admin") == 0 && strcmp(pass, "123456") == 0) {
        printf("\n  [OK] 登录成功!\n"); return 1;
    }
    printf("\n  [错误] 用户名或密码错误!\n"); return 0;
}

/**
 * @brief 显示系统主菜单
 *
 * 打印功能菜单，包含 9 个选项（0~8），并等待用户输入选择。
 * 菜单项覆盖：数据输入、测试数据、活动管理、分析求解、文件加载、退出。
 */
static void show_menu(void)
{
    print_equal();
    printf("  ★★★ 关键路径分析系统 ★★★\n");
    print_equal();
    printf("  [1] 输入工程信息\n");
    printf("  [2] 加载测试数据\n");
    printf("  [3] 添加活动\n");
    printf("  [4] 修改活动\n");
    printf("  [5] 查看所有活动\n");
    printf("  [6] 检测环路\n");
    printf("  [7] 求关键路径\n");
    printf("  [8] 从文件加载数据\n");
    printf("  [0] 退出系统\n");
    print_equal();
    printf("  请选择: ");
}


/* ===========================================================================
 *                          第十二部分：主函数
 * ===========================================================================
 *
 * 程序入口，控制整体流程：
 *   1. 登录验证（最多 3 次尝试）
 *   2. 菜单主循环（用户选择功能）
 *   3. 退出时释放资源
 *
 * 输入缓冲区处理：
 *   当用户输入非整数字符时，scanf 会返回 0 而非 1。
 *   此时若不清空缓冲区，下次 scanf 仍会读到同一个无效字符，
 *   导致无限循环。因此使用 while(getchar() != '\n') 清空缓冲区。
 * =========================================================================== */

/**
 * @brief 程序入口
 *
 * 系统主流程：
 *   1. 登录验证（最多 3 次尝试，失败则退出）
 *   2. 进入菜单主循环，根据用户选择调用对应功能模块
 *   3. 选择 0 时释放所有动态内存并退出
 *
 * @return 0 正常退出，1 登录失败退出
 */
int main(void)
{
    int choice;
    int attempts = 0;

    /*--- 登录验证：最多允许 3 次尝试 ---*/
    while (attempts < 3) {
        if (login()) break;
        attempts++;
        printf("  还有%d次机会！\n\n", 3 - attempts);
    }
    if (attempts >= 3) {
        printf("  登录失败，程序退出。\n"); return 1;
    }

    /*--- 菜单主循环 ---*/
    while (1) {
        show_menu();
        if (scanf("%d", &choice) != 1) {
            /* 输入非整数时清空缓冲区，避免死循环 */
            while (getchar() != '\n') { /* 清空输入缓冲区 */ }
            continue;
        }
        switch (choice) {
            case 1: input_project();    break;
            case 2: load_test_data(&g); break;
            case 3: add_activity();     break;
            case 4: modify_activity();  break;
            case 5: show_all();         break;
            case 6: check_cycle();      break;
            case 7: critical_path();    break;
            case 8: load_from_file(&g); break;
            case 0:
                free_graph(&g);         /* 退出前释放所有动态内存 */
                print_star();
                printf("  感谢使用，再见!\n");
                print_star();
                return 0;
            default:
                printf("[提示] 无效选项，请重新选择！\n");
        }
    }
    return 0;
}
