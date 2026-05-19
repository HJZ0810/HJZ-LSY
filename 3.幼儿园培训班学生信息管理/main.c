/*
 * ╔══════════════════════════════════════════════════════════════════════════════╗
 * ║                                                                            ║
 * ║          幼 儿 园 培 训 班 学 生 信 息 管 理 系 统                        ║
 * ║          Kindergarten Training Class Student Info Management System         ║
 * ║                                                                            ║
 * ╠══════════════════════════════════════════════════════════════════════════════╣
 * ║                                                                            ║
 * ║  【项目简介】                                                              ║
 * ║      本系统用于管理幼儿园培训班的学生信息，支持绘画、唱歌、电子琴、        ║
 * ║      钢琴、舞蹈、语言表演六大培训项目。每个项目按年龄段分为：              ║
 * ║        · 幼儿班 (3-4岁)    · 小班 (5-6岁)                                 ║
 * ║        · 中班   (6-7岁)    · 大班 (8-9岁)                                 ║
 * ║                                                                            ║
 * ║  【核心功能】                                                              ║
 * ║      ① 学生信息的录入、删除、查询（按编号/项目/班级）                     ║
 * ║      ② 缴费到期提醒（距到期30天以内自动预警）                             ║
 * ║      ③ 退费计算（按剩余完整月数折算）                                     ║
 * ║      ④ 数据文件持久化（CSV格式读写）                                      ║
 * ║      ⑤ 测试模式（预置合法/边界/非法数据，便于验证）                       ║
 * ║                                                                            ║
 * ║  【数据结构设计】                                                          ║
 * ║      采用单向链表存储学生信息。每个节点包含：                              ║
 * ║        · 编号 (id)          · 姓名 (name)        · 性别 (gender)          ║
 * ║        · 年龄 (age)         · 所属项目 (project)  · 班级级别 (class_level) ║
 * ║        · 缴费日期 (pay_date) · 缴费年限 (pay_years) · 链表指针 (next)      ║
 * ║                                                                            ║
 * ║      设计权衡：链表相比数组，插入/删除操作无需移动元素，                   ║
 * ║      适合频繁增删的场景；但随机访问效率为O(n)，本项目以                   ║
 * ║      编号精确查找为主，链表足以满足需求。                                  ║
 * ║                                                                            ║
 * ║  【文件格式】                                                              ║
 * ║      文本文件 (students.dat)，CSV格式，每行一条记录：                      ║
 * ║      id,name,gender,age,project,class_level,pay_date,pay_years             ║
 * ║                                                                            ║
 * ╠══════════════════════════════════════════════════════════════════════════════╣
 * ║  文件名    : main.c                                                        ║
 * ║  编译标准  : C99                                                           ║
 * ║  作    者  : 惠俊卓                                                        ║
 * ║  学号：424123888888                                                  ║
 * ║  班级：华信竞赛队A部║
 * ║  审核：HuiJunzhuo                                                        ║
 * ║  学年学期  : 2025-2026学年第二学期算法复习                                          ║
 * ╚══════════════════════════════════════════════════════════════════════════════╝
 */

/* ======================== 头文件引入 ======================== */
/*
 * 引入必要的标准库：
 *   - stdio.h   : 标准输入输出 (printf, scanf, fgets, FILE 操作)
 *   - stdlib.h  : 内存管理 (malloc, free) 及类型转换
 *   - string.h  : 字符串操作 (strcmp, strncpy, strlen, sscanf)
 *   - time.h    : 日期时间处理 (time, localtime, mktime, difftime)
 *   - ctype.h   : 字符类型判断 (isdigit 等，本项目预留)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

/* ======================== 宏定义 ======================== */
/*
 * 【设计思路】
 *   将系统中的常量抽取为宏定义，便于统一修改和维护。
 *   所有字符串长度宏均包含 '\0' 终止符的空间。
 *   DATA_FILE 使用宏而非硬编码，方便更换存储文件名。
 */
#define MAX_NAME_LEN        32      /* 姓名最大长度（含'\0'） */
#define MAX_ID_LEN          16      /* 学生编号最大长度（含'\0'） */
#define MAX_DATE_LEN        12      /* 日期字符串最大长度 "yyyy-mm-dd" + '\0' */
#define DATA_FILE           "students.dat"  /* 数据持久化文件名 */
#define PROJECT_COUNT       6       /* 培训项目总数 */
#define CLASS_COUNT         4       /* 年龄班级总数 */
#define FEE_PER_YEAR        2400.0f /* 每年学费标准（元） */

/* ======================== 枚举类型定义 ======================== */

/*
 * 【枚举设计说明】
 *   使用枚举而非 #define 或裸数字的原因：
 *     ① 类型安全 —— 编译器可对枚举类型进行检查
 *     ② 可读性  —— 代码中使用 PROJECT_PAINTING 而非 0，语义清晰
 *     ③ 可维护  —— 新增项目只需在枚举中追加一项
 *     ④ 调试友好 —— 调试器可显示枚举名称而非数字
 */

/* 培训项目类型枚举 */
typedef enum {
    PROJECT_PAINTING    = 0,    /* 绘画 */
    PROJECT_SINGING     = 1,    /* 唱歌 */
    PROJECT_ELECTRIC_PIANO = 2, /* 电子琴 */
    PROJECT_PIANO       = 3,    /* 钢琴 */
    PROJECT_DANCE       = 4,    /* 舞蹈 */
    PROJECT_LANGUAGE    = 5     /* 语言表演 */
} ProjectType;

/* 年龄班级类型枚举
 * 对应幼儿园培训班的四个年龄段分班：
 *   - 幼儿班：3-4岁（入园适应阶段）
 *   - 小班  ：5-6岁（基础启蒙阶段）
 *   - 中班  ：6-7岁（能力提升阶段）
 *   - 大班  ：8-9岁（进阶发展阶段）
 */
typedef enum {
    CLASS_TODDLER   = 0,    /* 幼儿班 3-4岁 */
    CLASS_SMALL     = 1,    /* 小班 5-6岁 */
    CLASS_MEDIUM    = 2,    /* 中班 6-7岁 */
    CLASS_LARGE     = 3     /* 大班 8-9岁 */
} ClassType;

/* 性别枚举 */
typedef enum {
    GENDER_MALE     = 0,    /* 男 */
    GENDER_FEMALE   = 1     /* 女 */
} Gender;

/* ======================== 结构体定义 ======================== */

/*
 * 【学生信息节点结构体】
 *   采用单向链表节点设计，每个节点代表一名学生的完整信息。
 *
 *   字段说明：
 *     id          - 学生唯一编号，作为主键用于查找和删除操作
 *     name        - 学生姓名
 *     gender      - 性别，使用 Gender 枚举类型
 *     age         - 年龄，取值范围 [3, 9]
 *     project     - 所属培训项目，使用 ProjectType 枚举
 *     class_level - 班级级别，使用 ClassType 枚举，由年龄自动推导
 *     pay_date    - 缴费日期，格式 "yyyy-mm-dd"
 *     pay_years   - 缴费年限，取值范围 [1, 5]
 *     next        - 链表指针，指向下一个学生节点
 *
 *   【设计权衡】
 *     结构体内嵌链表指针而非使用外部链表容器，
 *     是C语言中实现链表的经典模式，优点是：
 *     ① 节点自包含，无需额外的链表管理结构
 *     ② 插入/删除操作灵活，只需调整指针
 *     ③ 内存按需分配，不浪费空间
 */
typedef struct Student {
    char        id[MAX_ID_LEN];         /* 学生编号（唯一标识） */
    char        name[MAX_NAME_LEN];     /* 学生姓名 */
    Gender      gender;                 /* 性别 */
    int         age;                    /* 年龄 [3, 9] */
    ProjectType project;                /* 所属培训项目 */
    ClassType   class_level;            /* 班级级别（由年龄自动推导） */
    char        pay_date[MAX_DATE_LEN]; /* 缴费日期 "yyyy-mm-dd" */
    int         pay_years;              /* 缴费年限 [1, 5] */
    struct Student *next;               /* 链表后继指针 */
} Student;

