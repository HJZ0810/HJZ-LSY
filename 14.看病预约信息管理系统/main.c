/**
 * ╔══════════════════════════════════════════════════════════════════════╗
 * ║                                                                      ║
 * ║              看 病 预 约 信 息 管 理 系 统                           ║
 * ║         Medical Appointment Information Management System            ║
 * ║                                                                      ║
 * ╠══════════════════════════════════════════════════════════════════════╣
 * ║                                                                      ║
 * ║  课程名称：数据结构课程设计                                           ║
 * ║  学生姓名：惠俊卓                                                     ║
 * ║  学号：424123888888                                                   ║
 * ║  班级：华信竞赛队A部                                                 ║
 * ║  审核：HuiJunzhuo                                                     ║
 * ║  学年学期：2025-2026学年第二学期算法复习                             ║
 * ║                                                                      ║
 * ╠══════════════════════════════════════════════════════════════════════╣
 * ║                                                                      ║
 * ║  【系统概述】                                                         ║
 * ║  本系统是一个基于C语言的看病预约信息管理系统，实现了病人信息、         ║
 * ║  专家信息和预约登记的完整生命周期管理。系统采用菜单驱动的交互         ║
 * ║  方式，支持数据的增删改查（CRUD）操作，并提供文件持久化存储。         ║
 * ║                                                                      ║
 * ║  【核心数据结构】                                                     ║
 * ║  · Patient     — 病人信息节点，单链表存储                             ║
 * ║  · Doctor      — 专家信息节点，单链表存储                             ║
 * ║  · Appointment — 预约登记节点，单链表存储，关联病人与专家             ║
 * ║                                                                      ║
 * ║  【设计决策】                                                         ║
 * ║  · 采用单链表而非数组，避免预分配内存浪费，支持动态增删               ║
 * ║  · 文件存储使用 '|' 分隔的纯文本格式，便于人工阅读和调试             ║
 * ║  · sscanf 使用宽度限制宏防止缓冲区溢出，兼顾安全性与可读性           ║
 * ║  · 三种实体各自独立管理链表，避免通用链表的 void* 类型擦除问题       ║
 * ║                                                                      ║
 * ║  【编译环境】C99标准 / GCC                                            ║
 * ║                                                                      ║
 * ╚══════════════════════════════════════════════════════════════════════╝
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ======================== 常量定义 ======================== */

/*
 * 缓冲区大小常量
 * ----------------
 * 所有字符串字段均使用固定大小缓冲区存储。
 * 这是一种"空间换安全"的策略——虽然可能浪费少量内存，
 * 但避免了动态内存管理的复杂性和潜在的内存碎片问题。
 *
 * 命名规则：MAX_ + 字段语义名
 * 每个值都预留了 '\0' 终止符的空间。
 */
#define MAX_NAME        50      /* 姓名最大长度（含'\0'） */
#define MAX_ID          20      /* 编号最大长度（含'\0'） */
#define MAX_GENDER      10      /* 性别字段最大长度（含'\0'） */
#define MAX_JOB         30      /* 职业最大长度（含'\0'） */
#define MAX_ADDR        100     /* 住址最大长度（含'\0'） */
#define MAX_SPECIALTY   50      /* 主攻方向最大长度（含'\0'） */
#define MAX_DEPT        30      /* 科室最大长度（含'\0'） */
#define MAX_DATE        20      /* 日期时间最大长度（含'\0'） */
#define MAX_DESC        200     /* 病情描述最大长度（含'\0'） */
#define MAX_NOTE        200     /* 备注最大长度（含'\0'） */

/*
 * 数据文件名常量
 * ----------------
 * 采用 .dat 扩展名，以 '|' 分隔的纯文本格式存储。
 * 纯文本格式的优势：
 *   1. 可用任意文本编辑器直接查看和编辑
 *   2. 调试时无需特殊工具即可检查数据正确性
 *   3. 跨平台兼容性好，不存在二进制格式的字节序问题
 */
#define FILE_PATIENTS   "patients.dat"   /* 病人数据文件 */
#define FILE_DOCTORS    "doctors.dat"    /* 专家数据文件 */
#define FILE_APPOINTS   "appoints.dat"   /* 预约数据文件 */

/*
 * sscanf 宽度限制宏
 * ------------------
 * 设计思路：
 *   直接使用 sscanf("%[^|]", buf) 存在缓冲区溢出风险——
 *   如果输入数据异常长，会写越界。通过在格式字符串中硬编码
 *   宽度限制（如 %19[^|]），可以将读取长度限制在安全范围内。
 *
 * 宏命名规则：SCANF_ + 字段语义名
 * 宽度值 = 对应缓冲区大小 - 1（为 '\0' 预留位置）
 *
 * 示例：SCANF_ID 展开为 "%19[^|]"，最多读取19个字符。
 */
#define SCANF_ID        "%19[^|]"
#define SCANF_NAME      "%49[^|]"
#define SCANF_GENDER    "%9[^|]"
#define SCANF_JOB       "%29[^|]"
#define SCANF_ADDR      "%99[^\n]"
#define SCANF_SPECIALTY "%49[^|]"
#define SCANF_DEPT      "%29[^|]"
#define SCANF_DATE      "%19[^|]"
#define SCANF_DESC      "%199[^|]"
#define SCANF_NOTE      "%199[^\n]"

/* ======================== 数据结构定义 ======================== */

/*
 * Patient — 病人信息结构体
 * -------------------------
 * 采用单链表节点设计，每个节点存储一位病人的完整就诊信息。
 *
 * 设计权衡：
 *   · 使用单链表而非双向链表——本系统不需要反向遍历，
 *     单链表节省一个指针的空间（8字节/节点），且逻辑更简单。
 *   · 编号(id)作为业务主键，用于唯一标识病人，
 *     同时也是预约记录中引用病人的外键。
 *   · 年龄使用 int 而非 char[]，便于后续做年龄统计分析。
 */
typedef struct Patient {
    char id[MAX_ID];            /* 就诊编号（业务主键，如"P2025001"） */
    char name[MAX_NAME];        /* 病人姓名 */
    int  age;                   /* 年龄（0-150的合理范围） */
    char gender[MAX_GENDER];    /* 性别（"男"/"女"） */
    char job[MAX_JOB];          /* 职业 */
    char addr[MAX_ADDR];        /* 住址 */
    struct Patient *next;       /* 指向下一个病人的链表指针 */
} Patient;

/*
 * Doctor — 专家信息结构体
 * -------------------------
 * 存储医疗专家的基本信息，用于预约登记时选择接诊医生。
 *
 * 字段说明：
 *   · specialty（主攻方向）：描述专家擅长的疾病类型或手术方式
 *   · dept（所属科室）：医院组织架构中的科室归属
 *   · years（就职年数）：从业年限，可作为患者选择医生的参考
 *
 * 关联关系：
 *   Appointment.doctorId → Doctor.id（多对一）
 *   一个专家可以接诊多个预约。
 */
typedef struct Doctor {
    char id[MAX_ID];            /* 工作编号（业务主键，如"D001"） */
    char name[MAX_NAME];        /* 专家姓名 */
    char specialty[MAX_SPECIALTY]; /* 主攻方向（如"心血管内科"） */
    char dept[MAX_DEPT];        /* 所属科室（如"心内科"） */
    int  years;                 /* 就职年数（从业年限） */
    struct Doctor *next;        /* 指向下一个专家的链表指针 */
} Doctor;

