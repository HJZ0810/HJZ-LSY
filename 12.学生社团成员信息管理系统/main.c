/*
 * ╔══════════════════════════════════════════════════════════════════════════════╗
 * ║                                                                            ║
 * ║          ███████╗████████╗██╗   ██╗██████╗ ███████╗███╗   ██╗████████╗    ║
 * ║          ██╔════╝╚══██╔══╝██║   ██║██╔══██╗██╔════╝████╗  ██║╚══██╔══╝    ║
 * ║          ███████╗   ██║   ██║   ██║██║  ██║█████╗  ██╔██╗ ██║   ██║       ║
 * ║          ╚════██║   ██║   ██║   ██║██║  ██║██╔══╝  ██║╚██╗██║   ██║       ║
 * ║          ███████║   ██║   ╚██████╔╝██████╔╝███████╗██║ ╚████║   ██║       ║
 * ║          ╚══════╝   ╚═╝    ╚═════╝ ╚═════╝ ╚══════╝╚═╝  ╚═══╝   ╚═╝       ║
 * ║                                                                            ║
 * ║               学 生 社 团 成 员 信 息 管 理 系 统                           ║
 * ║                      Student Club Member Management System                 ║
 * ║                                                                            ║
 * ╠══════════════════════════════════════════════════════════════════════════════╣
 * ║                                                                            ║
 * ║  【项目名称】学生社团成员信息管理系统                                        ║
 * ║                                                                            ║
 * ║  【功能概述】                                                               ║
 * ║    本系统是一个基于命令行交互的社团成员信息管理平台，采用 C99 标准编写。      ║
 * ║    系统维护三个核心实体：学生(Student)、社团(Club)、成员登记(Member)，       ║
 * ║    并通过成员登记表实现学生与社团之间的多对多关联关系。                      ║
 * ║                                                                            ║
 * ║  【数据结构设计】                                                           ║
 * ║    ┌─────────────┐    ┌─────────────┐    ┌─────────────┐                    ║
 * ║    │   Student   │    │    Club     │    │   Member    │                    ║
 * ║    │  (学生信息)  │    │  (社团信息)  │    │ (成员登记)  │                    ║
 * ║    │  单向链表    │    │  单向链表    │    │  单向链表    │                    ║
 * ║    └──────┬──────┘    └──────┬──────┘    └──────┬──────┘                    ║
 * ║           │                  │                  │                           ║
 * ║           │        ┌─────────┴─────────┐        │                           ║
 * ║           └────────┤  studentId+clubId  ├────────┘                          ║
 * ║                    │  (联合主键关联)     │                                  ║
 * ║                    └───────────────────┘                                    ║
 * ║                                                                            ║
 * ║  【持久化方案】采用文本文件存储，字段间以 '|' 分隔                           ║
 * ║    - students.dat : 学生信息                                               ║
 * ║    - clubs.dat    : 社团信息                                               ║
 * ║    - members.dat  : 成员登记信息                                           ║
 * ║                                                                            ║
 * ║  【学生信息】                                                               ║
 * ║    姓    名：惠俊卓                                                        ║
 * ║    学号：424123888888                                                  ║
 * ║    班级：华信竞赛队A部║
 * ║    审核：HuiJunzhuo║
 * ║    学年学期：2025-2026学年第二学期算法复习║
 * ║                                                                            ║
 * ╚══════════════════════════════════════════════════════════════════════════════╝
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>


/* ═══════════════════════════════════════════════════════════════════════════════
 *
 *  宏定义 —— 全局常量
 *
 *  设计说明：
 *    所有字段长度限制以宏定义形式集中管理，便于后续统一调整。
 *    使用 MAX_ 前缀命名，遵循业界惯例。
 *
 *    缓冲区大小 = MAX_xxx，实际可存储的字符数 = MAX_xxx - 1（预留 '\0' 终止符）
 *
 * ═══════════════════════════════════════════════════════════════════════════════ */

#define MAX_NAME        50      /*--- 姓名/名称最大长度（含终止符）---*/
#define MAX_ID          20      /*--- 学号/编号最大长度（含终止符）---*/
#define MAX_COLLEGE     50      /*--- 学院名称最大长度             ---*/
#define MAX_MAJOR       50      /*--- 专业名称最大长度             ---*/
#define MAX_GRADE       10      /*--- 年级最大长度（如"2024级"）   ---*/
#define MAX_LOCATION    100     /*--- 地点最大长度                 ---*/
#define MAX_DATE        20      /*--- 日期最大长度（如"2024-09-01"）---*/
#define MAX_POSITION    30      /*--- 职务最大长度                 ---*/
#define MAX_NOTE        100     /*--- 备注最大长度                 ---*/
#define MAX_DESC        200     /*--- 描述最大长度                 ---*/

/*--- 数据文件路径（相对于程序运行目录）---*/
#define FILE_STUDENTS   "students.dat"   /* 学生数据文件 */
#define FILE_CLUBS      "clubs.dat"      /* 社团数据文件 */
#define FILE_MEMBERS    "members.dat"    /* 成员登记数据文件 */


/* ═══════════════════════════════════════════════════════════════════════════════
 *
 *  数据结构定义
 *
 *  本系统采用三个独立的单向链表分别管理三类实体数据：
 *
 *    1. Student —— 学生信息链表
 *       每个节点存储一名学生的基本个人信息。
 *       主键：学号 (id)，具有唯一性约束。
 *
 *    2. Club —— 社团信息链表
 *       每个节点存储一个社团的基本信息。
 *       主键：社团编号 (clubId)，具有唯一性约束。
 *
 *    3. Member —— 成员登记链表
 *       每个节点记录"某学生加入某社团"的关联信息。
 *       联合主键：(studentId, clubId)，即同一学生不能重复加入同一社团。
 *       这是实现学生与社团多对多关系的桥接表（关联表）。
 *
 *  为什么选择单向链表而非数组：
 *    - 链表可以动态增删节点，不需要预先知道数据规模
 *    - 插入/删除操作只需修改指针，无需移动大量元素
 *    - 内存按需分配，不会浪费固定大小的数组空间
 *    - 对于课程设计而言，链表也是考察重点数据结构
 *
 * ═══════════════════════════════════════════════════════════════════════════════ */

/*
 * 【学生信息结构体】
 *
 * 存储学生的个人基本信息，每个 Student 节点通过 next 指针
 * 构成单向链表，由全局头指针 studentHead 管理。
 *
 * 字段说明：
 *   name     - 学生姓名，如"张三"
 *   id       - 学号，作为唯一标识，如"2024001"
 *   age      - 年龄，取值范围 (0, 150]
 *   gender   - 性别，"男"或"女"
 *   college  - 所在学院，如"计算机学院"
 *   major    - 所学专业，如"软件工程"
 *   grade    - 年级，如"2024级"
 *   next     - 链表指针，指向下一个学生节点
 */
typedef struct Student {
    char name[MAX_NAME];            /* 姓名 */
    char id[MAX_ID];                /* 学号（唯一标识） */
    int  age;                       /* 年龄 */
    char gender[10];                /* 性别：男/女 */
    char college[MAX_COLLEGE];      /* 学院 */
    char major[MAX_MAJOR];          /* 专业 */
    char grade[MAX_GRADE];          /* 年级 */
    struct Student *next;           /* 链表后继指针 */
} Student;


/*
 * 【社团信息结构体】
 *
 * 存储社团的基本信息，每个 Club 节点通过 next 指针
 * 构成单向链表，由全局头指针 clubHead 管理。
 *
 * 字段说明：
 *   clubId      - 社团编号，作为唯一标识，如"C001"
 *   name        - 社团名称，如"编程爱好者协会"
 *   leader      - 负责人姓名（通常也是某学生）
 *   location    - 办公/活动地点，如"主楼301室"
 *   foundDate   - 成立时间，格式 "YYYY-MM-DD"
 *   description - 社团简介/描述信息
 *   next        - 链表指针
 */
typedef struct Club {
    char clubId[MAX_ID];            /* 社团编号（唯一标识） */
    char name[MAX_NAME];            /* 社团名称 */
    char leader[MAX_NAME];          /* 负责人 */
    char location[MAX_LOCATION];    /* 办公地点 */
    char foundDate[MAX_DATE];       /* 成立时间 */
    char description[MAX_DESC];     /* 社团描述 */
    struct Club *next;              /* 链表后继指针 */
} Club;


/*
 * 【成员登记结构体】
 *
 * 这是学生与社团之间的关联表（桥接表），实现了多对多关系：
 *   - 一名学生可以加入多个社团
 *   - 一个社团可以拥有多名成员
 *   - 同一 (studentId, clubId) 组合不可重复
 *
 * 字段说明：
 *   studentId - 关联学生的学号（外键，引用 Student.id）
 *   clubId    - 关联社团的编号（外键，引用 Club.clubId）
 *   joinDate  - 加入时间，格式 "YYYY-MM-DD"
 *   position  - 在该社团中的职务，如"社员"、"部长"、"社长"
 *   note      - 备注信息
 *   next      - 链表指针
 */
typedef struct Member {
    char studentId[MAX_ID];         /* 学生学号（外键） */
    char clubId[MAX_ID];            /* 社团编号（外键） */
    char joinDate[MAX_DATE];        /* 加入时间 */
    char position[MAX_POSITION];    /* 职务 */
    char note[MAX_NOTE];            /* 备注 */
    struct Member *next;            /* 链表后继指针 */
} Member;


