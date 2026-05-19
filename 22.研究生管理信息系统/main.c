/* ╔══════════════════════════════════════════════════════════════════════════════╗
 * ║                                                                            ║
 * ║    ██████╗ ██████╗  ██████╗      ██╗███████╗ ██████╗████████╗            ║
 * ║    ██╔══██╗██╔══██╗██╔═══██╗     ██║██╔════╝██╔════╝╚══██╔══╝            ║
 * ║    ██████╔╝██████╔╝██║   ██║     ██║█████╗  ██║        ██║               ║
 * ║    ██╔═══╝ ██╔══██╗██║   ██║██   ██║██╔══╝  ██║        ██║               ║
 * ║    ██║     ██║  ██║╚██████╔╝╚█████╔╝███████╗╚██████╗   ██║               ║
 * ║    ╚═╝     ╚═╝  ╚═╝ ╚═════╝  ╚════╝ ╚══════╝ ╚═════╝   ╚═╝               ║
 * ║                                                                            ║
 * ║    ┌──────────────────────────────────────────────────────────────────┐    ║
 * ║    │  项 目 名 称：研究生管理信息系统 (Graduate Student Management)    │    ║
 * ║    │  文 件 名 称：main.c                                             │    ║
 * ║    │  功能概述    ：集登录验证、专业管理、课程管理、                    │    ║
 * ║    │               研究生管理、成绩管理于一体的综合信息系统            │    ║
 * ║    │  数据结构    ：单链表（Singly Linked List）                       │    ║
 * ║    │  持久化方案  ：文本文件 + '|' 分隔符格式                          │    ║
 * ║    │  编译方式    ：gcc -std=c99 -Wall -Wextra -o main main.c         │    ║
 * ║    └──────────────────────────────────────────────────────────────────┘    ║
 * ║                                                                            ║
 * ║  ┌─ 系统架构概览 ─────────────────────────────────────────────────────┐    ║
 * ║  │                                                                    │    ║
 * ║  │   ┌──────────┐    ┌──────────┐    ┌──────────┐    ┌──────────┐   │    ║
 * ║  │   │ 专业管理 │───>│ 课程管理 │───>│ 研究生   │───>│ 成绩管理 │   │    ║
 * ║  │   │ (Major)  │    │ (Course) │    │ (Student)│    │ (Grade)  │   │    ║
 * ║  │   └────┬─────┘    └────┬─────┘    └────┬─────┘    └────┬─────┘   │    ║
 * ║  │        │               │               │               │         │    ║
 * ║  │        ▼               ▼               ▼               ▼         │    ║
 * ║  │   ┌──────────────────────────────────────────────────────────┐   │    ║
 * ║  │   │              文本文件持久化层 (Persistence)                │   │    ║
 * ║  │   │  majors.dat │ courses.dat │ students.dat │ grades.dat    │   │    ║
 * ║  │   └──────────────────────────────────────────────────────────┘   │    ║
 * ║  │                                                                    │    ║
 * ║  └────────────────────────────────────────────────────────────────────┘    ║
 * ║                                                                            ║
 * ║  ┌─ 实体关系说明 ─────────────────────────────────────────────────────┐    ║
 * ║  │                                                                    │    ║
 * ║  │  Major (专业)  ──1:N──>  Course (课程)                            │    ║
 * ║  │  Major (专业)  ──1:N──>  Student (研究生)                         │    ║
 * ║  │  Student (研究生) ──M:N──> Course (课程)  via Grade (成绩)        │    ║
 * ║  │                                                                    │    ║
 * ║  │  Grade 使用 (student_id + course_id) 作为复合主键                  │    ║
 * ║  │                                                                    │    ║
 * ║  └────────────────────────────────────────────────────────────────────┘    ║
 * ║                                                                            ║
 * ╚══════════════════════════════════════════════════════════════════════════════╝
 */


/* ======================== 头文件引入 ======================== */
/*
 * 本项目仅依赖 C 标准库，无需第三方库：
 *   - stdio.h  : 标准输入输出（printf, scanf, fgets, fopen 等）
 *   - stdlib.h : 内存管理（malloc, free）及通用工具函数
 *   - string.h : 字符串操作（strcmp, strcpy, strncpy, strlen）
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* ═══════════════════════════════════════════════════════════════════════════════
 *                          常量与宏定义
 * ═══════════════════════════════════════════════════════════════════════════════
 *
 * 设计说明：
 *   所有字段长度常量均包含 '\0' 终止符的空间。
 *   使用宏而非 enum/const 是因为这些值在数组声明和格式化字符串中需要作为
 *   编译期常量使用，宏是最稳妥的选择。
 *
 *   数据文件名使用 .dat 后缀以区别于源代码文件，便于 .gitignore 管理。
 * ═══════════════════════════════════════════════════════════════════════════════ */

#define MAX_NAME    50          /* 名称字段最大长度（含 '\0'），用于姓名、专业名、院系名等 */
#define MAX_ID      20          /* ID 字段最大长度（含 '\0'），用于学号、编号等标识符 */
#define MAX_PWD     30          /* 密码字段最大长度（含 '\0'） */
#define MAX_LINE    256         /* 文件读取行缓冲区大小，应大于单行最大可能长度 */

/*--- 数据文件路径常量 ---*/
/*
 * 所有数据文件保存在程序运行目录下。
 * 使用宏统一管理文件名，便于将来迁移至配置文件或命令行参数。
 */
#define FILE_MAJOR  "majors.dat"        /* 专业数据文件 */
#define FILE_COURSE "courses.dat"       /* 课程数据文件 */
#define FILE_STU    "students.dat"      /* 研究生数据文件 */
#define FILE_GRADE  "grades.dat"        /* 成绩数据文件 */
#define FILE_USER   "user.dat"          /* 用户认证数据文件 */


/* ═══════════════════════════════════════════════════════════════════════════════
 *                          数据结构定义
 * ═══════════════════════════════════════════════════════════════════════════════
 *
 * 本系统采用「单链表」作为核心数据结构，原因如下：
 *   1. 课程设计要求：链表是 C 语言教学中的经典数据结构
 *   2. 动态增删：无需预先分配固定大小的数组，按需 malloc/free
 *   3. 实现简单：相比哈希表、平衡树等，链表的 CRUD 实现直观易懂
 *
 * 四条链表分别对应四个业务实体：
 *   - MajorNode   (专业)    → g_major_head
 *   - CourseNode  (课程)    → g_course_head
 *   - StudentNode (研究生)  → g_stu_head
 *   - GradeNode   (成绩)    → g_grade_head
 *
 * 每个节点结构体的最后一个字段都是 next 指针，
 * 这是 C 语言链表节点的经典布局，便于通过指针遍历整条链。
 * ═══════════════════════════════════════════════════════════════════════════════ */

/**
 * @struct MajorNode
 * @brief  专业节点 —— 存储一个专业的完整信息
 *
 * 字段说明：
 *   id         - 专业编号（主键），如 "CS"、"SE"、"AI"
 *   name       - 专业名称，如 "计算机科学与技术"
 *   department - 所属院系，如 "信息工程学院"
 *   next       - 链表指针，指向下一个专业节点
 *
 * 关系说明：
 *   一个专业下可以有多门课程（CourseNode.major_id → MajorNode.id）
 *   一个专业下可以有多名研究生（StudentNode.major_id → MajorNode.id）
 */
typedef struct MajorNode {
    char id[MAX_ID];                /* 专业编号（主键） */
    char name[MAX_NAME];            /* 专业名称 */
    char department[MAX_NAME];      /* 所属院系 */
    struct MajorNode *next;         /* 指向下一节点 */
} MajorNode;

/**
 * @struct CourseNode
 * @brief  课程节点 —— 存储一门课程的完整信息
 *
 * 字段说明：
 *   id       - 课程编号（主键），如 "C001"、"C002"
 *   name     - 课程名称，如 "高级数据结构"
 *   credit   - 学分数（整型），典型值 1~5
 *   major_id - 所属专业编号（外键），引用 MajorNode.id
 *   next     - 链表指针
 *
 * 设计权衡：
 *   major_id 采用外键方式而非直接指针，是因为文件持久化时
 *   只需存储编号字符串，加载时通过 find_major() 即可还原关联。
 */
typedef struct CourseNode {
    char id[MAX_ID];                /* 课程编号（主键） */
    char name[MAX_NAME];            /* 课程名称 */
    int  credit;                    /* 学分 */
    char major_id[MAX_ID];          /* 所属专业编号（外键 → MajorNode.id） */
    struct CourseNode *next;        /* 指向下一节点 */
} CourseNode;

/**
 * @struct StudentNode
 * @brief  研究生节点 —— 存储一名研究生的完整信息
 *
 * 字段说明：
 *   id              - 学号（主键），如 "2024001"
 *   name            - 姓名
 *   gender          - 性别（"男" / "女"）
 *   major_id        - 专业编号（外键 → MajorNode.id）
 *   enrollment_year - 入学年份，如 2024
 *   advisor         - 导师姓名
 *   next            - 链表指针
 */
typedef struct StudentNode {
    char id[MAX_ID];                /* 学号（主键） */
    char name[MAX_NAME];            /* 姓名 */
    char gender[10];                /* 性别 */
    char major_id[MAX_ID];          /* 专业编号（外键 → MajorNode.id） */
    int  enrollment_year;           /* 入学年份 */
    char advisor[MAX_NAME];         /* 导师姓名 */
    struct StudentNode *next;       /* 指向下一节点 */
} StudentNode;

