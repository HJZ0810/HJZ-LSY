/*
 * ╔══════════════════════════════════════════════════════════════════════════╗
 * ║                                                                        ║
 * ║   ██████╗ ██████╗  ██████╗      ██╗███████╗ ██████╗████████╗          ║
 * ║  ██╔════╝ ██╔══██╗██╔═══██╗     ██║██╔════╝██╔════╝╚══██╔══╝          ║
 * ║  ██║  ███╗██████╔╝██║   ██║     ██║█████╗  ██║        ██║             ║
 * ║  ██║   ██║██╔══██╗██║   ██║██   ██║██╔══╝  ██║        ██║             ║
 * ║  ╚██████╔╝██║  ██║╚██████╔╝╚█████╔╝███████╗╚██████╗   ██║             ║
 * ║   ╚═════╝ ╚═╝  ╚═╝ ╚═════╝  ╚════╝ ╚══════╝ ╚═════╝   ╚═╝             ║
 * ║                                                                        ║
 * ║                    图 遍 历 的 演 示 系 统                              ║
 * ║                  Graph Traversal Demonstration                         ║
 * ║                                                                        ║
 * ╠══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                        ║
 * ║  项目名称: 图遍历的演示                                                 ║
 * ║  功能描述: 以邻接表为存储结构，实现连通无向图的深度优先遍历(DFS)         ║
 * ║            和广度优先遍历(BFS)，并构建生成树、以凹入表形式打印。         ║
 * ║                                                                        ║
 * ║  核心技术:                                                              ║
 * ║    · 邻接表（Adjacency List）存储无向图                                 ║
 * ║    · 非递归 DFS —— 使用显式栈模拟递归过程                              ║
 * ║    · BFS —— 使用队列实现逐层扩展                                       ║
 * ║    · 生成树构建与凹入表（Indented Tree）可视化                          ║
 * ║    · 图数据的文件持久化（读/写）                                        ║
 * ║                                                                        ║
 * ║  数据结构概览:                                                          ║
 * ║    ┌─────────────┬──────────────────────────────────────────┐           ║
 * ║    │ ALGraph     │ 邻接表表示的图（顶点数组 + 边链表）       │           ║
 * ║    │ ArcNode     │ 边表结点（邻接顶点编号 + next指针）       │           ║
 * ║    │ VNode       │ 顶点表结点（名称 + first边指针）          │           ║
 * ║    │ SpanTree    │ 生成树（边集 + 根结点）                   │           ║
 * ║    │ Stack       │ 顺序栈（用于非递归DFS）                   │           ║
 * ║    │ Queue       │ 循环队列（用于BFS）                       │           ║
 * ║    └─────────────┴──────────────────────────────────────────┘           ║
 * ║                                                                        ║
 * ║  编译器要求: C99标准                                                    ║
 * ║  作者：惠俊卓║
 * ║  学号：424888888888                                                 ║
 * ║  班级：华信竞赛队A部║
 * ║  指导教师：惠俊卓║
 * ║  学年学期：2025-2026学年第二学期算法练手复习║
 * ║                                                                        ║
 * ╚══════════════════════════════════════════════════════════════════════════╝
 */


/* ==========================================================================
 *                          头文件包含
 * ==========================================================================
 *  stdio.h   —— 标准输入输出（printf, scanf, FILE操作）
 *  stdlib.h  —— 动态内存管理（malloc, free）
 *  string.h  —— 字符串操作（strcmp, strncpy, memset）
 *  stdbool.h —— 布尔类型支持（bool, true, false），C99标准引入
 * ========================================================================== */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>


/* ==========================================================================
 *                           常量定义
 * ==========================================================================
 *  这些宏定义了系统的容量上限，采用"硬编码"方式而非运行时动态分配，
 *  原因如下：
 *    1. 课程设计场景下，图的规模可控（通常 < 30个顶点）
 *    2. 静态数组避免了复杂的动态扩容逻辑，降低出错概率
 *    3. 栈和队列使用定长数组，配合 MAX_VERTEX 即可覆盖所有顶点
 * ========================================================================== */
#define MAX_VERTEX  30      /* 图中允许的最大顶点数（实际使用 1~MAX_VERTEX） */
#define MAX_NAME    32      /* 顶点名称的最大字节长度（含 '\0' 终止符）     */
#define MAX_EDGE    200     /* 图中允许的最大边数（本程序中未直接使用，       */
                            /* 保留作扩展用途）                               */


/* ==========================================================================
 *                          数据结构定义
 * ========================================================================== */


/* --------------------------------------------------------------------------
 *  ArcNode —— 边表结点（邻接表中的链表结点）
 *
 *  设计说明：
 *    邻接表的核心思想是：每个顶点维护一个链表，链表中存储所有与之
 *    相邻的顶点。ArcNode 就是这个链表中的单个结点。
 *
 *    对于无向图，一条边 (u, v) 会被存储两次：
 *      - u 的链表中有一个 adjvex = v 的结点
 *      - v 的链表中有一个 adjvex = u 的结点
 *    这种"冗余"是邻接表表示无向图的标准做法，换来了 O(1) 的
 *    边插入和邻接点查询效率。
 *
 *  字段说明：
 *    adjvex —— 邻接顶点的编号（1-based 索引，1 ~ vexNum）
 *    next   —— 指向下一条边的指针（单链表，头插法建表）
 * -------------------------------------------------------------------------- */
typedef struct ArcNode {
    int             adjvex;     /* 邻接顶点编号（取值范围: 1 ~ MAX_VERTEX） */
    struct ArcNode *next;       /* 指向下一条边的指针，NULL 表示链表末尾   */
} ArcNode;


/* --------------------------------------------------------------------------
 *  VNode —— 顶点表结点
 *
 *  设计说明：
 *    顶点表是一个数组（下标 1 ~ n 有效），每个元素存储一个顶点的
 *    基本信息和指向其边链表的头指针。
 *
 *    采用"数组 + 链表"的混合结构：
 *      - 数组提供 O(1) 的按编号随机访问
 *      - 链表提供灵活的邻接关系存储
 *
 *  字段说明：
 *    name  —— 顶点的可读名称（如城市名"北京"），用于用户界面显示
 *    first —— 指向该顶点边链表的第一个结点，NULL 表示孤立顶点
 * -------------------------------------------------------------------------- */
typedef struct {
    char     name[MAX_NAME];    /* 顶点名称字符串（UTF-8 编码，中文占3字节） */
    ArcNode *first;             /* 边链表头指针，NULL 表示无邻接边           */
} VNode;


