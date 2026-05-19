/**
 * ╔══════════════════════════════════════════════════════════════════════════╗
 * ║                                                                        ║
 * ║              ████████╗███████╗ █████╗  ██████╗██╗  ██╗                 ║
 * ║              ╚══██╔══╝██╔════╝██╔══██╗██╔════╝██║  ██║                 ║
 * ║                 ██║   █████╗  ███████║██║     ███████║                 ║
 * ║                 ██║   ██╔══╝  ██╔══██║██║     ██╔══██║                 ║
 * ║                 ██║   ███████╗██║  ██║╚██████╗██║  ██║                 ║
 * ║                 ╚═╝   ╚══════╝╚═╝  ╚═╝ ╚═════╝╚═╝  ╚═╝                 ║
 * ║                                                                        ║
 * ║                    教 学 计 划 编 制 系 统  v1.0                       ║
 * ║                  Teaching Schedule Planning System                     ║
 * ║                                                                        ║
 * ╠══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                        ║
 * ║  【项目简介】                                                          ║
 * ║    本程序解决大学专业教学计划的自动编制问题。将课程间的先修约束建模      ║
 * ║    为 AOV 网（Activity On Vertex Network），通过拓扑排序算法生成        ║
 * ║    满足先修依赖关系的教学计划。                                         ║
 * ║                                                                        ║
 * ║  【核心算法】                                                          ║
 * ║    ● AOV 网拓扑排序 —— 处理课程间先修依赖的经典图算法                  ║
 * ║    ● 环检测 —— 利用拓扑排序结果判断是否存在循环先修                    ║
 * ║    ● 贪心策略 A —— 各学期学习负担尽量均匀（最小负载优先分配）          ║
 * ║    ● 贪心策略 B —— 课程尽可能集中在前几个学期（最早学期优先分配）      ║
 * ║                                                                        ║
 * ║  【数据结构】                                                          ║
 * ║    ● Course       —— 课程信息（编号、名称、学分、先修链表）            ║
 * ║    ● PrereqNode   —— 先修关系单链表节点                                ║
 * ║    ● Schedule     —— 教学计划结果容器（每学期课程列表及统计）          ║
 * ║    ● 邻接矩阵     —— adj[i][j]=1 表示课程 i 是课程 j 的先修课        ║
 * ║                                                                        ║
 * ║  【测试数据】12 门计算机专业核心课程                                    ║
 * ║    C01程序设计基础(2) C02离散数学(3)  C03数据结构(4)  C04数字逻辑(3)   ║
 * ║    C05汇编语言(2)     C06计算机原理(3) C07编译原理(4) C08操作系统(4)   ║
 * ║    C09高等数学(7)     C10线性代数(5)  C11概率论(2)    C12数值分析(3)   ║
 * ║                                                                        ║
 * ║  【编译】gcc -std=c99 -Wall -Wextra -Wpedantic -o main main.c         ║
 * ║  【运行】./main                                                       ║
 * ║                                                                        ║
 * ║  @author      惠俊卓║
 * ║  @date     2025                                                        ║
 * ║                                                                        ║
 * ╚══════════════════════════════════════════════════════════════════════════╝
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ========================================================================
 *  第一部分：常量定义
 *
 *  定义系统各维度的上限值，用于静态数组分配和输入合法性校验。
 *  采用宏定义而非变量，便于编译期展开，不占用运行时内存。
 *
 *  设计说明：
 *    本系统采用静态数组而非动态分配，原因是教学计划系统的课程数量
 *    通常有限（50门以内），静态数组足以覆盖需求，且避免了动态内存
 *    管理的复杂性和潜在的内存泄漏风险。
 * ======================================================================== */

#define MAX_COURSES     50      /* 系统支持的最大课程数量 */
#define MAX_ID_LEN      8       /* 课程号最大长度（含 '\0' 终止符） */
#define MAX_NAME_LEN    40      /* 课程名最大长度（含 '\0' 终止符） */
#define MAX_SEMESTERS   20      /* 系统支持的最大学期数 */
#define MAX_LINE_LEN    256     /* 通用输入缓冲区大小 */
#define DATA_FILE       "courses.dat"   /* 课程数据持久化文件路径 */

/* ========================================================================
 *  第二部分：数据结构定义
 *
 *  本系统的核心数据结构包括：
 *
 *  1. PrereqNode（先修关系链表节点）
 *     采用单链表存储每门课程的先修课程列表。
 *     为什么用链表而非数组？
 *       - 不同课程的先修课数量差异大（0~5门），链表不浪费空间
 *       - 增删先修关系时链表更灵活，无需移动元素
 *       - 虽然随机访问不如数组，但先修关系的遍历是顺序的
 *
 *  2. Course（课程信息）
 *     存储单门课程的完整信息，包括编号、名称、学分和先修链表。
 *     课程号采用 "C01" 格式，便于人工识别和输入。
 *
 *  3. Schedule（教学计划结果容器）
 *     存储排课算法的输出结果。使用二维数组按学期分组存储课程索引，
 *     索引值对应全局 courses[] 数组的下标，避免数据冗余。
 * ======================================================================== */

/**
 * @brief 先修关系链表节点
 *
 * 每个节点存储一门先修课程的课程号，多个先修课通过单链表串联。
 * 链表采用头插法构建，新节点始终在链表头部，插入时间复杂度 O(1)。
 *
 * 内存管理：
 *   - 创建：add_prereq() 中通过 malloc 分配
 *   - 释放：free_prereq_list() 中遍历释放整条链表
 *   - 每次修改先修关系前必须先释放旧链表
 */
typedef struct PrereqNode {
    char course_id[MAX_ID_LEN];     /* 先修课程号，如 "C01" */
    struct PrereqNode *next;        /* 指向下一个先修课节点，NULL 表示链表末尾 */
} PrereqNode;

/**
 * @brief 课程信息结构体
 *
 * 存储单门课程的完整信息。课程号作为唯一标识，全局唯一。
 * 先修课链表记录了该课程需要先修哪些课程，是构建 AOV 网的基础。
 */
typedef struct {
    char id[MAX_ID_LEN];            /* 课程号，全局唯一标识，如 "C01" */
    char name[MAX_NAME_LEN];        /* 课程名称，如 "数据结构" */
    int  credits;                   /* 学分，用于排课时的负载计算 */
    PrereqNode *prereq_list;        /* 先修课链表头指针，NULL 表示无先修 */
} Course;

