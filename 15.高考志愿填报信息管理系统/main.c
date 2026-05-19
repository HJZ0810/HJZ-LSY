/*
 *  ╔══════════════════════════════════════════════════════════════════════════╗
 *  ║                                                                        ║
 *  ║              高 考 志 愿 填 报 信 息 管 理 系 统                        ║
 *  ║         College Entrance Examination Volunteer Filing System            ║
 *  ║                                                                        ║
 *  ╠══════════════════════════════════════════════════════════════════════════╣
 *  ║                                                                        ║
 *  ║  【项目简介】                                                           ║
 *  ║      本系统面向高考志愿填报场景，提供考生信息、专业信息和志愿填报        ║
 *  ║      三大模块的完整增删改查（CRUD）功能。系统采用纯 C99 标准编写，       ║
 *  ║      以单向链表作为核心数据结构，通过文件实现数据持久化，                ║
 *  ║      界面采用经典的菜单驱动（Menu-Driven）交互模式。                    ║
 *  ║                                                                        ║
 *  ║  【核心数据结构】                                                       ║
 *  ║      Student   — 考生信息链表节点（考号为唯一主键）                      ║
 *  ║      Major     — 专业信息链表节点（招生代码为唯一主键）                  ║
 *  ║      Volunteer — 志愿填报链表节点（考号+专业代码构成复合外键）           ║
 *  ║                                                                        ║
 *  ║  【设计决策】                                                           ║
 *  ║      1. 链表 vs 数组：链表支持动态增删，无需预分配空间，                 ║
 *  ║         适合本场景下记录数量不确定的特点。                              ║
 *  ║      2. 头插法：插入操作 O(1)，但文件顺序与链表遍历顺序相反。            ║
 *  ║         本系统以插入效率为优先，接受遍历顺序的微小差异。                 ║
 *  ║      3. 文件格式选用 '|' 分隔的纯文本，便于调试和人工检查。              ║
 *  ║                                                                        ║
 *  ║  【作者信息】                                                           ║
 *  ║      学生姓名：惠俊卓                                                   ║
 *  ║      学号：424123888888                                             ║
 *  ║      班级：华信竞赛队A部║
 *  ║      审核：HuiJunzhuo║
 *  ║      学年学期：2025-2026学年第二学期算法复习║
 *  ║                                                                        ║
 *  ║  【编译与运行】                                                         ║
 *  ║      编译：gcc -std=c99 -o main main.c                                 ║
 *  ║      运行：./main                                                       ║
 *  ║                                                                        ║
 *  ╚══════════════════════════════════════════════════════════════════════════╝
 */

/* ==========================================================================
 *  头文件引入
 * ==========================================================================
 *  stdio.h  — 标准输入输出（printf, fgets, fopen 等）
 *  stdlib.h — 内存分配（calloc, free）及类型转换（atoi）
 *  string.h — 字符串操作（strcmp, strcpy, strncpy, strlen）
 * ========================================================================== */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ======================== 宏定义 ======================== */

/*
 * 数据文件路径宏
 * ----------------
 * 三个 .dat 文件分别存储考生、专业和志愿数据。
 * 文件位于程序运行目录下，采用纯文本 '|' 分隔格式。
 * 选择 .dat 后缀而非 .txt，是为了在文件管理器中与普通文本区分。
 */
#define FILE_STUDENT   "students.dat"      /* 考生信息持久化文件 */
#define FILE_MAJOR     "majors.dat"        /* 专业信息持久化文件 */
#define FILE_VOLUNTEER "volunteers.dat"    /* 志愿填报持久化文件 */

/*
 * 缓冲区大小宏
 * ------------
 * MAX_STR  — 单个字段（姓名、考号等）的最大长度，含 '\0'。
 *            64 字节对中文姓名、地址等绰绰有余。
 * MAX_LINE — 从文件读取一行时的缓冲区大小，256 字节足够容纳
 *            一条完整的 '|' 分隔记录。
 */
#define MAX_STR  64
#define MAX_LINE 256

/* ======================== 数据结构定义 ======================== */

/*
 * struct Student — 考生信息节点
 * --------------------------------
 * 采用单向链表存储。每个节点代表一名考生，包含其基本信息。
 *
 * 字段说明：
 *   name[]    — 考生姓名，最多 63 个有效字符
 *   id[]      — 考号，全局唯一标识，也是志愿表的外键引用目标
 *   school[]  — 毕业学校名称
 *   score     — 高考总分，整数类型（实际可扩展为 float 支持小数）
 *   address[] — 家庭住址
 *   phone[]   — 联系电话
 *   next      — 链表后继指针，NULL 表示链表末尾
 *
 * 设计说明：
 *   考号（id）作为主键而非使用自增整数，是因为考号在业务中具有
 *   真实含义，且由外部系统（教育考试院）分配，天然具备唯一性。
 */
typedef struct Student {
    char name[MAX_STR];       /* 考生姓名 */
    char id[MAX_STR];         /* 考号（唯一主键） */
    char school[MAX_STR];     /* 毕业学校 */
    int  score;               /* 高考总分 */
    char address[MAX_STR];    /* 家庭住址 */
    char phone[MAX_STR];      /* 联系电话 */
    struct Student *next;     /* 链表后继指针 */
} Student;

/*
 * struct Major — 专业信息节点
 * --------------------------------
 * 每个节点代表一个高校招生专业，包含招生计划信息。
 *
 * 字段说明：
 *   code[]      — 招生代码，全局唯一标识（如"10001"）
 *   name[]      — 专业名称（如"计算机科学"）
 *   category[]  — 学科分类（如"工学"、"理学"）
 *   university[]— 所属院校名称
 *   planCount   — 计划招生人数，用于后续可扩展的录取匹配功能
 *   next        — 链表后继指针
 *
 * 设计说明：
 *   招生代码（code）作为主键，而非使用专业名称，是因为同一名称的
 *   专业在不同院校可能有不同的招生代码，代码才是唯一标识。
 */
typedef struct Major {
    char code[MAX_STR];       /* 招生代码（唯一主键） */
    char name[MAX_STR];       /* 专业名称 */
    char category[MAX_STR];   /* 学科分类 */
    char university[MAX_STR]; /* 所属院校 */
    int  planCount;           /* 计划招生人数 */
    struct Major *next;       /* 链表后继指针 */
} Major;

/*
 * struct Volunteer — 志愿填报记录节点
 * --------------------------------------
 * 每个节点记录一名考生填报的一个专业志愿。
 * 这是考生与专业之间的"多对多关系表"。
 *
 * 字段说明：
 *   studentId[] — 考生考号（外键 → Student.id）
 *   majorCode[] — 专业招生代码（外键 → Major.code）
 *   adjust[]    — 是否服从调剂（"是"/"否"）
 *   remark[]    — 备注信息（如"第一志愿"、"第二志愿"）
 *   next        — 链表后继指针
 *
 * 设计说明：
 *   志愿表本质上是一个关联表（Association Table），连接考生和专业。
 *   在关系型数据库中通常会用联合主键（studentId + majorCode），
 *   本系统通过在添加时检查重复来模拟这一约束。
 */