/* --------------------------------------------------------------------------
 *  ALGraph —— 邻接表表示的图
 *
 *  设计说明：
 *    这是整个程序的核心数据结构。采用"静态数组 + 链表"的邻接表表示法：
 *      - vertices[] 数组：存储所有顶点，下标 0 闲置，1 ~ vexNum 有效
 *      - 每个顶点的 first 指针：引出一条边链表
 *
 *    选择邻接表而非邻接矩阵的原因：
 *      1. 稀疏图（边数 << 顶点数?）下，邻接表空间复杂度 O(V+E)，
 *         远优于邻接矩阵的 O(V?)
 *      2. 遍历某顶点的所有邻接点时，邻接表只需遍历实际存在的边
 *      3. 对于课程设计场景，邻接表更能体现链表操作的练习价值
 *
 *  字段说明：
 *    vertices —— 顶点数组，下标 1 ~ MAX_VERTEX 有效
 *    vexNum   —— 当前顶点数（0 ~ MAX_VERTEX）
 *    arcNum   —— 当前边数（无向图中，一条物理边计为 1）
 * -------------------------------------------------------------------------- */
typedef struct {
    VNode vertices[MAX_VERTEX + 1]; /* 顶点数组，下标 0 闲置，1~n 有效     */
    int   vexNum;                   /* 当前顶点数                           */
    int   arcNum;                   /* 当前边数（无向图按物理边计数）       */
} ALGraph;


/* --------------------------------------------------------------------------
 *  TreeEdge —— 生成树中的有向边
 *
 *  设计说明：
 *    生成树是有向的：从根结点出发，每条边代表"父→子"的遍历关系。
 *    虽然原图是无向的，但遍历过程天然形成有向的树结构。
 *
 *  字段说明：
 *    from —— 边的起点（父结点编号）
 *    to   —— 边的终点（子结点编号）
 * -------------------------------------------------------------------------- */
typedef struct {
    int from;       /* 边的起点（父结点），取值范围: 1 ~ MAX_VERTEX */
    int to;         /* 边的终点（子结点），取值范围: 1 ~ MAX_VERTEX */
} TreeEdge;


/* --------------------------------------------------------------------------
 *  SpanTree —— 生成树（深度/广度优先生成树）
 *
 *  设计说明：
 *    遍历连通图的过程中，每"发现"一个新顶点，就记录下是从哪个
 *    顶点发现的，这些"发现边"构成一棵生成树。
 *
 *    对于 n 个顶点的连通图，生成树恰好有 n-1 条边。
 *    本结构使用定长数组存储边集，配合 edgeCount 记录实际边数。
 *
 *  字段说明：
 *    edges     —— 边集数组，最多 MAX_VERTEX-1 条边
 *    edgeCount —— 当前已记录的边数
 *    root      —— 生成树的根结点编号（遍历的起始顶点）
 * -------------------------------------------------------------------------- */
typedef struct {
    TreeEdge edges[MAX_VERTEX]; /* 生成树边集，最多 n-1 条边              */
    int      edgeCount;         /* 当前已记录的边数（0 ~ MAX_VERTEX-1）   */
    int      root;              /* 生成树的根结点编号                     */
} SpanTree;


/* --------------------------------------------------------------------------
 *  Stack —— 顺序栈（用于非递归 DFS 遍历）
 *
 *  设计说明：
 *    DFS 的本质是"后进先出"（LIFO），递归版本利用系统调用栈实现，
 *    而非递归版本则需要显式维护一个栈。
 *
 *    栈中存储的是顶点编号（int），容量为 MAX_VERTEX，
 *    因为最多只有 MAX_VERTEX 个顶点需要入栈。
 *
 *    采用静态数组实现而非动态链表，原因：
 *      1. 栈的最大深度已知（不超过顶点数）
 *      2. 避免频繁 malloc/free，提高性能
 *      3. 代码更简洁，适合教学演示
 *
 *  字段说明：
 *    data —— 存储栈元素的数组
 *    top  —— 栈顶指针，-1 表示空栈
 * -------------------------------------------------------------------------- */
typedef struct {
    int data[MAX_VERTEX];       /* 栈存储数组                             */
    int top;                    /* 栈顶指针，-1 表示空栈                  */
} Stack;


/* --------------------------------------------------------------------------
 *  Queue —— 循环队列（用于 BFS 遍历）
 *
 *  设计说明：
 *    BFS 的本质是"先进先出"（FIFO），使用队列管理待访问的顶点。
 *
 *    采用循环队列而非普通数组队列，原因：
 *      1. 普通数组队列在出队后，前面的空间无法复用
 *      2. 循环队列通过取模运算实现"首尾相接"，空间利用率 100%
 *      3. 配合 size 字段，无需牺牲一个空间来区分"满"和"空"
 *
 *  字段说明：
 *    data  —— 循环队列存储数组
 *    front —— 队头指针，指向下一个出队元素的位置
 *    rear  —— 队尾指针，指向下一个入队元素的位置
 *    size  —— 当前队列中的元素个数（用于判断空/满）
 * -------------------------------------------------------------------------- */
typedef struct {
    int data[MAX_VERTEX];       /* 循环队列存储数组                       */
    int front;                  /* 队头指针                               */
    int rear;                   /* 队尾指针                               */
    int size;                   /* 当前元素个数                           */
} Queue;


/* ==========================================================================
 *                          栈操作函数
 * ==========================================================================
 *  以下四个函数封装了栈的基本操作，供非递归 DFS 调用。
 *  栈采用"top 指向栈顶元素"的约定：
 *    - 空栈: top == -1
 *    - 入栈: top 先加 1，再赋值
 *    - 出栈: 先取值，top 再减 1
 * ========================================================================== */


/*
 * stackInit —— 初始化栈
 *
 * 功能: 将栈重置为空状态
 * 参数: s —— 指向 Stack 结构体的指针（不可为 NULL）
 * 返回: 无
 *
 * 设计说明:
 *   仅需将 top 置为 -1 即可标记空栈，无需清零 data 数组，
 *   因为空栈的判定完全依赖 top 指针。
 */
void stackInit(Stack *s) {
    s->top = -1;
}


/*
 * stackEmpty —— 判断栈是否为空
 *
 * 功能: 检查栈中是否有元素
 * 参数: s —— 指向 Stack 结构体的指针（不可为 NULL）
 * 返回: true  —— 栈为空
 *       false —— 栈非空
 */
bool stackEmpty(Stack *s) {
    return s->top == -1;
}


/*
 * stackPush —— 元素入栈
 *
 * 功能: 将一个整数压入栈顶
 * 参数: s   —— 指向 Stack 结构体的指针（不可为 NULL）
 *       val —— 要入栈的顶点编号
 * 返回: 无
 *
 * 边界处理:
 *   若栈已满（top >= MAX_VERTEX - 1），打印错误信息并返回，
 *   不进行越界写入。在本程序中，栈满的情况理论上不会发生，
 *   因为入栈的顶点数不会超过图的顶点数上限。
 */
void stackPush(Stack *s, int val) {
    if (s->top >= MAX_VERTEX - 1) {
        printf("错误：栈溢出！\n");
        return;
    }
    s->data[++(s->top)] = val;
}


/*
 * stackPop —— 元素出栈
 *
 * 功能: 弹出并返回栈顶元素
 * 参数: s —— 指向 Stack 结构体的指针（不可为 NULL）
 * 返回: 栈顶元素值；若栈为空，返回 -1 并打印错误信息
 *
 * 注意:
 *   调用方应确保栈非空再调用此函数，返回 -1 仅作为异常哨兵值。
 */
