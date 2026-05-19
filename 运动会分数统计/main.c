/*
 * ╔══════════════════════════════════════════════════════════════════════════╗
 * ║                                                                        ║
 * ║              ██╗   ██╗███╗   ██╗██████╗ ██╗   ██╗                      ║
 * ║              ██║   ██║████╗  ██║██╔══██╗╚██╗ ██╔╝                      ║
 * ║              ██║   ██║██╔██╗ ██║██║  ██║ ╚████╔╝                       ║
 * ║              ██║   ██║██║╚██╗██║██║  ██║  ╚██╔╝                        ║
 * ║              ╚██████╔╝██║ ╚████║██████╔╝   ██║                         ║
 * ║               ╚═════╝ ╚═╝  ╚═══╝╚═════╝    ╚═╝                         ║
 * ║                                                                        ║
 * ║                    运 动 会 分 数 统 计 系 统                           ║
 * ║                    Sports Meet Scoring System                           ║
 * ║                                                                        ║
 * ╠══════════════════════════════════════════════════════════════════════════╣
 * ║                                                                        ║
 * ║  【项目简介】                                                           ║
 * ║  本系统用于统计运动会中各参赛学校的得分情况，支持成绩录入、              ║
 * ║  多维度排序、按学校/项目查询、文件持久化存储等功能。                    ║
 * ║                                                                        ║
 * ║  【核心数据结构】                                                       ║
 * ║  · School   — 学校信息（编号、名称、总分、男子/女子团体总分）          ║
 * ║  · Project  — 比赛项目（编号、名称、类别、计分规则）                    ║
 * ║  · Result   — 成绩记录（项目编号、学校编号、名次、得分）                ║
 * ║                                                                        ║
 * ║  【计分规则】                                                           ║
 * ║  · 取前五名(TOP5)：第1名7分, 第2名5分, 第3名3分, 第4名2分, 第5名1分    ║
 * ║  · 取前三名(TOP3)：第1名5分, 第2名3分, 第3名2分                        ║
 * ║                                                                        ║
 * ║  【存储方式】                                                           ║
 * ║  采用二进制文件(data.dat)持久化，格式：计数头 + 各数组原始数据          ║
 * ║  加载时自动重算分数，确保数据一致性。                                   ║
 * ║                                                                        ║
 * ║  【作者信息】                                                           ║
 * ║  作者：惠俊卓║
 * ║  学号：424123888888                                                     ║
 * ║  班级：华信竞赛队A部║
 * ║  学年：2025-2026学年第二学期算法复习║
 * ║  标准：C99                                                              ║
 * ║                                                                        ║
 * ╚══════════════════════════════════════════════════════════════════════════╝
 */

/* ======================== 头文件引入 ======================== */
/*
 * stdio.h  — 标准输入输出（printf, scanf, fopen, fread 等）
 * stdlib.h — 标准库（exit 等，虽然本项目未直接使用，但作为常规引入）
 * string.h — 字符串操作（strncpy, strcmp, memcpy, strcspn 等）
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ======================== 全局常量定义 ======================== */
/*
 * 这些宏定义了系统的容量上限，采用静态数组存储，避免动态内存管理的复杂性。
 * 设计权衡：使用固定大小数组简化实现，适合课程设计规模；
 *           若需扩展可改用动态链表或 realloc 方案。
 */
#define MAX_SCHOOLS     50      /* 系统支持的最大学校数量 */
#define MAX_PROJECTS    30      /* 系统支持的最大比赛项目数量 */
#define MAX_RESULTS     500     /* 系统支持的最大成绩记录条数 */
#define MAX_NAME        64      /* 学校/项目名称的最大字符长度（含'\0'） */
#define FILENAME        "data.dat"  /* 默认的数据持久化文件路径 */

/* ======================== 枚举类型定义 ======================== */

/**
 * ProjectCategory - 比赛项目类别枚举
 *
 * 用于区分男子项目和女子项目，进而决定得分归属哪个团体总分。
 * 采用枚举而非 int 常量，提升代码可读性和类型安全性。
 *
 * MALE   = 0  男子项目 — 得分计入学校男子团体总分
 * FEMALE = 1  女子项目 — 得分计入学校女子团体总分
 */
typedef enum {
    MALE = 0,   /* 男子项目 */
    FEMALE = 1  /* 女子项目 */
} ProjectCategory;

/**
 * ScoringRule - 计分规则枚举
 *
 * 决定一个项目录取的名次数以及对应的分值。
 * 枚举值同时代表录取名次数，便于代码中直接使用（如循环上界）。
 *
 * TOP3 = 3 — 取前三名，分值依次为 5, 3, 2
 * TOP5 = 5 — 取前五名，分值依次为 7, 5, 3, 2, 1
 */
typedef enum {
    TOP3 = 3,   /* 取前三名 */
    TOP5 = 5    /* 取前五名 */
} ScoringRule;

/* ======================== 结构体定义 ======================== */

/**
 * School - 学校信息结构体
 *
 * 存储一所参赛学校的基本信息及其各项得分统计。
 * 得分字段在每次添加成绩时增量更新，加载文件时由 recalc_all_scores 全量重算。
 *
 * 字段说明：
 *   id           — 学校唯一编号（1 ~ n），用于成绩关联
 *   name         — 学校名称（中文，最长63个字符）
 *   total_score  — 学校总分（所有项目得分之和）
 *   male_score   — 男子团体总分（仅男子项目得分累加）
 *   female_score — 女子团体总分（仅女子项目得分累加）
 */
typedef struct {
    int id;                     /* 学校编号（1~n），作为关联外键 */
    char name[MAX_NAME];        /* 学校名称字符串 */
    int total_score;            /* 学校总分 = male_score + female_score */
    int male_score;             /* 男子团体总分 */
    int female_score;           /* 女子团体总分 */
} School;

/**
 * Project - 比赛项目信息结构体
 *
 * 描述一个比赛项目的元数据，包括计分规则和项目类别。
 * 成绩录入时通过 project_id 引用此结构体获取计分规则。
 *
 * 字段说明：
 *   id       — 项目唯一编号
 *   name     — 项目名称（如"男子100米"）
 *   category — 项目类别（MALE/FEMALE），决定得分归属
 *   rule     — 计分规则（TOP3/TOP5），决定录取名次数和分值
 */
typedef struct {
    int id;                     /* 项目编号 */
    char name[MAX_NAME];        /* 项目名称 */
    ProjectCategory category;   /* 项目类别：男子(MALE) / 女子(FEMALE) */
    ScoringRule rule;           /* 计分规则：取前三名(TOP3) / 取前五名(TOP5) */
} Project;

/**
 * Result - 成绩记录结构体
 *
 * 记录某一学校在某一项目中取得的名次和对应得分。
 * 每条记录是 (project_id, school_id) 的二元组，系统保证不重复。
 *
 * 字段说明：
 *   project_id — 关联的项目编号（外键 → Project.id）
 *   school_id  — 关联的学校编号（外键 → School.id）
 *   rank       — 获得的名次（1 ~ 5，取决于项目计分规则）
 *   score      — 该名次对应的分值（由 calc_score 计算后填入）
 */
typedef struct {
    int project_id;             /* 项目编号（外键） */
    int school_id;              /* 学校编号（外键） */
    int rank;                   /* 名次 */
    int score;                  /* 得分 */
} Result;