/**
 * @brief 教学计划结果容器
 *
 * 存储排课算法的完整输出结果。semester_courses[i][j] 表示第 i 个学期
 * 的第 j 门课程在全局 courses[] 数组中的索引。
 *
 * 字段说明：
 *   semester_courses[][] —— 二维数组，按学期分组存储课程索引
 *   semester_count[]     —— 每学期实际安排的课程门数
 *   semester_credits[]   —— 每学期的总学分，用于负载均衡判断
 *   total_semesters      —— 实际使用的学期数（可能小于配置值）
 */
typedef struct {
    int semester_courses[MAX_SEMESTERS][MAX_COURSES];   /* 每学期课程索引表 */
    int semester_count[MAX_SEMESTERS];                   /* 每学期课程门数 */
    int semester_credits[MAX_SEMESTERS];                 /* 每学期总学分 */
    int total_semesters;                                 /* 实际使用的学期数 */
} Schedule;

/* ========================================================================
 *  第三部分：全局变量
 *
 *  系统核心数据存储区域。采用静态全局变量的原因：
 *    1. 各功能模块都需要访问课程数据，全局变量避免了频繁传参
 *    2. 静态分配的数组在程序启动时自动清零，无需额外初始化
 *    3. 教学计划系统的数据规模有限，静态分配完全够用
 *
 *  邻接矩阵 adj 的设计：
 *    adj[i][j] = 1 表示存在有向边 i → j，即课程 i 是课程 j 的先修课。
 *    选择邻接矩阵而非邻接表，是因为：
 *      - 课程数上限 50，矩阵仅需 50×50×4 = 10KB 内存，完全可接受
 *      - 查询两点间是否有边的时间复杂度 O(1)，拓扑排序中频繁使用
 *      - 实现简单，不易出错
 * ======================================================================== */

static Course courses[MAX_COURSES];     /* 课程数组，按录入顺序存储所有课程 */
static int    course_count = 0;         /* 当前已录入的课程数量 */
static int    semester_total = 4;       /* 学期总数（默认 4 学期，可修改） */
static int    credit_limit = 20;        /* 每学期学分上限（默认 20，可修改） */

/**
 * 邻接矩阵：表示课程间的先修依赖关系（AOV 网的存储结构）
 * adj[i][j] = 1 表示课程 i 是课程 j 的先修课（有向边 i → j）
 * 由 build_adj_matrix() 根据每门课程的先修链表动态构建
 */
static int adj[MAX_COURSES][MAX_COURSES];

/* ========================================================================
 *  第四部分：工具函数模块
 *
 *  提供界面美化、安全输入、课程查找等基础功能。
 *  这些函数被其他模块广泛调用，是系统的基础设施。
 * ======================================================================== */

/**
 * @brief 打印 Unicode 双线装饰分隔线
 *
 * 用于菜单和输出区域的视觉分隔，提升终端界面的可读性。
 */
static void print_line(void)
{
    printf("══════════════════════════════════════════════════════════\n");
}

/**
 * @brief 打印带星号装饰的模块标题
 *
 * 在标题前后添加分隔线，形成醒目的视觉块，便于区分不同功能模块。
 *
 * @param title  标题字符串，如 "当前课程列表"
 */
static void print_title(const char *title)
{
    printf("\n");
    print_line();
    printf("  ★ %s\n", title);
    print_line();
}

/**
 * @brief 安全读取一行标准输入
 *
 * 使用 fgets 读取整行输入，自动去除末尾的换行符。
 * 相比 scanf 的优势：
 *   1. 可以处理含空格的输入（如课程名 "数据结构"）
 *   2. 不会在输入缓冲区留下多余的 '\n'
 *   3. 通过 size 参数限制读取长度，防止缓冲区溢出
 *
 * @param buf   目标缓冲区，读取的内容将写入此缓冲区
 * @param size  缓冲区大小（含 '\0' 终止符的空间）
 * @return      成功读取返回 1，遇到 EOF 返回 0
 */
static int read_line(char *buf, int size)
{
    if (fgets(buf, size, stdin) == NULL) return 0;
    buf[strcspn(buf, "\n")] = '\0';    /* strcspn 定位首个 '\n' 并替换为 '\0' */
    return 1;
}

/**
 * @brief 根据课程号查找课程在数组中的索引
 *
 * 线性查找，遍历 courses[] 数组逐一比较课程号。
 * 由于课程数上限仅 50，线性查找的性能完全足够。
 *
 * @param id  要查找的课程号，如 "C01"
 * @return    找到返回 0-based 索引，未找到返回 -1
 */
static int find_course(const char *id)
{
    int i;
    for (i = 0; i < course_count; i++) {
        if (strcmp(courses[i].id, id) == 0) return i;
    }
    return -1;
}

/**
 * @brief 向课程的先修链表头部插入新节点（头插法）
 *
 * 头插法的优势：
 *   - 插入时间复杂度 O(1)，无需遍历链表找尾部
 *   - 实现简单，只需修改两个指针
 *   - 先修课的顺序对算法结果无影响，头插法完全可行
 *
 * @param course_idx   目标课程在 courses[] 中的索引
 * @param prereq_id    要添加的先修课程号
 */
static void add_prereq(int course_idx, const char *prereq_id)
{
    PrereqNode *node = (PrereqNode *)malloc(sizeof(PrereqNode));
    if (!node) { printf("  内存分配失败!\n"); return; }
    strncpy(node->course_id, prereq_id, MAX_ID_LEN - 1);
    node->course_id[MAX_ID_LEN - 1] = '\0';
    node->next = courses[course_idx].prereq_list;   /* 新节点指向原链表头 */
    courses[course_idx].prereq_list = node;          /* 链表头指向新节点 */
}

/**
 * @brief 释放课程的整条先修链表内存
 *
 * 遍历链表逐个释放节点，防止内存泄漏。
 * 释放后将链表头指针置 NULL，避免悬空指针。
 *
 * @param idx  课程在 courses[] 中的索引
 */
static void free_prereq_list(int idx)
{
    PrereqNode *cur = courses[idx].prereq_list;
    while (cur) {
        PrereqNode *tmp = cur;
        cur = cur->next;
        free(tmp);
    }
    courses[idx].prereq_list = NULL;
}