/*
 * Appointment — 预约登记信息结构体
 * ----------------------------------
 * 记录病人与专家之间的预约关系，是本系统的核心业务实体。
 *
 * 关联关系（ER模型视角）：
 *   · patientId → Patient.id（多对一：一个病人可有多次预约）
 *   · doctorId  → Doctor.id （多对一：一个专家可接诊多次预约）
 *   · id        — 系统自增的预约编号（整数主键）
 *
 * 设计说明：
 *   · 预约编号使用 int 自增，而非字符串，简化了编号管理和比较逻辑。
 *   · 存储的是病人/专家的编号字符串（外键），而非指针——
 *     这样做有两个好处：(1) 文件序列化简单；(2) 即使关联实体
 *     被删除，预约记录仍可保留历史信息（显示"未知"）。
 */
typedef struct Appointment {
    int  id;                    /* 预约编号（系统自增主键） */
    char patientId[MAX_ID];     /* 病人就诊编号（外键 → Patient.id） */
    char doctorId[MAX_ID];      /* 专家工作编号（外键 → Doctor.id） */
    char datetime[MAX_DATE];    /* 预约时间（如"2025-06-15 09:00"） */
    char desc[MAX_DESC];        /* 病情描述 */
    char note[MAX_NOTE];        /* 备注信息 */
    struct Appointment *next;   /* 指向下一个预约的链表指针 */
} Appointment;

/* ======================== 全局变量 ======================== */

/*
 * 全局链表头指针
 * ---------------
 * 三个链表头指针分别管理三类实体数据。
 * 使用 static 修饰，限制作用域在本文件内，防止外部意外修改。
 *
 * 内存管理策略：
 *   · 启动时从文件加载数据到链表
 *   · 运行期间所有增删改操作直接操作链表
 *   · 每次子菜单操作后自动保存到文件（即时持久化）
 *   · 程序退出前释放所有链表内存（freeAll）
 */
static Patient     *g_patientList  = NULL;   /* 病人链表头指针 */
static Doctor      *g_doctorList   = NULL;   /* 专家链表头指针 */
static Appointment *g_appointList  = NULL;   /* 预约链表头指针 */
static int          g_nextAppointId = 1;     /* 预约编号自增计数器 */

/* ======================== 工具函数 ======================== */

/*
 * clearInput — 清空标准输入缓冲区
 * -----------------------------------
 * 功能：读取并丢弃当前行中剩余的所有字符，直到遇到换行符或EOF。
 *
 * 使用场景：
 *   scanf("%d", &num) 只读取数字，换行符会残留在缓冲区中。
 *   如果不清理，后续的 fgets/readLine 会读到这个残留的换行符，
 *   导致"跳过输入"的bug。
 *
 * 注意：此函数会消耗掉换行符本身。
 */
static void clearInput(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

/*
 * readLine — 安全读取一行输入
 * -----------------------------
 * 功能：从标准输入读取一行文本，自动去除末尾的换行符。
 *
 * @param buf   目标缓冲区
 * @param size  缓冲区大小（含'\0'空间）
 *
 * 实现细节：
 *   1. 使用 fgets 读取，天然限制长度防止溢出
 *   2. 如果读到换行符，将其替换为 '\0'（正常情况）
 *   3. 如果没有换行符（输入超长），调用 clearInput 消耗剩余字符
 *      防止下次读取时读到脏数据
 */
static void readLine(char *buf, int size)
{
    if (fgets(buf, size, stdin) != NULL) {
        int len = (int)strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';
        } else {
            clearInput();
        }
    }
}

/*
 * printSeparator — 打印分隔线
 * -----------------------------
 * 用于菜单和列表的视觉分隔，提升界面可读性。
 */
static void printSeparator(void)
{
    printf("============================================================\n");
}

/*
 * printTitle — 打印系统标题
 * ---------------------------
 * 在程序启动和菜单顶部显示系统名称。
 */
static void printTitle(void)
{
    printf("\n");
    printSeparator();
    printf("          看病预约信息管理系统\n");
    printf("    Medical Appointment Management System\n");
    printSeparator();
}

/*
 * 关于"通用尾插法"的设计说明
 * ----------------------------
 * 本系统有三种不同的结构体类型（Patient/Doctor/Appointment），
 * 理论上可以用 void** + offsetof 实现一个通用的链表追加函数。
 * 但这样做会牺牲类型安全性，增加代码理解难度。
 *
 * 权衡结果：各模块内部各自实现尾插法逻辑，代码略显重复，
 * 但类型安全、逻辑清晰、易于维护。符合"清晰优于简洁"的原则。
 */

/* ======================== 病人信息管理模块 ======================== */

/*
 * createPatient — 创建病人节点
 * ------------------------------
 * 功能：分配内存并初始化一个病人结构体节点。
 *
 * @param id     就诊编号（业务主键，如"P2025001"）
 * @param name   病人姓名
 * @param age    年龄
 * @param gender 性别（"男"/"女"）
 * @param job    职业
 * @param addr   住址
 * @return 成功返回新节点指针，内存分配失败返回NULL
 *
 * 安全说明：
 *   所有字符串字段使用 strncpy 复制，并手动添加 '\0' 终止符。
 *   这是防御性编程——即使源字符串恰好等于 MAX-1 长度，
 *   strncpy 不会自动加 '\0'，所以必须显式赋值。
 */
static Patient *createPatient(const char *id, const char *name,
                              int age, const char *gender,
                              const char *job, const char *addr)
{
    Patient *p = (Patient *)malloc(sizeof(Patient));
    if (!p) {
        printf("错误：内存分配失败！\n");
        return NULL;
    }
    strncpy(p->id, id, MAX_ID - 1);
    p->id[MAX_ID - 1] = '\0';
    strncpy(p->name, name, MAX_NAME - 1);
    p->name[MAX_NAME - 1] = '\0';
    p->age = age;
    strncpy(p->gender, gender, MAX_GENDER - 1);
    p->gender[MAX_GENDER - 1] = '\0';
    strncpy(p->job, job, MAX_JOB - 1);
    p->job[MAX_JOB - 1] = '\0';
    strncpy(p->addr, addr, MAX_ADDR - 1);
    p->addr[MAX_ADDR - 1] = '\0';
    p->next = NULL;
    return p;
}

/*
 * findPatient — 按就诊编号查找病人
 * -----------------------------------
 * 功能：在病人链表中线性搜索指定编号的病人。
 *
 * @param id  要查找的就诊编号
 * @return 找到返回节点指针，未找到返回NULL
 *
 * 时间复杂度：O(n)，n为病人总数
 * 空间复杂度：O(1)
 *
 * 说明：本系统数据量较小（课程设计级别），线性搜索足够。
 *       若数据量大，可改用哈希表加速查找。
 */
static Patient *findPatient(const char *id)
{
    Patient *cur = g_patientList;
    while (cur) {
        if (strcmp(cur->id, id) == 0)
            return cur;
        cur = cur->next;
    }
    return NULL;
}

/*
 * addPatient — 添加病人信息
 * ---------------------------
 * 功能：通过交互式界面收集病人信息，创建节点并追加到链表尾部。
 *
 * 交互流程：
 *   1. 提示用户输入就诊编号
 *   2. 检查编号是否已存在（唯一性约束）
 *   3. 依次收集姓名、年龄、性别、职业、住址
 *   4. 创建节点并尾插到链表
 *
 * 错误处理：
 *   · 编号重复 → 提示错误并返回
 *   · 年龄输入非数字 → 清空缓冲区并返回
 *   · 内存分配失败 → createPatient 内部报错
 *
 * 尾插法说明：
 *   使用尾插法而非头插法，保证链表中数据的顺序与输入顺序一致。
 *   虽然尾插需要遍历到链表末尾（O(n)），但考虑到添加操作
 *   频率远低于查找操作，且数据量小，这点开销可以忽略。
 */