int stackPop(Stack *s) {
    if (stackEmpty(s)) {
        printf("错误：栈为空！\n");
        return -1;
    }
    return s->data[(s->top)--];
}


/* ==========================================================================
 *                          队列操作函数
 * ==========================================================================
 *  以下四个函数封装了循环队列的基本操作，供 BFS 调用。
 *
 *  循环队列的核心技巧：
 *    - 入队: data[rear] = val; rear = (rear + 1) % MAX_VERTEX;
 *    - 出队: val = data[front]; front = (front + 1) % MAX_VERTEX;
 *    - 判空: size == 0
 *    - 判满: size >= MAX_VERTEX
 *
 *  使用 size 字段而非"牺牲一个空间"的方式来区分队空和队满，
 *  这样 MAX_VERTEX 个空间都能被充分利用。
 * ========================================================================== */


/*
 * queueInit —— 初始化队列
 *
 * 功能: 将队列重置为空状态
 * 参数: q —— 指向 Queue 结构体的指针（不可为 NULL）
 * 返回: 无
 */
void queueInit(Queue *q) {
    q->front = 0;
    q->rear  = 0;
    q->size  = 0;
}


/*
 * queueEmpty —— 判断队列是否为空
 *
 * 功能: 检查队列中是否有元素
 * 参数: q —— 指向 Queue 结构体的指针（不可为 NULL）
 * 返回: true  —— 队列为空
 *       false —— 队列非空
 */
bool queueEmpty(Queue *q) {
    return q->size == 0;
}


/*
 * queueEnqueue —— 元素入队
 *
 * 功能: 将一个整数添加到队尾
 * 参数: q   —— 指向 Queue 结构体的指针（不可为 NULL）
 *       val —— 要入队的顶点编号
 * 返回: 无
 *
 * 边界处理:
 *   若队列已满（size >= MAX_VERTEX），打印错误信息并返回。
 */
void queueEnqueue(Queue *q, int val) {
    if (q->size >= MAX_VERTEX) {
        printf("错误：队列已满！\n");
        return;
    }
    q->data[q->rear] = val;
    q->rear = (q->rear + 1) % MAX_VERTEX;   /* 循环推进 rear 指针 */
    q->size++;
}


/*
 * queueDequeue —— 元素出队
 *
 * 功能: 移除并返回队头元素
 * 参数: q —— 指向 Queue 结构体的指针（不可为 NULL）
 * 返回: 队头元素值；若队列为空，返回 -1 并打印错误信息
 */
int queueDequeue(Queue *q) {
    if (queueEmpty(q)) {
        printf("错误：队列为空！\n");
        return -1;
    }
    int val = q->data[q->front];
    q->front = (q->front + 1) % MAX_VERTEX;  /* 循环推进 front 指针 */
    q->size--;
    return val;
}


/* ==========================================================================
 *                          图的基本操作
 * ==========================================================================
 *  本节实现了邻接表的完整生命周期管理：
 *    初始化 → 顶点/边的增删查 → 打印显示 → 内存释放
 *
 *  关键设计决策：
 *    · 顶点编号采用 1-based 索引（下标 0 闲置），简化用户交互
 *    · 边的插入采用"头插法"，新边插入到链表头部，O(1) 时间复杂度
 *    · 无向图的每条边在两端各存储一次，保证邻接关系的对称性
 * ========================================================================== */


/*
 * graphInit —— 初始化图
 *
 * 功能: 将图重置为空状态，所有顶点的边指针置 NULL，名称清零
 * 参数: g —— 指向 ALGraph 结构体的指针（不可为 NULL）
 * 返回: 无
 *
 * 设计说明:
 *   遍历所有顶点槽位（包括闲置的下标 0），确保不会有野指针。
 *   使用 memset 清零名称数组，比逐字符赋值更高效。
 */
void graphInit(ALGraph *g) {
    g->vexNum = 0;
    g->arcNum = 0;
    for (int i = 0; i <= MAX_VERTEX; i++) {
        g->vertices[i].first = NULL;
        memset(g->vertices[i].name, 0, MAX_NAME);
    }
}


/*
 * graphFindVex —— 按名称查找顶点
 *
 * 功能: 在图中查找指定名称的顶点，返回其编号
 * 参数: g    —— 指向 ALGraph 结构体的指针（不可为 NULL）
 *       name —— 要查找的顶点名称字符串
 * 返回: 顶点编号（1-based），若未找到返回 0
 *
 * 算法: 线性搜索，逐一比较顶点名称
 * 时间复杂度: O(n)，n 为顶点数
 */
int graphFindVex(ALGraph *g, const char *name) {
    for (int i = 1; i <= g->vexNum; i++) {
        if (strcmp(g->vertices[i].name, name) == 0) {
            return i;
        }
    }
    return 0;
}


/*
 * graphAddVex —— 添加顶点
 *
 * 功能: 向图中添加一个新顶点，若已存在同名顶点则直接返回其编号
 * 参数: g    —— 指向 ALGraph 结构体的指针（不可为 NULL）
 *       name —— 新顶点的名称
 * 返回: 新顶点的编号（1-based），失败返回 0
 *
 * 设计说明:
 *   采用"幂等"设计——重复添加同名顶点不会产生重复条目，
 *   而是返回已有顶点的编号。这简化了上层调用方的逻辑。
 */
int graphAddVex(ALGraph *g, const char *name) {
    /*--- 检查是否已存在同名顶点 ---*/
    int idx = graphFindVex(g, name);
    if (idx > 0) return idx;

    if (g->vexNum >= MAX_VERTEX) {
        printf("错误：顶点数已达上限 %d ！\n", MAX_VERTEX);
        return 0;
    }

    /*--- 在数组末尾追加新顶点 ---*/
    g->vexNum++;
    strncpy(g->vertices[g->vexNum].name, name, MAX_NAME - 1);
    g->vertices[g->vexNum].first = NULL;
    return g->vexNum;
}


/*
 * graphAddEdge —— 添加无向边
 *
 * 功能: 在邻接表中添加一条连接 v1 和 v2 的无向边
 * 参数: g  —— 指向 ALGraph 结构体的指针（不可为 NULL）
 *       v1 —— 第一个顶点的编号（1-based）
 *       v2 —— 第二个顶点的编号（1-based）
 * 返回: 无
 *
 * 算法:
 *   无向图的一条边需要在两个顶点的链表中各存储一次：
 *     1. 创建 ArcNode p，adjvex = v2，头插到 v1 的链表
 *     2. 创建 ArcNode q，adjvex = v1，头插到 v2 的链表
 *
 * 异常处理:
 *   若第二次 malloc 失败，会回滚第一次的插入操作（释放 p 并
 *   恢复 v1 的链表头指针），保证图结构的一致性。
 *
 * 时间复杂度: O(1)（头插法）
 */
