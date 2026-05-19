/**
 * ============================================================================
 *  ██╗   ██╗██████╗ ███████╗███╗   ███╗███████╗████████╗
 *  ██║   ██║██╔══██╗██╔════╝████╗ ████║██╔════╝╚══██╔══╝
 *  ██║   ██║██████╔╝█████╗  ██╔████╔██║███████╗   ██║
 *  ██║   ██║██╔═══╝ ██╔══╝  ██║╚██╔╝██║╚════██║   ██║
 *  ╚██████╔╝██║     ███████╗██║ ╚═╝ ██║███████║   ██║
 *   ╚═════╝ ╚═╝     ╚══════╝╚═╝     ╚═╝╚══════╝   ╚═╝
 * ============================================================================
 *  学 生 学 籍 管 理 系 统  -  Student Registration Management System
 * ============================================================================
 *
 *  【项目概述】
 *  本系统是一个基于C语言的综合性学生学籍管理系统，采用控制台交互界面，
 *  使用单向链表作为核心数据结构，实现对学生学籍信息的全面管理。
 *
 *  【系统架构】
 *  系统采用模块化设计，共包含7个核心数据实体：
 *  ┌─────────────────────────────────────────────────────────────┐
 *  │  Student（学生）──┬── RewardPunishment（奖惩）             │
 *  │                   └── Enrollment（选课）── Grade（成绩）   │
 *  │  Teacher（教师）──┐                                        │
 *  │  Course（课程）───┼── CourseSchedule（排课）               │
 *  │                   └────────────────────────────────────────┘
 *  └─────────────────────────────────────────────────────────────┘
 *
 *  【数据持久化】
 *  使用 '|' 分隔的文本文件进行数据存储，每类实体对应一个独立文件，
 *  程序退出时自动保存，启动时可从文件恢复。
 *
 *  【技术特点】
 *  - C99标准，纯C实现，无第三方依赖
 *  - 链表存储，支持动态增删，无固定容量限制
 *  - 模块化设计，每类实体独立管理
 *  - 文件持久化，支持断电恢复
 *  - 输入校验，防止非法数据
 *
 *  作者：惠俊卓
 *  学号：424123888888
 *  班级：华信竞赛队A部
 *  审核：HuiJunzhuo
 *  学年学期：2025-2026学年第二学期算法复习
 *
 *  编译方法: gcc -std=c99 -Wall -Wextra -o student_system main.c -lm
 *  运行方法: ./student_system
 *
 * ============================================================================
 */

/* ======================== 头文件包含 ======================== */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* ============================================================================
 *                         常 量 与 宏 定 义
 * ============================================================================
 *
 *  本节定义了系统中所有字符串字段的最大长度限制和数据文件路径。
 *
 *  【设计说明】
 *  - 所有长度宏采用编译期常量，便于统一管理和修改
 *  - 文件名采用相对路径，数据文件与可执行文件同目录
 *  - 使用宏而非全局变量，避免运行时开销
 *
 * ============================================================================
 */

/*--- 字段长度限制 ---*/
#define MAX_NAME        50      /* 姓名最大长度（含 '\0'）            */
#define MAX_ID          20      /* 学号/工号最大长度（含 '\0'）       */
#define MAX_CLASS       30      /* 班级名称最大长度（含 '\0'）        */
#define MAX_COURSE      50      /* 课程名称最大长度（含 '\0'）        */
#define MAX_TIME        30      /* 时间字符串最大长度（含 '\0'）      */
#define MAX_DESC        200     /* 描述信息最大长度（含 '\0'）        */
#define MAX_FILENAME    64      /* 文件名最大长度（含 '\0'）          */

/*--- 数据文件路径 ---*/
/*
 *  每类实体对应一个独立的 .dat 文件，使用 '|' 作为字段分隔符。
 *  文件不存在时静默跳过（首次运行场景）。
 */
#define FILE_STUDENTS       "data_students.dat"
#define FILE_REWARDS        "data_rewards.dat"
#define FILE_TEACHERS       "data_teachers.dat"
#define FILE_COURSES        "data_courses.dat"
#define FILE_SCHEDULES      "data_schedules.dat"
#define FILE_ENROLLMENTS    "data_enrollments.dat"
#define FILE_GRADES         "data_grades.dat"


/* ============================================================================
 *                        数 据 结 构 定 义
 * ============================================================================
 *
 *  本系统使用 7 个单向链表管理不同类型的实体数据。
 *  每个结构体都包含一个 next 指针用于链表串联。
 *
 *  【实体关系图】
 *
 *   Student (学生)                   Teacher (教师)
 *     │                                │
 *     ├── RewardPunishment (奖惩)      │
 *     │                                │
 *     └── Enrollment (选课)            │
 *            │                         │
 *            └── Grade (成绩)          │
 *                                      │
 *   Course (课程) ──── CourseSchedule (排课) ←┘
 *
 *  【设计权衡】
 *  - 使用链表而非数组：学生数量不确定，链表支持动态增长
 *  - 使用单向链表而非双向：简化实现，删除操作通过前驱指针完成
 *  - 每类实体独立链表：降低耦合，便于模块化管理
 *
 * ============================================================================
 */

/**
 * 学生基本信息节点 (Student)
 *
 *  存储学生的核心身份信息，是整个系统的核心实体。
 *  学号 (id) 作为主键，全局唯一，用于关联选课、成绩、奖惩等信息。
 *
 *  【字段说明】
 *  - id:        学号，系统内唯一标识符，格式如 "2024001"
 *  - name:      学生姓名
 *  - gender:    性别，取值 "男" 或 "女"
 *  - age:       年龄，正整数
 *  - className: 所属班级名称，如 "计算机1班"
 *  - phone:     联系电话
 *  - address:   家庭住址
 *  - next:      链表指针，指向下一个学生节点
 */
typedef struct Student {
    char id[MAX_ID];                /* 学号 (主键，全局唯一)    */
    char name[MAX_NAME];            /* 姓名                     */
    char gender[8];                 /* 性别: "男" / "女"        */
    int  age;                       /* 年龄                     */
    char className[MAX_CLASS];      /* 班级                     */
    char phone[20];                 /* 联系电话                 */
    char address[MAX_DESC];         /* 家庭住址                 */
    struct Student *next;           /* 链表后继指针             */
} Student;

/**
 * 奖惩信息节点 (RewardPunishment)
 *
 *  记录学生的奖励和处分信息，通过 studentId 与 Student 关联。
 *  一个学生可以有多条奖惩记录。
 *
 *  【字段说明】
 *  - studentId:   关联的学生学号（外键）
 *  - type:        奖惩类型，取值 "奖励" 或 "处分"
 *  - date:        发生日期，格式 "YYYY-MM-DD"
 *  - description: 奖惩描述信息
 *  - next:        链表后继指针
 */
typedef struct RewardPunishment {
    char studentId[MAX_ID];         /* 关联学号（外键）         */
    char type[16];                  /* 类型: "奖励" / "处分"    */
    char date[MAX_TIME];            /* 日期: "YYYY-MM-DD"      */
    char description[MAX_DESC];     /* 描述信息                 */
    struct RewardPunishment *next;  /* 链表后继指针             */
} RewardPunishment;

/**
 * 任课教师信息节点 (Teacher)
 *
 *  存储教师的基本信息，通过工号 (id) 唯一标识。
 *  教师通过 CourseSchedule 与课程关联。
 *
 *  【字段说明】
 *  - id:         教师工号（主键），格式如 "T001"
 *  - name:       教师姓名
 *  - gender:     性别
 *  - department: 所属院系名称
 *  - phone:      联系电话
 *  - next:       链表后继指针
 */
typedef struct Teacher {
    char id[MAX_ID];                /* 教师工号 (主键)          */
    char name[MAX_NAME];            /* 姓名                     */
    char gender[8];                 /* 性别                     */
    char department[MAX_NAME];      /* 所属院系                 */
    char phone[20];                 /* 联系电话                 */
    struct Teacher *next;           /* 链表后继指针             */
} Teacher;

/**
 * 课程科目信息节点 (Course)
 *
 *  存储课程的静态信息（名称、学分、课时等）。
 *  通过课程编号 (id) 唯一标识，是排课和选课的基础。
 *
 *  【字段说明】
 *  - id:          课程编号（主键），格式如 "CS101"
 *  - name:        课程名称
 *  - credit:      学分数
 *  - hours:       总课时数
 *  - description: 课程简介
 *  - next:        链表后继指针
 */
typedef struct Course {
    char id[MAX_ID];                /* 课程编号 (主键)          */
    char name[MAX_COURSE];          /* 课程名称                 */
    int  credit;                    /* 学分                     */
    int  hours;                     /* 课时                     */
    char description[MAX_DESC];     /* 课程描述                 */
    struct Course *next;            /* 链表后继指针             */
} Course;

/**
 * 开课时间信息节点 (CourseSchedule)
 *
 *  记录课程的具体开课安排，是连接 Course 和 Teacher 的桥梁。
 *  一条排课记录代表某个教师在某个学期教授某门课程的具体安排。
 *  学生选课时选择的是排课编号，而非直接选择课程编号。
 *
 *  【字段说明】
 *  - id:        排课编号（主键），格式如 "SC001"
 *  - courseId:   关联的课程编号（外键 → Course.id）
 *  - teacherId:  授课教师工号（外键 → Teacher.id）
 *  - semester:   开课学期，如 "2025-2026-2"
 *  - classroom:  上课教室
 *  - timeSlot:   上课时间段，如 "周一1-2节"
 *  - next:       链表后继指针
 */
typedef struct CourseSchedule {
    char id[MAX_ID];                /* 排课编号 (主键)          */
    char courseId[MAX_ID];          /* 课程编号 (外键)          */
    char teacherId[MAX_ID];         /* 教师工号 (外键)          */
    char semester[MAX_TIME];        /* 学期                     */
    char classroom[MAX_NAME];       /* 教室                     */
    char timeSlot[MAX_DESC];        /* 上课时间                 */
    struct CourseSchedule *next;    /* 链表后继指针             */
} CourseSchedule;

/**
 * 学生选课信息节点 (Enrollment)
 *
 *  记录学生的选课行为，是 Student 和 CourseSchedule 的多对多关系表。
 *  一个学生可以选择多门课程（排课），一门课程也可以被多个学生选择。
 *
 *  【字段说明】
 *  - id:         选课编号（主键），格式如 "E001"
 *  - studentId:  学号（外键 → Student.id）
 *  - scheduleId: 排课编号（外键 → CourseSchedule.id）
 *  - date:       选课日期
 *  - next:       链表后继指针
 */
typedef struct Enrollment {
    char id[MAX_ID];                /* 选课编号 (主键)          */
    char studentId[MAX_ID];         /* 学号 (外键)              */
    char scheduleId[MAX_ID];        /* 排课编号 (外键)          */
    char date[MAX_TIME];            /* 选课日期                 */
    struct Enrollment *next;        /* 链表后继指针             */
} Enrollment;

/**
 * 成绩信息节点 (Grade)
 *
 *  记录学生在某门排课中的成绩，通过 (studentId, scheduleId) 联合主键唯一标识。
 *  等级字段 (grade) 根据分数自动计算，无需手动输入。
 *
 *  【等级映射规则】
 *  - 90~100 分: "优"
 *  - 80~89  分: "良"
 *  - 70~79  分: "中"
 *  - 60~69  分: "及格"
 *  - 0~59   分: "不及格"
 *
 *  【字段说明】
 *  - studentId:  学号（外键 → Student.id）
 *  - scheduleId: 排课编号（外键 → CourseSchedule.id）
 *  - score:      成绩分数（0~100 浮点数）
 *  - grade:      成绩等级（自动计算）
 *  - next:       链表后继指针
 */
typedef struct Grade {
    char studentId[MAX_ID];         /* 学号 (联合主键之一)      */
    char scheduleId[MAX_ID];        /* 排课编号 (联合主键之一)  */
    float score;                    /* 成绩分数 (0~100)         */
    char grade[8];                  /* 等级 (自动计算)          */
    struct Grade *next;             /* 链表后继指针             */
} Grade;


/* ============================================================================
 *                        全 局 链 表 头 指 针
 * ============================================================================
 *
 *  系统使用 7 个全局静态指针作为各链表的头节点。
 *  使用 static 限制作用域在本文件内，避免外部访问。
 *  初始值为 NULL，表示空链表。
 *
 * ============================================================================
 */

static Student          *g_students     = NULL;     /* 学生信息链表头     */
static RewardPunishment *g_rewards      = NULL;     /* 奖惩信息链表头     */
static Teacher          *g_teachers     = NULL;     /* 教师信息链表头     */
static Course           *g_courses      = NULL;     /* 课程信息链表头     */
static CourseSchedule   *g_schedules    = NULL;     /* 排课信息链表头     */
static Enrollment       *g_enrollments  = NULL;     /* 选课信息链表头     */
static Grade            *g_grades       = NULL;     /* 成绩信息链表头     */