static void addPatient(void)
{
    char id[MAX_ID], name[MAX_NAME], gender[MAX_GENDER];
    char job[MAX_JOB], addr[MAX_ADDR];
    int age;

    printf("\n--- 添加病人信息 ---\n");

    printf("请输入就诊编号: ");
    readLine(id, MAX_ID);

    /*--- 编号唯一性检查 ---*/
    if (findPatient(id)) {
        printf("错误：就诊编号 '%s' 已存在！\n", id);
        return;
    }

    printf("请输入姓名: ");
    readLine(name, MAX_NAME);
    printf("请输入年龄: ");
    if (scanf("%d", &age) != 1) {
        printf("错误：年龄输入无效！\n");
        clearInput();
        return;
    }
    clearInput();
    printf("请输入性别（男/女）: ");
    readLine(gender, MAX_GENDER);
    printf("请输入职业: ");
    readLine(job, MAX_JOB);
    printf("请输入住址: ");
    readLine(addr, MAX_ADDR);

    /*--- 创建节点并执行尾插 ---*/
    Patient *newNode = createPatient(id, name, age, gender, job, addr);
    if (!newNode) return;

    if (!g_patientList) {
        g_patientList = newNode;
    } else {
        Patient *tail = g_patientList;
        while (tail->next)
            tail = tail->next;
        tail->next = newNode;
    }

    printf("病人信息添加成功！\n");
}

/*
 * modifyPatient — 修改病人信息
 * ------------------------------
 * 功能：根据就诊编号定位病人，允许用户选择修改指定字段。
 *
 * 设计思路：
 *   采用"先查后改"模式——先找到目标节点，显示当前信息，
 *   然后让用户选择要修改的字段。这种设计有两个好处：
 *   1. 用户可以确认是否找对了人
 *   2. 只修改需要改的字段，避免全量覆盖
 *
 * 编号不可修改：就诊编号作为业务主键和外键引用，
 * 修改会导致预约记录中的引用失效，因此不提供修改入口。
 */
static void modifyPatient(void)
{
    char id[MAX_ID];
    printf("\n--- 修改病人信息 ---\n");
    printf("请输入要修改的病人就诊编号: ");
    readLine(id, MAX_ID);

    Patient *p = findPatient(id);
    if (!p) {
        printf("未找到编号为 '%s' 的病人！\n", id);
        return;
    }

    /*--- 展示当前信息供用户确认 ---*/
    printf("\n当前病人信息：\n");
    printf("  编号: %s  姓名: %s  年龄: %d\n", p->id, p->name, p->age);
    printf("  性别: %s  职业: %s\n", p->gender, p->job);
    printf("  住址: %s\n", p->addr);

    /*--- 字段选择菜单 ---*/
    printf("\n请选择要修改的项目：\n");
    printf("  1. 姓名\n");
    printf("  2. 年龄\n");
    printf("  3. 性别\n");
    printf("  4. 职业\n");
    printf("  5. 住址\n");
    printf("  0. 取消\n");
    printf("请选择: ");

    int choice;
    if (scanf("%d", &choice) != 1) {
        clearInput();
        printf("输入无效！\n");
        return;
    }
    clearInput();

    char buf[200];
    switch (choice) {
    case 1:
        printf("请输入新姓名: ");
        readLine(buf, MAX_NAME);
        strncpy(p->name, buf, MAX_NAME - 1);
        p->name[MAX_NAME - 1] = '\0';
        printf("修改成功！\n");
        break;
    case 2:
        printf("请输入新年龄: ");
        if (scanf("%d", &p->age) != 1) {
            printf("输入无效！\n");
            clearInput();
            return;
        }
        clearInput();
        printf("修改成功！\n");
        break;
    case 3:
        printf("请输入新性别: ");
        readLine(buf, MAX_GENDER);
        strncpy(p->gender, buf, MAX_GENDER - 1);
        p->gender[MAX_GENDER - 1] = '\0';
        printf("修改成功！\n");
        break;
    case 4:
        printf("请输入新职业: ");
        readLine(buf, MAX_JOB);
        strncpy(p->job, buf, MAX_JOB - 1);
        p->job[MAX_JOB - 1] = '\0';
        printf("修改成功！\n");
        break;
    case 5:
        printf("请输入新住址: ");
        readLine(buf, MAX_ADDR);
        strncpy(p->addr, buf, MAX_ADDR - 1);
        p->addr[MAX_ADDR - 1] = '\0';
        printf("修改成功！\n");
        break;
    case 0:
        printf("已取消修改。\n");
        break;
    default:
        printf("无效选择！\n");
        break;
    }
}

/*
 * listPatients — 浏览所有病人信息
 * ---------------------------------
 * 功能：遍历病人链表，以表格形式格式化输出所有记录。
 *
 * 输出格式：
 *   使用 printf 的 %-Ns 格式实现左对齐的列宽控制，
 *   保证中文和英文混排时表格基本对齐。
 *   （注：中文字符在终端占2个英文字符宽度，严格对齐需用wcwidth，
 *    此处为课程设计简化处理。）
 */
static void listPatients(void)
{
    printf("\n--- 病人信息列表 ---\n");

    if (!g_patientList) {
        printf("暂无病人信息。\n");
        return;
    }

    /*--- 表头 ---*/
    printf("%-12s %-10s %-6s %-6s %-12s %-20s\n",
           "就诊编号", "姓名", "年龄", "性别", "职业", "住址");
    printSeparator();

    int count = 0;
    Patient *cur = g_patientList;
    while (cur) {
        printf("%-12s %-10s %-6d %-6s %-12s %-20s\n",
               cur->id, cur->name, cur->age,
               cur->gender, cur->job, cur->addr);
        count++;
        cur = cur->next;
    }

    printSeparator();
    printf("共 %d 条病人记录\n", count);
}

/*
 * deletePatient — 删除病人信息
 * ------------------------------
 * 功能：根据就诊编号查找并删除病人节点，释放内存。
 *
 * 算法步骤：
 *   1. 遍历链表，维护当前节点(cur)和前驱节点(prev)
 *   2. 找到目标节点后，弹出确认对话框（防误删）
 *   3. 通过修改前驱节点的 next 指针，将目标节点从链表摘除
 *   4. 释放目标节点内存
 *
 * 特殊情况处理：
 *   · 删除头节点：prev为NULL，直接将头指针指向下一个节点
 *   · 删除中间/尾部节点：prev->next = cur->next
 *
 * 注意：删除病人不会级联删除相关预约记录。
 * 预约查询时会处理"关联实体已删除"的情况（显示"未知"）。
 */
static void deletePatient(void)
{
    char id[MAX_ID];
    printf("\n--- 删除病人信息 ---\n");
    printf("请输入要删除的病人就诊编号: ");
    readLine(id, MAX_ID);

    Patient *cur = g_patientList;
    Patient *prev = NULL;

    while (cur) {
        if (strcmp(cur->id, id) == 0) {
            /*--- 二次确认，防止误操作 ---*/
            printf("确认删除病人 '%s'（%s）？(y/n): ",
                   cur->name, cur->id);
            char confirm[10];
            readLine(confirm, 10);
            if (confirm[0] != 'y' && confirm[0] != 'Y') {
                printf("已取消删除。\n");
                return;
            }

            /*--- 从链表中摘除节点 ---*/
            if (prev)
                prev->next = cur->next;    /* 非头节点：前驱跳过当前 */
            else
                g_patientList = cur->next; /* 头节点：更新头指针 */

            free(cur);
            printf("病人信息删除成功！\n");
            return;
        }
        prev = cur;
        cur = cur->next;
    }

    printf("未找到编号为 '%s' 的病人！\n", id);
}