void graphAddEdge(ALGraph *g, int v1, int v2) {
    /*--- 第一步：添加 v1 → v2 的边 ---*/
    ArcNode *p = (ArcNode *)malloc(sizeof(ArcNode));
    if (!p) {
        printf("错误：内存分配失败！\n");
        return;
    }
    p->adjvex = v2;
    p->next = g->vertices[v1].first;   /* 头插法：新结点指向原链表头 */
    g->vertices[v1].first = p;          /* 更新链表头为新结点         */

    /*--- 第二步：添加 v2 → v1 的边（对称） ---*/
    ArcNode *q = (ArcNode *)malloc(sizeof(ArcNode));
    if (!q) {
        /* 回滚：释放第一步分配的结点，恢复 v1 的链表 */
        printf("错误：内存分配失败！回滚已添加的边。\n");
        g->vertices[v1].first = p->next;
        free(p);
        return;
    }
    q->adjvex = v1;
    q->next = g->vertices[v2].first;
    g->vertices[v2].first = q;

    g->arcNum++;    /* 物理边数加 1（不是 2，因为无向图按物理边计数） */
}


/*
 * graphPrint —— 打印邻接表
 *
 * 功能: 以直观的文本格式显示图的邻接表结构
 * 参数: g —— 挋向 ALGraph 结构体的指针（不可为 NULL）
 * 返回: 无
 *
 * 输出格式:
 *   每行显示一个顶点及其所有邻接点，形如：
 *     [ 1] 北京       → 天津(2) → 石家庄(3) → 沈阳(6)
 */
void graphPrint(ALGraph *g) {
    printf("\n╔══════════════════════════════════════════╗\n");
    printf("║           邻 接 表 显 示                 ║\n");
    printf("╚══════════════════════════════════════════╝\n");
    printf("  顶点数: %d  边数: %d\n\n", g->vexNum, g->arcNum);

    for (int i = 1; i <= g->vexNum; i++) {
        printf("  [%2d] %-10s → ", i, g->vertices[i].name);
        ArcNode *p = g->vertices[i].first;
        if (!p) {
            printf("(无邻接点)");
        }
        while (p) {
            printf("%s(%d)", g->vertices[p->adjvex].name, p->adjvex);
            if (p->next) printf(" → ");
            p = p->next;
        }
        printf("\n");
    }
    printf("\n");
}


/*
 * graphDestroy —— 释放图的内存
 *
 * 功能: 释放图中所有动态分配的边结点，防止内存泄漏
 * 参数: g —— 指向 ALGraph 结构体的指针（不可为 NULL）
 * 返回: 无
 *
 * 设计说明:
 *   每个顶点的边链表是通过 malloc 分配的，程序结束前必须逐一释放。
 *   采用"遍历释放"模式：用 tmp 暂存当前结点，先移动指针再 free。
 *   释放后将 first 置为 NULL，避免悬垂指针。
 */
void graphDestroy(ALGraph *g) {
    for (int i = 1; i <= g->vexNum; i++) {
        ArcNode *p = g->vertices[i].first;
        while (p) {
            ArcNode *tmp = p;   /* 暂存当前结点 */
            p = p->next;        /* 先移动指针   */
            free(tmp);          /* 再释放结点   */
        }
        g->vertices[i].first = NULL;
    }
}


/* ==========================================================================
 *                          生成树操作函数
 * ==========================================================================
 *  生成树（Spanning Tree）是遍历过程中自然形成的树结构：
 *    · 从起始顶点（根）出发
 *    · 每当"发现"一个新的未访问顶点，就记录一条"发现边"
 *    · 所有发现边构成一棵以起始顶点为根的有向树
 *
 *  本节还实现了生成树的两种输出方式：
 *    1. 边集列表 —— 简单罗列所有边
 *    2. 凹入表（Indented Tree）—— 使用 Unicode 字符绘制树形结构
 * ========================================================================== */


/*
 * treeInit —— 初始化生成树
 *
 * 功能: 将生成树重置为空状态
 * 参数: t    —— 指向 SpanTree 结构体的指针
 *       root —— 生成树的根结点编号
 * 返回: 无
 */
void treeInit(SpanTree *t, int root) {
    t->edgeCount = 0;
    t->root = root;
    memset(t->edges, 0, sizeof(t->edges));
}


/*
 * treeAddEdge —— 向生成树添加一条有向边
 *
 * 功能: 记录一条"父→子"的遍历边
 * 参数: t    —— 指向 SpanTree 结构体的指针
 *       from —— 边的起点（父结点编号）
 *       to   —— 边的终点（子结点编号）
 * 返回: 无
 *
 * 边界处理:
 *   若边数已达上限（n-1 条），静默返回。
 */
void treeAddEdge(SpanTree *t, int from, int to) {
    if (t->edgeCount >= MAX_VERTEX - 1) return;
    t->edges[t->edgeCount].from = from;
    t->edges[t->edgeCount].to   = to;
    t->edgeCount++;
}


/*
 * treePrintEdges —— 打印生成树的边集
 *
 * 功能: 以列表形式输出生成树的所有边
 * 参数: t —— 指向 SpanTree 结构体的指针
 *       g —— 指向 ALGraph 的指针（用于获取顶点名称）
 * 返回: 无
 *
 * 输出格式:
 *     北京(1) → 天津(2)
 *     北京(1) → 石家庄(3)
 *     ...
 */
void treePrintEdges(SpanTree *t, ALGraph *g) {
    printf("  生成树边集（共 %d 条边）:\n", t->edgeCount);
    for (int i = 0; i < t->edgeCount; i++) {
        printf("    %s(%d) → %s(%d)\n",
               g->vertices[t->edges[i].from].name, t->edges[i].from,
               g->vertices[t->edges[i].to].name,   t->edges[i].to);
    }
    printf("\n");
}


/*
 * treeGetChildren —— 获取某结点的所有子结点
 *
 * 功能: 在生成树的边集中，找出所有以 node 为起点的边，收集终点
 * 参数: t        —— 指向 SpanTree 结构体的指针
 *       node     —— 要查询的结点编号
 *       children —— 输出数组，用于存放子结点编号（调用方需保证足够大）
 * 返回: 子结点个数
 *
 * 算法: 线性扫描边集，时间复杂度 O(E)，E 为生成树边数
 */
int treeGetChildren(SpanTree *t, int node, int *children) {
    int count = 0;
    for (int i = 0; i < t->edgeCount; i++) {
        if (t->edges[i].from == node) {
            children[count++] = t->edges[i].to;
        }
    }
    return count;
}


/*
 * treePrintHelper —— 递归打印生成树（凹入表核心函数）
 *
 * 功能: 以树形缩进格式递归打印生成树的每个结点
 * 参数: g         —— 指向 ALGraph 的指针（用于获取顶点名称）
 *       t         —— 指向 SpanTree 结构体的指针
 *       node      —— 当前要打印的结点编号
 *       depth     —— 当前结点在树中的深度（根结点深度为 0）
 *       isLastArr —— 状态数组，记录每一层的"是否为最后一个兄弟"
 * 返回: 无
 *
 * 算法思路（凹入表绘制）:
 *   1. 对于当前结点，根据其在兄弟序列中的位置选择连接线：
 *      · 不是最后一个兄弟 → "├── "（还有后续兄弟）
 *      · 是最后一个兄弟   → "└── "（分支结束）
 *   2. 对于上层的连接线，根据 isLastArr 状态选择：
 *      · 上层还有后续兄弟 → "│   "（垂直连接线）
 *      · 上层已是最后兄弟 → "    "（空白填充）
 *   3. 获取当前结点的子结点，标记最后一个子结点，递归处理
 *
 * 时间复杂度: O(n)，n 为生成树结点数
 * 空间复杂度: O(n)（递归栈深度 + isLastArr 数组）
 */