/**
 * @struct GradeNode
 * @brief  成绩节点 —— 存储一条成绩记录
 *
 * 字段说明：
 *   student_id - 学号（复合主键之一，外键 → StudentNode.id）
 *   course_id  - 课程编号（复合主键之二，外键 → CourseNode.id）
 *   score      - 成绩分数（浮点型），典型范围 0.0 ~ 100.0
 *   next       - 链表指针
 *
 * 设计说明：
 *   使用 (student_id + course_id) 作为复合主键，
 *   保证同一学生同一门课程只能有一条成绩记录。
 *   查找时需要同时匹配两个字段，时间复杂度 O(n)。
 */
typedef struct GradeNode {
    char student_id[MAX_ID];        /* 学号（复合主键之一） */
    char course_id[MAX_ID];         /* 课程编号（复合主键之二） */
    float score;                    /* 成绩分数 */
    struct GradeNode *next;         /* 指向下一节点 */
} GradeNode;

/**
 * @struct UserInfo
 * @brief  用户认证信息 —— 简单的用户名/密码对
 *
 * 设计说明：
 *   当前采用明文存储密码（课程设计级别），生产环境应使用
 *   bcrypt/scrypt 等哈希算法。仅支持单用户模式。
 */
typedef struct {
    char username[MAX_NAME];        /* 用户名 */
    char password[MAX_PWD];         /* 密码（明文，生产环境应加密） */
} UserInfo;


/* ═══════════════════════════════════════════════════════════════════════════════
 *                          前向声明
 * ═══════════════════════════════════════════════════════════════════════════════
 *
 * free_all_memory() 在 load_test_data() 中被调用，而 load_test_data()
 * 定义在 free_all_memory() 之前，因此需要前向声明。
 * ═══════════════════════════════════════════════════════════════════════════════ */
static void free_all_memory(void);


/* ═══════════════════════════════════════════════════════════════════════════════
 *                          全局变量
 * ═══════════════════════════════════════════════════════════════════════════════
 *
 * 全局链表头指针设计说明：
 *   四个链表头指针作为全局变量，是因为本系统的所有模块（专业、课程、
 *   研究生、成绩）都需要访问这些数据。在 C 语言中，模块间共享数据
 *   的常见方式有：全局变量、参数传递、结构体封装。
 *
 *   本项目选择全局变量 + static 修饰，原因：
 *   1. static 限制作用域在本文件内，避免外部意外访问
 *   2. 简化函数签名，无需每个函数都传递四个头指针
 *   3. 符合课程设计的代码量和复杂度要求
 *
 *   g_ 前缀是全局变量的命名约定，提高代码可读性。
 * ═══════════════════════════════════════════════════════════════════════════════ */

static MajorNode   *g_major_head  = NULL;   /* 专业链表头指针 */
static CourseNode  *g_course_head = NULL;   /* 课程链表头指针 */
static StudentNode *g_stu_head    = NULL;   /* 研究生链表头指针 */
static GradeNode   *g_grade_head  = NULL;   /* 成绩链表头指针 */
static UserInfo     g_user;                 /* 当前登录用户信息 */


/* ═══════════════════════════════════════════════════════════════════════════════
 *                          工具函数
 * ═══════════════════════════════════════════════════════════════════════════════
 *
 * 这些是与业务逻辑无关的通用辅助函数：
 *   - clear_input_buffer() : 清除 stdin 残留字符
 *   - print_line()         : 打印分隔线
 *   - print_centered()     : 打印居中文本
 *   - safe_gets()          : 安全读取一行输入
 *
 * 设计原则：将通用逻辑抽取为独立函数，避免在业务代码中重复实现。
 * ═══════════════════════════════════════════════════════════════════════════════ */

/*
 * clear_input_buffer - 清除输入缓冲区中残留的字符
 *
 * 使用场景：
 *   scanf("%d", &choice) 读取整数后，用户输入的换行符 '\n' 会残留在
 *   stdin 缓冲区中。如果不清除，后续的 fgets()/safe_gets() 会直接
 *   读到这个残留的换行符，导致跳过用户输入。
 *
 * 实现原理：
 *   逐字符读取并丢弃，直到遇到换行符 '\n' 或文件结束符 EOF。
 *   这是 C 语言中清空 stdin 的标准做法。
 */
static void clear_input_buffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
        /* 逐字符丢弃，不做任何处理 */
    }
}

/*
 * print_line - 打印水平分隔线
 *
 * @ch:   分隔线使用的字符（如 '='、'-'、'*'）
 * @len:  分隔线字符个数
 *
 * 用于菜单和列表的视觉分隔，提高控制台输出的可读性。
 */
static void print_line(char ch, int len)
{
    for (int i = 0; i < len; i++) {
        putchar(ch);
    }
    putchar('\n');
}

/*
 * print_centered - 打印居中对齐的标题文本
 *
 * @title: 标题字符串
 * @width: 显示区域总宽度（字符数）
 *
 * 算法：计算 (width - 文本长度) / 2 作为左侧填充空格数。
 *       如果文本长度超过 width，则不填充，直接输出。
 */
static void print_centered(const char *title, int width)
{
    int len = (int)strlen(title);
    int pad = (width - len) / 2;
    if (pad < 0) pad = 0;
    for (int i = 0; i < pad; i++) {
        putchar(' ');
    }
    printf("%s\n", title);
}

/*
 * safe_gets - 安全读取一行用户输入
 *
 * @buf:    目标缓冲区
 * @size:   缓冲区大小（含 '\0' 终止符）
 * @prompt: 提示信息（可为 NULL 则不打印提示）
 *
 * 安全特性：
 *   1. 使用 fgets() 代替 gets()，防止缓冲区溢出攻击
 *      （gets() 已在 C11 标准中被移除，是不安全函数）
 *   2. 自动剥离末尾 '\n'，使字符串更干净
 *   3. 当输入超过缓冲区大小时（fgets 截断），自动清空 stdin
 *      中残留的字符，避免后续读取出错
 *
 * 实现细节：
 *   fgets 最多读取 size-1 个字符（留 1 个给 '\0'）。
 *   如果读到的字符串以 '\n' 结尾，说明整行已读完，替换为 '\0'。
 *   如果不以 '\n' 结尾，说明缓冲区已满，行中还有残留字符需要清空。
 */
static void safe_gets(char *buf, int size, const char *prompt)
{
    if (prompt != NULL) {
        printf("%s", prompt);
    }
    if (fgets(buf, size, stdin) != NULL) {
        int len = (int)strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';            /* 正常情况：剥离换行符 */
        } else if (len > 0) {
            /* 缓冲区已满，'\n' 残留在 stdin 中，需要清空 */
            clear_input_buffer();
        }
    } else {
        /* EOF 或读取失败，返回空串以保证安全性 */
        buf[0] = '\0';
    }
}


/* ═══════════════════════════════════════════════════════════════════════════════
 *                          用户认证模块
 * ═══════════════════════════════════════════════════════════════════════════════
 *
 * 本模块负责系统的用户认证，包括：
 *   - init_user()          : 初始化用户信息（从文件或默认值）
 *   - save_user()          : 保存用户信息到文件
 *   - do_login()           : 登录验证
 *   - do_change_password() : 修改密码
 *
 * 设计说明：
 *   当前仅支持单用户模式（admin），密码明文存储。
 *   这是课程设计的简化方案，生产环境应：
 *   1. 使用数据库存储用户信息
 *   2. 密码使用 bcrypt/scrypt 哈希存储
 *   3. 支持多用户和角色权限管理
 * ═══════════════════════════════════════════════════════════════════════════════ */

/*
 * init_user - 初始化用户认证信息
 *
 * 执行逻辑：
 *   1. 尝试从 user.dat 读取用户名和密码
 *   2. 如果文件存在且格式正确（读到 2 个字段），使用文件中的值
 *   3. 如果文件不存在或格式错误，创建默认账户 admin/123456
 *      并写入文件以便持久化
 *
 * 为什么需要这个函数：
 *   系统启动时必须确定登录凭据。首次运行没有 user.dat，
 *   需要一个默认账户让用户能够登录并修改密码。
 */
static void init_user(void)
{
    FILE *fp = fopen(FILE_USER, "r");
    if (fp != NULL) {
        /* 文件存在，尝试读取用户名和密码 */
        if (fscanf(fp, "%49s %29s", g_user.username, g_user.password) == 2) {
            fclose(fp);
            return;     /* 读取成功，直接返回 */
        }
        fclose(fp);
    }

    /*--- 首次运行：创建默认用户 admin/123456 ---*/
    strcpy(g_user.username, "admin");
    strcpy(g_user.password, "123456");

    fp = fopen(FILE_USER, "w");
    if (fp != NULL) {
        fprintf(fp, "%s %s\n", g_user.username, g_user.password);
        fclose(fp);
    }
}

/*
 * save_user - 将当前用户信息保存到文件
 *
 * 调用时机：用户修改密码后调用此函数持久化新密码。
 * 写入格式：用户名 + 空格 + 密码 + 换行符
 */
static void save_user(void)
{
    FILE *fp = fopen(FILE_USER, "w");
    if (fp != NULL) {
        fprintf(fp, "%s %s\n", g_user.username, g_user.password);
        fclose(fp);
    }
}

/*
 * do_login - 用户登录验证
 *
 * @return: 1 = 登录成功，0 = 用户名或密码错误
 *
 * 交互流程：
 *   1. 打印登录界面标题
 *   2. 读取用户输入的用户名和密码
 *   3. 与全局 g_user 中存储的凭据比较
 *   4. 返回验证结果
 */