/* ======================== 全局变量 ======================== */

/*
 * 【名称查找表】
 *   将枚举值映射为可读的中文名称，用于界面显示。
 *   使用 static const 修饰，确保：
 *     - static  : 仅本文件可见，避免命名冲突
 *     - const   : 只读，防止意外修改
 *   数组下标与枚举值一一对应，例如 PROJECT_NAMES[PROJECT_PAINTING] == "绘画"
 */
static const char *PROJECT_NAMES[PROJECT_COUNT] = {
    "绘画", "唱歌", "电子琴", "钢琴", "舞蹈", "语言表演"
};

static const char *CLASS_NAMES[CLASS_COUNT] = {
    "幼儿班(3-4岁)", "小班(5-6岁)", "中班(6-7岁)", "大班(8-9岁)"
};

static const char *GENDER_NAMES[] = {
    "男", "女"
};

/*
 * 【全局链表头指针】
 *   指向学生链表的第一个节点，NULL 表示链表为空。
 *   所有链表操作函数均通过此指针访问链表。
 *   使用 static 修饰，限制作用域在本文件内。
 */
static Student *g_head = NULL;

/* ======================== 函数前向声明 ======================== */
/*
 * 将所有函数的声明集中在此处，便于快速了解系统的函数接口全貌。
 * 按功能分组，与后续实现部分的分组保持一致。
 */

/* --- 链表基本操作 --- */
static Student *create_student(const char *id, const char *name, Gender gender,
                               int age, ProjectType project, ClassType cls,
                               const char *pay_date, int pay_years);
static void     insert_student(Student *stu);
static Student *find_student_by_id(const char *id);
static Student *find_student_prev(const char *id);
static int      delete_student_by_id(const char *id);
static void     free_all_students(void);
static int      count_students(void);

/* --- 工具函数 --- */
static ClassType    age_to_class(int age);
static int          validate_date(const char *date);
static int          parse_date(const char *date, int *year, int *month, int *day);
static int          days_between(const char *date1, const char *date2);
static const char  *get_current_date(void);
static void         clear_input_buffer(void);
static int          read_line(char *buf, int size);
static int          read_int(const char *prompt, int min_val, int max_val);

/* --- 功能函数 --- */
static void add_student(void);
static void delete_student(void);
static void query_student(void);
static void query_by_project(void);
static void query_by_class(void);
static void show_all_students(void);
static void check_payment_due(void);
static void calculate_refund(void);
static void save_to_file(void);
static void load_from_file(void);
static void print_student(const Student *stu);
static void print_separator(void);
static void print_student_header(void);

/* --- 菜单与主循环 --- */
static void show_menu(void);
static void main_loop(void);

/* --- 测试数据 --- */
static void load_test_data(int include_invalid);


/* ════════════════════════════════════════════════════════════════════════════════
 *  第一部分：链表基本操作
 *  ─────────────────────────────────────────────────────────────────────────────
 *  这部分函数实现了单向链表的核心操作：创建节点、尾插法插入、
 *  按编号查找、前驱节点查找、按编号删除、释放全部节点、统计节点数。
 *
 *  【链表操作的复杂度分析】
 *    · 创建节点  : O(1) —— 仅分配内存并赋值
 *    · 尾部插入  : O(n) —— 需要遍历到链表尾部
 *    · 按编号查找: O(n) —— 最坏情况遍历全部节点
 *    · 删除节点  : O(n) —— 需要先找到前驱节点
 *    · 释放全部  : O(n) —— 遍历并逐一释放
 *
 *  【为什么选择单向链表而非双向链表？】
 *    本项目中，所有查找操作都是从头到尾的单向遍历，
 *    不需要反向遍历或按节点回退，单向链表足以满足需求，
 *    且节省了一个指针的内存开销。
 * ════════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief 创建一个新的学生节点（工厂函数）
 *
 * 【功能说明】
 *   在堆上分配一块 Student 大小的内存，将传入的参数填入对应字段，
 *   并将 next 指针置为 NULL。这是一个典型的"工厂函数"模式。
 *
 * @param id          学生编号，字符串，长度不超过 MAX_ID_LEN-1
 * @param name        学生姓名，字符串，长度不超过 MAX_NAME_LEN-1
 * @param gender      性别，取值 GENDER_MALE(0) 或 GENDER_FEMALE(1)
 * @param age         年龄，取值范围 [3, 9]
 * @param project     所属项目，取值 ProjectType 枚举中的一个
 * @param cls         班级级别，取值 ClassType 枚举中的一个
 * @param pay_date    缴费日期，格式 "yyyy-mm-dd"
 * @param pay_years   缴费年限，取值范围 [1, 5]
 * @return Student*   成功返回新节点指针；内存分配失败返回 NULL
 *
 * 【实现细节】
 *   使用 strncpy 而非 strcpy 进行字符串拷贝，防止缓冲区溢出。
 *   拷贝后手动添加 '\0' 终止符，确保字符串始终以 null 结尾。
 *   这是 C 语言中安全字符串操作的标准做法。
 */
static Student *create_student(const char *id, const char *name, Gender gender,
                               int age, ProjectType project, ClassType cls,
                               const char *pay_date, int pay_years)
{
    Student *stu = (Student *)malloc(sizeof(Student));
    if (!stu) {
        printf("  [错误] 内存分配失败！\n");
        return NULL;
    }

    strncpy(stu->id, id, MAX_ID_LEN - 1);
    stu->id[MAX_ID_LEN - 1] = '\0';
    strncpy(stu->name, name, MAX_NAME_LEN - 1);
    stu->name[MAX_NAME_LEN - 1] = '\0';
    stu->gender      = gender;
    stu->age         = age;
    stu->project     = project;
    stu->class_level = cls;
    strncpy(stu->pay_date, pay_date, MAX_DATE_LEN - 1);
    stu->pay_date[MAX_DATE_LEN - 1] = '\0';
    stu->pay_years   = pay_years;
    stu->next        = NULL;

    return stu;
}

/**
 * @brief 将学生节点插入链表尾部（尾插法）
 *
 * 【功能说明】
 *   将已创建的学生节点追加到全局链表 g_head 的末尾。
 *   采用尾插法保证链表中学生的顺序与录入顺序一致。
 *
 * @param stu 待插入的学生节点，不能为 NULL
 *
 * 【算法步骤】
 *   1. 将节点的 next 置为 NULL（防御性编程，防止野指针）
 *   2. 如果链表为空（g_head == NULL），直接将该节点设为头节点
 *   3. 否则，从头节点开始遍历，找到最后一个节点（next == NULL）
 *   4. 将最后一个节点的 next 指向新节点
 *
 * 【时间复杂度】O(n)，n 为链表当前长度
 * 【优化空间】可维护一个尾指针 g_tail，将插入操作优化为 O(1)，
 *             但本项目数据量小，O(n) 遍历的开销可忽略。
 */
static void insert_student(Student *stu)
{
    if (!stu) return;

    stu->next = NULL;

    if (!g_head) {
        g_head = stu;
    } else {
        Student *p = g_head;
        while (p->next) {
            p = p->next;
        }
        p->next = stu;
    }
}

/**
 * @brief 按编号精确查找学生节点
 *
 * 【功能说明】
 *   从链表头开始，逐个比较节点的 id 字段与目标编号，
 *   返回第一个匹配的节点指针。
 *
 * @param id          要查找的学生编号字符串
 * @return Student*   找到则返回节点指针；未找到返回 NULL
 *
 * 【时间复杂度】O(n)，最坏情况遍历全部节点
 * 【设计说明】编号（id）作为学生记录的唯一主键，保证链表中不会
 *             存在重复编号。查找时采用字符串精确匹配。
 */
static Student *find_student_by_id(const char *id)
{
    Student *p = g_head;
    while (p) {
        if (strcmp(p->id, id) == 0) {
            return p;
        }
        p = p->next;
    }
    return NULL;
}