/* ═══════════════════════════════════════════════════════════════════════════════
 *
 *  全局链表头指针
 *
 *  三个头指针分别管理三条独立的单向链表。
 *  初始化为 NULL，表示链表为空。
 *
 *  设计说明：
 *    使用全局变量是因为本系统为单线程命令行程序，
 *    全局头指针便于所有函数直接访问，简化了参数传递。
 *    在大型工程中应考虑封装为结构体或使用文件作用域。
 *
 * ═══════════════════════════════════════════════════════════════════════════════ */

Student *studentHead = NULL;    /* 学生链表头指针 */
Club    *clubHead    = NULL;    /* 社团链表头指针 */
Member  *memberHead  = NULL;    /* 成员登记链表头指针 */


/* ═══════════════════════════════════════════════════════════════════════════════
 *
 *  工具函数（Utility Functions）
 *
 *  提供通用的辅助功能，如输入处理、字符串检测等。
 *  所有工具函数声明为 static，限制在本编译单元内可见。
 *
 * ═══════════════════════════════════════════════════════════════════════════════ */

/*
 * clearInputBuffer - 清除标准输入缓冲区中的残留字符
 *
 * 功能：读取并丢弃输入缓冲区中直到换行符或 EOF 的所有字符。
 *
 * 使用场景：
 *   在 scanf() 读取数值型数据后，缓冲区会残留换行符('\n')，
 *   如果不清除，后续的 fgets()/readLine() 会直接读到这个换行符
 *   而跳过用户输入。这是 C 语言混合使用 scanf 和 fgets 时的经典陷阱。
 *
 * 实现原理：
 *   逐字符读取直到遇到 '\n'（行末）或 EOF（流结束）。
 */
static void clearInputBuffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}


/*
 * readLine - 安全读取一行用户输入
 *
 * 功能：从标准输入读取一行文本，自动去除末尾的换行符。
 *
 * 参数：
 *   buf  - 目标缓冲区指针，用于存储读取的字符串
 *   size - 缓冲区大小（含 '\0' 终止符空间）
 *
 * 处理逻辑：
 *   1. 使用 fgets() 安全读取（避免 gets() 的缓冲区溢出风险）
 *   2. 若读取成功且末尾为 '\n'，将其替换为 '\0'（去除换行）
 *   3. 若读取的字符串长度等于 size-1（说明输入超长），
 *      调用 clearInputBuffer() 清除剩余字符，防止污染后续输入
 *
 * 安全性：
 *   相比 gets()，fgets() 限定了最大读取长度，是推荐的安全输入方式。
 */
static void readLine(char *buf, int size)
{
    if (fgets(buf, size, stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';
        } else {
            clearInputBuffer();
        }
    }
}


/*
 * printSeparator - 打印分隔线
 *
 * 功能：在控制台输出一条 60 字符的横线，用于视觉分隔不同信息段。
 * 纯粹的界面美化函数。
 */
static void printSeparator(void)
{
    printf("------------------------------------------------------------\n");
}


/*
 * isEmpty - 检测字符串是否为空或仅含空白字符
 *
 * 参数：
 *   str - 待检测的字符串指针
 *
 * 返回值：
 *   1 - 字符串为空（NULL）或仅包含空白字符（空格、制表符、换行等）
 *   0 - 字符串包含至少一个非空白字符
 *
 * 用途：
 *   在用户输入验证中广泛使用，判断用户是否跳过了必填字段。
 *   使用 isspace() 检测所有空白字符（包括 ' '、'\t'、'\n'、'\r' 等），
 *   比仅检查首字符或长度更加健壮。
 *
 * 注意：
 *   isspace() 的参数需要强制转换为 unsigned char，
 *   避免 char 为有符号类型时传入负值导致未定义行为。
 */
static int isEmpty(const char *str)
{
    if (str == NULL) return 1;
    while (*str) {
        if (!isspace((unsigned char)*str)) return 0;
        str++;
    }
    return 1;
}


/* ═══════════════════════════════════════════════════════════════════════════════
 *
 *  学生管理模块
 *
 *  提供学生信息的完整 CRUD（增删改查）操作：
 *    - createStudent()   : 创建学生节点（工厂方法）
 *    - findStudentById() : 按学号查找（精确匹配）
 *    - addStudentToList(): 尾插法加入链表
 *    - addStudent()      : 交互式添加新学生
 *    - listStudents()    : 浏览所有学生
 *    - searchStudent()   : 按学号或姓名查询
 *    - modifyStudent()   : 修改学生信息
 *    - deleteStudent()   : 删除学生信息
 *
 * ═══════════════════════════════════════════════════════════════════════════════ */

/*
 * createStudent - 创建新的学生节点（工厂方法模式）
 *
 * 功能：在堆上分配一个 Student 结构体，填入给定参数值，返回节点指针。
 *
 * 参数：
 *   name    - 学生姓名，最大长度 MAX_NAME-1
 *   id      - 学号，最大长度 MAX_ID-1
 *   age     - 年龄，取值范围 (0, 150]
 *   gender  - 性别，"男"或"女"
 *   college - 学院名称
 *   major   - 专业名称
 *   grade   - 年级，如"2024级"
 *
 * 返回值：
 *   成功 - 新创建的 Student 节点指针
 *   失败 - NULL（内存分配失败时）
 *
 * 实现细节：
 *   1. 使用 malloc() 分配内存
 *   2. 使用 memset() 将整个结构体清零，确保所有未赋值字段为 '\0'
 *      （防御性编程，避免未初始化内存导致的随机数据）
 *   3. 使用 strncpy() 安全复制字符串，限制最大长度为 MAX_xxx - 1
 *      以保证 '\0' 终止符有空间存放
 *   4. next 指针设为 NULL，由调用方决定如何链接
 *
 * 为什么用工厂方法：
 *   将节点创建逻辑封装为独立函数，避免在多个调用点重复
 *   malloc+memset+strncpy 的样板代码，也便于统一错误处理。
 */
static Student* createStudent(const char *name, const char *id,
                               int age, const char *gender,
                               const char *college, const char *major,
                               const char *grade)
{
    Student *s = (Student*)malloc(sizeof(Student));
    if (s == NULL) {
        printf("错误：内存分配失败！\n");
        return NULL;
    }
    memset(s, 0, sizeof(Student));
    strncpy(s->name, name, MAX_NAME - 1);
    strncpy(s->id, id, MAX_ID - 1);
    s->age = age;
    strncpy(s->gender, gender, 9);
    strncpy(s->college, college, MAX_COLLEGE - 1);
    strncpy(s->major, major, MAX_MAJOR - 1);
    strncpy(s->grade, grade, MAX_GRADE - 1);
    s->next = NULL;
    return s;
}


/*
 * findStudentById - 根据学号查找学生
 *
 * 功能：遍历学生链表，查找学号与给定 id 匹配的节点。
 *
 * 参数：
 *   id - 要查找的学号字符串
 *
 * 返回值：
 *   找到 - 对应的 Student 节点指针
 *   未找到 - NULL
 *
 * 算法：线性查找（顺序遍历）
 *   时间复杂度：O(n)，n 为学生总数
 *   空间复杂度：O(1)
 *
 * 说明：
 *   学号是学生的唯一标识，因此最多返回一个匹配节点。
 *   使用 strcmp() 进行精确字符串匹配。
 */
static Student* findStudentById(const char *id)
{
    Student *p = studentHead;
    while (p != NULL) {
        if (strcmp(p->id, id) == 0)
            return p;
        p = p->next;
    }
    return NULL;
}


/*
 * addStudentToList - 将学生节点添加到链表尾部（尾插法）
 *
 * 功能：将给定的 Student 节点链接到学生链表的末尾。
 *
 * 参数：
 *   s - 要添加的学生节点指针
 *
 * 为什么使用尾插法而非头插法：
 *   尾插法保持了数据的插入顺序，即先添加的学生排在前面。
 *   这在浏览列表时更符合用户的直觉（按添加时间顺序显示）。
 *   头插法虽然 O(1) 但会逆序显示，对用户不友好。
 *
 * 时间复杂度：O(n)，需要遍历到链表末尾
 */
static void addStudentToList(Student *s)
{
    if (s == NULL) return;
    if (studentHead == NULL) {
        studentHead = s;
    } else {
        Student *p = studentHead;
        while (p->next != NULL)
            p = p->next;
        p->next = s;
    }
}


/*
 * addStudent - 交互式添加新学生
 *
 * 功能：通过命令行交互引导用户输入学生信息，
 *       完成输入验证后创建节点并加入链表。
 *
 * 输入验证策略（逐字段校验）：
 *   1. 学号：不能为空，不能与已有学号重复（唯一性约束）
 *   2. 姓名：不能为空
 *   3. 年龄：必须为合法正整数，范围 (0, 150]
 *   4. 性别：不能为空
 *   5. 学院、专业、年级：不能为空
 *
 * 设计决策：
 *   采用"先验证全部字段，再统一创建"的模式，
 *   任何一个字段验证失败都会终止整个操作，
 *   避免创建不完整的数据节点。
 */