typedef struct Volunteer {
    char studentId[MAX_STR];  /* 考生考号（外键） */
    char majorCode[MAX_STR];  /* 专业代码（外键） */
    char adjust[MAX_STR];     /* 调剂说明 */
    char remark[MAX_STR];     /* 备注 */
    struct Volunteer *next;   /* 链表后继指针 */
} Volunteer;

/* ======================== 全局链表头指针 ======================== */

/*
 * 全局头指针
 * ----------
 * 三个静态全局变量分别指向三条链表的头节点。
 * 使用 static 修饰，限制作用域在本翻译单元内，避免命名冲突。
 * 初始值为 NULL，表示链表为空。
 *
 * 为什么用全局变量？
 *   本系统规模较小，模块间共享数据需求明确。
 *   全局变量简化了函数间的数据传递，避免了复杂的参数传递链。
 *   在大型项目中，应考虑封装为结构体或使用上下文参数。
 */
static Student   *g_studentHead   = NULL;  /* 考生链表头指针 */
static Major     *g_majorHead     = NULL;  /* 专业链表头指针 */
static Volunteer *g_volunteerHead = NULL;  /* 志愿链表头指针 */


/* ======================================================================
 *  工具函数（Utility Functions）
 * ======================================================================
 *  这组函数提供通用的输入处理能力，被上层的 CRUD 函数反复调用。
 *  提取公共逻辑到工具层，是消除代码重复的关键设计手段。
 * ====================================================================== */


/**
 * clearInput - 清除标准输入缓冲区中的残留字符
 *
 * 功能说明：
 *   在 scanf 或混合使用 scanf/fgets 的场景后调用。
 *   scanf 遇到换行符停止读取，但换行符本身留在缓冲区中，
 *   导致后续 fgets 直接读到空行。本函数通过逐字符消费
 *   直到遇到换行或 EOF 来清除残留。
 *
 * 调用场景：
 *   本系统统一使用 fgets 读取输入，因此此函数主要作为
 *   防御性编程的保险措施保留。
 */
static void clearInput(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}


/**
 * getInput - 安全读取一行文本输入
 *
 * @prompt: 提示文字，显示在输入前。为 NULL 时不显示提示。
 * @buf:    目标缓冲区，读取的字符串将存入此处。
 * @size:   缓冲区大小（含 '\0' 空间），通常传入 MAX_STR。
 *
 * 功能说明：
 *   1. 显示提示文字（如果提供了的话）
 *   2. 使用 fgets 安全读取一行，避免 gets 的缓冲区溢出风险
 *   3. 自动去除末尾换行符，使字符串更干净
 *   4. 若输入超长（超过 size-1 字符），自动清除缓冲区剩余字符，
 *      防止"溢出"部分污染下一次读取
 *
 * 安全性：
 *   fgets 是 C 标准库中最安全的行读取函数，它会限制读取长度，
 *   从根本上杜绝了缓冲区溢出漏洞。
 */
static void getInput(const char *prompt, char *buf, int size)
{
    /* 显示提示文字（如果非 NULL） */
    if (prompt) {
        printf("%s", prompt);
    }

    /* 读取一行输入 */
    if (fgets(buf, size, stdin) != NULL) {
        size_t len = strlen(buf);

        /*
         * 去除末尾换行符
         * ----------------
         * fgets 会将用户按下的回车（'\n'）也读入缓冲区。
         * 如果最后一个字符是换行，说明输入未超长，直接替换为 '\0'。
         * 否则说明输入超长，换行符还残留在缓冲区中，需要清除。
         */
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';
        } else if (len == (size_t)(size - 1)) {
            clearInput();  /* 输入超长：清除缓冲区剩余字符 */
        }
    }
}


/**
 * editField - 带默认值的字符串字段编辑辅助函数
 *
 * @prompt:  提示标签（如"姓名"），显示在方括号值之前
 * @target:  目标字符串缓冲区，已包含当前值
 * @bufsize: 缓冲区大小（含 '\0'），通常传入 MAX_STR
 *
 * 功能说明：
 *   显示格式：  姓名[张三]：
 *   用户直接回车 → 保留原值"张三"
 *   用户输入新值 → 用新值覆盖
 *
 * 设计价值：
 *   修改操作中，每个字段的逻辑完全相同：显示当前值、读取新值、
 *   非空则覆盖。将此模式提取为 editField，使得 modifyStudent
 *   和 modifyMajor 函数的代码量大幅减少，可读性显著提升。
 */
static void editField(const char *prompt, char *target, int bufsize)
{
    char buf[MAX_STR];

    /* 显示当前值作为默认提示 */
    printf("  %s[%s]：", prompt, target);

    if (fgets(buf, sizeof(buf), stdin)) {
        size_t len = strlen(buf);

        /* 去除末尾换行符 */
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';
        }

        /* 仅在用户输入了非空内容时才覆盖原值 */
        if (strlen(buf) > 0) {
            strncpy(target, buf, (size_t)bufsize - 1);
            target[bufsize - 1] = '\0';  /* 确保字符串终止 */
        }
    }
}


/**
 * editIntField - 带默认值的整数字段编辑辅助函数
 *
 * @prompt: 提示标签（如"高考总分"）
 * @target: 指向目标 int 变量的指针（通过指针修改调用者的变量）
 *
 * 功能说明：
 *   与 editField 类似，但针对整数类型。
 *   用户回车保留原值，输入新值则通过 atoi 转换后覆盖。
 *
 * 注意：
 *   atoi 对非法输入（如"abc"）返回 0，不报错。
 *   在生产级系统中应使用 strtol 并检查 errno。
 */
static void editIntField(const char *prompt, int *target)
{
    char buf[MAX_STR];
    printf("  %s[%d]：", prompt, *target);

    if (fgets(buf, sizeof(buf), stdin)) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';
        }
        /* 非空输入才解析为整数 */
        if (strlen(buf) > 0) {
            *target = atoi(buf);
        }
    }
}


/**
 * getIntInput - 安全读取整数输入（带重试）
 *
 * @prompt: 提示文字
 * @return: 用户输入的有效整数值
 *
 * 功能说明：
 *   循环提示用户输入，直到得到有效整数。
 *   使用 fgets + sscanf 的组合替代 scanf("%d")，
 *   避免了非法输入导致的死循环问题。
 *
 * 为什么不用 scanf？
 *   scanf("%d") 遇到非数字输入时不会消费输入缓冲区，
 *   导致后续调用继续读到同样的非法输入，形成死循环。
 *   fgets 总是读取一整行，再用 sscanf 解析，不存在此问题。
 */