/*
 * searchPatient — 查询病人信息
 * ------------------------------
 * 功能：支持按就诊编号或姓名进行模糊匹配查询。
 *
 * 匹配逻辑：
 *   使用 strcmp 精确匹配编号或姓名（任一匹配即命中）。
 *   注意这里是精确匹配而非模糊搜索——如果需要模糊搜索，
 *   可将 strcmp 替换为 strstr。
 *
 * 可能返回多条记录：当多个病人同名时，会全部列出。
 */
static void searchPatient(void)
{
    char keyword[MAX_NAME];
    printf("\n--- 查询病人信息 ---\n");
    printf("请输入就诊编号或姓名: ");
    readLine(keyword, MAX_NAME);

    int found = 0;
    Patient *cur = g_patientList;
    while (cur) {
        if (strcmp(cur->id, keyword) == 0 ||
            strcmp(cur->name, keyword) == 0) {
            printf("\n  就诊编号: %s\n", cur->id);
            printf("  姓    名: %s\n", cur->name);
            printf("  年    龄: %d\n", cur->age);
            printf("  性    别: %s\n", cur->gender);
            printf("  职    业: %s\n", cur->job);
            printf("  住    址: %s\n", cur->addr);
            found++;
        }
        cur = cur->next;
    }

    if (!found)
        printf("未找到匹配的病人信息。\n");
    else
        printf("共找到 %d 条匹配记录。\n", found);
}

/* ======================== 专家信息管理模块 ======================== */

/*
 * createDoctor — 创建专家节点
 * ------------------------------
 * 功能：分配内存并初始化一个专家结构体节点。
 *
 * @param id         工作编号（业务主键，如"D001"）
 * @param name       专家姓名
 * @param specialty  主攻方向（如"心血管内科"）
 * @param dept       所属科室（如"心内科"）
 * @param years      就职年数（从业年限）
 * @return 成功返回新节点指针，内存分配失败返回NULL
 */
static Doctor *createDoctor(const char *id, const char *name,
                            const char *specialty, const char *dept,
                            int years)
{
    Doctor *d = (Doctor *)malloc(sizeof(Doctor));
    if (!d) {
        printf("错误：内存分配失败！\n");
        return NULL;
    }
    strncpy(d->id, id, MAX_ID - 1);
    d->id[MAX_ID - 1] = '\0';
    strncpy(d->name, name, MAX_NAME - 1);
    d->name[MAX_NAME - 1] = '\0';
    strncpy(d->specialty, specialty, MAX_SPECIALTY - 1);
    d->specialty[MAX_SPECIALTY - 1] = '\0';
    strncpy(d->dept, dept, MAX_DEPT - 1);
    d->dept[MAX_DEPT - 1] = '\0';
    d->years = years;
    d->next = NULL;
    return d;
}

/*
 * findDoctor — 按工作编号查找专家
 * ----------------------------------
 * 功能：在专家链表中线性搜索指定编号的专家。
 *
 * @param id  要查找的工作编号
 * @return 找到返回节点指针，未找到返回NULL
 *
 * 时间复杂度：O(n)，n为专家总数
 */
static Doctor *findDoctor(const char *id)
{
    Doctor *cur = g_doctorList;
    while (cur) {
        if (strcmp(cur->id, id) == 0)
            return cur;
        cur = cur->next;
    }
    return NULL;
}

/*
 * addDoctor — 添加专家信息
 * ---------------------------
 * 功能：通过交互式界面收集专家信息，创建节点并尾插到链表。
 *
 * 交互流程：
 *   1. 输入工作编号 → 唯一性检查
 *   2. 依次输入姓名、主攻方向、所属科室、就职年数
 *   3. 创建节点并追加到链表尾部
 */
static void addDoctor(void)
{
    char id[MAX_ID], name[MAX_NAME], specialty[MAX_SPECIALTY];
    char dept[MAX_DEPT];
    int years;

    printf("\n--- 添加专家信息 ---\n");

    printf("请输入工作编号: ");
    readLine(id, MAX_ID);

    if (findDoctor(id)) {
        printf("错误：工作编号 '%s' 已存在！\n", id);
        return;
    }

    printf("请输入姓名: ");
    readLine(name, MAX_NAME);
    printf("请输入主攻方向: ");
    readLine(specialty, MAX_SPECIALTY);
    printf("请输入所属科室: ");
    readLine(dept, MAX_DEPT);
    printf("请输入就职年数: ");
    if (scanf("%d", &years) != 1) {
        printf("错误：年数输入无效！\n");
        clearInput();
        return;
    }
    clearInput();

    Doctor *newNode = createDoctor(id, name, specialty, dept, years);
    if (!newNode) return;

    if (!g_doctorList) {
        g_doctorList = newNode;
    } else {
        Doctor *tail = g_doctorList;
        while (tail->next)
            tail = tail->next;
        tail->next = newNode;
    }

    printf("专家信息添加成功！\n");
}

/*
 * modifyDoctor — 修改专家信息
 * ------------------------------
 * 功能：根据工作编号定位专家，允许选择修改指定字段。
 *
 * 设计说明：
 *   与 modifyPatient 采用相同的"先查后改"模式。
 *   工作编号作为主键不可修改。
 */
static void modifyDoctor(void)
{
    char id[MAX_ID];
    printf("\n--- 修改专家信息 ---\n");
    printf("请输入要修改的专家工作编号: ");
    readLine(id, MAX_ID);

    Doctor *d = findDoctor(id);
    if (!d) {
        printf("未找到编号为 '%s' 的专家！\n", id);
        return;
    }

    /*--- 展示当前信息 ---*/
    printf("\n当前专家信息：\n");
    printf("  编号: %s  姓名: %s\n", d->id, d->name);
    printf("  主攻方向: %s  科室: %s  就职年数: %d\n",
           d->specialty, d->dept, d->years);

    printf("\n请选择要修改的项目：\n");
    printf("  1. 姓名\n");
    printf("  2. 主攻方向\n");
    printf("  3. 所属科室\n");
    printf("  4. 就职年数\n");
    printf("  0. 取消\n");
    printf("请选择: ");

    int choice;
    if (scanf("%d", &choice) != 1) {
        clearInput();
        printf("输入无效！\n");
        return;
    }
    clearInput();

    char buf[200];
    switch (choice) {
    case 1:
        printf("请输入新姓名: ");
        readLine(buf, MAX_NAME);
        strncpy(d->name, buf, MAX_NAME - 1);
        d->name[MAX_NAME - 1] = '\0';
        printf("修改成功！\n");
        break;
    case 2:
        printf("请输入新主攻方向: ");
        readLine(buf, MAX_SPECIALTY);
        strncpy(d->specialty, buf, MAX_SPECIALTY - 1);
        d->specialty[MAX_SPECIALTY - 1] = '\0';
        printf("修改成功！\n");
        break;
    case 3:
        printf("请输入新所属科室: ");
        readLine(buf, MAX_DEPT);
        strncpy(d->dept, buf, MAX_DEPT - 1);
        d->dept[MAX_DEPT - 1] = '\0';
        printf("修改成功！\n");
        break;
    case 4:
        printf("请输入新就职年数: ");
        if (scanf("%d", &d->years) != 1) {
            printf("输入无效！\n");
            clearInput();
            return;
        }
        clearInput();
        printf("修改成功！\n");
        break;
    case 0:
        printf("已取消修改。\n");
        break;
    default:
        printf("无效选择！\n");
        break;
    }
}