/**
 * @brief 根据先修链表构建邻接矩阵
 *
 * 遍历每门课程的先修链表，对每个先修关系在邻接矩阵中标记有向边。
 * 构建完成后，adj[pi][i] = 1 表示课程 pi 是课程 i 的先修课。
 *
 * 为什么需要这一步？
 *   先修关系以链表形式存储，查询两点间是否有边需要遍历链表 O(n)。
 *   转换为邻接矩阵后，查询时间复杂度降为 O(1)，
 *   在拓扑排序中需要频繁查询入度和出边，邻接矩阵更高效。
 *
 * 时间复杂度：O(n × k)，n 为课程数，k 为平均先修课数
 */
static void build_adj_matrix(void)
{
    int i;
    memset(adj, 0, sizeof(adj));
    for (i = 0; i < course_count; i++) {
        PrereqNode *p = courses[i].prereq_list;
        while (p) {
            int pi = find_course(p->course_id);
            if (pi >= 0) adj[pi][i] = 1;   /* 有向边：先修课 → 本课 */
            p = p->next;
        }
    }
}

/* ========================================================================
 *  第五部分：测试数据初始化模块
 *
 *  提供 12 门计算机专业核心课程及其先修关系的内置测试数据。
 *  先修关系的拓扑结构（从上到下表示依赖层次）：
 *
 *    无先修层（可直接选修）: C01, C02, C04, C09
 *    第一层（依赖一门先修）: C03←(C01,C02), C05←(C01,C04), C10←(C09)
 *    第二层（依赖多门先修）: C06←(C03,C04,C05), C11←(C09,C10), C12←(C09,C10)
 *    第三层（高阶课程）    : C07←(C03,C06), C08←(C03,C06)
 *
 *  这组数据的特点：
 *    1. 包含数学基础课和专业课两个分支，有交叉依赖
 *    2. 先修关系层次分明，适合验证拓扑排序算法的正确性
 *    3. 学分分布合理，可以测试负载均衡策略的效果
 * ======================================================================== */

/**
 * @brief 初始化 12 门课程的测试数据
 *
 * 操作流程：
 *   1. 释放已有课程的先修链表内存，清零课程计数
 *   2. 逐一写入 12 门课程的基本信息（编号、名称、学分）
 *   3. 根据预定义的先修关系表，为每门课程构建先修链表
 *   4. 设置学期总数为 4，学分上限为 20
 *   5. 根据先修链表构建邻接矩阵
 *
 * 先修关系表 prereq_table 的格式：
 *   prereq_table[i][] 存储第 i 门课的先修课在数组中的索引，
 *   -1 表示列表结束，最多支持 5 门先修课。
 */
static void init_test_data(void)
{
    int i, j;

    /*--- 步骤 1：清理已有数据，释放所有先修链表内存 ---*/
    for (i = 0; i < course_count; i++) free_prereq_list(i);
    course_count = 0;

    /*--- 步骤 2：定义 12 门课程的基本信息 ---*/
    const char *ids[]   = {"C01","C02","C03","C04","C05","C06",
                           "C07","C08","C09","C10","C11","C12"};
    const char *names[] = {"程序设计基础","离散数学","数据结构","数字逻辑",
                           "汇编语言","计算机原理","编译原理","操作系统",
                           "高等数学","线性代数","概率论","数值分析"};
    const int credits[] = {2, 3, 4, 3, 2, 3, 4, 4, 7, 5, 2, 3};

    /**
     * 先修关系表：记录每门课程需要先修哪些课程
     * prereq_table[i][j] 存储第 i 门课的第 j 个先修课的索引
     * -1 表示该位置没有先修课（列表终止标记）
     *
     * 先修关系一览：
     *   C01 程序设计基础：无先修
     *   C02 离散数学    ：无先修
     *   C03 数据结构    ：需先修 C01、C02
     *   C04 数字逻辑    ：无先修
     *   C05 汇编语言    ：需先修 C01、C04
     *   C06 计算机原理  ：需先修 C03、C04、C05
     *   C07 编译原理    ：需先修 C03、C06
     *   C08 操作系统    ：需先修 C03、C06
     *   C09 高等数学    ：无先修
     *   C10 线性代数    ：需先修 C09
     *   C11 概率论      ：需先修 C09、C10
     *   C12 数值分析    ：需先修 C09、C10
     */
    const int prereq_table[][5] = {
        {-1, -1, -1, -1, -1},  /* C01 程序设计基础: 无先修 */
        {-1, -1, -1, -1, -1},  /* C02 离散数学:     无先修 */
        { 0,  1, -1, -1, -1},  /* C03 数据结构:     先修 C01, C02 */
        {-1, -1, -1, -1, -1},  /* C04 数字逻辑:     无先修 */
        { 0,  3, -1, -1, -1},  /* C05 汇编语言:     先修 C01, C04 */
        { 2,  3,  4, -1, -1},  /* C06 计算机原理:   先修 C03, C04, C05 */
        { 2,  5, -1, -1, -1},  /* C07 编译原理:     先修 C03, C06 */
        { 2,  5, -1, -1, -1},  /* C08 操作系统:     先修 C03, C06 */
        {-1, -1, -1, -1, -1},  /* C09 高等数学:     无先修 */
        { 8, -1, -1, -1, -1},  /* C10 线性代数:     先修 C09 */
        { 8,  9, -1, -1, -1},  /* C11 概率论:       先修 C09, C10 */
        { 8,  9, -1, -1, -1},  /* C12 数值分析:     先修 C09, C10 */
    };

    /*--- 步骤 3：逐门课程写入基本信息并构建先修链表 ---*/
    for (i = 0; i < 12; i++) {
        strncpy(courses[i].id, ids[i], MAX_ID_LEN - 1);
        courses[i].id[MAX_ID_LEN - 1] = '\0';
        strncpy(courses[i].name, names[i], MAX_NAME_LEN - 1);
        courses[i].name[MAX_NAME_LEN - 1] = '\0';
        courses[i].credits = credits[i];
        courses[i].prereq_list = NULL;

        /* 根据先修关系表，为当前课程添加先修课节点 */
        for (j = 0; j < 5 && prereq_table[i][j] >= 0; j++) {
            add_prereq(i, ids[prereq_table[i][j]]);
        }
    }

    /*--- 步骤 4：设置全局参数并构建邻接矩阵 ---*/
    course_count = 12;
    semester_total = 4;
    credit_limit = 20;
    build_adj_matrix();
}