static int getIntInput(const char *prompt)
{
    int val;
    char buf[MAX_LINE];

    while (1) {
        printf("%s", prompt);

        /* fgets 返回 NULL 意味着遇到 EOF（如用户按 Ctrl+D） */
        if (fgets(buf, sizeof(buf), stdin) == NULL) {
            return 0;  /* EOF 场景：返回默认值 0 */
        }

        /* 尝试从输入中解析一个整数 */
        if (sscanf(buf, "%d", &val) == 1) {
            return val;  /* 成功：返回解析结果 */
        }

        /* 解析失败：提示重试 */
        printf("输入无效，请重新输入整数：");
    }
}


/* ======================================================================
 *  文件读写模块 — 考生信息
 * ======================================================================
 *  文件格式：每行一条记录，字段之间用 '|' 分隔
 *  示例：张三|2025001|第一中学|650|北京市海淀区|13800001111
 *
 *  为什么用 '|' 分隔而非 CSV（逗号）？
 *   因为中文地址、学校名等字段中可能包含逗号，
 *   使用 '|' 可以有效避免分隔符冲突。
 * ====================================================================== */


/**
 * saveStudents - 将考生链表持久化到文件
 *
 * 遍历链表，将每条记录以"字段|字段|..."格式写入文件。
 * 使用 "w" 模式打开文件，覆盖旧内容（全量写入策略）。
 *
 * 为什么用全量写入而非增量追加？
 *   1. 实现简单，不需要维护记录偏移量
 *   2. 链表的头插法导致顺序与文件不一致，全量写入可修正顺序
 *   3. 对于本系统的数据规模（百条以内），性能完全足够
 *
 * 时间复杂度：O(n)，n 为链表长度
 * 空间复杂度：O(1)，只使用常数额外空间
 */
static void saveStudents(void)
{
    FILE *fp = fopen(FILE_STUDENT, "w");
    if (!fp) {
        printf("  [错误] 无法打开文件 %s 进行写入！\n", FILE_STUDENT);
        return;
    }

    Student *p = g_studentHead;
    while (p) {
        fprintf(fp, "%s|%s|%s|%d|%s|%s\n",
                p->name, p->id, p->school,
                p->score, p->address, p->phone);
        p = p->next;
    }

    fclose(fp);
}


/**
 * loadStudents - 从文件加载考生信息到链表
 *
 * 逐行读取文件，解析每行为 Student 节点，以头插法加入链表。
 * 文件不存在时静默返回（兼容首次运行，此时无数据文件）。
 *
 * 头插法的顺序影响：
 *   文件中第 1 条记录会成为链表的最后一个节点。
 *   这意味着 listStudents 的遍历顺序与文件写入顺序相反。
 *   但在实际使用中，用户通常不关心存储顺序，因此可接受。
 *
 * 容错处理：
 *   - 文件不存在：静默跳过（首次运行场景）
 *   - 内存分配失败：打印错误并停止加载
 *   - 字段不足：跳过损坏记录，继续处理后续行
 *
 * 时间复杂度：O(n)，n 为文件中的记录数
 */
static void loadStudents(void)
{
    FILE *fp = fopen(FILE_STUDENT, "r");
    if (!fp) return;  /* 文件不存在：首次运行，静默跳过 */

    char line[MAX_LINE];

    /* 逐行读取文件 */
    while (fgets(line, sizeof(line), fp)) {
        /* 分配新节点（calloc 自动初始化为零） */
        Student *node = (Student *)calloc(1, sizeof(Student));
        if (!node) {
            printf("  [错误] 内存分配失败！\n");
            break;
        }

        /*
         * sscanf 格式说明
         * ----------------
         * %63[^|] — 读取最多 63 个非 '|' 字符（防止溢出）
         * %d      — 读取整数（总分字段）
         * %63[^\n]— 读取最多 63 个非换行符（最后一个字段）
         *
         * 返回值 n 表示成功解析的字段数。
         * 至少需要 4 个字段（姓名、考号、学校、分数）才视为有效记录。
         */
        int n = sscanf(line, "%63[^|]|%63[^|]|%63[^|]|%d|%63[^|]|%63[^\n]",
                       node->name, node->id, node->school,
                       &node->score, node->address, node->phone);

        if (n < 4) {
            free(node);  /* 字段不足：释放节点，跳过此行 */
            continue;
        }

        /* 头插法：新节点指向当前头节点，然后更新头指针 */
        node->next = g_studentHead;
        g_studentHead = node;
    }

    fclose(fp);
}


/* ======================================================================
 *  文件读写模块 — 专业信息
 * ====================================================================== */


/**
 * saveMajors - 将专业链表持久化到文件
 *
 * 文件格式：招生代码|专业名称|学科分类|所属院校|计划人数
 * 示例：10001|计算机科学|工学|清华大学|120
 *
 * 时间复杂度：O(n)
 */
static void saveMajors(void)
{
    FILE *fp = fopen(FILE_MAJOR, "w");
    if (!fp) {
        printf("  [错误] 无法打开文件 %s 进行写入！\n", FILE_MAJOR);
        return;
    }

    Major *p = g_majorHead;
    while (p) {
        fprintf(fp, "%s|%s|%s|%s|%d\n",
                p->code, p->name, p->category,
                p->university, p->planCount);
        p = p->next;
    }

    fclose(fp);
}


/**
 * loadMajors - 从文件加载专业信息到链表
 *
 * 解析策略与 loadStudents 相同。
 * 至少需要 3 个字段（代码、名称、分类）才视为有效记录。
 */
static void loadMajors(void)
{
    FILE *fp = fopen(FILE_MAJOR, "r");
    if (!fp) return;

    char line[MAX_LINE];
    while (fgets(line, sizeof(line), fp)) {
        Major *node = (Major *)calloc(1, sizeof(Major));
        if (!node) {
            printf("  [错误] 内存分配失败！\n");
            break;
        }

        int n = sscanf(line, "%63[^|]|%63[^|]|%63[^|]|%63[^|]|%d",
                       node->code, node->name, node->category,
                       node->university, &node->planCount);

        if (n < 3) {
            free(node);
            continue;
        }

        node->next = g_majorHead;
        g_majorHead = node;
    }

    fclose(fp);
}


/* ======================================================================
 *  文件读写模块 — 志愿填报信息
 * ====================================================================== */


/**
 * saveVolunteers - 将志愿链表持久化到文件
 *
 * 文件格式：考生考号|专业代码|调剂说明|备注
 * 示例：2025001|10001|是|第一志愿
 */
static void saveVolunteers(void)
{
    FILE *fp = fopen(FILE_VOLUNTEER, "w");
    if (!fp) {
        printf("  [错误] 无法打开文件 %s 进行写入！\n", FILE_VOLUNTEER);
        return;
    }

    Volunteer *p = g_volunteerHead;
    while (p) {
        fprintf(fp, "%s|%s|%s|%s\n",
                p->studentId, p->majorCode,
                p->adjust, p->remark);
        p = p->next;
    }

    fclose(fp);
}


/**
 * loadVolunteers - 从文件加载志愿填报信息到链表
 *
 * 至少需要 2 个字段（考生考号、专业代码）才视为有效记录。
 */