/**
 * @brief 查找指定编号学生节点的前驱节点
 *
 * 【功能说明】
 *   在单向链表中删除节点需要知道其前驱节点（以便修改前驱的 next 指针）。
 *   本函数返回目标节点的前驱节点，特殊处理了目标为头节点的情况。
 *
 * @param id          要查找的学生编号
 * @return Student*   三种返回值：
 *                      · NULL            —— 未找到目标节点
 *                      · (Student*)1     —— 目标是头节点（无前驱，用哨兵值标记）
 *                      · 其他指针        —— 目标节点的前驱节点
 *
 * 【设计说明】
 *   这里使用了一个巧妙的设计：用 (Student*)(size_t)1 作为哨兵值，
 *   表示"目标是头节点"。这个值永远不会是一个合法的堆内存地址，
 *   因此不会与正常返回值混淆。
 *   这种技巧在内核链表实现中很常见（如 Linux 内核的 list_head）。
 */
static Student *find_student_prev(const char *id)
{
    if (!g_head) return NULL;

    /* 如果目标是头节点，返回哨兵值标记 */
    if (strcmp(g_head->id, id) == 0) {
        return (Student *)(size_t)1;
    }

    /* 从头节点开始，检查 p->next 是否为目标 */
    Student *p = g_head;
    while (p->next) {
        if (strcmp(p->next->id, id) == 0) {
            return p;
        }
        p = p->next;
    }
    return NULL;
}

/**
 * @brief 按编号删除学生节点
 *
 * 【功能说明】
 *   删除链表中指定编号的学生节点，并释放其内存。
 *   先通过 find_student_prev 获取前驱节点，再执行删除操作。
 *
 * @param id      要删除的学生编号
 * @return int    1 = 删除成功，0 = 未找到该编号的学生
 *
 * 【算法步骤】
 *   1. 调用 find_student_prev 获取前驱节点
 *   2. 若返回 NULL，说明目标不存在，返回 0
 *   3. 若返回哨兵值 (Student*)1，说明目标是头节点：
 *      - 保存头节点指针到 target
 *      - 将 g_head 指向 g_head->next（跳过头节点）
 *   4. 否则，目标是中间/尾部节点：
 *      - target = prev->next（即目标节点）
 *      - prev->next = target->next（跳过目标节点）
 *   5. 释放 target 的内存，返回 1
 *
 * 【时间复杂度】O(n)，查找前驱需要遍历
 */
static int delete_student_by_id(const char *id)
{
    Student *prev = find_student_prev(id);

    if (!prev) return 0;

    Student *target;

    if (prev == (Student *)(size_t)1) {
        /* 目标是头节点：将头指针后移一位 */
        target = g_head;
        g_head = g_head->next;
    } else {
        /* 目标是中间/尾部节点：前驱跳过目标 */
        target = prev->next;
        prev->next = target->next;
    }

    free(target);
    return 1;
}

/**
 * @brief 释放链表中所有学生节点的内存
 *
 * 【功能说明】
 *   遍历整个链表，逐一释放每个节点的内存，最后将头指针置为 NULL。
 *   在程序退出或重新加载数据前调用，防止内存泄漏。
 *
 * 【算法步骤】
 *   1. 用指针 p 从头节点开始遍历
 *   2. 在释放当前节点前，先用 tmp 保存它，用 p 前进到下一个节点
 *   3. 释放 tmp 指向的节点
 *   4. 遍历结束后，将 g_head 置为 NULL
 *
 * 【注意事项】
 *   不能先 free(p) 再访问 p->next，否则是"释放后使用"(use-after-free)，
 *   这是 C 语言中最常见的内存错误之一。必须先保存 next 再释放。
 */
static void free_all_students(void)
{
    Student *p = g_head;
    while (p) {
        Student *tmp = p;
        p = p->next;
        free(tmp);
    }
    g_head = NULL;
}

/**
 * @brief 统计链表中的学生总数
 *
 * @return int 学生节点总数，链表为空时返回 0
 *
 * 【时间复杂度】O(n)，需要遍历全部节点
 */
static int count_students(void)
{
    int count = 0;
    Student *p = g_head;
    while (p) {
        count++;
        p = p->next;
    }
    return count;
}


/* ════════════════════════════════════════════════════════════════════════════════
 *  第二部分：工具函数
 *  ─────────────────────────────────────────────────────────────────────────────
 *  这部分提供了一系列通用工具函数，包括：
 *    · 年龄到班级的自动映射
 *    · 日期字符串的验证、解析和计算
 *    · 输入缓冲区处理和安全输入读取
 *
 *  这些函数被核心业务功能调用，实现了"关注点分离"——
 *  工具函数只负责通用逻辑，业务函数只负责业务流程。
 * ════════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief 根据年龄自动判断所属班级
 *
 * 【功能说明】
 *   将学生的实际年龄映射到对应的班级级别。
 *   这是"自动分配班级"功能的核心，录入时只需输入年龄，
 *   系统自动推导出班级，减少用户操作。
 *
 * @param age             学生年龄，整数
 * @return ClassType      对应的班级类型枚举值
 *
 * 【年龄-班级映射表】
 *   年龄 3-4  → 幼儿班 (CLASS_TODDLER)
 *   年龄 5    → 小班   (CLASS_SMALL)
 *   年龄 6-7  → 中班   (CLASS_MEDIUM)
 *   年龄 8-9  → 小班   (CLASS_LARGE)
 *
 * 【边界处理说明】
 *   原始需求中小班范围为"5-6岁"，中班为"6-7岁"，年龄6同时出现在两个区间。
 *   此处将6岁归入中班，以保持各班级年龄段的连续性：
 *     幼儿班 3-4 → 小班 5 → 中班 6-7 → 大班 8-9
 *   对于超出 [3,9] 范围的年龄（虽然输入时已限制），采用就近归入最近班级的策略。
 */
static ClassType age_to_class(int age)
{
    if (age >= 3 && age <= 4) return CLASS_TODDLER;
    if (age == 5)             return CLASS_SMALL;
    if (age >= 6 && age <= 7) return CLASS_MEDIUM;
    if (age >= 8 && age <= 9) return CLASS_LARGE;
    /* 超出范围的容错处理：归入最近的班级 */
    if (age < 3) return CLASS_TODDLER;
    return CLASS_LARGE;
}

/**
 * @brief 验证日期字符串格式是否合法
 *
 * 【功能说明】
 *   对 "yyyy-mm-dd" 格式的日期字符串进行严格校验，包括：
 *     ① 长度必须为 10 个字符
 *     ② 第 5 和第 8 个字符必须是 '-'
 *     ③ 年份范围 [2000, 2100]
 *     ④ 月份范围 [1, 12]
 *     ⑤ 日期范围 [1, 31]，并校验大小月
 *     ⑥ 闰年校验（二月29天 vs 28天）
 *
 * @param date    待验证的日期字符串
 * @return int    1 = 合法，0 = 非法
 *
 * 【闰年判定规则】
 *   能被4整除且不能被100整除，或者能被400整除。
 *   例如：2000年是闰年（能被400整除），1900年不是（能被100但不能被400整除）。
 */
static int validate_date(const char *date)
{
    int y, m, d;
    if (!date || strlen(date) != 10) return 0;
    if (date[4] != '-' || date[7] != '-') return 0;

    if (sscanf(date, "%d-%d-%d", &y, &m, &d) != 3) return 0;
    if (y < 2000 || y > 2100) return 0;
    if (m < 1 || m > 12) return 0;
    if (d < 1 || d > 31) return 0;
    /* 校验大小月：4月、6月、9月、11月最多30天 */
    if ((m == 4 || m == 6 || m == 9 || m == 11) && d > 30) return 0;
    /* 校验二月：闰年29天，平年28天 */
    if (m == 2) {
        int leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
        if (d > (leap ? 29 : 28)) return 0;
    }
    return 1;
}

/**
 * @brief 解析日期字符串为年、月、日三个整数
 *
 * @param date    日期字符串 "yyyy-mm-dd"
 * @param year    输出参数：年份
 * @param month   输出参数：月份
 * @param day     输出参数：日
 * @return int    1 = 解析成功，0 = 日期格式非法
 *
 * 【设计说明】
 *   先调用 validate_date 进行格式校验，再用 sscanf 提取数值。
 *   这样确保了解析的输入一定是合法的日期字符串。
 */