/* ========================================================================
 *  第六部分：文件持久化模块
 *
 *  实现课程数据的文本文件读写，支持跨会话保存和恢复。
 *
 *  文件格式说明（courses.dat）：
 *    第 1 行：course_count  semester_total  credit_limit
 *             （课程总数    学期总数         学分上限）
 *    后续行：id  name  credits  prereq1  prereq2  ...  #
 *             （课程号 课程名 学分   先修课1  先修课2  ... 行终止符）
 *
 *  '#' 作为行终止标记的原因：
 *    课程名可能包含空格（如"程序设计基础"），用 '#' 标记先修课列表的结束，
 *    避免将课程名误解析为先修课号。
 * ======================================================================== */

/**
 * @brief 保存课程数据到文本文件
 *
 * 将所有课程信息和全局参数写入 DATA_FILE 指定的文件。
 * 写入后文件可被 load_data() 读取恢复。
 *
 * 文件写入策略：
 *   - 第一行写入全局参数，便于恢复系统状态
 *   - 每行一门课程，先修课以空格分隔，'#' 结尾
 *   - 使用 fprintf 格式化输出，确保数据可读且可解析
 */
static void save_data(void)
{
    FILE *fp = fopen(DATA_FILE, "w");
    int i;
    if (!fp) { printf("  无法打开文件写入!\n"); return; }

    /* 写入全局参数：课程总数、学期总数、学分上限 */
    fprintf(fp, "%d %d %d\n", course_count, semester_total, credit_limit);

    /* 逐门课程写入：编号、名称、学分、先修课列表、行终止符 '#' */
    for (i = 0; i < course_count; i++) {
        fprintf(fp, "%s %s %d", courses[i].id, courses[i].name, courses[i].credits);
        PrereqNode *p = courses[i].prereq_list;
        while (p) {
            fprintf(fp, " %s", p->course_id);
            p = p->next;
        }
        fprintf(fp, " #\n");
    }
    fclose(fp);
    printf("  数据已保存到 %s\n", DATA_FILE);
}

/**
 * @brief 从文本文件加载课程数据
 *
 * 读取 save_data() 写入的文件格式。加载前会清空已有数据，
 * 加载后自动重建邻接矩阵。
 *
 * 错误处理：
 *   - 文件不存在时静默返回，使用空数据（首次运行场景）
 *   - 文件格式错误时打印提示并清零课程数
 *   - 课程数据不完整时以实际读取数量为准
 */
static void load_data(void)
{
    FILE *fp = fopen(DATA_FILE, "r");
    int i;
    char buf[MAX_ID_LEN];
    if (!fp) return;    /* 文件不存在则静默返回，系统使用空数据启动 */

    /*--- 清理旧数据，释放所有先修链表 ---*/
    for (i = 0; i < course_count; i++) free_prereq_list(i);
    course_count = 0;

    /*--- 读取全局参数 ---*/
    if (fscanf(fp, "%d %d %d", &course_count, &semester_total, &credit_limit) != 3) {
        printf("  文件格式错误!\n");
        fclose(fp);
        course_count = 0;
        return;
    }

    /*--- 逐行读取课程信息 ---*/
    /* 先读取固定字段（编号、名称、学分），再读取可变长度的先修课列表 */
    for (i = 0; i < course_count; i++) {
        if (fscanf(fp, "%7s %39s %d", courses[i].id, courses[i].name, &courses[i].credits) != 3) {
            printf("  文件数据不完整!\n");
            break;
        }
        courses[i].prereq_list = NULL;
        /* 持续读取先修课号，直到遇到行终止符 '#' */
        while (fscanf(fp, "%7s", buf) == 1 && strcmp(buf, "#") != 0) {
            add_prereq(i, buf);
        }
    }
    course_count = i;   /* 以实际成功读取的课程数为准 */
    fclose(fp);
    build_adj_matrix();
    printf("  已从 %s 加载 %d 门课程\n", DATA_FILE, course_count);
}

/* ========================================================================
 *  第七部分：登录模块
 *
 *  提供简单的用户名/密码认证机制，防止未授权用户操作系统。
 *  当前实现为硬编码凭据（admin/123456），仅用于课程设计演示。
 *  生产环境应对接数据库或 LDAP 等认证服务。
 * ======================================================================== */

/**
 * @brief 用户登录验证
 *
 * 交互式输入用户名和密码，允许最多 3 次尝试。
 * 合法凭据：用户名 "admin"，密码 "123456"。
 *
 * @return  登录成功返回 1，3 次失败后返回 0（程序将退出）
 */
static int login(void)
{
    char user[MAX_LINE_LEN], pass[MAX_LINE_LEN];
    int attempts = 3;

    print_title("用户登录");
    while (attempts-- > 0) {
        printf("  用户名: ");
        read_line(user, sizeof(user));
        printf("  密  码: ");
        read_line(pass, sizeof(pass));
        if (strcmp(user, "admin") == 0 && strcmp(pass, "123456") == 0) {
            printf("  ? 登录成功!\n");
            return 1;
        }
        printf("  ? 用户名或密码错误 (剩余%d次)\n", attempts);
    }
    printf("  登录失败，程序退出!\n");
    return 0;
}

/* ========================================================================
 *  第八部分：课程管理模块
 *
 *  提供课程的完整 CRUD（增删查改）功能：
 *    - show_courses()  —— 以表格形式展示所有课程（查）
 *    - add_course()    —— 交互式添加新课程（增）
 *    - delete_course() —— 删除指定课程（删）
 *    - set_prereq()    —— 修改课程的先修关系（改）
 *
 *  所有操作都会在修改后自动重建邻接矩阵，保证数据一致性。
 * ======================================================================== */

/**
 * @brief 以表格形式显示所有课程信息
 *
 * 输出格式：课程号 | 课程名 | 学分 | 先修课程列表
 * 表头对齐，先修课以逗号分隔显示。
 */
static void show_courses(void)
{
    int i;
    print_title("当前课程列表");
    if (course_count == 0) {
        printf("  暂无课程数据\n");
        return;
    }

    /* 表头 */
    printf("  %-6s %-16s %-6s 先修课程\n", "编号", "课程名", "学分");
    print_line();

    /* 逐行输出每门课程的详细信息 */
    for (i = 0; i < course_count; i++) {
        printf("  %-6s %-16s %-6d ", courses[i].id, courses[i].name, courses[i].credits);
        PrereqNode *p = courses[i].prereq_list;
        if (!p) printf("无");
        while (p) {
            printf("%s", p->course_id);
            if (p->next) printf(", ");
            p = p->next;
        }
        printf("\n");
    }
    printf("  共 %d 门课程\n", course_count);
}

