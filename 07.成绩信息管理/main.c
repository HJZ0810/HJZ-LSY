/**
 * ╔══════════════════════════════════════════════════════════════════════════╗
 * ║                                                                        ║
 * ║               成 绩 信 息 管 理 系 统  (Grade Management System)        ║
 * ║                                                                        ║
 * ╠══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                        ║
 * ║  课程名称：数据结构课程设计                                             ║
 * ║  学    生：惠俊卓                                                       ║
 * ║  学    号：424123888888                                                 ║
 * ║  班    级：华信竞赛队A部                                                ║
 * ║  审    核：HuiJunzhuo                                                   ║
 * ║  学年学期：2025-2026学年第二学期算法复习                                 ║
 * ║  编译标准：C99                                                          ║
 * ║                                                                        ║
 * ╠══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                        ║
 * ║  功能概述：                                                            ║
 * ║    1. 学生信息的增删改查（学号、姓名、课程、成绩、班级）                  ║
 * ║    2. 按各门课程成绩排序并生成文件                                      ║
 * ║    3. 计算每人平均成绩，按平均成绩排序并生成文件                          ║
 * ║    4. 各门课程的统计分析（平均、最高、最低、不及格、分段）                 ║
 * ║    5. 按姓名或学号查询（支持重名）                                      ║
 * ║    6. 数据持久化存储到二进制文件                                        ║
 * ║                                                                        ║
 * ╠══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                        ║
 * ║  核心数据结构：                                                        ║
 * ║    CourseScore  — 课程-成绩对，存储单门课程的名称和分数                   ║
 * ║    Student      — 学生节点，包含学号/姓名/班级/课程数组/链表指针          ║
 * ║    全局课程表    — g_course_names[] 维护所有已注册课程的统一名称          ║
 * ║    学生链表      — g_head 为头指针，单链表按插入顺序串联                  ║
 * ║                                                                        ║
 * ╠══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                        ║
 * ║  设计思路：                                                            ║
 * ║    - 采用带头指针的单链表存储学生数据，天然支持动态增删                   ║
 * ║    - 课程名称采用全局注册表机制，避免字符串冗余存储                       ║
 * ║    - 排序时将链表转为指针数组，利用选择排序完成（教学场景足够）            ║
 * ║    - 文件 I/O 使用二进制格式，读写效率高且结构对齐                        ║
 * ║    - 支持两种运行模式：正常模式（文件加载）和测试模式（内置数据）          ║
 * ║                                                                        ║
 * ╚══════════════════════════════════════════════════════════════════════════╝
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ======================== 常量与宏定义 ========================
 *
 * 以下宏定义了系统运行时的各项上限和文件路径。
 * 设计原则：
 *   - 所有缓冲区长度宏均包含 '\0' 终止符的空间
 *   - MAX_STUDENTS 决定了链表到数组转换时的栈上数组大小
 *   - 文件名使用相对路径，生成在程序运行目录下
 * ============================================================ */

#define MAX_ID_LEN      20      /* 学号最大长度（含 '\0'） */
#define MAX_NAME_LEN    30      /* 姓名最大长度（含 '\0'） */
#define MAX_CLASS_LEN   30      /* 班级最大长度（含 '\0'） */
#define MAX_COURSES     10      /* 每个学生最多选修课程数 */
#define MAX_COURSE_NAME 30      /* 课程名称最大长度（含 '\0'） */
#define MAX_STUDENTS    200     /* 系统最大学生容量 */
#define DATA_FILE       "students.dat"       /* 数据持久化文件（二进制） */
#define SORT_BY_COURSE  "sort_by_course.txt"  /* 按课程排序输出文件 */
#define SORT_BY_AVG     "sort_by_avg.txt"     /* 按平均分排序输出文件 */
#define STATS_FILE      "course_stats.txt"    /* 课程统计分析输出文件 */

/* ======================== 数据结构定义 ======================== */

/**
 * struct CourseScore — 课程成绩结构体
 *
 * 表示一个学生某一门课程的成绩记录。
 * 采用"课程名 + 分数"的组合方式，而非课程索引 + 分数，
 * 原因是不同学生可能选修不同课程集合，直接存储名称更直观。
 *
 * 字段说明：
 *   course_name — 课程名称字符串，长度不超过 MAX_COURSE_NAME
 *   score       — 该课程的成绩，取值范围 [0.0, 100.0]
 */
typedef struct {
    char course_name[MAX_COURSE_NAME];  /* 课程名称 */
    float score;                         /* 成绩（0-100） */
} CourseScore;

/**
 * struct Student — 学生信息结构体（链表节点）
 *
 * 每个节点存储一名学生的完整信息，通过 next 指针串联成单链表。
 *
 * 设计选择：
 *   - 使用链表而非数组，因为增删操作频繁（插入/删除学生），
 *     链表的 O(1) 插入（头插法）和 O(1) 删除（已知前驱）更高效
 *   - 课程成绩使用固定大小数组而非动态分配，简化内存管理，
 *     且 MAX_COURSES (10) 对于课程设计场景完全足够
 *
 * 字段说明：
 *   id           — 学号，作为学生的唯一标识符
 *   name         — 学生姓名（允许重名，查询时会显示所有匹配结果）
 *   class_name   — 所属班级名称
 *   course_count — 该学生实际选修的课程数量（<= MAX_COURSES）
 *   courses      — 课程成绩数组，前 course_count 个元素有效
 *   next         — 链表指针，指向下一个学生节点
 */
typedef struct Student {
    char id[MAX_ID_LEN];                /* 学号（唯一标识） */
    char name[MAX_NAME_LEN];            /* 姓名 */
    char class_name[MAX_CLASS_LEN];     /* 班级 */
    int course_count;                    /* 课程数量 */
    CourseScore courses[MAX_COURSES];   /* 课程成绩数组 */
    struct Student *next;               /* 链表指针 */
} Student;

/* ======================== 全局变量 ======================== */

/*
 * g_head — 学生链表的头指针
 *   整个系统的所有学生数据通过此指针串联。
 *   空链表时 g_head == NULL。
 *
 * g_student_count — 当前学生总数
 *   与链表实际节点数保持同步，用于快速判断是否达到上限。
 */
static Student *g_head = NULL;
static int g_student_count = 0;

/*
 * g_course_names — 全局课程名称注册表
 *   维护系统中所有已出现过的课程名称，每个名称唯一。
 *   排序和统计功能依赖此表来遍历所有课程。
 *
 * g_course_count — 已注册课程数量
 *   新增课程时通过 register_course() 自动注册。
 */
static char g_course_names[MAX_COURSES][MAX_COURSE_NAME];
static int g_course_count = 0;

/* ======================== 工具函数 ======================== */

/**
 * clear_input_buffer - 清空标准输入缓冲区
 *
 * 功能：消费掉 stdin 中当前行的剩余字符，直到遇到换行符或 EOF。
 *       这是处理 scanf() 残留数据的标准做法，防止后续 fgets/safe_gets
 *       读到意外的残留字符。
 *
 * 使用场景：
 *   - 每次 scanf() 之后调用，确保输入流干净
 *   - 用户输入非法数据时，跳过整行无效输入
 */
static void clear_input_buffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

/**
 * safe_gets - 安全地读取一行用户输入
 *
 * 功能：从 stdin 读取最多 size-1 个字符，并去除末尾的换行符。
 *       相比 gets()（已被 C11 废弃）和裸 fgets()，本函数：
 *         1. 自动去除 '\n'，避免字符串比较时的陷阱
 *         2. 当输入超出缓冲区时，自动清空剩余字符，防止"跨行读取"
 *
 * @param buf   目标缓冲区，必须至少有 size 字节
 * @param size  缓冲区总大小（含 '\0' 空间），建议使用 sizeof(buf)
 *
 * 注意：如果 fgets 返回 NULL（如遇到 EOF），buf 内容不确定。
 */
static void safe_gets(char *buf, int size)
{
    if (fgets(buf, size, stdin) != NULL) {
        int len = (int)strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            /* 正常情况：读到了完整的一行，去掉换行符 */
            buf[len - 1] = '\0';
        } else {
            /* 输入超长：缓冲区已满但没有 '\n'，说明还有残留字符 */
            clear_input_buffer();
        }
    }
}

/**
 * print_line - 打印一条视觉分隔线
 * 用于在控制台输出中分隔不同内容区块，提升可读性。
 */
static void print_line(void)
{
    printf("────────────────────────────────────────────────────────────\n");
}