void treePrintHelper(SpanTree *t, ALGraph *g, int node, int depth, bool *isLastArr) {
    /*--- 打印缩进和连接线 ---*/
    for (int i = 0; i < depth; i++) {
        if (i == depth - 1) {
            /* 最内层：根据是否为最后一个兄弟选择连接符 */
            printf("%s", isLastArr[i] ? "└── " : "├── ");
        } else {
            /* 中间层：根据上层是否为最后一个兄弟选择垂直线或空白 */
            printf("%s", isLastArr[i] ? "    " : "│   ");
        }
    }
    printf("%s(%d)\n", g->vertices[node].name, node);

    /*--- 获取子结点并递归打印 ---*/
    int children[MAX_VERTEX];
    int childCount = treeGetChildren(t, node, children);

    for (int i = 0; i < childCount; i++) {
        isLastArr[depth] = (i == childCount - 1);  /* 标记是否为最后一个兄弟 */
        treePrintHelper(t, g, children[i], depth + 1, isLastArr);
    }
}


/*
 * treePrint —— 打印生成树（凹入表/树形结构）
 *
 * 功能: 以美观的树形结构输出生成树
 * 参数: t —— 指向 SpanTree 结构体的指针
 *       g —— 指向 ALGraph 的指针
 * 返回: 无
 *
 * 输出示例:
 *   北京(1)
 *   ├── 天津(2)
 *   │   └── 济南(5)
 *   │       └── 青岛(8)
 *   ├── 石家庄(3)
 *   │   └── 郑州(4)
 *   └── 沈阳(6)
 *       └── 大连(7)
 */
void treePrint(SpanTree *t, ALGraph *g) {
    printf("  生成树（树形结构）:\n\n");
    bool isLastArr[MAX_VERTEX] = {false};   /* 初始化为全 false */
    treePrintHelper(t, g, t->root, 0, isLastArr);
    printf("\n");
}


/* ==========================================================================
 *                    DFS 遍历（非递归，用栈实现）
 * ==========================================================================
 *  深度优先遍历（Depth-First Search）的核心思想：
 *    从起始顶点出发，沿着一条路径尽可能深地探索，
 *    直到无法继续时回溯，再探索其他分支。
 *
 *  为什么选择非递归实现？
 *    1. 递归版本虽然简洁，但受限于系统栈深度（通常 ~1MB）
 *       对于大规模图，可能导致栈溢出
 *    2. 非递归版本使用显式栈，栈空间在堆上分配，容量更大
 *    3. 非递归实现更便于调试和单步跟踪
 *
 *  关键技巧 —— 逆序入栈：
 *    邻接表中的邻接点是"头插法"建立的，顺序是逆序的。
 *    为了使遍历顺序与递归版本一致，需要将邻接点收集到
 *    临时数组中，再逆序入栈。
 *
 *  时间复杂度: O(V + E)，V 为顶点数，E 为边数
 *  空间复杂度: O(V)，visited 数组 + 栈空间
 * ========================================================================== */


/*
 * dfsNonRecursive —— 非递归深度优先遍历
 *
 * 功能: 从指定顶点出发，执行 DFS 遍历，构建 DFS 生成树
 * 参数: g     —— 指向 ALGraph 结构体的指针
 *       start —— 起始顶点编号（1-based，取值范围: 1 ~ vexNum）
 *       tree  —— 输出参数，用于存储 DFS 生成树
 * 返回: 无（遍历序列直接输出到标准输出）
 *
 * 算法步骤:
 *   1. 初始化访问标记数组，将起始顶点入栈并标记
 *   2. 循环（栈非空时）：
 *      a. 弹出栈顶元素 v，输出访问
 *      b. 收集 v 的所有未访问邻接点到临时数组
 *      c. 将临时数组中的元素逆序入栈（保证遍历顺序）
 *      d. 入栈的同时标记为已访问，并记录生成树边
 *   3. 栈空时遍历结束
 */
void dfsNonRecursive(ALGraph *g, int start, SpanTree *tree) {
    bool visited[MAX_VERTEX + 1];   /* 访问标记数组，下标 1 ~ MAX_VERTEX 有效 */
    memset(visited, false, sizeof(visited));

    treeInit(tree, start);          /* 初始化 DFS 生成树 */

    Stack s;
    stackInit(&s);

    /*--- 起始顶点入栈并标记 ---*/
    stackPush(&s, start);
    visited[start] = true;

    printf("  DFS遍历序列: ");

    while (!stackEmpty(&s)) {
        int v = stackPop(&s);
        printf("%s(%d) ", g->vertices[v].name, v);  /* 访问当前顶点 */

        /*
         * 收集所有未访问的邻接点，然后逆序入栈。
         * 为什么需要逆序？
         *   邻接表中邻接点的存储顺序是头插法的逆序，
         *   而递归 DFS 会按链表正序访问。
         *   为了使非递归版本的遍历顺序与递归版本一致，
         *   需要先收集到数组中，再从后往前入栈。
         *   这样栈顶始终是"第一个"邻接点。
         */
        int neighbors[MAX_VERTEX];
        int count = 0;

        ArcNode *p = g->vertices[v].first;
        while (p) {
            if (!visited[p->adjvex]) {
                neighbors[count++] = p->adjvex;
            }
            p = p->next;
        }

        /*--- 逆序入栈，同时标记访问和记录生成树边 ---*/
        for (int i = count - 1; i >= 0; i--) {
            int w = neighbors[i];
            visited[w] = true;                      /* 标记为已访问     */
            stackPush(&s, w);                       /* 入栈             */
            treeAddEdge(tree, v, w);                /* 记录生成树边     */
        }
    }

    printf("\n\n");
}


/* ==========================================================================
 *                     BFS 遍历（用队列实现）
 * ==========================================================================
 *  广度优先遍历（Breadth-First Search）的核心思想：
 *    从起始顶点出发，先访问所有距离为 1 的顶点，
 *    再访问所有距离为 2 的顶点，逐层扩展，直到所有顶点都被访问。
 *
 *  BFS 与 DFS 的对比：
 *    ┌──────────┬─────────────────┬─────────────────┐
 *    │   特性   │      DFS        │      BFS        │
 *    ├──────────┼─────────────────┼─────────────────┤
 *    │ 数据结构 │     栈(LIFO)    │    队列(FIFO)   │
 *    │ 搜索策略 │   深度优先      │   广度优先      │
 *    │ 生成树   │   深而窄        │   浅而宽        │
 *    │ 最短路径 │   不保证        │   保证(无权图)  │
 *    │ 空间开销 │   O(树高)       │   O(最大宽度)   │
 *    └──────────┴─────────────────┴─────────────────┘
 *
 *  时间复杂度: O(V + E)，V 为顶点数，E 为边数
 *  空间复杂度: O(V)，visited 数组 + 队列空间
 * ========================================================================== */