/*
 * listDoctors — 浏览所有专家信息
 * ---------------------------------
 * 功能：遍历专家链表，以表格形式输出所有专家记录。
 */
static void listDoctors(void)
{
    printf("\n--- 专家信息列表 ---\n");

    if (!g_doctorList) {
        printf("暂无专家信息。\n");
        return;
    }

    printf("%-12s %-10s %-16s %-12s %-10s\n",
           "工作编号", "姓名", "主攻方向", "所属科室", "就职年数");
    printSeparator();

    int count = 0;
    Doctor *cur = g_doctorList;
    while (cur) {
        printf("%-12s %-10s %-16s %-12s %-10d\n",
               cur->id, cur->name, cur->specialty,
               cur->dept, cur->years);
        count++;
        cur = cur->next;
    }

    printSeparator();
    printf("共 %d 条专家记录\n", count);
}

/*
 * deleteDoctor — 删除专家信息
 * ------------------------------
 * 功能：根据工作编号查找并删除专家节点。
 *
 * 实现逻辑与 deletePatient 完全对称，
 * 包含二次确认和链表摘除操作。
 */
static void deleteDoctor(void)
{
    char id[MAX_ID];
    printf("\n--- 删除专家信息 ---\n");
    printf("请输入要删除的专家工作编号: ");
    readLine(id, MAX_ID);

    Doctor *cur = g_doctorList;
    Doctor *prev = NULL;

    while (cur) {
        if (strcmp(cur->id, id) == 0) {
            printf("确认删除专家 '%s'（%s）？(y/n): ",
                   cur->name, cur->id);
            char confirm[10];
            readLine(confirm, 10);
            if (confirm[0] != 'y' && confirm[0] != 'Y') {
                printf("已取消删除。\n");
                return;
            }

            if (prev)
                prev->next = cur->next;
            else
                g_doctorList = cur->next;

            free(cur);
            printf("专家信息删除成功！\n");
            return;
        }
        prev = cur;
        cur = cur->next;
    }

    printf("未找到编号为 '%s' 的专家！\n", id);
}

/*
 * searchDoctor — 查询专家信息
 * ------------------------------
 * 功能：支持按工作编号、姓名或科室进行查询。
 *
 * 与 searchPatient 不同之处：
 *   专家查询额外支持按科室查找——方便用户查找某个科室的所有专家。
 *   这是一个实用的业务功能，因为患者往往先确定科室再选医生。
 */
static void searchDoctor(void)
{
    char keyword[MAX_NAME];
    printf("\n--- 查询专家信息 ---\n");
    printf("请输入工作编号、姓名或科室: ");
    readLine(keyword, MAX_NAME);

    int found = 0;
    Doctor *cur = g_doctorList;
    while (cur) {
        if (strcmp(cur->id, keyword) == 0 ||
            strcmp(cur->name, keyword) == 0 ||
            strcmp(cur->dept, keyword) == 0) {
            printf("\n  工作编号: %s\n", cur->id);
            printf("  姓    名: %s\n", cur->name);
            printf("  主攻方向: %s\n", cur->specialty);
            printf("  所属科室: %s\n", cur->dept);
            printf("  就职年数: %d\n", cur->years);
            found++;
        }
        cur = cur->next;
    }

    if (!found)
        printf("未找到匹配的专家信息。\n");
    else
        printf("共找到 %d 条匹配记录。\n", found);
}

/* ======================== 预约登记管理模块 ======================== */

/*
 * createAppointment — 创建预约节点
 * ----------------------------------
 * 功能：分配内存并初始化一个预约结构体节点。
 *
 * @param id         预约编号（系统自增整数）
 * @param patientId  病人就诊编号（外键）
 * @param doctorId   专家工作编号（外键）
 * @param datetime   预约时间（字符串格式）
 * @param desc       病情描述
 * @param note       备注信息
 * @return 成功返回新节点指针，内存分配失败返回NULL
 */
static Appointment *createAppointment(int id, const char *patientId,
                                      const char *doctorId,
                                      const char *datetime,
                                      const char *desc,
                                      const char *note)
{
    Appointment *a = (Appointment *)malloc(sizeof(Appointment));
    if (!a) {
        printf("错误：内存分配失败！\n");
        return NULL;
    }
    a->id = id;
    strncpy(a->patientId, patientId, MAX_ID - 1);
    a->patientId[MAX_ID - 1] = '\0';
    strncpy(a->doctorId, doctorId, MAX_ID - 1);
    a->doctorId[MAX_ID - 1] = '\0';
    strncpy(a->datetime, datetime, MAX_DATE - 1);
    a->datetime[MAX_DATE - 1] = '\0';
    strncpy(a->desc, desc, MAX_DESC - 1);
    a->desc[MAX_DESC - 1] = '\0';
    strncpy(a->note, note, MAX_NOTE - 1);
    a->note[MAX_NOTE - 1] = '\0';
    a->next = NULL;
    return a;
}

/*
 * addAppointment — 添加预约登记
 * --------------------------------
 * 功能：创建新的预约记录。
 *
 * 业务规则：
 *   1. 病人编号必须已存在于病人链表中（参照完整性）
 *   2. 专家编号必须已存在于专家链表中（参照完整性）
 *   3. 预约编号由系统自动生成（g_nextAppointId++）
 *
 * 设计说明：
 *   预约编号使用全局自增计数器，而非手动输入。
 *   这保证了编号的唯一性和连续性，也简化了用户操作。
 *   从文件加载时，计数器会自动更新为已有最大编号+1。
 */
static void addAppointment(void)
{
    char patientId[MAX_ID], doctorId[MAX_ID];
    char datetime[MAX_DATE], desc[MAX_DESC], note[MAX_NOTE];

    printf("\n--- 预约登记 ---\n");

    printf("请输入病人就诊编号: ");
    readLine(patientId, MAX_ID);
    if (!findPatient(patientId)) {
        printf("错误：未找到编号为 '%s' 的病人！\n", patientId);
        return;
    }

    printf("请输入专家工作编号: ");
    readLine(doctorId, MAX_ID);
    if (!findDoctor(doctorId)) {
        printf("错误：未找到编号为 '%s' 的专家！\n", doctorId);
        return;
    }

    printf("请输入预约时间（如 2025-06-15 09:00）: ");
    readLine(datetime, MAX_DATE);
    printf("请输入病情描述: ");
    readLine(desc, MAX_DESC);
    printf("请输入备注（可留空）: ");
    readLine(note, MAX_NOTE);

    Appointment *newNode = createAppointment(
        g_nextAppointId++, patientId, doctorId, datetime, desc, note);
    if (!newNode) return;

    if (!g_appointList) {
        g_appointList = newNode;
    } else {
        Appointment *tail = g_appointList;
        while (tail->next)
            tail = tail->next;
        tail->next = newNode;
    }

    printf("预约登记成功！预约编号：%d\n", newNode->id);
}

/*
 * searchAppointment — 查询预约信息
 * ----------------------------------
 * 功能：支持按预约编号（数字）、病人编号或专家编号查询。
 *
 * 多键查询设计：
 *   用户输入的关键词同时与三个字段比较：
 *   · 预约编号：先用 atoi 转为整数，再与 cur->id 比较
 *   · 病人编号：字符串比较
 *   · 专家编号：字符串比较
 *
 * 关联显示：
 *   查询结果中会自动查找并显示病人姓名和专家姓名，
 *   而非仅显示编号——这提升了信息的可读性。
 *   如果关联实体已被删除，会显示"未知"。
 */