/* ======================== 全局数据存储 ======================== */
/*
 * 采用静态数组 + 计数器的经典C语言数据管理模式。
 * 三个全局数组分别存储学校、项目、成绩记录，
 * 对应的 *_count 变量记录当前有效元素个数。
 *
 * 这种设计的优点：
 *   1. 实现简单，无需动态内存管理
 *   2. 文件读写方便（直接 fwrite 整个数组）
 *   3. 随机访问高效（O(1) 按下标访问）
 *
 * 局限性：
 *   1. 容量固定，超出上限需修改宏重新编译
 *   2. 删除操作需要移动元素（本系统未实现删除功能）
 */
School  schools[MAX_SCHOOLS];       /* 学校数据存储区 */
Project projects[MAX_PROJECTS];     /* 项目数据存储区 */
Result  results[MAX_RESULTS];       /* 成绩记录存储区 */
int     school_count  = 0;         /* 当前已录入的学校数量 */
int     project_count = 0;         /* 当前已录入的项目数量 */
int     result_count  = 0;         /* 当前已录入的成绩记录数量 */

/* ======================== 函数声明 ======================== */

/*--- 菜单与界面 ---*/
void show_menu(void);               /* 显示主功能菜单 */
void clear_input(void);             /* 清除 stdin 输入缓冲区 */

/*--- 数据管理 ---*/
int  add_school(int id, const char *name);                              /* 添加学校 */
int  add_project(int id, const char *name, ProjectCategory cat, ScoringRule rule); /* 添加项目 */
int  add_result(int project_id, int school_id, int rank);               /* 添加成绩记录 */
int  calc_score(ScoringRule rule, int rank);                            /* 根据规则计算得分 */
void recalc_all_scores(void);                                           /* 全量重算所有学校分数 */

/*--- 查找辅助 ---*/
School  *find_school_by_id(int id);     /* 按编号查找学校 */
Project *find_project_by_id(int id);    /* 按编号查找项目 */

/*--- 文件持久化 ---*/
int save_to_file(const char *filename);     /* 保存数据到文件 */
int load_from_file(const char *filename);       /* 从文件加载数据 */

/*--- 功能模块 ---*/
void func_input_result(void);           /* 交互式录入成绩 */
void func_show_all_scores(void);        /* 显示所有学校得分 */
void func_sort_schools(void);           /* 排序输出学校排名 */
void func_query_by_school(void);        /* 按学校查询成绩 */
void func_query_by_project(void);       /* 按项目查询名次 */

/*--- 测试模块 ---*/
void run_tests(void);                   /* 运行内置测试用例 */

/* ======================== 主函数 ======================== */

/**
 * main - 程序入口点
 *
 * 【整体流程概述】
 *   1. 显示欢迎信息和作者信息
 *   2. 让用户选择运行模式：
 *      · 模式1 — 运行内置测试（自动验证各功能模块的正确性）
 *      · 模式2 — 正常使用系统（进入交互式菜单循环）
 *   3. 正常模式下，尝试从 data.dat 加载历史数据
 *   4. 进入主菜单循环，根据用户选择分发到各功能模块
 *   5. 退出时自动保存数据到文件
 *
 * 返回值：0 表示程序正常退出
 *
 * 设计说明：
 *   将测试模式集成到 main 中，方便开发阶段快速验证；
 *   正常使用时测试模式不影响数据文件。
 */
int main(void)
{
    int choice;

    /*--- 欢迎界面 ---*/
    printf("============================================\n");
    printf("       运 动 会 分 数 统 计 系 统\n");
    printf("============================================\n");
    printf("  学生：惠俊卓  学号：424123888888\n");
    printf("  班级：华信竞赛队A部\n");
    printf("============================================\n\n");

    /*--- 运行模式选择 ---*/
    printf("请选择运行模式：\n");
    printf("  1. 运行内置测试\n");
    printf("  2. 正常使用系统\n");
    printf("请输入选择 (1/2): ");

    if (scanf("%d", &choice) != 1) {
        clear_input();
        choice = 2; /* 输入非法时默认进入正常使用模式 */
    }
    clear_input();

    /* 测试模式：运行完成后直接退出 */
    if (choice == 1) {
        run_tests();
        return 0;
    }

    /* ======================== 数据加载阶段 ======================== */
    /*
     * 尝试从持久化文件加载历史数据。
     * 若文件存在且格式正确，自动恢复学校、项目、成绩三类数据；
     * 若文件不存在或损坏，从空白状态开始，不影响正常使用。
     */
    if (load_from_file(FILENAME)) {
        printf("[提示] 已从文件加载 %d 个学校、%d 个项目、%d 条成绩记录。\n\n",
               school_count, project_count, result_count);
    } else {
        printf("[提示] 未找到数据文件，将从空白数据开始。\n\n");
    }

    /* ======================== 主菜单循环 ======================== */
    /*
     * 采用经典的 "读取-分发" 循环模式：
     *   1. 显示菜单选项
     *   2. 读取用户选择
     *   3. switch-case 分发到对应功能函数
     *   4. 循环直到用户选择退出（case 0）
     *
     * 错误处理：scanf 返回值不为1时清除缓冲区并提示重新输入，
     *           避免非法输入导致死循环。
     */
    while (1) {
        show_menu();
        printf("请输入您的选择: ");
        if (scanf("%d", &choice) != 1) {
            clear_input();
            printf("[错误] 输入无效，请输入数字。\n\n");
            continue;
        }
        clear_input();

        switch (choice) {
            case 1: func_input_result();        break;  /* 录入成绩 */
            case 2: func_show_all_scores();     break;  /* 查看得分统计 */
            case 3: func_sort_schools();        break;  /* 排序输出 */
            case 4: func_query_by_school();     break;  /* 按学校查询 */
            case 5: func_query_by_project();    break;  /* 按项目查询 */
            case 6:
                /* 手动保存数据到文件 */
                if (save_to_file(FILENAME))
                    printf("[成功] 数据已保存到文件 %s\n\n", FILENAME);
                else
                    printf("[错误] 保存文件失败！\n\n");
                break;
            case 7:
                /* 从文件重新加载数据（覆盖当前内存数据） */
                if (load_from_file(FILENAME))
                    printf("[成功] 已从文件 %s 加载数据。\n\n", FILENAME);
                else
                    printf("[错误] 加载文件失败！\n\n");
                break;
            case 0:
                /* 退出前自动保存，防止数据丢失 */
                save_to_file(FILENAME);
                printf("感谢使用，再见！\n");
                return 0;
            default:
                printf("[错误] 无效选择，请重新输入。\n\n");
                break;
        }
    }

    return 0;
}

/* ======================== 辅助函数实现 ======================== */

/**
 * show_menu - 显示主功能菜单
 *
 * 使用 Unicode 制表符绘制精美的菜单边框，
 * 列出系统所有可用功能及其对应编号。
 *
 * 无参数，无返回值。
 */
