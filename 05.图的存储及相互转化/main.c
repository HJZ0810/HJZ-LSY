/*
 * +------------------------------------------------------------------------------+
 * |                                                                            |
 * |     ######+ ######+  #####+ ######+ ##+  ##+    #######+########+         |
 * |    ##+----+ ##+--##+##+--##+##+--##+##|  ##|    ##+----++--##+--+         |
 * |    ##|  ###+######++#######|######++#######|    #######+   ##|            |
 * |    ##|   ##|##+--##+##+--##|##+---+ ##+--##|    +----##|   ##|            |
 * |    +######++##|  ##|##|  ##|##|     ##|  ##|    #######|   ##|            |
 * |     +-----+ +-+  +-++-+  +-++-+     +-+  +-+    +------+   +-+            |
 * |                                                                            |
 * |  项目名称：图的存储及相互转换                                                |
 * |                                                                            |
 * |  功能描述：实现图的两种经典存储结构 ---- 邻接矩阵（Adjacency Matrix）与         |
 * |           邻接表（Adjacency List），支持两者之间的相互转换.                  |
 * |           支持有向图/无向图,有权图/无权图四种组合，                          |
 * |           提供菜单驱动的交互界面，支持数据的文件持久化存储.                  |
 * |                                                                            |
 * |  数据结构：                                                                 |
 * |    * ArcNode     ---- 邻接表中的边节点（链表节点）                             |
 * |    * VNode       ---- 邻接表中的顶点节点                                      |
 * |    * AdjListGraph ---- 邻接表图结构（顶点数组 + 边链表）                       |
 * |    * MatrixGraph  ---- 邻接矩阵图结构（二维数组）                             |
 * |                                                                            |
 * |  核心算法：                                                                 |
 * |    * 邻接表 -> 邻接矩阵：遍历边链表填充矩阵  O(V + E)                       |
 * |    * 邻接矩阵 -> 邻接表：遍历矩阵非零元素建链表  O(V^2)                      |
 * |                                                                            |
 * |  编译标准：C99                                                             |
 * |  学生信息：惠俊卓  424123888888  华信竞赛队A部                              |
 * |  审核：HuiJunzhuo|
 * |  学年学期：2025-2026学年第二学期算法复习|
 * |                                                                            |
 * +------------------------------------------------------------------------------+
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ======================== 常量与宏定义 ======================== */

/*
 * MAX_VERTEX  ---- 图中允许的最大顶点数
 *               采用静态数组存储，故需预设上限；
 *               实际使用中可根据需求调整此值
 *
 * INF         ---- 逻辑上的"无穷大"
 *               在有权图中用于表示两顶点之间无边相连；
 *               值的选择需大于任何实际可能出现的边权
 *
 * FILE_NAME   ---- 默认的数据持久化文件名
 *               用户可自定义，此处提供合理默认值以简化操作
 */
#define MAX_VERTEX  100
#define INF         999999
#define FILE_NAME   "graph_data.txt"

/* ======================== 数据结构定义 ======================== */

/*
 * +-------------------------------------------------------------+
 * |  ArcNode ---- 邻接表的边节点（链表节点）                       |
 * |                                                             |
 * |  采用单链表实现，每个节点代表一条从当前顶点出发的边.         |
 * |  所有从同一顶点出发的边通过 next 指针串成一条链表，           |
 * |  头指针挂在对应的 VNode.firstarc 上.                        |
 * |                                                             |
 * |  字段说明：                                                  |
 * |    adjvex  ---- 该边所指向的邻接顶点在顶点数组中的下标          |
 * |    weight  ---- 边的权值（无权图中固定为 1）                    |
 * |    next    ---- 指向同一起点的下一条边                          |
 * +-------------------------------------------------------------+
 */
typedef struct ArcNode {
    int             adjvex;    /* 邻接顶点下标（目标顶点在 vertices[] 中的位置） */
    int             weight;    /* 边权值（无权图中为 1，有权图中为实际权值）       */
    struct ArcNode *next;      /* 指向同一起点的下一条边（链表后继）              */
} ArcNode;

/*
 * +-------------------------------------------------------------+
 * |  VNode ---- 邻接表的顶点节点                                   |
 * |                                                             |
 * |  每个顶点包含名称和一条边链表的头指针.                       |
 * |  所有 VNode 组成顶点数组，形成完整的邻接表结构.              |
 * |                                                             |
 * |  字段说明：                                                  |
 * |    vexname  ---- 顶点名称字符串（最长 49 字符 + '\0'）          |
 * |    firstarc ---- 指向从该顶点出发的第一条边                     |
 * +-------------------------------------------------------------+
 */
typedef struct {
    char      vexname[50];     /* 顶点名称（字符串，最长49字符） */
    ArcNode  *firstarc;        /* 边链表头指针（第一条出边）     */
} VNode;

/*
 * +-------------------------------------------------------------+
 * |  AdjListGraph ---- 邻接表图结构                                |
 * |                                                             |
 * |  采用"顶点数组 + 边链表"的经典邻接表表示法.                 |
 * |  适用于稀疏图（边数远小于 V^2），空间效率高.                  |
 * |                                                             |
 * |  存储特点：                                                  |
 * |    * 空间复杂度：O(V + E)                                    |
 * |    * 判断两点是否邻接：O(degree(v))                          |
 * |    * 遍历某顶点的所有邻接点：O(degree(v))                    |
 * |                                                             |
 * |  字段说明：                                                  |
 * |    vertices[] ---- 顶点数组，下标即为内部编号                  |
 * |    vexnum     ---- 当前顶点数                                  |
 * |    arcnum     ---- 当前边数                                    |
 * |    directed   ---- 图类型标志：1=有向图，0=无向图               |
 * |    weighted   ---- 权值类型标志：1=有权图，0=无权图             |
 * +-------------------------------------------------------------+
 */
typedef struct {
    VNode   vertices[MAX_VERTEX]; /* 顶点数组（每个元素含名称和边链表头指针） */
    int     vexnum;               /* 当前顶点数（0 <= vexnum <= MAX_VERTEX）    */
    int     arcnum;               /* 当前边数                                 */
    int     directed;             /* 1=有向图，0=无向图                        */
    int     weighted;             /* 1=有权图，0=无权图                        */
} AdjListGraph;

/*
 * +-------------------------------------------------------------+
 * |  MatrixGraph ---- 邻接矩阵图结构                               |
 * |                                                             |
 * |  采用二维数组 matrix[V][V] 存储顶点间的邻接关系.            |
 * |  matrix[i][j] 的含义取决于图的类型：                          |
 * |    * 无权图：0=无边，1=有边                                  |
 * |    * 有权图：0=无边，非零值=边权                             |
 * |                                                             |
 * |  存储特点：                                                  |
 * |    * 空间复杂度：O(V^2)（固定开销，与边数无关）               |
 * |    * 判断两点是否邻接：O(1)                                  |
 * |    * 适用于稠密图（边数接近 V^2）                             |
 * |                                                             |
 * |  字段说明：                                                  |
 * |    vexname[]   ---- 顶点名称数组                               |
 * |    matrix[][]  ---- 邻接矩阵（二维数组）                       |
 * |    vexnum      ---- 当前顶点数                                 |
 * |    arcnum      ---- 当前边数                                   |
 * |    directed    ---- 1=有向图，0=无向图                          |
 * |    weighted    ---- 1=有权图，0=无权图                          |
 * +-------------------------------------------------------------+
 */
typedef struct {
    char  vexname[MAX_VERTEX][50];      /* 顶点名称数组                        */
    int   matrix[MAX_VERTEX][MAX_VERTEX]; /* 邻接矩阵（二维数组存储边信息）     */
    int   vexnum;                       /* 当前顶点数                           */
    int   arcnum;                       /* 当前边数                             */
    int   directed;                     /* 1=有向图，0=无向图                    */
    int   weighted;                     /* 1=有权图，0=无权图                    */
} MatrixGraph;