static void addStudent(void)
{
    char name[MAX_NAME], id[MAX_ID], gender[10];
    char college[MAX_COLLEGE], major[MAX_MAJOR], grade[MAX_GRADE];
    int age;

    printSeparator();
    printf("【添加学生信息】\n");
    printSeparator();

    /*--- 步骤1：读取并验证学号（唯一性检查）---*/
    printf("请输入学号：");
    readLine(id, MAX_ID);
    if (isEmpty(id)) {
        printf("错误：学号不能为空！\n");
        return;
    }
    if (findStudentById(id) != NULL) {
        printf("错误：学号 %s 已存在！\n", id);
        return;
    }

    /*--- 步骤2：读取并验证姓名 ---*/
    printf("请输入姓名：");
    readLine(name, MAX_NAME);
    if (isEmpty(name)) {
        printf("错误：姓名不能为空！\n");
        return;
    }

    /*--- 步骤3：读取并验证年龄（数值范围校验）---*/
    printf("请输入年龄：");
    if (scanf("%d", &age) != 1 || age <= 0 || age > 150) {
        printf("错误：年龄输入无效！\n");
        clearInputBuffer();
        return;
    }
    clearInputBuffer();

    /*--- 步骤4：读取并验证性别 ---*/
    printf("请输入性别（男/女）：");
    readLine(gender, 10);
    if (isEmpty(gender)) {
        printf("错误：性别不能为空！\n");
        return;
    }

    /*--- 步骤5：读取学院、专业、年级 ---*/
    printf("请输入学院：");
    readLine(college, MAX_COLLEGE);
    if (isEmpty(college)) {
        printf("错误：学院不能为空！\n");
        return;
    }

    printf("请输入专业：");
    readLine(major, MAX_MAJOR);
    if (isEmpty(major)) {
        printf("错误：专业不能为空！\n");
        return;
    }

    printf("请输入年级：");
    readLine(grade, MAX_GRADE);
    if (isEmpty(grade)) {
        printf("错误：年级不能为空！\n");
        return;
    }

    /*--- 步骤6：创建节点并加入链表 ---*/
    Student *s = createStudent(name, id, age, gender, college, major, grade);
    if (s != NULL) {
        addStudentToList(s);
        printf("学生 %s（%s）添加成功！\n", name, id);
    }
}


/*
 * listStudents - 浏览所有学生信息
 *
 * 功能：以表格形式打印学生链表中所有节点的信息。
 *
 * 显示格式：
 *   学号 | 姓名 | 年龄 | 性别 | 学院 | 专业 | 年级
 *   使用 printf 的 %-Ns 格式实现左对齐定宽列输出。
 *
 * 遍历方式：
 *   从 studentHead 开始，沿 next 指针逐个访问直到 NULL。
 *   同时统计记录总数并在末尾显示。
 */
static void listStudents(void)
{
    printSeparator();
    printf("【学生信息列表】\n");
    printSeparator();

    if (studentHead == NULL) {
        printf("暂无学生信息。\n");
        return;
    }

    /*--- 表头 ---*/
    printf("%-14s %-10s %-4s %-4s %-20s %-20s %-8s\n",
           "学号", "姓名", "年龄", "性别", "学院", "专业", "年级");
    printSeparator();

    /*--- 遍历链表，逐行输出 ---*/
    Student *p = studentHead;
    int count = 0;
    while (p != NULL) {
        printf("%-14s %-10s %-4d %-4s %-20s %-20s %-8s\n",
               p->id, p->name, p->age, p->gender,
               p->college, p->major, p->grade);
        p = p->next;
        count++;
    }
    printSeparator();
    printf("共 %d 条记录。\n", count);
}


/*
 * searchStudent - 查询学生信息（支持模糊匹配）
 *
 * 功能：根据用户输入的关键字（学号或姓名）查找匹配的学生。
 *
 * 匹配策略：
 *   支持两种精确匹配：学号完全匹配 或 姓名完全匹配。
 *   遍历整个链表，可能返回多条记录（如同名学生）。
 *
 * 参数：无（通过标准输入获取查询关键字）
 *
 * 输出：打印所有匹配学生的详细信息，最后显示匹配总数。
 */
static void searchStudent(void)
{
    char keyword[MAX_NAME];
    printSeparator();
    printf("【查询学生信息】\n");
    printSeparator();
    printf("请输入学号或姓名进行查询：");
    readLine(keyword, MAX_NAME);

    if (isEmpty(keyword)) {
        printf("错误：查询关键字不能为空！\n");
        return;
    }

    /*--- 遍历链表，逐节点匹配 ---*/
    Student *p = studentHead;
    int found = 0;
    while (p != NULL) {
        if (strcmp(p->id, keyword) == 0 ||
            strcmp(p->name, keyword) == 0) {
            printSeparator();
            printf("学号：%s\n", p->id);
            printf("姓名：%s\n", p->name);
            printf("年龄：%d\n", p->age);
            printf("性别：%s\n", p->gender);
            printf("学院：%s\n", p->college);
            printf("专业：%s\n", p->major);
            printf("年级：%s\n", p->grade);
            found++;
        }
        p = p->next;
    }

    if (found == 0) {
        printf("未找到与 \"%s\" 匹配的学生信息。\n", keyword);
    } else {
        printSeparator();
        printf("共找到 %d 条匹配记录。\n", found);
    }
}


/*
 * modifyStudent - 修改学生信息
 *
 * 功能：根据学号定位学生节点，允许用户逐字段修改信息。
 *
 * 交互设计（"回车跳过"模式）：
 *   显示当前值后，用户可直接按回车保留原值，
 *   或输入新值进行修改。这种模式在数据库管理工具中很常见，
 *   减少了用户的输入负担。
 *
 * 特殊处理：
 *   年龄字段使用"输入0保持不变"的策略（因为年龄为数值型，
 *   无法用回车表示跳过，需要 scanf 读取一个有效整数）。
 *
 * 注意：学号不可修改（作为唯一标识和外键引用）。
 */
static void modifyStudent(void)
{
    char id[MAX_ID];
    printSeparator();
    printf("【修改学生信息】\n");
    printSeparator();
    printf("请输入要修改的学生学号：");
    readLine(id, MAX_ID);

    Student *s = findStudentById(id);
    if (s == NULL) {
        printf("错误：未找到学号为 %s 的学生！\n", id);
        return;
    }

    /*--- 显示当前信息供用户参考 ---*/
    printf("当前信息：\n");
    printf("  姓名：%s\n", s->name);
    printf("  年龄：%d\n", s->age);
    printf("  性别：%s\n", s->gender);
    printf("  学院：%s\n", s->college);
    printf("  专业：%s\n", s->major);
    printf("  年级：%s\n", s->grade);
    printSeparator();

    /*--- 逐字段修改（回车跳过 = 保持原值）---*/
    char buf[MAX_NAME];
    int age;

    printf("请输入新姓名（直接回车保持不变）：");
    readLine(buf, MAX_NAME);
    if (!isEmpty(buf)) strncpy(s->name, buf, MAX_NAME - 1);

    printf("请输入新年龄（输入0保持不变）：");
    if (scanf("%d", &age) == 1) {
        clearInputBuffer();
        if (age > 0 && age <= 150) s->age = age;
    } else {
        clearInputBuffer();
    }

    printf("请输入新性别（直接回车保持不变）：");
    readLine(buf, 10);
    if (!isEmpty(buf)) strncpy(s->gender, buf, 9);

    printf("请输入新学院（直接回车保持不变）：");
    readLine(buf, MAX_COLLEGE);
    if (!isEmpty(buf)) strncpy(s->college, buf, MAX_COLLEGE - 1);

    printf("请输入新专业（直接回车保持不变）：");
    readLine(buf, MAX_MAJOR);
    if (!isEmpty(buf)) strncpy(s->major, buf, MAX_MAJOR - 1);

    printf("请输入新年级（直接回车保持不变）：");
    readLine(buf, MAX_GRADE);
    if (!isEmpty(buf)) strncpy(s->grade, buf, MAX_GRADE - 1);

    printf("学生 %s 的信息修改成功！\n", s->name);
}


/*
 * deleteStudent - 删除学生信息
 *
 * 功能：根据学号定位学生节点，确认后从链表中移除并释放内存。
 *
 * 链表删除算法（经典双指针法）：
 *   使用 prev（前驱指针）和 p（当前指针）两个指针同步遍历：
 *   - 若 p 指向要删除的节点：
 *     - 若 prev == NULL（删除头节点）：studentHead = p->next
 *     - 否则（删除中间/尾节点）：prev->next = p->next
 *   - 最后 free(p) 释放节点内存
 *
 * 安全设计：
 *   删除前要求用户确认（y/n），防止误操作。
 *
 * 注意：删除学生时不会自动清理 Member 链表中该学生的关联记录。
 * 在实际生产系统中，应实现级联删除或引用完整性检查。
 * 作为课程设计，此简化处理已满足基本要求。
 */
static void deleteStudent(void)
{
    char id[MAX_ID];
    printSeparator();
    printf("【删除学生信息】\n");
    printSeparator();
    printf("请输入要删除的学生学号：");
    readLine(id, MAX_ID);

    Student *p = studentHead;
    Student *prev = NULL;

    while (p != NULL) {
        if (strcmp(p->id, id) == 0) {
            printf("确认删除学生 %s（%s）？(y/n)：", p->name, p->id);
            char confirm[10];
            readLine(confirm, 10);
            if (confirm[0] == 'y' || confirm[0] == 'Y') {
                if (prev == NULL)
                    studentHead = p->next;
                else
                    prev->next = p->next;
                printf("学生 %s 已删除。\n", p->name);
                free(p);
            } else {
                printf("取消删除操作。\n");
            }
            return;
        }
        prev = p;
        p = p->next;
    }
    printf("未找到学号为 %s 的学生。\n", id);
}


/* ═══════════════════════════════════════════════════════════════════════════════
 *
 *  社团管理模块
 *
 *  提供社团信息的完整 CRUD 操作，结构与学生管理模块对称：
 *    - createClub()   : 创建社团节点（工厂方法）
 *    - findClubById() : 按编号查找
 *    - addClubToList(): 尾插法加入链表
 *    - addClub()      : 交互式添加新社团
 *    - listClubs()    : 浏览所有社团
 *    - searchClub()   : 按编号或名称查询
 *    - modifyClub()   : 修改社团信息
 *    - deleteClub()   : 删除社团信息
 *
 * ═══════════════════════════════════════════════════════════════════════════════ */