static void loadVolunteers(void)
{
    FILE *fp = fopen(FILE_VOLUNTEER, "r");
    if (!fp) return;

    char line[MAX_LINE];
    while (fgets(line, sizeof(line), fp)) {
        Volunteer *node = (Volunteer *)calloc(1, sizeof(Volunteer));
        if (!node) {
            printf("  [错误] 内存分配失败！\n");
            break;
        }

        int n = sscanf(line, "%63[^|]|%63[^|]|%63[^|]|%63[^\n]",
                       node->studentId, node->majorCode,
                       node->adjust, node->remark);

        if (n < 2) {
            free(node);
            continue;
        }

        node->next = g_volunteerHead;
        g_volunteerHead = node;
    }

    fclose(fp);
}


/* ======================================================================
 *  辅助查找函数
 * ======================================================================
 *  这两个函数为志愿模块提供外键查找能力，确保引用完整性。
 *  采用线性遍历查找，对于本系统的数据规模（百条以内）完全足够。
 *
 *  为什么不使用哈希表？
 *   1. C 标准库没有内置哈希表
 *   2. 数据量小，线性查找的性能开销可忽略
 *   3. 保持代码简洁，降低课程项目的理解门槛
 * ====================================================================== */


/**
 * findStudentById - 按考号在考生链表中查找节点
 *
 * @id: 要查找的考号字符串
 * @return: 找到返回节点指针，未找到返回 NULL
 *
 * 算法：线性遍历链表，逐节点比较考号字段
 * 时间复杂度：O(n)，n 为考生总数
 * 空间复杂度：O(1)
 */
static Student *findStudentById(const char *id)
{
    Student *p = g_studentHead;
    while (p) {
        if (strcmp(p->id, id) == 0) return p;
        p = p->next;
    }
    return NULL;
}


/**
 * findMajorByCode - 按招生代码在专业链表中查找节点
 *
 * @code: 要查找的招生代码字符串
 * @return: 找到返回节点指针，未找到返回 NULL
 *
 * 算法：线性遍历链表，逐节点比较招生代码字段
 * 时间复杂度：O(n)，n 为专业总数
 */
static Major *findMajorByCode(const char *code)
{
    Major *p = g_majorHead;
    while (p) {
        if (strcmp(p->code, code) == 0) return p;
        p = p->next;
    }
    return NULL;
}


/* ======================================================================
 *  考生信息管理（CRUD 操作）
 * ======================================================================
 *  完整实现考生信息的增删改查浏览五项操作。
 *  每项操作遵循统一模式：显示标题 → 获取输入 → 执行操作 → 反馈结果。
 *
 *  CRUD 操作的共同模式：
 *    Add    — 分配节点 → 填充字段 → 头插法入链表 → 保存文件
 *    List   — 遍历链表 → 格式化输出
 *    Query  — 接收关键字 → 查找节点 → 显示详情
 *    Modify — 接收关键字 → 查找节点 → 逐字段编辑 → 保存文件
 *    Delete — 接收关键字 → 查找并断链 → 释放内存 → 保存文件
 * ====================================================================== */


/**
 * addStudent - 添加一条考生信息
 *
 * 操作流程：
 *   1. 分配新节点（calloc 自动零初始化）
 *   2. 依次获取用户输入填充各字段
 *   3. 检查考号是否已存在（主键唯一性约束）
 *   4. 头插法将节点加入链表
 *   5. 持久化到文件
 *
 * 主键重复检查：
 *   在填充考号后立即检查，避免用户输入完所有字段后才被拒绝，
 *   造成较差的用户体验。
 */
static void addStudent(void)
{
    printf("\n===== 添加考生信息 =====\n");

    Student *node = (Student *)calloc(1, sizeof(Student));
    if (!node) {
        printf("  [错误] 内存分配失败！\n");
        return;
    }

    /* 基本信息输入 */
    getInput("  请输入姓名：", node->name, MAX_STR);
    getInput("  请输入考号：", node->id, MAX_STR);

    /*
     * 主键唯一性检查
     * ----------------
     * 考号是考生的唯一标识，不允许重复。
     * 在继续输入其他字段之前检查，可以尽早发现冲突，
     * 避免用户浪费时间填写其余字段。
     */
    if (findStudentById(node->id)) {
        printf("  [错误] 考号 %s 已存在，不能重复添加！\n", node->id);
        free(node);  /* 释放已分配但未使用的节点 */
        return;
    }

    /* 补充信息输入 */
    getInput("  请输入毕业学校：", node->school, MAX_STR);
    node->score = getIntInput("  请输入高考总分：");
    getInput("  请输入住址：", node->address, MAX_STR);
    getInput("  请输入联系电话：", node->phone, MAX_STR);

    /*
     * 头插法入链表
     * ------------
     * 新节点的 next 指向当前头节点，然后全局头指针更新为新节点。
     * 这是单向链表最高效的插入方式：O(1) 时间复杂度。
     * 缺点是遍历顺序与插入顺序相反，但在本系统中可接受。
     */
    node->next = g_studentHead;
    g_studentHead = node;

    saveStudents();
    printf("  [成功] 考生信息已添加！\n");
}


/**
 * listStudents - 以表格形式浏览所有考生信息
 *
 * 输出格式采用对齐的列式排版，便于阅读。
 * 若链表为空则显示友好提示，而非空白输出。
 */
static void listStudents(void)
{
    printf("\n===== 考生信息列表 =====\n");

    if (!g_studentHead) {
        printf("  （暂无考生信息）\n");
        return;
    }

    /* 表头 */
    printf("  %-8s %-12s %-16s %-6s %-20s %-15s\n",
           "姓名", "考号", "毕业学校", "总分", "住址", "联系电话");
    printf("  -----------------------------------------------------------------------"
           "--------------------\n");

    /* 表体：遍历链表输出每条记录 */
    Student *p = g_studentHead;
    while (p) {
        printf("  %-8s %-12s %-16s %-6d %-20s %-15s\n",
               p->name, p->id, p->school,
               p->score, p->address, p->phone);
        p = p->next;
    }
}


/**
 * queryStudent - 按考号精确查询考生信息
 *
 * 查找到则显示完整信息，未找到则给出友好提示。
 * 使用 findStudentById 辅助函数，避免重复遍历逻辑。
 */
static void queryStudent(void)
{
    printf("\n===== 查询考生信息 =====\n");

    char key[MAX_STR];
    getInput("  请输入要查询的考号：", key, MAX_STR);

    Student *p = findStudentById(key);
    if (p) {
        printf("  姓名：%s\n", p->name);
        printf("  考号：%s\n", p->id);
        printf("  毕业学校：%s\n", p->school);
        printf("  高考总分：%d\n", p->score);
        printf("  住址：%s\n", p->address);
        printf("  联系电话：%s\n", p->phone);
    } else {
        printf("  [提示] 未找到考号为 %s 的考生。\n", key);
    }
}