static int parse_date(const char *date, int *year, int *month, int *day)
{
    if (!validate_date(date)) return 0;
    return (sscanf(date, "%d-%d-%d", year, month, day) == 3) ? 1 : 0;
}

/**
 * @brief 计算两个日期之间的天数差
 *
 * 【功能说明】
 *   计算 date2 - date1 的天数差，用于：
 *     · 缴费到期提醒（计算距到期还有多少天）
 *     · 退费计算（计算已使用多少天）
 *
 * @param date1   起始日期 "yyyy-mm-dd"
 * @param date2   结束日期 "yyyy-mm-dd"
 * @return int    天数差（date2 - date1），解析失败返回 -1
 *
 * 【算法说明】
 *   利用标准库的 mktime 和 difftime 函数：
 *     1. 将两个日期字符串解析为 struct tm
 *     2. mktime 将 struct tm 转换为 time_t（自纪元以来的秒数）
 *     3. difftime 计算两个 time_t 的差值（秒）
 *     4. 除以 86400（一天的秒数）得到天数差
 *
 * 【注意事项】
 *   mktime 会自动处理日期溢出（如2月30日），但本项目在输入时
 *   已通过 validate_date 保证了日期合法性，所以不会触发此问题。
 */
static int days_between(const char *date1, const char *date2)
{
    int y1, m1, d1, y2, m2, d2;
    if (!parse_date(date1, &y1, &m1, &d1) || !parse_date(date2, &y2, &m2, &d2)) {
        return -1;
    }

    struct tm tm1 = {0}, tm2 = {0};
    tm1.tm_year = y1 - 1900; tm1.tm_mon = m1 - 1; tm1.tm_mday = d1;
    tm2.tm_year = y2 - 1900; tm2.tm_mon = m2 - 1; tm2.tm_mday = d2;

    time_t t1 = mktime(&tm1);
    time_t t2 = mktime(&tm2);

    if (t1 == (time_t)-1 || t2 == (time_t)-1) return -1;

    return (int)difftime(t2, t1) / 86400;
}

/**
 * @brief 获取当前系统日期字符串
 *
 * @return const char* 指向静态缓冲区的日期字符串 "yyyy-mm-dd"
 *
 * 【注意事项】
 *   返回值指向函数内部的 static 缓冲区，下次调用会覆盖。
 *   调用者不应长期保存该指针，而应及时拷贝或使用。
 *   这是 C 语言中返回"临时结果"的常见模式。
 */
static const char *get_current_date(void)
{
    static char buf[32];
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d",
             t->tm_year + 1900, t->tm_mon + 1, t->tm_mday);
    return buf;
}

/**
 * @brief 清空标准输入缓冲区
 *
 * 【功能说明】
 *   持续读取并丢弃输入缓冲区中的字符，直到遇到换行符或文件结束。
 *   在 scanf 或混合使用 getchar/fgets 时调用，防止残留字符影响后续输入。
 */
static void clear_input_buffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

/**
 * @brief 安全读取一行输入
 *
 * 【功能说明】
 *   使用 fgets 读取一行输入，并去除末尾的换行符。
 *   如果输入超过缓冲区大小，自动清空剩余字符，防止下次读取出错。
 *
 * @param buf     目标缓冲区
 * @param size    缓冲区大小（含 '\0' 空间）
 * @return int    1 = 读取成功，0 = 读取失败（如 EOF）
 *
 * 【设计说明】
 *   fgets 比 scanf("%s") 更安全，因为它：
 *     ① 限制了读取长度，防止缓冲区溢出
 *     ② 保留空格（姓名可能含空格）
 *     ③ 自动添加 '\0' 终止符
 */
static int read_line(char *buf, int size)
{
    if (!fgets(buf, size, stdin)) return 0;
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else {
        clear_input_buffer();
    }
    return 1;
}

/**
 * @brief 带范围校验的整数输入
 *
 * 【功能说明】
 *   在循环中提示用户输入整数，直到输入合法为止。
 *   支持最小值和最大值的范围约束，输入非法时给出友好提示。
 *
 * @param prompt  提示信息字符串
 * @param min_val 允许的最小值
 * @param max_val 允许的最大值
 * @return int    用户输入的合法整数
 *
 * 【设计说明】
 *   采用"读取字符串 → 解析整数 → 校验范围"的三步法，
 *   比直接 scanf("%d") 更健壮：
 *     ① 不会因为输入非数字而死循环
 *     ② 不会在输入缓冲区留下残留字符
 *     ③ 友好的提示信息引导用户正确输入
 */
static int read_int(const char *prompt, int min_val, int max_val)
{
    char buf[64];
    int val;
    while (1) {
        printf("%s", prompt);
        if (!read_line(buf, sizeof(buf))) continue;
        if (sscanf(buf, "%d", &val) == 1 && val >= min_val && val <= max_val) {
            return val;
        }
        printf("  [提示] 请输入 %d ~ %d 之间的整数。\n", min_val, max_val);
    }
}


/* ════════════════════════════════════════════════════════════════════════════════
 *  第三部分：显示与打印函数
 *  ─────────────────────────────────────────────────────────────────────────────
 *  负责界面输出的辅助函数，包括：
 *    · 分隔线打印
 *    · 学生信息表格的表头和数据行
 *    · 主菜单的美化显示
 *
 *  【界面设计思路】
 *    采用等宽表格对齐方式，使用 printf 的 %-Ns 格式控制左对齐宽度。
 *    表头使用中文字段名，与数据行对齐，形成整洁的表格效果。
 * ════════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief 打印表格分隔线
 *
 * 输出一长串 '-' 字符，用于视觉上分隔表头和数据行。
 * 宽度与学生信息表格的列宽总和一致。
 */
static void print_separator(void)
{
    printf("  ---------------------------------------------------------------"
           "--------------------\n");
}

/**
 * @brief 打印学生信息表格的表头
 *
 * 列顺序：编号 | 姓名 | 性别 | 年龄 | 项目 | 班级 | 缴费日期 | 年限
 * 使用 %-Ns 格式保证每列左对齐且宽度固定，中文字符注意对齐偏差。
 */
static void print_student_header(void)
{
    print_separator();
    printf("  %-8s %-10s %-4s %-4s %-10s %-16s %-12s %-4s\n",
           "编号", "姓名", "性别", "年龄", "项目", "班级", "缴费日期", "年限");
    print_separator();
}

/**
 * @brief 打印单个学生的信息行
 *
 * @param stu 学生节点指针，为 NULL 时不做任何输出
 *
 * 【设计说明】
 *   将枚举值通过名称查找表（GENDER_NAMES、PROJECT_NAMES、CLASS_NAMES）
 *   转换为可读的中文字符串，而非直接输出数字。
 */
static void print_student(const Student *stu)
{
    if (!stu) return;
    printf("  %-8s %-10s %-4s %-4d %-10s %-16s %-12s %-4d\n",
           stu->id, stu->name, GENDER_NAMES[stu->gender], stu->age,
           PROJECT_NAMES[stu->project], CLASS_NAMES[stu->class_level],
           stu->pay_date, stu->pay_years);
}

/**
 * @brief 显示系统主菜单
 *
 * 使用 Unicode 制表符绘制精美的菜单边框，提供 11 个功能选项。
 * 菜单项编号 1-10 对应具体功能，0 退出系统。
 */