static int do_login(void)
{
    char input_name[MAX_NAME];
    char input_pwd[MAX_PWD];

    /*--- 打印登录界面 ---*/
    print_line('=', 50);
    print_centered("研究生管理信息系统", 50);
    print_line('=', 50);

    safe_gets(input_name, MAX_NAME, "  用户名: ");
    safe_gets(input_pwd,   MAX_PWD,  "  密  码: ");

    /*--- 凭据比对 ---*/
    if (strcmp(input_name, g_user.username) == 0 &&
        strcmp(input_pwd,   g_user.password) == 0) {
        printf("\n  [[OK]] 登录成功！欢迎使用研究生管理信息系统。\n");
        return 1;
    }
    printf("\n  [[X]] 用户名或密码错误！\n");
    return 0;
}

/*
 * do_change_password - 修改用户密码
 *
 * 执行流程：
 *   1. 验证旧密码是否正确
 *   2. 输入新密码
 *   3. 二次确认新密码（防止误输入）
 *   4. 更新全局变量并持久化到文件
 *
 * 安全设计：
 *   - 旧密码验证防止未授权修改
 *   - 二次确认防止输入错误
 *   - 修改后立即写入文件，防止意外退出丢失
 */
static void do_change_password(void)
{
    char old_pwd[MAX_PWD];
    char new_pwd[MAX_PWD];
    char confirm_pwd[MAX_PWD];

    print_line('-', 40);
    printf("  >> 修改密码\n");
    print_line('-', 40);

    /*--- 步骤 1：验证旧密码 ---*/
    safe_gets(old_pwd, MAX_PWD, "  请输入旧密码: ");
    if (strcmp(old_pwd, g_user.password) != 0) {
        printf("  [[X]] 旧密码错误！\n");
        return;
    }

    /*--- 步骤 2 & 3：输入并确认新密码 ---*/
    safe_gets(new_pwd,     MAX_PWD, "  请输入新密码: ");
    safe_gets(confirm_pwd, MAX_PWD, "  请确认新密码: ");

    if (strcmp(new_pwd, confirm_pwd) != 0) {
        printf("  [[X]] 两次输入的密码不一致！\n");
        return;
    }

    /*--- 步骤 4：更新并保存 ---*/
    strcpy(g_user.password, new_pwd);
    save_user();
    printf("  [[OK]] 密码修改成功！\n");
}


/* ═══════════════════════════════════════════════════════════════════════════════
 *                          专业管理模块
 * ═══════════════════════════════════════════════════════════════════════════════
 *
 * 本模块实现专业的 CRUD（增删改查）操作：
 *   - create_major()  : 创建专业节点（分配内存 + 初始化字段）
 *   - find_major()    : 按编号查找专业
 *   - add_major()     : 添加新专业（交互式输入）
 *   - delete_major()  : 删除专业（从链表摘除 + 释放内存）
 *   - update_major()  : 修改专业信息
 *   - list_majors()   : 显示所有专业列表
 *   - major_menu()    : 专业管理子菜单
 *
 * 链表操作模式：
 *   所有模块的 CRUD 遵循统一模式，便于理解和维护：
 *   - 增（Create）：创建节点 → 尾插法插入链表
 *   - 删（Delete）：遍历查找 → 维护前驱指针 → 摘除节点 → free
 *   - 改（Update）：按 ID 查找 → 直接修改字段值
 *   - 查（Read）  ：遍历链表 → 按条件匹配 → 格式化输出
 * ═══════════════════════════════════════════════════════════════════════════════ */

/**
 * create_major - 创建专业节点
 *
 * @id:   专业编号，如 "CS"
 * @name: 专业名称，如 "计算机科学与技术"
 * @dept: 所属院系，如 "信息工程学院"
 * @return: 新节点指针，分配失败返回 NULL
 *
 * 实现要点：
 *   - 使用 strncpy 而非 strcpy，防止缓冲区溢出
 *   - 手动添加 '\0' 终止符，因为 strncpy 不保证终止
 *   - next 指针初始化为 NULL，由调用者负责链接
 */
static MajorNode *create_major(const char *id, const char *name, const char *dept)
{
    MajorNode *node = (MajorNode *)malloc(sizeof(MajorNode));
    if (node == NULL) {
        printf("  [[X]] 内存分配失败！\n");
        return NULL;
    }
    strncpy(node->id,         id,   MAX_ID - 1);
    node->id[MAX_ID - 1]         = '\0';
    strncpy(node->name,       name, MAX_NAME - 1);
    node->name[MAX_NAME - 1]     = '\0';
    strncpy(node->department, dept, MAX_NAME - 1);
    node->department[MAX_NAME - 1] = '\0';
    node->next = NULL;
    return node;
}

/*
 * find_major - 按编号查找专业节点
 *
 * @id: 目标专业编号
 * @return: 匹配节点指针，未找到返回 NULL
 *
 * 算法：线性遍历链表，逐个比较 id 字段。
 * 时间复杂度：O(n)，n 为专业数量。
 * 空间复杂度：O(1)
 */
static MajorNode *find_major(const char *id)
{
    MajorNode *p = g_major_head;
    while (p != NULL) {
        if (strcmp(p->id, id) == 0) {
            return p;       /* 找到匹配节点 */
        }
        p = p->next;
    }
    return NULL;            /* 遍历完毕，未找到 */
}

/*
 * add_major - 添加新专业
 *
 * 执行流程：
 *   1. 读取专业编号，检查是否已存在（防止主键冲突）
 *   2. 读取专业名称和所属院系
 *   3. 创建节点并使用尾插法插入链表末尾
 *
 * 为什么使用尾插法而非头插法：
 *   尾插法保持数据的录入顺序，使 list_majors() 输出的顺序
 *   与用户添加的顺序一致，更符合直觉。
 *   头插法虽然 O(1) 但会反转顺序，对用户不友好。
 */
static void add_major(void)
{
    char id[MAX_ID], name[MAX_NAME], dept[MAX_NAME];

    print_line('-', 40);
    printf("  >> 添加专业\n");
    print_line('-', 40);

    /*--- 步骤 1：验证编号唯一性 ---*/
    safe_gets(id, MAX_ID, "  专业编号: ");
    if (find_major(id) != NULL) {
        printf("  [[X]] 专业编号 %s 已存在！\n", id);
        return;
    }

    /*--- 步骤 2：读取其他字段 ---*/
    safe_gets(name, MAX_NAME, "  专业名称: ");
    safe_gets(dept, MAX_NAME, "  所属院系: ");

    /*--- 步骤 3：创建节点并尾插 ---*/
    MajorNode *node = create_major(id, name, dept);
    if (node == NULL) return;

    if (g_major_head == NULL) {
        g_major_head = node;                /* 链表为空，直接作为头节点 */
    } else {
        MajorNode *p = g_major_head;
        while (p->next != NULL) {           /* 遍历到链表末尾 */
            p = p->next;
        }
        p->next = node;                     /* 挂载到末尾 */
    }
    printf("  [[OK]] 专业 %s 添加成功！\n", name);
}

/*
 * delete_major - 删除指定编号的专业
 *
 * 执行流程：
 *   1. 遍历链表，找到目标节点及其前驱节点
 *   2. 摘除节点（修改前驱的 next 指针）
 *   3. 释放节点内存
 *
 * 链表删除的经典技巧 —— 维护前驱指针：
 *   单链表无法反向访问，因此删除节点时必须记录前驱节点。
 *   如果删除的是头节点（prev == NULL），需要特殊处理头指针。
 *
 * 注意：删除专业时并未级联删除该专业下的课程和研究生。
 *       这是设计简化，生产环境应实现级联删除或外键约束。
 */
static void delete_major(void)
{
    char id[MAX_ID];

    print_line('-', 40);
    printf("  >> 删除专业\n");
    print_line('-', 40);

    safe_gets(id, MAX_ID, "  请输入要删除的专业编号: ");

    /*--- 遍历查找，维护前驱指针 ---*/
    MajorNode *prev = NULL;
    MajorNode *curr = g_major_head;
    while (curr != NULL && strcmp(curr->id, id) != 0) {
        prev = curr;
        curr = curr->next;
    }

    if (curr == NULL) {
        printf("  [[X]] 未找到编号为 %s 的专业！\n", id);
        return;
    }

    /*--- 摘除节点 ---*/
    if (prev == NULL) {
        g_major_head = curr->next;          /* 删除的是头节点 */
    } else {
        prev->next = curr->next;            /* 删除中间或尾部节点 */
    }
    printf("  [[OK]] 专业 %s 已删除！\n", curr->name);
    free(curr);                             /* 释放内存，防止内存泄漏 */
}

/*
 * update_major - 修改专业信息（名称和院系）
 *
 * 注意：专业编号（主键）不允许修改，这符合数据库设计的一般原则——
 *       主键一旦确定就不应变更，否则会破坏外键引用的完整性。
 */
static void update_major(void)
{
    char id[MAX_ID];

    print_line('-', 40);
    printf("  >> 修改专业信息\n");
    print_line('-', 40);

    safe_gets(id, MAX_ID, "  请输入要修改的专业编号: ");

    MajorNode *node = find_major(id);
    if (node == NULL) {
        printf("  [[X]] 未找到编号为 %s 的专业！\n", id);
        return;
    }

    /* 显示当前信息供用户参考 */
    printf("  当前信息: %s | %s | %s\n", node->id, node->name, node->department);

    /* 直接覆盖节点字段，无需重新分配内存 */
    safe_gets(node->name,       MAX_NAME, "  新专业名称: ");
    safe_gets(node->department, MAX_NAME, "  新所属院系: ");
    printf("  [[OK]] 专业信息修改成功！\n");
}