/**
 * @brief 交互式添加一门新课程
 *
 * 输入流程：
 *   1. 输入课程号（3 位，自动校验唯一性）
 *   2. 输入课程名
 *   3. 输入学分（正整数）
 *   4. 输入先修课列表（空格或逗号分隔，不存在的课号会被忽略）
 *
 * 添加成功后自动重建邻接矩阵。
 */
static void add_course(void)
{
    char id[MAX_ID_LEN], name[MAX_NAME_LEN], buf[MAX_LINE_LEN];
    int credits;

    print_title("添加课程");
    if (course_count >= MAX_COURSES) {
        printf("  课程数已达上限!\n");
        return;
    }

    /* 输入课程号并校验唯一性 */
    printf("  课程号(3位): ");
    read_line(id, sizeof(id));
    if (find_course(id) >= 0) {
        printf("  ? 课程号 %s 已存在!\n", id);
        return;
    }

    /* 输入课程名 */
    printf("  课程名: ");
    read_line(name, sizeof(name));

    /* 输入学分并校验 */
    printf("  学  分: ");
    read_line(buf, sizeof(buf));
    credits = atoi(buf);
    if (credits <= 0) {
        printf("  ? 学分必须为正整数!\n");
        return;
    }

    /*--- 写入课程基本信息 ---*/
    int idx = course_count++;
    strncpy(courses[idx].id, id, MAX_ID_LEN - 1);
    courses[idx].id[MAX_ID_LEN - 1] = '\0';
    strncpy(courses[idx].name, name, MAX_NAME_LEN - 1);
    courses[idx].name[MAX_NAME_LEN - 1] = '\0';
    courses[idx].credits = credits;
    courses[idx].prereq_list = NULL;

    /*--- 解析先修课列表 ---*/
    printf("  先修课课程号(无则回车，多个用空格分隔): ");
    read_line(buf, sizeof(buf));
    if (strlen(buf) > 0) {
        char *tok = strtok(buf, " ,");
        while (tok) {
            if (find_course(tok) < 0)
                printf("  ? 先修课 %s 不存在，已忽略\n", tok);
            else
                add_prereq(idx, tok);
            tok = strtok(NULL, " ,");
        }
    }

    build_adj_matrix();
    printf("  ? 课程 %s 添加成功!\n", id);
}

/**
 * @brief 删除指定课程
 *
 * 安全机制：
 *   删除前检查是否有其他课程以此课程为先修课。
 *   如果存在依赖关系，拒绝删除并提示用户先修改依赖。
 *
 * 删除策略：将数组末尾元素覆盖到被删除位置，保持数组紧凑。
 * 这种策略的问题是会改变课程在数组中的索引，因此删除后必须
 * 重建邻接矩阵。
 */
static void delete_course(void)
{
    char id[MAX_ID_LEN];
    int i, found = 0;
    print_title("删除课程");
    printf("  输入要删除的课程号: ");
    read_line(id, sizeof(id));

    int idx = find_course(id);
    if (idx < 0) { printf("  ? 课程 %s 不存在!\n", id); return; }

    /*--- 检查依赖关系：是否有其他课程以此课程为先修 ---*/
    for (i = 0; i < course_count; i++) {
        PrereqNode *p = courses[i].prereq_list;
        while (p) {
            if (strcmp(p->course_id, id) == 0) {
                printf("  ? 课程 %s 是 %s 的先修课，无法删除!\n", id, courses[i].id);
                found = 1;
                break;
            }
            p = p->next;
        }
        if (found) break;
    }
    if (found) return;

    /*--- 释放先修链表，用末尾元素填补空位 ---*/
    free_prereq_list(idx);
    courses[idx] = courses[--course_count];
    build_adj_matrix();
    printf("  ? 课程 %s 已删除\n", id);
}

/**
 * @brief 设置/修改课程的先修关系
 *
 * 操作流程：
 *   1. 输入课程号，显示当前先修课列表
 *   2. 输入新的先修课列表（覆盖旧值）
 *   3. 输入为空则清除所有先修关系
 *
 * 安全校验：
 *   - 禁止将课程自身设为先修课（防止自环）
 *   - 不存在的先修课号会被忽略并提示
 */
static void set_prereq(void)
{
    char id[MAX_ID_LEN], buf[MAX_LINE_LEN];
    PrereqNode *p;
    print_title("设置先修关系");
    printf("  输入课程号: ");
    read_line(id, sizeof(id));

    int idx = find_course(id);
    if (idx < 0) { printf("  ? 课程 %s 不存在!\n", id); return; }

    /* 显示当前先修课列表 */
    printf("  当前先修课: ");
    p = courses[idx].prereq_list;
    if (!p) printf("无");
    while (p) { printf("%s ", p->course_id); p = p->next; }
    printf("\n");

    /* 输入新的先修课列表 */
    printf("  输入新的先修课列表(空格分隔，空表示清除): ");
    read_line(buf, sizeof(buf));

    /* 先释放旧的先修链表，再构建新的 */
    free_prereq_list(idx);
    if (strlen(buf) > 0) {
        char *tok = strtok(buf, " ,");
        while (tok) {
            if (strcmp(tok, id) == 0)
                printf("  ? 不能将自身设为先修课\n");
            else if (find_course(tok) < 0)
                printf("  ? 先修课 %s 不存在，已忽略\n", tok);
            else
                add_prereq(idx, tok);
            tok = strtok(NULL, " ,");
        }
    }
    build_adj_matrix();
    printf("  ? 先修关系更新成功!\n");
}