/**
 * print_title - 打印带装饰的功能标题栏
 *
 * @param title  标题文字，如 "添加学生信息"
 *
 * 输出格式：
 *   ──────────────────────
 *     ★ 标题文字
 *   ──────────────────────
 */
static void print_title(const char *title)
{
    printf("\n");
    print_line();
    printf("  ★ %s\n", title);
    print_line();
}

/* ======================== 课程注册管理 ======================== */

/**
 * find_course_index - 在全局课程注册表中查找课程
 *
 * 功能：线性扫描 g_course_names[]，返回匹配的课程索引。
 *       由于课程数量上限仅为 MAX_COURSES (10)，线性查找完全够用。
 *
 * @param course_name  要查找的课程名称
 * @return 匹配的课程索引（0 起始），未找到返回 -1
 *
 * 时间复杂度：O(k)，k = g_course_count（最多 10）
 */
static int find_course_index(const char *course_name)
{
    int i;
    for (i = 0; i < g_course_count; i++) {
        if (strcmp(g_course_names[i], course_name) == 0) {
            return i;
        }
    }
    return -1;
}

/**
 * register_course - 注册新课程到全局课程表
 *
 * 功能：如果课程已存在，直接返回其索引；否则追加到注册表末尾。
 *       这是"课程名称去重"的核心机制，确保全局课程表无重复。
 *
 * @param course_name  要注册的课程名称
 * @return 课程索引（成功），-1（课程数已满）
 *
 * 设计说明：
 *   采用"先查后插"策略。虽然存在 TOCTOU 理论风险，
 *   但本系统是单线程程序，不存在并发竞争问题。
 */
static int register_course(const char *course_name)
{
    int idx = find_course_index(course_name);
    if (idx >= 0) {
        return idx;  /* 课程已存在，直接返回索引 */
    }
    if (g_course_count >= MAX_COURSES) {
        return -1;   /* 课程注册表已满 */
    }
    /* 安全拷贝课程名到注册表 */
    strncpy(g_course_names[g_course_count], course_name, MAX_COURSE_NAME - 1);
    g_course_names[g_course_count][MAX_COURSE_NAME - 1] = '\0';
    g_course_count++;
    return g_course_count - 1;
}

/* ======================== 链表操作函数 ======================== */

/**
 * find_student_by_id - 按学号查找学生节点
 *
 * 功能：遍历学生链表，返回第一个学号匹配的节点。
 *       学号是学生的唯一标识，因此最多返回一个结果。
 *
 * @param id  要查找的学号字符串
 * @return 匹配的学生节点指针，未找到返回 NULL
 *
 * 时间复杂度：O(n)，n = g_student_count
 * 使用场景：修改、删除、查询操作前的定位
 */
static Student *find_student_by_id(const char *id)
{
    Student *p = g_head;
    while (p != NULL) {
        if (strcmp(p->id, id) == 0) {
            return p;
        }
        p = p->next;
    }
    return NULL;
}

/**
 * create_student - 创建一个新的学生节点
 *
 * 功能：分配内存并初始化学生的基本信息（学号、姓名、班级）。
 *       课程数据留空，由调用方后续填充。
 *       next 指针初始化为 NULL。
 *
 * @param id          学号字符串
 * @param name        姓名字符串
 * @param class_name  班级字符串
 * @return 新节点指针，内存分配失败返回 NULL
 *
 * 注意：所有字符串拷贝均使用 strncpy + 手动终止，防止缓冲区溢出。
 */
static Student *create_student(const char *id, const char *name,
                                const char *class_name)
{
    Student *s = (Student *)malloc(sizeof(Student));
    if (s == NULL) {
        printf("  [X] 内存分配失败！\n");
        return NULL;
    }
    strncpy(s->id, id, MAX_ID_LEN - 1);
    s->id[MAX_ID_LEN - 1] = '\0';
    strncpy(s->name, name, MAX_NAME_LEN - 1);
    s->name[MAX_NAME_LEN - 1] = '\0';
    strncpy(s->class_name, class_name, MAX_CLASS_LEN - 1);
    s->class_name[MAX_CLASS_LEN - 1] = '\0';
    s->course_count = 0;
    s->next = NULL;
    return s;
}

/**
 * free_all_students - 释放整个学生链表的内存
 *
 * 功能：遍历链表，逐个 free 每个节点，最后将头指针置 NULL、计数归零。
 *       用于程序退出前或重新加载数据前的清理。
 *
 * 时间复杂度：O(n)
 * 空间复杂度：O(1)（仅使用一个临时指针）
 */
static void free_all_students(void)
{
    Student *p = g_head;
    while (p != NULL) {
        Student *tmp = p;
        p = p->next;
        free(tmp);
    }
    g_head = NULL;
    g_student_count = 0;
}

/**
 * calc_average - 计算某学生的平均成绩
 *
 * 功能：遍历学生的课程数组，求所有课程成绩的算术平均值。
 *       如果学生没有选修任何课程，返回 0.0 避免除零错误。
 *
 * @param s  学生节点指针
 * @return 平均成绩（浮点数），无课程时返回 0.0
 *
 * 时间复杂度：O(k)，k = s->course_count
 */
static float calc_average(const Student *s)
{
    float sum = 0.0f;
    int i;
    if (s->course_count == 0) {
        return 0.0f;
    }
    for (i = 0; i < s->course_count; i++) {
        sum += s->courses[i].score;
    }
    return sum / (float)s->course_count;
}

/* ======================== 功能1：添加学生 ======================== */

/**
 * add_student - 添加一名新学生到系统
 *
 * 功能：通过交互式输入收集学生信息（学号、姓名、班级、课程成绩），
 *       验证数据合法性后，创建节点并插入链表尾部。
 *
 * 完整流程：
 *   1. 检查系统容量是否已满
 *   2. 输入学号，检查是否与已有学生重复
 *   3. 输入姓名、班级（均不允许为空）
 *   4. 输入课程数量（1 ~ MAX_COURSES）
 *   5. 逐门输入课程名称和成绩（0-100），自动注册到全局课程表
 *   6. 至少需要一门有效课程，否则取消添加
 *   7. 插入链表尾部，更新学生计数
 *
 * 输入验证：
 *   - 所有字符串字段不允许为空
 *   - 学号不允许重复
 *   - 成绩必须在 [0, 100] 范围内
 *   - 课程数量必须在 [1, MAX_COURSES] 范围内
 *   - 单门课程输入失败时跳过该课程（而非取消全部）
 */