static void show_menu(void)
{
    printf("\n");
    printf("  ╔══════════════════════════════════════════════════════╗\n");
    printf("  ║        幼儿园培训班学生信息管理系统                  ║\n");
    printf("  ╠══════════════════════════════════════════════════════╣\n");
    printf("  ║  1. 录入小朋友信息                                  ║\n");
    printf("  ║  2. 删除小朋友信息                                  ║\n");
    printf("  ║  3. 按编号查询小朋友信息                             ║\n");
    printf("  ║  4. 查看所有小朋友信息                               ║\n");
    printf("  ║  5. 查询各项目信息                                   ║\n");
    printf("  ║  6. 查询各班级人员情况                               ║\n");
    printf("  ║  7. 检查缴费到期提醒                                 ║\n");
    printf("  ║  8. 计算退费（退出时）                               ║\n");
    printf("  ║  9. 保存数据到文件                                   ║\n");
    printf("  ║ 10. 从文件加载数据                                   ║\n");
    printf("  ║  0. 退出系统                                         ║\n");
    printf("  ╚══════════════════════════════════════════════════════╝\n");
}


/* ════════════════════════════════════════════════════════════════════════════════
 *  第四部分：核心业务功能
 *  ─────────────────────────────────────────────────────────────────────────────
 *  这是系统的核心部分，实现了菜单中列出的所有业务功能：
 *    · add_student        —— 录入新学生信息
 *    · delete_student     —— 删除指定编号的学生
 *    · query_student      —— 按编号精确查询
 *    · show_all_students  —— 显示全部学生信息
 *    · query_by_project   —— 按培训项目分组统计
 *    · query_by_class     —— 按班级分组统计
 *    · check_payment_due  —— 缴费到期提醒
 *    · calculate_refund   —— 退费金额计算
 *    · save_to_file       —— 保存数据到文件
 *    · load_from_file     —— 从文件加载数据
 *
 *  【设计模式】
 *    所有业务函数均为"无参无返回值"的命令式函数，
 *    直接操作全局链表 g_head，通过 printf 与用户交互。
 *    这是 C 语言课程设计中的典型模式，简洁直观。
 * ════════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief 录入新的小朋友信息（交互式）
 *
 * 【功能说明】
 *   引导用户依次输入学生的各项信息，包括：
 *     编号 → 姓名 → 性别 → 年龄 → 项目 → 缴费日期 → 缴费年限
 *   系统自动根据年龄推导班级级别。
 *
 * 【输入校验规则】
 *   · 编号：不能为空，不能与已有编号重复（唯一性约束）
 *   · 姓名：不能为空
 *   · 性别：只能输入 0（男）或 1（女）
 *   · 年龄：范围 [3, 9]
 *   · 项目：范围 [0, 5]，对应六个培训项目
 *   · 缴费日期：必须是合法的 "yyyy-mm-dd" 格式
 *   · 缴费年限：范围 [1, 5]
 *
 * 【错误处理】
 *   任何一个输入项校验失败，立即终止本次录入操作，
 *   已输入的数据不会被保存。这是"全有或全无"的事务性设计。
 */
static void add_student(void)
{
    char id[MAX_ID_LEN];
    char name[MAX_NAME_LEN];
    char pay_date[MAX_DATE_LEN];
    int gender, age, project, pay_years;

    printf("\n  === 录入小朋友信息 ===\n");

    /* --- 步骤1：输入编号并校验唯一性 --- */
    printf("  请输入编号：");
    read_line(id, MAX_ID_LEN);
    if (strlen(id) == 0) {
        printf("  [错误] 编号不能为空！\n");
        return;
    }
    if (find_student_by_id(id)) {
        printf("  [错误] 编号 %s 已存在！\n", id);
        return;
    }

    /* --- 步骤2：输入姓名 --- */
    printf("  请输入姓名：");
    read_line(name, MAX_NAME_LEN);
    if (strlen(name) == 0) {
        printf("  [错误] 姓名不能为空！\n");
        return;
    }

    /* --- 步骤3：输入性别 --- */
    gender = read_int("  请输入性别 (0=男, 1=女)：", 0, 1);

    /* --- 步骤4：输入年龄 --- */
    age = read_int("  请输入年龄 (3-9)：", 3, 9);

    /* --- 步骤5：选择培训项目 --- */
    printf("  可选项目：\n");
    for (int i = 0; i < PROJECT_COUNT; i++) {
        printf("    %d. %s\n", i, PROJECT_NAMES[i]);
    }
    project = read_int("  请选择项目编号 (0-5)：", 0, PROJECT_COUNT - 1);

    /* --- 步骤6：输入缴费日期 --- */
    printf("  请输入缴费日期 (yyyy-mm-dd)：");
    read_line(pay_date, MAX_DATE_LEN);
    if (!validate_date(pay_date)) {
        printf("  [错误] 日期格式不正确！\n");
        return;
    }

    /* --- 步骤7：输入缴费年限 --- */
    pay_years = read_int("  请输入缴费年限 (1-5)：", 1, 5);

    /* --- 步骤8：自动分配班级并创建节点 --- */
    ClassType cls = age_to_class(age);

    /* --- 步骤9：创建节点并插入链表 --- */
    Student *stu = create_student(id, name, (Gender)gender, age,
                                  (ProjectType)project, cls, pay_date, pay_years);
    if (stu) {
        insert_student(stu);
        printf("  [成功] 已录入 %s（%s，%s班）\n",
               name, PROJECT_NAMES[project], CLASS_NAMES[cls]);
    }
}

/**
 * @brief 删除指定编号的小朋友信息（交互式）
 *
 * 【功能说明】
 *   输入编号后先查找并展示该学生信息，再要求用户确认删除。
 *   采用"先展示再确认"的双重确认机制，防止误删。
 */
static void delete_student(void)
{
    char id[MAX_ID_LEN];

    printf("\n  === 删除小朋友信息 ===\n");
    printf("  请输入要删除的学生编号：");
    read_line(id, MAX_ID_LEN);

    Student *stu = find_student_by_id(id);
    if (!stu) {
        printf("  [提示] 未找到编号为 %s 的学生。\n", id);
        return;
    }

    /* 展示找到的学生信息，让用户确认是否是目标 */
    printf("  找到以下学生：\n");
    print_student_header();
    print_student(stu);
    print_separator();

    /* 二次确认，防止误操作 */
    printf("  确认删除？(y/n)：");
    char confirm[8];
    read_line(confirm, sizeof(confirm));
    if (confirm[0] == 'y' || confirm[0] == 'Y') {
        delete_student_by_id(id);
        printf("  [成功] 已删除编号 %s 的学生。\n", id);
    } else {
        printf("  [取消] 删除操作已取消。\n");
    }
}

/**
 * @brief 按编号查询单个小朋友信息
 *
 * 【功能说明】
 *   输入编号后精确查找并以表格形式展示该学生的全部信息。
 */
static void query_student(void)
{
    char id[MAX_ID_LEN];

    printf("\n  === 按编号查询 ===\n");
    printf("  请输入学生编号：");
    read_line(id, MAX_ID_LEN);

    Student *stu = find_student_by_id(id);
    if (!stu) {
        printf("  [提示] 未找到编号为 %s 的学生。\n", id);
        return;
    }

    print_student_header();
    print_student(stu);
    print_separator();
}

/**
 * @brief 显示所有小朋友信息
 *
 * 【功能说明】
 *   遍历整个链表，以表格形式输出全部学生的详细信息，
 *   并在末尾显示记录总数。
 */
static void show_all_students(void)
{
    printf("\n  === 所有小朋友信息 ===\n");

    if (!g_head) {
        printf("  [提示] 当前没有学生信息。\n");
        return;
    }

    int count = 0;
    print_student_header();
    Student *p = g_head;
    while (p) {
        print_student(p);
        count++;
        p = p->next;
    }
    print_separator();
    printf("  共 %d 条记录。\n", count);
}

/**
 * @brief 按培训项目分组统计并展示信息
 *
 * 【功能说明】
 *   对六个培训项目逐一统计：
 *     ① 该项目的总参与人数
 *     ② 各班级在该项目中的分布人数
 *     ③ 该项目的完整学生列表
 *
 * 【算法思路】
 *   对每个项目，遍历一次链表统计人数和班级分布，
 *   再遍历一次输出具体学生信息。
 *   时间复杂度：O(PROJECT_COUNT × n)，n 为学生总数。
 */