/* ========================================================================
 *  第九部分：拓扑排序核心算法模块
 *
 *  本模块是教学计划编制系统的核心，实现了基于 AOV 网的拓扑排序
 *  及两种不同的课程编排策略。
 *
 *  ┌─────────────────────────────────────────────────────────────┐
 *  │                    算法整体思路                              │
 *  │                                                             │
 *  │  1. 计算各课程入度（有多少门先修课尚未安排）                 │
 *  │  2. 将入度为 0 的课程加入"就绪集"（无先修约束，可安排）      │
 *  │  3. 根据编排策略从就绪集中选择课程，分配到某个学期           │
 *  │  4. 安排后更新后继课程的入度（解除先修约束）                 │
 *  │  5. 重复步骤 2-4，直到所有课程安排完毕或检测到环             │
 *  └─────────────────────────────────────────────────────────────┘
 *
 *  环检测原理：
 *    如果在某轮迭代中找不到入度为 0 的课程，但仍有未安排的课程，
 *    说明剩余课程之间存在循环依赖（环），此时无法生成合法的教学计划。
 *
 *  两种编排策略的区别：
 *    策略 A（均匀分配）：将就绪课程分配到当前累计学分最少的学期
 *                        → 各学期负载尽量均衡
 *    策略 B（集中分配）：将就绪课程分配到最早能容纳的学期
 *                        → 课程尽早修完，后续学期可用于实习/毕设
 * ======================================================================== */

/**
 * @brief 计算所有课程的入度数组
 *
 * 入度定义：课程 j 的入度 = 有多少门课程是 j 的先修课
 * 即邻接矩阵第 j 列中值为 1 的元素个数。
 *
 * 入度为 0 意味着该课程没有未完成的先修约束，可以立即安排。
 *
 * @param[out] in_deg  入度数组，长度为 course_count，调用者负责分配
 */
static void calc_in_degree(int *in_deg)
{
    int i, j;
    for (i = 0; i < course_count; i++) in_deg[i] = 0;
    for (i = 0; i < course_count; i++)
        for (j = 0; j < course_count; j++)
            if (adj[i][j]) in_deg[j]++;    /* i → j 的有向边使 j 的入度 +1 */
}

/**
 * @brief 检测课程先修关系图中是否存在环
 *
 * 算法原理（基于拓扑排序的环检测）：
 *   1. 计算所有课程的入度
 *   2. 反复扫描入度为 0 的课程，将其标记为已处理，并移除其所有出边
 *   3. 如果最终有课程无法被处理（入度始终 > 0），说明存在环
 *
 * 时间复杂度：O(n?)，n 为课程数（每轮扫描所有课程）
 *
 * @return  存在环返回 1，无环返回 0
 */
static int has_cycle(void)
{
    int in_deg[MAX_COURSES];
    int i, count = 0, changed;

    calc_in_degree(in_deg);

    /* 反复移除入度为 0 的节点，直到无法继续 */
    changed = 1;
    while (changed) {
        changed = 0;
        for (i = 0; i < course_count; i++) {
            if (in_deg[i] == 0) {
                in_deg[i] = -1;         /* 标记为已处理，避免重复处理 */
                count++;
                int j;
                for (j = 0; j < course_count; j++)
                    if (adj[i][j]) in_deg[j]--;    /* 移除出边：后继入度 -1 */
                changed = 1;
            }
        }
    }

    /* 如果有课程未被处理，说明存在环 */
    return count < course_count;
}

/**
 * @brief 更新入度数组：移除已安排课程的所有出边
 *
 * 当课程 scheduled_idx 被安排到某个学期后，它不再构成对后继课程的约束。
 * 因此需要将所有以它为先修课的后继课程入度减 1。
 * 这可能导致某些后继课程入度变为 0，从而进入就绪集。
 *
 * @param[in,out] in_deg           入度数组，会被修改
 * @param[in]     scheduled_idx    刚被安排的课程在 courses[] 中的索引
 */
static void update_in_degrees(int *in_deg, int scheduled_idx)
{
    int j;
    for (j = 0; j < course_count; j++)
        if (adj[scheduled_idx][j]) in_deg[j]--;
}

/**
 * @brief 策略 A：各学期学习负担尽量均匀
 *
 * 核心思想：贪心算法，每轮将就绪课程分配到当前累计学分最少的学期，
 *           从而最小化学期间的学分差异（方差），实现负载均衡。
 *
 * 算法步骤：
 *   1. 计算入度，检测环（有环则直接失败）
 *   2. 循环直到所有课程安排完毕：
 *      a. 收集所有入度为 0 且未安排的就绪课程
 *      b. 就绪课程按学分降序排列（大学分优先，减少分配冲突）
 *      c. 对每门就绪课程，找到累计学分最少且不超过上限的学期
 *      d. 将课程安排到该学期，更新入度和统计信息
 *   3. 若某轮无法安排任何课程，说明学分超限或存在环
 *
 * 贪心策略的合理性：
 *   大学分课程优先安排可以减少后续分配时的冲突，
 *   选择学分最少的学期可以保持各学期负载均衡。
 *
 * @param[out] sch  教学计划结果容器
 * @return          成功安排所有课程返回 1，失败返回 0
 */
static int strategy_uniform(Schedule *sch)
{
    int in_deg[MAX_COURSES], done[MAX_COURSES];
    int i, a, b, done_count = 0;

    calc_in_degree(in_deg);
    if (has_cycle()) return 0;

    /*--- 初始化：所有课程标记为未安排，清空学期统计 ---*/
    for (i = 0; i < course_count; i++) done[i] = 0;
    for (i = 0; i < MAX_SEMESTERS; i++) {
        sch->semester_count[i] = 0;
        sch->semester_credits[i] = 0;
    }
    sch->total_semesters = semester_total;

    /*--- 主循环：反复收集就绪课程并分配 ---*/
    while (done_count < course_count) {

        /* 步骤 2a：收集入度为 0 且未安排的就绪课程 */
        int ready[MAX_COURSES], rcnt = 0;
        for (i = 0; i < course_count; i++)
            if (in_deg[i] == 0 && !done[i]) ready[rcnt++] = i;
        if (rcnt == 0) break;

        /* 步骤 2b：按学分降序排序（冒泡排序，课程数少，性能足够） */
        for (a = 0; a < rcnt - 1; a++)
            for (b = 0; b < rcnt - 1 - a; b++)
                if (courses[ready[b]].credits < courses[ready[b+1]].credits) {
                    int t = ready[b]; ready[b] = ready[b+1]; ready[b+1] = t;
                }

        /* 步骤 2c-2d：贪心分配每门就绪课程 */
        {
            int progress = 0;
            for (a = 0; a < rcnt; a++) {
                int ci = ready[a], best = -1, min_c = credit_limit + 1;

                /* 遍历所有学期，找到累计学分最少且能容纳当前课程的学期 */
                for (b = 0; b < semester_total; b++) {
                    if (sch->semester_credits[b] + courses[ci].credits <= credit_limit
                        && sch->semester_credits[b] < min_c) {
                        min_c = sch->semester_credits[b];
                        best = b;
                    }
                }

                if (best >= 0) {
                    /* 将课程安排到最优学期 */
                    int pos = sch->semester_count[best];
                    sch->semester_courses[best][pos] = ci;
                    sch->semester_count[best] = pos + 1;
                    sch->semester_credits[best] += courses[ci].credits;
                    done[ci] = 1;
                    done_count++;
                    update_in_degrees(in_deg, ci);
                    progress = 1;
                }
            }
            if (!progress) break;   /* 所有就绪课程都无法安排，退出循环 */
        }
    }
    return done_count == course_count;
}