static void searchAppointment(void)
{
    char keyword[MAX_NAME];
    printf("\n--- 查询预约信息 ---\n");
    printf("请输入预约编号、病人编号或专家编号: ");
    readLine(keyword, MAX_NAME);

    int found = 0;
    int keywordId = atoi(keyword);  /* 尝试转为数字（预约编号） */

    Appointment *cur = g_appointList;
    while (cur) {
        if (cur->id == keywordId ||
            strcmp(cur->patientId, keyword) == 0 ||
            strcmp(cur->doctorId, keyword) == 0) {

            /*--- 关联查询：获取病人和专家姓名 ---*/
            Patient *p = findPatient(cur->patientId);
            Doctor  *d = findDoctor(cur->doctorId);

            printf("\n  预约编号: %d\n", cur->id);
            printf("  病    人: %s（%s）\n",
                   p ? p->name : "未知", cur->patientId);
            printf("  专    家: %s（%s）\n",
                   d ? d->name : "未知", cur->doctorId);
            printf("  预约时间: %s\n", cur->datetime);
            printf("  病情描述: %s\n", cur->desc);
            printf("  备    注: %s\n", cur->note);
            found++;
        }
        cur = cur->next;
    }

    if (!found)
        printf("未找到匹配的预约信息。\n");
    else
        printf("共找到 %d 条匹配记录。\n", found);
}

/*
 * listAppointments — 浏览所有预约信息
 * --------------------------------------
 * 功能：遍历预约链表，以表格形式输出所有预约记录。
 */
static void listAppointments(void)
{
    printf("\n--- 预约信息列表 ---\n");

    if (!g_appointList) {
        printf("暂无预约信息。\n");
        return;
    }

    printf("%-8s %-12s %-12s %-18s %-30s\n",
           "预约号", "病人编号", "专家编号", "预约时间", "病情描述");
    printSeparator();

    int count = 0;
    Appointment *cur = g_appointList;
    while (cur) {
        printf("%-8d %-12s %-12s %-18s %-30s\n",
               cur->id, cur->patientId, cur->doctorId,
               cur->datetime, cur->desc);
        count++;
        cur = cur->next;
    }

    printSeparator();
    printf("共 %d 条预约记录\n", count);
}

/* ======================== 数据持久化模块 ======================== */

/*
 * 数据持久化设计说明
 * ====================
 * 本系统使用纯文本文件存储数据，采用 '|' 作为字段分隔符。
 *
 * 文件格式示例（patients.dat）：
 *   P2025001|张三|35|男|工程师|北京市朝阳区建国路88号
 *   P2025002|李四|28|女|教师|上海市浦东新区世纪大道100号
 *
 * 设计决策：
 *   1. 使用 '|' 而非 ',' 分隔——因为住址等字段可能包含逗号
 *   2. 使用文本格式而非二进制——便于人工查看和调试
 *   3. 每次子菜单操作后自动保存——确保数据不丢失
 *   4. 加载时使用带宽度限制的 sscanf——防止格式异常导致溢出
 *
 * 持久化策略：
 *   · 保存时机：每次增删改操作后自动保存 + 用户手动保存
 *   · 加载时机：程序启动时（正常模式）
 *   · 文件不存在时静默处理（首次运行正常）
 */

/*
 * savePatients — 保存病人数据到文件
 * -------------------------------------
 * 功能：将病人链表序列化为 '|' 分隔的文本文件。
 *
 * 文件格式：编号|姓名|年龄|性别|职业|住址
 * 每条记录占一行，末尾以 '\n' 结束。
 */
static void savePatients(void)
{
    FILE *fp = fopen(FILE_PATIENTS, "w");
    if (!fp) {
        printf("警告：无法打开病人数据文件进行写入！\n");
        return;
    }

    Patient *cur = g_patientList;
    while (cur) {
        fprintf(fp, "%s|%s|%d|%s|%s|%s\n",
                cur->id, cur->name, cur->age,
                cur->gender, cur->job, cur->addr);
        cur = cur->next;
    }

    fclose(fp);
}

/*
 * loadPatients — 从文件加载病人数据
 * -------------------------------------
 * 功能：解析 '|' 分隔的文本文件，重建病人链表。
 *
 * 安全措施：
 *   · 使用带宽度限制的 sscanf 格式（SCANF_* 宏）
 *   · 仅当所有字段都成功解析（返回值==6）时才创建节点
 *   · 文件不存在时静默返回（首次运行场景）
 *
 * 注意：加载使用尾插法，保持文件中的记录顺序。
 */
static void loadPatients(void)
{
    FILE *fp = fopen(FILE_PATIENTS, "r");
    if (!fp) return;  /* 文件不存在时不报错，首次运行时正常 */

    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        char id[MAX_ID], name[MAX_NAME], gender[MAX_GENDER];
        char job[MAX_JOB], addr[MAX_ADDR];
        int age;

        /*--- 带宽度限制的字段解析，防止缓冲区溢出 ---*/
        if (sscanf(line,
                   SCANF_ID "|" SCANF_NAME "|%d|"
                   SCANF_GENDER "|" SCANF_JOB "|" SCANF_ADDR,
                   id, name, &age, gender, job, addr) == 6) {
            Patient *p = createPatient(id, name, age, gender, job, addr);
            if (p) {
                if (!g_patientList) {
                    g_patientList = p;
                } else {
                    Patient *tail = g_patientList;
                    while (tail->next)
                        tail = tail->next;
                    tail->next = p;
                }
            }
        }
    }

    fclose(fp);
}

/*
 * saveDoctors — 保存专家数据到文件
 * ------------------------------------
 * 文件格式：编号|姓名|主攻方向|所属科室|就职年数
 */
static void saveDoctors(void)
{
    FILE *fp = fopen(FILE_DOCTORS, "w");
    if (!fp) {
        printf("警告：无法打开专家数据文件进行写入！\n");
        return;
    }

    Doctor *cur = g_doctorList;
    while (cur) {
        fprintf(fp, "%s|%s|%s|%s|%d\n",
                cur->id, cur->name, cur->specialty,
                cur->dept, cur->years);
        cur = cur->next;
    }

    fclose(fp);
}

/*
 * loadDoctors — 从文件加载专家数据
 * ------------------------------------
 * 使用带宽度限制的 sscanf 格式防止缓冲区溢出。
 */
static void loadDoctors(void)
{
    FILE *fp = fopen(FILE_DOCTORS, "r");
    if (!fp) return;

    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        char id[MAX_ID], name[MAX_NAME], specialty[MAX_SPECIALTY];
        char dept[MAX_DEPT];
        int years;

        if (sscanf(line,
                   SCANF_ID "|" SCANF_NAME "|" SCANF_SPECIALTY "|"
                   SCANF_DEPT "|%d",
                   id, name, specialty, dept, &years) == 5) {
            Doctor *d = createDoctor(id, name, specialty, dept, years);
            if (d) {
                if (!g_doctorList) {
                    g_doctorList = d;
                } else {
                    Doctor *tail = g_doctorList;
                    while (tail->next)
                        tail = tail->next;
                    tail->next = d;
                }
            }
        }
    }

    fclose(fp);
}

/*
 * saveAppointments — 保存预约数据到文件
 * ----------------------------------------
 * 文件格式：预约编号|病人编号|专家编号|预约时间|病情描述|备注
 */