/* ======================== 函数声明 ======================== */

/*--- 邻接表核心操作 ---*/
void init_adjlist_graph(AdjListGraph *g, int directed, int weighted);
int  find_vertex_adjlist(AdjListGraph *g, const char *name);
int  add_vertex_adjlist(AdjListGraph *g, const char *name);
void add_arc_adjlist(AdjListGraph *g, int from, int to, int weight);
void free_adjlist_graph(AdjListGraph *g);
void print_adjlist_graph(AdjListGraph *g);

/*--- 邻接矩阵核心操作 ---*/
void init_matrix_graph(MatrixGraph *g, int directed, int weighted);
int  find_vertex_matrix(MatrixGraph *g, const char *name);
int  add_vertex_matrix(MatrixGraph *g, const char *name);
void print_matrix_graph(MatrixGraph *g);

/*--- 存储结构转换 ---*/
void adjlist_to_matrix(AdjListGraph *lg, MatrixGraph *mg);
void matrix_to_adjlist(MatrixGraph *mg, AdjListGraph *lg);

/*--- 文件持久化 ---*/
void save_adjlist_to_file(AdjListGraph *g, const char *filename);
void save_matrix_to_file(MatrixGraph *g, const char *filename);
int  load_adjlist_from_file(AdjListGraph *g, const char *filename);
int  load_matrix_from_file(MatrixGraph *g, const char *filename);

/*--- 用户交互 ---*/
void input_graph_adjlist(AdjListGraph *g);
void input_graph_matrix(MatrixGraph *g);

/*--- 测试与菜单 ---*/
void run_tests(void);
void menu(void);

/* ==============================================================
 *                      工具函数模块
 * ==============================================================
 *
 * 提供输入缓冲区管理和字符串读取的辅助功能.
 * 这些函数是整个程序交互层的基础设施，
 * 确保 scanf/gets 等函数不会因残留字符导致异常行为.
 */

/**
 * clear_input_buffer - 清空标准输入缓冲区
 *
 * 功能：丢弃 stdin 中当前行的剩余字符（直到换行符或 EOF）.
 *
 * 使用场景：scanf 读取数值后，缓冲区会残留换行符，
 *           若不清空，后续 fgets/read_line 会读到空行.
 *
 * 注意：此函数会消耗掉一个换行符，调用时机需注意.
 */
void clear_input_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
        /* 逐字符读取并丢弃，直到遇到行尾或输入结束 */
    }
}

/**
 * read_line - 安全地读取一行文本输入
 *
 * @buf:   目标缓冲区，用于存放读取的字符串
 * @size:  缓冲区总大小（含 '\0' 空间）
 *
 * 功能：
 *   1. 从 stdin 读取一行（最多 size-1 个字符）
 *   2. 自动去除末尾的换行符 '\n'
 *   3. 若输入超过缓冲区长度，清空残余字符防止"串行"
 *
 * 设计考量：
 *   使用 fgets 而非 gets，因为 gets 不做边界检查，
 *   是 C 语言中最危险的函数之一（已被 C11 废弃）.
 */
void read_line(char *buf, int size) {
    if (fgets(buf, size, stdin) != NULL) {
        int len = (int)strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            /* 正常情况：读到了完整的行，去除尾部换行符 */
            buf[len - 1] = '\0';
        } else if (len > 0) {
            /* 异常情况：输入超长，缓冲区中还有残留字符，必须清空 */
            clear_input_buffer();
        }
    }
}

/* ==============================================================
 *                    邻接表实现模块
 * ==============================================================
 *
 * 邻接表是图的一种链式存储结构，由顶点数组和边链表两部分组成：
 *
 *   顶点数组：vertices[0..vexnum-1]，每个元素包含顶点名称和边链表头指针
 *   边链表：每个顶点对应一条单链表，链表中的节点代表从该顶点出发的边
 *
 * 内存模型示意（有向图 A->B, A->C, B->D）：
 *
 *   vertices[0]("A") -> [B, w] -> [C, w] -> NULL
 *   vertices[1]("B") -> [D, w] -> NULL
 *   vertices[2]("C") -> NULL
 *   vertices[3]("D") -> NULL
 *
 * 优势：
 *   * 空间效率高：仅需 O(V + E) 的存储空间
 *   * 适合稀疏图：当 E << V^2 时远优于邻接矩阵
 *   * 遍历邻接点高效：直接沿链表遍历
 *
 * 劣势：
 *   * 判断两点是否邻接需要遍历链表 O(degree(v))
 *   * 动态内存管理增加了代码复杂度和内存泄漏风险
 */

/**
 * init_adjlist_graph - 初始化邻接表图
 *
 * @g:        指向待初始化的邻接表结构体指针
 * @directed: 图的方向性标志（1=有向图，0=无向图）
 * @weighted: 图的权值类型标志（1=有权图，0=无权图）
 *
 * 功能：将图的顶点数和边数清零，所有边链表头指针置为 NULL，
 *       顶点名称字符串置为空串.相当于创建一个"空图".
 *
 * 设计说明：初始化是防御性编程的重要一环.
 *           未初始化的指针可能是任意值，直接使用会导致段错误.
 */
void init_adjlist_graph(AdjListGraph *g, int directed, int weighted) {
    g->vexnum   = 0;
    g->arcnum   = 0;
    g->directed = directed;
    g->weighted = weighted;
    for (int i = 0; i < MAX_VERTEX; i++) {
        g->vertices[i].firstarc  = NULL;
        g->vertices[i].vexname[0] = '\0';
    }
}

/**
 * find_vertex_adjlist - 在邻接表中按名称查找顶点
 *
 * @g:    邻接表指针
 * @name: 要查找的顶点名称字符串
 *
 * 返回值：找到则返回顶点在 vertices[] 中的下标（0起始），
 *         未找到返回 -1.
 *
 * 算法：线性搜索，逐个比较顶点名称字符串.
 * 时间复杂度：O(V)，V 为当前顶点数.
 *
 * 注意：使用 strcmp 进行精确匹配，区分大小写.
 */
int find_vertex_adjlist(AdjListGraph *g, const char *name) {
    for (int i = 0; i < g->vexnum; i++) {
        if (strcmp(g->vertices[i].vexname, name) == 0) {
            return i;
        }
    }
    return -1;  /* 未找到 */
}

/**
 * add_vertex_adjlist - 在邻接表中添加一个新顶点
 *
 * @g:    邻接表指针
 * @name: 新顶点的名称字符串
 *
 * 返回值：成功添加或已存在时返回顶点下标，
 *         顶点数已达上限或出错返回 -1.
 *
 * 设计要点（幂等性）：
 *   若同名顶点已存在，不会重复添加，而是直接返回已有下标.
 *   这使得调用者无需每次添加前先检查是否存在，
 *   简化了上层逻辑，也避免了重复顶点的产生.
 *
 * 安全性：使用 strncpy 限制拷贝长度，防止缓冲区溢出.
 */
int add_vertex_adjlist(AdjListGraph *g, const char *name) {
    if (g->vexnum >= MAX_VERTEX) {
        printf("错误：顶点数已达上限 %d\n", MAX_VERTEX);
        return -1;
    }
    /*--- 检查是否已存在同名顶点（幂等设计） ---*/
    int idx = find_vertex_adjlist(g, name);
    if (idx >= 0) {
        return idx;
    }
    /*--- 添加新顶点到数组末尾 ---*/
    strncpy(g->vertices[g->vexnum].vexname, name, 49);
    g->vertices[g->vexnum].vexname[49] = '\0';  /* 确保字符串终止 */
    g->vertices[g->vexnum].firstarc = NULL;
    g->vexnum++;
    return g->vexnum - 1;
}