/*
 * bfsNonRecursive —— 广度优先遍历
 *
 * 功能: 从指定顶点出发，执行 BFS 遍历，构建 BFS 生成树
 * 参数: g     —— 指向 ALGraph 结构体的指针
 *       start —— 起始顶点编号（1-based，取值范围: 1 ~ vexNum）
 *       tree  —— 输出参数，用于存储 BFS 生成树
 * 返回: 无（遍历序列直接输出到标准输出）
 *
 * 算法步骤:
 *   1. 初始化访问标记数组，将起始顶点入队并标记
 *   2. 循环（队列非空时）：
 *      a. 出队一个顶点 v，输出访问
 *      b. 遍历 v 的所有邻接点
 *      c. 未访问的邻接点标记、入队，并记录生成树边
 *   3. 队列空时遍历结束
 */
void bfsNonRecursive(ALGraph *g, int start, SpanTree *tree) {
    bool visited[MAX_VERTEX + 1];   /* 访问标记数组 */
    memset(visited, false, sizeof(visited));

    treeInit(tree, start);          /* 初始化 BFS 生成树 */

    Queue q;
    queueInit(&q);

    /*--- 起始顶点入队并标记 ---*/
    queueEnqueue(&q, start);
    visited[start] = true;

    printf("  BFS遍历序列: ");

    while (!queueEmpty(&q)) {
        int v = queueDequeue(&q);
        printf("%s(%d) ", g->vertices[v].name, v);  /* 访问当前顶点 */

        /*--- 遍历所有邻接点，未访问的入队 ---*/
        ArcNode *p = g->vertices[v].first;
        while (p) {
            if (!visited[p->adjvex]) {
                visited[p->adjvex] = true;              /* 标记为已访问     */
                queueEnqueue(&q, p->adjvex);            /* 入队             */
                treeAddEdge(tree, v, p->adjvex);        /* 记录生成树边     */
            }
            p = p->next;
        }
    }

    printf("\n\n");
}


/* ==========================================================================
 *                        图数据文件读写
 * ==========================================================================
 *  本节实现了图数据的持久化存储，支持将图保存到文件和从文件加载。
 *
 *  文件格式说明:
 *    ┌──────────────────────────────────────────────────┐
 *    │ 第 1 行:  顶点数  边数                            │
 *    │ 第 2~n+1 行:  编号  名称（每行一个顶点）           │
 *    │ 第 n+2~n+m+1 行:  起点  终点（每行一条边）         │
 *    └──────────────────────────────────────────────────┘
 *
 *  注意事项:
 *    · 无向图的边在文件中只记录一次（去重），加载时自动添加对称边
 *    · 保存时使用 printed[][] 二维数组做去重标记
 *    · 加载时按顺序重建顶点和边，保持编号一致性
 * ========================================================================== */


/*
 * graphSaveToFile —— 将图数据保存到文件
 *
 * 功能: 将图的顶点和边信息序列化到文本文件
 * 参数: g        —— 指向 ALGraph 结构体的指针
 *       filename —— 目标文件路径
 * 返回: 无
 *
 * 写入逻辑:
 *   1. 第一行写入顶点数和边数
 *   2. 随后 n 行，每行写入一个顶点的编号和名称
 *   3. 随后 m 行，每行写入一条边的两个端点（去重）
 *   4. 去重策略：使用 printed[u][v] 标记，无向边只记录一次
 */
void graphSaveToFile(ALGraph *g, const char *filename) {
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        printf("错误：无法打开文件 %s 进行写入！\n", filename);
        return;
    }

    /*--- 写入顶点数和边数 ---*/
    fprintf(fp, "%d %d\n", g->vexNum, g->arcNum);

    /*--- 写入顶点信息 ---*/
    for (int i = 1; i <= g->vexNum; i++) {
        fprintf(fp, "%d %s\n", i, g->vertices[i].name);
    }

    /*--- 写入边信息（无向边去重） ---*/
    bool printed[MAX_VERTEX + 1][MAX_VERTEX + 1];
    memset(printed, false, sizeof(printed));

    for (int i = 1; i <= g->vexNum; i++) {
        ArcNode *p = g->vertices[i].first;
        while (p) {
            int u = i, v = p->adjvex;
            if (!printed[u][v]) {
                fprintf(fp, "%d %d\n", u, v);
                printed[u][v] = true;   /* 标记两个方向都已记录 */
                printed[v][u] = true;
            }
            p = p->next;
        }
    }

    fclose(fp);
    printf("  图数据已保存到文件: %s\n", filename);
}


/*
 * graphLoadFromFile —— 从文件加载图数据
 *
 * 功能: 从文本文件中读取图的顶点和边信息，重建图结构
 * 参数: g        —— 指向 ALGraph 结构体的指针（会被重新初始化）
 *       filename —— 源文件路径
 * 返回: 1 —— 加载成功
 *       0 —— 加载失败（文件不存在或格式错误）
 *
 * 读取逻辑:
 *   1. 先初始化图，清空旧数据
 *   2. 读取第一行的顶点数和边数
 *   3. 逐行读取顶点信息（编号和名称）
 *   4. 逐行读取边信息，通过 graphAddEdge 自动建立双向边
 *   5. 任何步骤失败都会关闭文件并返回 0
 */
int graphLoadFromFile(ALGraph *g, const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        printf("错误：无法打开文件 %s ！\n", filename);
        return 0;
    }

    graphInit(g);   /* 清空旧数据 */

    int vexNum, arcNum;
    if (fscanf(fp, "%d %d", &vexNum, &arcNum) != 2) {
        printf("错误：文件格式不正确！\n");
        fclose(fp);
        return 0;
    }

    /*--- 读取顶点数据 ---*/
    for (int i = 1; i <= vexNum; i++) {
        int idx;
        char name[MAX_NAME];
        if (fscanf(fp, "%d %s", &idx, &name) != 2) {
            printf("错误：读取顶点数据失败！\n");
            fclose(fp);
            return 0;
        }
        strncpy(g->vertices[idx].name, name, MAX_NAME - 1);
        g->vertices[idx].name[MAX_NAME - 1] = '\0';    /* 确保字符串终止 */
        g->vertices[idx].first = NULL;
    }
    g->vexNum = vexNum;

    /*--- 读取边数据 ---*/
    for (int i = 0; i < arcNum; i++) {
        int u, v;
        if (fscanf(fp, "%d %d", &u, &v) != 2) {
            printf("错误：读取边数据失败！\n");
            fclose(fp);
            return 0;
        }
        graphAddEdge(g, u, v);  /* 自动建立双向边 */
    }

    fclose(fp);
    printf("  图数据已从文件 %s 加载成功！\n", filename);
    return 1;
}