/*
 * createClub - 创建新的社团节点（工厂方法）
 *
 * 功能：在堆上分配一个 Club 结构体并填入参数值。
 *
 * 参数：
 *   clubId      - 社团编号（唯一标识），如"C001"
 *   name        - 社团名称
 *   leader      - 负责人姓名
 *   location    - 办公地点
 *   foundDate   - 成立时间，格式 "YYYY-MM-DD"
 *   description - 社团描述/简介
 *
 * 返回值：
 *   成功 - 新的 Club 节点指针；失败 - NULL
 *
 * 实现细节同 createStudent()：malloc + memset 清零 + strncpy 安全复制。
 */
static Club* createClub(const char *clubId, const char *name,
                         const char *leader, const char *location,
                         const char *foundDate, const char *description)
{
    Club *c = (Club*)malloc(sizeof(Club));
    if (c == NULL) {
        printf("错误：内存分配失败！\n");
        return NULL;
    }
    memset(c, 0, sizeof(Club));
    strncpy(c->clubId, clubId, MAX_ID - 1);
    strncpy(c->name, name, MAX_NAME - 1);
    strncpy(c->leader, leader, MAX_NAME - 1);
    strncpy(c->location, location, MAX_LOCATION - 1);
    strncpy(c->foundDate, foundDate, MAX_DATE - 1);
    strncpy(c->description, description, MAX_DESC - 1);
    c->next = NULL;
    return c;
}


/*
 * findClubById - 根据社团编号查找社团
 *
 * 功能：遍历社团链表，查找编号匹配的节点。
 * 算法：线性查找，时间复杂度 O(n)。
 *
 * 返回值：找到返回 Club 指针，未找到返回 NULL。
 */
static Club* findClubById(const char *clubId)
{
    Club *p = clubHead;
    while (p != NULL) {
        if (strcmp(p->clubId, clubId) == 0)
            return p;
        p = p->next;
    }
    return NULL;
}


/*
 * addClubToList - 将社团节点添加到链表尾部（尾插法）
 *
 * 功能与 addStudentToList() 一致，保持数据的插入顺序。
 */
static void addClubToList(Club *c)
{
    if (c == NULL) return;
    if (clubHead == NULL) {
        clubHead = c;
    } else {
        Club *p = clubHead;
        while (p->next != NULL)
            p = p->next;
        p->next = c;
    }
}


/*
 * addClub - 交互式添加新社团
 *
 * 功能：引导用户输入社团信息，完成验证后创建节点。
 *
 * 验证规则：
 *   - 社团编号：不能为空，不能重复
 *   - 社团名称：不能为空
 *   - 其他字段（负责人、地点、时间、描述）：允许为空
 */
static void addClub(void)
{
    char clubId[MAX_ID], name[MAX_NAME], leader[MAX_NAME];
    char location[MAX_LOCATION], foundDate[MAX_DATE], description[MAX_DESC];

    printSeparator();
    printf("【添加社团信息】\n");
    printSeparator();

    printf("请输入社团编号：");
    readLine(clubId, MAX_ID);
    if (isEmpty(clubId)) {
        printf("错误：社团编号不能为空！\n");
        return;
    }
    if (findClubById(clubId) != NULL) {
        printf("错误：社团编号 %s 已存在！\n", clubId);
        return;
    }

    printf("请输入社团名称：");
    readLine(name, MAX_NAME);
    if (isEmpty(name)) {
        printf("错误：社团名称不能为空！\n");
        return;
    }

    printf("请输入负责人：");
    readLine(leader, MAX_NAME);

    printf("请输入办公地点：");
    readLine(location, MAX_LOCATION);

    printf("请输入成立时间（如2020-09-01）：");
    readLine(foundDate, MAX_DATE);

    printf("请输入社团描述：");
    readLine(description, MAX_DESC);

    Club *c = createClub(clubId, name, leader, location, foundDate, description);
    if (c != NULL) {
        addClubToList(c);
        printf("社团 %s（%s）添加成功！\n", name, clubId);
    }
}


/*
 * listClubs - 浏览所有社团信息
 *
 * 功能：以表格形式显示所有社团的编号、名称、负责人、地点和成立时间。
 * 遍历方式：从 clubHead 开始的单向链表遍历。
 */
static void listClubs(void)
{
    printSeparator();
    printf("【社团信息列表】\n");
    printSeparator();

    if (clubHead == NULL) {
        printf("暂无社团信息。\n");
        return;
    }

    printf("%-10s %-16s %-10s %-16s %-12s\n",
           "编号", "名称", "负责人", "办公地点", "成立时间");
    printSeparator();

    Club *p = clubHead;
    int count = 0;
    while (p != NULL) {
        printf("%-10s %-16s %-10s %-16s %-12s\n",
               p->clubId, p->name, p->leader, p->location, p->foundDate);
        p = p->next;
        count++;
    }
    printSeparator();
    printf("共 %d 条记录。\n", count);
}


/*
 * searchClub - 查询社团信息
 *
 * 功能：根据编号或名称查找社团，显示完整信息（含描述）。
 * 匹配策略：精确匹配编号或名称，可能返回多条结果。
 */
static void searchClub(void)
{
    char keyword[MAX_NAME];
    printSeparator();
    printf("【查询社团信息】\n");
    printSeparator();
    printf("请输入社团编号或名称进行查询：");
    readLine(keyword, MAX_NAME);

    if (isEmpty(keyword)) {
        printf("错误：查询关键字不能为空！\n");
        return;
    }

    Club *p = clubHead;
    int found = 0;
    while (p != NULL) {
        if (strcmp(p->clubId, keyword) == 0 ||
            strcmp(p->name, keyword) == 0) {
            printSeparator();
            printf("社团编号：%s\n", p->clubId);
            printf("社团名称：%s\n", p->name);
            printf("负 责 人：%s\n", p->leader);
            printf("办公地点：%s\n", p->location);
            printf("成立时间：%s\n", p->foundDate);
            printf("社团描述：%s\n", p->description);
            found++;
        }
        p = p->next;
    }

    if (found == 0) {
        printf("未找到与 \"%s\" 匹配的社团信息。\n", keyword);
    } else {
        printSeparator();
        printf("共找到 %d 条匹配记录。\n", found);
    }
}


/*
 * modifyClub - 修改社团信息
 *
 * 功能：根据编号定位社团节点，采用"回车跳过"模式逐字段修改。
 *
 * 可修改字段：名称、负责人、办公地点、成立时间、描述。
 * 不可修改：社团编号（作为唯一标识）。
 */
static void modifyClub(void)
{
    char clubId[MAX_ID];
    printSeparator();
    printf("【修改社团信息】\n");
    printSeparator();
    printf("请输入要修改的社团编号：");
    readLine(clubId, MAX_ID);

    Club *c = findClubById(clubId);
    if (c == NULL) {
        printf("错误：未找到编号为 %s 的社团！\n", clubId);
        return;
    }

    printf("当前信息：\n");
    printf("  名称：%s\n", c->name);
    printf("  负责人：%s\n", c->leader);
    printf("  办公地点：%s\n", c->location);
    printf("  成立时间：%s\n", c->foundDate);
    printf("  描述：%s\n", c->description);
    printSeparator();

    char buf[MAX_DESC];

    printf("请输入新名称（直接回车保持不变）：");
    readLine(buf, MAX_NAME);
    if (!isEmpty(buf)) strncpy(c->name, buf, MAX_NAME - 1);

    printf("请输入新负责人（直接回车保持不变）：");
    readLine(buf, MAX_NAME);
    if (!isEmpty(buf)) strncpy(c->leader, buf, MAX_NAME - 1);

    printf("请输入新办公地点（直接回车保持不变）：");
    readLine(buf, MAX_LOCATION);
    if (!isEmpty(buf)) strncpy(c->location, buf, MAX_LOCATION - 1);

    printf("请输入新成立时间（直接回车保持不变）：");
    readLine(buf, MAX_DATE);
    if (!isEmpty(buf)) strncpy(c->foundDate, buf, MAX_DATE - 1);

    printf("请输入新描述（直接回车保持不变）：");
    readLine(buf, MAX_DESC);
    if (!isEmpty(buf)) strncpy(c->description, buf, MAX_DESC - 1);

    printf("社团 %s 的信息修改成功！\n", c->name);
}


/*
 * deleteClub - 删除社团信息
 *
 * 功能：根据编号定位社团节点，确认后从链表中移除并释放内存。
 *
 * 算法：双指针遍历删除法，同 deleteStudent()。
 *
 * 注意：删除社团时不会自动清理 Member 链表中的关联记录。
 * 生产环境中应实现级联删除。
 */
static void deleteClub(void)
{
    char clubId[MAX_ID];
    printSeparator();
    printf("【删除社团信息】\n");
    printSeparator();
    printf("请输入要删除的社团编号：");
    readLine(clubId, MAX_ID);

    Club *p = clubHead;
    Club *prev = NULL;

    while (p != NULL) {
        if (strcmp(p->clubId, clubId) == 0) {
            printf("确认删除社团 %s（%s）？(y/n)：", p->name, p->clubId);
            char confirm[10];
            readLine(confirm, 10);
            if (confirm[0] == 'y' || confirm[0] == 'Y') {
                if (prev == NULL)
                    clubHead = p->next;
                else
                    prev->next = p->next;
                printf("社团 %s 已删除。\n", p->name);
                free(p);
            } else {
                printf("取消删除操作。\n");
            }
            return;
        }
        prev = p;
        p = p->next;
    }
    printf("未找到编号为 %s 的社团。\n", clubId);
}