/*
 * list_majors - 显示所有专业列表（表格形式）
 *
 * 输出格式：左对齐表格，列宽固定，便于阅读。
 * 遍历整条链表，逐行输出，最后打印总数。
 */
static void list_majors(void)
{
    print_line('-', 60);
    printf("  %-10s %-20s %-20s\n", "编号", "专业名称", "所属院系");
    print_line('-', 60);

    MajorNode *p = g_major_head;
    int count = 0;
    while (p != NULL) {
        printf("  %-10s %-20s %-20s\n", p->id, p->name, p->department);
        p = p->next;
        count++;
    }
    print_line('-', 60);
    printf("  共 %d 个专业\n", count);
}

/*
 * major_menu - 专业管理子菜单
 *
 * 采用经典的 while(1) + switch-case 菜单模式：
 *   - 循环显示菜单直到用户选择返回
 *   - 每次循环清空输入缓冲区，防止残留字符干扰
 *   - case 0 通过 return 退出循环，回到上级菜单
 */
static void major_menu(void)
{
    int choice;
    while (1) {
        print_line('*', 50);
        print_centered("专业管理", 50);
        print_line('*', 50);
        printf("  1. 查看所有专业\n");
        printf("  2. 添加专业\n");
        printf("  3. 修改专业\n");
        printf("  4. 删除专业\n");
        printf("  0. 返回上级菜单\n");
        print_line('-', 50);
        printf("  请选择: ");
        scanf("%d", &choice);
        clear_input_buffer();       /* 清除 scanf 残留的换行符 */

        switch (choice) {
            case 1: list_majors();  break;
            case 2: add_major();    break;
            case 3: update_major(); break;
            case 4: delete_major(); break;
            case 0: return;         /* 返回上级菜单 */
            default:
                printf("  [!] 无效选择，请重新输入！\n");
        }
    }
}


/* ═══════════════════════════════════════════════════════════════════════════════
 *                          课程管理模块
 * ═══════════════════════════════════════════════════════════════════════════════
 *
 * 本模块实现课程的 CRUD 操作，结构与专业管理模块完全对称。
 *
 * 业务规则：
 *   - 课程编号全局唯一
 *   - 添加课程时必须指定所属专业，且该专业必须已存在
 *   - 课程的 major_id 是外键，引用 MajorNode.id
 *
 * 设计说明：
 *   课程与专业是 N:1 关系，通过 major_id 字段关联。
 *   添加课程时会调用 find_major() 验证外键完整性，
 *   这相当于简易的「参照完整性检查」。
 * ═══════════════════════════════════════════════════════════════════════════════ */

/**
 * create_course - 创建课程节点
 *
 * @id:       课程编号，如 "C001"
 * @name:     课程名称，如 "高级数据结构"
 * @credit:   学分数（整型，典型值 1~5）
 * @major_id: 所属专业编号（外键 → MajorNode.id）
 * @return:   新节点指针，分配失败返回 NULL
 */
static CourseNode *create_course(const char *id, const char *name,
                                 int credit, const char *major_id)
{
    CourseNode *node = (CourseNode *)malloc(sizeof(CourseNode));
    if (node == NULL) {
        printf("  [[X]] 内存分配失败！\n");
        return NULL;
    }
    strncpy(node->id,       id,       MAX_ID - 1);
    node->id[MAX_ID - 1]       = '\0';
    strncpy(node->name,     name,     MAX_NAME - 1);
    node->name[MAX_NAME - 1]   = '\0';
    node->credit = credit;
    strncpy(node->major_id, major_id, MAX_ID - 1);
    node->major_id[MAX_ID - 1] = '\0';
    node->next = NULL;
    return node;
}

/*
 * find_course - 按编号查找课程节点
 * 时间复杂度：O(n)，n 为课程数量
 */
static CourseNode *find_course(const char *id)
{
    CourseNode *p = g_course_head;
    while (p != NULL) {
        if (strcmp(p->id, id) == 0) {
            return p;
        }
        p = p->next;
    }
    return NULL;
}

/*
 * add_course - 添加新课程
 *
 * 验证规则：
 *   1. 课程编号不能重复（主键唯一性）
 *   2. 所属专业编号必须在专业表中存在（外键完整性）
 *
 * 注意：验证顺序是先检查编号唯一性，再检查外键，
 *       这样可以尽早发现重复错误，减少用户等待。
 */
static void add_course(void)
{
    char id[MAX_ID], name[MAX_NAME], major_id[MAX_ID];
    int credit;

    print_line('-', 40);
    printf("  >> 添加课程\n");
    print_line('-', 40);

    safe_gets(id, MAX_ID, "  课程编号: ");
    if (find_course(id) != NULL) {
        printf("  [[X]] 课程编号 %s 已存在！\n", id);
        return;
    }
    safe_gets(name, MAX_NAME, "  课程名称: ");
    printf("  学    分: ");
    scanf("%d", &credit);
    clear_input_buffer();
    safe_gets(major_id, MAX_ID, "  所属专业编号: ");

    /*--- 外键完整性验证 ---*/
    if (find_major(major_id) == NULL) {
        printf("  [[X]] 专业编号 %s 不存在！\n", major_id);
        return;
    }

    CourseNode *node = create_course(id, name, credit, major_id);
    if (node == NULL) return;

    /*--- 尾插法插入链表 ---*/
    if (g_course_head == NULL) {
        g_course_head = node;
    } else {
        CourseNode *p = g_course_head;
        while (p->next != NULL) {
            p = p->next;
        }
        p->next = node;
    }
    printf("  [[OK]] 课程 %s 添加成功！\n", name);
}

/*
 * delete_course - 删除指定编号的课程
 *
 * 与 delete_major() 使用相同的「前驱指针」删除模式。
 * 注意：删除课程时未级联删除相关的成绩记录。
 */
static void delete_course(void)
{
    char id[MAX_ID];

    print_line('-', 40);
    printf("  >> 删除课程\n");
    print_line('-', 40);

    safe_gets(id, MAX_ID, "  请输入要删除的课程编号: ");

    CourseNode *prev = NULL;
    CourseNode *curr = g_course_head;
    while (curr != NULL && strcmp(curr->id, id) != 0) {
        prev = curr;
        curr = curr->next;
    }

    if (curr == NULL) {
        printf("  [[X]] 未找到编号为 %s 的课程！\n", id);
        return;
    }

    if (prev == NULL) {
        g_course_head = curr->next;
    } else {
        prev->next = curr->next;
    }
    printf("  [[OK]] 课程 %s 已删除！\n", curr->name);
    free(curr);
}

/*
 * update_course - 修改课程信息（名称和学分）
 *
 * 允许修改：课程名称、学分
 * 不允许修改：课程编号（主键）、所属专业（需删除重建）
 */
static void update_course(void)
{
    char id[MAX_ID];

    print_line('-', 40);
    printf("  >> 修改课程信息\n");
    print_line('-', 40);

    safe_gets(id, MAX_ID, "  请输入要修改的课程编号: ");

    CourseNode *node = find_course(id);
    if (node == NULL) {
        printf("  [[X]] 未找到编号为 %s 的课程！\n", id);
        return;
    }

    printf("  当前信息: %s | %s | %d学分 | 专业%s\n",
           node->id, node->name, node->credit, node->major_id);
    safe_gets(node->name, MAX_NAME, "  新课程名称: ");
    printf("  新学    分: ");
    scanf("%d", &node->credit);
    clear_input_buffer();
    printf("  [[OK]] 课程信息修改成功！\n");
}

/*
 * list_courses - 显示所有课程列表（表格形式）
 */
static void list_courses(void)
{
    print_line('-', 70);
    printf("  %-10s %-20s %-8s %-10s\n", "编号", "课程名称", "学分", "专业编号");
    print_line('-', 70);

    CourseNode *p = g_course_head;
    int count = 0;
    while (p != NULL) {
        printf("  %-10s %-20s %-8d %-10s\n",
               p->id, p->name, p->credit, p->major_id);
        p = p->next;
        count++;
    }
    print_line('-', 70);
    printf("  共 %d 门课程\n", count);
}

/*
 * course_menu - 课程管理子菜单
 */
static void course_menu(void)
{
    int choice;
    while (1) {
        print_line('*', 50);
        print_centered("课程管理", 50);
        print_line('*', 50);
        printf("  1. 查看所有课程\n");
        printf("  2. 添加课程\n");
        printf("  3. 修改课程\n");
        printf("  4. 删除课程\n");
        printf("  0. 返回上级菜单\n");
        print_line('-', 50);
        printf("  请选择: ");
        scanf("%d", &choice);
        clear_input_buffer();

        switch (choice) {
            case 1: list_courses();  break;
            case 2: add_course();    break;
            case 3: update_course(); break;
            case 4: delete_course(); break;
            case 0: return;
            default:
                printf("  [!] 无效选择，请重新输入！\n");
        }
    }
}