/* ==========================================================================
 *                     测试数据：城市间的关系图
 * ==========================================================================
 *  构建一个以中国城市为顶点的无向连通图，用于快速演示和测试。
 *
 *  图结构示意图:
 *
 *         北京(1) ─── 天津(2) ─── 济南(5)
 *           │  ╲                    │
 *           │   ╲                   │
 *        石家庄(3)  沈阳(6)      青岛(8)
 *           │         │
 *           │         │
 *        郑州(4)   大连(7)
 *
 *  顶点集合: {北京, 天津, 石家庄, 郑州, 济南, 沈阳, 大连, 青岛}
 *  边集合:   {(1,2), (1,3), (1,6), (2,5), (3,4), (5,8), (6,7)}
 *  顶点数: 8    边数: 7
 *
 *  设计意图:
 *    · 8 个顶点规模适中，便于观察遍历过程和生成树结构
 *    · 树状结构（无环），DFS 和 BFS 的生成树与原图相同
 *    · 北京作为中心结点，连接三个分支，便于对比两种遍历方式的差异
 * ========================================================================== */


/*
 * graphCreateTest —— 创建内置测试图
 *
 * 功能: 构建一个包含 8 个城市、7 条边的无向连通图
 * 参数: g —— 指向 ALGraph 结构体的指针（会被重新初始化）
 * 返回: 无
 */
void graphCreateTest(ALGraph *g) {
    graphInit(g);

    /*--- 添加 8 个城市作为顶点 ---*/
    graphAddVex(g, "北京");      /* 编号 1 */
    graphAddVex(g, "天津");      /* 编号 2 */
    graphAddVex(g, "石家庄");    /* 编号 3 */
    graphAddVex(g, "郑州");      /* 编号 4 */
    graphAddVex(g, "济南");      /* 编号 5 */
    graphAddVex(g, "沈阳");      /* 编号 6 */
    graphAddVex(g, "大连");      /* 编号 7 */
    graphAddVex(g, "青岛");      /* 编号 8 */

    /*--- 添加 7 条边 ---*/
    graphAddEdge(g, 1, 2);      /* 北京   - 天津   */
    graphAddEdge(g, 1, 3);      /* 北京   - 石家庄 */
    graphAddEdge(g, 1, 6);      /* 北京   - 沈阳   */
    graphAddEdge(g, 2, 5);      /* 天津   - 济南   */
    graphAddEdge(g, 3, 4);      /* 石家庄 - 郑州   */
    graphAddEdge(g, 5, 8);      /* 济南   - 青岛   */
    graphAddEdge(g, 6, 7);      /* 沈阳   - 大连   */

    printf("  已创建测试图（8个城市，7条边）\n");
}


/* ==========================================================================
 *                       菜单驱动交互界面
 * ==========================================================================
 *  本节实现了基于文本菜单的用户交互系统。
 *  采用经典的"主循环 + switch-case"架构：
 *    1. 显示菜单选项
 *    2. 读取用户输入
 *    3. 根据选项分发到对应的功能函数
 *    4. 循环直到用户选择退出
 *
 *  输入验证策略:
 *    · 所有 scanf 调用都检查返回值，防止非法输入导致死循环
 *    · 非法输入时清空输入缓冲区（while(getchar() != '\n')）
 *    · 顶点编号有范围检查
 * ========================================================================== */


/*
 * printMenu —— 打印主菜单
 *
 * 功能: 在终端输出功能菜单，列出所有可用操作
 * 参数: 无
 * 返回: 无
 */
void printMenu(void) {
    printf("╔══════════════════════════════════════════════════╗\n");
    printf("║           图遍历演示系统 - 主菜单               ║\n");
    printf("╠══════════════════════════════════════════════════╣\n");
    printf("║  1. 创建图（手动输入）                           ║\n");
    printf("║  2. 从文件加载图                                 ║\n");
    printf("║  3. 保存图到文件                                 ║\n");
    printf("║  4. 显示邻接表                                   ║\n");
    printf("║  5. DFS遍历（非递归）                             ║\n");
    printf("║  6. BFS遍历                                       ║\n");
    printf("║  7. 同时执行DFS和BFS并打印生成树                  ║\n");
    printf("║  8. 使用内置测试数据                             ║\n");
    printf("║  0. 退出程序                                     ║\n");
    printf("╚══════════════════════════════════════════════════╝\n");
    printf("  请输入选项: ");
}


/*
 * createGraphManual —— 手动创建图
 *
 * 功能: 通过标准输入交互式地创建一个图
 * 参数: g —— 指向 ALGraph 结构体的指针（会被重新初始化）
 * 返回: 无
 *
 * 交互流程:
 *   1. 读取顶点数 n
 *   2. 依次读取 n 个顶点的名称
 *   3. 读取边数 m
 *   4. 依次读取 m 条边的两个端点编号
 *
 * 输入验证:
 *   · 顶点数范围: 1 ~ MAX_VERTEX
 *   · 边的端点范围: 1 ~ n，且不允许自环（u != v）
 *   · 无效输入时提示重新输入
 */
void createGraphManual(ALGraph *g) {
    graphInit(g);

    int n, m;
    printf("\n  请输入顶点数 (1~%d): ", MAX_VERTEX);
    if (scanf("%d", &n) != 1 || n < 1 || n > MAX_VERTEX) {
        printf("  输入无效！\n");
        while (getchar() != '\n');
        return;
    }

    /*--- 输入顶点名称 ---*/
    for (int i = 1; i <= n; i++) {
        char name[MAX_NAME];
        printf("  请输入第 %d 个顶点的名称: ", i);
        if (scanf("%s", name) != 1) {
            printf("  输入无效！\n");
            while (getchar() != '\n');
            return;
        }
        graphAddVex(g, name);
    }

    printf("\n  请输入边数: ");
    if (scanf("%d", &m) != 1 || m < 0) {
        printf("  输入无效！\n");
        while (getchar() != '\n');
        return;
    }

    /*--- 输入边信息 ---*/
    printf("  请输入每条边的两个顶点编号（用空格分隔）:\n");
    for (int i = 0; i < m; i++) {
        int u, v;
        printf("  边 %d: ", i + 1);
        if (scanf("%d %d", &u, &v) != 2 ||
            u < 1 || u > n || v < 1 || v > n || u == v) {
            printf("  输入无效！请重新输入。\n");
            while (getchar() != '\n');
            i--;    /* 回退一步，重新输入当前边 */
            continue;
        }
        graphAddEdge(g, u, v);
    }

    printf("\n  图创建成功！\n");
}


/*
 * getStartVex —— 获取有效的起始顶点编号
 *
 * 功能: 提示用户输入遍历的起始顶点编号，并验证有效性
 * 参数: g —— 指向 ALGraph 结构体的指针
 * 返回: 有效的顶点编号（1-based），若图为空或输入无效返回 0
 */