/* ═══════════════════════════════════════════════════════════════════════════════
 *
 *  成员登记管理模块
 *
 *  管理学生与社团之间的多对多关联关系。核心功能：
 *    - createMember()          : 创建成员登记节点
 *    - findMember()            : 按联合主键查找（学号+社团编号）
 *    - addMemberToList()       : 尾插法加入链表
 *    - joinClub()              : 学生加入社团（创建关联）
 *    - leaveClub()             : 学生退出社团（删除关联）
 *    - assignPosition()        : 安排/修改职务
 *    - listMembers()           : 浏览所有成员登记
 *    - searchMemberByStudent() : 查询某学生加入的所有社团
 *    - searchMemberByClub()    : 查询某社团的所有成员
 *
 * ═══════════════════════════════════════════════════════════════════════════════ */

/*
 * createMember - 创建新的成员登记节点（工厂方法）
 *
 * 功能：在堆上分配 Member 结构体并填入参数值。
 *
 * 参数：
 *   studentId - 学生学号（外键，引用 Student.id）
 *   clubId    - 社团编号（外键，引用 Club.clubId）
 *   joinDate  - 加入时间，格式 "YYYY-MM-DD"
 *   position  - 职务，如"社员"、"部长"、"社长"
 *   note      - 备注信息
 *
 * 返回值：成功返回 Member 指针，失败返回 NULL。
 */
static Member* createMember(const char *studentId, const char *clubId,
                             const char *joinDate, const char *position,
                             const char *note)
{
    Member *m = (Member*)malloc(sizeof(Member));
    if (m == NULL) {
        printf("错误：内存分配失败！\n");
        return NULL;
    }
    memset(m, 0, sizeof(Member));
    strncpy(m->studentId, studentId, MAX_ID - 1);
    strncpy(m->clubId, clubId, MAX_ID - 1);
    strncpy(m->joinDate, joinDate, MAX_DATE - 1);
    strncpy(m->position, position, MAX_POSITION - 1);
    strncpy(m->note, note, MAX_NOTE - 1);
    m->next = NULL;
    return m;
}


/*
 * findMember - 根据联合主键查找成员登记记录
 *
 * 功能：遍历成员登记链表，查找 (studentId, clubId) 完全匹配的节点。
 *
 * 参数：
 *   studentId - 学生学号
 *   clubId    - 社团编号
 *
 * 返回值：找到返回 Member 指针，未找到返回 NULL。
 *
 * 说明：
 *   (studentId, clubId) 是联合主键，保证同一学生不会重复加入同一社团。
 *   两个条件必须同时满足（AND 关系）。
 *
 * 时间复杂度：O(n)，n 为成员登记总数
 */
static Member* findMember(const char *studentId, const char *clubId)
{
    Member *p = memberHead;
    while (p != NULL) {
        if (strcmp(p->studentId, studentId) == 0 &&
            strcmp(p->clubId, clubId) == 0)
            return p;
        p = p->next;
    }
    return NULL;
}


/*
 * addMemberToList - 将成员登记节点添加到链表尾部（尾插法）
 *
 * 功能与 addStudentToList() / addClubToList() 一致。
 */
static void addMemberToList(Member *m)
{
    if (m == NULL) return;
    if (memberHead == NULL) {
        memberHead = m;
    } else {
        Member *p = memberHead;
        while (p->next != NULL)
            p = p->next;
        p->next = m;
    }
}


/*
 * joinClub - 学生加入社团
 *
 * 功能：创建一条新的成员登记记录，建立学生与社团的关联关系。
 *
 * 交互流程：
 *   1. 输入学号 → 验证学生存在
 *   2. 输入社团编号 → 验证社团存在
 *   3. 检查是否已存在该关联（防止重复加入）
 *   4. 输入加入时间、职务、备注
 *   5. 创建节点并加入链表
 *
 * 职务默认值：若用户未输入职务，默认设为"社员"。
 *
 * 设计要点：
 *   前置验证确保了数据引用完整性——
 *   Member 记录中的 studentId 和 clubId 必须在对应的
 *   Student 和 Club 表中真实存在。
 */
static void joinClub(void)
{
    char studentId[MAX_ID], clubId[MAX_ID];
    char joinDate[MAX_DATE], position[MAX_POSITION], note[MAX_NOTE];

    printSeparator();
    printf("【加入社团】\n");
    printSeparator();

    printf("请输入学生学号：");
    readLine(studentId, MAX_ID);
    if (findStudentById(studentId) == NULL) {
        printf("错误：未找到学号为 %s 的学生！\n", studentId);
        return;
    }

    printf("请输入社团编号：");
    readLine(clubId, MAX_ID);
    if (findClubById(clubId) == NULL) {
        printf("错误：未找到编号为 %s 的社团！\n", clubId);
        return;
    }

    if (findMember(studentId, clubId) != NULL) {
        printf("错误：该学生已是该社团成员！\n");
        return;
    }

    printf("请输入加入时间（如2024-09-01）：");
    readLine(joinDate, MAX_DATE);

    printf("请输入职务（如社员、部长等，直接回车默认为社员）：");
    readLine(position, MAX_POSITION);
    if (isEmpty(position)) strncpy(position, "社员", MAX_POSITION - 1);

    printf("请输入备注（可选，直接回车跳过）：");
    readLine(note, MAX_NOTE);

    Member *m = createMember(studentId, clubId, joinDate, position, note);
    if (m != NULL) {
        addMemberToList(m);
        Student *s = findStudentById(studentId);
        Club *c = findClubById(clubId);
        printf("学生 %s 已成功加入社团 %s！\n",
               s ? s->name : studentId, c ? c->name : clubId);
    }
}


/*
 * leaveClub - 学生退出社团
 *
 * 功能：根据学号和社团编号定位成员登记记录，确认后删除。
 *
 * 算法：双指针遍历删除法，同 deleteStudent() / deleteClub()。
 *
 * 删除前显示关联的学生姓名和社团名称（通过二次查找），
 * 使确认提示更加人性化。
 */
static void leaveClub(void)
{
    char studentId[MAX_ID], clubId[MAX_ID];

    printSeparator();
    printf("【退出社团】\n");
    printSeparator();

    printf("请输入学生学号：");
    readLine(studentId, MAX_ID);
    printf("请输入社团编号：");
    readLine(clubId, MAX_ID);

    Member *p = memberHead;
    Member *prev = NULL;

    while (p != NULL) {
        if (strcmp(p->studentId, studentId) == 0 &&
            strcmp(p->clubId, clubId) == 0) {
            Student *s = findStudentById(studentId);
            Club *c = findClubById(clubId);
            printf("确认学生 %s 退出社团 %s？(y/n)：",
                   s ? s->name : studentId, c ? c->name : clubId);
            char confirm[10];
            readLine(confirm, 10);
            if (confirm[0] == 'y' || confirm[0] == 'Y') {
                if (prev == NULL)
                    memberHead = p->next;
                else
                    prev->next = p->next;
                free(p);
                printf("操作成功，已退出社团。\n");
            } else {
                printf("取消退出操作。\n");
            }
            return;
        }
        prev = p;
        p = p->next;
    }
    printf("未找到该成员登记记录。\n");
}


/*
 * assignPosition - 安排或修改成员职务
 *
 * 功能：定位特定的成员登记记录，修改其职务字段。
 *
 * 交互流程：
 *   1. 输入学号和社团编号定位记录
 *   2. 显示当前职务
 *   3. 输入新职务（不能为空）
 *   4. 更新节点数据
 *
 * 典型使用场景：
 *   社团换届时，将某成员的职务从"社员"提升为"部长"或"社长"。
 */
static void assignPosition(void)
{
    char studentId[MAX_ID], clubId[MAX_ID];

    printSeparator();
    printf("【安排职务】\n");
    printSeparator();

    printf("请输入学生学号：");
    readLine(studentId, MAX_ID);
    printf("请输入社团编号：");
    readLine(clubId, MAX_ID);

    Member *m = findMember(studentId, clubId);
    if (m == NULL) {
        printf("错误：未找到该成员登记记录！\n");
        return;
    }

    Student *s = findStudentById(studentId);
    Club *c = findClubById(clubId);
    printf("当前职务：%s\n", m->position);
    printf("请输入新职务：");
    char newPosition[MAX_POSITION];
    readLine(newPosition, MAX_POSITION);
    if (isEmpty(newPosition)) {
        printf("错误：职务不能为空！\n");
        return;
    }
    strncpy(m->position, newPosition, MAX_POSITION - 1);
    printf("学生 %s 在社团 %s 的职务已更新为：%s\n",
           s ? s->name : studentId, c ? c->name : clubId, m->position);
}


/*
 * listMembers - 浏览所有成员登记信息
 *
 * 功能：以表格形式显示所有成员登记记录。
 *
 * 特点：显示时会通过二次查找将 studentId 和 clubId
 *       转换为对应的学生姓名和社团名称，提升可读性。
 *       若关联的学生或社团已被删除，显示"未知"。
 *
 * 性能说明：
 *   每条记录需要 2 次链表查找（Student + Club），
 *   总时间复杂度为 O(m * (n1 + n2))，
 *   其中 m 为成员登记数，n1 为学生数，n2 为社团数。
 *   对于课程设计规模（百条级别），性能完全足够。
 */