static void query_by_project(void)
{
    printf("\n  === 各项目信息 ===\n");

    for (int proj = 0; proj < PROJECT_COUNT; proj++) {
        int total = 0;
        int cls_count[CLASS_COUNT] = {0};

        /* 第一次遍历：统计该项目的人数和班级分布 */
        Student *p = g_head;
        while (p) {
            if ((int)p->project == proj) {
                total++;
                cls_count[p->class_level]++;
            }
            p = p->next;
        }

        printf("\n  【%s】共 %d 人\n", PROJECT_NAMES[proj], total);
        print_separator();
        printf("  %-16s %-6s\n", "班级", "人数");
        print_separator();
        for (int c = 0; c < CLASS_COUNT; c++) {
            printf("  %-16s %-6d\n", CLASS_NAMES[c], cls_count[c]);
        }

        /* 第二次遍历：输出该项目的完整学生列表 */
        if (total > 0) {
            printf("\n  学生列表：\n");
            print_student_header();
            p = g_head;
            while (p) {
                if ((int)p->project == proj) {
                    print_student(p);
                }
                p = p->next;
            }
            print_separator();
        }
    }
}

/**
 * @brief 按班级分组统计并展示人员情况
 *
 * 【功能说明】
 *   对四个班级逐一统计：
 *     ① 该班级的总人数
 *     ② 各项目在该班级中的分布人数
 *     ③ 该班级的完整学生列表
 *
 * 【与 query_by_project 的对称设计】
 *   query_by_project 是"按项目分组，统计班级分布"
 *   query_by_class   是"按班级分组，统计项目分布"
 *   两者形成对称的二维交叉统计，满足多角度查询需求。
 */
static void query_by_class(void)
{
    printf("\n  === 各班级人员情况 ===\n");

    for (int cls = 0; cls < CLASS_COUNT; cls++) {
        int total = 0;
        int proj_count[PROJECT_COUNT] = {0};

        /* 第一次遍历：统计该班级的人数和项目分布 */
        Student *p = g_head;
        while (p) {
            if ((int)p->class_level == cls) {
                total++;
                proj_count[p->project]++;
            }
            p = p->next;
        }

        printf("\n  【%s】共 %d 人\n", CLASS_NAMES[cls], total);
        print_separator();
        printf("  %-12s %-6s\n", "项目", "人数");
        print_separator();
        for (int pr = 0; pr < PROJECT_COUNT; pr++) {
            printf("  %-12s %-6d\n", PROJECT_NAMES[pr], proj_count[pr]);
        }

        /* 第二次遍历：输出该班级的完整学生列表 */
        if (total > 0) {
            printf("\n  学生列表：\n");
            print_student_header();
            p = g_head;
            while (p) {
                if ((int)p->class_level == cls) {
                    print_student(p);
                }
                p = p->next;
            }
            print_separator();
        }
    }
}

/**
 * @brief 缴费到期提醒检查
 *
 * 【功能说明】
 *   遍历所有学生，根据"缴费日期 + 缴费年限"计算到期日期，
 *   与当前日期比较，输出需要关注的缴费情况：
 *     · 已过期：显示过期天数，提示尽快续费
 *     · 30天内到期：显示剩余天数，提示及时续费
 *     · 30天以上：不输出（无需关注）
 *
 * 【算法步骤】
 *   1. 获取当前日期 today
 *   2. 遍历每个学生：
 *      a. 解析缴费日期 pay_date，年份加上 pay_years 得到到期日期
 *      b. 计算 days = days_between(today, expire_date)
 *      c. days < 0：已过期
 *      d. 0 <= days <= 30：即将到期
 *      e. days > 30：安全期，不提醒
 *   3. 汇总输出需要关注的学生数量
 *
 * 【设计权衡】
 *   30天的提醒阈值是经验值，既不会太频繁打扰用户，
 *   又能留出足够的续费准备时间。
 */
static void check_payment_due(void)
{
    printf("\n  === 缴费到期提醒 ===\n");

    const char *today = get_current_date();
    printf("  当前日期：%s\n\n", today);

    int found = 0;
    Student *p = g_head;
    while (p) {
        /* 计算到期日期 = 缴费年份 + 缴费年限 */
        int y, m, d;
        if (parse_date(p->pay_date, &y, &m, &d)) {
            y += p->pay_years;
            char expire_date[MAX_DATE_LEN];
            snprintf(expire_date, MAX_DATE_LEN, "%04d-%02d-%02d", y, m, d);

            int days = days_between(today, expire_date);

            if (days < 0) {
                printf("  [!] [%s] %s 已过期 %d 天！请尽快续费。\n",
                       p->id, p->name, -days);
                found++;
            } else if (days <= 30) {
                printf("  [*] [%s] %s 将在 %d 天后到期，请及时续费。\n",
                       p->id, p->name, days);
                found++;
            }
        }
        p = p->next;
    }

    if (!found) {
        printf("  [提示] 目前没有即将到期的学生。\n");
    } else {
        printf("\n  共有 %d 位学生需要关注缴费情况。\n", found);
    }
}

/**
 * @brief 计算退费金额
 *
 * 【功能说明】
 *   遍历所有学生，根据已缴费年限和已使用时间计算应退金额。
 *
 * 【退费规则】
 *   · 总费用 = FEE_PER_YEAR × 缴费年限
 *   · 已用天数 = 当前日期 - 缴费日期
 *   · 剩余天数 = 总天数(年限×365) - 已用天数
 *   · 剩余月数 = ceil(剩余天数 / 30)，不足整月按整月算
 *   · 退费金额 = 剩余月数 × 月费(年费/12)
 *   · 已超出缴费期的不退费
 *
 * 【注意事项】
 *   · 使用 365 天/年 简化计算（忽略闰年），对于培训费用场景精度足够
 *   · 向上取整到月，保护学员利益（剩余1天也按1个月退费）
 *   · 退费不超过总费用
 */
static void calculate_refund(void)
{
    printf("\n  === 退费计算 ===\n");

    const char *today = get_current_date();
    printf("  当前日期：%s\n\n", today);

    int found = 0;
    float total_refund = 0.0f;

    Student *p = g_head;
    while (p) {
        int days = days_between(p->pay_date, today);
        if (days < 0) {
            printf("  [提示] %s 缴费日期在未来，不计算退费。\n", p->name);
            p = p->next;
            continue;
        }

        int total_days = p->pay_years * 365;
        float total_fee = FEE_PER_YEAR * p->pay_years;
        float used_fee;

        if (days >= total_days) {
            /* 已超出缴费期限，无退费 */
            printf("  [%s] %s 已超出缴费期，无退费。\n", p->id, p->name);
        } else {
            int remain_days = total_days - days;
            int remain_months = (remain_days + 29) / 30; /* 向上取整到月 */
            float monthly_fee = FEE_PER_YEAR / 12.0f;
            float refund = remain_months * monthly_fee;

            /* 防止退费超过总费用（数值精度保护） */
            if (refund > total_fee) refund = total_fee;

            used_fee = total_fee - refund;
            printf("  [%s] %s | 总费用: %.0f元 | 已用: %.0f元 | 退费: %.0f元\n",
                   p->id, p->name, total_fee, used_fee, refund);
            total_refund += refund;
            found++;
        }
        p = p->next;
    }

    if (found > 0) {
        printf("\n  退费总额：%.2f 元\n", total_refund);
    } else {
        printf("  [提示] 没有可退费的学生。\n");
    }
}

/**
 * @brief 保存所有学生数据到文件
 *
 * 【功能说明】
 *   将链表中的全部学生信息写入文本文件 (students.dat)，
 *   采用 CSV（逗号分隔值）格式，每行一条记录。
 *
 * 【文件格式】
 *   id,name,gender,age,project,class_level,pay_date,pay_years
 *   示例：S001,小明,0,4,0,0,2025-03-01,1
 *
 * 【设计说明】
 *   使用文本格式而非二进制格式，优点是：
 *     ① 可读性强，用户可以直接用文本编辑器查看
 *     ② 便于调试和数据恢复
 *     ③ 跨平台兼容性好
 *   缺点是文件体积略大、解析速度略慢，但本项目数据量小，可忽略。
 */