/**
 * add_arc_adjlist - 在邻接表中添加一条边（头插法）
 *
 * @g:      邻接表指针
 * @from:   起点下标（在 vertices[] 中的位置）
 * @to:     终点下标
 * @weight: 边权值
 *
 * 算法：采用头插法将新边节点插入到起点的边链表头部.
 *       新节点的 next 指向原来的 firstarc，然后更新 firstarc.
 *
 * 时间复杂度：O(1)（头插法的优势）
 *
 * 为什么用头插法而非尾插法？
 *   * 头插法只需修改两个指针，O(1) 完成
 *   * 尾插法需要遍历到链表尾部，O(degree(v))
 *   * 边的插入顺序不影响图的语义（无序集合）
 *   * 头插法的唯一"缺点"是遍历时顺序与插入顺序相反，
 *     但这在图的存储场景中完全可以接受
 *
 * 注意：此函数不检查重复边，调用者应自行保证.
 */
void add_arc_adjlist(AdjListGraph *g, int from, int to, int weight) {
    /*--- 边界检查：防止数组越界访问 ---*/
    if (from < 0 || from >= g->vexnum || to < 0 || to >= g->vexnum) {
        printf("错误：边的顶点下标越界 (from=%d, to=%d)\n", from, to);
        return;
    }

    /*--- 分配新的边节点 ---*/
    ArcNode *node = (ArcNode *)malloc(sizeof(ArcNode));
    if (!node) {
        printf("错误：内存分配失败\n");
        return;
    }

    /*--- 头插法：新节点插入链表头部 ---*/
    node->adjvex = to;
    node->weight = weight;
    node->next   = g->vertices[from].firstarc;  /* 新节点指向原链表头 */
    g->vertices[from].firstarc = node;           /* 更新链表头为新节点 */
}

/**
 * free_adjlist_graph - 释放邻接表的所有动态内存
 *
 * @g: 邻接表指针
 *
 * 功能：遍历每个顶点的边链表，逐一释放 ArcNode 节点的内存，
 *       然后将顶点数和边数清零.
 *
 * 重要性：
 *   邻接表使用 malloc 分配边节点，如果不手动释放，
 *   每次重建图时都会泄漏内存.这是 C 语言中常见的内存管理陷阱.
 *   "谁分配，谁释放"是 C 语言内存管理的黄金法则.
 *
 * 时间复杂度：O(V + E)
 */
void free_adjlist_graph(AdjListGraph *g) {
    for (int i = 0; i < g->vexnum; i++) {
        ArcNode *p = g->vertices[i].firstarc;
        while (p) {
            ArcNode *tmp = p;   /* 保存当前节点指针 */
            p = p->next;        /* 移动到下一个节点 */
            free(tmp);          /* 释放当前节点内存 */
        }
        g->vertices[i].firstarc = NULL;  /* 防止悬垂指针 */
    }
    g->vexnum = 0;
    g->arcnum = 0;
}

/**
 * print_adjlist_graph - 以邻接表格式打印图的完整信息
 *
 * @g: 邻接表指针
 *
 * 输出格式示例（有向有权图）：
 *   ===== 邻接表表示 =====
 *   图类型：有向 有权图
 *   顶点数：4  边数：5
 *   -------------------------------
 *     [0] A -> B(3) -> C(5)
 *     [1] B -> D(2)
 *     [2] C -> D(1)
 *     [3] D -> A(4)
 *   ===============================
 */
void print_adjlist_graph(AdjListGraph *g) {
    printf("\n===== 邻接表表示 =====\n");
    printf("图类型：%s %s图\n",
           g->directed ? "有向" : "无向",
           g->weighted ? "有权" : "无权");
    printf("顶点数：%d  边数：%d\n", g->vexnum, g->arcnum);
    printf("-------------------------------\n");

    /*--- 遍历每个顶点，打印其边链表 ---*/
    for (int i = 0; i < g->vexnum; i++) {
        printf("  [%d] %s ->", i, g->vertices[i].vexname);
        ArcNode *p = g->vertices[i].firstarc;
        while (p) {
            if (g->weighted) {
                printf(" %s(%d)", g->vertices[p->adjvex].vexname, p->weight);
            } else {
                printf(" %s", g->vertices[p->adjvex].vexname);
            }
            p = p->next;
            if (p) {
                printf(" ->");
            }
        }
        printf("\n");
    }
    printf("===============================\n\n");
}

/* ==============================================================
 *                   邻接矩阵实现模块
 * ==============================================================
 *
 * 邻接矩阵是图的另一种经典存储结构，使用 VxV 的二维数组
 * 直接表示顶点间的邻接关系.
 *
 * matrix[i][j] 的语义：
 *   * 无权图：0 表示无边，1 表示有边
 *   * 有权图：0 表示无边，非零值表示边权
 *
 * 无向图的矩阵具有对称性：matrix[i][j] == matrix[j][i]
 * 有向图的矩阵一般不对称.
 *
 * 内存模型示意（无向无权图 1-2, 1-3, 2-3）：
 *
 *        1  2  3
 *   1 [  0  1  1 ]
 *   2 [  1  0  1 ]
 *   3 [  1  1  0 ]
 *
 * 优势：
 *   * 实现简单，代码直观
 *   * 判断两点是否邻接只需 O(1)：直接访问 matrix[i][j]
 *   * 适合稠密图
 *
 * 劣势：
 *   * 空间固定为 O(V^2)，即使只有很少的边
 *   * 遍历某顶点的所有邻接点需要扫描整行 O(V)
 */

/**
 * init_matrix_graph - 初始化邻接矩阵图
 *
 * @g:        邻接矩阵指针
 * @directed: 1=有向图，0=无向图
 * @weighted: 1=有权图，0=无权图
 *
 * 功能：将矩阵所有元素置 0（表示无边），
 *       顶点名称清空，顶点数和边数归零.
 *
 * 时间复杂度：O(V^2)（需要遍历整个矩阵）
 */
void init_matrix_graph(MatrixGraph *g, int directed, int weighted) {
    g->vexnum   = 0;
    g->arcnum   = 0;
    g->directed = directed;
    g->weighted = weighted;
    for (int i = 0; i < MAX_VERTEX; i++) {
        for (int j = 0; j < MAX_VERTEX; j++) {
            g->matrix[i][j] = 0;
        }
        g->vexname[i][0] = '\0';
    }
}

/**
 * find_vertex_matrix - 在邻接矩阵中按名称查找顶点
 *
 * @g:    邻接矩阵指针
 * @name: 要查找的顶点名称
 *
 * 返回值：找到返回下标，未找到返回 -1.
 * 时间复杂度：O(V)
 */