/**
 * modifyStudent - 按考号修改考生信息
 *
 * 操作流程：
 *   1. 按考号查找目标考生
 *   2. 逐一提示修改各字段（回车保留原值）
 *   3. 保存修改后的数据到文件
 *
 * "回车保留"模式：
 *   使用 editField / editIntField 辅助函数实现。
 *   显示当前值作为默认提示，用户回车跳过，输入新值则覆盖。
 *   这种交互模式在实际软件中非常常见（如数据库管理工具）。
 */
static void modifyStudent(void)
{
    printf("\n===== 修改考生信息 =====\n");

    char key[MAX_STR];
    getInput("  请输入要修改的考生考号：", key, MAX_STR);

    Student *p = findStudentById(key);
    if (!p) {
        printf("  [提示] 未找到考号为 %s 的考生。\n", key);
        return;
    }

    printf("  找到考生：%s（考号：%s）\n", p->name, p->id);
    printf("  请输入新的信息（直接回车保留原值）：\n");

    /* 逐一编辑各字段 */
    editField("姓名", p->name, MAX_STR);
    editField("毕业学校", p->school, MAX_STR);
    editIntField("高考总分", &p->score);
    editField("住址", p->address, MAX_STR);
    editField("联系电话", p->phone, MAX_STR);

    saveStudents();
    printf("  [成功] 考生信息已更新！\n");
}


/**
 * deleteStudent - 按考号删除考生信息
 *
 * 操作流程：
 *   1. 遍历链表查找目标节点
 *   2. 处理两种断链情况（头节点 / 中间节点）
 *   3. 释放节点内存
 *   4. 保存修改后的链表到文件
 *
 * 链表删除的关键：
 *   需要同时维护"前驱节点"和"当前节点"两个指针。
 *   删除头节点时，直接将全局头指针指向 next；
 *   删除中间节点时，将前驱的 next 跳过当前节点指向后继。
 */
static void deleteStudent(void)
{
    printf("\n===== 删除考生信息 =====\n");

    char key[MAX_STR];
    getInput("  请输入要删除的考生考号：", key, MAX_STR);

    Student *prev = NULL;  /* 前驱指针，用于断链操作 */
    Student *curr = g_studentHead;

    while (curr) {
        if (strcmp(curr->id, key) == 0) {
            /*
             * 找到目标节点，执行断链
             * ------------------------
             * 情况 1：删除的是头节点（prev == NULL）
             *         → 更新全局头指针指向 curr->next
             * 情况 2：删除的是中间/尾部节点
             *         → 前驱节点的 next 跳过 curr，指向 curr->next
             */
            if (prev) {
                prev->next = curr->next;
            } else {
                g_studentHead = curr->next;
            }

            free(curr);         /* 释放被删除节点的内存 */
            saveStudents();     /* 持久化变更 */
            printf("  [成功] 考生信息已删除！\n");
            return;
        }
        prev = curr;
        curr = curr->next;
    }

    printf("  [提示] 未找到考号为 %s 的考生。\n", key);
}


/* ======================================================================
 *  专业信息管理（CRUD 操作）
 * ======================================================================
 *  与考生管理模块结构完全对称，操作对象换为 Major 链表。
 *  这种对称设计使得代码具有良好的一致性和可预测性。
 * ====================================================================== */


/**
 * addMajor - 添加一条专业信息
 *
 * 自动检查招生代码的唯一性，防止重复录入。
 * 与 addStudent 的逻辑对称。
 */
static void addMajor(void)
{
    printf("\n===== 添加专业信息 =====\n");

    Major *node = (Major *)calloc(1, sizeof(Major));
    if (!node) {
        printf("  [错误] 内存分配失败！\n");
        return;
    }

    getInput("  请输入招生代码：", node->code, MAX_STR);

    /* 主键唯一性检查 */
    if (findMajorByCode(node->code)) {
        printf("  [错误] 招生代码 %s 已存在，不能重复添加！\n", node->code);
        free(node);
        return;
    }

    getInput("  请输入专业名称：", node->name, MAX_STR);
    getInput("  请输入学科分类：", node->category, MAX_STR);
    getInput("  请输入所属院校：", node->university, MAX_STR);
    node->planCount = getIntInput("  请输入计划人数：");

    /* 头插法入链表 */
    node->next = g_majorHead;
    g_majorHead = node;

    saveMajors();
    printf("  [成功] 专业信息已添加！\n");
}


/**
 * listMajors - 以表格形式浏览所有专业信息
 */
static void listMajors(void)
{
    printf("\n===== 专业信息列表 =====\n");

    if (!g_majorHead) {
        printf("  （暂无专业信息）\n");
        return;
    }

    printf("  %-10s %-16s %-12s %-20s %-8s\n",
           "招生代码", "专业名称", "学科分类", "所属院校", "计划人数");
    printf("  -----------------------------------------------------------------------"
           "----------\n");

    Major *p = g_majorHead;
    while (p) {
        printf("  %-10s %-16s %-12s %-20s %-8d\n",
               p->code, p->name, p->category,
               p->university, p->planCount);
        p = p->next;
    }
}


/**
 * queryMajor - 按招生代码精确查询专业信息
 */
static void queryMajor(void)
{
    printf("\n===== 查询专业信息 =====\n");

    char key[MAX_STR];
    getInput("  请输入要查询的招生代码：", key, MAX_STR);

    Major *p = findMajorByCode(key);
    if (p) {
        printf("  招生代码：%s\n", p->code);
        printf("  专业名称：%s\n", p->name);
        printf("  学科分类：%s\n", p->category);
        printf("  所属院校：%s\n", p->university);
        printf("  计划人数：%d\n", p->planCount);
    } else {
        printf("  [提示] 未找到招生代码为 %s 的专业。\n", key);
    }
}


/**
 * modifyMajor - 按招生代码修改专业信息
 *
 * 使用 editField / editIntField 实现"回车保留原值"的编辑模式。
 */
static void modifyMajor(void)
{
    printf("\n===== 修改专业信息 =====\n");

    char key[MAX_STR];
    getInput("  请输入要修改的招生代码：", key, MAX_STR);

    Major *p = findMajorByCode(key);
    if (!p) {
        printf("  [提示] 未找到招生代码为 %s 的专业。\n", key);
        return;
    }

    printf("  找到专业：%s（代码：%s）\n", p->name, p->code);
    printf("  请输入新的信息（直接回车保留原值）：\n");

    editField("专业名称", p->name, MAX_STR);
    editField("学科分类", p->category, MAX_STR);
    editField("所属院校", p->university, MAX_STR);
    editIntField("计划人数", &p->planCount);

    saveMajors();
    printf("  [成功] 专业信息已更新！\n");
}


/**
 * deleteMajor - 按招生代码删除专业信息
 *
 * 链表删除逻辑与 deleteStudent 对称。
 */