/* ═══════════════════════════════════════════════════════════════════════════════
 *                          研究生管理模块
 * ═══════════════════════════════════════════════════════════════════════════════
 *
 * 本模块实现研究生信息的 CRUD + 查询操作。
 * 比其他模块多了一个「查询」功能（query_student），
 * 因为研究生是核心实体，需要支持按学号查看详情。
 *
 * 业务规则：
 *   - 学号全局唯一
 *   - 添加时必须指定已存在的专业编号
 *   - 入学年份为整型，典型值 2000~2099
 * ═══════════════════════════════════════════════════════════════════════════════ */

/**
 * create_student - 创建研究生节点
 *
 * @id:       学号，如 "2024001"
 * @name:     姓名
 * @gender:   性别（"男" / "女"）
 * @major_id: 专业编号（外键 → MajorNode.id）
 * @year:     入学年份
 * @advisor:  导师姓名
 * @return:   新节点指针，分配失败返回 NULL
 */
static StudentNode *create_student(const char *id, const char *name,
                                   const char *gender, const char *major_id,
                                   int year, const char *advisor)
{
    StudentNode *node = (StudentNode *)malloc(sizeof(StudentNode));
    if (node == NULL) {
        printf("  [[X]] 内存分配失败！\n");
        return NULL;
    }
    strncpy(node->id,       id,       MAX_ID - 1);
    node->id[MAX_ID - 1]       = '\0';
    strncpy(node->name,     name,     MAX_NAME - 1);
    node->name[MAX_NAME - 1]   = '\0';
    strncpy(node->gender,   gender,   sizeof(node->gender) - 1);
    node->gender[sizeof(node->gender) - 1] = '\0';
    strncpy(node->major_id, major_id, MAX_ID - 1);
    node->major_id[MAX_ID - 1] = '\0';
    node->enrollment_year = year;
    strncpy(node->advisor,  advisor,  MAX_NAME - 1);
    node->advisor[MAX_NAME - 1]  = '\0';
    node->next = NULL;
    return node;
}

/*
 * find_student - 按学号查找研究生节点
 * 时间复杂度：O(n)
 */
static StudentNode *find_student(const char *id)
{
    StudentNode *p = g_stu_head;
    while (p != NULL) {
        if (strcmp(p->id, id) == 0) {
            return p;
        }
        p = p->next;
    }
    return NULL;
}

/*
 * add_student - 添加新研究生
 *
 * 验证规则：
 *   1. 学号不能重复
 *   2. 专业编号必须存在
 *
 * 注意：性别字段使用 safe_gets 读取，允许用户输入任意字符串。
 *       生产环境应做输入验证（如只允许"男"/"女"）。
 */
static void add_student(void)
{
    char id[MAX_ID], name[MAX_NAME], gender[10];
    char major_id[MAX_ID], advisor[MAX_NAME];
    int year;

    print_line('-', 40);
    printf("  >> 添加研究生\n");
    print_line('-', 40);

    safe_gets(id, MAX_ID, "  学    号: ");
    if (find_student(id) != NULL) {
        printf("  [[X]] 学号 %s 已存在！\n", id);
        return;
    }
    safe_gets(name,     MAX_NAME, "  姓    名: ");
    safe_gets(gender,   10,       "  性    别: ");
    safe_gets(major_id, MAX_ID,   "  专业编号: ");

    /*--- 外键完整性验证 ---*/
    if (find_major(major_id) == NULL) {
        printf("  [[X]] 专业编号 %s 不存在！\n", major_id);
        return;
    }

    printf("  入学年份: ");
    scanf("%d", &year);
    clear_input_buffer();
    safe_gets(advisor, MAX_NAME, "  导师姓名: ");

    StudentNode *node = create_student(id, name, gender, major_id, year, advisor);
    if (node == NULL) return;

    /*--- 尾插法 ---*/
    if (g_stu_head == NULL) {
        g_stu_head = node;
    } else {
        StudentNode *p = g_stu_head;
        while (p->next != NULL) {
            p = p->next;
        }
        p->next = node;
    }
    printf("  [[OK]] 研究生 %s 添加成功！\n", name);
}

/*
 * delete_student - 删除指定学号的研究生
 */
static void delete_student(void)
{
    char id[MAX_ID];

    print_line('-', 40);
    printf("  >> 删除研究生\n");
    print_line('-', 40);

    safe_gets(id, MAX_ID, "  请输入要删除的学号: ");

    StudentNode *prev = NULL;
    StudentNode *curr = g_stu_head;
    while (curr != NULL && strcmp(curr->id, id) != 0) {
        prev = curr;
        curr = curr->next;
    }

    if (curr == NULL) {
        printf("  [[X]] 未找到学号为 %s 的研究生！\n", id);
        return;
    }

    if (prev == NULL) {
        g_stu_head = curr->next;
    } else {
        prev->next = curr->next;
    }
    printf("  [[OK]] 研究生 %s 已删除！\n", curr->name);
    free(curr);
}

/*
 * update_student - 修改研究生信息
 *
 * 允许修改：姓名、性别、导师
 * 不允许修改：学号（主键）、专业（需删除重建）、入学年份
 */
static void update_student(void)
{
    char id[MAX_ID];

    print_line('-', 40);
    printf("  >> 修改研究生信息\n");
    print_line('-', 40);

    safe_gets(id, MAX_ID, "  请输入要修改的学号: ");

    StudentNode *node = find_student(id);
    if (node == NULL) {
        printf("  [[X]] 未找到学号为 %s 的研究生！\n", id);
        return;
    }

    printf("  当前信息: %s | %s | %s | 专业%s | %d级 | 导师:%s\n",
           node->id, node->name, node->gender,
           node->major_id, node->enrollment_year, node->advisor);
    safe_gets(node->name,    MAX_NAME, "  新姓    名: ");
    safe_gets(node->gender,  10,       "  新性    别: ");
    safe_gets(node->advisor, MAX_NAME, "  新导师姓名: ");
    printf("  [[OK]] 研究生信息修改成功！\n");
}

/*
 * list_students - 显示所有研究生列表（表格形式）
 */
static void list_students(void)
{
    print_line('-', 80);
    printf("  %-12s %-10s %-6s %-10s %-8s %-10s\n",
           "学号", "姓名", "性别", "专业编号", "入学年份", "导师");
    print_line('-', 80);

    StudentNode *p = g_stu_head;
    int count = 0;
    while (p != NULL) {
        printf("  %-12s %-10s %-6s %-10s %-8d %-10s\n",
               p->id, p->name, p->gender,
               p->major_id, p->enrollment_year, p->advisor);
        p = p->next;
        count++;
    }
    print_line('-', 80);
    printf("  共 %d 名研究生\n", count);
}

/*
 * query_student - 按学号查询研究生详情
 *
 * 与 list_students() 的区别：
 *   - list_students() 显示所有学生的简要信息（表格）
 *   - query_student() 显示单个学生的详细信息（逐字段输出）
 */
static void query_student(void)
{
    char id[MAX_ID];

    print_line('-', 40);
    printf("  >> 查询研究生\n");
    print_line('-', 40);

    safe_gets(id, MAX_ID, "  请输入学号: ");

    StudentNode *node = find_student(id);
    if (node == NULL) {
        printf("  [[X]] 未找到学号为 %s 的研究生！\n", id);
        return;
    }

    /*--- 详细信息输出 ---*/
    printf("  学号: %s\n",   node->id);
    printf("  姓名: %s\n",   node->name);
    printf("  性别: %s\n",   node->gender);
    printf("  专业: %s\n",   node->major_id);
    printf("  入学年份: %d\n", node->enrollment_year);
    printf("  导师: %s\n",   node->advisor);
}

/*
 * student_menu - 研究生管理子菜单
 */
static void student_menu(void)
{
    int choice;
    while (1) {
        print_line('*', 50);
        print_centered("研究生管理", 50);
        print_line('*', 50);
        printf("  1. 查看所有研究生\n");
        printf("  2. 添加研究生\n");
        printf("  3. 修改研究生\n");
        printf("  4. 删除研究生\n");
        printf("  5. 查询研究生\n");
        printf("  0. 返回上级菜单\n");
        print_line('-', 50);
        printf("  请选择: ");
        scanf("%d", &choice);
        clear_input_buffer();

        switch (choice) {
            case 1: list_students();   break;
            case 2: add_student();     break;
            case 3: update_student();  break;
            case 4: delete_student();  break;
            case 5: query_student();   break;
            case 0: return;
            default:
                printf("  [!] 无效选择，请重新输入！\n");
        }
    }
}


/* ═══════════════════════════════════════════════════════════════════════════════
 *                          成绩管理模块
 * ═══════════════════════════════════════════════════════════════════════════════
 *
 * 本模块实现成绩记录的 CRUD + 按学号查询功能。
 *
 * 核心特点：
 *   1. 复合主键：成绩记录使用 (student_id + course_id) 作为唯一标识
 *   2. 双重外键：student_id 引用 StudentNode，course_id 引用 CourseNode
 *   3. 聚合查询：query_grade_by_student() 支持按学号汇总成绩并计算平均分
 *
 * 添加成绩时的三层验证：
 *   ① 学号必须在研究生表中存在
 *   ② 课程编号必须在课程表中存在
 *   ③ 该学生该课程的成绩不能重复录入
 * ═══════════════════════════════════════════════════════════════════════════════ */

/**
 * create_grade - 创建成绩节点
 *
 * @student_id: 学号（复合主键之一）
 * @course_id:  课程编号（复合主键之二）
 * @score:      成绩分数（浮点型，典型范围 0.0 ~ 100.0）
 * @return:     新节点指针，分配失败返回 NULL
 */