static void listMembers(void)
{
    printSeparator();
    printf("【成员登记信息列表】\n");
    printSeparator();

    if (memberHead == NULL) {
        printf("暂无成员登记信息。\n");
        return;
    }

    printf("%-14s %-16s %-16s %-12s %-12s\n",
           "学号", "学生姓名", "社团名称", "加入时间", "职务");
    printSeparator();

    Member *p = memberHead;
    int count = 0;
    while (p != NULL) {
        Student *s = findStudentById(p->studentId);
        Club *c = findClubById(p->clubId);
        printf("%-14s %-16s %-16s %-12s %-12s\n",
               p->studentId,
               s ? s->name : "未知",
               c ? c->name : "未知",
               p->joinDate,
               p->position);
        p = p->next;
        count++;
    }
    printSeparator();
    printf("共 %d 条记录。\n", count);
}


/*
 * searchMemberByStudent - 查询某学生加入的所有社团
 *
 * 功能：根据学号查找该学生的所有成员登记记录，
 *       显示其加入的社团列表及在每个社团中的职务。
 *
 * 遍历策略：遍历整个 Member 链表，筛选 studentId 匹配的记录。
 *           一个学生可能加入了多个社团，因此可能返回多条记录。
 */
static void searchMemberByStudent(void)
{
    char studentId[MAX_ID];
    printSeparator();
    printf("【查询学生社团信息】\n");
    printSeparator();
    printf("请输入学生学号：");
    readLine(studentId, MAX_ID);

    Student *s = findStudentById(studentId);
    if (s == NULL) {
        printf("错误：未找到学号为 %s 的学生！\n", studentId);
        return;
    }

    printf("学生：%s（%s）\n", s->name, s->id);
    printSeparator();

    Member *p = memberHead;
    int count = 0;
    while (p != NULL) {
        if (strcmp(p->studentId, studentId) == 0) {
            Club *c = findClubById(p->clubId);
            printf("  社团：%s（%s） | 加入时间：%s | 职务：%s\n",
                   c ? c->name : p->clubId, p->clubId,
                   p->joinDate, p->position);
            count++;
        }
        p = p->next;
    }

    if (count == 0) {
        printf("该学生未加入任何社团。\n");
    } else {
        printSeparator();
        printf("共加入 %d 个社团。\n", count);
    }
}


/*
 * searchMemberByClub - 查询某社团的所有成员
 *
 * 功能：根据社团编号查找该社团的所有成员登记记录，
 *       显示成员列表及每人职务。
 *
 * 遍历策略：遍历整个 Member 链表，筛选 clubId 匹配的记录。
 */
static void searchMemberByClub(void)
{
    char clubId[MAX_ID];
    printSeparator();
    printf("【查询社团成员信息】\n");
    printSeparator();
    printf("请输入社团编号：");
    readLine(clubId, MAX_ID);

    Club *c = findClubById(clubId);
    if (c == NULL) {
        printf("错误：未找到编号为 %s 的社团！\n", clubId);
        return;
    }

    printf("社团：%s（%s）\n", c->name, c->clubId);
    printSeparator();

    Member *p = memberHead;
    int count = 0;
    while (p != NULL) {
        if (strcmp(p->clubId, clubId) == 0) {
            Student *s = findStudentById(p->studentId);
            printf("  学生：%s（%s） | 加入时间：%s | 职务：%s\n",
                   s ? s->name : p->studentId, p->studentId,
                   p->joinDate, p->position);
            count++;
        }
        p = p->next;
    }

    if (count == 0) {
        printf("该社团暂无成员。\n");
    } else {
        printSeparator();
        printf("共 %d 名成员。\n", count);
    }
}


/* ═══════════════════════════════════════════════════════════════════════════════
 *
 *  数据持久化模块（文件读写）
 *
 *  采用简单的文本文件格式存储数据，字段间以竖线 '|' 分隔。
 *  每条记录占一行，末尾以换行符 '\n' 结尾。
 *
 *  文件格式示例（students.dat）：
 *    张三|2024001|20|男|计算机学院|软件工程|2024级
 *    李四|2024002|21|女|信息学院|信息安全|2024级
 *
 *  为什么选择 '|' 作为分隔符：
 *    - 姓名、地址等字段中不太可能出现竖线字符
 *    - 相比逗号或空格，竖线冲突概率更低
 *    - 类似于 CSV 的思路，但用更少见的分隔符
 *
 *  已知局限：
 *    - 如果字段值本身包含 '|' 字符，会导致解析错误
 *    - 生产环境应使用更健壮的格式（如 JSON、XML）或转义机制
 *    - 作为课程设计，此方案已满足基本需求
 *
 * ═══════════════════════════════════════════════════════════════════════════════ */

/*
 * saveStudents - 保存学生数据到文件
 *
 * 功能：遍历学生链表，将每个节点以 "字段1|字段2|...\n" 格式写入文件。
 *
 * 文件：students.dat（覆盖写入模式 "w"）
 *
 * 写入格式：name|id|age|gender|college|major|grade
 */
static void saveStudents(void)
{
    FILE *fp = fopen(FILE_STUDENTS, "w");
    if (fp == NULL) {
        printf("警告：无法打开文件 %s 进行写入！\n", FILE_STUDENTS);
        return;
    }
    Student *p = studentHead;
    while (p != NULL) {
        fprintf(fp, "%s|%s|%d|%s|%s|%s|%s\n",
                p->name, p->id, p->age, p->gender,
                p->college, p->major, p->grade);
        p = p->next;
    }
    fclose(fp);
}


/*
 * loadStudents - 从文件加载学生数据
 *
 * 功能：读取 students.dat 文件，逐行解析并创建学生节点加入链表。
 *
 * 解析格式：name|id|age|gender|college|major|grade
 *
 * fscanf 格式说明：
 *   "%[^|]|%[^|]|%d|%[^|]|%[^|]|%[^|]|%[^\n]\n"
 *   - %[^|]  : 读取直到遇到 '|' 的所有字符（类似正则 [^|]*）
 *   - |      : 匹配并跳过分隔符 '|'
 *   - %d     : 读取整数（年龄）
 *   - %[^\n] : 读取直到换行符的所有字符
 *   - \n     : 匹配并跳过换行符
 *
 * 容错处理：
 *   - 文件不存在时静默跳过（首次运行时无数据文件属正常情况）
 *   - fscanf 返回值检查：必须成功解析 7 个字段才创建节点
 */
static void loadStudents(void)
{
    FILE *fp = fopen(FILE_STUDENTS, "r");
    if (fp == NULL) return;

    char name[MAX_NAME], id[MAX_ID], gender[10];
    char college[MAX_COLLEGE], major[MAX_MAJOR], grade[MAX_GRADE];
    int age;

    while (fscanf(fp, "%[^|]|%[^|]|%d|%[^|]|%[^|]|%[^|]|%[^\n]\n",
                  name, id, &age, gender, college, major, grade) == 7) {
        Student *s = createStudent(name, id, age, gender, college, major, grade);
        if (s != NULL) addStudentToList(s);
    }
    fclose(fp);
}


/*
 * saveClubs - 保存社团数据到文件
 *
 * 功能：遍历社团链表，写入 clubs.dat。
 * 格式：clubId|name|leader|location|foundDate|description
 */
static void saveClubs(void)
{
    FILE *fp = fopen(FILE_CLUBS, "w");
    if (fp == NULL) {
        printf("警告：无法打开文件 %s 进行写入！\n", FILE_CLUBS);
        return;
    }
    Club *p = clubHead;
    while (p != NULL) {
        fprintf(fp, "%s|%s|%s|%s|%s|%s\n",
                p->clubId, p->name, p->leader,
                p->location, p->foundDate, p->description);
        p = p->next;
    }
    fclose(fp);
}


/*
 * loadClubs - 从文件加载社团数据
 *
 * 功能：读取 clubs.dat，逐行解析并创建社团节点。
 * 解析格式：clubId|name|leader|location|foundDate|description
 */
static void loadClubs(void)
{
    FILE *fp = fopen(FILE_CLUBS, "r");
    if (fp == NULL) return;

    char clubId[MAX_ID], name[MAX_NAME], leader[MAX_NAME];
    char location[MAX_LOCATION], foundDate[MAX_DATE], description[MAX_DESC];

    while (fscanf(fp, "%[^|]|%[^|]|%[^|]|%[^|]|%[^|]|%[^\n]\n",
                  clubId, name, leader, location, foundDate, description) == 6) {
        Club *c = createClub(clubId, name, leader, location, foundDate, description);
        if (c != NULL) addClubToList(c);
    }
    fclose(fp);
}


/*
 * saveMembers - 保存成员登记数据到文件
 *
 * 功能：遍历成员登记链表，写入 members.dat。
 * 格式：studentId|clubId|joinDate|position|note
 */
static void saveMembers(void)
{
    FILE *fp = fopen(FILE_MEMBERS, "w");
    if (fp == NULL) {
        printf("警告：无法打开文件 %s 进行写入！\n", FILE_MEMBERS);
        return;
    }
    Member *p = memberHead;
    while (p != NULL) {
        fprintf(fp, "%s|%s|%s|%s|%s\n",
                p->studentId, p->clubId, p->joinDate,
                p->position, p->note);
        p = p->next;
    }
    fclose(fp);
}