int getStartVex(ALGraph *g) {
    if (g->vexNum == 0) {
        printf("  错误：图为空，请先创建图！\n");
        return 0;
    }

    int start;
    printf("  请输入起始顶点编号 (1~%d): ", g->vexNum);
    if (scanf("%d", &start) != 1 || start < 1 || start > g->vexNum) {
        printf("  输入无效！\n");
        while (getchar() != '\n');
        return 0;
    }
    return start;
}


/* ==========================================================================
 *                             主函数
 * ==========================================================================
 *  程序入口，负责：
 *    1. 显示欢迎信息
 *    2. 进入主事件循环（菜单驱动）
 *    3. 根据用户选择分发到对应功能
 *    4. 退出时释放所有动态分配的内存
 *
 *  整体流程:
 *    ┌─────────────────────────────────────────────────┐
 *    │                   程序启动                       │
 *    │                      ↓                          │
 *    │              显示欢迎信息                        │
 *    │                      ↓                          │
 *    │         ┌──→ 显示主菜单 ←──┐                    │
 *    │         │        ↓         │                    │
 *    │         │    读取用户选择   │                    │
 *    │         │        ↓         │                    │
 *    │         │   switch 分发    │                    │
 *    │         │     ↓    ↓       │                    │
 *    │         │  功能执行  退出   │                    │
 *    │         └────↑────┘  ↓     │                    │
 *    │              └───────┘     │                    │
 *    │                      ↓                          │
 *    │              释放图的内存                        │
 *    │                      ↓                          │
 *    │                   程序结束                       │
 *    └─────────────────────────────────────────────────┘
 * ========================================================================== */
int main(void) {
    ALGraph g;              /* 全局唯一的图实例 */
    graphInit(&g);          /* 初始化为空图     */

    int choice;             /* 用户菜单选择     */
    bool running = true;    /* 主循环控制标志   */

    /*--- 欢迎信息 ---*/
    printf("\n");
    printf("  ╔══════════════════════════════════════════════════╗\n");
    printf("  ║         欢迎使用图遍历演示系统                   ║\n");
    printf("  ║         作者：惠俊卓║\n");
    printf("  ║         班级：华信竞赛队A部║\n");
    printf("  ╚══════════════════════════════════════════════════╝\n\n");

    /* ==================== 主事件循环 ==================== */
    while (running) {
        printMenu();

        if (scanf("%d", &choice) != 1) {
            printf("  输入无效，请重新选择！\n");
            while (getchar() != '\n');
            continue;
        }

        switch (choice) {

        /*--- 选项 1: 手动创建图 ---*/
        case 1: {
            printf("\n  ── 创建图（手动输入）──\n");
            createGraphManual(&g);
            printf("\n");
            break;
        }

        /*--- 选项 2: 从文件加载图 ---*/
        case 2: {
            char filename[256];
            printf("\n  ── 从文件加载图 ──\n");
            printf("  请输入文件名: ");
            scanf("%s", filename);
            graphLoadFromFile(&g, filename);
            printf("\n");
            break;
        }

        /*--- 选项 3: 保存图到文件 ---*/
        case 3: {
            char filename[256];
            printf("\n  ── 保存图到文件 ──\n");
            if (g.vexNum == 0) {
                printf("  错误：图为空，请先创建图！\n");
            } else {
                printf("  请输入文件名: ");
                scanf("%s", filename);
                graphSaveToFile(&g, filename);
            }
            printf("\n");
            break;
        }

        /*--- 选项 4: 显示邻接表 ---*/
        case 4: {
            printf("\n  ── 显示邻接表 ──\n");
            if (g.vexNum == 0) {
                printf("  错误：图为空，请先创建图！\n");
            } else {
                graphPrint(&g);
            }
            break;
        }

        /*--- 选项 5: DFS 遍历（非递归） ---*/
        case 5: {
            printf("\n  ── DFS遍历（非递归）──\n");
            int start = getStartVex(&g);
            if (start > 0) {
                SpanTree tree;
                dfsNonRecursive(&g, start, &tree);
                treePrintEdges(&tree, &g);
                treePrint(&tree, &g);
            }
            break;
        }

        /*--- 选项 6: BFS 遍历 ---*/
        case 6: {
            printf("\n  ── BFS遍历 ──\n");
            int start = getStartVex(&g);
            if (start > 0) {
                SpanTree tree;
                bfsNonRecursive(&g, start, &tree);
                treePrintEdges(&tree, &g);
                treePrint(&tree, &g);
            }
            break;
        }

        /*--- 选项 7: 同时执行 DFS 和 BFS 并对比 ---*/
        case 7: {
            printf("\n  ── 同时执行DFS和BFS ──\n");
            int start = getStartVex(&g);
            if (start > 0) {
                SpanTree dfsTree, bfsTree;

                printf("\n  ┌─────────────────────────────────────────┐\n");
                printf("  │         深度优先遍历 (DFS)               │\n");
                printf("  └─────────────────────────────────────────┘\n");
                dfsNonRecursive(&g, start, &dfsTree);
                treePrintEdges(&dfsTree, &g);
                treePrint(&dfsTree, &g);

                printf("  ┌─────────────────────────────────────────┐\n");
                printf("  │         广度优先遍历 (BFS)               │\n");
                printf("  └─────────────────────────────────────────┘\n");
                bfsNonRecursive(&g, start, &bfsTree);
                treePrintEdges(&bfsTree, &g);
                treePrint(&bfsTree, &g);
            }
            break;
        }

        /*--- 选项 8: 使用内置测试数据 ---*/
        case 8: {
            printf("\n  ── 加载内置测试数据 ──\n");
            graphCreateTest(&g);
            graphPrint(&g);

            /* 保存测试数据到文件，方便后续加载复用 */
            graphSaveToFile(&g, "graph_test_data.txt");

            /* 从北京（编号 1）开始自动执行 DFS 和 BFS */
            int start = 1;
            SpanTree dfsTree, bfsTree;

            printf("\n  ┌─────────────────────────────────────────┐\n");
            printf("  │   从 %s(%d) 开始的DFS遍历               │\n",
                   g.vertices[start].name, start);
            printf("  └─────────────────────────────────────────┘\n");
            dfsNonRecursive(&g, start, &dfsTree);
            treePrintEdges(&dfsTree, &g);
            treePrint(&dfsTree, &g);

            printf("  ┌─────────────────────────────────────────┐\n");
            printf("  │   从 %s(%d) 开始的BFS遍历               │\n",
                   g.vertices[start].name, start);
            printf("  └─────────────────────────────────────────┘\n");
            bfsNonRecursive(&g, start, &bfsTree);
            treePrintEdges(&bfsTree, &g);
            treePrint(&bfsTree, &g);
            break;
        }

        /*--- 选项 0: 退出程序 ---*/
        case 0: {
            printf("\n  感谢使用图遍历演示系统，再见！\n\n");
            running = false;
            break;
        }

        /*--- 无效选项 ---*/
        default:
            printf("  无效选项，请重新输入！\n\n");
            break;
        }
    }

    /*--- 程序退出前，释放图的所有动态内存 ---*/
    graphDestroy(&g);

    return 0;
}