static GradeNode *create_grade(const char *student_id, const char *course_id,
                               float score)
{
    GradeNode *node = (GradeNode *)malloc(sizeof(GradeNode));
    if (node == NULL) {
        printf("  [[X]] 内存分配失败！\n");
        return NULL;
    }
    strncpy(node->student_id, student_id, MAX_ID - 1);
    node->student_id[MAX_ID - 1] = '\0';
    strncpy(node->course_id,  course_id,  MAX_ID - 1);
    node->course_id[MAX_ID - 1]  = '\0';
    node->score = score;
    node->next = NULL;
    return node;
}

/*
 * find_grade - 按学号 + 课程编号查找成绩记录
 *
 * @student_id: 学号
 * @course_id:  课程编号
 * @return:     匹配节点指针，未找到返回 NULL
 *
 * 与其他 find 函数的区别：
 *   需要同时匹配两个字段才能确定唯一记录（复合主键）。
 *   使用短路求值（&&），第一个条件不满足时不会比较第二个条件。
 */
static GradeNode *find_grade(const char *student_id, const char *course_id)
{
    GradeNode *p = g_grade_head;
    while (p != NULL) {
        if (strcmp(p->student_id, student_id) == 0 &&
            strcmp(p->course_id,  course_id)  == 0) {
            return p;
        }
        p = p->next;
    }
    return NULL;
}

/*
 * add_grade - 添加成绩记录
 *
 * 验证流程（三层校验）：
 *   1. 学号必须存在于研究生表中（外键完整性）
 *   2. 课程编号必须存在于课程表中（外键完整性）
 *   3. 该学生该课程的成绩不能重复（复合主键唯一性）
 *
 * 设计说明：
 *   使用「尽早失败」原则——每一步验证失败都立即返回，
 *   避免执行后续无意义的操作。
 */
static void add_grade(void)
{
    char student_id[MAX_ID], course_id[MAX_ID];
    float score;

    print_line('-', 40);
    printf("  >> 添加成绩\n");
    print_line('-', 40);

    /*--- 第一层：验证学号存在 ---*/
    safe_gets(student_id, MAX_ID, "  学    号: ");
    if (find_student(student_id) == NULL) {
        printf("  [[X]] 学号 %s 不存在！\n", student_id);
        return;
    }

    /*--- 第二层：验证课程存在 ---*/
    safe_gets(course_id, MAX_ID, "  课程编号: ");
    if (find_course(course_id) == NULL) {
        printf("  [[X]] 课程编号 %s 不存在！\n", course_id);
        return;
    }

    /*--- 第三层：验证成绩不重复 ---*/
    if (find_grade(student_id, course_id) != NULL) {
        printf("  [[X]] 该学生此课程成绩已存在！\n");
        return;
    }

    printf("  成    绩: ");
    scanf("%f", &score);
    clear_input_buffer();

    GradeNode *node = create_grade(student_id, course_id, score);
    if (node == NULL) return;

    /*--- 尾插法 ---*/
    if (g_grade_head == NULL) {
        g_grade_head = node;
    } else {
        GradeNode *p = g_grade_head;
        while (p->next != NULL) {
            p = p->next;
        }
        p->next = node;
    }
    printf("  [[OK]] 成绩添加成功！\n");
}

/*
 * delete_grade - 删除成绩记录
 *
 * 使用双条件遍历查找，与 find_grade() 逻辑相同，
 * 但额外维护前驱指针以支持链表节点摘除。
 */
static void delete_grade(void)
{
    char student_id[MAX_ID], course_id[MAX_ID];

    print_line('-', 40);
    printf("  >> 删除成绩\n");
    print_line('-', 40);

    safe_gets(student_id, MAX_ID, "  学    号: ");
    safe_gets(course_id,  MAX_ID, "  课程编号: ");

    /*--- 双条件遍历查找 ---*/
    GradeNode *prev = NULL;
    GradeNode *curr = g_grade_head;
    while (curr != NULL) {
        if (strcmp(curr->student_id, student_id) == 0 &&
            strcmp(curr->course_id,  course_id)  == 0) {
            break;          /* 找到目标节点，跳出循环 */
        }
        prev = curr;
        curr = curr->next;
    }

    if (curr == NULL) {
        printf("  [[X]] 未找到该成绩记录！\n");
        return;
    }

    /*--- 摘除节点 ---*/
    if (prev == NULL) {
        g_grade_head = curr->next;
    } else {
        prev->next = curr->next;
    }
    printf("  [[OK]] 成绩记录已删除！\n");
    free(curr);
}

/*
 * update_grade - 修改成绩分数
 *
 * 定位方式：按 (student_id + course_id) 复合主键查找
 * 修改内容：仅修改 score 字段
 */
static void update_grade(void)
{
    char student_id[MAX_ID], course_id[MAX_ID];

    print_line('-', 40);
    printf("  >> 修改成绩\n");
    print_line('-', 40);

    safe_gets(student_id, MAX_ID, "  学    号: ");
    safe_gets(course_id,  MAX_ID, "  课程编号: ");

    GradeNode *node = find_grade(student_id, course_id);
    if (node == NULL) {
        printf("  [[X]] 未找到该成绩记录！\n");
        return;
    }

    printf("  当前成绩: %.1f\n", node->score);
    printf("  新成  绩: ");
    scanf("%f", &node->score);
    clear_input_buffer();
    printf("  [[OK]] 成绩修改成功！\n");
}

/*
 * list_grades - 显示所有成绩记录列表
 */
static void list_grades(void)
{
    print_line('-', 60);
    printf("  %-14s %-12s %-10s\n", "学号", "课程编号", "成绩");
    print_line('-', 60);

    GradeNode *p = g_grade_head;
    int count = 0;
    while (p != NULL) {
        printf("  %-14s %-12s %-10.1f\n",
               p->student_id, p->course_id, p->score);
        p = p->next;
        count++;
    }
    print_line('-', 60);
    printf("  共 %d 条成绩记录\n", count);
}

/*
 * query_grade_by_student - 按学号查询该学生的所有成绩及平均分
 *
 * 算法思路：
 *   一次遍历成绩链表，同时完成两个任务：
 *   1. 筛选出 student_id 匹配的记录并输出
 *   2. 累加分数和计数，用于计算平均分
 *
 * 时间复杂度：O(n)，n 为成绩记录总数
 * 空间复杂度：O(1)，只使用了常数个临时变量
 *
 * 这是「单次遍历，多任务并行」的典型应用，
 * 比先筛选再遍历求和的方式更高效。
 */
static void query_grade_by_student(void)
{
    char student_id[MAX_ID];

    print_line('-', 40);
    printf("  >> 查询学生成绩\n");
    print_line('-', 40);

    safe_gets(student_id, MAX_ID, "  请输入学号: ");

    /*--- 验证学号存在 ---*/
    if (find_student(student_id) == NULL) {
        printf("  [[X]] 学号 %s 不存在！\n", student_id);
        return;
    }

    print_line('-', 60);
    printf("  学号: %s 的成绩列表:\n", student_id);
    print_line('-', 60);
    printf("  %-12s %-10s\n", "课程编号", "成绩");
    print_line('-', 60);

    /*--- 单次遍历：筛选 + 累加 ---*/
    GradeNode *p = g_grade_head;
    int count = 0;
    float total = 0.0f;
    while (p != NULL) {
        if (strcmp(p->student_id, student_id) == 0) {
            printf("  %-12s %-10.1f\n", p->course_id, p->score);
            total += p->score;      /* 累加分数 */
            count++;                /* 累加课程数 */
        }
        p = p->next;
    }

    /*--- 输出统计结果 ---*/
    if (count > 0) {
        print_line('-', 60);
        printf("  共 %d 门课程, 平均分: %.1f\n", count, total / (float)count);
    } else {
        printf("  暂无成绩记录\n");
    }
}

/*
 * grade_menu - 成绩管理子菜单
 */
static void grade_menu(void)
{
    int choice;
    while (1) {
        print_line('*', 50);
        print_centered("成绩管理", 50);
        print_line('*', 50);
        printf("  1. 查看所有成绩\n");
        printf("  2. 添加成绩\n");
        printf("  3. 修改成绩\n");
        printf("  4. 删除成绩\n");
        printf("  5. 查询学生成绩\n");
        printf("  0. 返回上级菜单\n");
        print_line('-', 50);
        printf("  请选择: ");
        scanf("%d", &choice);
        clear_input_buffer();

        switch (choice) {
            case 1: list_grades();            break;
            case 2: add_grade();              break;
            case 3: update_grade();           break;
            case 4: delete_grade();           break;
            case 5: query_grade_by_student(); break;
            case 0: return;
            default:
                printf("  [!] 无效选择，请重新输入！\n");
        }
    }
}


/* ═══════════════════════════════════════════════════════════════════════════════
 *                          文件读写模块
 * ═══════════════════════════════════════════════════════════════════════════════
 *
 * 本模块负责链表数据的持久化，实现内存与文件之间的双向转换：
 *   - save_xxx() : 链表 → 文件（序列化）
 *   - load_xxx() : 文件 → 链表（反序列化）
 *
 * 文件格式设计：
 *   采用纯文本 + '|' 分隔符格式，每行一条记录。
 *   示例：CS|计算机科学与技术|信息工程学院
 *
 *   选择 '|' 而非 ',' 或 '\t' 作为分隔符的原因：
 *   1. 逗号可能出现在名称字段中（如 "数据结构,算法"）
 *   2. 制表符在不同编辑器中显示不一致
 *   3. '|' 在中文环境下极少出现在数据字段中
 *
 *   使用 sscanf 的 %[^|] 格式说明符解析以 '|' 分隔的字段，
 *   %[^|] 表示"读取直到遇到 '|' 为止的所有字符"。
 *
 * 保存与加载的对称性：
 *   每个 save 函数的输出格式必须与对应 load 函数的输入格式完全匹配，
 *   否则会导致数据丢失或解析错误。
 * ═══════════════════════════════════════════════════════════════════════════════ */