/*
 * loadMembers - 从文件加载成员登记数据
 *
 * 功能：读取 members.dat，逐行解析并创建成员登记节点。
 * 解析格式：studentId|clubId|joinDate|position|note
 *
 * 注意：加载顺序很重要！
 *   Members 依赖 Student 和 Club 的数据（外键引用），
 *   因此必须在 loadStudents() 和 loadClubs() 之后调用，
 *   否则 listMembers() 等函数中的二次查找会返回 NULL。
 *   调用顺序由 loadAllData() 保证。
 */
static void loadMembers(void)
{
    FILE *fp = fopen(FILE_MEMBERS, "r");
    if (fp == NULL) return;

    char studentId[MAX_ID], clubId[MAX_ID];
    char joinDate[MAX_DATE], position[MAX_POSITION], note[MAX_NOTE];

    while (fscanf(fp, "%[^|]|%[^|]|%[^|]|%[^|]|%[^\n]\n",
                  studentId, clubId, joinDate, position, note) == 5) {
        Member *m = createMember(studentId, clubId, joinDate, position, note);
        if (m != NULL) addMemberToList(m);
    }
    fclose(fp);
}


/*
 * saveAllData - 保存所有数据到文件
 *
 * 功能：依次调用三个保存函数，将内存中的全部数据持久化到磁盘。
 * 调用时机：程序退出时自动保存，或用户在主菜单选择"保存"。
 */
static void saveAllData(void)
{
    saveStudents();
    saveClubs();
    saveMembers();
    printf("所有数据已保存到文件。\n");
}


/*
 * loadAllData - 从文件加载所有数据
 *
 * 功能：依次调用三个加载函数，从磁盘恢复数据到内存。
 *
 * 加载顺序：Students → Clubs → Members
 *   这个顺序是有意义的：Member 记录引用 Student 和 Club 的数据，
 *   在显示成员信息时需要反查学生和社团名称，
 *   因此 Student 和 Club 必须先加载完成。
 *
 * 调用时机：程序启动时（正常模式）。
 */
static void loadAllData(void)
{
    loadStudents();
    loadClubs();
    loadMembers();
}


/* ═══════════════════════════════════════════════════════════════════════════════
 *
 *  内存管理模块
 *
 *  负责在程序退出前释放所有动态分配的内存，防止内存泄漏。
 *
 *  为什么需要手动释放：
 *    虽然操作系统在进程退出时会回收所有内存，
 *    但养成良好的内存管理习惯是 C 程序员的基本素养。
 *    在长期运行的服务程序中，不释放内存会导致严重的内存泄漏。
 *
 *  释放策略：
 *    对每条链表采用"保存下一个 → 释放当前 → 前进"的经典遍历释放模式。
 *    释放后将头指针置为 NULL，避免悬空指针。
 *
 * ═══════════════════════════════════════════════════════════════════════════════ */

/*
 * freeAllMemory - 释放所有链表占用的堆内存
 *
 * 功能：依次释放学生、社团、成员登记三条链表的所有节点。
 *
 * 释放算法（三步法）：
 *   1. tmp = current        （保存当前节点）
 *   2. current = current->next （前进到下一个节点）
 *   3. free(tmp)            （释放当前节点）
 *
 * 顺序要求：
 *   先释放 Member，再释放 Student 和 Club。
 *   虽然当前实现中释放顺序不影响正确性（各链表独立），
 *   但按依赖关系的逆序释放是更规范的做法。
 */
static void freeAllMemory(void)
{
    /*--- 释放学生链表 ---*/
    Student *sp = studentHead;
    while (sp != NULL) {
        Student *tmp = sp;
        sp = sp->next;
        free(tmp);
    }
    studentHead = NULL;

    /*--- 释放社团链表 ---*/
    Club *cp = clubHead;
    while (cp != NULL) {
        Club *tmp = cp;
        cp = cp->next;
        free(tmp);
    }
    clubHead = NULL;

    /*--- 释放成员登记链表 ---*/
    Member *mp = memberHead;
    while (mp != NULL) {
        Member *tmp = mp;
        mp = mp->next;
        free(tmp);
    }
    memberHead = NULL;
}


/* ═══════════════════════════════════════════════════════════════════════════════
 *
 *  测试数据模块
 *
 *  提供一组预置的测试数据，用于快速验证系统功能。
 *  在"测试模式"下启动时自动加载，无需用户手动输入数据。
 *
 *  测试数据规模：
 *    - 5 名学生（涵盖不同学院、年级）
 *    - 3 个社团（编程、篮球、摄影）
 *    - 7 条成员登记记录（一对多、多对多关系）
 *
 *  测试数据设计要点：
 *    - 学生分布在不同学院，测试跨学院社团场景
 *    - 有学生同时加入多个社团（如王五同时加入编程社和篮球社）
 *    - 有学生未加入任何社团（如钱七仅加入篮球社）
 *    - 职务包含社长、副社长、社员等不同级别
 *
 * ═══════════════════════════════════════════════════════════════════════════════ */

/*
 * loadTestData - 加载预置测试数据
 *
 * 功能：创建 5 名学生、3 个社团、7 条成员登记记录，
 *       并分别加入对应的链表。
 *
 * 测试数据关系图：
 *
 *   张三(2024001) ──→ 编程爱好者协会(C001) [社长]
 *   李四(2024002) ──→ 编程爱好者协会(C001) [副社长]
 *                    ──→ 摄影协会(C003)      [社员]
 *   王五(2024003) ──→ 编程爱好者协会(C001) [社员]
 *                    ──→ 篮球社(C002)        [社长]
 *   赵六(2024004) ──→ 摄影协会(C003)        [社长]
 *   钱七(2024005) ──→ 篮球社(C002)          [社员]
 */
static void loadTestData(void)
{
    printf("正在加载测试数据...\n");

    /*--- 创建 5 名测试学生 ---*/
    Student *s1 = createStudent("张三",   "2024001", 20, "男",
                                 "计算机学院", "软件工程",    "2024级");
    Student *s2 = createStudent("李四",   "2024002", 21, "女",
                                 "信息学院",   "信息安全",    "2024级");
    Student *s3 = createStudent("王五",   "2024003", 19, "男",
                                 "计算机学院", "物联网工程",  "2024级");
    Student *s4 = createStudent("赵六",   "2024004", 20, "女",
                                 "外语学院",   "英语",        "2023级");
    Student *s5 = createStudent("钱七",   "2024005", 22, "男",
                                 "管理学院",   "工商管理",    "2023级");

    addStudentToList(s1);
    addStudentToList(s2);
    addStudentToList(s3);
    addStudentToList(s4);
    addStudentToList(s5);

    /*--- 创建 3 个测试社团 ---*/
    Club *c1 = createClub("C001", "编程爱好者协会",
                            "张三", "主楼301室",
                            "2020-09-01", "致力于编程技术交流与竞赛");
    Club *c2 = createClub("C002", "篮球社",
                            "王五", "体育馆2楼",
                            "2018-03-15", "校园篮球运动推广与训练");
    Club *c3 = createClub("C003", "摄影协会",
                            "赵六", "艺术楼105室",
                            "2019-06-01", "摄影艺术学习与作品展览");

    addClubToList(c1);
    addClubToList(c2);
    addClubToList(c3);

    /*--- 创建 7 条成员登记记录（构建多对多关联） ---*/
    Member *m1 = createMember("2024001", "C001", "2024-09-10", "社长",   "创始成员");
    Member *m2 = createMember("2024002", "C001", "2024-09-15", "副社长", "技术骨干");
    Member *m3 = createMember("2024003", "C001", "2024-09-15", "社员",   "");
    Member *m4 = createMember("2024003", "C002", "2024-10-01", "社长",   "篮球队队长");
    Member *m5 = createMember("2024005", "C002", "2024-10-01", "社员",   "");
    Member *m6 = createMember("2024004", "C003", "2024-09-20", "社长",   "");
    Member *m7 = createMember("2024002", "C003", "2024-10-05", "社员",   "摄影爱好者");

    addMemberToList(m1);
    addMemberToList(m2);
    addMemberToList(m3);
    addMemberToList(m4);
    addMemberToList(m5);
    addMemberToList(m6);
    addMemberToList(m7);

    printf("测试数据加载完成！\n");
    printf("  - 学生：5人\n");
    printf("  - 社团：3个\n");
    printf("  - 成员登记：7条\n");
}


/* ═══════════════════════════════════════════════════════════════════════════════
 *
 *  菜单界面模块
 *
 *  采用多级菜单结构：
 *
 *    ┌──────────────────────────────┐
 *    │        主菜单 (Main)         │
 *    ├──────────────────────────────┤
 *    │  1. 学生信息管理 ──────────→ 学生子菜单
 *    │  2. 社团信息管理 ──────────→ 社团子菜单
 *    │  3. 成员登记管理 ──────────→ 成员子菜单
 *    │  4. 保存所有数据             │
 *    │  0. 退出系统                 │
 *    └──────────────────────────────┘
 *
 *  每个子菜单内部包含该模块的完整 CRUD 操作选项，
 *  选择 0 返回上级菜单。
 *
 *  菜单使用 Unicode 制表符绘制边框，在支持 UTF-8 的终端中显示美观。
 *
 * ═══════════════════════════════════════════════════════════════════════════════ */

/*
 * showMainMenu - 显示主菜单
 *
 * 功能：打印系统主菜单界面，包含所有一级功能选项。
 * 菜单使用 Unicode Box Drawing 字符（╔═║╚╝╗╠╣）绘制精美边框。
 */