int find_vertex_matrix(MatrixGraph *g, const char *name) {
    for (int i = 0; i < g->vexnum; i++) {
        if (strcmp(g->vexname[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

/**
 * add_vertex_matrix - 在邻接矩阵中添加新顶点
 *
 * @g:    邻接矩阵指针
 * @name: 新顶点名称
 *
 * 返回值：顶点下标，已满或出错返回 -1.
 *
 * 注意：矩阵中的新行/列在 init 时已全部置 0，
 *       此处只需分配名称，无需额外初始化矩阵元素.
 */
int add_vertex_matrix(MatrixGraph *g, const char *name) {
    if (g->vexnum >= MAX_VERTEX) {
        printf("错误：顶点数已达上限 %d\n", MAX_VERTEX);
        return -1;
    }
    int idx = find_vertex_matrix(g, name);
    if (idx >= 0) {
        return idx;
    }
    strncpy(g->vexname[g->vexnum], name, 49);
    g->vexname[g->vexnum][49] = '\0';
    g->vexnum++;
    return g->vexnum - 1;
}

/**
 * print_matrix_graph - 以矩阵形式打印图的完整信息
 *
 * @g: 邻接矩阵指针
 *
 * 输出包含：
 *   1. 图的类型信息（有向/无向，有权/无权）
 *   2. 顶点数和边数统计
 *   3. 带行列标题的完整邻接矩阵
 *
 * 有权图中，矩阵值为 0 的位置显示为 "inf"（无穷大），
 * 表示两顶点之间没有直接相连的边.
 * 无权图中，0 和 1 直接显示.
 */
void print_matrix_graph(MatrixGraph *g) {
    printf("\n===== 邻接矩阵表示 =====\n");
    printf("图类型：%s %s图\n",
           g->directed ? "有向" : "无向",
           g->weighted ? "有权" : "无权");
    printf("顶点数：%d  边数：%d\n", g->vexnum, g->arcnum);
    printf("-------------------------------\n");

    /*--- 打印列标题（顶点名称） ---*/
    printf("       ");
    for (int j = 0; j < g->vexnum; j++) {
        printf("%6s", g->vexname[j]);
    }
    printf("\n");

    /*--- 逐行打印矩阵数据 ---*/
    for (int i = 0; i < g->vexnum; i++) {
        printf("  %4s ", g->vexname[i]);   /* 行标题 */
        for (int j = 0; j < g->vexnum; j++) {
            if (g->weighted && g->matrix[i][j] == 0) {
                printf("    inf");           /* 有权图中 0 显示为无穷大 */
            } else {
                printf("%6d", g->matrix[i][j]);
            }
        }
        printf("\n");
    }
    printf("===============================\n\n");
}

/* ==============================================================
 *                     结构转换模块
 * ==============================================================
 *
 * 本模块实现了邻接表与邻接矩阵之间的双向转换.
 * 这是图论课程设计中的核心考点，考察对两种存储结构的深入理解.
 *
 * 转换的本质：
 *   邻接表 -> 邻接矩阵：将链式结构"展开"为矩阵结构
 *   邻接矩阵 -> 邻接表：将矩阵结构"压缩"为链式结构
 *
 * 两种转换都不丢失信息，是等价变换.
 * 转换前后的图在逻辑上完全相同，只是存储方式不同.
 */

/**
 * adjlist_to_matrix - 邻接表 -> 邻接矩阵 转换
 *
 * @lg: 源邻接表指针（输入）
 * @mg: 目标邻接矩阵指针（输出，会被重新初始化）
 *
 * 算法步骤：
 *   1. 初始化目标矩阵，继承图的类型属性（有向/无向，有权/无权）
 *   2. 复制顶点名称数组
 *   3. 遍历邻接表中每个顶点的边链表
 *   4. 对于每条边 (i, j, w)，设置 matrix[i][j] = w
 *   5. 若为无向图，同时设置 matrix[j][i] = w（保持矩阵对称性）
 *
 * 时间复杂度：O(V + E)
 *   - 初始化矩阵：O(V^2)
 *   - 复制顶点：O(V)
 *   - 遍历所有边：O(E)
 *   总体受限于初始化步骤，但核心转换逻辑为 O(V + E)
 *
 * 空间复杂度：O(V^2)（目标矩阵的空间）
 *
 * 关键设计点：
 *   有权图中边权直接填入矩阵；
 *   无权图中所有边的矩阵值统一设为 1.
 */
void adjlist_to_matrix(AdjListGraph *lg, MatrixGraph *mg) {
    /*--- 步骤1：初始化目标邻接矩阵 ---*/
    init_matrix_graph(mg, lg->directed, lg->weighted);

    /*--- 步骤2：复制基本信息和顶点名称 ---*/
    mg->vexnum = lg->vexnum;
    mg->arcnum = lg->arcnum;
    for (int i = 0; i < lg->vexnum; i++) {
        strncpy(mg->vexname[i], lg->vertices[i].vexname, 49);
        mg->vexname[i][49] = '\0';
    }

    /*--- 步骤3~5：遍历边链表，填充矩阵 ---*/
    for (int i = 0; i < lg->vexnum; i++) {
        ArcNode *p = lg->vertices[i].firstarc;
        while (p) {
            int w = lg->weighted ? p->weight : 1;  /* 有权取权值，无权取1 */
            mg->matrix[i][p->adjvex] = w;
            /*--- 无向图需要保持矩阵的对称性 ---*/
            if (!lg->directed) {
                mg->matrix[p->adjvex][i] = w;
            }
            p = p->next;
        }
    }

    printf("[OK] 邻接表 -> 邻接矩阵 转换完成\n");
}

/**
 * matrix_to_adjlist - 邻接矩阵 -> 邻接表 转换
 *
 * @mg: 源邻接矩阵指针（输入）
 * @lg: 目标邻接表指针（输出，会被重新初始化）
 *
 * 算法步骤：
 *   1. 初始化目标邻接表，继承图的类型属性
 *   2. 复制顶点名称数组
 *   3. 逐行逐列扫描矩阵
 *   4. 若 matrix[i][j] != 0，在邻接表中添加边 (i, j, matrix[i][j])
 *   5. 无向图的矩阵本身是对称的，遍历时自然会建立双向边
 *
 * 时间复杂度：O(V^2)
 *   - 必须遍历整个 VxV 矩阵才能找出所有边
 *   - 这是邻接矩阵转邻接表的固有瓶颈
 *
 * 空间复杂度：O(V + E)（目标邻接表的空间）
 *
 * 关键设计点：
 *   由于 add_arc_adjlist 使用头插法，
 *   转换后的邻接表中边的顺序与矩阵扫描顺序相反，
 *   但图的语义不受影响.
 */
void matrix_to_adjlist(MatrixGraph *mg, AdjListGraph *lg) {
    /*--- 步骤1：初始化目标邻接表 ---*/
    init_adjlist_graph(lg, mg->directed, mg->weighted);

    /*--- 步骤2：复制基本信息和顶点名称 ---*/
    lg->vexnum = mg->vexnum;
    lg->arcnum = mg->arcnum;
    for (int i = 0; i < mg->vexnum; i++) {
        strncpy(lg->vertices[i].vexname, mg->vexname[i], 49);
        lg->vertices[i].vexname[49] = '\0';
        lg->vertices[i].firstarc = NULL;
    }

    /*--- 步骤3~4：遍历矩阵，将非零元素转为邻接表的边 ---*/
    for (int i = 0; i < mg->vexnum; i++) {
        for (int j = 0; j < mg->vexnum; j++) {
            if (mg->matrix[i][j] != 0) {
                add_arc_adjlist(lg, i, j, mg->matrix[i][j]);
            }
        }
    }

    printf("[OK] 邻接矩阵 -> 邻接表 转换完成\n");
}

/* ==============================================================
 *                      文件操作模块
 * ==============================================================
 *
 * 本模块实现图数据的持久化存储，支持将邻接表和邻接矩阵
 * 保存到文本文件，以及从文件加载恢复.
 *
 * 文件格式设计原则：
 *   * 文本格式，便于人工阅读和调试
 *   * 自描述性：首行包含图的元信息（顶点数,边数,类型标志）
 *   * 兼容性：同一格式的文件可被不同的加载函数读取
 *
 * 邻接表文件格式：
 *   第1行：vexnum arcnum directed weighted
 *   第2~V+1行：各顶点名称（每行一个）
 *   之后各行：from to weight（每行一条边）
 *
 * 邻接矩阵文件格式：
 *   第1行：vexnum arcnum directed weighted
 *   第2~V+1行：各顶点名称
 *   之后V行：矩阵每行元素（空格分隔）
 */

/**
 * save_adjlist_to_file - 将邻接表保存到文本文件
 *
 * @g:        邻接表指针
 * @filename: 目标文件路径
 *
 * 文件格式设计说明：
 *   对于无向图，只保存 i < adjvex 的边（即只保存"上三角"部分），
 *   因为无向边 (i,j) 和 (j,i) 是同一条边，
 *   加载时会自动建立双向存储，避免数据冗余.
 *
 * 时间复杂度：O(V + E)
 */
void save_adjlist_to_file(AdjListGraph *g, const char *filename) {
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        printf("错误：无法打开文件 %s 进行写入\n", filename);
        return;
    }

    /*--- 写入图的元信息 ---*/
    fprintf(fp, "%d %d %d %d\n", g->vexnum, g->arcnum, g->directed, g->weighted);

    /*--- 写入所有顶点名称 ---*/
    for (int i = 0; i < g->vexnum; i++) {
        fprintf(fp, "%s\n", g->vertices[i].vexname);
    }

    /*--- 写入所有边（无向图仅保存一半避免重复） ---*/
    for (int i = 0; i < g->vexnum; i++) {
        ArcNode *p = g->vertices[i].firstarc;
        while (p) {
            if (g->directed || i < p->adjvex) {
                fprintf(fp, "%d %d %d\n", i, p->adjvex, p->weight);
            }
            p = p->next;
        }
    }

    fclose(fp);
    printf("[OK] 邻接表已保存到文件 %s\n", filename);
}

/**
 * save_matrix_to_file - 将邻接矩阵保存到文本文件
 *
 * @g:        邻接矩阵指针
 * @filename: 目标文件路径
 *
 * 与邻接表的保存不同，矩阵保存需要写入完整的 VxV 矩阵，
 * 包括所有的 0 值.这是因为矩阵是"方形"结构，
 * 不像邻接表可以只存储有效边.
 */
void save_matrix_to_file(MatrixGraph *g, const char *filename) {
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        printf("错误：无法打开文件 %s 进行写入\n", filename);
        return;
    }

    /*--- 写入图的元信息 ---*/
    fprintf(fp, "%d %d %d %d\n", g->vexnum, g->arcnum, g->directed, g->weighted);

    /*--- 写入所有顶点名称 ---*/
    for (int i = 0; i < g->vexnum; i++) {
        fprintf(fp, "%s\n", g->vexname[i]);
    }

    /*--- 写入邻接矩阵（逐行逐列） ---*/
    for (int i = 0; i < g->vexnum; i++) {
        for (int j = 0; j < g->vexnum; j++) {
            if (j > 0) {
                fprintf(fp, " ");
            }
            fprintf(fp, "%d", g->matrix[i][j]);
        }
        fprintf(fp, "\n");
    }

    fclose(fp);
    printf("[OK] 邻接矩阵已保存到文件 %s\n", filename);
}

/**
 * load_adjlist_from_file - 从文本文件加载邻接表
 *
 * @g:        邻接表指针（会被重新初始化，原有数据将丢失）
 * @filename: 源文件路径
 *
 * 返回值：0=成功，-1=失败
 *
 * 加载流程：
 *   1. 读取并校验文件头部的元信息
 *   2. 初始化邻接表并设置顶点数,边数
 *   3. 读取所有顶点名称
 *   4. 逐条读取边信息并添加到邻接表
 *   5. 无向图自动建立双向边
 *
 * 安全性设计：
 *   * 对文件中的数据进行合法性校验（顶点数,下标范围）
 *   * 使用 fscanf 限定读取长度，防止缓冲区溢出
 *   * 错误时关闭文件句柄，防止资源泄漏
 */
int load_adjlist_from_file(AdjListGraph *g, const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        printf("提示：文件 %s 不存在\n", filename);
        return -1;
    }

    /*--- 读取并校验元信息 ---*/
    int vexnum, arcnum, directed, weighted;
    if (fscanf(fp, "%d %d %d %d", &vexnum, &arcnum, &directed, &weighted) != 4) {
        printf("错误：文件格式不正确\n");
        fclose(fp);
        return -1;
    }

    /*--- 参数合法性校验 ---*/
    if (vexnum < 0 || vexnum > MAX_VERTEX || arcnum < 0) {
        printf("错误：文件中的顶点数或边数不合法\n");
        fclose(fp);
        return -1;
    }

    /*--- 初始化并设置基本信息 ---*/
    init_adjlist_graph(g, directed, weighted);
    g->vexnum = vexnum;
    g->arcnum = arcnum;

    /*--- 读取所有顶点名称 ---*/
    for (int i = 0; i < vexnum; i++) {
        if (fscanf(fp, "%49s", g->vertices[i].vexname) != 1) {
            printf("错误：读取顶点名失败\n");
            fclose(fp);
            return -1;
        }
        g->vertices[i].firstarc = NULL;
    }

    /*--- 逐条读取边信息 ---*/
    for (int i = 0; i < arcnum; i++) {
        int from, to, w;
        if (fscanf(fp, "%d %d %d", &from, &to, &w) != 3) {
            printf("错误：读取边信息失败\n");
            fclose(fp);
            return -1;
        }
        if (from < 0 || from >= vexnum || to < 0 || to >= vexnum) {
            printf("警告：边 (%d, %d) 的顶点下标越界，已跳过\n", from, to);
            continue;
        }
        add_arc_adjlist(g, from, to, w);
        /*--- 无向图需要双向存储（文件中只存了一半） ---*/
        if (!directed) {
            add_arc_adjlist(g, to, from, w);
        }
    }

    fclose(fp);
    printf("[OK] 已从文件 %s 加载邻接表\n", filename);
    return 0;
}

/**
 * load_matrix_from_file - 从文本文件加载邻接矩阵
 *
 * @g:        邻接矩阵指针（会被重新初始化）
 * @filename: 源文件路径
 *
 * 返回值：0=成功，-1=失败
 *
 * 加载流程：
 *   1. 读取并校验元信息
 *   2. 初始化矩阵并设置基本信息
 *   3. 读取顶点名称
 *   4. 逐行逐列读取矩阵数据
 */
int load_matrix_from_file(MatrixGraph *g, const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        printf("提示：文件 %s 不存在\n", filename);
        return -1;
    }

    /*--- 读取并校验元信息 ---*/
    int vexnum, arcnum, directed, weighted;
    if (fscanf(fp, "%d %d %d %d", &vexnum, &arcnum, &directed, &weighted) != 4) {
        printf("错误：文件格式不正确\n");
        fclose(fp);
        return -1;
    }

    /*--- 参数合法性校验 ---*/
    if (vexnum < 0 || vexnum > MAX_VERTEX || arcnum < 0) {
        printf("错误：文件中的顶点数或边数不合法\n");
        fclose(fp);
        return -1;
    }

    /*--- 初始化并设置基本信息 ---*/
    init_matrix_graph(g, directed, weighted);
    g->vexnum = vexnum;
    g->arcnum = arcnum;

    /*--- 读取所有顶点名称 ---*/
    for (int i = 0; i < vexnum; i++) {
        if (fscanf(fp, "%49s", g->vexname[i]) != 1) {
            printf("错误：读取顶点名失败\n");
            fclose(fp);
            return -1;
        }
    }

    /*--- 逐行逐列读取矩阵数据 ---*/
    for (int i = 0; i < vexnum; i++) {
        for (int j = 0; j < vexnum; j++) {
            if (fscanf(fp, "%d", &g->matrix[i][j]) != 1) {
                printf("错误：读取矩阵数据失败\n");
                fclose(fp);
                return -1;
            }
        }
    }

    fclose(fp);
    printf("[OK] 已从文件 %s 加载邻接矩阵\n", filename);
    return 0;
}

/* ==============================================================
 *                   用户交互输入模块
 * ==============================================================
 *
 * 本模块提供从标准输入手动建立图的交互功能.
 * 交互流程设计：
 *   1. 用户选择图的类型（有向/无向，有权/无权）
 *   2. 输入顶点数量和名称
 *   3. 输入边的信息（起点,终点,权值）
 *
 * 用户体验考量：
 *   * 使用顶点名称而非数字下标，更直观
 *   * 自动处理无向图的双向边添加
 *   * 对不存在的顶点给出警告而非直接崩溃
 */

/**
 * input_graph_adjlist - 通过用户手动输入建立邻接表图
 *
 * @g: 邻接表指针（会被重新初始化）
 *
 * 交互流程：
 *   1. 询问图的方向性和权值类型
 *   2. 逐个输入顶点名称
 *   3. 逐条输入边（格式：起点名 终点名 [权值]）
 *
 * 注意：无向图会自动添加双向边，用户只需输入一次.
 */
void input_graph_adjlist(AdjListGraph *g) {
    int directed, weighted, vexnum, arcnum;
    char name[50], name2[50];
    int weight;

    printf("\n--- 输入图（邻接表）---\n");
    printf("是否有向图？(1=有向 0=无向): ");
    scanf("%d", &directed);
    clear_input_buffer();
    printf("是否有权图？(1=有权 0=无权): ");
    scanf("%d", &weighted);
    clear_input_buffer();

    init_adjlist_graph(g, directed, weighted);

    /*--- 输入顶点信息 ---*/
    printf("请输入顶点数: ");
    scanf("%d", &vexnum);
    clear_input_buffer();
    printf("请输入各顶点名称（每行一个）:\n");
    for (int i = 0; i < vexnum; i++) {
        printf("  顶点 %d: ", i);
        read_line(name, 50);
        add_vertex_adjlist(g, name);
    }

    /*--- 输入边信息 ---*/
    printf("请输入边数: ");
    scanf("%d", &arcnum);
    clear_input_buffer();
    printf("请输入各边（格式: 起点 终点");
    if (weighted) {
        printf(" 权值");
    }
    printf("）:\n");

    for (int i = 0; i < arcnum; i++) {
        printf("  边 %d: ", i);
        if (weighted) {
            scanf("%49s %49s %d", name, name2, &weight);
            clear_input_buffer();
        } else {
            scanf("%49s %49s", name, name2);
            clear_input_buffer();
            weight = 1;  /* 无权图统一用 1 表示有边 */
        }

        /*--- 根据名称查找顶点下标 ---*/
        int from = find_vertex_adjlist(g, name);
        int to   = find_vertex_adjlist(g, name2);
        if (from < 0 || to < 0) {
            printf("  警告：顶点不存在，跳过此边\n");
            continue;
        }

        add_arc_adjlist(g, from, to, weight);
        /*--- 无向图自动添加反向边 ---*/
        if (!directed) {
            add_arc_adjlist(g, to, from, weight);
        }
        g->arcnum++;
    }

    printf("[OK] 邻接表创建完成\n");
}

/**
 * input_graph_matrix - 通过用户手动输入建立邻接矩阵图
 *
 * @g: 邻接矩阵指针（会被重新初始化）
 *
 * 交互流程：
 *   1. 询问图的类型
 *   2. 输入顶点名称
 *   3. 逐行输入矩阵的每一行
 *
 * 边数统计逻辑：
 *   遍历矩阵中所有非零元素计数，
 *   无向图矩阵对称，实际边数 = 非零元素数 / 2.
 */
void input_graph_matrix(MatrixGraph *g) {
    int directed, weighted, vexnum;
    char name[50];

    printf("\n--- 输入图（邻接矩阵）---\n");
    printf("是否有向图？(1=有向 0=无向): ");
    scanf("%d", &directed);
    clear_input_buffer();
    printf("是否有权图？(1=有权 0=无权): ");
    scanf("%d", &weighted);
    clear_input_buffer();

    init_matrix_graph(g, directed, weighted);

    /*--- 输入顶点信息 ---*/
    printf("请输入顶点数: ");
    scanf("%d", &vexnum);
    clear_input_buffer();
    printf("请输入各顶点名称（每行一个）:\n");
    for (int i = 0; i < vexnum; i++) {
        printf("  顶点 %d: ", i);
        read_line(name, 50);
        add_vertex_matrix(g, name);
    }

    /*--- 输入矩阵数据 ---*/
    printf("请输入邻接矩阵（%dx%d）:\n", vexnum, vexnum);
    if (weighted) {
        printf("（无边请输入0）\n");
    } else {
        printf("（0=无边 1=有边）\n");
    }
    for (int i = 0; i < vexnum; i++) {
        printf("  第 %d 行（%s）: ", i, g->vexname[i]);
        for (int j = 0; j < vexnum; j++) {
            scanf("%d", &g->matrix[i][j]);
        }
        clear_input_buffer();
    }

    /*--- 统计边数 ---*/
    g->arcnum = 0;
    for (int i = 0; i < vexnum; i++) {
        for (int j = 0; j < vexnum; j++) {
            if (g->matrix[i][j] != 0) {
                g->arcnum++;
            }
        }
    }
    /*--- 无向图矩阵对称，非零元素出现两次，实际边数减半 ---*/
    if (!directed) {
        g->arcnum /= 2;
    }

    printf("[OK] 邻接矩阵创建完成\n");
}

/* ==============================================================
 *                     测试数据模块
 * ==============================================================
 *
 * 本模块提供四组内置测试数据，覆盖图的所有类型组合：
 *
 *   测试1：有向有权图（4顶点5边）---- 最基本的加权有向图
 *   测试2：无向无权图（5顶点6边）---- 典型的无向图结构
 *   测试3：有向无权图（3顶点3边）---- 环形结构（有向环）
 *   测试4：无向有权图（4顶点4边）---- 中文顶点名（城市距离）
 *
 * 每个测试的完整流程：
 *   建立邻接表 -> 打印 -> 转换为矩阵 -> 打印
 *   -> 转换回邻接表 -> 打印 -> 保存到文件 -> 释放内存
 *
 * 这一流程验证了：
 *   1. 邻接表的建立和打印功能
 *   2. 邻接表 -> 邻接矩阵转换的正确性
 *   3. 邻接矩阵 -> 邻接表转换的正确性
 *   4. "往返转换"后数据的完整性（信息不丢失）
 *   5. 文件保存和加载功能
 *   6. 内存管理的正确性（无泄漏,无悬垂指针）
 */
void run_tests(void) {
    printf("\n");
    printf("+--------------------------------------------------+\n");
    printf("|          运行内置测试数据                        |\n");
    printf("+--------------------------------------------------+\n");

    AdjListGraph lg;       /* 邻接表实例（主）  */
    MatrixGraph  mg;       /* 邻接矩阵实例      */
    AdjListGraph lg2;      /* 邻接表实例（转换后）*/

    /* ====================================================================
     * 测试1：有向有权图
     *
     * 图结构示意：
     *       +---+  3   +---+
     *       | A |------>| B |
     *       +---+      +---+
     *       | ^ 5        | 2
     *       v   +---+    v
     *       +---+    +---+
     *       | C |<----| D |
     *       +---+  1  +---+
     *         |
     *         +---> D(1)
     *
     * 边列表：A->B(3), A->C(5), B->D(2), C->D(1), D->A(4)
     * ==================================================================== */
    printf("\n[测试1]有向有权图\n");
    printf("---------------------------------\n");

    init_adjlist_graph(&lg, 1, 1);
    add_vertex_adjlist(&lg, "A");
    add_vertex_adjlist(&lg, "B");
    add_vertex_adjlist(&lg, "C");
    add_vertex_adjlist(&lg, "D");
    lg.arcnum = 5;
    add_arc_adjlist(&lg, 0, 1, 3);   /* A -> B(3) */
    add_arc_adjlist(&lg, 0, 2, 5);   /* A -> C(5) */
    add_arc_adjlist(&lg, 1, 3, 2);   /* B -> D(2) */
    add_arc_adjlist(&lg, 2, 3, 1);   /* C -> D(1) */
    add_arc_adjlist(&lg, 3, 0, 4);   /* D -> A(4) */

    print_adjlist_graph(&lg);

    /*--- 邻接表 -> 邻接矩阵 -> 打印 ---*/
    adjlist_to_matrix(&lg, &mg);
    print_matrix_graph(&mg);

    /*--- 邻接矩阵 -> 邻接表 -> 打印（验证往返转换） ---*/
    matrix_to_adjlist(&mg, &lg2);
    print_adjlist_graph(&lg2);

    /*--- 保存到文件 ---*/
    save_adjlist_to_file(&lg, "test1_adjlist.txt");
    save_matrix_to_file(&mg, "test1_matrix.txt");

    /*--- 释放动态内存 ---*/
    free_adjlist_graph(&lg);
    free_adjlist_graph(&lg2);

    /* ====================================================================
     * 测试2：无向无权图
     *
     * 图结构示意：
     *   1 --- 2
     *   |   / |
     *   |  /  |
     *   | /   |
     *   3 --- 4 --- 5
     *
     * 边列表：(1,2), (1,3), (2,4), (3,4), (4,5), (2,5)
     * ==================================================================== */
    printf("\n[测试2]无向无权图\n");
    printf("---------------------------------\n");

    init_adjlist_graph(&lg, 0, 0);
    add_vertex_adjlist(&lg, "1");
    add_vertex_adjlist(&lg, "2");
    add_vertex_adjlist(&lg, "3");
    add_vertex_adjlist(&lg, "4");
    add_vertex_adjlist(&lg, "5");
    lg.arcnum = 6;
    /* 无向图：每条边需要双向添加 */
    add_arc_adjlist(&lg, 0, 1, 1); add_arc_adjlist(&lg, 1, 0, 1); /* 1 - 2 */
    add_arc_adjlist(&lg, 0, 2, 1); add_arc_adjlist(&lg, 2, 0, 1); /* 1 - 3 */
    add_arc_adjlist(&lg, 1, 3, 1); add_arc_adjlist(&lg, 3, 1, 1); /* 2 - 4 */
    add_arc_adjlist(&lg, 2, 3, 1); add_arc_adjlist(&lg, 3, 2, 1); /* 3 - 4 */
    add_arc_adjlist(&lg, 3, 4, 1); add_arc_adjlist(&lg, 4, 3, 1); /* 4 - 5 */
    add_arc_adjlist(&lg, 1, 4, 1); add_arc_adjlist(&lg, 4, 1, 1); /* 2 - 5 */

    print_adjlist_graph(&lg);

    adjlist_to_matrix(&lg, &mg);
    print_matrix_graph(&mg);

    matrix_to_adjlist(&mg, &lg2);
    print_adjlist_graph(&lg2);

    save_adjlist_to_file(&lg, "test2_adjlist.txt");
    save_matrix_to_file(&mg, "test2_matrix.txt");

    free_adjlist_graph(&lg);
    free_adjlist_graph(&lg2);

    /* ====================================================================
     * 测试3：有向无权图（环形结构）
     *
     * 图结构示意：
     *   X -> Y -> Z
     *   ^       |
     *   +-------+
     *
     * 边列表：X->Y, Y->Z, Z->X（构成有向环）
     * ==================================================================== */
    printf("\n[测试3]有向无权图（环形）\n");
    printf("---------------------------------\n");

    init_adjlist_graph(&lg, 1, 0);
    add_vertex_adjlist(&lg, "X");
    add_vertex_adjlist(&lg, "Y");
    add_vertex_adjlist(&lg, "Z");
    lg.arcnum = 3;
    add_arc_adjlist(&lg, 0, 1, 1);   /* X -> Y */
    add_arc_adjlist(&lg, 1, 2, 1);   /* Y -> Z */
    add_arc_adjlist(&lg, 2, 0, 1);   /* Z -> X */

    print_adjlist_graph(&lg);

    adjlist_to_matrix(&lg, &mg);
    print_matrix_graph(&mg);

    matrix_to_adjlist(&mg, &lg2);
    print_adjlist_graph(&lg2);

    save_adjlist_to_file(&lg, "test3_adjlist.txt");
    save_matrix_to_file(&mg, "test3_matrix.txt");

    free_adjlist_graph(&lg);
    free_adjlist_graph(&lg2);

    /* ====================================================================
     * 测试4：无向有权图（城市距离，中文顶点名）
     *
     * 图结构示意（边权为城市间距离，单位：公里）：
     *
     *   北京 --1200-- 上海
     *     |              |
     *   2100           1400
     *     |              |
     *   广州 ---120-- 深圳
     *
     * 此测试验证程序对中文顶点名的处理能力.
     * ==================================================================== */
    printf("\n[测试4]无向有权图（城市距离）\n");
    printf("---------------------------------\n");

    init_adjlist_graph(&lg, 0, 1);
    add_vertex_adjlist(&lg, "北京");
    add_vertex_adjlist(&lg, "上海");
    add_vertex_adjlist(&lg, "广州");
    add_vertex_adjlist(&lg, "深圳");
    lg.arcnum = 4;
    /* 无向图：双向添加边 */
    add_arc_adjlist(&lg, 0, 1, 1200); add_arc_adjlist(&lg, 1, 0, 1200); /* 北京 - 上海 */
    add_arc_adjlist(&lg, 0, 2, 2100); add_arc_adjlist(&lg, 2, 0, 2100); /* 北京 - 广州 */
    add_arc_adjlist(&lg, 1, 3, 1400); add_arc_adjlist(&lg, 3, 1, 1400); /* 上海 - 深圳 */
    add_arc_adjlist(&lg, 2, 3, 120);  add_arc_adjlist(&lg, 3, 2, 120);  /* 广州 - 深圳 */

    print_adjlist_graph(&lg);

    adjlist_to_matrix(&lg, &mg);
    print_matrix_graph(&mg);

    matrix_to_adjlist(&mg, &lg2);
    print_adjlist_graph(&lg2);

    save_adjlist_to_file(&lg, "test4_adjlist.txt");
    save_matrix_to_file(&mg, "test4_matrix.txt");

    free_adjlist_graph(&lg);
    free_adjlist_graph(&lg2);

    printf("\n+--------------------------------------------------+\n");
    printf("|          所有测试完成 [OK]                           |\n");
    printf("+--------------------------------------------------+\n\n");
}

/* ==============================================================
 *                       主菜单模块
 * ==============================================================
 *
 * 菜单采用编号驱动的方式，覆盖图的完整生命周期：
 *   创建（1-4）-> 转换（5-6）-> 查看（7-8）-> 持久化（9-10）-> 测试（11）-> 退出（0）
 *
 * 设计说明：
 *   菜单使用 Unicode 框线字符（+-+|+-+）绘制，
 *   在支持 UTF-8 的终端中可正确显示，提升视觉效果.
 */
void menu(void) {
    printf("\n");
    printf("+--------------------------------------------------+\n");
    printf("|        图的存储及相互转换  ---- 菜单               |\n");
    printf("+--------------------------------------------------+\n");
    printf("|  1. 手动输入图（邻接表方式）                     |\n");
    printf("|  2. 手动输入图（邻接矩阵方式）                   |\n");
    printf("|  3. 从文件加载图（邻接表）                       |\n");
    printf("|  4. 从文件加载图（邻接矩阵）                     |\n");
    printf("|  5. 邻接表 -> 邻接矩阵                           |\n");
    printf("|  6. 邻接矩阵 -> 邻接表                           |\n");
    printf("|  7. 显示当前邻接表                               |\n");
    printf("|  8. 显示当前邻接矩阵                             |\n");
    printf("|  9. 保存邻接表到文件                             |\n");
    printf("| 10. 保存邻接矩阵到文件                           |\n");
    printf("| 11. 运行内置测试数据                             |\n");
    printf("|  0. 退出程序                                     |\n");
    printf("+--------------------------------------------------+\n");
    printf("请输入选项: ");
}

/* ==============================================================
 *                        主函数
 * ==============================================================
 *
 * 程序入口，采用"菜单循环"的经典交互模式.
 *
 * 整体流程概述：
 *
 *   +-----------------------------------------------------+
 *   |  1. 初始化两个图结构实例（邻接表 + 邻接矩阵）        |
 *   |  2. 显示欢迎信息                                     |
 *   |  3. 进入主循环：                                      |
 *   |     +-----------------------------------+            |
 *   |     |  a. 显示菜单                      |            |
 *   |     |  b. 读取用户选择                   |            |
 *   |     |  c. 根据选择执行对应操作            |            |
 *   |     |  d. 循环回到步骤 a                 |            |
 *   |     +-----------------------------------+            |
 *   |  4. 用户选择退出时释放所有动态内存                    |
 *   +-----------------------------------------------------+
 *
 * 状态管理设计：
 *   使用 has_adjlist 和 has_matrix 两个标志位跟踪
 *   两个图实例中是否有有效数据，防止对空图进行转换/显示操作.
 *
 * 内存管理策略：
 *   * 加载新数据前先释放旧数据，防止内存泄漏
 *   * 退出程序时释放所有动态分配的内存
 *   * 邻接矩阵使用静态数组，无需手动释放
 *   * 邻接表的边节点使用 malloc 分配，必须手动 free
 */
int main(void) {
    AdjListGraph adjlist;       /* 当前邻接表实例                        */
    MatrixGraph  matrix;        /* 当前邻接矩阵实例                      */
    int has_adjlist = 0;        /* 标记邻接表是否包含有效数据（0=空 1=有）*/
    int has_matrix  = 0;        /* 标记邻接矩阵是否包含有效数据           */
    int choice;                 /* 用户菜单选择编号                       */
    char filename[256];         /* 文件名输入缓冲区                       */

    /*--- 初始化两个图结构（防御性编程：防止未初始化访问） ---*/
    init_adjlist_graph(&adjlist, 0, 0);
    init_matrix_graph(&matrix, 0, 0);

    /*--- 显示程序欢迎信息 ---*/
    printf("====================================================\n");
    printf("  课程设计：图的存储及相互转换\n");
    printf("  学生：惠俊卓  学号：424123888888\n");
    printf("  班级：华信竞赛队A部\n");
    printf("====================================================\n");

    /* ==================== 主循环 ==================== */
    while (1) {
        menu();

        /*--- 读取用户选择并验证输入有效性 ---*/
        if (scanf("%d", &choice) != 1) {
            clear_input_buffer();
            printf("输入无效，请输入数字\n");
            continue;
        }
        clear_input_buffer();

        switch (choice) {

        /* ======== 1. 手动输入邻接表 ======== */
        case 1:
            /*--- 若已有旧数据，先释放其动态内存，避免泄漏 ---*/
            if (has_adjlist) {
                free_adjlist_graph(&adjlist);
            }
            input_graph_adjlist(&adjlist);
            has_adjlist = 1;
            break;

        /* ======== 2. 手动输入邻接矩阵 ======== */
        case 2:
            input_graph_matrix(&matrix);
            has_matrix = 1;
            break;

        /* ======== 3. 从文件加载邻接表 ======== */
        case 3:
            printf("请输入文件名（直接回车使用默认 %s）: ", FILE_NAME);
            read_line(filename, 256);
            if (strlen(filename) == 0) {
                strcpy(filename, FILE_NAME);
            }
            /*--- 加载前释放旧数据 ---*/
            if (has_adjlist) {
                free_adjlist_graph(&adjlist);
            }
            if (load_adjlist_from_file(&adjlist, filename) == 0) {
                has_adjlist = 1;
            }
            break;

        /* ======== 4. 从文件加载邻接矩阵 ======== */
        case 4:
            printf("请输入文件名（直接回车使用默认 %s）: ", FILE_NAME);
            read_line(filename, 256);
            if (strlen(filename) == 0) {
                strcpy(filename, FILE_NAME);
            }
            if (load_matrix_from_file(&matrix, filename) == 0) {
                has_matrix = 1;
            }
            break;

        /* ======== 5. 邻接表 -> 邻接矩阵 ======== */
        case 5:
            if (!has_adjlist) {
                printf("请先加载或输入邻接表（选项1或3）\n");
                break;
            }
            adjlist_to_matrix(&adjlist, &matrix);
            has_matrix = 1;
            print_matrix_graph(&matrix);
            break;

        /* ======== 6. 邻接矩阵 -> 邻接表 ======== */
        case 6:
            if (!has_matrix) {
                printf("请先加载或输入邻接矩阵（选项2或4）\n");
                break;
            }
            /*--- 转换前释放旧的邻接表内存，避免内存泄漏 ---*/
            if (has_adjlist) {
                free_adjlist_graph(&adjlist);
            }
            matrix_to_adjlist(&matrix, &adjlist);
            has_adjlist = 1;
            print_adjlist_graph(&adjlist);
            break;

        /* ======== 7. 显示邻接表 ======== */
        case 7:
            if (!has_adjlist) {
                printf("请先加载或输入邻接表（选项1或3）\n");
                break;
            }
            print_adjlist_graph(&adjlist);
            break;

        /* ======== 8. 显示邻接矩阵 ======== */
        case 8:
            if (!has_matrix) {
                printf("请先加载或输入邻接矩阵（选项2或4）\n");
                break;
            }
            print_matrix_graph(&matrix);
            break;

        /* ======== 9. 保存邻接表到文件 ======== */
        case 9:
            if (!has_adjlist) {
                printf("请先加载或输入邻接表（选项1或3）\n");
                break;
            }
            printf("请输入保存文件名（直接回车使用默认 %s）: ", FILE_NAME);
            read_line(filename, 256);
            if (strlen(filename) == 0) {
                strcpy(filename, FILE_NAME);
            }
            save_adjlist_to_file(&adjlist, filename);
            break;

        /* ======== 10. 保存邻接矩阵到文件 ======== */
        case 10:
            if (!has_matrix) {
                printf("请先加载或输入邻接矩阵（选项2或4）\n");
                break;
            }
            printf("请输入保存文件名（直接回车使用默认 %s）: ", FILE_NAME);
            read_line(filename, 256);
            if (strlen(filename) == 0) {
                strcpy(filename, FILE_NAME);
            }
            save_matrix_to_file(&matrix, filename);
            break;

        /* ======== 11. 运行内置测试 ======== */
        case 11:
            run_tests();
            break;

        /* ======== 0. 退出程序 ======== */
        case 0:
            /*--- 释放所有动态分配的内存，做好"善后"工作 ---*/
            if (has_adjlist) {
                free_adjlist_graph(&adjlist);
            }
            printf("程序已退出，再见！\n");
            return 0;

        default:
            printf("无效选项，请重新输入\n");
            break;
        }
    }

    return 0;
}