/*
 * save_majors - 保存专业链表到 majors.dat
 *
 * 输出格式：id|name|department\n
 * 示例：CS|计算机科学与技术|信息工程学院
 */
static void save_majors(void)
{
    FILE *fp = fopen(FILE_MAJOR, "w");
    if (fp == NULL) return;

    MajorNode *p = g_major_head;
    while (p != NULL) {
        fprintf(fp, "%s|%s|%s\n", p->id, p->name, p->department);
        p = p->next;
    }
    fclose(fp);
}

/*
 * load_majors - 从 majors.dat 加载专业数据到链表
 *
 * 解析逻辑：
 *   逐行读取文件，使用 sscanf + %[^|] 分割字段，
 *   成功解析 3 个字段后创建节点并尾插到链表。
 *
 * 容错设计：
 *   - 文件不存在时静默返回（首次运行场景）
 *   - 格式错误的行被跳过（sscanf 返回值 != 3）
 *   - 内存分配失败时跳过该行（create_major 返回 NULL）
 */
static void load_majors(void)
{
    FILE *fp = fopen(FILE_MAJOR, "r");
    if (fp == NULL) return;         /* 文件不存在，静默返回 */

    char line[MAX_LINE];
    while (fgets(line, sizeof(line), fp) != NULL) {
        char id[MAX_ID], name[MAX_NAME], dept[MAX_NAME];
        if (sscanf(line, "%[^|]|%[^|]|%[^\n]", id, name, dept) == 3) {
            MajorNode *node = create_major(id, name, dept);
            if (node == NULL) continue;
            /* 尾插法 */
            if (g_major_head == NULL) {
                g_major_head = node;
            } else {
                MajorNode *tail = g_major_head;
                while (tail->next != NULL) {
                    tail = tail->next;
                }
                tail->next = node;
            }
        }
    }
    fclose(fp);
}

/*
 * save_courses - 保存课程链表到 courses.dat
 * 输出格式：id|name|credit|major_id\n
 */
static void save_courses(void)
{
    FILE *fp = fopen(FILE_COURSE, "w");
    if (fp == NULL) return;

    CourseNode *p = g_course_head;
    while (p != NULL) {
        fprintf(fp, "%s|%s|%d|%s\n", p->id, p->name, p->credit, p->major_id);
        p = p->next;
    }
    fclose(fp);
}

/*
 * load_courses - 从 courses.dat 加载课程数据到链表
 */
static void load_courses(void)
{
    FILE *fp = fopen(FILE_COURSE, "r");
    if (fp == NULL) return;

    char line[MAX_LINE];
    while (fgets(line, sizeof(line), fp) != NULL) {
        char id[MAX_ID], name[MAX_NAME], major_id[MAX_ID];
        int credit;
        if (sscanf(line, "%[^|]|%[^|]|%d|%[^\n]",
                   id, name, &credit, major_id) == 4) {
            CourseNode *node = create_course(id, name, credit, major_id);
            if (node == NULL) continue;
            if (g_course_head == NULL) {
                g_course_head = node;
            } else {
                CourseNode *tail = g_course_head;
                while (tail->next != NULL) {
                    tail = tail->next;
                }
                tail->next = node;
            }
        }
    }
    fclose(fp);
}

/*
 * save_students - 保存研究生链表到 students.dat
 * 输出格式：id|name|gender|major_id|enrollment_year|advisor\n
 */
static void save_students(void)
{
    FILE *fp = fopen(FILE_STU, "w");
    if (fp == NULL) return;

    StudentNode *p = g_stu_head;
    while (p != NULL) {
        fprintf(fp, "%s|%s|%s|%s|%d|%s\n",
                p->id, p->name, p->gender,
                p->major_id, p->enrollment_year, p->advisor);
        p = p->next;
    }
    fclose(fp);
}

/*
 * load_students - 从 students.dat 加载研究生数据到链表
 */
static void load_students(void)
{
    FILE *fp = fopen(FILE_STU, "r");
    if (fp == NULL) return;

    char line[MAX_LINE];
    while (fgets(line, sizeof(line), fp) != NULL) {
        char id[MAX_ID], name[MAX_NAME], gender[10];
        char major_id[MAX_ID], advisor[MAX_NAME];
        int year;
        if (sscanf(line, "%[^|]|%[^|]|%[^|]|%[^|]|%d|%[^\n]",
                   id, name, gender, major_id, &year, advisor) == 6) {
            StudentNode *node = create_student(id, name, gender,
                                               major_id, year, advisor);
            if (node == NULL) continue;
            if (g_stu_head == NULL) {
                g_stu_head = node;
            } else {
                StudentNode *tail = g_stu_head;
                while (tail->next != NULL) {
                    tail = tail->next;
                }
                tail->next = node;
            }
        }
    }
    fclose(fp);
}

/*
 * save_grades - 保存成绩链表到 grades.dat
 * 输出格式：student_id|course_id|score\n
 * 注意：score 使用 %.1f 格式，保留一位小数
 */
static void save_grades(void)
{
    FILE *fp = fopen(FILE_GRADE, "w");
    if (fp == NULL) return;

    GradeNode *p = g_grade_head;
    while (p != NULL) {
        fprintf(fp, "%s|%s|%.1f\n", p->student_id, p->course_id, p->score);
        p = p->next;
    }
    fclose(fp);
}

/*
 * load_grades - 从 grades.dat 加载成绩数据到链表
 */
static void load_grades(void)
{
    FILE *fp = fopen(FILE_GRADE, "r");
    if (fp == NULL) return;

    char line[MAX_LINE];
    while (fgets(line, sizeof(line), fp) != NULL) {
        char student_id[MAX_ID], course_id[MAX_ID];
        float score;
        if (sscanf(line, "%[^|]|%[^|]|%f", student_id, course_id, &score) == 3) {
            GradeNode *node = create_grade(student_id, course_id, score);
            if (node == NULL) continue;
            if (g_grade_head == NULL) {
                g_grade_head = node;
            } else {
                GradeNode *tail = g_grade_head;
                while (tail->next != NULL) {
                    tail = tail->next;
                }
                tail->next = node;
            }
        }
    }
    fclose(fp);
}

/*
 * save_all_data - 一键保存所有数据
 *
 * 按照 专业 → 课程 → 研究生 → 成绩 的顺序保存。
 * 顺序不重要（四个文件相互独立），但保持与 load_all_data 一致的顺序
 * 便于代码阅读和维护。
 */
static void save_all_data(void)
{
    save_majors();
    save_courses();
    save_students();
    save_grades();
}

/*
 * load_all_data - 一键加载所有数据
 *
 * 加载顺序很重要：必须先加载专业，再加载课程和研究生，
 * 因为课程和研究生的外键验证依赖于专业数据已就绪。
 * 当前实现中 load 函数不做外键验证（简化设计），所以顺序
 * 实际上不影响正确性，但保持逻辑顺序是良好习惯。
 */
static void load_all_data(void)
{
    load_majors();
    load_courses();
    load_students();
    load_grades();
}


/* ═══════════════════════════════════════════════════════════════════════════════
 *                          测试数据模块
 * ═══════════════════════════════════════════════════════════════════════════════
 *
 * 本模块在首次运行时自动填充示例数据，便于用户快速体验系统功能。
 *
 * 设计思路：
 *   1. 检查 majors.dat 是否存在（作为「是否首次运行」的判断依据）
 *   2. 如果不存在，构建测试数据链表 → 写入文件 → 释放内存
 *   3. 后续由 load_all_data() 从文件统一加载
 *
 * 为什么要先写文件再释放内存：
 *   load_test_data() 在 load_all_data() 之前调用，
 *   如果不写文件就释放内存，数据会丢失。
 *   写入文件后释放，再由 load_all_data() 重新加载，
 *   保证数据的一致性和完整性。
 * ═══════════════════════════════════════════════════════════════════════════════ */

/*
 * load_test_data - 加载内置测试数据
 *
 * 测试数据概览：
 *   - 4 个专业：CS、SE、IOT、AI
 *   - 5 门课程：高级数据结构、机器学习、嵌入式系统、软件架构、深度学习
 *   - 4 名研究生：张三、李四、王五、赵六
 *   - 6 条成绩：覆盖不同学生和课程的组合
 */