static void saveAppointments(void)
{
    FILE *fp = fopen(FILE_APPOINTS, "w");
    if (!fp) {
        printf("警告：无法打开预约数据文件进行写入！\n");
        return;
    }

    Appointment *cur = g_appointList;
    while (cur) {
        fprintf(fp, "%d|%s|%s|%s|%s|%s\n",
                cur->id, cur->patientId, cur->doctorId,
                cur->datetime, cur->desc, cur->note);
        cur = cur->next;
    }

    fclose(fp);
}

/*
 * loadAppointments — 从文件加载预约数据
 * ----------------------------------------
 * 特殊处理：
 *   加载完成后需要更新 g_nextAppointId 计数器，
 *   确保新预约的编号不会与已有编号冲突。
 *   通过扫描所有已加载的预约编号，取最大值+1。
 */
static void loadAppointments(void)
{
    FILE *fp = fopen(FILE_APPOINTS, "r");
    if (!fp) return;

    char line[1024];
    while (fgets(line, sizeof(line), fp)) {
        int id;
        char patientId[MAX_ID], doctorId[MAX_ID];
        char datetime[MAX_DATE], desc[MAX_DESC], note[MAX_NOTE];

        if (sscanf(line,
                   "%d|" SCANF_ID "|" SCANF_ID "|" SCANF_DATE "|"
                   SCANF_DESC "|" SCANF_NOTE,
                   &id, patientId, doctorId, datetime, desc, note) == 6) {
            Appointment *a = createAppointment(
                id, patientId, doctorId, datetime, desc, note);
            if (a) {
                if (!g_appointList) {
                    g_appointList = a;
                } else {
                    Appointment *tail = g_appointList;
                    while (tail->next)
                        tail = tail->next;
                    tail->next = a;
                }
                /*--- 更新自增计数器，避免编号冲突 ---*/
                if (id >= g_nextAppointId)
                    g_nextAppointId = id + 1;
            }
        }
    }

    fclose(fp);
}

/*
 * saveAll — 保存所有数据到文件
 * --------------------------------
 * 依次保存三类实体数据。调用顺序无关紧要，
 * 因为三个文件互相独立。
 */
static void saveAll(void)
{
    savePatients();
    saveDoctors();
    saveAppointments();
}

/*
 * loadAll — 从文件加载所有数据
 * --------------------------------
 * 依次加载三类实体数据。
 */
static void loadAll(void)
{
    loadPatients();
    loadDoctors();
    loadAppointments();
}

/* ======================== 内存释放模块 ======================== */

/*
 * freeAll — 释放所有链表内存
 * ------------------------------
 * 功能：遍历三个链表，逐个释放节点内存。
 *
 * 调用时机：程序退出前（main函数的return之前）
 *
 * 释放模式：
 *   使用"保存next→释放当前→前进"的经典三步法，
 *   避免释放当前节点后无法访问next指针。
 *
 * 注意：虽然操作系统会在进程退出时回收所有内存，
 *       显式释放是良好的编程习惯，也有助于用 Valgrind
 *       等工具检测真正的内存泄漏。
 */
static void freeAll(void)
{
    /*--- 释放病人链表 ---*/
    Patient *p = g_patientList;
    while (p) {
        Patient *tmp = p;
        p = p->next;
        free(tmp);
    }
    g_patientList = NULL;

    /*--- 释放专家链表 ---*/
    Doctor *d = g_doctorList;
    while (d) {
        Doctor *tmp = d;
        d = d->next;
        free(tmp);
    }
    g_doctorList = NULL;

    /*--- 释放预约链表 ---*/
    Appointment *a = g_appointList;
    while (a) {
        Appointment *tmp = a;
        a = a->next;
        free(tmp);
    }
    g_appointList = NULL;
}

/* ======================== 测试数据模块 ======================== */

/*
 * loadTestData — 加载预设测试数据
 * ----------------------------------
 * 功能：快速填充5条病人、5条专家、5条预约的测试数据。
 *
 * 使用场景：
 *   程序启动时选择"测试模式"会调用此函数。
 *   适用于首次体验系统功能、演示、或调试场景，
 *   免去手动逐条录入的麻烦。
 *
 * 数据设计：
 *   测试数据模拟了真实的看病预约场景——
 *   不同年龄、职业的病人预约不同科室的专家，
 *   病情描述也贴近实际。
 */
static void loadTestData(void)
{
    /*--- 创建5条病人测试数据 ---*/
    Patient *p1 = createPatient("P2025001", "张三", 35, "男", "工程师", "北京市朝阳区建国路88号");
    Patient *p2 = createPatient("P2025002", "李四", 28, "女", "教师", "上海市浦东新区世纪大道100号");
    Patient *p3 = createPatient("P2025003", "王五", 52, "男", "会计", "广州市天河区体育西路120号");
    Patient *p4 = createPatient("P2025004", "赵六", 45, "女", "护士", "深圳市南山区科技园路58号");
    Patient *p5 = createPatient("P2025005", "孙七", 60, "男", "退休", "成都市武侯区人民南路四段3号");

    /*--- 尾插法构建病人链表 ---*/
    Patient *pList[] = {p1, p2, p3, p4, p5};
    for (int i = 0; i < 5; i++) {
        if (!g_patientList) {
            g_patientList = pList[i];
        } else {
            Patient *tail = g_patientList;
            while (tail->next) tail = tail->next;
            tail->next = pList[i];
        }
    }

    /*--- 创建5条专家测试数据 ---*/
    Doctor *d1 = createDoctor("D001", "刘心怡", "心血管内科", "心内科", 15);
    Doctor *d2 = createDoctor("D002", "陈明远", "骨科微创手术", "骨科", 20);
    Doctor *d3 = createDoctor("D003", "杨思琪", "神经内科", "神经科", 12);
    Doctor *d4 = createDoctor("D004", "黄海涛", "消化系统疾病", "消化科", 8);
    Doctor *d5 = createDoctor("D005", "周雨晴", "儿科常见病", "儿科", 10);

    Doctor *dList[] = {d1, d2, d3, d4, d5};
    for (int i = 0; i < 5; i++) {
        if (!g_doctorList) {
            g_doctorList = dList[i];
        } else {
            Doctor *tail = g_doctorList;
            while (tail->next) tail = tail->next;
            tail->next = dList[i];
        }
    }

    /*--- 创建5条预约测试数据 ---*/
    Appointment *a1 = createAppointment(1, "P2025001", "D001",
        "2025-06-15 09:00", "胸闷气短，心悸两周", "建议做心电图检查");
    Appointment *a2 = createAppointment(2, "P2025002", "D003",
        "2025-06-16 14:00", "反复头痛一个月，伴眩晕", "需做脑部CT");
    Appointment *a3 = createAppointment(3, "P2025003", "D002",
        "2025-06-17 10:30", "右膝关节疼痛半年，上下楼梯加重", "带既往X光片");
    Appointment *a4 = createAppointment(4, "P2025004", "D004",
        "2025-06-18 08:30", "胃部不适，饭后胀痛", "空腹就诊");
    Appointment *a5 = createAppointment(5, "P2025005", "D005",
        "2025-06-19 15:00", "孙子发热三天，体温38.5°C", "带体温记录");

    Appointment *aList[] = {a1, a2, a3, a4, a5};
    for (int i = 0; i < 5; i++) {
        if (!g_appointList) {
            g_appointList = aList[i];
        } else {
            Appointment *tail = g_appointList;
            while (tail->next) tail = tail->next;
            tail->next = aList[i];
        }
    }

    g_nextAppointId = 6;  /* 更新预约编号计数器为已有最大值+1 */

    printf("测试数据加载完成！\n");
    printf("  - 病人数据：5条\n");
    printf("  - 专家数据：5条\n");
    printf("  - 预约数据：5条\n");
}