static void add_student(void)
{
    char id[MAX_ID_LEN];
    char name[MAX_NAME_LEN];
    char class_name[MAX_CLASS_LEN];
    int course_count;
    Student *new_node;
    int i;

    print_title("添加学生信息");

    /*--- 容量检查 ---*/
    if (g_student_count >= MAX_STUDENTS) {
        printf("  [X] 学生数量已达上限（%d人），无法添加！\n", MAX_STUDENTS);
        return;
    }

    /*--- 输入学号并检查唯一性 ---*/
    printf("  请输入学号：");
    safe_gets(id, MAX_ID_LEN);
    if (strlen(id) == 0) {
        printf("  [X] 学号不能为空！\n");
        return;
    }
    if (find_student_by_id(id) != NULL) {
        printf("  [X] 学号 [%s] 已存在，不能重复添加！\n", id);
        return;
    }

    /*--- 输入基本信息 ---*/
    printf("  请输入姓名：");
    safe_gets(name, MAX_NAME_LEN);
    if (strlen(name) == 0) {
        printf("  [X] 姓名不能为空！\n");
        return;
    }
    printf("  请输入班级（华信竞赛队A部）：");
    safe_gets(class_name, MAX_CLASS_LEN);
    if (strlen(class_name) == 0) {
        printf("  [X] 班级不能为空！\n");
        return;
    }

    /*--- 输入课程数量 ---*/
    printf("  请输入课程数量（1-%d）：", MAX_COURSES);
    if (scanf("%d", &course_count) != 1 || course_count < 1 ||
        course_count > MAX_COURSES) {
        printf("  [X] 课程数量无效！\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    /*--- 创建学生节点（此时仅有基本信息，课程为空） ---*/
    new_node = create_student(id, name, class_name);
    if (new_node == NULL) {
        return;
    }

    /*--- 逐门输入课程和成绩 ---*/
    /*
     * 设计决策：单门课程输入失败时（如成绩超范围），
     * 选择"跳过该课程继续"而非"取消全部"，因为用户可能手误，
     * 不应因此丢失其他已成功输入的课程。
     */
    for (i = 0; i < course_count; i++) {
        char course_name[MAX_COURSE_NAME];
        float score;

        printf("  ── 第 %d 门课程 ──\n", i + 1);
        printf("  课程名称：");
        safe_gets(course_name, MAX_COURSE_NAME);
        if (strlen(course_name) == 0) {
            printf("  [X] 课程名称不能为空，跳过该课程。\n");
            continue;
        }

        printf("  成绩（0-100）：");
        if (scanf("%f", &score) != 1 || score < 0.0f || score > 100.0f) {
            printf("  [X] 成绩无效（须在0-100之间），跳过该课程。\n");
            clear_input_buffer();
            continue;
        }
        clear_input_buffer();

        /* 注册课程到全局课程表（如果尚未注册） */
        register_course(course_name);

        /* 将课程成绩保存到学生节点 */
        strncpy(new_node->courses[new_node->course_count].course_name,
                course_name, MAX_COURSE_NAME - 1);
        new_node->courses[new_node->course_count].course_name[MAX_COURSE_NAME - 1] = '\0';
        new_node->courses[new_node->course_count].score = score;
        new_node->course_count++;
    }

    /*--- 至少需要一门有效课程 ---*/
    if (new_node->course_count == 0) {
        printf("  [X] 至少需要一门有效课程，添加取消。\n");
        free(new_node);
        return;
    }

    /*--- 插入链表尾部 ---*/
    /*
     * 采用尾插法，保证链表顺序与添加顺序一致，
     * 这样"显示所有学生"时按添加时间排列，更符合直觉。
     * 时间复杂度：O(n)，需要遍历到链表末尾。
     * 如需优化可维护一个尾指针，但 n <= 200 时差异可忽略。
     */
    if (g_head == NULL) {
        g_head = new_node;
    } else {
        Student *tail = g_head;
        while (tail->next != NULL) {
            tail = tail->next;
        }
        tail->next = new_node;
    }
    g_student_count++;

    printf("\n  [√] 学生 [%s - %s] 添加成功！（共%d门课程）\n",
           id, name, new_node->course_count);
}

/* ======================== 功能2：删除学生 ======================== */

/**
 * delete_student - 根据学号删除学生
 *
 * 功能：按学号定位学生节点，显示其信息并要求二次确认后删除。
 *       删除操作需要同时处理两种情况：
 *         - 删除头节点：直接移动 g_head
 *         - 删除中间/尾节点：修改前驱节点的 next 指针
 *
 * 安全设计：
 *   - 删除前显示学生信息，防止误删
 *   - 要求输入 'y'/'Y' 确认，输入其他任何字符则取消
 *
 * 时间复杂度：O(n)
 */
static void delete_student(void)
{
    char id[MAX_ID_LEN];
    Student *p, *prev;

    print_title("删除学生信息");

    printf("  请输入要删除的学号：");
    safe_gets(id, MAX_ID_LEN);

    /*--- 遍历查找目标节点，同时维护前驱指针 ---*/
    prev = NULL;
    p = g_head;
    while (p != NULL) {
        if (strcmp(p->id, id) == 0) {
            /* 找到目标，显示信息并请求确认 */
            printf("\n  找到学生：%s（%s），班级：%s\n", p->name, p->id, p->class_name);
            printf("  确认删除？(y/n): ");
            char confirm[4];
            safe_gets(confirm, 4);
            if (confirm[0] == 'y' || confirm[0] == 'Y') {
                /*--- 执行删除：区分头节点和非头节点 ---*/
                if (prev == NULL) {
                    g_head = p->next;       /* 删除的是头节点 */
                } else {
                    prev->next = p->next;   /* 跳过当前节点 */
                }
                free(p);
                g_student_count--;
                printf("  [√] 删除成功！\n");
            } else {
                printf("  [i]  已取消删除。\n");
            }
            return;
        }
        prev = p;
        p = p->next;
    }

    printf("  [X] 未找到学号为 [%s] 的学生。\n", id);
}

/* ======================== 功能3：修改学生信息 ======================== */

/**
 * modify_student - 修改已有学生的信息
 *
 * 功能：按学号定位学生后，提供四种修改选项：
 *   1. 修改姓名
 *   2. 修改班级
 *   3. 修改某门课程的成绩
 *   4. 添加新课程（如果课程数未达上限）
 *
 * 设计说明：
 *   - 学号不可修改（作为唯一标识符，修改学号等同于删除+重新添加）
 *   - 不支持删除已有课程（功能过于复杂且使用频率低）
 *   - 添加新课程时自动注册到全局课程表
 *   - 修改课程成绩前会显示当前值，方便用户确认
 */
static void modify_student(void)
{
    char id[MAX_ID_LEN];
    Student *p;
    int choice, i;

    print_title("修改学生信息");

    printf("  请输入要修改的学号：");
    safe_gets(id, MAX_ID_LEN);

    /*--- 定位学生节点 ---*/
    p = find_student_by_id(id);
    if (p == NULL) {
        printf("  [X] 未找到学号为 [%s] 的学生。\n", id);
        return;
    }

    /*--- 显示当前完整信息 ---*/
    printf("\n  当前信息：\n");
    printf("  学号：%s  姓名：%s  班级：%s\n", p->id, p->name, p->class_name);
    printf("  课程信息：\n");
    for (i = 0; i < p->course_count; i++) {
        printf("    %d. %s: %.1f\n", i + 1,
               p->courses[i].course_name, p->courses[i].score);
    }

    /*--- 修改选项菜单 ---*/
    printf("\n  修改选项：\n");
    printf("  1. 修改姓名\n");
    printf("  2. 修改班级\n");
    printf("  3. 修改某门课程成绩\n");
    printf("  4. 添加新课程\n");
    printf("  0. 取消\n");
    printf("  请选择：");

    if (scanf("%d", &choice) != 1) {
        printf("  [X] 输入无效！\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    switch (choice) {
    case 1: {
        /*--- 修改姓名 ---*/
        char new_name[MAX_NAME_LEN];
        printf("  新姓名：");
        safe_gets(new_name, MAX_NAME_LEN);
        if (strlen(new_name) == 0) {
            printf("  [X] 姓名不能为空！\n");
            return;
        }
        strncpy(p->name, new_name, MAX_NAME_LEN - 1);
        p->name[MAX_NAME_LEN - 1] = '\0';
        printf("  [√] 姓名已更新为：%s\n", p->name);
        break;
    }
    case 2: {
        /*--- 修改班级 ---*/
        char new_class[MAX_CLASS_LEN];
        printf("  新班级（华信竞赛队A部）：");
        safe_gets(new_class, MAX_CLASS_LEN);
        if (strlen(new_class) == 0) {
            printf("  [X] 班级不能为空！\n");
            return;
        }
        strncpy(p->class_name, new_class, MAX_CLASS_LEN - 1);
        p->class_name[MAX_CLASS_LEN - 1] = '\0';
        printf("  [√] 班级已更新为：%s\n", p->class_name);
        break;
    }
    case 3: {
        /*--- 修改某门课程成绩 ---*/
        int idx;
        float new_score;
        printf("  要修改第几门课程（1-%d）：", p->course_count);
        if (scanf("%d", &idx) != 1 || idx < 1 || idx > p->course_count) {
            printf("  [X] 课程编号无效！\n");
            clear_input_buffer();
            return;
        }
        clear_input_buffer();
        printf("  当前：%s = %.1f\n", p->courses[idx - 1].course_name,
               p->courses[idx - 1].score);
        printf("  新成绩（0-100）：");
        if (scanf("%f", &new_score) != 1 || new_score < 0.0f || new_score > 100.0f) {
            printf("  [X] 成绩无效！\n");
            clear_input_buffer();
            return;
        }
        clear_input_buffer();
        p->courses[idx - 1].score = new_score;
        printf("  [√] [%s] 成绩已更新为 %.1f\n",
               p->courses[idx - 1].course_name, new_score);
        break;
    }
    case 4: {
        /*--- 添加新课程 ---*/
        char cname[MAX_COURSE_NAME];
        float sc;
        if (p->course_count >= MAX_COURSES) {
            printf("  [X] 课程数量已达上限（%d）！\n", MAX_COURSES);
            return;
        }
        printf("  新课程名称：");
        safe_gets(cname, MAX_COURSE_NAME);
        if (strlen(cname) == 0) {
            printf("  [X] 课程名不能为空！\n");
            return;
        }
        /* 检查该学生是否已有此课程（防止重复） */
        for (i = 0; i < p->course_count; i++) {
            if (strcmp(p->courses[i].course_name, cname) == 0) {
                printf("  [X] 该学生已有 [%s] 课程！\n", cname);
                return;
            }
        }
        printf("  成绩（0-100）：");
        if (scanf("%f", &sc) != 1 || sc < 0.0f || sc > 100.0f) {
            printf("  [X] 成绩无效！\n");
            clear_input_buffer();
            return;
        }
        clear_input_buffer();
        /* 注册新课程到全局课程表 */
        register_course(cname);
        /* 追加到该学生的课程数组末尾 */
        strncpy(p->courses[p->course_count].course_name, cname,
                MAX_COURSE_NAME - 1);
        p->courses[p->course_count].course_name[MAX_COURSE_NAME - 1] = '\0';
        p->courses[p->course_count].score = sc;
        p->course_count++;
        printf("  [√] 课程 [%s] 已添加，成绩 %.1f\n", cname, sc);
        break;
    }
    case 0:
        printf("  [i]  已取消修改。\n");
        break;
    default:
        printf("  [X] 无效选项！\n");
        break;
    }
}

/* ======================== 功能4：查询学生 ======================== */

/**
 * print_student_detail - 以精美卡片格式打印单个学生的完整信息
 *
 * 功能：使用 Unicode 框线字符绘制一个"信息卡片"，展示：
 *       学号、姓名、班级、课程数、各科成绩、平均分
 *
 * @param s  要打印的学生节点指针
 *
 * 输出示例：
 *   ┌──────────────────────────────────────────────┐
 *   │ 学号：424123888888                                │
 *   │ 姓名：张三                                   │
 *   │ ...                                          │
 *   └──────────────────────────────────────────────┘
 */
static void print_student_detail(const Student *s)
{
    int i;
    float avg = calc_average(s);
    printf("  ┌──────────────────────────────────────────────┐\n");
    printf("  │ 学号：%-20s                  │\n", s->id);
    printf("  │ 姓名：%-20s                  │\n", s->name);
    printf("  │ 班级：%-20s                  │\n", s->class_name);
    printf("  │ 课程数：%-18d                  │\n", s->course_count);
    printf("  ├──────────────────────────────────────────────┤\n");
    for (i = 0; i < s->course_count; i++) {
        printf("  │   %-15s  %6.1f                    │\n",
               s->courses[i].course_name, s->courses[i].score);
    }
    printf("  ├──────────────────────────────────────────────┤\n");
    printf("  │ 平均分：%-18.2f                │\n", avg);
    printf("  └──────────────────────────────────────────────┘\n");
}

/**
 * query_by_id - 按学号精确查询
 *
 * 功能：学号是唯一标识符，因此查询结果最多一个。
 *       找到后直接调用 print_student_detail 展示。
 */
static void query_by_id(void)
{
    char id[MAX_ID_LEN];
    Student *p;

    print_title("按学号查询");
    printf("  请输入学号：");
    safe_gets(id, MAX_ID_LEN);

    p = find_student_by_id(id);
    if (p == NULL) {
        printf("  [X] 未找到学号为 [%s] 的学生。\n", id);
        return;
    }
    printf("\n  查询结果：\n");
    print_student_detail(p);
}

/**
 * query_by_name - 按姓名查询（支持重名）
 *
 * 功能：姓名不保证唯一，因此需要遍历整个链表，
 *       找出所有匹配的学生并逐一展示。
 *       最后显示匹配总数，方便用户判断是否需要进一步筛选。
 *
 * 设计决策：
 *   采用精确匹配（strcmp）而非模糊匹配（strstr），
 *   因为学生信息系统中姓名查询通常是精确查找特定人。
 */
static void query_by_name(void)
{
    char name[MAX_NAME_LEN];
    Student *p;
    int found = 0;

    print_title("按姓名查询");
    printf("  请输入姓名：");
    safe_gets(name, MAX_NAME_LEN);

    p = g_head;
    while (p != NULL) {
        if (strcmp(p->name, name) == 0) {
            printf("\n  第 %d 个匹配结果：\n", found + 1);
            print_student_detail(p);
            found++;
        }
        p = p->next;
    }

    if (found == 0) {
        printf("  [X] 未找到姓名为 [%s] 的学生。\n", name);
    } else {
        printf("\n  [i]  共找到 %d 个同名学生。\n", found);
    }
}

/**
 * query_student - 查询功能的子菜单入口
 *
 * 提供两种查询方式：
 *   1. 按学号查询（精确，唯一）
 *   2. 按姓名查询（精确，可能多个）
 */
static void query_student(void)
{
    int choice;

    print_title("查询学生信息");
    printf("  1. 按学号查询\n");
    printf("  2. 按姓名查询（支持重名）\n");
    printf("  0. 返回\n");
    printf("  请选择：");

    if (scanf("%d", &choice) != 1) {
        printf("  [X] 输入无效！\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    switch (choice) {
    case 1: query_by_id();    break;
    case 2: query_by_name();  break;
    case 0: break;
    default: printf("  [X] 无效选项！\n"); break;
    }
}

/* ======================== 功能5：显示所有学生 ======================== */

/**
 * display_all - 以表格形式显示所有学生的简要信息
 *
 * 功能：遍历整个链表，以对齐的表格格式输出：
 *       序号、学号、姓名、班级、平均分
 *       末尾显示总人数。
 *
 * 设计说明：
 *   表头使用中文标题，列宽经过计算保证对齐。
 *   平均分保留两位小数，便于横向比较。
 */
static void display_all(void)
{
    Student *p;
    int idx = 0;

    print_title("所有学生信息列表");

    if (g_head == NULL) {
        printf("  [i]  当前没有学生记录。\n");
        return;
    }

    printf("  %-4s %-15s %-10s %-15s %6s\n",
           "序号", "学号", "姓名", "班级", "平均分");
    print_line();

    p = g_head;
    while (p != NULL) {
        float avg = calc_average(p);
        printf("  %-4d %-15s %-10s %-15s %6.2f\n",
               ++idx, p->id, p->name, p->class_name, avg);
        p = p->next;
    }

    print_line();
    printf("  共 %d 名学生\n", idx);
}

/* ======================== 功能6：按课程成绩排序 ======================== */

/**
 * list_to_array - 将链表转换为指针数组
 *
 * 功能：遍历链表，将每个节点的指针存入数组。
 *       排序算法需要随机访问，而链表只支持顺序访问，
 *       因此先转换为数组再排序是经典做法。
 *
 * @param arr  目标指针数组，调用方需保证足够大（>= MAX_STUDENTS）
 * @return 实际存入的学生数量
 *
 * 时间复杂度：O(n)
 * 空间复杂度：O(n)（指针数组本身，栈上分配）
 */
static int list_to_array(Student **arr)
{
    int n = 0;
    Student *p = g_head;
    while (p != NULL && n < MAX_STUDENTS) {
        arr[n++] = p;
        p = p->next;
    }
    return n;
}

/**
 * sort_by_course - 按某门课程成绩进行选择排序（降序）
 *
 * 算法：选择排序（Selection Sort）
 *   每轮从未排序部分选出成绩最高的元素，放到已排序部分末尾。
 *
 * 为什么选择选择排序而非更快的排序算法：
 *   1. 教学场景下，n <= 200，O(n2) 的性能完全可接受
 *   2. 选择排序实现简单、易于理解和调试
 *   3. 选择排序是原地排序，不需要额外空间
 *   4. 交换次数少（最多 n-1 次），在链表转数组场景下开销低
 *
 * @param arr         学生指针数组
 * @param n           数组长度
 * @param course_idx  课程在全局课程表中的索引
 *
 * 时间复杂度：O(n2)
 * 空间复杂度：O(1)
 *
 * 注意：成绩查找需要遍历学生的课程数组，因为不同学生可能
 *       选修不同课程，某学生可能没有选修目标课程（成绩记为 -1）。
 */
static void sort_by_course(Student **arr, int n, int course_idx)
{
    int i, j, max_idx;
    for (i = 0; i < n - 1; i++) {
        max_idx = i;
        for (j = i + 1; j < n; j++) {
            /* 在学生 j 的课程列表中查找目标课程的成绩 */
            float score_j = -1.0f, score_max = -1.0f;
            int k;
            for (k = 0; k < arr[j]->course_count; k++) {
                if (strcmp(arr[j]->courses[k].course_name,
                           g_course_names[course_idx]) == 0) {
                    score_j = arr[j]->courses[k].score;
                    break;
                }
            }
            /* 在当前最大值学生中查找目标课程的成绩 */
            for (k = 0; k < arr[max_idx]->course_count; k++) {
                if (strcmp(arr[max_idx]->courses[k].course_name,
                           g_course_names[course_idx]) == 0) {
                    score_max = arr[max_idx]->courses[k].score;
                    break;
                }
            }
            if (score_j > score_max) {
                max_idx = j;
            }
        }
        /* 交换 arr[i] 和 arr[max_idx]（指针交换，开销极小） */
        if (max_idx != i) {
            Student *tmp = arr[i];
            arr[i] = arr[max_idx];
            arr[max_idx] = tmp;
        }
    }
}

/**
 * sort_by_course_output - 按各门课程成绩排序并输出到文件
 *
 * 功能：
 *   1. 将链表转为指针数组
 *   2. 对每一门已注册课程，按该课程成绩降序排序
 *   3. 结果同时输出到控制台和文件（sort_by_course.txt）
 *
 * 输出格式：
 *   文件包含所有课程的排名表，每个课程一个区块。
 *   控制台同步显示，方便用户即时查看。
 *
 * 注意：每次排序都会改变数组中指针的顺序，
 *       因此下一轮排序前数组已经是上一轮的排序结果，
 *       但因为每轮独立排序，这不影响正确性。
 */
static void sort_by_course_output(void)
{
    Student *arr[MAX_STUDENTS];
    int n, i, c;
    FILE *fp;

    print_title("按课程成绩排序");

    n = list_to_array(arr);
    if (n == 0) {
        printf("  [i]  没有学生记录可排序。\n");
        return;
    }

    if (g_course_count == 0) {
        printf("  [i]  没有课程信息。\n");
        return;
    }

    fp = fopen(SORT_BY_COURSE, "w");
    if (fp == NULL) {
        printf("  [X] 无法打开文件 %s 进行写入！\n", SORT_BY_COURSE);
        return;
    }

    /* 文件头部标题 */
    fprintf(fp, "═══════════════════════════════════════════════════════════\n");
    fprintf(fp, "          成绩信息管理系统 - 按课程成绩排序报告\n");
    fprintf(fp, "═══════════════════════════════════════════════════════════\n\n");

    /* 遍历每一门课程，分别排序并输出 */
    for (c = 0; c < g_course_count; c++) {
        sort_by_course(arr, n, c);

        fprintf(fp, "─── 课程：%s ───\n", g_course_names[c]);
        fprintf(fp, "%-4s %-15s %-10s %-15s %6s\n",
                "排名", "学号", "姓名", "班级", "成绩");
        fprintf(fp, "─────────────────────────────────────────────────────\n");

        printf("\n  ─── 课程：%s ───\n", g_course_names[c]);
        printf("  %-4s %-15s %-10s %-15s %6s\n",
               "排名", "学号", "姓名", "班级", "成绩");
        print_line();

        for (i = 0; i < n; i++) {
            float score = -1.0f;
            int k;
            /* 查找该学生是否选修了这门课程 */
            for (k = 0; k < arr[i]->course_count; k++) {
                if (strcmp(arr[i]->courses[k].course_name,
                           g_course_names[c]) == 0) {
                    score = arr[i]->courses[k].score;
                    break;
                }
            }
            /* 只输出选修了该课程的学生 */
            if (score >= 0.0f) {
                fprintf(fp, "%-4d %-15s %-10s %-15s %6.1f\n",
                        i + 1, arr[i]->id, arr[i]->name,
                        arr[i]->class_name, score);
                printf("  %-4d %-15s %-10s %-15s %6.1f\n",
                       i + 1, arr[i]->id, arr[i]->name,
                       arr[i]->class_name, score);
            }
        }
        fprintf(fp, "\n");
    }

    fclose(fp);
    printf("\n  [√] 排序结果已保存到文件：%s\n", SORT_BY_COURSE);
}

/* ======================== 功能7：按平均成绩排序 ======================== */

/**
 * sort_by_average - 按平均成绩进行选择排序（降序）
 *
 * 算法：选择排序
 *   与 sort_by_course 类似，但比较依据改为 calc_average() 的返回值。
 *   每次比较需要计算两个学生的平均分，增加了计算量，
 *   但 n <= 200 时影响可忽略。
 *
 * @param arr  学生指针数组
 * @param n    数组长度
 *
 * 时间复杂度：O(n2 × k)，k 为平均课程数（calc_average 内部循环）
 */
static void sort_by_average(Student **arr, int n)
{
    int i, j, max_idx;
    for (i = 0; i < n - 1; i++) {
        max_idx = i;
        for (j = i + 1; j < n; j++) {
            if (calc_average(arr[j]) > calc_average(arr[max_idx])) {
                max_idx = j;
            }
        }
        if (max_idx != i) {
            Student *tmp = arr[i];
            arr[i] = arr[max_idx];
            arr[max_idx] = tmp;
        }
    }
}

/**
 * sort_by_avg_output - 按平均成绩排序并输出到文件
 *
 * 功能：
 *   1. 将链表转为指针数组
 *   2. 按平均成绩降序排序
 *   3. 结果同时输出到控制台和文件（sort_by_avg.txt）
 *
 * 输出包含：排名、学号、姓名、班级、平均分、课程数
 * 课程数一列有助于理解平均分的计算基础。
 */
static void sort_by_avg_output(void)
{
    Student *arr[MAX_STUDENTS];
    int n, i;
    FILE *fp;

    print_title("按平均成绩排序");

    n = list_to_array(arr);
    if (n == 0) {
        printf("  [i]  没有学生记录可排序。\n");
        return;
    }

    sort_by_average(arr, n);

    fp = fopen(SORT_BY_AVG, "w");
    if (fp == NULL) {
        printf("  [X] 无法打开文件 %s 进行写入！\n", SORT_BY_AVG);
        return;
    }

    /* 文件头部 */
    fprintf(fp, "═══════════════════════════════════════════════════════════\n");
    fprintf(fp, "          成绩信息管理系统 - 按平均成绩排序报告\n");
    fprintf(fp, "═══════════════════════════════════════════════════════════\n\n");
    fprintf(fp, "%-4s %-15s %-10s %-15s %8s %8s\n",
            "排名", "学号", "姓名", "班级", "平均分", "课程数");
    fprintf(fp, "────────────────────────────────────────────────────────────\n");

    printf("\n  %-4s %-15s %-10s %-15s %8s %8s\n",
           "排名", "学号", "姓名", "班级", "平均分", "课程数");
    print_line();

    for (i = 0; i < n; i++) {
        float avg = calc_average(arr[i]);
        fprintf(fp, "%-4d %-15s %-10s %-15s %8.2f %8d\n",
                i + 1, arr[i]->id, arr[i]->name, arr[i]->class_name,
                avg, arr[i]->course_count);
        printf("  %-4d %-15s %-10s %-15s %8.2f %8d\n",
               i + 1, arr[i]->id, arr[i]->name, arr[i]->class_name,
               avg, arr[i]->course_count);
    }

    fclose(fp);
    printf("\n  [√] 排序结果已保存到文件：%s\n", SORT_BY_AVG);
}

/* ======================== 功能8：课程成绩统计分析 ======================== */

/**
 * get_student_course_score - 获取学生某门课程的成绩
 *
 * 功能：在学生的课程数组中查找指定课程，返回其成绩。
 *       用于统计分析时，判断学生是否选修了某门课程。
 *
 * @param s            学生节点指针
 * @param course_name  课程名称
 * @return 该课程的成绩，如果学生未选修此课程返回 -1.0
 *
 * 注意：使用 -1.0 作为"未选修"的哨兵值，
 *       因为合法成绩范围是 [0, 100]，不会与 -1.0 冲突。
 */
static float get_student_course_score(const Student *s, const char *course_name)
{
    int i;
    for (i = 0; i < s->course_count; i++) {
        if (strcmp(s->courses[i].course_name, course_name) == 0) {
            return s->courses[i].score;
        }
    }
    return -1.0f;
}

/**
 * analyze_course - 对某门课程进行完整的统计分析
 *
 * 统计指标：
 *   1. 选修人数
 *   2. 平均成绩
 *   3. 最高分、最低分
 *   4. 不及格人数（< 60）
 *   5. 分段统计：60-69、70-79、80-89、90+
 *
 * @param course_name  课程名称
 * @param fp           文件指针（可为 NULL，此时只输出到控制台）
 *
 * 设计说明：
 *   使用 seg[4] 数组存储四个分数段的人数。
 *   一次遍历即可完成所有统计，时间复杂度 O(n)。
 *   同时输出到控制台和文件，避免重复遍历。
 */
static void analyze_course(const char *course_name, FILE *fp)
{
    Student *p = g_head;
    float sum = 0.0f, max_score = -1.0f, min_score = 101.0f;
    int count = 0;
    int fail = 0;                    /* 不及格人数（< 60） */
    int seg[4] = {0, 0, 0, 0};      /* 分段：[60-69] [70-79] [80-89] [90+] */

    /*--- 遍历所有学生，收集该课程的统计数据 ---*/
    while (p != NULL) {
        float score = get_student_course_score(p, course_name);
        if (score >= 0.0f) {  /* 该学生选修了此课程 */
            sum += score;
            count++;
            if (score > max_score) max_score = score;
            if (score < min_score) min_score = score;
            if (score < 60.0f)      fail++;
            else if (score < 70.0f) seg[0]++;  /* 60-69 */
            else if (score < 80.0f) seg[1]++;  /* 70-79 */
            else if (score < 90.0f) seg[2]++;  /* 80-89 */
            else                    seg[3]++;  /* 90+ */
        }
        p = p->next;
    }

    if (count == 0) return;

    /*--- 控制台输出 ---*/
    printf("  ─── %s ───\n", course_name);
    printf("  选修人数：%-6d  平均成绩：%.2f\n", count, sum / (float)count);
    printf("  最高分：%-8.1f  最低分：%.1f\n", max_score, min_score);
    printf("  不及格（<60）：%d 人\n", fail);
    printf("  60-69 分：%d 人\n", seg[0]);
    printf("  70-79 分：%d 人\n", seg[1]);
    printf("  80-89 分：%d 人\n", seg[2]);
    printf("  90+   分：%d 人\n", seg[3]);
    print_line();

    /*--- 文件输出（如果 fp 有效） ---*/
    if (fp != NULL) {
        fprintf(fp, "─── %s ───\n", course_name);
        fprintf(fp, "选修人数：%-6d  平均成绩：%.2f\n", count, sum / (float)count);
        fprintf(fp, "最高分：%-8.1f  最低分：%.1f\n", max_score, min_score);
        fprintf(fp, "不及格（<60）：%d 人\n", fail);
        fprintf(fp, "60-69 分：%d 人\n", seg[0]);
        fprintf(fp, "70-79 分：%d 人\n", seg[1]);
        fprintf(fp, "80-89 分：%d 人\n", seg[2]);
        fprintf(fp, "90+   分：%d 人\n\n", seg[3]);
    }
}

/**
 * course_statistics - 课程统计分析的入口函数
 *
 * 功能：
 *   1. 检查是否有学生记录和课程信息
 *   2. 打开统计报告文件
 *   3. 遍历全局课程注册表，对每门课程调用 analyze_course()
 *   4. 结果同时输出到控制台和 course_stats.txt
 */
static void course_statistics(void)
{
    int c;
    FILE *fp;

    print_title("课程成绩统计分析");

    if (g_head == NULL) {
        printf("  [i]  没有学生记录可统计。\n");
        return;
    }
    if (g_course_count == 0) {
        printf("  [i]  没有课程信息。\n");
        return;
    }

    fp = fopen(STATS_FILE, "w");
    if (fp == NULL) {
        printf("  [X] 无法打开文件 %s 进行写入！\n", STATS_FILE);
        return;
    }

    /* 文件头部 */
    fprintf(fp, "═══════════════════════════════════════════════════════════\n");
    fprintf(fp, "          成绩信息管理系统 - 课程成绩统计分析报告\n");
    fprintf(fp, "═══════════════════════════════════════════════════════════\n\n");

    /* 遍历所有课程进行统计 */
    for (c = 0; c < g_course_count; c++) {
        analyze_course(g_course_names[c], fp);
    }

    fclose(fp);
    printf("\n  [√] 统计结果已保存到文件：%s\n", STATS_FILE);
}

/* ======================== 数据持久化：保存与加载 ======================== */

/**
 * save_data - 将所有数据保存到二进制文件
 *
 * 文件格式（顺序写入）：
 *   [int]       g_student_count    — 学生总数
 *   [int]       g_course_count     — 课程总数
 *   [char[][]]  g_course_names     — 全局课程名表（固定大小块）
 *   [Student]   学生1的字段数据     — id, name, class_name, course_count
 *   [CourseScore[]] 学生1的课程成绩 — course_count 个 CourseScore 结构
 *   [Student]   学生2的字段数据     — ...
 *   ...
 *
 * 设计说明：
 *   - 使用二进制格式而非文本格式，原因：
 *     1. 读写效率高，无需格式解析
 *     2. 浮点数精度无损失
 *     3. 结构体对齐后写入，读取时无需额外解析
 *   - 每个写入操作都检查返回值，确保数据完整性
 *   - 课程成绩数组只写入 course_count 个元素，节省空间
 */
static void save_data(void)
{
    FILE *fp;
    Student *p;

    fp = fopen(DATA_FILE, "wb");
    if (fp == NULL) {
        printf("  [X] 无法打开文件 %s 进行写入！\n", DATA_FILE);
        return;
    }

    /*--- 写入头部信息：学生数量 ---*/
    if (fwrite(&g_student_count, sizeof(int), 1, fp) != 1) {
        printf("  [X] 写入学生数量失败！\n");
        fclose(fp);
        return;
    }

    /*--- 写入头部信息：课程数量 ---*/
    if (fwrite(&g_course_count, sizeof(int), 1, fp) != 1) {
        printf("  [X] 写入课程数量失败！\n");
        fclose(fp);
        return;
    }

    /*--- 写入全局课程名表（整个固定大小块一次性写入） ---*/
    if (fwrite(g_course_names, sizeof(g_course_names), 1, fp) != 1) {
        printf("  [X] 写入课程名列表失败！\n");
        fclose(fp);
        return;
    }

    /*--- 遍历链表，逐个写入学生数据 ---*/
    p = g_head;
    while (p != NULL) {
        if (fwrite(p->id, sizeof(p->id), 1, fp) != 1 ||
            fwrite(p->name, sizeof(p->name), 1, fp) != 1 ||
            fwrite(p->class_name, sizeof(p->class_name), 1, fp) != 1 ||
            fwrite(&p->course_count, sizeof(int), 1, fp) != 1 ||
            fwrite(p->courses, sizeof(CourseScore), (size_t)p->course_count, fp)
                != (size_t)p->course_count) {
            printf("  [X] 写入学生数据失败！\n");
            fclose(fp);
            return;
        }
        p = p->next;
    }

    fclose(fp);
    printf("  [√] 数据已保存到文件：%s（%d条记录）\n", DATA_FILE, g_student_count);
}

/**
 * load_data - 从二进制文件加载学生数据
 *
 * 功能：读取 save_data() 保存的文件，重建整个学生链表和全局课程表。
 *       如果文件不存在（首次运行），静默返回，不报错。
 *
 * 容错设计：
 *   1. 文件不存在 → 正常返回（首次运行场景）
 *   2. 文件损坏（头部信息读取失败） → 报告错误并中止
 *   3. 课程数量异常（超出范围） → 归零并中止
 *   4. 单条记录损坏 → 跳过该记录，继续加载后续数据
 *   5. 内存分配失败 → 报告已加载数量并中止
 *
 * 读取顺序与 save_data() 的写入顺序严格对应。
 */
static void load_data(void)
{
    FILE *fp;
    int count, i;

    fp = fopen(DATA_FILE, "rb");
    if (fp == NULL) {
        /* 文件不存在，正常情况（首次运行） */
        return;
    }

    /* 释放可能已有的数据，防止内存泄漏 */
    free_all_students();

    /*--- 读取头部：学生数量 ---*/
    if (fread(&count, sizeof(int), 1, fp) != 1) {
        fclose(fp);
        return;
    }

    /*--- 读取头部：课程数量 ---*/
    if (fread(&g_course_count, sizeof(int), 1, fp) != 1) {
        printf("  [!]  数据文件损坏（课程数量读取失败）。\n");
        fclose(fp);
        return;
    }
    if (g_course_count < 0 || g_course_count > MAX_COURSES) {
        printf("  [!]  数据文件损坏（课程数量异常：%d）。\n", g_course_count);
        g_course_count = 0;
        fclose(fp);
        return;
    }

    /*--- 读取全局课程名表 ---*/
    if (fread(g_course_names, sizeof(g_course_names), 1, fp) != 1) {
        printf("  [!]  数据文件损坏（课程名列表读取失败）。\n");
        fclose(fp);
        return;
    }

    /*--- 逐条读取学生记录，重建链表 ---*/
    for (i = 0; i < count; i++) {
        Student *s = (Student *)malloc(sizeof(Student));
        if (s == NULL) {
            printf("  [X] 内存分配失败，数据加载中止（已加载 %d/%d 条）。\n", i, count);
            break;
        }
        /* 读取学生基本字段 */
        if (fread(s->id, sizeof(s->id), 1, fp) != 1 ||
            fread(s->name, sizeof(s->name), 1, fp) != 1 ||
            fread(s->class_name, sizeof(s->class_name), 1, fp) != 1 ||
            fread(&s->course_count, sizeof(int), 1, fp) != 1 ||
            fread(s->courses, sizeof(CourseScore), (size_t)s->course_count, fp)
                != (size_t)s->course_count) {
            free(s);
            printf("  [!]  数据文件不完整，已加载 %d/%d 条记录。\n", i, count);
            break;
        }
        /* 校验课程数量的合法性 */
        if (s->course_count < 0 || s->course_count > MAX_COURSES) {
            free(s);
            printf("  [!]  第 %d 条记录课程数异常，跳过。\n", i + 1);
            continue;
        }
        s->next = NULL;

        /*--- 尾插法重建链表 ---*/
        if (g_head == NULL) {
            g_head = s;
        } else {
            Student *tail = g_head;
            while (tail->next != NULL) {
                tail = tail->next;
            }
            tail->next = s;
        }
        g_student_count++;
    }

    fclose(fp);
    printf("  [i]  已从文件加载 %d 条学生记录。\n", g_student_count);
}

/* ======================== 菜单界面 ======================== */

/**
 * show_menu - 显示主菜单
 *
 * 使用 Unicode 框线字符绘制精美的菜单界面。
 * 菜单项编号 1-9 对应各功能，0 为退出。
 */
static void show_menu(void)
{
    printf("\n");
    printf("  ╔══════════════════════════════════════════════════════╗\n");
    printf("  ║          成绩信息管理系统 v1.0                       ║\n");
    printf("  ║          惠俊卓 | 华信竞赛队A部                       ║\n");
    printf("  ╠══════════════════════════════════════════════════════╣\n");
    printf("  ║                                                      ║\n");
    printf("  ║   1. 添加学生信息                                    ║\n");
    printf("  ║   2. 删除学生信息                                    ║\n");
    printf("  ║   3. 修改学生信息                                    ║\n");
    printf("  ║   4. 查询学生信息                                    ║\n");
    printf("  ║   5. 显示所有学生                                    ║\n");
    printf("  ║   6. 按课程成绩排序（生成文件）                       ║\n");
    printf("  ║   7. 按平均成绩排序（生成文件）                       ║\n");
    printf("  ║   8. 课程成绩统计分析                                 ║\n");
    printf("  ║   9. 保存数据                                        ║\n");
    printf("  ║   0. 退出系统                                        ║\n");
    printf("  ║                                                      ║\n");
    printf("  ╚══════════════════════════════════════════════════════╝\n");
    printf("  请输入选项（0-9）：");
}

/* ======================== 测试数据 ======================== */

/**
 * load_test_data - 加载内置测试数据
 *
 * 功能：预填充 10 名学生的数据，覆盖以下测试场景：
 *
 *   测试用例设计：
 *   ┌─────────┬──────────┬──────────────────────────────────────┐
 *   │ 学生    │ 特征     │ 测试目的                              │
 *   ├─────────┼──────────┼──────────────────────────────────────┤
 *   │ 张三#1  │ 正常数据 │ 基本功能验证                          │
 *   │ 张三#2  │ 重名     │ 重名查询、重名删除                    │
 *   │ 张三#3  │ 重名     │ 三个同名学生，验证重名查询完整性        │
 *   │ 李四    │ 全高分   │ 排序头部、统计最高分                   │
 *   │ 王五    │ 多不及格 │ 不及格统计、分段统计                    │
 *   │ 赵六    │ 0分/100分│ 成绩边界值测试                         │
 *   │ 孙七    │ 仅1门课  │ 课程数下限边界                         │
 *   │ 周八    │ 中等成绩 │ 排序中间位置                            │
 *   │ 吴九    │ 10门课程 │ 课程数上限边界（MAX_COURSES）           │
 *   │ 郑十    │ 高分     │ 排序验证、统计验证                      │
 *   └─────────┴──────────┴──────────────────────────────────────┘
 *
 *   共覆盖 5 门基础课程 + 5 门扩展课程（用于满课程学生）。
 *   所有数据直接构造链表，不经过 add_student() 的交互流程。
 */
static void load_test_data(void)
{
    Student *s;
    int i;

    /* 释放已有数据 */
    free_all_students();
    g_course_count = 0;

    /* 注册 5 门基础课程 */
    register_course("高等数学");
    register_course("数据结构");
    register_course("C语言程序设计");
    register_course("英语");
    register_course("计算机网络");

    /*--- 学生1：正常数据 ---*/
    s = create_student("2024001", "张三", "物联网工程1班");
    s->course_count = 5;
    strcpy(s->courses[0].course_name, "高等数学");       s->courses[0].score = 85.5f;
    strcpy(s->courses[1].course_name, "数据结构");       s->courses[1].score = 92.0f;
    strcpy(s->courses[2].course_name, "C语言程序设计");  s->courses[2].score = 78.0f;
    strcpy(s->courses[3].course_name, "英语");           s->courses[3].score = 88.0f;
    strcpy(s->courses[4].course_name, "计算机网络");     s->courses[4].score = 90.5f;
    s->next = NULL;
    g_head = s;
    g_student_count = 1;

    /*--- 学生2：重名测试（第一个"张三"） ---*/
    s = create_student("2024002", "张三", "物联网工程2班");
    s->course_count = 5;
    strcpy(s->courses[0].course_name, "高等数学");       s->courses[0].score = 72.0f;
    strcpy(s->courses[1].course_name, "数据结构");       s->courses[1].score = 68.5f;
    strcpy(s->courses[2].course_name, "C语言程序设计");  s->courses[2].score = 81.0f;
    strcpy(s->courses[3].course_name, "英语");           s->courses[3].score = 75.0f;
    strcpy(s->courses[4].course_name, "计算机网络");     s->courses[4].score = 66.0f;
    g_head->next = s;
    g_student_count = 2;

    /*--- 学生3：高分学生 ---*/
    s = create_student("2024003", "李四", "物联网工程1班");
    s->course_count = 5;
    strcpy(s->courses[0].course_name, "高等数学");       s->courses[0].score = 98.0f;
    strcpy(s->courses[1].course_name, "数据结构");       s->courses[1].score = 95.5f;
    strcpy(s->courses[2].course_name, "C语言程序设计");  s->courses[2].score = 97.0f;
    strcpy(s->courses[3].course_name, "英语");           s->courses[3].score = 92.0f;
    strcpy(s->courses[4].course_name, "计算机网络");     s->courses[4].score = 99.0f;
    g_head->next->next = s;
    g_student_count = 3;

    /*--- 学生4：不及格较多（测试分段统计） ---*/
    s = create_student("2024004", "王五", "物联网工程3班");
    s->course_count = 5;
    strcpy(s->courses[0].course_name, "高等数学");       s->courses[0].score = 45.0f;
    strcpy(s->courses[1].course_name, "数据结构");       s->courses[1].score = 38.5f;
    strcpy(s->courses[2].course_name, "C语言程序设计");  s->courses[2].score = 55.0f;
    strcpy(s->courses[3].course_name, "英语");           s->courses[3].score = 50.0f;
    strcpy(s->courses[4].course_name, "计算机网络");     s->courses[4].score = 42.0f;
    s->next = NULL;
    {
        Student *tail = g_head;
        while (tail->next != NULL) tail = tail->next;
        tail->next = s;
    }
    g_student_count = 4;

    /*--- 学生5：边界成绩（0分和100分） ---*/
    s = create_student("2024005", "赵六", "华信竞赛队A部");
    s->course_count = 5;
    strcpy(s->courses[0].course_name, "高等数学");       s->courses[0].score = 0.0f;
    strcpy(s->courses[1].course_name, "数据结构");       s->courses[1].score = 100.0f;
    strcpy(s->courses[2].course_name, "C语言程序设计");  s->courses[2].score = 60.0f;
    strcpy(s->courses[3].course_name, "英语");           s->courses[3].score = 59.5f;
    strcpy(s->courses[4].course_name, "计算机网络");     s->courses[4].score = 89.5f;
    s->next = NULL;
    {
        Student *tail = g_head;
        while (tail->next != NULL) tail = tail->next;
        tail->next = s;
    }
    g_student_count = 5;

    /*--- 学生6：仅一门课程（课程数下限边界） ---*/
    s = create_student("2024006", "孙七", "物联网工程1班");
    s->course_count = 1;
    strcpy(s->courses[0].course_name, "高等数学");       s->courses[0].score = 76.0f;
    s->next = NULL;
    {
        Student *tail = g_head;
        while (tail->next != NULL) tail = tail->next;
        tail->next = s;
    }
    g_student_count = 6;

    /*--- 学生7：第三个"张三"（三个同名学生） ---*/
    s = create_student("2024007", "张三", "华信竞赛队A部");
    s->course_count = 5;
    strcpy(s->courses[0].course_name, "高等数学");       s->courses[0].score = 60.0f;
    strcpy(s->courses[1].course_name, "数据结构");       s->courses[1].score = 61.5f;
    strcpy(s->courses[2].course_name, "C语言程序设计");  s->courses[2].score = 63.0f;
    strcpy(s->courses[3].course_name, "英语");           s->courses[3].score = 65.0f;
    strcpy(s->courses[4].course_name, "计算机网络");     s->courses[4].score = 62.0f;
    s->next = NULL;
    {
        Student *tail = g_head;
        while (tail->next != NULL) tail = tail->next;
        tail->next = s;
    }
    g_student_count = 7;

    /*--- 学生8：中等成绩 ---*/
    s = create_student("2024008", "周八", "物联网工程2班");
    s->course_count = 5;
    strcpy(s->courses[0].course_name, "高等数学");       s->courses[0].score = 77.0f;
    strcpy(s->courses[1].course_name, "数据结构");       s->courses[1].score = 82.0f;
    strcpy(s->courses[2].course_name, "C语言程序设计");  s->courses[2].score = 79.5f;
    strcpy(s->courses[3].course_name, "英语");           s->courses[3].score = 85.0f;
    strcpy(s->courses[4].course_name, "计算机网络");     s->courses[4].score = 73.0f;
    s->next = NULL;
    {
        Student *tail = g_head;
        while (tail->next != NULL) tail = tail->next;
        tail->next = s;
    }
    g_student_count = 8;

    /*--- 学生9：满课程（MAX_COURSES 门，课程数上限边界） ---*/
    /*
     * 前 5 门复用已注册课程，后 5 门动态注册新课程。
     * 课程名格式为"课程1"~"课程5"，确保不与已有课程冲突。
     */
    s = create_student("2024009", "吴九", "物联网工程3班");
    s->course_count = MAX_COURSES;
    strcpy(s->courses[0].course_name, "高等数学");       s->courses[0].score = 73.0f;
    strcpy(s->courses[1].course_name, "数据结构");       s->courses[1].score = 76.0f;
    strcpy(s->courses[2].course_name, "C语言程序设计");  s->courses[2].score = 79.0f;
    strcpy(s->courses[3].course_name, "英语");           s->courses[3].score = 82.0f;
    strcpy(s->courses[4].course_name, "计算机网络");     s->courses[4].score = 85.0f;
    for (i = 5; i < MAX_COURSES; i++) {
        snprintf(s->courses[i].course_name, MAX_COURSE_NAME, "课程%d", i - 4);
        s->courses[i].score = 70.0f + (float)i * 3.0f;
        register_course(s->courses[i].course_name);
    }
    s->next = NULL;
    {
        Student *tail = g_head;
        while (tail->next != NULL) tail = tail->next;
        tail->next = s;
    }
    g_student_count = 9;

    /*--- 学生10：又一个高分学生 ---*/
    s = create_student("2024010", "郑十", "华信竞赛队A部");
    s->course_count = 5;
    strcpy(s->courses[0].course_name, "高等数学");       s->courses[0].score = 91.0f;
    strcpy(s->courses[1].course_name, "数据结构");       s->courses[1].score = 88.0f;
    strcpy(s->courses[2].course_name, "C语言程序设计");  s->courses[2].score = 93.5f;
    strcpy(s->courses[3].course_name, "英语");           s->courses[3].score = 90.0f;
    strcpy(s->courses[4].course_name, "计算机网络");     s->courses[4].score = 87.0f;
    s->next = NULL;
    {
        Student *tail = g_head;
        while (tail->next != NULL) tail = tail->next;
        tail->next = s;
    }
    g_student_count = 10;

    printf("  [√] 测试数据加载完成！共 %d 名学生，%d 门课程。\n",
           g_student_count, g_course_count);
    printf("  [i]  测试数据包含：正常数据、重名（3个张三）、边界成绩（0分/100分）、\n");
    printf("     不及格学生、单课程学生、满课程学生（%d门）。\n", MAX_COURSES);
}

/* ======================== 主函数 ======================== */

/**
 * main - 程序入口
 *
 * 整体流程概述：
 *   ┌─────────────────────────────────────────────────────────┐
 *   │  1. 显示欢迎信息                                         │
 *   │  2. 选择运行模式（正常/测试）                             │
 *   │     ├─ 正常模式：load_data() 从文件加载                   │
 *   │     └─ 测试模式：load_test_data() 加载内置数据            │
 *   │  3. 进入主菜单循环                                       │
 *   │     ├─ 显示菜单 → 读取选项 → 执行对应功能                 │
 *   │     ├─ 选项 1-8：调用各功能函数                           │
 *   │     ├─ 选项 9：手动保存数据                               │
 *   │     └─ 选项 0：询问是否保存 → 释放内存 → 退出             │
 *   └─────────────────────────────────────────────────────────┘
 *
 * 设计说明：
 *   - 使用 while(1) + switch 实现菜单驱动，是 C 语言课程设计的经典模式
 *   - 退出时询问是否保存，避免用户误操作丢失数据
 *   - 输入无效时清空缓冲区并继续循环，不会崩溃
 */
int main(void)
{
    int choice;
    int mode;

    /*--- 欢迎信息 ---*/
    printf("\n");
    printf("  ╔══════════════════════════════════════════════════════╗\n");
    printf("  ║       欢迎使用成绩信息管理系统 v1.0                  ║\n");
    printf("  ║       惠俊卓 | 华信竞赛队A部 | 424123888888         ║\n");
    printf("  ║       审核：HuiJunzhuo                              ║\n");
    printf("  ║       2025-2026学年第二学期                          ║\n");
    printf("  ╚══════════════════════════════════════════════════════╝\n");

    /*--- 选择运行模式 ---*/
    printf("\n  请选择运行模式：\n");
    printf("  1. 正常使用（从文件加载数据）\n");
    printf("  2. 测试模式（加载内置测试数据）\n");
    printf("  请选择：");

    if (scanf("%d", &mode) != 1) {
        printf("  [X] 输入无效，自动进入测试模式。\n");
        clear_input_buffer();
        mode = 2;
    } else {
        clear_input_buffer();
    }

    /*--- 根据模式初始化数据 ---*/
    if (mode == 1) {
        load_data();
    } else {
        load_test_data();
    }

    /*--- 主菜单循环 ---*/
    while (1) {
        show_menu();

        if (scanf("%d", &choice) != 1) {
            printf("  [X] 输入无效，请输入数字选项！\n");
            clear_input_buffer();
            continue;
        }
        clear_input_buffer();

        switch (choice) {
        case 1: add_student();              break;
        case 2: delete_student();           break;
        case 3: modify_student();           break;
        case 4: query_student();            break;
        case 5: display_all();              break;
        case 6: sort_by_course_output();    break;
        case 7: sort_by_avg_output();       break;
        case 8: course_statistics();        break;
        case 9: save_data();                break;
        case 0:
            /*--- 退出前询问是否保存 ---*/
            printf("\n  是否保存数据？(y/n): ");
            {
                char yn[4];
                safe_gets(yn, 4);
                if (yn[0] == 'y' || yn[0] == 'Y') {
                    save_data();
                }
            }
            printf("\n  ╔══════════════════════════════════════════════════════╗\n");
            printf("  ║       感谢使用，再见！                               ║\n");
            printf("  ╚══════════════════════════════════════════════════════╝\n\n");
            free_all_students();
            return 0;
        default:
            printf("  [X] 无效选项，请输入 0-9 之间的数字。\n");
            break;
        }
    }

    return 0;
}