static void load_test_data(void)
{
    /*--- 检查是否已存在数据文件（非首次运行则跳过） ---*/
    FILE *fp = fopen(FILE_MAJOR, "r");
    if (fp != NULL) {
        fclose(fp);
        return;         /* 文件已存在，说明已有数据，跳过 */
    }

    /* ======================== 专业数据 ======================== */
    g_major_head = create_major("CS",  "计算机科学与技术", "信息工程学院");
    g_major_head->next = create_major("SE",  "软件工程",       "信息工程学院");
    g_major_head->next->next = create_major("IOT", "物联网工程",  "信息工程学院");
    g_major_head->next->next->next = create_major("AI",  "人工智能", "信息工程学院");

    /* ======================== 课程数据 ======================== */
    g_course_head = create_course("C001", "高级数据结构", 3, "CS");
    g_course_head->next = create_course("C002", "机器学习",     3, "AI");
    g_course_head->next->next = create_course("C003", "嵌入式系统", 3, "IOT");
    g_course_head->next->next->next = create_course("C004", "软件架构", 3, "SE");
    g_course_head->next->next->next->next = create_course("C005", "深度学习", 3, "AI");

    /* ======================== 研究生数据 ======================== */
    g_stu_head = create_student("2024001", "张三", "男", "CS",  2024, "李教授");
    g_stu_head->next = create_student("2024002", "李四", "女", "AI",  2024, "王教授");
    g_stu_head->next->next = create_student("2024003", "王五", "男", "IOT", 2024, "赵教授");
    g_stu_head->next->next->next = create_student("2024004", "赵六", "女", "SE",  2024, "刘教授");

    /* ======================== 成绩数据 ======================== */
    g_grade_head = create_grade("2024001", "C001", 92.5f);
    g_grade_head->next = create_grade("2024001", "C002", 88.0f);
    g_grade_head->next->next = create_grade("2024002", "C002", 95.0f);
    g_grade_head->next->next->next = create_grade("2024002", "C005", 91.5f);
    g_grade_head->next->next->next->next = create_grade("2024003", "C003", 87.0f);
    g_grade_head->next->next->next->next->next = create_grade("2024004", "C004", 93.0f);

    /*--- 写入文件后释放内存，后续由 load_all_data() 统一加载 ---*/
    save_all_data();
    free_all_memory();
    printf("  [i] 已加载默认测试数据。\n");
}


/* ═══════════════════════════════════════════════════════════════════════════════
 *                          内存管理模块
 * ═══════════════════════════════════════════════════════════════════════════════
 *
 * 本模块负责程序退出前的内存清理。
 *
 * 为什么需要手动释放内存：
 *   C 语言没有垃圾回收机制，所有 malloc 分配的内存必须手动 free。
 *   虽然程序退出时操作系统会回收所有内存，但养成良好的 free 习惯
 *   是 C 程序员的基本素养，也有助于使用 Valgrind 等工具检测内存泄漏。
 *
 * 释放模式：
 *   对每条链表使用「保存 next → 释放当前 → 移动到 next」的经典模式。
 *   不能先 free 再访问 next，因为 free 后指针变为悬空指针（dangling pointer）。
 * ═══════════════════════════════════════════════════════════════════════════════ */

/*
 * free_all_memory - 释放全部四条链表的内存
 *
 * 调用时机：
 *   1. 程序正常退出时（main 函数末尾）
 *   2. 登录失败退出时（main 函数中）
 *   3. load_test_data() 写入文件后释放临时链表
 *
 * 释放后将所有头指针置为 NULL，防止悬空指针。
 */
static void free_all_memory(void)
{
    /*--- 释放专业链表 ---*/
    MajorNode *mp = g_major_head;
    while (mp != NULL) {
        MajorNode *tmp = mp;        /* 保存当前节点 */
        mp = mp->next;              /* 移动到下一个节点 */
        free(tmp);                  /* 释放当前节点 */
    }
    g_major_head = NULL;

    /*--- 释放课程链表 ---*/
    CourseNode *cp = g_course_head;
    while (cp != NULL) {
        CourseNode *tmp = cp;
        cp = cp->next;
        free(tmp);
    }
    g_course_head = NULL;

    /*--- 释放研究生链表 ---*/
    StudentNode *sp = g_stu_head;
    while (sp != NULL) {
        StudentNode *tmp = sp;
        sp = sp->next;
        free(tmp);
    }
    g_stu_head = NULL;

    /*--- 释放成绩链表 ---*/
    GradeNode *gp = g_grade_head;
    while (gp != NULL) {
        GradeNode *tmp = gp;
        gp = gp->next;
        free(tmp);
    }
    g_grade_head = NULL;
}


/* ═══════════════════════════════════════════════════════════════════════════════
 *                          主菜单
 * ═══════════════════════════════════════════════════════════════════════════════
 *
 * 主菜单是系统的功能入口，将用户引导至四个子模块：
 *   1. 专业管理  → major_menu()
 *   2. 课程管理  → course_menu()
 *   3. 研究生管理 → student_menu()
 *   4. 成绩管理  → grade_menu()
 *   5. 修改密码  → do_change_password()
 *   0. 退出系统  → 保存数据并退出
 *
 * 退出时自动保存所有数据，防止用户忘记保存导致数据丢失。
 * ═══════════════════════════════════════════════════════════════════════════════ */

/*
 * main_menu - 主菜单循环
 *
 * 使用 while(1) 无限循环 + switch-case 分发，是 C 语言
 * 控制台菜单程序的标准模式。用户选择 0 时通过 return 退出循环。
 */
static void main_menu(void)
{
    int choice;
    while (1) {
        print_line('*', 50);
        print_centered("研究生管理信息系统", 50);
        print_line('*', 50);
        printf("  1. 专业管理\n");
        printf("  2. 课程管理\n");
        printf("  3. 研究生管理\n");
        printf("  4. 成绩管理\n");
        printf("  5. 修改密码\n");
        printf("  0. 退出系统\n");
        print_line('-', 50);
        printf("  请选择: ");
        scanf("%d", &choice);
        clear_input_buffer();

        switch (choice) {
            case 1: major_menu();         break;
            case 2: course_menu();        break;
            case 3: student_menu();       break;
            case 4: grade_menu();         break;
            case 5: do_change_password(); break;
            case 0:
                /*--- 退出前自动保存所有数据 ---*/
                save_all_data();
                printf("\n  [[OK]] 数据已保存，感谢使用，再见！\n\n");
                return;
            default:
                printf("  [!] 无效选择，请重新输入！\n");
        }
    }
}


/* ═══════════════════════════════════════════════════════════════════════════════
 *                          主函数（程序入口）
 * ═══════════════════════════════════════════════════════════════════════════════
 *
 * main() 是整个程序的入口点，负责协调各模块的初始化和执行顺序。
 *
 * 整体执行流程（六步走）：
 *
 *   ┌─────────────────────────────────────────────┐
 *   │  步骤 1：init_user()                         │
 *   │  初始化用户认证信息（从文件或默认 admin）     │
 *   └──────────────────────┬──────────────────────┘
 *                          ▼
 *   ┌─────────────────────────────────────────────┐
 *   │  步骤 2：load_test_data()                    │
 *   │  首次运行时填充示例数据（非首次则跳过）       │
 *   └──────────────────────┬──────────────────────┘
 *                          ▼
 *   ┌─────────────────────────────────────────────┐
 *   │  步骤 3：load_all_data()                     │
 *   │  从文件加载数据到内存链表                     │
 *   └──────────────────────┬──────────────────────┘
 *                          ▼
 *   ┌─────────────────────────────────────────────┐
 *   │  步骤 4：do_login() × 3                      │
 *   │  登录验证（最多 3 次尝试）                    │
 *   └──────────────────────┬──────────────────────┘
 *                          ▼
 *   ┌─────────────────────────────────────────────┐
 *   │  步骤 5：main_menu()                         │
 *   │  进入功能主菜单（用户操作循环）               │
 *   └──────────────────────┬──────────────────────┘
 *                          ▼
 *   ┌─────────────────────────────────────────────┐
 *   │  步骤 6：free_all_memory()                   │
 *   │  释放所有动态内存，程序退出                   │
 *   └─────────────────────────────────────────────┘
 *
 * @return 0 = 正常退出，1 = 登录失败退出
 */
int main(void)
{
    /* ======================== 步骤 1：初始化用户认证 ======================== */
    /*
     * 从 user.dat 读取用户名和密码。
     * 如果文件不存在（首次运行），创建默认账户 admin/123456。
     */
    init_user();

    /* ======================== 步骤 2：加载测试数据 ======================== */
    /*
     * 仅在数据文件不存在时执行。
     * 写入文件后释放内存，由下一步统一从文件加载。
     */
    load_test_data();

    /* ======================== 步骤 3：从文件加载数据 ======================== */
    /*
     * 将四个 .dat 文件中的数据反序列化到内存链表中。
     * 此时链表中包含完整的历史数据（或刚写入的测试数据）。
     */
    load_all_data();

    /* ======================== 步骤 4：登录验证 ======================== */
    /*
     * 最多允许 3 次登录尝试，超过则退出程序。
     * 这是简单的暴力破解防护，生产环境应增加锁定机制。
     */
    int max_attempts = 3;
    int logged_in = 0;
    for (int i = 0; i < max_attempts; i++) {
        if (do_login()) {
            logged_in = 1;
            break;
        }
        if (i < max_attempts - 1) {
            printf("  还剩 %d 次尝试机会。\n", max_attempts - 1 - i);
        }
    }

    if (!logged_in) {
        printf("\n  [[X]] 登录失败次数过多，程序退出。\n");
        free_all_memory();
        return 1;
    }

    /* ======================== 步骤 5：进入功能主菜单 ======================== */
    /*
     * main_menu() 内部是 while(1) 循环，
     * 用户选择「退出系统」时才会从这里返回。
     */
    main_menu();

    /* ======================== 步骤 6：清理并退出 ======================== */
    /*
     * 释放所有链表节点的内存。
     * 虽然程序即将退出，但保持良好的内存管理习惯。
     */
    free_all_memory();
    return 0;
}