static void deleteMajor(void)
{
    printf("\n===== 删除专业信息 =====\n");

    char key[MAX_STR];
    getInput("  请输入要删除的招生代码：", key, MAX_STR);

    Major *prev = NULL;
    Major *curr = g_majorHead;

    while (curr) {
        if (strcmp(curr->code, key) == 0) {
            if (prev) {
                prev->next = curr->next;
            } else {
                g_majorHead = curr->next;
            }

            free(curr);
            saveMajors();
            printf("  [成功] 专业信息已删除！\n");
            return;
        }
        prev = curr;
        curr = curr->next;
    }

    printf("  [提示] 未找到招生代码为 %s 的专业。\n", key);
}


/* ======================================================================
 *  志愿填报管理
 * ======================================================================
 *  志愿填报是本系统的核心业务功能，它将考生与专业关联起来。
 *  与考生/专业的独立管理不同，志愿填报涉及外键引用完整性验证。
 * ====================================================================== */


/**
 * addVolunteer - 志愿填报：将考生与专业关联
 *
 * 操作流程（三步验证）：
 *   步骤一：验证考生考号存在（外键完整性 → Student 表）
 *   步骤二：验证专业代码存在（外键完整性 → Major 表）
 *   步骤三：创建志愿记录，头插入 Volunteer 链表
 *
 * 外键完整性：
 *   在关系型数据库中，外键约束由数据库引擎自动维护。
 *   在本系统的链表实现中，我们需要手动验证引用的记录是否存在。
 *   这是"手动外键约束"的典型实现方式。
 *
 * 设计权衡：
 *   未检查同一考生是否重复填报同一专业（联合主键唯一性）。
 *   在生产系统中应加入此检查，但作为课程项目，简化处理。
 */
static void addVolunteer(void)
{
    printf("\n===== 志愿填报 =====\n");

    /* ---- 步骤一：验证考生存在 ---- */
    char sid[MAX_STR];
    getInput("  请输入考生考号：", sid, MAX_STR);

    Student *sp = findStudentById(sid);
    if (!sp) {
        printf("  [提示] 未找到考号为 %s 的考生，请先添加考生信息。\n", sid);
        return;
    }
    printf("  考生：%s（考号：%s，总分：%d）\n", sp->name, sp->id, sp->score);

    /* ---- 步骤二：验证专业存在 ---- */
    char mcode[MAX_STR];
    getInput("  请输入专业招生代码：", mcode, MAX_STR);

    Major *mp = findMajorByCode(mcode);
    if (!mp) {
        printf("  [提示] 未找到招生代码为 %s 的专业，请先添加专业信息。\n", mcode);
        return;
    }
    printf("  专业：%s（代码：%s，院校：%s）\n", mp->name, mp->code, mp->university);

    /* ---- 步骤三：创建志愿记录 ---- */
    Volunteer *node = (Volunteer *)calloc(1, sizeof(Volunteer));
    if (!node) {
        printf("  [错误] 内存分配失败！\n");
        return;
    }

    strncpy(node->studentId, sid, MAX_STR - 1);
    strncpy(node->majorCode, mcode, MAX_STR - 1);
    getInput("  请输入调剂说明（是/否）：", node->adjust, MAX_STR);
    getInput("  请输入备注：", node->remark, MAX_STR);

    /* 头插法入链表 */
    node->next = g_volunteerHead;
    g_volunteerHead = node;

    saveVolunteers();
    printf("  [成功] 志愿填报信息已保存！\n");
}


/**
 * queryVolunteer - 多维度查询志愿填报信息
 *
 * 支持三种查询维度：
 *   1. 按考生考号 → 查看某考生填报了哪些专业
 *   2. 按专业代码 → 查看哪些考生填报了该专业
 *   3. 浏览全部   → 查看所有志愿记录
 *
 * 关联显示：
 *   查询结果自动关联显示考生姓名和专业名称，而非仅显示
 *   考号和代码。这通过 findStudentById 和 findMajorByCode
 *   实现"运行时 JOIN"操作。
 *
 * 为什么不在 Volunteer 节点中冗余存储姓名/专业名？
 *   遵循数据库范式设计原则：只存储外键，不冗余存储关联数据。
 *   这样修改考生姓名后，志愿查询结果自动反映最新信息。
 */
static void queryVolunteer(void)
{
    printf("\n===== 志愿填报查询 =====\n");
    printf("  1. 按考生考号查询\n");
    printf("  2. 按专业代码查询\n");
    printf("  3. 浏览全部志愿\n");

    int choice = getIntInput("  请选择（1-3）：");

    if (!g_volunteerHead) {
        printf("  （暂无志愿填报信息）\n");
        return;
    }

    if (choice == 1) {
        /*
         * 按考号查询
         * ----------
         * 遍历 Volunteer 链表，筛选 studentId 匹配的记录。
         * 对每条匹配记录，通过外键查找关联的考生姓名和专业名称。
         */
        char key[MAX_STR];
        getInput("  请输入考生考号：", key, MAX_STR);
        printf("\n  考号 %s 的志愿信息：\n", key);

        int found = 0;
        Volunteer *p = g_volunteerHead;
        while (p) {
            if (strcmp(p->studentId, key) == 0) {
                /* 通过外键查找关联的考生和专业信息 */
                Student *sp = findStudentById(p->studentId);
                Major   *mp = findMajorByCode(p->majorCode);
                printf("  考生：%s | 专业：%s（%s） | 调剂：%s | 备注：%s\n",
                       sp ? sp->name : p->studentId,   /* 查不到则显示考号 */
                       mp ? mp->name : p->majorCode,   /* 查不到则显示代码 */
                       p->majorCode,
                       p->adjust, p->remark);
                found = 1;
            }
            p = p->next;
        }
        if (!found) printf("  未找到相关志愿信息。\n");

    } else if (choice == 2) {
        /*
         * 按专业代码查询
         * ----------------
         * 与按考号查询逻辑对称，筛选 majorCode 匹配的记录。
         */
        char key[MAX_STR];
        getInput("  请输入专业招生代码：", key, MAX_STR);
        printf("\n  专业代码 %s 的志愿信息：\n", key);

        int found = 0;
        Volunteer *p = g_volunteerHead;
        while (p) {
            if (strcmp(p->majorCode, key) == 0) {
                Student *sp = findStudentById(p->studentId);
                Major   *mp = findMajorByCode(p->majorCode);
                printf("  考生：%s（%s） | 专业：%s | 调剂：%s | 备注：%s\n",
                       sp ? sp->name : p->studentId,
                       p->studentId,
                       mp ? mp->name : p->majorCode,
                       p->adjust, p->remark);
                found = 1;
            }
            p = p->next;
        }
        if (!found) printf("  未找到相关志愿信息。\n");

    } else {
        /*
         * 浏览全部志愿记录
         * ----------------
         * 直接遍历整条链表，每条记录都关联显示考生姓名和专业名称。
         */
        printf("\n  全部志愿填报信息：\n");
        Volunteer *p = g_volunteerHead;
        while (p) {
            Student *sp = findStudentById(p->studentId);
            Major   *mp = findMajorByCode(p->majorCode);
            printf("  考生：%s（%s） | 专业：%s（%s） | 调剂：%s | 备注：%s\n",
                   sp ? sp->name : p->studentId,
                   p->studentId,
                   mp ? mp->name : p->majorCode,
                   p->majorCode,
                   p->adjust, p->remark);
            p = p->next;
        }
    }
}