static void showMainMenu(void)
{
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════╗\n");
    printf("║          学生社团成员信息管理系统                        ║\n");
    printf("╠══════════════════════════════════════════════════════════╣\n");
    printf("║  1. 学生信息管理                                        ║\n");
    printf("║  2. 社团信息管理                                        ║\n");
    printf("║  3. 成员登记管理                                        ║\n");
    printf("║  4. 保存所有数据                                        ║\n");
    printf("║  0. 退出系统                                            ║\n");
    printf("╚══════════════════════════════════════════════════════════╝\n");
    printf("请选择操作：");
}


/*
 * showStudentMenu - 显示学生管理子菜单
 *
 * 功能：打印学生管理的二级菜单，提供学生信息的增删改查选项。
 * 菜单使用 Unicode Box Drawing 字符（┌─┐│└┘├┤）绘制边框。
 */
static void showStudentMenu(void)
{
    printf("\n");
    printf("┌──────────────────────────────────┐\n");
    printf("│        学生信息管理              │\n");
    printf("├──────────────────────────────────┤\n");
    printf("│  1. 添加学生                    │\n");
    printf("│  2. 浏览所有学生                │\n");
    printf("│  3. 查询学生                    │\n");
    printf("│  4. 修改学生信息                │\n");
    printf("│  5. 删除学生                    │\n");
    printf("│  0. 返回主菜单                  │\n");
    printf("└──────────────────────────────────┘\n");
    printf("请选择操作：");
}


/*
 * showClubMenu - 显示社团管理子菜单
 *
 * 功能：打印社团管理的二级菜单，提供社团信息的增删改查选项。
 */
static void showClubMenu(void)
{
    printf("\n");
    printf("┌──────────────────────────────────┐\n");
    printf("│        社团信息管理              │\n");
    printf("├──────────────────────────────────┤\n");
    printf("│  1. 添加社团                    │\n");
    printf("│  2. 浏览所有社团                │\n");
    printf("│  3. 查询社团                    │\n");
    printf("│  4. 修改社团信息                │\n");
    printf("│  5. 删除社团                    │\n");
    printf("│  0. 返回主菜单                  │\n");
    printf("└──────────────────────────────────┘\n");
    printf("请选择操作：");
}


/*
 * showMemberMenu - 显示成员登记管理子菜单
 *
 * 功能：打印成员登记管理的二级菜单，提供加入/退出社团、职务管理等选项。
 */
static void showMemberMenu(void)
{
    printf("\n");
    printf("┌──────────────────────────────────┐\n");
    printf("│        成员登记管理              │\n");
    printf("├──────────────────────────────────┤\n");
    printf("│  1. 加入社团                    │\n");
    printf("│  2. 退出社团                    │\n");
    printf("│  3. 安排/修改职务               │\n");
    printf("│  4. 浏览所有成员登记            │\n");
    printf("│  5. 查询学生社团信息            │\n");
    printf("│  6. 查询社团成员信息            │\n");
    printf("│  0. 返回主菜单                  │\n");
    printf("└──────────────────────────────────┘\n");
    printf("请选择操作：");
}


/* ═══════════════════════════════════════════════════════════════════════════════
 *
 *  主函数（程序入口）
 *
 *  整体流程概述：
 *
 *    ┌──────────────────────────────────────────────────┐
 *    │  1. 显示欢迎信息                                 │
 *    │  2. 选择启动模式（正常模式/测试模式）             │
 *    │     ├─ 正常模式：从 .dat 文件加载数据            │
 *    │     └─ 测试模式：加载预置测试数据                │
 *    │  3. 进入主循环（菜单驱动）                       │
 *    │     ├─ 显示主菜单                               │
 *    │     ├─ 读取用户选择                             │
 *    │     ├─ 根据选择分发到对应子系统                  │
 *    │     │   ├─ 1 → 学生管理子循环                   │
 *    │     │   ├─ 2 → 社团管理子循环                   │
 *    │     │   ├─ 3 → 成员登记管理子循环               │
 *    │     │   ├─ 4 → 手动保存数据                     │
 *    │     │   └─ 0 → 保存数据并退出                   │
 *    │     └─ 循环直到用户选择退出                     │
 *    │  4. 退出前：保存数据 → 释放内存 → 返回 0       │
 *    └──────────────────────────────────────────────────┘
 *
 *  菜单驱动模式说明：
 *    本程序采用典型的"菜单驱动"（Menu-Driven）编程范式，
 *    通过 while(1) 无限循环 + switch-case 分支实现多级菜单。
 *    每个子菜单也是一个 while(1) + switch-case 循环，
 *    选择 0 时 break 跳出子循环回到上级菜单。
 *
 *  输入容错处理：
 *    - scanf() 返回值检查：若输入非数字，清除缓冲区并提示重新输入
 *    - feof(stdin) 检测：若输入流结束（如管道输入完毕或 Ctrl+D），
 *      自动保存数据并优雅退出，避免死循环
 *
 * ═══════════════════════════════════════════════════════════════════════════════ */

int main(void)
{
    int mainChoice, subChoice;
    int testMode = 0;

    /*--- 显示欢迎信息 ---*/
    printf("============================================================\n");
    printf("          学生社团成员信息管理系统 v1.0\n");
    printf("          学生：惠俊卓 | 学号：424123888888\n");
    printf("============================================================\n\n");

    /*--- 选择启动模式 ---*/
    printf("请选择启动模式：\n");
    printf("  1. 正常模式（从文件加载数据）\n");
    printf("  2. 测试模式（加载预置测试数据）\n");
    printf("请选择：");

    if (scanf("%d", &testMode) != 1) {
        clearInputBuffer();
        testMode = 1;   /* 输入异常时默认使用正常模式 */
    }
    clearInputBuffer();

    /*--- 根据模式加载数据 ---*/
    if (testMode == 2) {
        loadTestData();
    } else {
        loadAllData();
        printf("数据加载完成。\n");
    }

    /* ═══════════════════════════════════════════════════
     *  主循环 —— 菜单驱动架构
     *
     *  这是一个典型的事件循环（Event Loop）模式：
     *  1. 显示菜单（渲染）
     *  2. 读取输入（事件）
     *  3. 分发处理（路由）
     *  4. 回到步骤1
     * ═══════════════════════════════════════════════════ */
    while (1) {
        showMainMenu();

        /*--- 读取主菜单选择 ---*/
        if (scanf("%d", &mainChoice) != 1) {
            clearInputBuffer();
            /*--- 若遇到 EOF（如管道输入结束或 Ctrl+D），优雅退出 ---*/
            if (feof(stdin)) {
                printf("\n检测到输入结束，正在保存数据并退出...\n");
                saveAllData();
                freeAllMemory();
                return 0;
            }
            printf("输入无效，请重新选择。\n");
            continue;
        }
        clearInputBuffer();

        /*--- 根据主菜单选择分发到对应子系统 ---*/
        switch (mainChoice) {

        case 1:
            /* ═══ 学生信息管理子循环 ═══ */
            while (1) {
                showStudentMenu();
                if (scanf("%d", &subChoice) != 1) {
                    clearInputBuffer();
                    if (feof(stdin)) break;
                    printf("输入无效，请重新选择。\n");
                    continue;
                }
                clearInputBuffer();

                if (subChoice == 0) break;  /* 返回主菜单 */

                switch (subChoice) {
                case 1: addStudent();      break;  /* 添加学生 */
                case 2: listStudents();     break;  /* 浏览学生 */
                case 3: searchStudent();    break;  /* 查询学生 */
                case 4: modifyStudent();    break;  /* 修改学生 */
                case 5: deleteStudent();    break;  /* 删除学生 */
                default: printf("无效选择，请重新输入。\n"); break;
                }
            }
            break;

        case 2:
            /* ═══ 社团信息管理子循环 ═══ */
            while (1) {
                showClubMenu();
                if (scanf("%d", &subChoice) != 1) {
                    clearInputBuffer();
                    if (feof(stdin)) break;
                    printf("输入无效，请重新选择。\n");
                    continue;
                }
                clearInputBuffer();

                if (subChoice == 0) break;  /* 返回主菜单 */

                switch (subChoice) {
                case 1: addClub();      break;  /* 添加社团 */
                case 2: listClubs();    break;  /* 浏览社团 */
                case 3: searchClub();   break;  /* 查询社团 */
                case 4: modifyClub();   break;  /* 修改社团 */
                case 5: deleteClub();   break;  /* 删除社团 */
                default: printf("无效选择，请重新输入。\n"); break;
                }
            }
            break;

        case 3:
            /* ═══ 成员登记管理子循环 ═══ */
            while (1) {
                showMemberMenu();
                if (scanf("%d", &subChoice) != 1) {
                    clearInputBuffer();
                    if (feof(stdin)) break;
                    printf("输入无效，请重新选择。\n");
                    continue;
                }
                clearInputBuffer();

                if (subChoice == 0) break;  /* 返回主菜单 */

                switch (subChoice) {
                case 1: joinClub();             break;  /* 加入社团 */
                case 2: leaveClub();            break;  /* 退出社团 */
                case 3: assignPosition();       break;  /* 安排职务 */
                case 4: listMembers();          break;  /* 浏览成员 */
                case 5: searchMemberByStudent(); break;  /* 按学生查 */
                case 6: searchMemberByClub();   break;  /* 按社团查 */
                default: printf("无效选择，请重新输入。\n"); break;
                }
            }
            break;

        case 4:
            /*--- 手动保存数据 ---*/
            saveAllData();
            break;

        case 0:
            /*--- 退出系统：保存数据 → 释放内存 → 退出 ---*/
            printf("正在保存数据...\n");
            saveAllData();
            freeAllMemory();
            printf("感谢使用，再见！\n");
            return 0;

        default:
            printf("无效选择，请重新输入。\n");
            break;
        }
    }

    return 0;
}