/**
 * @brief 策略 B：课程尽可能集中在前几个学期
 *
 * 核心思想：贪心算法，每轮将就绪课程分配到最早能容纳它的学期，
 *           从而将课程尽量集中在前几个学期，后续学期腾出空间
 *           用于实习、毕业设计、选修课等。
 *
 * 与策略 A 的区别：
 *   策略 A 选择"累计学分最少的学期" → 负载均衡
 *   策略 B 选择"最早能容纳的学期"   → 课程集中
 *
 * 算法步骤：
 *   1. 计算入度，检测环
 *   2. 循环直到所有课程安排完毕：
 *      a. 收集就绪课程，按学分降序排列
 *      b. 对每门就绪课程，从第 1 学期开始找，放入第一个能容纳的学期
 *   3. 若某轮无法安排任何课程，退出
 *
 * @param[out] sch  教学计划结果容器
 * @return          成功安排所有课程返回 1，失败返回 0
 */
static int strategy_concentrated(Schedule *sch)
{
    int in_deg[MAX_COURSES], done[MAX_COURSES];
    int i, a, b, done_count = 0;

    calc_in_degree(in_deg);
    if (has_cycle()) return 0;

    /*--- 初始化 ---*/
    for (i = 0; i < course_count; i++) done[i] = 0;
    for (i = 0; i < MAX_SEMESTERS; i++) {
        sch->semester_count[i] = 0;
        sch->semester_credits[i] = 0;
    }
    sch->total_semesters = semester_total;

    /*--- 主循环 ---*/
    while (done_count < course_count) {

        /* 收集就绪课程 */
        int ready[MAX_COURSES], rcnt = 0;
        for (i = 0; i < course_count; i++)
            if (in_deg[i] == 0 && !done[i]) ready[rcnt++] = i;
        if (rcnt == 0) break;

        /* 按学分降序排列 */
        for (a = 0; a < rcnt - 1; a++)
            for (b = 0; b < rcnt - 1 - a; b++)
                if (courses[ready[b]].credits < courses[ready[b+1]].credits) {
                    int t = ready[b]; ready[b] = ready[b+1]; ready[b+1] = t;
                }

        /* 贪心分配：从第 1 学期开始，找到第一个能容纳的学期就放入 */
        {
            int progress = 0;
            for (a = 0; a < rcnt; a++) {
                int ci = ready[a];
                for (b = 0; b < semester_total; b++) {
                    if (sch->semester_credits[b] + courses[ci].credits <= credit_limit) {
                        int pos = sch->semester_count[b];
                        sch->semester_courses[b][pos] = ci;
                        sch->semester_count[b] = pos + 1;
                        sch->semester_credits[b] += courses[ci].credits;
                        done[ci] = 1;
                        done_count++;
                        update_in_degrees(in_deg, ci);
                        progress = 1;
                        break;  /* 已放入最早学期，处理下一门课程 */
                    }
                }
            }
            if (!progress) break;
        }
    }
    return done_count == course_count;
}

/* ========================================================================
 *  第十部分：结果输出模块
 *
 *  将教学计划以表格形式显示在终端或写入文件。
 *  输出内容包括每学期的课程安排和学分统计指标（总学分、最大/最小
 *  学期学分、学分极差），便于用户评估编排方案的合理性。
 * ======================================================================== */

/**
 * @brief 在终端显示教学计划结果
 *
 * 按学期逐行输出课程安排，末尾显示统计指标。
 * 统计指标说明：
 *   - 总学分：所有学期学分之和，应等于全部课程学分总和
 *   - 最大学期学分：负载最重的学期的学分数
 *   - 最小学期学分：负载最轻的学期的学分数
 *   - 学分极差：最大 - 最小，越小说明负载越均衡
 *
 * @param[in] sch            教学计划结果
 * @param[in] strategy_name  策略名称，用于标题显示
 */
static void display_schedule(const Schedule *sch, const char *strategy_name)
{
    int i, j;
    int total_credits = 0, max_credits = 0, min_credits = credit_limit;
    int has_courses = 0;

    print_title(strategy_name);

    /*--- 按学期输出课程安排 ---*/
    for (i = 0; i < sch->total_semesters; i++) {
        printf("  第%d学期 (共%d门, %d学分):\n",
               i + 1, sch->semester_count[i], sch->semester_credits[i]);
        for (j = 0; j < sch->semester_count[i]; j++) {
            int ci = sch->semester_courses[i][j];
            printf("    %-6s %-16s %d学分\n",
                   courses[ci].id, courses[ci].name, courses[ci].credits);
        }
        /* 更新统计指标 */
        if (sch->semester_count[i] > 0) {
            if (sch->semester_credits[i] > max_credits)
                max_credits = sch->semester_credits[i];
            if (sch->semester_credits[i] < min_credits)
                min_credits = sch->semester_credits[i];
            has_courses = 1;
        }
        total_credits += sch->semester_credits[i];
    }
    if (!has_courses) { max_credits = 0; min_credits = 0; }

    /*--- 输出统计摘要 ---*/
    printf("\n  总学分: %d | 最大学期学分: %d | 最小学期学分: %d | 学分极差: %d\n",
           total_credits, max_credits, min_credits, max_credits - min_credits);
}

/**
 * @brief 将教学计划写入文本文件
 *
 * 输出格式包含文件头（策略名称、学期总数、学分上限）和
 * 按学期分组的课程列表。文件可用于打印或存档。
 *
 * @param[in] sch            教学计划结果
 * @param[in] strategy_name  策略名称，写入文件头
 * @param[in] filename       输出文件路径
 */