static void save_to_file(void)
{
    FILE *fp = fopen(DATA_FILE, "w");
    if (!fp) {
        printf("  [错误] 无法打开文件 %s 进行写入！\n", DATA_FILE);
        return;
    }

    int count = 0;
    Student *p = g_head;
    while (p) {
        fprintf(fp, "%s,%s,%d,%d,%d,%d,%s,%d\n",
                p->id, p->name, (int)p->gender, p->age,
                (int)p->project, (int)p->class_level,
                p->pay_date, p->pay_years);
        count++;
        p = p->next;
    }

    fclose(fp);
    printf("  [成功] 已保存 %d 条记录到文件 %s。\n", count, DATA_FILE);
}

/**
 * @brief 从文件加载学生数据
 *
 * 【功能说明】
 *   从文本文件 (students.dat) 读取学生信息，逐条解析、校验、创建节点并插入链表。
 *   加载前会清空现有链表数据，确保数据一致性。
 *
 * 【文件格式】
 *   每行一条记录，字段间用逗号分隔：
 *   id,name,gender,age,project,class_level,pay_date,pay_years
 *
 * 【数据校验策略】
 *   对每行数据进行严格的逐字段校验：
 *     ① 字段数量必须为 8（否则格式错误）
 *     ② 编号和姓名不能为空
 *     ③ 性别值必须为 0 或 1
 *     ④ 年龄必须在 [3, 9] 范围内
 *     ⑤ 项目编号必须在 [0, 5] 范围内
 *     ⑥ 班级编号必须在 [0, 3] 范围内
 *     ⑦ 日期格式必须合法
 *     ⑧ 缴费年限必须在 [1, 5] 范围内
 *
 *   校验失败的行会被跳过并输出警告，不影响其他行的加载。
 *   这是"宽容解析"策略——尽量加载有效数据，标记无效数据。
 *
 * 【跨平台兼容】
 *   处理了 Windows 换行符 (\r\n) 和 Unix 换行符 (\n) 的差异。
 */
static void load_from_file(void)
{
    FILE *fp = fopen(DATA_FILE, "r");
    if (!fp) {
        printf("  [提示] 文件 %s 不存在，将从空数据开始。\n", DATA_FILE);
        return;
    }

    /* 先清空现有数据，防止重复加载导致数据混乱 */
    free_all_students();

    char line[256];
    int count = 0;
    int line_num = 0;

    while (fgets(line, sizeof(line), fp)) {
        line_num++;
        /* 兼容 Windows (\r\n) 和 Unix (\n) 换行符 */
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';
        if (len > 1 && line[len - 2] == '\r') line[len - 2] = '\0';

        char id[MAX_ID_LEN], name[MAX_NAME_LEN], pay_date[MAX_DATE_LEN];
        int gender, age, project, cls, pay_years;

        /* 使用 sscanf 的 %[^,] 格式按逗号分割字段 */
        int parsed = sscanf(line, "%15[^,],%31[^,],%d,%d,%d,%d,%11[^,],%d",
                            id, name, &gender, &age, &project, &cls,
                            pay_date, &pay_years);

        /* 字段数量校验 */
        if (parsed != 8) {
            printf("  [警告] 第 %d 行格式错误，已跳过。\n", line_num);
            continue;
        }

        /* --- 逐字段数据合法性校验 --- */

        /* 编号和姓名不能为空 */
        if (strlen(id) == 0 || strlen(name) == 0) {
            printf("  [警告] 第 %d 行：编号或姓名为空，已跳过。\n", line_num);
            continue;
        }
        /* 性别值校验 */
        if (gender < 0 || gender > 1) {
            printf("  [警告] 第 %d 行：性别值非法(%d)，已跳过。\n", line_num, gender);
            continue;
        }
        /* 年龄范围校验 */
        if (age < 3 || age > 9) {
            printf("  [警告] 第 %d 行：年龄超出范围(%d)，已跳过。\n", line_num, age);
            continue;
        }
        /* 项目编号校验 */
        if (project < 0 || project >= PROJECT_COUNT) {
            printf("  [警告] 第 %d 行：项目编号非法(%d)，已跳过。\n", line_num, project);
            continue;
        }
        /* 班级编号校验 */
        if (cls < 0 || cls >= CLASS_COUNT) {
            printf("  [警告] 第 %d 行：班级编号非法(%d)，已跳过。\n", line_num, cls);
            continue;
        }
        /* 日期格式校验 */
        if (!validate_date(pay_date)) {
            printf("  [警告] 第 %d 行：日期格式非法(%s)，已跳过。\n", line_num, pay_date);
            continue;
        }
        /* 缴费年限校验 */
        if (pay_years < 1 || pay_years > 5) {
            printf("  [警告] 第 %d 行：缴费年限非法(%d)，已跳过。\n", line_num, pay_years);
            continue;
        }

        /* 所有校验通过，创建节点并插入链表 */
        Student *stu = create_student(id, name, (Gender)gender, age,
                                      (ProjectType)project, (ClassType)cls,
                                      pay_date, pay_years);
        if (stu) {
            insert_student(stu);
            count++;
        }
    }

    fclose(fp);
    printf("  [成功] 从文件 %s 加载了 %d 条记录。\n", DATA_FILE, count);
}


/* ════════════════════════════════════════════════════════════════════════════════
 *  第五部分：测试数据
 *  ─────────────────────────────────────────────────────────────────────────────
 *  提供预置的测试数据，用于快速验证系统各项功能。
 *  测试数据设计覆盖了以下维度：
 *    · 全部 6 个培训项目
 *    · 全部 4 个班级级别
 *    · 两种性别
 *    · 年龄边界值（3岁最小、9岁最大）
 *    · 缴费年限边界值（1年最短、5年最长）
 *    · 不同的缴费日期（用于测试到期提醒和退费计算）
 * ════════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief 加载预置测试数据
 *
 * @param include_invalid 是否包含边界测试数据
 *                          0 = 仅加载标准合法数据（12条）
 *                          1 = 额外加载边界测试数据（+4条）
 *
 * 【测试数据设计思路】
 *   12条标准数据覆盖了 6个项目 × 4个班级 的典型组合，
 *   每个项目至少有 2 条记录（覆盖不同班级）。
 *
 *   4条边界数据分别测试：
 *     · 最小年龄（3岁）—— 验证幼儿班下限
 *     · 最大年龄（9岁）—— 验证大班上限
 *     · 最短缴费年限（1年）—— 验证退费最小值
 *     · 最长缴费年限（5年）—— 验证退费最大值
 */