/* ======================================================================
 *  菜单子系统
 * ======================================================================
 *  采用经典的 do-while + switch-case 菜单驱动模式。
 *  每个子菜单对应一个业务模块，形成清晰的层次结构：
 *
 *    主菜单
 *    ├── 考生信息管理（studentMenu）
 *    ├── 专业信息管理（majorMenu）
 *    ├── 志愿填报管理（volunteerMenu）
 *    └── 退出系统
 *
 *  设计特点：
 *    - 每个菜单使用 do-while 确保至少执行一次
 *    - 输入 0 返回上级菜单，形成菜单栈的隐式实现
 *    - 无效输入给出友好提示并重新循环
 * ====================================================================== */


/**
 * studentMenu - 考生信息管理子菜单
 *
 * 提供增删改查浏览五项操作，0 返回主菜单。
 * 所有操作委托给对应的 CRUD 函数，菜单本身只负责路由。
 */
static void studentMenu(void)
{
    int choice;
    do {
        printf("\n+=========================================+\n");
        printf("|         考 生 信 息 管 理               |\n");
        printf("+=========================================+\n");
        printf("|  1. 添加考生                            |\n");
        printf("|  2. 浏览考生                            |\n");
        printf("|  3. 查询考生                            |\n");
        printf("|  4. 修改考生                            |\n");
        printf("|  5. 删除考生                            |\n");
        printf("|  0. 返回主菜单                          |\n");
        printf("+-----------------------------------------+\n");
        choice = getIntInput("  请选择操作（0-5）：");

        switch (choice) {
            case 1: addStudent();      break;
            case 2: listStudents();    break;
            case 3: queryStudent();    break;
            case 4: modifyStudent();   break;
            case 5: deleteStudent();   break;
            case 0: break;             /* 返回上级，不做任何操作 */
            default: printf("  [提示] 无效选项，请重新选择。\n");
        }
    } while (choice != 0);
}


/**
 * majorMenu - 专业信息管理子菜单
 *
 * 结构与 studentMenu 完全对称。
 */
static void majorMenu(void)
{
    int choice;
    do {
        printf("\n+=========================================+\n");
        printf("|         专 业 信 息 管 理               |\n");
        printf("+=========================================+\n");
        printf("|  1. 添加专业                            |\n");
        printf("|  2. 浏览专业                            |\n");
        printf("|  3. 查询专业                            |\n");
        printf("|  4. 修改专业                            |\n");
        printf("|  5. 删除专业                            |\n");
        printf("|  0. 返回主菜单                          |\n");
        printf("+-----------------------------------------+\n");
        choice = getIntInput("  请选择操作（0-5）：");

        switch (choice) {
            case 1: addMajor();      break;
            case 2: listMajors();    break;
            case 3: queryMajor();    break;
            case 4: modifyMajor();   break;
            case 5: deleteMajor();   break;
            case 0: break;
            default: printf("  [提示] 无效选项，请重新选择。\n");
        }
    } while (choice != 0);
}


/**
 * volunteerMenu - 志愿填报管理子菜单
 *
 * 功能较考生/专业模块精简，仅提供填报和查询两项操作。
 * 不提供修改和删除功能（志愿信息一旦提交，通常不允许随意修改）。
 */
static void volunteerMenu(void)
{
    int choice;
    do {
        printf("\n+=========================================+\n");
        printf("|         志 愿 填 报 管 理               |\n");
        printf("+=========================================+\n");
        printf("|  1. 志愿填报                            |\n");
        printf("|  2. 志愿查询                            |\n");
        printf("|  0. 返回主菜单                          |\n");
        printf("+-----------------------------------------+\n");
        choice = getIntInput("  请选择操作（0-2）：");

        switch (choice) {
            case 1: addVolunteer();    break;
            case 2: queryVolunteer();  break;
            case 0: break;
            default: printf("  [提示] 无效选项，请重新选择。\n");
        }
    } while (choice != 0);
}


/* ======================================================================
 *  测试数据初始化
 * ======================================================================
 *  生成内置的模拟数据，用于系统演示和功能验证。
 *  数据包含：3 名考生、4 个专业、3 条志愿记录。
 *
 *  头插法的顺序处理：
 *   由于头插法会反转顺序，测试数据以逆序（从数组末尾到开头）
 *   逐个插入，使得最终链表遍历顺序与数组定义顺序一致。
 *   例如：数组定义 [张三, 李四, 王五]，插入顺序为 [王五, 李四, 张三]，
 *   链表遍历结果为 [张三, 李四, 王五]，符合直觉。
 * ====================================================================== */


/**
 * initTestData - 生成并持久化内置测试数据
 *
 * 生成内容：
 *   - 3 名考生：张三(650分)、李四(580分)、王五(710分)
 *   - 4 个专业：计算机科学、电子信息、人工智能、物联网工程
 *   - 3 条志愿：张三→计算机科学、张三→人工智能、李四→电子信息
 *
 * 逆序插入的原因：
 *   头插法会使链表顺序与插入顺序相反。
 *   为了让数据按自然顺序（张三→李四→王五）排列，
 *   需要从数组末尾开始插入（王五→李四→张三），
 *   最终链表顺序即为：张三→李四→王五。
 */