static void save_schedule(const Schedule *sch, const char *strategy_name,
                          const char *filename)
{
    FILE *fp = fopen(filename, "w");
    int i, j;
    if (!fp) { printf("  无法创建文件 %s!\n", filename); return; }

    /* 文件头 */
    fprintf(fp, "========================================\n");
    fprintf(fp, "  教学计划 — %s\n", strategy_name);
    fprintf(fp, "  学期总数: %d  学分上限: %d\n", semester_total, credit_limit);
    fprintf(fp, "========================================\n\n");

    /* 按学期写入课程安排 */
    for (i = 0; i < sch->total_semesters; i++) {
        fprintf(fp, "第%d学期 (共%d门, %d学分):\n",
                i + 1, sch->semester_count[i], sch->semester_credits[i]);
        for (j = 0; j < sch->semester_count[i]; j++) {
            int ci = sch->semester_courses[i][j];
            fprintf(fp, "  %-6s %-16s %d学分\n",
                    courses[ci].id, courses[ci].name, courses[ci].credits);
        }
        fprintf(fp, "\n");
    }
    fclose(fp);
    printf("  教学计划已保存到 %s\n", filename);
}

/* ========================================================================
 *  第十一部分：菜单系统与主函数
 *
 *  提供主循环交互界面，通过 switch-case 分发各功能模块。
 *  菜单采用 Unicode 方框字符装饰，提升终端界面的美观度。
 *
 *  主循环流程：
 *    显示菜单 → 读取用户选择 → 分发到对应功能 → 循环
 *    输入 '0' 时退出程序
 * ======================================================================== */

/**
 * @brief 显示系统主菜单
 *
 * 使用 Unicode 方框字符绘制菜单边框，包含所有功能选项。
 */
static void show_menu(void)
{
    printf("\n");
    print_line();
    printf("  ╔══════════════════════════════════════╗\n");
    printf("  ║      教学计划编制系统 v1.0           ║\n");
    printf("  ╠══════════════════════════════════════╣\n");
    printf("  ║  1. 加载测试数据                     ║\n");
    printf("  ║  2. 查看课程列表                     ║\n");
    printf("  ║  3. 添加课程                         ║\n");
    printf("  ║  4. 删除课程                         ║\n");
    printf("  ║  5. 设置先修关系                     ║\n");
    printf("  ║  6. 修改学期数/学分上限              ║\n");
    printf("  ║  7. 策略A: 负担均匀编排              ║\n");
    printf("  ║  8. 策略B: 集中前学期编排            ║\n");
    printf("  ║  9. 保存数据到文件                   ║\n");
    printf("  ║  0. 退出系统                         ║\n");
    printf("  ╚══════════════════════════════════════╝\n");
    printf("  请选择操作: ");
}

/**
 * @brief 修改学期参数（学期总数和学分上限）
 *
 * 支持单独修改某一项，直接回车跳过表示保持原值。
 * 修改后立即生效，下次排课将使用新参数。
 */
static void modify_params(void)
{
    char buf[MAX_LINE_LEN];
    print_title("修改学期参数");
    printf("  当前学期总数: %d\n", semester_total);
    printf("  当前学分上限: %d\n", credit_limit);

    /* 修改学期总数 */
    printf("  新的学期总数(回车跳过): ");
    read_line(buf, sizeof(buf));
    if (strlen(buf) > 0) {
        int v = atoi(buf);
        if (v > 0 && v <= MAX_SEMESTERS) semester_total = v;
        else printf("  ? 无效值，保持原值\n");
    }

    /* 修改学分上限 */
    printf("  新的学分上限(回车跳过): ");
    read_line(buf, sizeof(buf));
    if (strlen(buf) > 0) {
        int v = atoi(buf);
        if (v > 0) credit_limit = v;
        else printf("  ? 无效值，保持原值\n");
    }
    printf("  ? 参数已更新: 学期=%d, 学分上限=%d\n", semester_total, credit_limit);
}

/**
 * @brief 程序主入口
 *
 * 整体执行流程：
 *   1. 显示欢迎信息
 *   2. 用户登录验证（3 次机会）
 *   3. 尝试从文件恢复历史数据（文件不存在则跳过）
 *   4. 进入主菜单循环，根据用户选择分发到各功能模块
 *   5. 输入 '0' 退出程序
 *
 * @return  正常退出返回 0
 */
int main(void)
{
    char buf[MAX_LINE_LEN];
    Schedule sch;

    /*--- 欢迎信息 ---*/
    printf("\n");
    print_line();
    printf("    欢迎使用 教学计划编制系统\n");
    print_line();

    /*--- 登录验证 ---*/
    if (!login()) return 1;

    /*--- 尝试从文件恢复历史数据 ---*/
    load_data();

    /*--- 主菜单循环 ---*/
    while (1) {
        show_menu();
        read_line(buf, sizeof(buf));

        switch (buf[0]) {
        case '1':
            init_test_data();
            printf("  ? 已加载12门课程测试数据\n");
            break;
        case '2':
            show_courses();
            break;
        case '3':
            add_course();
            break;
        case '4':
            delete_course();
            break;
        case '5':
            set_prereq();
            break;
        case '6':
            modify_params();
            break;
        case '7':
            /* 策略 A：各学期负担均匀 */
            if (course_count == 0) { printf("  请先加载课程数据!\n"); break; }
            if (strategy_uniform(&sch)) {
                display_schedule(&sch, "策略A: 各学期负担尽量均匀");
                save_schedule(&sch, "策略A: 各学期负担尽量均匀", "plan_uniform.txt");
            } else {
                printf("  ? 无法生成教学计划(可能存在循环先修或学分超限)!\n");
            }
            break;
        case '8':
            /* 策略 B：课程集中在前几个学期 */
            if (course_count == 0) { printf("  请先加载课程数据!\n"); break; }
            if (strategy_concentrated(&sch)) {
                display_schedule(&sch, "策略B: 课程集中在前几个学期");
                save_schedule(&sch, "策略B: 课程集中在前几个学期", "plan_concentrated.txt");
            } else {
                printf("  ? 无法生成教学计划(可能存在循环先修或学分超限)!\n");
            }
            break;
        case '9':
            save_data();
            break;
        case '0':
            printf("  感谢使用，再见!\n");
            return 0;
        default:
            printf("  无效选择，请重新输入\n");
        }
    }
    return 0;
}