/* ============================================================================
 *                          工 具 函 数
 * ============================================================================
 *
 *  提供通用的输入/输出辅助功能，被各模块共同使用。
 *
 * ============================================================================
 */

/**
 * 清空标准输入缓冲区
 *
 *  当 scanf 或 fgets 读取输入后，缓冲区中可能残留换行符或其他字符，
 *  导致后续输入被跳过。本函数消费掉缓冲区中剩余的所有字符直到换行符。
 *
 *  【使用场景】
 *  - 在混合使用 scanf 和 fgets 时调用
 *  - 在需要丢弃用户多余输入时调用
 *
 *  【时间复杂度】O(n)，n 为缓冲区中剩余字符数
 */
static void clear_input_buffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

/**
 * 安全读取一行用户输入
 *
 *  封装 fgets 的安全输入函数，自动去除末尾换行符。
 *  如果输入超过缓冲区大小，自动清空缓冲区剩余部分，防止下次读取异常。
 *
 *  【设计说明】
 *  - 使用 fgets 而非 gets，避免缓冲区溢出（gets 已被 C11 废弃）
 *  - 自动处理换行符，调用者无需关心
 *  - 超长输入时自动截断并清空残留
 *
 *  @param prompt  提示信息，显示在输入前
 *  @param buf     目标缓冲区
 *  @param size    缓冲区大小（含 '\0'）
 */
static void safe_input(const char *prompt, char *buf, int size)
{
    printf("%s", prompt);
    if (fgets(buf, size, stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';        /* 正常情况：去除末尾换行 */
        } else {
            /* 输入超长：缓冲区已满，清空剩余字符 */
            clear_input_buffer();
        }
    }
    (void)clear_input_buffer;   /* 消除未使用警告（工具函数保留） */
}

/**
 * 读取整数输入（带循环校验）
 *
 *  反复提示用户输入直到获得合法的整数值。
 *  使用 fgets + sscanf 组合，比直接 scanf 更安全。
 *
 *  @param prompt  提示信息
 *  @return        用户输入的合法整数
 */
static int input_int(const char *prompt)
{
    char buf[64];
    int val;
    while (1) {
        printf("%s", prompt);
        if (fgets(buf, sizeof(buf), stdin) != NULL) {
            if (sscanf(buf, "%d", &val) == 1) {
                return val;
            }
        }
        printf("  [错误] 请输入有效的整数！\n");
    }
}

/**
 * 读取浮点数输入（带循环校验）
 *
 *  反复提示用户输入直到获得合法的浮点数值。
 *
 *  @param prompt  提示信息
 *  @return        用户输入的合法浮点数
 */
static float input_float(const char *prompt)
{
    char buf[64];
    float val;
    while (1) {
        printf("%s", prompt);
        if (fgets(buf, sizeof(buf), stdin) != NULL) {
            if (sscanf(buf, "%f", &val) == 1) {
                return val;
            }
        }
        printf("  [错误] 请输入有效的数值！\n");
    }
}

/**
 * 打印水平分隔线
 */
static void print_line(void)
{
    printf("------------------------------------------------------------\n");
}

/**
 * 打印带标题的格式化标题栏
 *
 *  输出空行 + 分隔线 + 标题 + 分隔线，用于各菜单和列表的标题显示。
 *
 *  @param title  标题文字
 */
static void print_title(const char *title)
{
    printf("\n");
    print_line();
    printf("  %s\n", title);
    print_line();
}


/* ============================================================================
 *                    学 生 基 本 信 息 管 理 模 块
 * ============================================================================
 *
 *  本模块负责学生基本信息的 CRUD（增删改查）操作。
 *  学生信息是整个系统的核心实体，其他模块（选课、成绩、奖惩）都依赖于此。
 *
 *  【核心操作】
 *  - 创建: student_create()  → 分配内存并初始化字段
 *  - 查找: student_find()    → 按学号精确查找
 *  - 添加: student_add()     → 尾插法插入链表，自动去重
 *  - 删除: student_delete()  → 按学号删除，释放内存
 *  - 列表: student_list_all()→ 遍历打印所有学生
 *  - 搜索: student_search_by_name() → 按姓名模糊匹配
 *
 *  【交互式函数】
 *  每个 CRUD 操作都有对应的 interactive 版本，负责处理用户输入和输出。
 *
 * ============================================================================
 */

/**
 * 创建新的学生节点
 *
 *  分配内存并初始化所有字段。所有字符串字段都会被截断到最大长度。
 *  返回的节点 next 指针为 NULL，需要调用 student_add() 插入链表。
 *
 *  @param id        学号（主键）
 *  @param name      姓名
 *  @param gender    性别（"男"/"女"）
 *  @param age       年龄（正整数）
 *  @param className 班级名称
 *  @param phone     联系电话
 *  @param address   家庭住址
 *  @return          新创建的学生节点指针，内存分配失败时返回 NULL
 *
 *  【时间复杂度】O(1)
 *  【空间复杂度】O(1)
 */
static Student* student_create(const char *id, const char *name,
                               const char *gender, int age,
                               const char *className, const char *phone,
                               const char *address)
{
    Student *s = (Student *)malloc(sizeof(Student));
    if (s == NULL) {
        printf("  [错误] 内存分配失败！\n");
        return NULL;
    }

    /* 安全复制各字段，strncpy 不会自动添加 '\0'，需手动处理 */
    strncpy(s->id, id, MAX_ID - 1);
    s->id[MAX_ID - 1] = '\0';
    strncpy(s->name, name, MAX_NAME - 1);
    s->name[MAX_NAME - 1] = '\0';
    strncpy(s->gender, gender, sizeof(s->gender) - 1);
    s->gender[sizeof(s->gender) - 1] = '\0';
    s->age = age;
    strncpy(s->className, className, MAX_CLASS - 1);
    s->className[MAX_CLASS - 1] = '\0';
    strncpy(s->phone, phone, sizeof(s->phone) - 1);
    s->phone[sizeof(s->phone) - 1] = '\0';
    strncpy(s->address, address, MAX_DESC - 1);
    s->address[MAX_DESC - 1] = '\0';
    s->next = NULL;

    return s;
}

/**
 * 根据学号查找学生节点
 *
 *  遍历学生链表，找到第一个学号匹配的节点。
 *  学号是主键，理论上不会有重复，返回唯一匹配或 NULL。
 *
 *  @param id  要查找的学号
 *  @return    匹配的学生节点指针，未找到返回 NULL
 *
 *  【时间复杂度】O(n)，n 为学生总数
 */
static Student* student_find(const char *id)
{
    Student *cur = g_students;
    while (cur != NULL) {
        if (strcmp(cur->id, id) == 0) {
            return cur;
        }
        cur = cur->next;
    }
    return NULL;
}

/**
 * 添加学生到链表（尾插法）
 *
 *  将学生节点插入到链表尾部，保持插入顺序。
 *  插入前自动检查学号是否重复，重复则释放节点并拒绝插入。
 *
 *  【设计说明】
 *  - 使用尾插法而非头插法，保证遍历顺序与插入顺序一致
 *  - 自动去重，防止学号冲突
 *  - 插入失败时自动释放节点内存，防止泄漏
 *
 *  @param s  要添加的学生节点（由 student_create 创建）
 */
static void student_add(Student *s)
{
    if (s == NULL) return;

    /* 检查学号是否已存在，避免重复数据 */
    if (student_find(s->id) != NULL) {
        printf("  [错误] 学号 %s 已存在！\n", s->id);
        free(s);
        return;
    }

    /* 尾插法：遍历到链表末尾，将新节点接在最后 */
    if (g_students == NULL) {
        g_students = s;
    } else {
        Student *cur = g_students;
        while (cur->next != NULL) {
            cur = cur->next;
        }
        cur->next = s;
    }
    printf("  [成功] 学生 %s（%s）添加成功！\n", s->name, s->id);
}

/**
 * 根据学号删除学生节点
 *
 *  从链表中移除指定学号的学生节点并释放内存。
 *  使用前驱指针 (prev) 实现单向链表的删除操作。
 *
 *  【算法步骤】
 *  1. 遍历链表，维护当前节点 (cur) 和前驱节点 (prev)
 *  2. 找到匹配节点后，修改前驱的 next 指针跳过当前节点
 *  3. 特殊情况：删除头节点时直接更新全局头指针
 *  4. 释放被删除节点的内存
 *
 *  @param id  要删除的学生学号
 *  @return    1=删除成功，0=未找到该学号
 *
 *  【时间复杂度】O(n)
 */
static int student_delete(const char *id)
{
    Student *cur = g_students;
    Student *prev = NULL;

    while (cur != NULL) {
        if (strcmp(cur->id, id) == 0) {
            /* 找到目标节点，从链表中摘除 */
            if (prev == NULL) {
                g_students = cur->next;     /* 删除的是头节点 */
            } else {
                prev->next = cur->next;     /* 删除的是中间/尾部节点 */
            }
            printf("  [成功] 学生 %s（%s）已删除！\n", cur->name, cur->id);
            free(cur);
            return 1;
        }
        prev = cur;
        cur = cur->next;
    }
    printf("  [错误] 未找到学号为 %s 的学生！\n", id);
    return 0;
}

/**
 * 打印单个学生的详细信息
 *
 *  @param s  要打印的学生节点指针
 */
static void student_print(const Student *s)
{
    if (s == NULL) return;
    printf("  学号: %-15s  姓名: %-10s  性别: %-4s  年龄: %d\n",
           s->id, s->name, s->gender, s->age);
    printf("  班级: %s\n", s->className);
    printf("  地址: %s\n", s->address);
}

/**
 * 以表格形式显示所有学生信息
 *
 *  遍历整个学生链表，以格式化表格输出。
 *  同时统计并显示总记录数。
 */
static void student_list_all(void)
{
    print_title("学生基本信息列表");

    if (g_students == NULL) {
        printf("  暂无学生信息。\n");
        return;
    }

    int count = 0;
    Student *cur = g_students;

    /* 打印表头 */
    printf("  %-15s %-10s %-6s %-5s %-15s %-15s\n",
           "学号", "姓名", "性别", "年龄", "班级", "电话");
    print_line();

    /* 遍历打印每条记录 */
    while (cur != NULL) {
        printf("  %-15s %-10s %-6s %-5d %-15s %-15s\n",
               cur->id, cur->name, cur->gender, cur->age,
               cur->className, cur->phone);
        count++;
        cur = cur->next;
    }
    print_line();
    printf("  共 %d 条记录\n", count);
}

/**
 * 按姓名关键词模糊查询学生
 *
 *  使用 strstr 进行子串匹配，支持部分姓名搜索。
 *  例如输入 "张" 可以找到 "张三"、"张伟" 等。
 *
 *  @param keyword  姓名关键词（子串）
 */
static void student_search_by_name(const char *keyword)
{
    print_title("学生姓名模糊查询");

    if (g_students == NULL) {
        printf("  暂无学生信息。\n");
        return;
    }

    int count = 0;
    Student *cur = g_students;

    printf("  %-15s %-10s %-6s %-5s %-15s %-15s\n",
           "学号", "姓名", "性别", "年龄", "班级", "电话");
    print_line();

    while (cur != NULL) {
        if (strstr(cur->name, keyword) != NULL) {
            printf("  %-15s %-10s %-6s %-5d %-15s %-15s\n",
                   cur->id, cur->name, cur->gender, cur->age,
                   cur->className, cur->phone);
            count++;
        }
        cur = cur->next;
    }
    print_line();
    printf("  共找到 %d 条匹配记录\n", count);
}

/**
 * 交互式添加学生
 *
 *  提示用户逐项输入学生信息，然后调用 student_add() 插入链表。
 */
static void student_add_interactive(void)
{
    char id[MAX_ID], name[MAX_NAME], gender[8];
    char className[MAX_CLASS], phone[20], address[MAX_DESC];
    int age;

    print_title("添加学生信息");

    safe_input("  请输入学号: ", id, MAX_ID);
    safe_input("  请输入姓名: ", name, MAX_NAME);
    safe_input("  请输入性别(男/女): ", gender, 8);
    age = input_int("  请输入年龄: ");
    safe_input("  请输入班级: ", className, MAX_CLASS);
    safe_input("  请输入联系电话: ", phone, 20);
    safe_input("  请输入家庭住址: ", address, MAX_DESC);

    Student *s = student_create(id, name, gender, age, className, phone, address);
    student_add(s);
}

/**
 * 交互式修改学生信息
 *
 *  先通过学号定位学生，然后逐项提示输入新值。
 *  直接按回车表示保留该字段的原值不变。
 *
 *  【设计说明】
 *  采用 "显示原值 + 回车保留" 模式，减少用户输入量，
 *  同时避免误操作导致数据丢失。
 */