static void initTestData(void)
{
    printf("\n  [测试] 正在初始化测试数据...\n");

    /*
     * 考生测试数据
     * ------------
     * 使用并行数组（Parallel Arrays）存储各字段。
     * 这是 C 语言中模拟"结构体数组字面量"的常用手法。
     * 逆序插入（i 从 2 到 0）确保链表顺序与定义顺序一致。
     */
    const char *stuNames[]   = {"张三", "李四", "王五"};
    const char *stuIds[]     = {"2025001", "2025002", "2025003"};
    const char *stuSchools[] = {"第一中学", "第二中学", "实验中学"};
    int stuScores[]          = {650, 580, 710};
    const char *stuAddrs[]   = {"北京市海淀区", "上海市浦东区", "广州市天河区"};
    const char *stuPhones[]  = {"13800001111", "13900002222", "13700003333"};

    for (int i = 2; i >= 0; i--) {
        Student *node = (Student *)calloc(1, sizeof(Student));
        if (!node) continue;

        strcpy(node->name, stuNames[i]);
        strcpy(node->id, stuIds[i]);
        strcpy(node->school, stuSchools[i]);
        node->score = stuScores[i];
        strcpy(node->address, stuAddrs[i]);
        strcpy(node->phone, stuPhones[i]);

        node->next = g_studentHead;
        g_studentHead = node;
    }

    /*
     * 专业测试数据
     * ------------
     * 涵盖不同院校的热门工科专业。
     * 逆序插入确保链表顺序与定义顺序一致。
     */
    const char *majCodes[]       = {"10001", "10002", "10003", "10004"};
    const char *majNames[]       = {"计算机科学", "电子信息", "人工智能", "物联网工程"};
    const char *majCategories[]  = {"工学", "工学", "工学", "工学"};
    const char *majUniversities[] = {"清华大学", "北京大学", "浙江大学", "华中科技大学"};
    int majPlans[]               = {120, 100, 80, 90};

    for (int i = 3; i >= 0; i--) {
        Major *node = (Major *)calloc(1, sizeof(Major));
        if (!node) continue;

        strcpy(node->code, majCodes[i]);
        strcpy(node->name, majNames[i]);
        strcpy(node->category, majCategories[i]);
        strcpy(node->university, majUniversities[i]);
        node->planCount = majPlans[i];

        node->next = g_majorHead;
        g_majorHead = node;
    }

    /*
     * 志愿测试数据
     * ------------
     * 模拟两名考生的志愿填报：
     *   张三(2025001)：第一志愿→计算机科学，第二志愿→人工智能
     *   李四(2025002)：第一志愿→电子信息
     */
    const char *volSids[]    = {"2025001", "2025001", "2025002"};
    const char *volMcodes[]  = {"10001", "10003", "10002"};
    const char *volAdjusts[] = {"是", "否", "是"};
    const char *volRemarks[] = {"第一志愿", "第二志愿", "第一志愿"};

    for (int i = 2; i >= 0; i--) {
        Volunteer *node = (Volunteer *)calloc(1, sizeof(Volunteer));
        if (!node) continue;

        strcpy(node->studentId, volSids[i]);
        strcpy(node->majorCode, volMcodes[i]);
        strcpy(node->adjust, volAdjusts[i]);
        strcpy(node->remark, volRemarks[i]);

        node->next = g_volunteerHead;
        g_volunteerHead = node;
    }

    /* 将测试数据持久化到文件，使后续正常启动也能加载 */
    saveStudents();
    saveMajors();
    saveVolunteers();

    printf("  [测试] 测试数据初始化完成！\n");
    printf("  [测试] 已生成 3 名考生、4 个专业、3 条志愿记录。\n");
}


/* ======================================================================
 *  内存管理
 * ====================================================================== */


/**
 * freeAll - 释放所有链表节点占用的内存
 *
 * 在程序退出前调用，确保没有内存泄漏。
 * 遍历每条链表，逐个释放节点后移动到下一个。
 * 释放完成后将全局头指针重置为 NULL。
 *
 * 为什么需要手动释放？
 *   C 语言没有垃圾回收机制，calloc/malloc 分配的堆内存
 *   必须由程序员显式 free。虽然程序退出时操作系统会回收
 *   所有内存，但养成手动释放的习惯是良好的编程实践。
 *
 * 释放顺序：考生 → 专业 → 志愿
 *   顺序不重要（三条链表相互独立），但按模块逻辑顺序排列
 *   有助于代码的可读性和一致性。
 */
static void freeAll(void)
{
    /* 释放考生链表 */
    Student *sp = g_studentHead;
    while (sp) {
        Student *tmp = sp;
        sp = sp->next;
        free(tmp);
    }
    g_studentHead = NULL;

    /* 释放专业链表 */
    Major *mp = g_majorHead;
    while (mp) {
        Major *tmp = mp;
        mp = mp->next;
        free(tmp);
    }
    g_majorHead = NULL;

    /* 释放志愿链表 */
    Volunteer *vp = g_volunteerHead;
    while (vp) {
        Volunteer *tmp = vp;
        vp = vp->next;
        free(tmp);
    }
    g_volunteerHead = NULL;
}


/* ======================================================================
 *  主函数（程序入口）
 * ======================================================================
 *  main 函数负责：
 *    1. 显示系统欢迎界面
 *    2. 提供启动模式选择（正常 / 测试）
 *    3. 加载数据（从文件或生成测试数据）
 *    4. 运行主菜单事件循环
 *    5. 退出前释放所有内存
 *
 *  整体流程：
 *    启动 → 模式选择 → 数据加载 → 主菜单循环 → 清理退出
 * ====================================================================== */


int main(void)
{
    /*
     * 系统欢迎界面
     * ------------
     * 使用 Unicode 方框字符绘制标题框，提升视觉效果。
     */
    printf("\n");
    printf("  ╔═══════════════════════════════════════════╗\n");
    printf("  ║     高考志愿填报信息管理系统 v1.0         ║\n");
    printf("  ║  College Entrance Exam Volunteer System   ║\n");
    printf("  ╚═══════════════════════════════════════════╝\n");

    /*
     * 启动模式选择
     * ------------
     * 正常模式：从 .dat 文件加载历史数据（首次运行时文件不存在，链表为空）
     * 测试模式：清空现有数据，生成内置测试数据（用于演示和调试）
     *
     * 为什么提供测试模式？
     *   首次使用时没有数据，手动录入 3 个考生 + 4 个专业 + 3 条志愿
     *   需要大量操作。测试模式一键生成，方便演示系统功能。
     */
    printf("\n  请选择启动模式：\n");
    printf("  1. 正常模式（从文件加载数据）\n");
    printf("  2. 测试模式（加载内置测试数据）\n");
    int mode = getIntInput("  请选择（1-2）：");

    if (mode == 2) {
        /* 测试模式：先释放旧数据（如果有），再生成测试数据 */
        freeAll();
        initTestData();
    } else {
        /* 正常模式：从三个数据文件加载历史数据 */
        loadStudents();
        loadMajors();
        loadVolunteers();
        printf("  [提示] 数据已从文件加载。\n");
    }

    /*
     * 主菜单事件循环
     * --------------
     * do-while 循环确保菜单至少显示一次。
     * 用户选择 0 退出时，循环条件不满足，跳出循环。
     * 每个 case 委托给对应的子菜单函数，形成清晰的分层结构。
     */
    int choice;
    do {
        printf("\n+=========================================+\n");
        printf("|        高考志愿填报信息管理系统          |\n");
        printf("+=========================================+\n");
        printf("|  1. 考生信息管理                        |\n");
        printf("|  2. 专业信息管理                        |\n");
        printf("|  3. 志愿填报管理                        |\n");
        printf("|  0. 退出系统                            |\n");
        printf("+-----------------------------------------+\n");
        choice = getIntInput("  请选择操作（0-3）：");

        switch (choice) {
            case 1: studentMenu();   break;
            case 2: majorMenu();     break;
            case 3: volunteerMenu(); break;
            case 0:
                printf("\n  感谢使用高考志愿填报信息管理系统，再见！\n\n");
                break;
            default:
                printf("  [提示] 无效选项，请重新选择。\n");
        }
    } while (choice != 0);

    /* 程序退出前：释放所有链表内存，防止内存泄漏 */
    freeAll();

    return 0;
}