void show_menu(void)
{
    printf("╔══════════════════════════════════════════╗\n");
    printf("║         运动会分数统计 - 功能菜单        ║\n");
    printf("╠══════════════════════════════════════════╣\n");
    printf("║  1. 输入项目成绩                         ║\n");
    printf("║  2. 查看所有学校得分统计                  ║\n");
    printf("║  3. 排序输出                             ║\n");
    printf("║  4. 按学校编号查询                       ║\n");
    printf("║  5. 按项目查询名次                       ║\n");
    printf("║  6. 保存数据到文件                       ║\n");
    printf("║  7. 从文件加载数据                       ║\n");
    printf("║  0. 退出系统                             ║\n");
    printf("╚══════════════════════════════════════════╝\n");
}

/**
 * clear_input - 清除标准输入缓冲区中的残留字符
 *
 * 当 scanf 读取后缓冲区中可能残留换行符或其他字符，
 * 调用此函数逐一消费直到遇到换行符或 EOF，
 * 确保后续 fgets / scanf 不会读到脏数据。
 *
 * 无参数，无返回值。
 *
 * 使用场景：每次 scanf 调用后必须调用此函数，这是C语言交互式
 *           输入的经典陷阱处理方式。
 */
void clear_input(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

/* ======================== 计分计算 ======================== */

/**
 * calc_score - 根据计分规则和名次计算得分
 *
 * 【算法说明】
 *   使用静态查找表（lookup table）实现 O(1) 的分值查询，
 *   避免使用 switch-case 或 if-else 链，代码更简洁高效。
 *
 *   查找表下标0的值为0（占位），下标1~5分别对应第1~5名的分值。
 *   直接以 rank 作为下标访问即可。
 *
 * @rule:  计分规则枚举值
 *         - TOP5(5)：取前五名，分值 7,5,3,2,1
 *         - TOP3(3)：取前三名，分值 5,3,2
 * @rank:  运动员获得的名次（1 ~ 5）
 *
 * 返回值：该名次对应的分值；若名次超出规则录取范围，返回0（表示无效）
 *
 * 时间复杂度：O(1)
 * 空间复杂度：O(1)
 */
int calc_score(ScoringRule rule, int rank)
{
    /* 前五名计分查找表：下标为名次，值为得分 */
    static const int top5_scores[] = {0, 7, 5, 3, 2, 1};
    /* 前三名计分查找表：下标为名次，值为得分 */
    static const int top3_scores[] = {0, 5, 3, 2};

    if (rule == TOP5) {
        if (rank >= 1 && rank <= 5)
            return top5_scores[rank];
    } else if (rule == TOP3) {
        if (rank >= 1 && rank <= 3)
            return top3_scores[rank];
    }
    return 0; /* 名次越界，返回0表示无效 */
}

/* ======================== 数据管理函数 ======================== */

/**
 * add_school - 向系统添加一所学校
 *
 * 【功能说明】
 *   将学校信息追加到全局 schools 数组末尾，
 *   同时将得分字段初始化为0。
 *
 * 【前置检查】
 *   1. 数组容量未满（school_count < MAX_SCHOOLS）
 *   2. 编号不与已有学校重复
 *
 * @id:    学校编号（正整数，作为唯一标识）
 * @name:  学校名称字符串（非空）
 *
 * 返回值：1 — 添加成功；0 — 添加失败（容量已满或编号重复）
 *
 * 时间复杂度：O(n)，n 为当前学校数量（需遍历检查重复）
 */
int add_school(int id, const char *name)
{
    /* 容量检查 */
    if (school_count >= MAX_SCHOOLS) return 0;

    /* 唯一性检查：遍历已有学校，拒绝重复编号 */
    for (int i = 0; i < school_count; i++) {
        if (schools[i].id == id) return 0;
    }

    /* 填充学校数据 */
    schools[school_count].id = id;
    strncpy(schools[school_count].name, name, MAX_NAME - 1);
    schools[school_count].name[MAX_NAME - 1] = '\0'; /* 确保字符串终止 */
    schools[school_count].total_score = 0;
    schools[school_count].male_score = 0;
    schools[school_count].female_score = 0;
    school_count++;
    return 1;
}

/**
 * add_project - 向系统添加一个比赛项目
 *
 * 【功能说明】
 *   将项目信息追加到全局 projects 数组末尾。
 *   项目定义了计分规则（TOP3/TOP5）和类别（男/女），
 *   后续成绩录入时通过 project_id 引用此项目获取计分规则。
 *
 * 【前置检查】
 *   1. 数组容量未满（project_count < MAX_PROJECTS）
 *   2. 编号不与已有项目重复
 *
 * @id:    项目编号（正整数，作为唯一标识）
 * @name:  项目名称字符串（如"男子100米"）
 * @cat:   项目类别 — MALE(男子) 或 FEMALE(女子)
 * @rule:  计分规则 — TOP3(取前三名) 或 TOP5(取前五名)
 *
 * 返回值：1 — 添加成功；0 — 添加失败（容量已满或编号重复）
 *
 * 时间复杂度：O(n)，n 为当前项目数量
 */
int add_project(int id, const char *name, ProjectCategory cat, ScoringRule rule)
{
    /* 容量检查 */
    if (project_count >= MAX_PROJECTS) return 0;

    /* 唯一性检查 */
    for (int i = 0; i < project_count; i++) {
        if (projects[i].id == id) return 0;
    }

    /* 填充项目数据 */
    projects[project_count].id = id;
    strncpy(projects[project_count].name, name, MAX_NAME - 1);
    projects[project_count].name[MAX_NAME - 1] = '\0';
    projects[project_count].category = cat;
    projects[project_count].rule = rule;
    project_count++;
    return 1;
}

/**
 * add_result - 添加一条成绩记录并增量更新学校分数
 *
 * 【功能说明】
 *   这是系统的核心写入函数。添加一条成绩记录的同时，
 *   自动计算该名次的得分，并增量更新对应学校的三项分数
 *   （总分、男子团体总分、女子团体总分）。
 *
 * 【前置检查（全部通过才允许添加）】
 *   1. 记录数组未满
 *   2. 项目编号和学校编号均存在
 *   3. 名次在项目计分规则的有效范围内
 *   4. 该校在该项目中尚无成绩记录（防止重复录入）
 *
 * 【数据一致性保障】
 *   添加记录和更新学校分数在同一函数内完成，
 *   保证了原子性——要么全部成功，要么全部不执行。
 *
 * @project_id: 项目编号（必须已存在于 projects 数组中）
 * @school_id:  学校编号（必须已存在于 schools 数组中）
 * @rank:       获得的名次（1 ~ 5，具体范围取决于项目的计分规则）
 *
 * 返回值：1 — 添加成功；0 — 添加失败（见上述前置检查）
 *
 * 时间复杂度：O(m + n)，m 为项目数，n 为成绩记录数（查找 + 重复检查）
 */
int add_result(int project_id, int school_id, int rank)
{
    /* 容量检查 */
    if (result_count >= MAX_RESULTS) return 0;

    /* 查找关联的项目和学校 */
    Project *proj = find_project_by_id(project_id);
    School  *sch  = find_school_by_id(school_id);
    if (!proj || !sch) return 0; /* 学校或项目不存在 */

    /* 根据项目的计分规则计算该名次的得分 */
    int score = calc_score(proj->rule, rank);
    if (score == 0) return 0; /* 名次无效（超出录取范围） */

    /* 重复记录检查：同一学校在同一项目只能有一条成绩 */
    for (int i = 0; i < result_count; i++) {
        if (results[i].project_id == project_id &&
            results[i].school_id == school_id) {
            return 0; /* 已存在记录，拒绝重复录入 */
        }
    }

    /* 写入成绩记录 */
    results[result_count].project_id = project_id;
    results[result_count].school_id = school_id;
    results[result_count].rank = rank;
    results[result_count].score = score;
    result_count++;

    /*--- 增量更新学校分数 ---*/
    /*
     * 采用增量更新策略（而非每次全量重算），提升写入性能。
     * 每添加一条记录，直接将得分累加到对应学校的分数字段。
     * 根据项目类别（男/女）决定更新哪个团体总分。
     */
    sch->total_score += score;
    if (proj->category == MALE)
        sch->male_score += score;
    else
        sch->female_score += score;

    return 1;
}

/**
 * recalc_all_scores - 全量重新计算所有学校的得分
 *
 * 【使用场景】
 *   从文件加载数据后调用，确保内存中的学校分数与成绩记录一致。
 *   这是一种"防御性编程"策略——即使文件中的分数数据损坏，
 *   只要成绩记录正确，加载后仍能得到正确的分数。
 *
 * 【算法步骤】
 *   1. 将所有学校的 total_score、male_score、female_score 清零
 *   2. 遍历所有成绩记录，根据项目类别累加到对应学校
 *
 * 时间复杂度：O(S + R)，S 为学校数，R 为成绩记录数
 * 空间复杂度：O(1)
 */
void recalc_all_scores(void)
{
    /* 第一步：清零所有学校分数 */
    for (int i = 0; i < school_count; i++) {
        schools[i].total_score = 0;
        schools[i].male_score = 0;
        schools[i].female_score = 0;
    }

    /* 第二步：遍历成绩记录，累加分数 */
    for (int i = 0; i < result_count; i++) {
        Project *proj = find_project_by_id(results[i].project_id);
        School  *sch  = find_school_by_id(results[i].school_id);
        if (!proj || !sch) continue; /* 数据异常时跳过，不崩溃 */

        sch->total_score += results[i].score;
        if (proj->category == MALE)
            sch->male_score += results[i].score;
        else
            sch->female_score += results[i].score;
    }
}

/**
 * find_school_by_id - 根据学校编号查找学校
 *
 * 线性遍历 schools 数组，返回第一个 id 匹配的学校指针。
 *
 * @id: 要查找的学校编号
 *
 * 返回值：指向匹配的 School 结构体的指针；未找到返回 NULL
 *
 * 时间复杂度：O(n)，n 为当前学校数量
 */
School *find_school_by_id(int id)
{
    for (int i = 0; i < school_count; i++) {
        if (schools[i].id == id)
            return &schools[i];
    }
    return NULL;
}

/**
 * find_project_by_id - 根据项目编号查找项目
 *
 * 线性遍历 projects 数组，返回第一个 id 匹配的项目指针。
 *
 * @id: 要查找的项目编号
 *
 * 返回值：指向匹配的 Project 结构体的指针；未找到返回 NULL
 *
 * 时间复杂度：O(n)，n 为当前项目数量
 */
Project *find_project_by_id(int id)
{
    for (int i = 0; i < project_count; i++) {
        if (projects[i].id == id)
            return &projects[i];
    }
    return NULL;
}

/* ======================== 文件持久化 ======================== */

/**
 * save_to_file - 将所有数据保存到二进制文件
 *
 * 【文件格式说明】
 *   文件采用自定义的二进制格式，结构如下：
 *
 *   偏移量    内容                   大小
 *   ──────── ──────────────────── ────────────────
 *   0        school_count          sizeof(int)
 *   4        project_count         sizeof(int)
 *   8        result_count          sizeof(int)
 *   12       School[0..sc-1]       sc * sizeof(School)
 *   ...      Project[0..pc-1]      pc * sizeof(Project)
 *   ...      Result[0..rc-1]       rc * sizeof(Result)
 *
 *   这种 "计数头 + 原始数据块" 的格式简单高效，
 *   读写只需一次 fwrite/fread 调用（每个数据块）。
 *
 * 【设计权衡】
 *   二进制格式比文本格式更紧凑、读写更快，但不可跨平台
 *   （结构体对齐和字节序可能导致不兼容）。
 *   对于课程设计规模，这是合理的简化选择。
 *
 * @filename: 输出文件路径（如 "data.dat"）
 *
 * 返回值：1 — 保存成功；0 — 保存失败（文件无法打开）
 */
int save_to_file(const char *filename)
{
    FILE *fp = fopen(filename, "wb");
    if (!fp) return 0;

    /* 写入三个计数器作为文件头 */
    fwrite(&school_count, sizeof(int), 1, fp);
    fwrite(&project_count, sizeof(int), 1, fp);
    fwrite(&result_count, sizeof(int), 1, fp);

    /* 批量写入各数组的实际数据（仅写入有效部分） */
    if (school_count > 0)
        fwrite(schools, sizeof(School), (size_t)school_count, fp);
    if (project_count > 0)
        fwrite(projects, sizeof(Project), (size_t)project_count, fp);
    if (result_count > 0)
        fwrite(results, sizeof(Result), (size_t)result_count, fp);

    fclose(fp);
    return 1;
}

/**
 * load_from_file - 从二进制文件加载数据到内存
 *
 * 【加载流程】
 *   1. 打开文件，保存当前全局状态（用于失败时回滚）
 *   2. 读取三个计数器，校验范围合法性
 *   3. 依次读取 School、Project、Result 数组数据
 *   4. 全量重算所有学校分数（recalc_all_scores）
 *
 * 【容错机制】
 *   · 任何读取步骤失败都会回滚到加载前的状态
 *   · 计数器范围校验防止损坏文件导致数组越界
 *   · 加载后重算分数确保数据一致性
 *
 * @filename: 输入文件路径
 *
 * 返回值：1 — 加载成功；0 — 加载失败（文件不存在、格式损坏、数据越界）
 */
int load_from_file(const char *filename)
{
    FILE *fp = fopen(filename, "rb");
    if (!fp) return 0;

    /*--- 保存旧状态，用于失败时回滚 ---*/
    int old_sc = school_count;
    int old_pc = project_count;
    int old_rc = result_count;

    /*--- 步骤1：读取计数器 ---*/
    if (fread(&school_count, sizeof(int), 1, fp) != 1) {
        fclose(fp);
        school_count = old_sc; project_count = old_pc; result_count = old_rc;
        return 0;
    }
    if (fread(&project_count, sizeof(int), 1, fp) != 1) {
        fclose(fp);
        school_count = old_sc; project_count = old_pc; result_count = old_rc;
        return 0;
    }
    if (fread(&result_count, sizeof(int), 1, fp) != 1) {
        fclose(fp);
        school_count = old_sc; project_count = old_pc; result_count = old_rc;
        return 0;
    }

    /*--- 步骤2：范围校验，防止损坏文件导致缓冲区溢出 ---*/
    if (school_count < 0 || school_count > MAX_SCHOOLS ||
        project_count < 0 || project_count > MAX_PROJECTS ||
        result_count < 0 || result_count > MAX_RESULTS) {
        fclose(fp);
        school_count = old_sc; project_count = old_pc; result_count = old_rc;
        return 0;
    }

    /*--- 步骤3：读取各数组数据块 ---*/
    if (school_count > 0 &&
        (int)fread(schools, sizeof(School), (size_t)school_count, fp) != school_count) {
        fclose(fp);
        school_count = old_sc; project_count = old_pc; result_count = old_rc;
        return 0;
    }
    if (project_count > 0 &&
        (int)fread(projects, sizeof(Project), (size_t)project_count, fp) != project_count) {
        fclose(fp);
        school_count = old_sc; project_count = old_pc; result_count = old_rc;
        return 0;
    }
    if (result_count > 0 &&
        (int)fread(results, sizeof(Result), (size_t)result_count, fp) != result_count) {
        fclose(fp);
        school_count = old_sc; project_count = old_pc; result_count = old_rc;
        return 0;
    }

    fclose(fp);

    /*--- 步骤4：全量重算分数，确保数据一致性 ---*/
    recalc_all_scores();
    return 1;
}

/* ======================== 功能模块实现 ======================== */

/**
 * func_input_result - 交互式录入比赛成绩
 *
 * 【交互流程】
 *   本函数是系统的主要数据入口，分三个阶段引导用户完成数据录入：
 *
 *   阶段一：录入学校信息（仅在 schools 数组为空时触发）
 *     → 输入学校数量，逐个输入编号和名称
 *
 *   阶段二：录入项目信息（仅在 projects 数组为空时触发）
 *     → 输入男子/女子项目数量，逐个输入项目编号、名称、计分规则
 *
 *   阶段三：录入成绩记录
 *     → 循环输入项目编号，逐条输入该学校-名次对
 *     → 输入 "0 0" 结束当前项目，输入 "0" 结束所有录入
 *
 * 【设计说明】
 *   学校和项目信息只在首次录入时需要输入，
 *   后续追加成绩时直接复用已有的学校和项目数据。
 *   这种设计符合实际使用场景——运动会的参赛学校和项目
 *   通常在赛前就已确定，比赛过程中只需录入成绩。
 *
 * 无参数，无返回值。
 */
void func_input_result(void)
{
    int n, m, w;
    int pid, rule;
    char name[MAX_NAME];

    printf("\n--- 输入成绩 ---\n\n");

    /* ======================== 阶段一：录入学校信息 ======================== */
    /*
     * 仅当学校数组为空时进入此阶段。
     * 支持 "编号 名称" 的单行输入格式，
     * 使用 fgets 读取整行后解析出编号和名称部分。
     */
    if (school_count == 0) {
        printf("请输入学校数量 (1~%d): ", MAX_SCHOOLS);
        if (scanf("%d", &n) != 1 || n < 1 || n > MAX_SCHOOLS) {
            clear_input();
            printf("[错误] 无效的学校数量。\n\n");
            return;
        }
        clear_input();

        for (int i = 0; i < n; i++) {
            printf("请输入第 %d 个学校的编号和名称（如: 1 北京大学）: ", i + 1);
            int id;
            if (scanf("%d", &id) != 1) {
                clear_input();
                printf("[错误] 编号无效，跳过。\n");
                continue;
            }
            /* 读取行内剩余内容作为学校名称 */
            if (fgets(name, MAX_NAME, stdin)) {
                char *p = name;
                while (*p == ' ' || *p == '\t') p++;  /* 跳过前导空白 */
                name[strcspn(name, "\n")] = '\0';      /* 去除末尾换行 */
                if (strlen(p) == 0) {
                    printf("[警告] 学校名称不能为空，跳过。\n");
                    continue;
                }
                if (!add_school(id, p))
                    printf("[警告] 学校 %d 添加失败（编号重复或已满）。\n", id);
            }
        }
        printf("\n");
    }

    /* ======================== 阶段二：录入项目信息 ======================== */
    /*
     * 仅当项目数组为空时进入此阶段。
     * 先分别输入男子和女子项目数量，再逐个录入项目详情。
     * 每个项目需要：编号、名称、计分规则（取前三名 or 取前五名）。
     */
    if (project_count == 0) {
        printf("请输入男子项目数量: ");
        if (scanf("%d", &m) != 1 || m < 0) { clear_input(); m = 0; }
        clear_input();

        printf("请输入女子项目数量: ");
        if (scanf("%d", &w) != 1 || w < 0) { clear_input(); w = 0; }
        clear_input();

        int total = m + w;
        if (total > MAX_PROJECTS) {
            printf("[错误] 项目总数超出限制。\n\n");
            return;
        }

        for (int i = 0; i < total; i++) {
            ProjectCategory pc = (i < m) ? MALE : FEMALE;
            const char *cat_str = (i < m) ? "男子" : "女子";
            printf("\n请输入第 %d 个项目（%s）的编号: ", i + 1, cat_str);
            if (scanf("%d", &pid) != 1) { clear_input(); continue; }
            clear_input();

            printf("请输入项目名称: ");
            if (!fgets(name, MAX_NAME, stdin)) continue;
            name[strcspn(name, "\n")] = '\0';
            if (strlen(name) == 0) {
                printf("[警告] 项目名称不能为空，跳过。\n");
                continue;
            }

            printf("计分规则（3=取前三名，5=取前五名）: ");
            if (scanf("%d", &rule) != 1) { clear_input(); rule = 5; }
            clear_input();

            ScoringRule sr = (rule == 3) ? TOP3 : TOP5;
            if (!add_project(pid, name, pc, sr))
                printf("[警告] 项目 %d 添加失败。\n", pid);
        }
        printf("\n");
    }

    /* ======================== 阶段三：录入成绩记录 ======================== */
    /*
     * 循环输入项目编号，对每个项目逐条录入 "学校编号 名次" 对。
     * 输入 "0 0" 结束当前项目的录入，输入项目编号 "0" 结束全部录入。
     *
     * 每条记录会立即验证并写入，同时实时显示得分情况，
     * 方便录入人员及时发现和纠正错误。
     */
    printf("请输入项目编号（输入0结束）: ");
    while (scanf("%d", &pid) == 1 && pid != 0) {
        Project *proj = find_project_by_id(pid);
        if (!proj) {
            printf("[错误] 项目 %d 不存在，请重新输入: ", pid);
            continue;
        }

        int max_rank = (proj->rule == TOP5) ? 5 : 3;
        printf("项目 [%s] 取前%d名，请逐个输入学校编号和名次：\n",
               proj->name, max_rank);
        printf("（格式：学校编号 名次，输入 0 0 结束该项目输入）\n");

        int sid, rk;
        while (scanf("%d %d", &sid, &rk) == 2) {
            if (sid == 0 && rk == 0) break;
            if (add_result(pid, sid, rk)) {
                int s = calc_score(proj->rule, rk);
                printf("  -> 学校 %d 在 [%s] 中获得第 %d 名，得 %d 分\n",
                       sid, proj->name, rk, s);
            } else {
                printf("  -> [警告] 记录添加失败（学校/名次无效或重复）\n");
            }
        }

        printf("\n请输入下一个项目编号（输入0结束）: ");
    }
    clear_input();
    printf("\n[完成] 成绩输入完毕。\n\n");
}

/**
 * func_show_all_scores - 以表格形式展示所有学校的得分统计
 *
 * 输出包含：学校编号、学校名称、总分、男子团体总分、女子团体总分。
 * 使用定宽格式化（%-Ns）实现列对齐，确保表格整齐美观。
 *
 * 无参数，无返回值。
 */
void func_show_all_scores(void)
{
    printf("\n--- 各学校得分统计 ---\n\n");
    if (school_count == 0) {
        printf("暂无数据，请先输入成绩。\n\n");
        return;
    }

    /* 表头 */
    printf("%-6s %-20s %8s %8s %8s\n",
           "编号", "学校名称", "总分", "男团总分", "女团总分");
    printf("------+--------------------+--------+--------+--------\n");

    /* 数据行 */
    for (int i = 0; i < school_count; i++) {
        printf("%-6d %-20s %8d %8d %8d\n",
               schools[i].id,
               schools[i].name,
               schools[i].total_score,
               schools[i].male_score,
               schools[i].female_score);
    }
    printf("\n");
}

/**
 * func_sort_schools - 按用户选择的条件对学校排序并输出排名
 *
 * 【支持的排序方式】
 *   1. 按学校编号升序
 *   2. 按总分降序
 *   3. 按男子团体总分降序
 *   4. 按女子团体总分降序
 *
 * 【算法说明】
 *   使用选择排序（Selection Sort）对学校数组排序。
 *   为避免破坏原始数据顺序，先将 schools 数组拷贝到临时数组 sorted，
 *   在 sorted 上进行排序操作。
 *
 *   选择排序特点：
 *     · 时间复杂度：O(n2)（无论数据是否有序）
 *     · 空间复杂度：O(n)（临时数组）
 *     · 不稳定排序（相等元素的相对顺序可能改变）
 *     · 对于 n ≤ 50 的小规模数据，性能完全可接受
 *
 * 无参数，无返回值。
 */
void func_sort_schools(void)
{
    int choice;
    printf("\n--- 排序输出 ---\n");
    printf("  1. 按学校编号升序\n");
    printf("  2. 按总分降序\n");
    printf("  3. 按男子团体总分降序\n");
    printf("  4. 按女子团体总分降序\n");
    printf("请选择排序方式: ");

    if (scanf("%d", &choice) != 1) { clear_input(); return; }
    clear_input();

    if (school_count == 0) {
        printf("暂无数据。\n\n");
        return;
    }

    /*--- 创建临时数组，保护原始数据顺序 ---*/
    School sorted[MAX_SCHOOLS];
    memcpy(sorted, schools, sizeof(School) * (size_t)school_count);

    /*--- 选择排序 ---*/
    /*
     * 算法步骤：
     *   1. 外层循环 i 从 0 到 n-2，确定第 i 个位置应放的元素
     *   2. 内层循环 j 从 i+1 到 n-1，寻找最优元素下标 best
     *   3. 将 best 位置的元素与 i 位置交换
     *
     * 排序方向：编号升序，分数降序（分数高者排名靠前）
     */
    for (int i = 0; i < school_count - 1; i++) {
        int best = i;
        for (int j = i + 1; j < school_count; j++) {
            int cmp = 0;
            switch (choice) {
                case 1: /* 编号升序 */
                    cmp = sorted[j].id < sorted[best].id;
                    break;
                case 2: /* 总分降序 */
                    cmp = sorted[j].total_score > sorted[best].total_score;
                    break;
                case 3: /* 男子总分降序 */
                    cmp = sorted[j].male_score > sorted[best].male_score;
                    break;
                case 4: /* 女子总分降序 */
                    cmp = sorted[j].female_score > sorted[best].female_score;
                    break;
                default:
                    cmp = 0;
                    break;
            }
            if (cmp) best = j;
        }
        if (best != i) {
            School tmp = sorted[i];
            sorted[i] = sorted[best];
            sorted[best] = tmp;
        }
    }

    /*--- 输出排序结果表格 ---*/
    printf("\n%-4s %-6s %-20s %8s %8s %8s\n",
           "排名", "编号", "学校名称", "总分", "男团总分", "女团总分");
    printf("----+------+--------------------+--------+--------+--------\n");

    for (int i = 0; i < school_count; i++) {
        printf("%-4d %-6d %-20s %8d %8d %8d\n",
               i + 1,
               sorted[i].id,
               sorted[i].name,
               sorted[i].total_score,
               sorted[i].male_score,
               sorted[i].female_score);
    }
    printf("\n");
}

/**
 * func_query_by_school - 按学校编号查询该校参加的所有项目及成绩
 *
 * 【输出内容】
 *   · 学校基本信息（名称、编号、总分、男女团体总分）
 *   · 该校在各项目中的详细成绩（项目编号、名称、类别、名次、得分）
 *
 * 【实现方式】
 *   遍历所有成绩记录，筛选 school_id 匹配的记录，
 *   通过 project_id 关联查找项目名称和类别。
 *
 * 无参数，无返回值。
 */
void func_query_by_school(void)
{
    int sid;
    printf("\n--- 按学校查询 ---\n");
    printf("请输入学校编号: ");

    if (scanf("%d", &sid) != 1) { clear_input(); return; }
    clear_input();

    School *sch = find_school_by_id(sid);
    if (!sch) {
        printf("[错误] 学校 %d 不存在。\n\n", sid);
        return;
    }

    /* 输出学校概要信息 */
    printf("\n学校：%s（编号 %d）\n", sch->name, sch->id);
    printf("总分：%d | 男子团体：%d | 女子团体：%d\n\n",
           sch->total_score, sch->male_score, sch->female_score);

    /* 输出该校各项目成绩明细 */
    printf("%-8s %-20s %-6s %-6s %-6s\n",
           "项目编号", "项目名称", "类别", "名次", "得分");
    printf("--------+--------------------+------+------+------\n");

    int found = 0;
    for (int i = 0; i < result_count; i++) {
        if (results[i].school_id == sid) {
            Project *proj = find_project_by_id(results[i].project_id);
            if (proj) {
                printf("%-8d %-20s %-6s %-6d %-6d\n",
                       proj->id,
                       proj->name,
                       proj->category == MALE ? "男" : "女",
                       results[i].rank,
                       results[i].score);
                found = 1;
            }
        }
    }

    if (!found) printf("该学校暂无成绩记录。\n");
    printf("\n");
}

/**
 * func_query_by_project - 按项目编号查询该项目的名次分布
 *
 * 【输出内容】
 *   · 项目基本信息（名称、编号、类别、计分规则）
 *   · 各名次对应的学校和得分（按名次顺序：第1名、第2名……）
 *
 * 【实现方式】
 *   按名次从小到大逐级查找（外层循环 r=1,2,...），
 *   对每个名次遍历成绩记录找到匹配项。
 *   这样输出结果自然按名次排序，无需额外排序操作。
 *
 * 无参数，无返回值。
 */
void func_query_by_project(void)
{
    int pid;
    printf("\n--- 按项目查询 ---\n");
    printf("请输入项目编号: ");

    if (scanf("%d", &pid) != 1) { clear_input(); return; }
    clear_input();

    Project *proj = find_project_by_id(pid);
    if (!proj) {
        printf("[错误] 项目 %d 不存在。\n\n", pid);
        return;
    }

    /* 输出项目概要信息 */
    printf("\n项目：%s（编号 %d）\n", proj->name, proj->id);
    printf("类别：%s | 计分规则：取前%d名\n\n",
           proj->category == MALE ? "男子" : "女子",
           (int)proj->rule);

    /* 输出该项目各名次的学校和得分 */
    printf("%-6s %-20s %-6s %-6s\n",
           "名次", "学校名称", "编号", "得分");
    printf("------+--------------------+------+------\n");

    int found = 0;
    int max_rank = (proj->rule == TOP5) ? 5 : 3;

    /*--- 按名次顺序输出 ---*/
    /*
     * 外层按名次 1, 2, ..., max_rank 遍历，
     * 内层查找该名次对应的成绩记录。
     * 这种双层遍历确保输出结果按名次自然有序。
     */
    for (int r = 1; r <= max_rank; r++) {
        for (int i = 0; i < result_count; i++) {
            if (results[i].project_id == pid && results[i].rank == r) {
                School *sch = find_school_by_id(results[i].school_id);
                if (sch) {
                    printf("%-6d %-20s %-6d %-6d\n",
                           r, sch->name, sch->id, results[i].score);
                    found = 1;
                }
            }
        }
    }

    if (!found) printf("该项目暂无成绩记录。\n");
    printf("\n");
}

/* ======================== 内置测试模块 ======================== */

/**
 * run_tests - 运行内置测试用例，验证系统各功能模块的正确性
 *
 * 【测试覆盖范围】
 *   测试1  — 学校添加功能（正常添加 + 重复编号拒绝）
 *   测试2  — 项目添加功能（正常添加）
 *   测试3  — 计分函数正确性（TOP5/TOP3 各名次 + 越界名次）
 *   测试4  — 成绩添加功能（正常添加 + 重复记录拒绝 + 名次越界拒绝）
 *   测试5  — 分数统计验证（5所学校 × 4个项目的预期分数核对）
 *   测试6  — 文件读写一致性（保存 → 清空 → 加载 → 验证）
 *   测试7  — 边界值测试（不存在的学校/项目、名次0）
 *   测试8  — 排序功能（需目视验证输出）
 *   测试9  — 查询功能（需手动输入验证）
 *
 * 【测试数据设计思路】
 *   使用5所学校 × 4个项目（2男2女）的经典测试数据集，
 *   覆盖 TOP3/TOP5 两种计分规则和男/女两种项目类别。
 *   预期分数经过手工计算，用于自动验证。
 *
 * 无参数，无返回值。测试结果以 "?/?" 格式输出到控制台。
 */
void run_tests(void)
{
    int pass = 0, fail = 0;

    printf("\n");
    printf("╔══════════════════════════════════════════╗\n");
    printf("║           内 置 测 试 模 块              ║\n");
    printf("╚══════════════════════════════════════════╝\n\n");

    /* 清空全局数据，确保测试环境干净 */
    school_count = 0;
    project_count = 0;
    result_count = 0;

    /* ======================== 测试1：添加学校 ======================== */
    printf("[测试1] 添加学校\n");
    {
        int r1 = add_school(1, "北京大学");
        int r2 = add_school(2, "清华大学");
        int r3 = add_school(3, "浙江大学");
        int r4 = add_school(4, "复旦大学");
        int r5 = add_school(5, "上海交大");

        if (r1 && r2 && r3 && r4 && r5 && school_count == 5) {
            printf("  ? 添加5所学校成功\n"); pass++;
        } else {
            printf("  ? 添加学校失败\n"); fail++;
        }

        /* 测试重复编号应被拒绝 */
        int r_dup = add_school(1, "重复学校");
        if (!r_dup) {
            printf("  ? 重复编号正确拒绝\n"); pass++;
        } else {
            printf("  ? 重复编号未被拒绝\n"); fail++;
        }
    }

    /* ======================== 测试2：添加项目 ======================== */
    printf("\n[测试2] 添加项目\n");
    {
        int r1 = add_project(1, "男子100米",  MALE, TOP5);
        int r2 = add_project(2, "男子跳远",   MALE, TOP3);
        int r3 = add_project(3, "女子200米",  FEMALE, TOP5);
        int r4 = add_project(4, "女子铅球",   FEMALE, TOP3);

        if (r1 && r2 && r3 && r4 && project_count == 4) {
            printf("  ? 添加4个项目成功\n"); pass++;
        } else {
            printf("  ? 添加项目失败\n"); fail++;
        }
    }

    /* ======================== 测试3：计分函数 ======================== */
    printf("\n[测试3] 计分函数\n");
    {
        /* 验证 TOP5 计分：7,5,3,2,1 以及越界返回0 */
        int s1 = calc_score(TOP5, 1);
        int s2 = calc_score(TOP5, 2);
        int s3 = calc_score(TOP5, 3);
        int s4 = calc_score(TOP5, 4);
        int s5 = calc_score(TOP5, 5);
        int s6 = calc_score(TOP5, 6); /* 越界 */

        if (s1 == 7 && s2 == 5 && s3 == 3 && s4 == 2 && s5 == 1 && s6 == 0) {
            printf("  ? TOP5计分正确 (7,5,3,2,1,0)\n"); pass++;
        } else {
            printf("  ? TOP5计分错误 (%d,%d,%d,%d,%d,%d)\n", s1,s2,s3,s4,s5,s6); fail++;
        }

        /* 验证 TOP3 计分：5,3,2 以及越界返回0 */
        int t1 = calc_score(TOP3, 1);
        int t2 = calc_score(TOP3, 2);
        int t3 = calc_score(TOP3, 3);
        int t4 = calc_score(TOP3, 4); /* 越界 */

        if (t1 == 5 && t2 == 3 && t3 == 2 && t4 == 0) {
            printf("  ? TOP3计分正确 (5,3,2,0)\n"); pass++;
        } else {
            printf("  ? TOP3计分错误 (%d,%d,%d,%d)\n", t1,t2,t3,t4); fail++;
        }
    }

    /* ======================== 测试4：添加成绩 ======================== */
    printf("\n[测试4] 添加成绩\n");
    {
        /*
         * 测试数据集设计：
         *   项目1(男子100米, TOP5): 学校1~5 分别获得第1~5名
         *   项目2(男子跳远,   TOP3): 学校2第1, 学校3第2, 学校1第3
         *   项目3(女子200米,  TOP5): 学校3第1, 学校1第2, 学校4第3
         *   项目4(女子铅球,   TOP3): 学校5第1, 学校4第2, 学校2第3
         *
         * 预期总分：
         *   学校1(北大): 7+2+5 = 14 (男9, 女5)
         *   学校2(清华): 5+5+2 = 12 (男10, 女2)
         *   学校3(浙大): 3+3+7 = 13 (男6, 女7)
         *   学校4(复旦): 2+3+3 = 8  (男2, 女6)
         *   学校5(上交): 1+5   = 6  (男1, 女5)
         */
        int r1 = add_result(1, 1, 1);  /* 北大-100米-第1名 -> 7分 */
        int r2 = add_result(1, 2, 2);  /* 清华-100米-第2名 -> 5分 */
        int r3 = add_result(1, 3, 3);  /* 浙大-100米-第3名 -> 3分 */
        int r4 = add_result(1, 4, 4);  /* 复旦-100米-第4名 -> 2分 */
        int r5 = add_result(1, 5, 5);  /* 上交-100米-第5名 -> 1分 */

        int r6 = add_result(2, 2, 1);  /* 清华-跳远-第1名 -> 5分 */
        int r7 = add_result(2, 3, 2);  /* 浙大-跳远-第2名 -> 3分 */
        int r8 = add_result(2, 1, 3);  /* 北大-跳远-第3名 -> 2分 */

        int r9  = add_result(3, 3, 1); /* 浙大-200米-第1名 -> 7分 */
        int r10 = add_result(3, 1, 2); /* 北大-200米-第2名 -> 5分 */
        int r11 = add_result(3, 4, 3); /* 复旦-200米-第3名 -> 3分 */

        int r12 = add_result(4, 5, 1); /* 上交-铅球-第1名 -> 5分 */
        int r13 = add_result(4, 4, 2); /* 复旦-铅球-第2名 -> 3分 */
        int r14 = add_result(4, 2, 3); /* 清华-铅球-第3名 -> 2分 */

        if (r1 && r2 && r3 && r4 && r5 && r6 && r7 && r8 &&
            r9 && r10 && r11 && r12 && r13 && r14 && result_count == 14) {
            printf("  ? 添加14条成绩记录成功\n"); pass++;
        } else {
            printf("  ? 添加成绩失败\n"); fail++;
        }

        /* 测试重复记录应被拒绝 */
        int r_dup = add_result(1, 1, 1);
        if (!r_dup) {
            printf("  ? 重复记录正确拒绝\n"); pass++;
        } else {
            printf("  ? 重复记录未被拒绝\n"); fail++;
        }

        /* 测试名次越界应被拒绝 */
        int r_bad = add_result(1, 5, 6);
        if (!r_bad) {
            printf("  ? 名次越界正确拒绝\n"); pass++;
        } else {
            printf("  ? 名次越界未被拒绝\n"); fail++;
        }
    }

    /* ======================== 测试5：分数统计验证 ======================== */
    printf("\n[测试5] 分数统计验证\n");
    {
        /*
         * 逐校核对总分、男子团体总分、女子团体总分
         * 是否与手工计算的预期值一致。
         */
        School *s1 = find_school_by_id(1);
        School *s2 = find_school_by_id(2);
        School *s3 = find_school_by_id(3);
        School *s4 = find_school_by_id(4);
        School *s5 = find_school_by_id(5);

        int ok = 1;
        if (!s1 || s1->total_score != 14 || s1->male_score != 9 || s1->female_score != 5) {
            printf("  ? 学校1分数错误 (总:%d 男:%d 女:%d)\n",
                   s1?s1->total_score:0, s1?s1->male_score:0, s1?s1->female_score:0);
            ok = 0;
        }
        if (!s2 || s2->total_score != 12 || s2->male_score != 10 || s2->female_score != 2) {
            printf("  ? 学校2分数错误 (总:%d 男:%d 女:%d)\n",
                   s2?s2->total_score:0, s2?s2->male_score:0, s2?s2->female_score:0);
            ok = 0;
        }
        if (!s3 || s3->total_score != 13 || s3->male_score != 6 || s3->female_score != 7) {
            printf("  ? 学校3分数错误 (总:%d 男:%d 女:%d)\n",
                   s3?s3->total_score:0, s3?s3->male_score:0, s3?s3->female_score:0);
            ok = 0;
        }
        if (!s4 || s4->total_score != 8 || s4->male_score != 2 || s4->female_score != 6) {
            printf("  ? 学校4分数错误 (总:%d 男:%d 女:%d)\n",
                   s4?s4->total_score:0, s4?s4->male_score:0, s4?s4->female_score:0);
            ok = 0;
        }
        if (!s5 || s5->total_score != 6 || s5->male_score != 1 || s5->female_score != 5) {
            printf("  ? 学校5分数错误 (总:%d 男:%d 女:%d)\n",
                   s5?s5->total_score:0, s5?s5->male_score:0, s5?s5->female_score:0);
            ok = 0;
        }
        if (ok) {
            printf("  ? 所有学校分数统计正确\n"); pass++;
        } else {
            fail++;
        }
    }

    /* ======================== 测试6：文件读写 ======================== */
    printf("\n[测试6] 文件读写\n");
    {
        /* 保存到临时测试文件 */
        if (save_to_file("test_data.dat")) {
            printf("  ? 文件保存成功\n"); pass++;
        } else {
            printf("  ? 文件保存失败\n"); fail++;
        }

        /* 清空内存数据后重新加载 */
        int old_sc = school_count, old_pc = project_count, old_rc = result_count;
        school_count = project_count = result_count = 0;

        if (load_from_file("test_data.dat")) {
            printf("  ? 文件加载成功\n"); pass++;
        } else {
            printf("  ? 文件加载失败\n"); fail++;
        }

        /* 验证加载后的数据计数与保存前一致 */
        if (school_count == old_sc && project_count == old_pc && result_count == old_rc) {
            printf("  ? 加载后数据计数一致 (学校:%d 项目:%d 成绩:%d)\n",
                   school_count, project_count, result_count); pass++;
        } else {
            printf("  ? 加载后数据计数不一致\n"); fail++;
        }

        /* 验证加载后分数是否由 recalc_all_scores 正确重算 */
        School *s1 = find_school_by_id(1);
        if (s1 && s1->total_score == 14) {
            printf("  ? 加载后分数计算正确\n"); pass++;
        } else {
            printf("  ? 加载后分数计算错误\n"); fail++;
        }

        /* 清理临时测试文件 */
        remove("test_data.dat");
    }

    /* ======================== 测试7：边界值测试 ======================== */
    printf("\n[测试7] 边界值测试\n");
    {
        /* 测试不存在的学校/项目应被拒绝 */
        int r1 = add_result(999, 1, 1);
        int r2 = add_result(1, 999, 1);
        if (!r1 && !r2) {
            printf("  ? 不存在的学校/项目正确拒绝\n"); pass++;
        } else {
            printf("  ? 不存在的学校/项目未被拒绝\n"); fail++;
        }

        /* 测试名次0应被拒绝 */
        int r3 = add_result(1, 1, 0);
        if (!r3) {
            printf("  ? 名次0正确拒绝\n"); pass++;
        } else {
            printf("  ? 名次0未被拒绝\n"); fail++;
        }
    }

    /* ======================== 测试8：排序功能 ======================== */
    printf("\n[测试8] 排序功能（输出验证）\n");
    {
        func_sort_schools(); /* 需用户手动选择排序方式查看输出 */
        printf("  ? 排序函数调用完成（请目视验证上方输出）\n"); pass++;
    }

    /* ======================== 测试9：查询功能 ======================== */
    printf("\n[测试9] 查询功能\n");
    {
        func_query_by_school();  /* 需用户输入学校编号 */
        func_query_by_project(); /* 需用户输入项目编号 */
        printf("  ? 查询函数调用完成\n"); pass++;
    }

    /* ======================== 测试结果汇总 ======================== */
    printf("\n══════════════════════════════════════\n");
    printf("  测试结果：%d 通过，%d 失败，共 %d 项\n", pass, fail, pass + fail);
    if (fail == 0)
        printf("  ★ 所有测试通过！★\n");
    else
        printf("  ? 有 %d 项测试未通过，请检查。\n", fail);
    printf("══════════════════════════════════════\n\n");
}