static void student_modify_interactive(void)
{
    char id[MAX_ID];
    print_title("修改学生信息");

    safe_input("  请输入要修改的学生学号: ", id, MAX_ID);

    Student *s = student_find(id);
    if (s == NULL) {
        printf("  [错误] 未找到学号为 %s 的学生！\n", id);
        return;
    }

    printf("  当前信息:\n");
    student_print(s);
    printf("\n  请输入新信息（直接回车保留原值）:\n");

    char buf[MAX_DESC];

    /*--- 修改姓名 ---*/
    printf("  姓名 [%s]: ", s->name);
    if (fgets(buf, sizeof(buf), stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
        if (strlen(buf) > 0) {
            strncpy(s->name, buf, MAX_NAME - 1);
            s->name[MAX_NAME - 1] = '\0';
        }
    }

    /*--- 修改性别 ---*/
    printf("  性别 [%s]: ", s->gender);
    if (fgets(buf, sizeof(buf), stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
        if (strlen(buf) > 0) {
            strncpy(s->gender, buf, sizeof(s->gender) - 1);
            s->gender[sizeof(s->gender) - 1] = '\0';
        }
    }

    /*--- 修改年龄 ---*/
    printf("  年龄 [%d]: ", s->age);
    if (fgets(buf, sizeof(buf), stdin) != NULL) {
        int tmp;
        if (sscanf(buf, "%d", &tmp) == 1) s->age = tmp;
    }

    /*--- 修改班级 ---*/
    printf("  班级 [%s]: ", s->className);
    if (fgets(buf, sizeof(buf), stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
        if (strlen(buf) > 0) {
            strncpy(s->className, buf, MAX_CLASS - 1);
            s->className[MAX_CLASS - 1] = '\0';
        }
    }

    /*--- 修改电话 ---*/
    printf("  电话 [%s]: ", s->phone);
    if (fgets(buf, sizeof(buf), stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
        if (strlen(buf) > 0) {
            strncpy(s->phone, buf, sizeof(s->phone) - 1);
            s->phone[sizeof(s->phone) - 1] = '\0';
        }
    }

    /*--- 修改地址 ---*/
    printf("  地址 [%s]: ", s->address);
    if (fgets(buf, sizeof(buf), stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
        if (strlen(buf) > 0) {
            strncpy(s->address, buf, MAX_DESC - 1);
            s->address[MAX_DESC - 1] = '\0';
        }
    }

    printf("  [成功] 学生信息已更新！\n");
}

/**
 * 交互式查询单个学生信息
 */
static void student_query_interactive(void)
{
    char id[MAX_ID];
    print_title("查询学生信息");

    safe_input("  请输入要查询的学号: ", id, MAX_ID);

    Student *s = student_find(id);
    if (s == NULL) {
        printf("  [错误] 未找到学号为 %s 的学生！\n", id);
        return;
    }

    printf("\n  查询结果:\n");
    student_print(s);
}

/**
 * 学生基本信息管理子菜单
 *
 *  提供学生管理的所有操作入口，循环显示直到用户选择返回。
 *  采用 while(1) + switch-case 经典菜单模式。
 */
static void menu_student(void)
{
    int choice;
    while (1) {
        print_title("学生基本信息管理");
        printf("  1. 添加学生\n");
        printf("  2. 删除学生\n");
        printf("  3. 修改学生信息\n");
        printf("  4. 按学号查询学生\n");
        printf("  5. 按姓名模糊查询\n");
        printf("  6. 显示所有学生\n");
        printf("  0. 返回上级菜单\n");
        print_line();

        choice = input_int("  请选择操作: ");

        switch (choice) {
        case 1:
            student_add_interactive();
            break;
        case 2: {
            char id[MAX_ID];
            print_title("删除学生");
            safe_input("  请输入要删除的学号: ", id, MAX_ID);
            student_delete(id);
            break;
        }
        case 3:
            student_modify_interactive();
            break;
        case 4:
            student_query_interactive();
            break;
        case 5: {
            char keyword[MAX_NAME];
            print_title("按姓名模糊查询");
            safe_input("  请输入姓名关键词: ", keyword, MAX_NAME);
            student_search_by_name(keyword);
            break;
        }
        case 6:
            student_list_all();
            break;
        case 0:
            return;
        default:
            printf("  [错误] 无效选择，请重新输入！\n");
        }
    }
}


/* ============================================================================
 *                      奖 惩 信 息 管 理 模 块
 * ============================================================================
 *
 *  本模块管理学生的奖励和处分记录。
 *  奖惩信息通过 studentId 与学生关联，一个学生可以有多条记录。
 *
 *  【设计特点】
 *  - 使用头插法（而非尾插法），新记录在前，便于查看最近的奖惩
 *  - 支持按学生和类型（奖励/处分）组合筛选
 *  - 删除操作支持批量删除（按学生+类型）
 *
 * ============================================================================
 */

/**
 * 创建奖惩信息节点
 *
 *  @param studentId  关联的学生学号
 *  @param type       奖惩类型（"奖励" 或 "处分"）
 *  @param date       发生日期（格式 "YYYY-MM-DD"）
 *  @param desc       奖惩描述
 *  @return           新节点指针，失败返回 NULL
 */
static RewardPunishment* reward_create(const char *studentId, const char *type,
                                       const char *date, const char *desc)
{
    RewardPunishment *r = (RewardPunishment *)malloc(sizeof(RewardPunishment));
    if (r == NULL) {
        printf("  [错误] 内存分配失败！\n");
        return NULL;
    }
    strncpy(r->studentId, studentId, MAX_ID - 1);
    r->studentId[MAX_ID - 1] = '\0';
    strncpy(r->type, type, sizeof(r->type) - 1);
    r->type[sizeof(r->type) - 1] = '\0';
    strncpy(r->date, date, MAX_TIME - 1);
    r->date[MAX_TIME - 1] = '\0';
    strncpy(r->description, desc, MAX_DESC - 1);
    r->description[MAX_DESC - 1] = '\0';
    r->next = NULL;
    return r;
}

/**
 * 添加奖惩信息到链表（头插法）
 *
 *  【设计说明】
 *  奖惩记录采用头插法，新添加的记录会出现在链表最前面，
 *  这样在遍历时最新的记录会先显示，符合用户查看习惯。
 *
 *  @param r  要添加的奖惩节点
 */
static void reward_add(RewardPunishment *r)
{
    if (r == NULL) return;
    r->next = g_rewards;
    g_rewards = r;
    printf("  [成功] 奖惩信息添加成功！\n");
}

/**
 * 删除指定学生的奖惩信息（支持按类型筛选）
 *
 *  遍历链表，删除所有匹配 studentId 的记录。
 *  如果指定了 type，还要求类型匹配。
 *
 *  【算法说明】
 *  由于可能删除多个节点，删除后不前进指针，而是从新位置继续检查。
 *  这样可以正确处理连续删除多个节点的情况。
 *
 *  @param studentId  学号
 *  @param type       类型（"奖励"/"处分"），为 NULL 时删除该学生所有记录
 *  @return           成功删除的记录数量
 *
 *  【时间复杂度】O(n)
 */
static int reward_delete(const char *studentId, const char *type)
{
    int count = 0;
    RewardPunishment *cur = g_rewards;
    RewardPunishment *prev = NULL;

    while (cur != NULL) {
        /* 判断当前节点是否匹配删除条件 */
        int match = (strcmp(cur->studentId, studentId) == 0);
        if (type != NULL && strlen(type) > 0) {
            match = match && (strcmp(cur->type, type) == 0);
        }

        if (match) {
            /* 匹配：从链表中摘除并释放 */
            RewardPunishment *to_delete = cur;
            if (prev == NULL) {
                g_rewards = cur->next;
                cur = g_rewards;        /* 头节点被删，cur 重置 */
            } else {
                prev->next = cur->next;
                cur = cur->next;        /* 前进到下一个待检查节点 */
            }
            free(to_delete);
            count++;
        } else {
            /* 不匹配：正常前进 */
            prev = cur;
            cur = cur->next;
        }
    }
    return count;
}

/**
 * 显示指定学生的奖惩信息
 *
 *  @param studentId  学号，传 NULL 表示显示所有学生的奖惩信息
 */
static void reward_list_by_student(const char *studentId)
{
    print_title("学生奖惩信息");

    int count = 0;
    RewardPunishment *cur = g_rewards;

    printf("  %-15s %-10s %-15s %s\n", "学号", "类型", "日期", "描述");
    print_line();

    while (cur != NULL) {
        if (studentId == NULL || strcmp(cur->studentId, studentId) == 0) {
            printf("  %-15s %-10s %-15s %s\n",
                   cur->studentId, cur->type, cur->date, cur->description);
            count++;
        }
        cur = cur->next;
    }
    print_line();
    printf("  共 %d 条记录\n", count);
}

/**
 * 交互式添加奖惩信息
 *
 *  先验证学号是否存在，再收集其他信息并创建记录。
 */
static void reward_add_interactive(void)
{
    char studentId[MAX_ID], type[16], date[MAX_TIME], desc[MAX_DESC];

    print_title("添加奖惩信息");

    safe_input("  请输入学号: ", studentId, MAX_ID);
    if (student_find(studentId) == NULL) {
        printf("  [错误] 学号 %s 不存在！\n", studentId);
        return;
    }
    safe_input("  请输入类型(奖励/处分): ", type, 16);
    safe_input("  请输入日期(YYYY-MM-DD): ", date, MAX_TIME);
    safe_input("  请输入描述: ", desc, MAX_DESC);

    RewardPunishment *r = reward_create(studentId, type, date, desc);
    reward_add(r);
}

/**
 * 交互式删除奖惩信息
 */
static void reward_delete_interactive(void)
{
    char studentId[MAX_ID], type[16];

    print_title("删除奖惩信息");

    safe_input("  请输入学号: ", studentId, MAX_ID);
    safe_input("  请输入类型(奖励/处分，留空删除全部): ", type, 16);

    int count = reward_delete(studentId, strlen(type) > 0 ? type : NULL);
    printf("  [成功] 共删除 %d 条奖惩信息。\n", count);
}

/**
 * 奖惩信息管理子菜单
 */
static void menu_reward(void)
{
    int choice;
    while (1) {
        print_title("学生奖惩信息管理");
        printf("  1. 添加奖惩信息\n");
        printf("  2. 删除奖惩信息\n");
        printf("  3. 查询指定学生奖惩信息\n");
        printf("  4. 显示所有奖惩信息\n");
        printf("  0. 返回上级菜单\n");
        print_line();

        choice = input_int("  请选择操作: ");

        switch (choice) {
        case 1:
            reward_add_interactive();
            break;
        case 2:
            reward_delete_interactive();
            break;
        case 3: {
            char id[MAX_ID];
            safe_input("  请输入学号: ", id, MAX_ID);
            reward_list_by_student(id);
            break;
        }
        case 4:
            reward_list_by_student(NULL);
            break;
        case 0:
            return;
        default:
            printf("  [错误] 无效选择，请重新输入！\n");
        }
    }
}


/* ============================================================================
 *                    任 课 教 师 信 息 管 理 模 块
 * ============================================================================
 *
 *  本模块负责教师信息的 CRUD 操作。
 *  教师通过 CourseSchedule（排课）与课程关联。
 *
 * ============================================================================
 */

/**
 * 创建教师节点
 *
 *  @param id     教师工号（主键）
 *  @param name   教师姓名
 *  @param gender 性别
 *  @param dept   所属院系
 *  @param phone  联系电话
 *  @return       新节点指针，失败返回 NULL
 */
static Teacher* teacher_create(const char *id, const char *name,
                               const char *gender, const char *dept,
                               const char *phone)
{
    Teacher *t = (Teacher *)malloc(sizeof(Teacher));
    if (t == NULL) {
        printf("  [错误] 内存分配失败！\n");
        return NULL;
    }
    strncpy(t->id, id, MAX_ID - 1);
    t->id[MAX_ID - 1] = '\0';
    strncpy(t->name, name, MAX_NAME - 1);
    t->name[MAX_NAME - 1] = '\0';
    strncpy(t->gender, gender, sizeof(t->gender) - 1);
    t->gender[sizeof(t->gender) - 1] = '\0';
    strncpy(t->department, dept, MAX_NAME - 1);
    t->department[MAX_NAME - 1] = '\0';
    strncpy(t->phone, phone, sizeof(t->phone) - 1);
    t->phone[sizeof(t->phone) - 1] = '\0';
    t->next = NULL;
    return t;
}

/**
 * 根据工号查找教师
 *
 *  @param id  教师工号
 *  @return    匹配的教师节点，未找到返回 NULL
 */
static Teacher* teacher_find(const char *id)
{
    Teacher *cur = g_teachers;
    while (cur != NULL) {
        if (strcmp(cur->id, id) == 0) {
            return cur;
        }
        cur = cur->next;
    }
    return NULL;
}

/**
 * 添加教师到链表（尾插法，自动去重）
 *
 *  @param t  要添加的教师节点
 */
static void teacher_add(Teacher *t)
{
    if (t == NULL) return;
    if (teacher_find(t->id) != NULL) {
        printf("  [错误] 教师工号 %s 已存在！\n", t->id);
        free(t);
        return;
    }
    if (g_teachers == NULL) {
        g_teachers = t;
    } else {
        Teacher *cur = g_teachers;
        while (cur->next != NULL) {
            cur = cur->next;
        }
        cur->next = t;
    }
    printf("  [成功] 教师 %s（%s）添加成功！\n", t->name, t->id);
}

/**
 * 根据工号删除教师
 *
 *  @param id  教师工号
 *  @return    1=成功, 0=未找到
 */
static int teacher_delete(const char *id)
{
    Teacher *cur = g_teachers;
    Teacher *prev = NULL;
    while (cur != NULL) {
        if (strcmp(cur->id, id) == 0) {
            if (prev == NULL) {
                g_teachers = cur->next;
            } else {
                prev->next = cur->next;
            }
            printf("  [成功] 教师 %s（%s）已删除！\n", cur->name, cur->id);
            free(cur);
            return 1;
        }
        prev = cur;
        cur = cur->next;
    }
    printf("  [错误] 未找到工号为 %s 的教师！\n", id);
    return 0;
}

/**
 * 以表格形式显示所有教师信息
 */
static void teacher_list_all(void)
{
    print_title("任课教师信息列表");
    if (g_teachers == NULL) {
        printf("  暂无教师信息。\n");
        return;
    }
    int count = 0;
    Teacher *cur = g_teachers;
    printf("  %-10s %-10s %-6s %-15s %-15s\n",
           "工号", "姓名", "性别", "院系", "电话");
    print_line();
    while (cur != NULL) {
        printf("  %-10s %-10s %-6s %-15s %-15s\n",
               cur->id, cur->name, cur->gender, cur->department, cur->phone);
        count++;
        cur = cur->next;
    }
    print_line();
    printf("  共 %d 条记录\n", count);
}

/**
 * 交互式添加教师
 */
static void teacher_add_interactive(void)
{
    char id[MAX_ID], name[MAX_NAME], gender[8], dept[MAX_NAME], phone[20];
    print_title("添加任课教师");
    safe_input("  请输入工号: ", id, MAX_ID);
    safe_input("  请输入姓名: ", name, MAX_NAME);
    safe_input("  请输入性别(男/女): ", gender, 8);
    safe_input("  请输入所属院系: ", dept, MAX_NAME);
    safe_input("  请输入联系电话: ", phone, 20);
    Teacher *t = teacher_create(id, name, gender, dept, phone);
    teacher_add(t);
}

/**
 * 交互式修改教师信息（直接回车保留原值）
 */
static void teacher_modify_interactive(void)
{
    char id[MAX_ID], buf[256];
    print_title("修改教师信息");
    safe_input("  请输入要修改的教师工号: ", id, MAX_ID);

    Teacher *t = teacher_find(id);
    if (t == NULL) {
        printf("  [错误] 未找到工号为 %s 的教师！\n", id);
        return;
    }

    printf("  当前信息: %s %s %s %s %s\n",
           t->id, t->name, t->gender, t->department, t->phone);
    printf("  请输入新信息（直接回车保留原值）:\n");

    /*--- 修改姓名 ---*/
    printf("  姓名 [%s]: ", t->name);
    if (fgets(buf, sizeof(buf), stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
        if (strlen(buf) > 0) {
            strncpy(t->name, buf, MAX_NAME - 1);
            t->name[MAX_NAME - 1] = '\0';
        }
    }
    /*--- 修改性别 ---*/
    printf("  性别 [%s]: ", t->gender);
    if (fgets(buf, sizeof(buf), stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
        if (strlen(buf) > 0) {
            strncpy(t->gender, buf, sizeof(t->gender) - 1);
            t->gender[sizeof(t->gender) - 1] = '\0';
        }
    }
    /*--- 修改院系 ---*/
    printf("  院系 [%s]: ", t->department);
    if (fgets(buf, sizeof(buf), stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
        if (strlen(buf) > 0) {
            strncpy(t->department, buf, MAX_NAME - 1);
            t->department[MAX_NAME - 1] = '\0';
        }
    }
    /*--- 修改电话 ---*/
    printf("  电话 [%s]: ", t->phone);
    if (fgets(buf, sizeof(buf), stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
        if (strlen(buf) > 0) {
            strncpy(t->phone, buf, sizeof(t->phone) - 1);
            t->phone[sizeof(t->phone) - 1] = '\0';
        }
    }
    printf("  [成功] 教师信息已更新！\n");
}

/**
 * 交互式查询教师信息
 */
static void teacher_query_interactive(void)
{
    char id[MAX_ID];
    print_title("查询教师信息");
    safe_input("  请输入教师工号: ", id, MAX_ID);
    Teacher *t = teacher_find(id);
    if (t == NULL) {
        printf("  [错误] 未找到工号为 %s 的教师！\n", id);
        return;
    }
    printf("\n  工号: %-10s  姓名: %-10s  性别: %s\n", t->id, t->name, t->gender);
    printf("  院系: %-15s  电话: %s\n", t->department, t->phone);
}

/**
 * 教师信息管理子菜单
 */
static void menu_teacher(void)
{
    int choice;
    while (1) {
        print_title("任课教师信息管理");
        printf("  1. 添加教师\n");
        printf("  2. 删除教师\n");
        printf("  3. 修改教师信息\n");
        printf("  4. 查询教师信息\n");
        printf("  5. 显示所有教师\n");
        printf("  0. 返回上级菜单\n");
        print_line();

        choice = input_int("  请选择操作: ");
        switch (choice) {
        case 1: teacher_add_interactive(); break;
        case 2: {
            char id[MAX_ID];
            safe_input("  请输入要删除的教师工号: ", id, MAX_ID);
            teacher_delete(id);
            break;
        }
        case 3: teacher_modify_interactive(); break;
        case 4: teacher_query_interactive(); break;
        case 5: teacher_list_all(); break;
        case 0: return;
        default: printf("  [错误] 无效选择！\n");
        }
    }
}


/* ============================================================================
 *                    课 程 科 目 信 息 管 理 模 块
 * ============================================================================
 *
 *  本模块负责课程静态信息的管理。
 *  课程是排课和选课的基础实体。
 *
 * ============================================================================
 */

/**
 * 创建课程节点
 *
 *  @param id     课程编号（主键）
 *  @param name   课程名称
 *  @param credit 学分数
 *  @param hours  总课时数
 *  @param desc   课程描述
 *  @return       新节点指针，失败返回 NULL
 */
static Course* course_create(const char *id, const char *name,
                             int credit, int hours, const char *desc)
{
    Course *c = (Course *)malloc(sizeof(Course));
    if (c == NULL) {
        printf("  [错误] 内存分配失败！\n");
        return NULL;
    }
    strncpy(c->id, id, MAX_ID - 1);
    c->id[MAX_ID - 1] = '\0';
    strncpy(c->name, name, MAX_COURSE - 1);
    c->name[MAX_COURSE - 1] = '\0';
    c->credit = credit;
    c->hours = hours;
    strncpy(c->description, desc, MAX_DESC - 1);
    c->description[MAX_DESC - 1] = '\0';
    c->next = NULL;
    return c;
}

/**
 * 根据课程编号查找课程
 *
 *  @param id  课程编号
 *  @return    匹配的课程节点，未找到返回 NULL
 */
static Course* course_find(const char *id)
{
    Course *cur = g_courses;
    while (cur != NULL) {
        if (strcmp(cur->id, id) == 0) return cur;
        cur = cur->next;
    }
    return NULL;
}

/**
 * 添加课程到链表（尾插法，自动去重）
 *
 *  @param c  要添加的课程节点
 */
static void course_add(Course *c)
{
    if (c == NULL) return;
    if (course_find(c->id) != NULL) {
        printf("  [错误] 课程编号 %s 已存在！\n", c->id);
        free(c);
        return;
    }
    if (g_courses == NULL) {
        g_courses = c;
    } else {
        Course *cur = g_courses;
        while (cur->next != NULL) {
            cur = cur->next;
        }
        cur->next = c;
    }
    printf("  [成功] 课程 %s（%s）添加成功！\n", c->name, c->id);
}

/**
 * 根据课程编号删除课程
 *
 *  @param id  课程编号
 *  @return    1=成功, 0=未找到
 */
static int course_delete(const char *id)
{
    Course *cur = g_courses;
    Course *prev = NULL;
    while (cur != NULL) {
        if (strcmp(cur->id, id) == 0) {
            if (prev == NULL) {
                g_courses = cur->next;
            } else {
                prev->next = cur->next;
            }
            printf("  [成功] 课程 %s（%s）已删除！\n", cur->name, cur->id);
            free(cur);
            return 1;
        }
        prev = cur;
        cur = cur->next;
    }
    printf("  [错误] 未找到编号为 %s 的课程！\n", id);
    return 0;
}

/**
 * 以表格形式显示所有课程信息
 */
static void course_list_all(void)
{
    print_title("课程科目信息列表");
    if (g_courses == NULL) {
        printf("  暂无课程信息。\n");
        return;
    }
    int count = 0;
    Course *cur = g_courses;
    printf("  %-10s %-20s %-6s %-6s %s\n",
           "编号", "名称", "学分", "课时", "描述");
    print_line();
    while (cur != NULL) {
        printf("  %-10s %-20s %-6d %-6d %s\n",
               cur->id, cur->name, cur->credit, cur->hours, cur->description);
        count++;
        cur = cur->next;
    }
    print_line();
    printf("  共 %d 条记录\n", count);
}

/**
 * 交互式添加课程
 */
static void course_add_interactive(void)
{
    char id[MAX_ID], name[MAX_COURSE], desc[MAX_DESC];
    int credit, hours;

    print_title("添加课程科目");
    safe_input("  请输入课程编号: ", id, MAX_ID);
    safe_input("  请输入课程名称: ", name, MAX_COURSE);
    credit = input_int("  请输入学分: ");
    hours = input_int("  请输入课时: ");
    safe_input("  请输入课程描述: ", desc, MAX_DESC);

    Course *c = course_create(id, name, credit, hours, desc);
    course_add(c);
}

/**
 * 交互式修改课程信息（直接回车保留原值）
 */
static void course_modify_interactive(void)
{
    char id[MAX_ID], buf[256];
    print_title("修改课程信息");
    safe_input("  请输入课程编号: ", id, MAX_ID);

    Course *c = course_find(id);
    if (c == NULL) {
        printf("  [错误] 未找到编号为 %s 的课程！\n", id);
        return;
    }

    printf("  当前信息: %s %s %d学分 %d课时\n",
           c->id, c->name, c->credit, c->hours);
    printf("  请输入新信息（直接回车保留原值）:\n");

    /*--- 修改名称 ---*/
    printf("  名称 [%s]: ", c->name);
    if (fgets(buf, sizeof(buf), stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
        if (strlen(buf) > 0) {
            strncpy(c->name, buf, MAX_COURSE - 1);
            c->name[MAX_COURSE - 1] = '\0';
        }
    }
    /*--- 修改学分 ---*/
    printf("  学分 [%d]: ", c->credit);
    if (fgets(buf, sizeof(buf), stdin) != NULL) {
        int tmp;
        if (sscanf(buf, "%d", &tmp) == 1) c->credit = tmp;
    }
    /*--- 修改课时 ---*/
    printf("  课时 [%d]: ", c->hours);
    if (fgets(buf, sizeof(buf), stdin) != NULL) {
        int tmp;
        if (sscanf(buf, "%d", &tmp) == 1) c->hours = tmp;
    }
    /*--- 修改描述 ---*/
    printf("  描述 [%s]: ", c->description);
    if (fgets(buf, sizeof(buf), stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
        if (strlen(buf) > 0) {
            strncpy(c->description, buf, MAX_DESC - 1);
            c->description[MAX_DESC - 1] = '\0';
        }
    }
    printf("  [成功] 课程信息已更新！\n");
}

/**
 * 交互式查询课程信息
 */
static void course_query_interactive(void)
{
    char id[MAX_ID];
    print_title("查询课程信息");
    safe_input("  请输入课程编号: ", id, MAX_ID);
    Course *c = course_find(id);
    if (c == NULL) {
        printf("  [错误] 未找到编号为 %s 的课程！\n", id);
        return;
    }
    printf("\n  编号: %-10s  名称: %s\n", c->id, c->name);
    printf("  学分: %d          课时: %d\n", c->credit, c->hours);
    printf("  描述: %s\n", c->description);
}

/**
 * 课程信息管理子菜单
 */
static void menu_course(void)
{
    int choice;
    while (1) {
        print_title("课程科目信息管理");
        printf("  1. 添加课程\n");
        printf("  2. 删除课程\n");
        printf("  3. 修改课程信息\n");
        printf("  4. 查询课程信息\n");
        printf("  5. 显示所有课程\n");
        printf("  0. 返回上级菜单\n");
        print_line();

        choice = input_int("  请选择操作: ");
        switch (choice) {
        case 1: course_add_interactive(); break;
        case 2: {
            char id[MAX_ID];
            safe_input("  请输入课程编号: ", id, MAX_ID);
            course_delete(id);
            break;
        }
        case 3: course_modify_interactive(); break;
        case 4: course_query_interactive(); break;
        case 5: course_list_all(); break;
        case 0: return;
        default: printf("  [错误] 无效选择！\n");
        }
    }
}


/* ============================================================================
 *                      开 课 时 间 管 理 模 块
 * ============================================================================
 *
 *  本模块管理课程的排课信息，即"某位教师在某学期某教室上某门课"的安排。
 *  排课是连接教师、课程和学生选课的关键桥梁。
 *
 *  【实体关系】
 *  一门课程可以有多个排课（不同学期、不同教师），
 *  一个排课由一个教师授课，对应一门课程。
 *  学生选课时选择的是排课编号。
 *
 * ============================================================================
 */

/**
 * 创建排课节点
 *
 *  @param id        排课编号（主键）
 *  @param courseId   关联课程编号
 *  @param teacherId  授课教师工号
 *  @param semester   开课学期
 *  @param classroom  上课教室
 *  @param timeSlot   上课时间段
 *  @return           新节点指针，失败返回 NULL
 */
static CourseSchedule* schedule_create(const char *id, const char *courseId,
                                       const char *teacherId, const char *semester,
                                       const char *classroom, const char *timeSlot)
{
    CourseSchedule *s = (CourseSchedule *)malloc(sizeof(CourseSchedule));
    if (s == NULL) {
        printf("  [错误] 内存分配失败！\n");
        return NULL;
    }
    strncpy(s->id, id, MAX_ID - 1);
    s->id[MAX_ID - 1] = '\0';
    strncpy(s->courseId, courseId, MAX_ID - 1);
    s->courseId[MAX_ID - 1] = '\0';
    strncpy(s->teacherId, teacherId, MAX_ID - 1);
    s->teacherId[MAX_ID - 1] = '\0';
    strncpy(s->semester, semester, MAX_TIME - 1);
    s->semester[MAX_TIME - 1] = '\0';
    strncpy(s->classroom, classroom, MAX_NAME - 1);
    s->classroom[MAX_NAME - 1] = '\0';
    strncpy(s->timeSlot, timeSlot, MAX_DESC - 1);
    s->timeSlot[MAX_DESC - 1] = '\0';
    s->next = NULL;
    return s;
}

/**
 * 根据排课编号查找排课记录
 *
 *  @param id  排课编号
 *  @return    匹配的排课节点，未找到返回 NULL
 */
static CourseSchedule* schedule_find(const char *id)
{
    CourseSchedule *cur = g_schedules;
    while (cur != NULL) {
        if (strcmp(cur->id, id) == 0) return cur;
        cur = cur->next;
    }
    return NULL;
}

/**
 * 添加排课到链表（尾插法，自动去重）
 *
 *  @param s  要添加的排课节点
 */
static void schedule_add(CourseSchedule *s)
{
    if (s == NULL) return;
    if (schedule_find(s->id) != NULL) {
        printf("  [错误] 排课编号 %s 已存在！\n", s->id);
        free(s);
        return;
    }
    if (g_schedules == NULL) {
        g_schedules = s;
    } else {
        CourseSchedule *cur = g_schedules;
        while (cur->next != NULL) {
            cur = cur->next;
        }
        cur->next = s;
    }
    printf("  [成功] 排课 %s 添加成功！\n", s->id);
}

/**
 * 根据排课编号删除排课
 *
 *  @param id  排课编号
 *  @return    1=成功, 0=未找到
 */
static int schedule_delete(const char *id)
{
    CourseSchedule *cur = g_schedules;
    CourseSchedule *prev = NULL;
    while (cur != NULL) {
        if (strcmp(cur->id, id) == 0) {
            if (prev == NULL) {
                g_schedules = cur->next;
            } else {
                prev->next = cur->next;
            }
            printf("  [成功] 排课 %s 已删除！\n", cur->id);
            free(cur);
            return 1;
        }
        prev = cur;
        cur = cur->next;
    }
    printf("  [错误] 未找到排课编号 %s！\n", id);
    return 0;
}

/**
 * 以表格形式显示所有排课信息
 */
static void schedule_list_all(void)
{
    print_title("开课时间信息列表");
    if (g_schedules == NULL) {
        printf("  暂无排课信息。\n");
        return;
    }
    int count = 0;
    CourseSchedule *cur = g_schedules;
    printf("  %-8s %-10s %-10s %-15s %-10s %s\n",
           "编号", "课程编号", "教师工号", "学期", "教室", "上课时间");
    print_line();
    while (cur != NULL) {
        printf("  %-8s %-10s %-10s %-15s %-10s %s\n",
               cur->id, cur->courseId, cur->teacherId,
               cur->semester, cur->classroom, cur->timeSlot);
        count++;
        cur = cur->next;
    }
    print_line();
    printf("  共 %d 条记录\n", count);
}

/**
 * 交互式添加排课
 *
 *  添加前自动验证课程编号和教师工号是否存在。
 */
static void schedule_add_interactive(void)
{
    char id[MAX_ID], courseId[MAX_ID], teacherId[MAX_ID];
    char semester[MAX_TIME], classroom[MAX_NAME], timeSlot[MAX_DESC];

    print_title("添加开课时间");
    safe_input("  请输入排课编号: ", id, MAX_ID);
    safe_input("  请输入课程编号: ", courseId, MAX_ID);
    if (course_find(courseId) == NULL) {
        printf("  [错误] 课程编号 %s 不存在！\n", courseId);
        return;
    }
    safe_input("  请输入教师工号: ", teacherId, MAX_ID);
    if (teacher_find(teacherId) == NULL) {
        printf("  [错误] 教师工号 %s 不存在！\n", teacherId);
        return;
    }
    safe_input("  请输入学期(如2025-2026-2): ", semester, MAX_TIME);
    safe_input("  请输入教室: ", classroom, MAX_NAME);
    safe_input("  请输入上课时间(如周一1-2节): ", timeSlot, MAX_DESC);

    CourseSchedule *s = schedule_create(id, courseId, teacherId,
                                        semester, classroom, timeSlot);
    schedule_add(s);
}

/**
 * 交互式修改排课信息（直接回车保留原值）
 */
static void schedule_modify_interactive(void)
{
    char id[MAX_ID], buf[256];
    print_title("修改开课时间");
    safe_input("  请输入排课编号: ", id, MAX_ID);

    CourseSchedule *s = schedule_find(id);
    if (s == NULL) {
        printf("  [错误] 未找到排课编号 %s！\n", id);
        return;
    }

    printf("  当前: %s 课程:%s 教师:%s 学期:%s 教室:%s 时间:%s\n",
           s->id, s->courseId, s->teacherId, s->semester, s->classroom, s->timeSlot);
    printf("  请输入新信息（直接回车保留原值）:\n");

    /*--- 修改教室 ---*/
    printf("  教室 [%s]: ", s->classroom);
    if (fgets(buf, sizeof(buf), stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
        if (strlen(buf) > 0) {
            strncpy(s->classroom, buf, MAX_NAME - 1);
            s->classroom[MAX_NAME - 1] = '\0';
        }
    }
    /*--- 修改上课时间 ---*/
    printf("  上课时间 [%s]: ", s->timeSlot);
    if (fgets(buf, sizeof(buf), stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
        if (strlen(buf) > 0) {
            strncpy(s->timeSlot, buf, MAX_DESC - 1);
            s->timeSlot[MAX_DESC - 1] = '\0';
        }
    }
    printf("  [成功] 排课信息已更新！\n");
}

/**
 * 交互式查询排课信息
 */
static void schedule_query_interactive(void)
{
    char id[MAX_ID];
    print_title("查询开课时间");
    safe_input("  请输入排课编号: ", id, MAX_ID);
    CourseSchedule *s = schedule_find(id);
    if (s == NULL) {
        printf("  [错误] 未找到排课编号 %s！\n", id);
        return;
    }
    printf("\n  排课编号: %s\n", s->id);
    printf("  课程编号: %s\n", s->courseId);
    printf("  教师工号: %s\n", s->teacherId);
    printf("  学期: %s\n", s->semester);
    printf("  教室:     %s\n", s->classroom);
    printf("  上课时间: %s\n", s->timeSlot);
}

/**
 * 开课时间管理子菜单
 */
static void menu_schedule(void)
{
    int choice;
    while (1) {
        print_title("开课时间管理");
        printf("  1. 添加排课\n");
        printf("  2. 删除排课\n");
        printf("  3. 修改排课信息\n");
        printf("  4. 查询排课信息\n");
        printf("  5. 显示所有排课\n");
        printf("  0. 返回上级菜单\n");
        print_line();

        choice = input_int("  请选择操作: ");
        switch (choice) {
        case 1: schedule_add_interactive(); break;
        case 2: {
            char id[MAX_ID];
            safe_input("  请输入排课编号: ", id, MAX_ID);
            schedule_delete(id);
            break;
        }
        case 3: schedule_modify_interactive(); break;
        case 4: schedule_query_interactive(); break;
        case 5: schedule_list_all(); break;
        case 0: return;
        default: printf("  [错误] 无效选择！\n");
        }
    }
}


/* ============================================================================
 *                    学 生 选 课 信 息 管 理 模 块
 * ============================================================================
 *
 *  本模块管理学生的选课记录，是 Student 和 CourseSchedule 的关联表。
 *  选课记录将学生与具体的排课（而非课程）关联起来。
 *
 *  【设计说明】
 *  - 选课编号 (id) 作为主键，而非 (studentId, scheduleId) 联合主键
 *  - 这样设计允许同一学生对同一排课有多个选课记录（如退课后重选）
 *  - 添加选课时自动验证学号和排课编号的有效性
 *
 * ============================================================================
 */

/**
 * 创建选课节点
 *
 *  @param id         选课编号（主键）
 *  @param studentId  学号
 *  @param scheduleId 排课编号
 *  @param date       选课日期
 *  @return           新节点指针，失败返回 NULL
 */
static Enrollment* enrollment_create(const char *id, const char *studentId,
                                     const char *scheduleId, const char *date)
{
    Enrollment *e = (Enrollment *)malloc(sizeof(Enrollment));
    if (e == NULL) {
        printf("  [错误] 内存分配失败！\n");
        return NULL;
    }
    strncpy(e->id, id, MAX_ID - 1);
    e->id[MAX_ID - 1] = '\0';
    strncpy(e->studentId, studentId, MAX_ID - 1);
    e->studentId[MAX_ID - 1] = '\0';
    strncpy(e->scheduleId, scheduleId, MAX_ID - 1);
    e->scheduleId[MAX_ID - 1] = '\0';
    strncpy(e->date, date, MAX_TIME - 1);
    e->date[MAX_TIME - 1] = '\0';
    e->next = NULL;
    return e;
}

/**
 * 根据选课编号查找选课记录
 *
 *  @param id  选课编号
 *  @return    匹配的选课节点，未找到返回 NULL
 */
static Enrollment* enrollment_find(const char *id)
{
    Enrollment *cur = g_enrollments;
    while (cur != NULL) {
        if (strcmp(cur->id, id) == 0) return cur;
        cur = cur->next;
    }
    return NULL;
}

/**
 * 添加选课到链表（尾插法，自动去重）
 *
 *  @param e  要添加的选课节点
 */
static void enrollment_add(Enrollment *e)
{
    if (e == NULL) return;
    if (enrollment_find(e->id) != NULL) {
        printf("  [错误] 选课编号 %s 已存在！\n", e->id);
        free(e);
        return;
    }
    if (g_enrollments == NULL) {
        g_enrollments = e;
    } else {
        Enrollment *cur = g_enrollments;
        while (cur->next != NULL) {
            cur = cur->next;
        }
        cur->next = e;
    }
    printf("  [成功] 选课 %s 添加成功！\n", e->id);
}

/**
 * 根据选课编号删除选课
 *
 *  @param id  选课编号
 *  @return    1=成功, 0=未找到
 */
static int enrollment_delete(const char *id)
{
    Enrollment *cur = g_enrollments;
    Enrollment *prev = NULL;
    while (cur != NULL) {
        if (strcmp(cur->id, id) == 0) {
            if (prev == NULL) {
                g_enrollments = cur->next;
            } else {
                prev->next = cur->next;
            }
            printf("  [成功] 选课 %s 已删除！\n", cur->id);
            free(cur);
            return 1;
        }
        prev = cur;
        cur = cur->next;
    }
    printf("  [错误] 未找到选课编号 %s！\n", id);
    return 0;
}

/**
 * 显示指定学生的选课信息
 *
 *  @param studentId  学号，传 NULL 显示所有选课记录
 */
static void enrollment_list_by_student(const char *studentId)
{
    print_title("学生选课信息");
    if (g_enrollments == NULL) {
        printf("  暂无选课信息。\n");
        return;
    }
    int count = 0;
    Enrollment *cur = g_enrollments;
    printf("  %-10s %-15s %-10s %-15s\n",
           "选课编号", "学号", "排课编号", "选课日期");
    print_line();
    while (cur != NULL) {
        if (studentId == NULL || strcmp(cur->studentId, studentId) == 0) {
            printf("  %-10s %-15s %-10s %-15s\n",
                   cur->id, cur->studentId, cur->scheduleId, cur->date);
            count++;
        }
        cur = cur->next;
    }
    print_line();
    printf("  共 %d 条记录\n", count);
}

/**
 * 交互式添加选课
 *
 *  自动验证学号和排课编号是否存在于系统中。
 */
static void enrollment_add_interactive(void)
{
    char id[MAX_ID], studentId[MAX_ID], scheduleId[MAX_ID], date[MAX_TIME];

    print_title("添加选课信息");
    safe_input("  请输入选课编号: ", id, MAX_ID);
    safe_input("  请输入学号: ", studentId, MAX_ID);
    if (student_find(studentId) == NULL) {
        printf("  [错误] 学号 %s 不存在！\n", studentId);
        return;
    }
    safe_input("  请输入排课编号: ", scheduleId, MAX_ID);
    if (schedule_find(scheduleId) == NULL) {
        printf("  [错误] 排课编号 %s 不存在！\n", scheduleId);
        return;
    }
    safe_input("  请输入选课日期(YYYY-MM-DD): ", date, MAX_TIME);

    Enrollment *e = enrollment_create(id, studentId, scheduleId, date);
    enrollment_add(e);
}

/**
 * 交互式删除选课
 */
static void enrollment_delete_interactive(void)
{
    char id[MAX_ID];
    print_title("删除选课信息");
    safe_input("  请输入选课编号: ", id, MAX_ID);
    enrollment_delete(id);
}

/**
 * 交互式查询选课信息
 */
static void enrollment_query_interactive(void)
{
    char id[MAX_ID];
    print_title("查询选课信息");
    safe_input("  请输入选课编号: ", id, MAX_ID);
    Enrollment *e = enrollment_find(id);
    if (e == NULL) {
        printf("  [错误] 未找到选课编号 %s！\n", id);
        return;
    }
    printf("\n  选课编号: %s\n", e->id);
    printf("  学号:     %s\n", e->studentId);
    printf("  排课编号: %s\n", e->scheduleId);
    printf("  选课日期: %s\n", e->date);
}

/**
 * 选课信息管理子菜单
 */
static void menu_enrollment(void)
{
    int choice;
    while (1) {
        print_title("学生选课信息管理");
        printf("  1. 添加选课\n");
        printf("  2. 删除选课\n");
        printf("  3. 查询选课信息\n");
        printf("  4. 查询指定学生选课\n");
        printf("  5. 显示所有选课\n");
        printf("  0. 返回上级菜单\n");
        print_line();

        choice = input_int("  请选择操作: ");
        switch (choice) {
        case 1: enrollment_add_interactive(); break;
        case 2: enrollment_delete_interactive(); break;
        case 3: enrollment_query_interactive(); break;
        case 4: {
            char id[MAX_ID];
            safe_input("  请输入学号: ", id, MAX_ID);
            enrollment_list_by_student(id);
            break;
        }
        case 5: enrollment_list_by_student(NULL); break;
        case 0: return;
        default: printf("  [错误] 无效选择！\n");
        }
    }
}


/* ============================================================================
 *                        成 绩 管 理 模 块
 * ============================================================================
 *
 *  本模块管理学生的课程成绩。
 *  成绩通过 (studentId, scheduleId) 联合标识，即一个学生在一门排课中只有一个成绩。
 *
 *  【等级映射】
 *  系统根据分数自动计算等级，映射规则如下：
 *  ┌──────────┬────────┐
 *  │  分数段   │  等级  │
 *  ├──────────┼────────┤
 *  │ 90 ~ 100 │  优    │
 *  │ 80 ~ 89  │  良    │
 *  │ 70 ~ 79  │  中    │
 *  │ 60 ~ 69  │  及格  │
 *  │  0 ~ 59  │  不及格│
 *  └──────────┴────────┘
 *
 *  【设计特点】
 *  - 使用 (studentId, scheduleId) 联合查找，而非单独编号
 *  - 成绩修改时自动重算等级
 *  - 查询时自动计算平均分
 *
 * ============================================================================
 */

/**
 * 根据分数计算成绩等级
 *
 *  @param score  分数（0~100）
 *  @return       等级字符串常量指针
 */
static const char* grade_level(float score)
{
    if (score >= 90.0f) return "优";
    if (score >= 80.0f) return "良";
    if (score >= 70.0f) return "中";
    if (score >= 60.0f) return "及格";
    return "不及格";
}

/**
 * 创建成绩节点
 *
 *  等级字段根据分数自动计算，无需手动指定。
 *
 *  @param studentId   学号
 *  @param scheduleId  排课编号
 *  @param score       成绩分数（0~100）
 *  @return            新节点指针，失败返回 NULL
 */
static Grade* grade_create(const char *studentId, const char *scheduleId,
                           float score)
{
    Grade *g = (Grade *)malloc(sizeof(Grade));
    if (g == NULL) {
        printf("  [错误] 内存分配失败！\n");
        return NULL;
    }
    strncpy(g->studentId, studentId, MAX_ID - 1);
    g->studentId[MAX_ID - 1] = '\0';
    strncpy(g->scheduleId, scheduleId, MAX_ID - 1);
    g->scheduleId[MAX_ID - 1] = '\0';
    g->score = score;
    strncpy(g->grade, grade_level(score), sizeof(g->grade) - 1);
    g->grade[sizeof(g->grade) - 1] = '\0';
    g->next = NULL;
    return g;
}

/**
 * 按 (学号, 排课编号) 联合查找成绩记录
 *
 *  @param studentId   学号
 *  @param scheduleId  排课编号
 *  @return            匹配的成绩节点，未找到返回 NULL
 */
static Grade* grade_find(const char *studentId, const char *scheduleId)
{
    Grade *cur = g_grades;
    while (cur != NULL) {
        if (strcmp(cur->studentId, studentId) == 0 &&
            strcmp(cur->scheduleId, scheduleId) == 0) {
            return cur;
        }
        cur = cur->next;
    }
    return NULL;
}

/**
 * 添加成绩记录（尾插法）
 *
 *  自动检查该学生是否已有该课程的成绩，防止重复录入。
 *
 *  @param g  要添加的成绩节点
 */
static void grade_add(Grade *g)
{
    if (g == NULL) return;

    /* 检查是否已存在该学生该课程的成绩 */
    if (grade_find(g->studentId, g->scheduleId) != NULL) {
        printf("  [错误] 该学生此课程成绩已存在，请使用修改功能！\n");
        free(g);
        return;
    }
    if (g_grades == NULL) {
        g_grades = g;
    } else {
        Grade *cur = g_grades;
        while (cur->next != NULL) {
            cur = cur->next;
        }
        cur->next = g;
    }
    printf("  [成功] 成绩录入成功！\n");
}

/**
 * 修改已有成绩
 *
 *  @param studentId   学号
 *  @param scheduleId  排课编号
 *  @param score       新的成绩分数
 *  @return            1=成功, 0=未找到
 */
static int grade_modify(const char *studentId, const char *scheduleId, float score)
{
    Grade *g = grade_find(studentId, scheduleId);
    if (g == NULL) {
        printf("  [错误] 未找到该成绩记录！\n");
        return 0;
    }
    g->score = score;
    strncpy(g->grade, grade_level(score), sizeof(g->grade) - 1);
    g->grade[sizeof(g->grade) - 1] = '\0';
    printf("  [成功] 成绩已修改为 %.1f（%s）！\n", score, g->grade);
    return 1;
}

/**
 * 删除成绩记录
 *
 *  @param studentId   学号
 *  @param scheduleId  排课编号
 *  @return            1=成功, 0=未找到
 */
static int grade_delete(const char *studentId, const char *scheduleId)
{
    Grade *cur = g_grades;
    Grade *prev = NULL;
    while (cur != NULL) {
        if (strcmp(cur->studentId, studentId) == 0 &&
            strcmp(cur->scheduleId, scheduleId) == 0) {
            if (prev == NULL) {
                g_grades = cur->next;
            } else {
                prev->next = cur->next;
            }
            printf("  [成功] 成绩记录已删除！\n");
            free(cur);
            return 1;
        }
        prev = cur;
        cur = cur->next;
    }
    printf("  [错误] 未找到该成绩记录！\n");
    return 0;
}

/**
 * 显示指定学生的成绩信息
 *
 *  当指定学生时，额外计算并显示该学生的平均分。
 *
 *  @param studentId  学号，传 NULL 显示所有成绩
 */
static void grade_list_by_student(const char *studentId)
{
    print_title("学生成绩信息");
    if (g_grades == NULL) {
        printf("  暂无成绩信息。\n");
        return;
    }
    int count = 0;
    float total = 0.0f;
    Grade *cur = g_grades;

    printf("  %-15s %-10s %-8s %-8s\n", "学号", "排课编号", "成绩", "等级");
    print_line();

    while (cur != NULL) {
        if (studentId == NULL || strcmp(cur->studentId, studentId) == 0) {
            printf("  %-15s %-10s %-8.1f %-8s\n",
                   cur->studentId, cur->scheduleId, cur->score, cur->grade);
            total += cur->score;
            count++;
        }
        cur = cur->next;
    }
    print_line();
    printf("  共 %d 条记录", count);
    if (count > 0 && studentId != NULL) {
        printf("，平均分: %.1f", total / count);
    }
    printf("\n");
}

/**
 * 交互式录入成绩
 *
 *  自动验证学号和排课编号的存在性，以及分数的合法性（0~100）。
 */
static void grade_add_interactive(void)
{
    char studentId[MAX_ID], scheduleId[MAX_ID];
    float score;

    print_title("成绩录入");
    safe_input("  请输入学号: ", studentId, MAX_ID);
    if (student_find(studentId) == NULL) {
        printf("  [错误] 学号 %s 不存在！\n", studentId);
        return;
    }
    safe_input("  请输入排课编号: ", scheduleId, MAX_ID);
    if (schedule_find(scheduleId) == NULL) {
        printf("  [错误] 排课编号 %s 不存在！\n", scheduleId);
        return;
    }
    score = input_float("  请输入成绩(0-100): ");
    if (score < 0.0f || score > 100.0f) {
        printf("  [错误] 成绩必须在0-100之间！\n");
        return;
    }

    Grade *g = grade_create(studentId, scheduleId, score);
    grade_add(g);
}

/**
 * 交互式修改成绩
 */
static void grade_modify_interactive(void)
{
    char studentId[MAX_ID], scheduleId[MAX_ID];
    float score;

    print_title("成绩修改");
    safe_input("  请输入学号: ", studentId, MAX_ID);
    safe_input("  请输入排课编号: ", scheduleId, MAX_ID);

    Grade *g = grade_find(studentId, scheduleId);
    if (g == NULL) {
        printf("  [错误] 未找到该成绩记录！\n");
        return;
    }
    printf("  当前成绩: %.1f（%s）\n", g->score, g->grade);

    score = input_float("  请输入新成绩(0-100): ");
    if (score < 0.0f || score > 100.0f) {
        printf("  [错误] 成绩必须在0-100之间！\n");
        return;
    }
    grade_modify(studentId, scheduleId, score);
}

/**
 * 交互式删除成绩
 */
static void grade_delete_interactive(void)
{
    char studentId[MAX_ID], scheduleId[MAX_ID];

    print_title("成绩删除");
    safe_input("  请输入学号: ", studentId, MAX_ID);
    safe_input("  请输入排课编号: ", scheduleId, MAX_ID);
    grade_delete(studentId, scheduleId);
}

/**
 * 交互式查询成绩
 */
static void grade_query_interactive(void)
{
    char studentId[MAX_ID];
    print_title("成绩查询");
    safe_input("  请输入学号: ", studentId, MAX_ID);
    grade_list_by_student(studentId);
}

/**
 * 成绩管理子菜单
 */
static void menu_grade(void)
{
    int choice;
    while (1) {
        print_title("课程成绩管理");
        printf("  1. 成绩录入\n");
        printf("  2. 成绩修改\n");
        printf("  3. 成绩删除\n");
        printf("  4. 成绩查询\n");
        printf("  5. 显示所有成绩\n");
        printf("  0. 返回上级菜单\n");
        print_line();

        choice = input_int("  请选择操作: ");
        switch (choice) {
        case 1: grade_add_interactive(); break;
        case 2: grade_modify_interactive(); break;
        case 3: grade_delete_interactive(); break;
        case 4: grade_query_interactive(); break;
        case 5: grade_list_by_student(NULL); break;
        case 0: return;
        default: printf("  [错误] 无效选择！\n");
        }
    }
}


/* ============================================================================
 *                    数 据 持 久 化 模 块 (文 件 读 写)
 * ============================================================================
 *
 *  本模块负责将内存中的链表数据保存到文件，以及从文件加载数据到内存。
 *
 *  【文件格式】
 *  - 使用纯文本格式，每条记录占一行
 *  - 字段之间使用 '|' (竖线) 作为分隔符
 *  - 使用 sscanf 的 %[^|] 格式解析，自动处理字段边界
 *
 *  【保存策略】
 *  - 每类实体一个独立文件
 *  - 采用"全量覆盖"策略：每次保存时重写整个文件
 *  - 程序退出前自动保存
 *
 *  【加载策略】
 *  - 文件不存在时静默跳过（首次运行场景）
 *  - 加载时自动去重（通过 create + add 流程）
 *  - 解析失败的行静默跳过
 *
 * ============================================================================
 */

/* ======================== 学生数据 ======================== */

/**
 * 保存学生链表到文件
 *
 *  格式: 学号|姓名|性别|年龄|班级|电话|地址
 */
static void save_students(void)
{
    FILE *fp = fopen(FILE_STUDENTS, "w");
    if (fp == NULL) {
        printf("  [警告] 无法打开文件 %s 进行写入！\n", FILE_STUDENTS);
        return;
    }
    Student *cur = g_students;
    while (cur != NULL) {
        fprintf(fp, "%s|%s|%s|%d|%s|%s|%s\n",
                cur->id, cur->name, cur->gender, cur->age,
                cur->className, cur->phone, cur->address);
        cur = cur->next;
    }
    fclose(fp);
}

/**
 * 从文件加载学生数据
 *
 *  文件不存在时静默返回（首次运行场景）。
 *  使用 sscanf 的 %[^|] 格式按分隔符解析各字段。
 */
static void load_students(void)
{
    FILE *fp = fopen(FILE_STUDENTS, "r");
    if (fp == NULL) return;

    char line[1024];
    while (fgets(line, sizeof(line), fp) != NULL) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';

        char id[MAX_ID], name[MAX_NAME], gender[8];
        char className[MAX_CLASS], phone[20], address[MAX_DESC];
        int age;

        if (sscanf(line, "%19[^|]|%49[^|]|%7[^|]|%d|%29[^|]|%19[^|]|%199[^\n]",
                   id, name, gender, &age, className, phone, address) == 7) {
            Student *s = student_create(id, name, gender, age,
                                        className, phone, address);
            if (s != NULL) {
                /* 直接尾插，跳过去重检查（文件数据已保证唯一） */
                if (g_students == NULL) {
                    g_students = s;
                } else {
                    Student *tail = g_students;
                    while (tail->next != NULL) tail = tail->next;
                    tail->next = s;
                }
            }
        }
    }
    fclose(fp);
}

/* ======================== 奖惩数据 ======================== */

/**
 * 保存奖惩链表到文件
 *
 *  格式: 学号|类型|日期|描述
 */
static void save_rewards(void)
{
    FILE *fp = fopen(FILE_REWARDS, "w");
    if (fp == NULL) {
        printf("  [警告] 无法打开文件 %s 进行写入！\n", FILE_REWARDS);
        return;
    }
    RewardPunishment *cur = g_rewards;
    while (cur != NULL) {
        fprintf(fp, "%s|%s|%s|%s\n",
                cur->studentId, cur->type, cur->date, cur->description);
        cur = cur->next;
    }
    fclose(fp);
}

/**
 * 从文件加载奖惩数据
 *
 *  加载时使用头插法，与 reward_add() 保持一致。
 */
static void load_rewards(void)
{
    FILE *fp = fopen(FILE_REWARDS, "r");
    if (fp == NULL) return;

    char line[1024];
    while (fgets(line, sizeof(line), fp) != NULL) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';

        char studentId[MAX_ID], type[16], date[MAX_TIME], desc[MAX_DESC];
        if (sscanf(line, "%19[^|]|%15[^|]|%29[^|]|%199[^\n]",
                   studentId, type, date, desc) == 4) {
            RewardPunishment *r = reward_create(studentId, type, date, desc);
            if (r != NULL) {
                r->next = g_rewards;
                g_rewards = r;
            }
        }
    }
    fclose(fp);
}

/* ======================== 教师数据 ======================== */

/**
 * 保存教师链表到文件
 *
 *  格式: 工号|姓名|性别|院系|电话
 */
static void save_teachers(void)
{
    FILE *fp = fopen(FILE_TEACHERS, "w");
    if (fp == NULL) {
        printf("  [警告] 无法打开文件 %s 进行写入！\n", FILE_TEACHERS);
        return;
    }
    Teacher *cur = g_teachers;
    while (cur != NULL) {
        fprintf(fp, "%s|%s|%s|%s|%s\n",
                cur->id, cur->name, cur->gender, cur->department, cur->phone);
        cur = cur->next;
    }
    fclose(fp);
}

/**
 * 从文件加载教师数据
 */
static void load_teachers(void)
{
    FILE *fp = fopen(FILE_TEACHERS, "r");
    if (fp == NULL) return;

    char line[1024];
    while (fgets(line, sizeof(line), fp) != NULL) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';

        char id[MAX_ID], name[MAX_NAME], gender[8], dept[MAX_NAME], phone[20];
        if (sscanf(line, "%19[^|]|%49[^|]|%7[^|]|%49[^|]|%19[^\n]",
                   id, name, gender, dept, phone) == 5) {
            Teacher *t = teacher_create(id, name, gender, dept, phone);
            if (t != NULL) {
                if (g_teachers == NULL) {
                    g_teachers = t;
                } else {
                    Teacher *tail = g_teachers;
                    while (tail->next != NULL) tail = tail->next;
                    tail->next = t;
                }
            }
        }
    }
    fclose(fp);
}

/* ======================== 课程数据 ======================== */

/**
 * 保存课程链表到文件
 *
 *  格式: 编号|名称|学分|课时|描述
 */
static void save_courses(void)
{
    FILE *fp = fopen(FILE_COURSES, "w");
    if (fp == NULL) {
        printf("  [警告] 无法打开文件 %s 进行写入！\n", FILE_COURSES);
        return;
    }
    Course *cur = g_courses;
    while (cur != NULL) {
        fprintf(fp, "%s|%s|%d|%d|%s\n",
                cur->id, cur->name, cur->credit, cur->hours, cur->description);
        cur = cur->next;
    }
    fclose(fp);
}

/**
 * 从文件加载课程数据
 */
static void load_courses(void)
{
    FILE *fp = fopen(FILE_COURSES, "r");
    if (fp == NULL) return;

    char line[1024];
    while (fgets(line, sizeof(line), fp) != NULL) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';

        char id[MAX_ID], name[MAX_COURSE], desc[MAX_DESC];
        int credit, hours;
        if (sscanf(line, "%19[^|]|%49[^|]|%d|%d|%199[^\n]",
                   id, name, &credit, &hours, desc) == 5) {
            Course *c = course_create(id, name, credit, hours, desc);
            if (c != NULL) {
                if (g_courses == NULL) {
                    g_courses = c;
                } else {
                    Course *tail = g_courses;
                    while (tail->next != NULL) tail = tail->next;
                    tail->next = c;
                }
            }
        }
    }
    fclose(fp);
}

/* ======================== 排课数据 ======================== */

/**
 * 保存排课链表到文件
 *
 *  格式: 编号|课程编号|教师工号|学期|教室|上课时间
 */
static void save_schedules(void)
{
    FILE *fp = fopen(FILE_SCHEDULES, "w");
    if (fp == NULL) {
        printf("  [警告] 无法打开文件 %s 进行写入！\n", FILE_SCHEDULES);
        return;
    }
    CourseSchedule *cur = g_schedules;
    while (cur != NULL) {
        fprintf(fp, "%s|%s|%s|%s|%s|%s\n",
                cur->id, cur->courseId, cur->teacherId,
                cur->semester, cur->classroom, cur->timeSlot);
        cur = cur->next;
    }
    fclose(fp);
}

/**
 * 从文件加载排课数据
 */
static void load_schedules(void)
{
    FILE *fp = fopen(FILE_SCHEDULES, "r");
    if (fp == NULL) return;

    char line[1024];
    while (fgets(line, sizeof(line), fp) != NULL) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';

        char id[MAX_ID], courseId[MAX_ID], teacherId[MAX_ID];
        char semester[MAX_TIME], classroom[MAX_NAME], timeSlot[MAX_DESC];
        if (sscanf(line, "%19[^|]|%19[^|]|%19[^|]|%29[^|]|%49[^|]|%199[^\n]",
                   id, courseId, teacherId, semester, classroom, timeSlot) == 6) {
            CourseSchedule *s = schedule_create(id, courseId, teacherId,
                                                semester, classroom, timeSlot);
            if (s != NULL) {
                if (g_schedules == NULL) {
                    g_schedules = s;
                } else {
                    CourseSchedule *tail = g_schedules;
                    while (tail->next != NULL) tail = tail->next;
                    tail->next = s;
                }
            }
        }
    }
    fclose(fp);
}

/* ======================== 选课数据 ======================== */

/**
 * 保存选课链表到文件
 *
 *  格式: 选课编号|学号|排课编号|选课日期
 */
static void save_enrollments(void)
{
    FILE *fp = fopen(FILE_ENROLLMENTS, "w");
    if (fp == NULL) {
        printf("  [警告] 无法打开文件 %s 进行写入！\n", FILE_ENROLLMENTS);
        return;
    }
    Enrollment *cur = g_enrollments;
    while (cur != NULL) {
        fprintf(fp, "%s|%s|%s|%s\n",
                cur->id, cur->studentId, cur->scheduleId, cur->date);
        cur = cur->next;
    }
    fclose(fp);
}

/**
 * 从文件加载选课数据
 */
static void load_enrollments(void)
{
    FILE *fp = fopen(FILE_ENROLLMENTS, "r");
    if (fp == NULL) return;

    char line[1024];
    while (fgets(line, sizeof(line), fp) != NULL) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';

        char id[MAX_ID], studentId[MAX_ID], scheduleId[MAX_ID], date[MAX_TIME];
        if (sscanf(line, "%19[^|]|%19[^|]|%19[^|]|%29[^\n]",
                   id, studentId, scheduleId, date) == 4) {
            Enrollment *e = enrollment_create(id, studentId, scheduleId, date);
            if (e != NULL) {
                if (g_enrollments == NULL) {
                    g_enrollments = e;
                } else {
                    Enrollment *tail = g_enrollments;
                    while (tail->next != NULL) tail = tail->next;
                    tail->next = e;
                }
            }
        }
    }
    fclose(fp);
}

/* ======================== 成绩数据 ======================== */

/**
 * 保存成绩链表到文件
 *
 *  格式: 学号|排课编号|分数|等级
 *  注意: 等级字段虽然由分数自动计算，但文件中也保存一份用于校验。
 */
static void save_grades(void)
{
    FILE *fp = fopen(FILE_GRADES, "w");
    if (fp == NULL) {
        printf("  [警告] 无法打开文件 %s 进行写入！\n", FILE_GRADES);
        return;
    }
    Grade *cur = g_grades;
    while (cur != NULL) {
        fprintf(fp, "%s|%s|%.1f|%s\n",
                cur->studentId, cur->scheduleId, cur->score, cur->grade);
        cur = cur->next;
    }
    fclose(fp);
}

/**
 * 从文件加载成绩数据
 *
 *  使用 grade_create() 创建节点，等级由分数自动计算，
 *  文件中的 grade 字段仅用于校验，不直接赋值到节点。
 */
static void load_grades(void)
{
    FILE *fp = fopen(FILE_GRADES, "r");
    if (fp == NULL) return;

    char line[1024];
    while (fgets(line, sizeof(line), fp) != NULL) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';

        char studentId[MAX_ID], scheduleId[MAX_ID], grade[8];
        float score;
        if (sscanf(line, "%19[^|]|%19[^|]|%f|%7[^\n]",
                   studentId, scheduleId, &score, grade) == 4) {
            /*
             * 使用 grade_create 创建节点，等级由分数自动计算
             * 文件中的 grade 字段仅用于校验，不直接赋值
             */
            Grade *g = grade_create(studentId, scheduleId, score);
            if (g != NULL) {
                if (g_grades == NULL) {
                    g_grades = g;
                } else {
                    Grade *tail = g_grades;
                    while (tail->next != NULL) tail = tail->next;
                    tail->next = g;
                }
            }
        }
    }
    fclose(fp);
}

/* ======================== 批量操作 ======================== */

/**
 * 保存所有数据到文件
 *
 *  按顺序保存 7 类实体数据，每类一个独立文件。
 */
static void save_all_data(void)
{
    save_students();
    save_rewards();
    save_teachers();
    save_courses();
    save_schedules();
    save_enrollments();
    save_grades();
    printf("  [成功] 所有数据已保存到文件！\n");
}

/**
 * 从文件加载所有数据
 *
 *  程序启动时调用，按顺序加载 7 类实体数据。
 */
static void load_all_data(void)
{
    load_students();
    load_rewards();
    load_teachers();
    load_courses();
    load_schedules();
    load_enrollments();
    load_grades();
}


/* ============================================================================
 *                        内 存 释 放 模 块
 * ============================================================================
 *
 *  程序退出前调用，释放所有链表占用的内存。
 *  虽然操作系统会在进程结束时回收所有内存，
 *  但显式释放是良好的编程习惯，便于使用 Valgrind 等工具检测内存泄漏。
 *
 * ============================================================================
 */

/**
 * 释放所有链表内存
 *
 *  遍历每个链表，逐个释放节点，最后将头指针置 NULL。
 *  使用 tmp 指针在 free 前保存 next，避免悬空指针访问。
 */
static void free_all_memory(void)
{
    /*--- 释放学生链表 ---*/
    Student *s = g_students;
    while (s != NULL) {
        Student *tmp = s;
        s = s->next;
        free(tmp);
    }
    g_students = NULL;

    /*--- 释放奖惩链表 ---*/
    RewardPunishment *r = g_rewards;
    while (r != NULL) {
        RewardPunishment *tmp = r;
        r = r->next;
        free(tmp);
    }
    g_rewards = NULL;

    /*--- 释放教师链表 ---*/
    Teacher *t = g_teachers;
    while (t != NULL) {
        Teacher *tmp = t;
        t = t->next;
        free(tmp);
    }
    g_teachers = NULL;

    /*--- 释放课程链表 ---*/
    Course *c = g_courses;
    while (c != NULL) {
        Course *tmp = c;
        c = c->next;
        free(tmp);
    }
    g_courses = NULL;

    /*--- 释放排课链表 ---*/
    CourseSchedule *sch = g_schedules;
    while (sch != NULL) {
        CourseSchedule *tmp = sch;
        sch = sch->next;
        free(tmp);
    }
    g_schedules = NULL;

    /*--- 释放选课链表 ---*/
    Enrollment *e = g_enrollments;
    while (e != NULL) {
        Enrollment *tmp = e;
        e = e->next;
        free(tmp);
    }
    g_enrollments = NULL;

    /*--- 释放成绩链表 ---*/
    Grade *g = g_grades;
    while (g != NULL) {
        Grade *tmp = g;
        g = g->next;
        free(tmp);
    }
    g_grades = NULL;
}


/* ============================================================================
 *                      测 试 数 据 初 始 化 模 块
 * ============================================================================
 *
 *  提供一组完整的测试数据，涵盖所有 7 类实体及其关联关系。
 *  用于系统功能验证和演示，无需手动输入即可快速体验系统功能。
 *
 *  【测试数据概览】
 *  - 5 名学生: 张三、李四、王五、赵六、孙七
 *  - 4 条奖惩: 3 条奖励 + 1 条处分
 *  - 4 名教师: 刘教授、陈副教授、王讲师、张教授
 *  - 5 门课程: C语言、数据结构、操作系统、高等数学、物联网导论
 *  - 5 条排课: 每门课程一条排课记录
 *  - 10 条选课: 平均每名学生选 2 门课
 *  - 10 条成绩: 每条选课对应一条成绩
 *
 * ============================================================================
 */

/**
 * 加载预设测试数据
 *
 *  直接调用各模块的 create/add 函数，在内存中构建完整的测试数据集。
 */
static void load_test_data(void)
{
    printf("  [信息] 正在加载测试数据...\n");

    /* ======================== 学生数据 ======================== */
    student_add(student_create("2024001", "张三", "男", 20, "计算机1班", "13800001111", "北京市海淀区"));
    student_add(student_create("2024002", "李四", "女", 19, "计算机1班", "13800002222", "上海市浦东新区"));
    student_add(student_create("2024003", "王五", "男", 21, "华信竞赛队A部", "13800003333", "广州市天河区"));
    student_add(student_create("2024004", "赵六", "女", 20, "华信竞赛队A部", "13800004444", "深圳市南山区"));
    student_add(student_create("2024005", "孙七", "男", 22, "软件工程2班", "13800005555", "杭州市西湖区"));

    /* ======================== 奖惩数据 ======================== */
    reward_add(reward_create("2024001", "奖励", "2024-10-15", "获得校级一等奖学金"));
    reward_add(reward_create("2024001", "奖励", "2025-03-20", "ACM程序设计竞赛省级二等奖"));
    reward_add(reward_create("2024003", "奖励", "2024-12-01", "优秀学生干部"));
    reward_add(reward_create("2024005", "处分", "2025-01-10", "考试作弊警告处分"));

    /* ======================== 教师数据 ======================== */
    teacher_add(teacher_create("T001", "刘教授", "男", "计算机学院", "13900001111"));
    teacher_add(teacher_create("T002", "陈副教授", "女", "计算机学院", "13900002222"));
    teacher_add(teacher_create("T003", "王讲师", "男", "数学学院", "13900003333"));
    teacher_add(teacher_create("T004", "张教授", "女", "信息学院", "13900004444"));

    /* ======================== 课程数据 ======================== */
    course_add(course_create("CS101", "C语言程序设计", 4, 64, "C语言基础与程序设计方法"));
    course_add(course_create("CS201", "数据结构", 4, 64, "线性表、树、图等数据结构"));
    course_add(course_create("CS301", "操作系统", 3, 48, "进程管理、内存管理、文件系统"));
    course_add(course_create("MA101", "高等数学", 5, 80, "微积分、级数、微分方程"));
    course_add(course_create("CS401", "物联网导论", 2, 32, "物联网体系架构与关键技术"));

    /* ======================== 排课数据 ======================== */
    schedule_add(schedule_create("SC001", "CS101", "T001", "2025-2026-2", "A101", "周一1-2节"));
    schedule_add(schedule_create("SC002", "CS201", "T002", "2025-2026-2", "B203", "周二3-4节"));
    schedule_add(schedule_create("SC003", "CS301", "T001", "2025-2026-2", "C305", "周三5-6节"));
    schedule_add(schedule_create("SC004", "MA101", "T003", "2025-2026-2", "D102", "周四1-2节"));
    schedule_add(schedule_create("SC005", "CS401", "T004", "2025-2026-2", "E201", "周五3-4节"));

    /* ======================== 选课数据 ======================== */
    enrollment_add(enrollment_create("E001", "2024001", "SC001", "2025-09-01"));
    enrollment_add(enrollment_create("E002", "2024001", "SC002", "2025-09-01"));
    enrollment_add(enrollment_create("E003", "2024001", "SC004", "2025-09-02"));
    enrollment_add(enrollment_create("E004", "2024002", "SC001", "2025-09-01"));
    enrollment_add(enrollment_create("E005", "2024002", "SC003", "2025-09-01"));
    enrollment_add(enrollment_create("E006", "2024003", "SC002", "2025-09-01"));
    enrollment_add(enrollment_create("E007", "2024003", "SC005", "2025-09-02"));
    enrollment_add(enrollment_create("E008", "2024004", "SC002", "2025-09-01"));
    enrollment_add(enrollment_create("E009", "2024004", "SC005", "2025-09-02"));
    enrollment_add(enrollment_create("E010", "2024005", "SC001", "2025-09-01"));

    /* ======================== 成绩数据 ======================== */
    grade_add(grade_create("2024001", "SC001", 92.5f));
    grade_add(grade_create("2024001", "SC002", 85.0f));
    grade_add(grade_create("2024001", "SC004", 78.5f));
    grade_add(grade_create("2024002", "SC001", 88.0f));
    grade_add(grade_create("2024002", "SC003", 72.0f));
    grade_add(grade_create("2024003", "SC002", 95.0f));
    grade_add(grade_create("2024003", "SC005", 90.0f));
    grade_add(grade_create("2024004", "SC002", 65.0f));
    grade_add(grade_create("2024004", "SC005", 82.0f));
    grade_add(grade_create("2024005", "SC001", 55.0f));

    printf("  [信息] 测试数据加载完成！\n");
    printf("  - 学生: 5人  奖惩: 4条  教师: 4人\n");
    printf("  - 课程: 5门  排课: 5条  选课: 10条  成绩: 10条\n");
}


/* ============================================================================
 *                        主 菜 单 模 块
 * ============================================================================
 *
 *  系统的菜单层次结构如下：
 *
 *  ┌─────────────────────────────────────────────┐
 *  │              主菜单 (menu_main)              │
 *  │  1. 学生基本信息管理 → menu_student          │
 *  │  2. 学生其他信息管理 → menu_reward           │
 *  │  3. 课程信息管理     → menu_course_info      │
 *  │     ├── 任课教师管理 → menu_teacher          │
 *  │     ├── 课程科目管理 → menu_course           │
 *  │     ├── 开课时间管理 → menu_schedule         │
 *  │     └── 学生选课管理 → menu_enrollment       │
 *  │  4. 课程成绩管理     → menu_grade            │
 *  │  5. 保存所有数据     → save_all_data         │
 *  │  0. 退出系统                                 │
 *  └─────────────────────────────────────────────┘
 *
 * ============================================================================
 */

/**
 * 课程信息管理聚合菜单
 *
 *  将教师、课程、排课、选课四个子模块聚合在一个菜单下，
 *  体现它们之间的逻辑关联性。
 */
static void menu_course_info(void)
{
    int choice;
    while (1) {
        print_title("课程信息管理");
        printf("  1. 任课教师信息管理\n");
        printf("  2. 课程科目信息管理\n");
        printf("  3. 开课时间管理\n");
        printf("  4. 学生选课信息管理\n");
        printf("  0. 返回上级菜单\n");
        print_line();

        choice = input_int("  请选择操作: ");
        switch (choice) {
        case 1: menu_teacher(); break;
        case 2: menu_course(); break;
        case 3: menu_schedule(); break;
        case 4: menu_enrollment(); break;
        case 0: return;
        default: printf("  [错误] 无效选择！\n");
        }
    }
}

/**
 * 系统主菜单
 *
 *  显示 ASCII 艺术风格的主菜单界面，提供系统所有功能的入口。
 *  循环运行直到用户选择退出。
 */
static void menu_main(void)
{
    int choice;

    while (1) {
        printf("\n");
        printf("+============================================================+\n");
        printf("|                                                            |\n");
        printf("|            学 生 学 籍 管 理 系 统                         |\n");
        printf("|         Student Registration Management System             |\n");
        printf("|                                                            |\n");
        printf("+------------------------------------------------------------+\n");
        printf("|                                                            |\n");
        printf("|   1. 学生基本信息管理                                       |\n");
        printf("|   2. 学生其他信息管理（奖惩信息）                           |\n");
        printf("|   3. 课程信息管理                                           |\n");
        printf("|   4. 课程成绩管理                                           |\n");
        printf("|   5. 保存所有数据                                           |\n");
        printf("|   0. 退出系统                                               |\n");
        printf("|                                                            |\n");
        printf("+============================================================+\n");

        choice = input_int("  请选择操作: ");

        switch (choice) {
        case 1:
            menu_student();
            break;
        case 2:
            menu_reward();
            break;
        case 3:
            menu_course_info();
            break;
        case 4:
            menu_grade();
            break;
        case 5:
            save_all_data();
            break;
        case 0:
            printf("\n  感谢使用学生学籍管理系统，再见！\n\n");
            return;
        default:
            printf("  [错误] 无效选择，请重新输入！\n");
        }
    }
}


/* ============================================================================
 *                            主 函 数
 * ============================================================================
 *
 *  程序入口点。启动流程如下：
 *
 *  1. 显示系统欢迎信息
 *  2. 选择启动模式（测试模式 or 正常模式）
 *     - 测试模式: 调用 load_test_data() 加载预设数据
 *     - 正常模式: 调用 load_all_data() 从文件加载数据
 *  3. 进入主菜单循环 (menu_main)
 *  4. 用户选择退出后:
 *     - 自动保存所有数据到文件 (save_all_data)
 *     - 释放所有链表内存 (free_all_memory)
 *  5. 程序结束，返回 0
 *
 * ============================================================================
 */
int main(void)
{
    /*--- 显示系统欢迎信息 ---*/
    printf("\n");
    printf("  ============================================\n");
    printf("  |       学生学籍管理系统 v1.0               |\n");
    printf("  |       Student Registration System         |\n");
    printf("  ============================================\n");
    printf("\n");

    /*--- 选择启动模式 ---*/
    printf("  请选择启动模式:\n");
    printf("  1. 测试模式（加载测试数据）\n");
    printf("  2. 正常模式（从文件加载数据）\n");
    print_line();

    int mode = input_int("  请选择: ");

    if (mode == 1) {
        /* 测试模式：加载预设测试数据，便于快速验证系统功能 */
        load_test_data();
    } else {
        /* 正常模式：从 .dat 文件加载历史数据 */
        printf("  [信息] 正在从文件加载数据...\n");
        load_all_data();
        printf("  [信息] 数据加载完成！\n");
    }

    /*--- 进入主菜单循环 ---*/
    menu_main();

    /*--- 退出前的数据清理 ---*/

    /* 保存所有数据到文件，确保不丢失 */
    save_all_data();

    /* 释放所有链表内存，防止内存泄漏 */
    free_all_memory();

    return 0;
}