/* ======================== 菜单模块 ======================== */

/*
 * 菜单系统设计说明
 * ==================
 * 采用多级菜单驱动的交互模式：
 *
 *   主菜单
 *   ├── 1. 病人信息管理（子菜单）
 *   │   ├── 1. 添加病人信息
 *   │   ├── 2. 修改病人信息
 *   │   ├── 3. 浏览病人信息
 *   │   ├── 4. 删除病人信息
 *   │   ├── 5. 查询病人信息
 *   │   └── 0. 返回主菜单
 *   ├── 2. 专家信息管理（子菜单）
 *   ├── 3. 预约管理（子菜单）
 *   ├── 4. 保存所有数据
 *   └── 0. 退出系统
 *
 * 子菜单特性：
 *   · 输入非数字时自动清空缓冲区并提示重新输入（容错处理）
 *   · 每次操作后自动保存对应数据（即时持久化）
 *   · 选择0返回上级菜单
 */

/*
 * patientMenu — 病人信息管理子菜单
 * -----------------------------------
 * 功能：提供病人信息的增删改查操作入口。
 *
 * 操作映射：
 *   1→addPatient  2→modifyPatient  3→listPatients
 *   4→deletePatient  5→searchPatient  0→return
 */
static void patientMenu(void)
{
    int choice;
    while (1) {
        printf("\n");
        printSeparator();
        printf("  病人信息管理\n");
        printSeparator();
        printf("  1. 添加病人信息\n");
        printf("  2. 修改病人信息\n");
        printf("  3. 浏览病人信息\n");
        printf("  4. 删除病人信息\n");
        printf("  5. 查询病人信息\n");
        printf("  0. 返回主菜单\n");
        printSeparator();
        printf("请选择: ");

        if (scanf("%d", &choice) != 1) {
            clearInput();
            printf("输入无效，请重新选择！\n");
            continue;
        }
        clearInput();

        switch (choice) {
        case 1: addPatient();    break;
        case 2: modifyPatient(); break;
        case 3: listPatients();  break;
        case 4: deletePatient(); break;
        case 5: searchPatient(); break;
        case 0: return;
        default: printf("无效选择，请重新输入！\n"); break;
        }

        /*--- 操作后自动保存，确保数据持久化 ---*/
        savePatients();
    }
}

/*
 * doctorMenu — 专家信息管理子菜单
 * ----------------------------------
 * 功能：提供专家信息的增删改查操作入口。
 */
static void doctorMenu(void)
{
    int choice;
    while (1) {
        printf("\n");
        printSeparator();
        printf("  专家信息管理\n");
        printSeparator();
        printf("  1. 添加专家信息\n");
        printf("  2. 修改专家信息\n");
        printf("  3. 浏览专家信息\n");
        printf("  4. 删除专家信息\n");
        printf("  5. 查询专家信息\n");
        printf("  0. 返回主菜单\n");
        printSeparator();
        printf("请选择: ");

        if (scanf("%d", &choice) != 1) {
            clearInput();
            printf("输入无效，请重新选择！\n");
            continue;
        }
        clearInput();

        switch (choice) {
        case 1: addDoctor();    break;
        case 2: modifyDoctor(); break;
        case 3: listDoctors();  break;
        case 4: deleteDoctor(); break;
        case 5: searchDoctor(); break;
        case 0: return;
        default: printf("无效选择，请重新输入！\n"); break;
        }

        saveDoctors();
    }
}

/*
 * appointMenu — 预约管理子菜单
 * -------------------------------
 * 功能：提供预约登记和查询操作入口。
 *
 * 注意：预约不支持修改和删除——
 *   这是业务设计决策：预约记录代表已发生的医疗行为，
 *   修改或删除会导致历史记录不完整。
 */
static void appointMenu(void)
{
    int choice;
    while (1) {
        printf("\n");
        printSeparator();
        printf("  预约管理\n");
        printSeparator();
        printf("  1. 预约登记\n");
        printf("  2. 查询预约\n");
        printf("  3. 浏览所有预约\n");
        printf("  0. 返回主菜单\n");
        printSeparator();
        printf("请选择: ");

        if (scanf("%d", &choice) != 1) {
            clearInput();
            printf("输入无效，请重新选择！\n");
            continue;
        }
        clearInput();

        switch (choice) {
        case 1: addAppointment();    break;
        case 2: searchAppointment(); break;
        case 3: listAppointments();  break;
        case 0: return;
        default: printf("无效选择，请重新输入！\n"); break;
        }

        saveAppointments();
    }
}

/* ======================== 主函数 ======================== */

/*
 * main — 程序入口
 * -----------------
 * 功能：系统初始化 + 主菜单循环。
 *
 * 整体流程概述：
 *   ┌─────────────────────────────────────────┐
 *   │  1. 显示系统标题                         │
 *   │  2. 选择启动模式（正常/测试）             │
 *   │     · 正常模式：从文件加载数据            │
 *   │     · 测试模式：加载预设测试数据          │
 *   │  3. 进入主菜单循环                       │
 *   │     · 1 → 病人信息管理子菜单             │
 *   │     · 2 → 专家信息管理子菜单             │
 *   │     · 3 → 预约管理子菜单                 │
 *   │     · 4 → 手动保存所有数据               │
 *   │     · 0 → 保存数据 → 释放内存 → 退出     │
 *   └─────────────────────────────────────────┘
 *
 * 输入容错：
 *   主循环和子菜单都对 scanf 的返回值做了检查，
 *   非数字输入会被清空缓冲区并提示重新输入，
 *   避免了常见的"死循环"bug。
 */
int main(void)
{
    int choice;

    printTitle();

    /*--- 启动模式选择 ---*/
    printf("\n请选择启动模式：\n");
    printf("  1. 正常启动（从文件加载数据）\n");
    printf("  2. 测试模式（加载示例数据）\n");
    printf("请选择: ");

    if (scanf("%d", &choice) != 1) {
        clearInput();
        choice = 1;  /* 输入异常时默认正常启动 */
    }
    clearInput();

    if (choice == 2) {
        loadTestData();
    } else {
        loadAll();
        printf("数据加载完成。\n");
    }

    /*--- 主菜单循环 ---*/
    while (1) {
        printf("\n");
        printSeparator();
        printf("          主菜单\n");
        printSeparator();
        printf("  1. 病人信息管理\n");
        printf("  2. 专家信息管理\n");
        printf("  3. 预约管理\n");
        printf("  4. 保存所有数据\n");
        printf("  0. 退出系统\n");
        printSeparator();
        printf("请选择: ");

        if (scanf("%d", &choice) != 1) {
            clearInput();
            printf("输入无效，请重新选择！\n");
            continue;
        }
        clearInput();

        switch (choice) {
        case 1:
            patientMenu();
            break;
        case 2:
            doctorMenu();
            break;
        case 3:
            appointMenu();
            break;
        case 4:
            saveAll();
            printf("所有数据已保存到文件。\n");
            break;
        case 0:
            /*--- 退出前的清理工作：保存数据 + 释放内存 ---*/
            saveAll();
            freeAll();
            printf("数据已保存，感谢使用，再见！\n");
            return 0;
        default:
            printf("无效选择，请重新输入！\n");
            break;
        }
    }

    return 0;
}