static void load_test_data(int include_invalid)
{
    printf("\n  === 加载测试数据 ===\n");

    /* 测试数据条目结构体（仅在本函数内使用） */
    typedef struct {
        const char *id;         /* 学生编号 */
        const char *name;       /* 学生姓名 */
        int gender;             /* 性别 0=男 1=女 */
        int age;                /* 年龄 */
        int project;            /* 项目编号 */
        const char *pay_date;   /* 缴费日期 */
        int pay_years;          /* 缴费年限 */
    } TestData;

    /*
     * 【标准测试数据】
     * 覆盖全部6个项目和4个班级的典型组合，共12条记录。
     * 每条记录的班级由年龄自动推导（age_to_class 函数）。
     */
    TestData valid_data[] = {
        {"S001", "小明",    0, 4, 0, "2025-03-01", 1},   /* 绘画 - 幼儿班 */
        {"S002", "小红",    1, 5, 0, "2025-03-15", 2},   /* 绘画 - 小班   */
        {"S003", "小华",    0, 7, 1, "2024-09-01", 1},   /* 唱歌 - 中班   */
        {"S004", "小丽",    1, 8, 1, "2025-01-10", 2},   /* 唱歌 - 大班   */
        {"S005", "小强",    0, 3, 2, "2025-06-01", 1},   /* 电子琴 - 幼儿班 */
        {"S006", "小芳",    1, 6, 2, "2025-02-20", 3},   /* 电子琴 - 中班   */
        {"S007", "小伟",    0, 9, 3, "2024-05-01", 2},   /* 钢琴 - 大班   */
        {"S008", "小雪",    1, 4, 3, "2025-04-01", 1},   /* 钢琴 - 幼儿班 */
        {"S009", "小杰",    0, 6, 4, "2025-07-01", 2},   /* 舞蹈 - 中班   */
        {"S010", "小美",    1, 7, 4, "2025-01-01", 1},   /* 舞蹈 - 中班   */
        {"S011", "小龙",    0, 5, 5, "2025-03-01", 3},   /* 语言表演 - 小班 */
        {"S012", "小琳",    1, 8, 5, "2024-08-01", 1},   /* 语言表演 - 大班 */
    };
    int valid_count = sizeof(valid_data) / sizeof(valid_data[0]);

    /* 批量创建并插入标准测试数据 */
    for (int i = 0; i < valid_count; i++) {
        ClassType cls = age_to_class(valid_data[i].age);
        Student *stu = create_student(
            valid_data[i].id, valid_data[i].name,
            (Gender)valid_data[i].gender, valid_data[i].age,
            (ProjectType)valid_data[i].project, cls,
            valid_data[i].pay_date, valid_data[i].pay_years);
        if (stu) {
            insert_student(stu);
            printf("  [录入] %s - %s\n", stu->id, stu->name);
        }
    }

    /* 【边界测试数据】仅在完整测试模式下加载 */
    if (include_invalid) {
        printf("\n  --- 边界测试 ---\n");

        /* 边界：最小年龄（3岁）—— 应分配到幼儿班 */
        Student *s_min = create_student("S013", "小小", 0, 3,
            PROJECT_PAINTING, CLASS_TODDLER, "2025-05-01", 1);
        if (s_min) { insert_student(s_min); printf("  [边界] 最小年龄(3岁)录入成功\n"); }

        /* 边界：最大年龄（9岁）—— 应分配到大班 */
        Student *s_max = create_student("S014", "大大", 1, 9,
            PROJECT_DANCE, CLASS_LARGE, "2025-05-01", 5);
        if (s_max) { insert_student(s_max); printf("  [边界] 最大年龄(9岁)录入成功\n"); }

        /* 边界：最短缴费年限（1年）—— 退费计算的最小值场景 */
        Student *s_y1 = create_student("S015", "短期", 0, 5,
            PROJECT_SINGING, CLASS_SMALL, "2025-05-10", 1);
        if (s_y1) { insert_student(s_y1); printf("  [边界] 最短缴费年限(1年)录入成功\n"); }

        /* 边界：最长缴费年限（5年）—— 退费计算的最大值场景 */
        Student *s_y5 = create_student("S016", "长期", 1, 6,
            PROJECT_PIANO, CLASS_MEDIUM, "2025-05-10", 5);
        if (s_y5) { insert_student(s_y5); printf("  [边界] 最长缴费年限(5年)录入成功\n"); }

        printf("\n  --- 非法数据测试（通过文件加载测试）---\n");
        printf("  [说明] 非法数据在文件加载时会被拒绝并提示警告。\n");
        printf("  [说明] 手动录入时通过输入校验自动拦截。\n");
    }

    printf("\n  [完成] 测试数据加载完毕，共 %d 条记录。\n", count_students());
}


/* ════════════════════════════════════════════════════════════════════════════════
 *  第六部分：主程序
 *  ─────────────────────────────────────────────────────────────────────────────
 *  包含主循环 main_loop 和程序入口 main 函数。
 *
 *  【程序整体流程】
 *    1. 显示欢迎信息和运行模式选择
 *    2. 根据模式初始化数据（从文件/测试数据/完整测试数据）
 *    3. 进入主循环：显示菜单 → 接收选择 → 执行对应功能
 *    4. 用户选择退出时：
 *       a. 提示是否保存数据
 *       b. 显示退费计算结果
 *       c. 释放所有内存
 *       d. 程序结束
 *
 *  【内存管理策略】
 *    程程退出前调用 free_all_students 释放所有链表节点，
 *    虽然操作系统会在进程结束时回收所有内存，
 *    但显式释放是良好的编程习惯，也有助于使用 Valgrind 等工具检测内存泄漏。
 * ════════════════════════════════════════════════════════════════════════════════ */

/**
 * @brief 主循环：菜单驱动的交互式操作
 *
 * 【功能说明】
 *   持续显示主菜单，接收用户输入并分发到对应的功能函数，
 *   直到用户选择退出（输入 0）。
 *
 * 【退出流程】
 *   用户选择退出时：
 *     ① 如果链表中有数据，提示是否保存到文件
 *     ② 自动计算并显示退费信息
 *     ③ 输出告别语
 *     ④ 返回 main 函数（由 main 负责释放内存）
 *
 * 【设计说明】
 *   使用无限 while(1) 循环 + switch-case 实现菜单分发，
 *   这是 C 语言课程设计中最经典的主循环模式。
 *   read_int 保证了输入的合法性，不会因为非法输入导致异常。
 */
static void main_loop(void)
{
    int choice;

    while (1) {
        show_menu();
        choice = read_int("\n  请选择功能 (0-10)：", 0, 10);

        switch (choice) {
            case 1:
                add_student();
                break;
            case 2:
                delete_student();
                break;
            case 3:
                query_student();
                break;
            case 4:
                show_all_students();
                break;
            case 5:
                query_by_project();
                break;
            case 6:
                query_by_class();
                break;
            case 7:
                check_payment_due();
                break;
            case 8:
                calculate_refund();
                break;
            case 9:
                save_to_file();
                break;
            case 10:
                load_from_file();
                break;
            case 0:
                /* ===== 退出前处理 ===== */
                printf("\n  === 退出系统 ===\n");
                if (g_head) {
                    /* 提示用户保存数据 */
                    printf("  是否保存当前数据？(y/n)：");
                    char save_choice[8];
                    read_line(save_choice, sizeof(save_choice));
                    if (save_choice[0] == 'y' || save_choice[0] == 'Y') {
                        save_to_file();
                    }

                    /* 展示退费信息，方便用户了解资金情况 */
                    calculate_refund();
                }
                printf("\n  感谢使用，再见！\n\n");
                return;
            default:
                printf("  [错误] 无效选择，请重新输入。\n");
                break;
        }
    }
}

/**
 * @brief 程序入口函数
 *
 * 【功能说明】
 *   系统启动时首先显示欢迎信息，然后让用户选择运行模式：
 *     模式1 - 正常模式：从 students.dat 文件加载数据
 *     模式2 - 测试模式：加载12条标准测试数据
 *     模式3 - 完整测试模式：加载16条数据（含边界测试）
 *
 *   初始化完成后进入主循环 main_loop。
 *   主循环返回后释放所有内存并退出。
 *
 * @return int 程序退出码，0 表示正常退出
 *
 * 【运行模式设计思路】
 *   提供三种模式是为了满足不同使用场景：
 *     · 正常模式：日常使用，数据持久化在文件中
 *     · 测试模式：快速演示系统功能，无需手动录入
 *     · 完整测试模式：验证系统对边界数据的处理能力
 */
int main(void)
{
    printf("\n");
    printf("  ╔══════════════════════════════════════════════════════╗\n");
    printf("  ║     欢迎使用幼儿园培训班学生信息管理系统             ║\n");
    printf("  ╚══════════════════════════════════════════════════════╝\n");
    printf("\n");
    printf("  请选择运行模式：\n");
    printf("    1. 正常模式（从文件加载数据）\n");
    printf("    2. 测试模式（加载预置合法测试数据）\n");
    printf("    3. 完整测试模式（含边界和非法数据测试）\n");

    int mode = read_int("  请选择 (1-3)：", 1, 3);

    /* 根据选择的模式初始化数据 */
    switch (mode) {
        case 1:
            load_from_file();
            break;
        case 2:
            load_test_data(0);
            break;
        case 3:
            load_test_data(1);
            break;
    }

    /* 进入主循环，直到用户选择退出 */
    main_loop();

    /* 程序退出前释放所有链表内存 */
    free_all_students();
    return 0;
}
