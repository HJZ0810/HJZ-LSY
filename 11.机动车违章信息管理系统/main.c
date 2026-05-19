/**
 * ┌──────────────────────────────────────────────────────────────────────────┐
 * │                                                                          │
 * │   ███╗   ███╗ ██████╗ ██████╗  ██████╗ ██████╗ ███████╗                │
 * │   ████╗ ████║██╔═══██╗██╔══██╗██╔═══██╗██╔══██╗██╔════╝                │
 * │   ██╔████╔██║██║   ██║██████╔╝██║   ██║██████╔╝███████╗                │
 * │   ██║╚██╔╝██║██║   ██║██╔══██╗██║   ██║██╔═══╝ ╚════██║                │
 * │   ██║ ╚═╝ ██║╚██████╔╝██║  ██║╚██████╔╝██║     ███████║                │
 * │   ╚═╝     ╚═╝ ╚═════╝ ╚═╝  ╚═╝ ╚═════╝ ╚═╝     ╚══════╝                │
 * │                                                                          │
 * │   机动车违章信息管理系统  ·  Motor Vehicle Violation Management System   │
 * │                                                                          │
 * ├──────────────────────────────────────────────────────────────────────────┤
 * │                                                                          │
 * │  项目名称：机动车违章信息管理系统                                          │
 * │  功能描述：管理机动车信息、驾驶员信息和交通违章信息                          │
 * │  数据结构：三条独立的单链表（机动车链表、驾驶员链表、违章链表）              │
 * │  持久化  ：文本文件存储（管道符 '|' 分隔字段）                             │
 * │  编译标准：C99                                                           │
 * │                                                                          │
 * │  作者：惠俊卓
 * │  学号：424123888888                                                  │
 * │  班级：华信竞赛队A部
 * │  审核：HuiJunzhuo
 * │  学年学期：2025-2026学年第二学期算法复习
 * │                                                                          │
 * ├──────────────────────────────────────────────────────────────────────────┤
 * │                                                                          │
 * │  架构概览：                                                              │
 * │  ┌─────────────┐    ┌─────────────┐    ┌──────────────┐                 │
 * │  │  机动车链表  │    │  驾驶员链表  │    │   违章链表    │                 │
 * │  │  Vehicle*   │    │  Driver*    │    │  Violation*  │                 │
 * │  └──────┬──────┘    └──────┬──────┘    └──────┬───────┘                 │
 * │         │                  │                  │                          │
 * │         └──────── ─ ─ ─ ─ ┼ ─ ─ ─ ─ ─ ─ ─ ─ ─┘                         │
 * │                            │                                             │
 * │                      关联关系：                                           │
 * │                      Violation.plate   → Vehicle.plate                   │
 * │                      Violation.driverId → Driver.idCard                  │
 * │                                                                          │
 * └──────────────────────────────────────────────────────────────────────────┘
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>


/* ========================================================================== */
/*                                                                            */
/*                        宏定义与常量                                        */
/*                                                                            */
/*  设计说明：                                                                */
/*  - MAX_STR (64字节)：适用于车牌号、姓名、身份证号等常规字段                 */
/*  - MAX_DESC (128字节)：违章描述可能较长，给予更大空间                       */
/*  - 文件名常量：数据持久化的目标文件路径，程序运行目录下自动创建              */
/*                                                                            */
/* ========================================================================== */

#define MAX_STR       64      /*--- 通用字符串最大长度 ---*/
#define MAX_DESC      128     /*--- 违章描述最大长度 ---*/
#define FILE_VEHICLE  "vehicles.dat"    /*--- 机动车数据文件路径 ---*/
#define FILE_DRIVER   "drivers.dat"     /*--- 驾驶员数据文件路径 ---*/
#define FILE_VIOLATION "violations.dat" /*--- 违章数据文件路径 ---*/


/* ========================================================================== */
/*                                                                            */
/*                         数据结构定义                                       */
/*                                                                            */
/*  设计思路：                                                                */
/*  本系统采用三条独立的单链表分别存储机动车、驾驶员、违章三类数据。            */
/*  它们之间的关联关系通过"外键"字段实现（非指针引用），即：                    */
/*    - Violation.plate   关联 Vehicle.plate   （通过车牌号关联）             */
/*    - Violation.driverId 关联 Driver.idCard  （通过身份证号关联）           */
/*                                                                            */
/*  为什么选择单链表而非数组？                                                 */
/*  - 链表天然支持动态增删，无需预分配固定大小                                 */
/*  - 插入/删除操作 O(1)（头插法），适合频繁变更的管理系统                     */
/*  - 代价是查找效率 O(n)，但数据量较小时可接受                               */
/*                                                                            */
/* ========================================================================== */

/**
 * 机动车信息节点（Vehicle）
 *
 * 使用单链表存储，每个节点包含一辆机动车的完整信息。
 * 以车牌号（plate）作为唯一主键，不允许重复。
 *
 * 字段说明：
 *   plate     - 车牌号，如"京A12345"，系统内的唯一标识
 *   vin       - 车架号（VIN码），17位车辆识别代码
 *   brand     - 品牌，如"大众"、"丰田"
 *   model     - 型号，如"帕萨特"、"凯美瑞"
 *   color     - 颜色，如"黑色"、"白色"
 *   type      - 车辆类型，如"轿车"、"SUV"、"货车"
 *   prodDate  - 出厂时间，格式"YYYY-MM-DD"
 *   regDate   - 登记时间，格式"YYYY-MM-DD"
 *   ownerName - 车主姓名
 *   ownerId   - 车主身份证号（18位）
 *   next      - 链表指针，指向下一个节点
 */
typedef struct Vehicle {
    char plate[MAX_STR];        /* 车牌号（主键） */
    char vin[MAX_STR];          /* 车架号 */
    char brand[MAX_STR];        /* 品牌 */
    char model[MAX_STR];        /* 型号 */
    char color[MAX_STR];        /* 颜色 */
    char type[MAX_STR];         /* 车辆类型 */
    char prodDate[MAX_STR];     /* 出厂时间 */
    char regDate[MAX_STR];      /* 登记时间 */
    char ownerName[MAX_STR];    /* 车主姓名 */
    char ownerId[MAX_STR];      /* 车主身份证号 */
    struct Vehicle *next;       /* 链表后继指针 */
} Vehicle;

/**
 * 驾驶员信息节点（Driver）
 *
 * 使用单链表存储，每个节点包含一名驾驶员的完整信息。
 * 以身份证号（idCard）作为唯一主键，不允许重复。
 *
 * 字段说明：
 *   name         - 姓名
 *   age          - 年龄
 *   gender       - 性别，取值"男"或"女"
 *   idCard       - 身份证号（18位），系统内的唯一标识
 *   licenseType  - 驾驶证类型，如"A1"、"B1"、"C1"
 *   obtainDate   - 驾驶证获得时间，格式"YYYY-MM-DD"
 *   next         - 链表指针，指向下一个节点
 */
typedef struct Driver {
    char name[MAX_STR];         /* 姓名 */
    int  age;                   /* 年龄 */
    char gender[MAX_STR];       /* 性别 */
    char idCard[MAX_STR];       /* 身份证号（主键） */
    char licenseType[MAX_STR];  /* 驾驶证类型 */
    char obtainDate[MAX_STR];   /* 获得时间 */
    struct Driver *next;        /* 链表后继指针 */
} Driver;

/**
 * 违章信息节点（Violation）
 *
 * 使用单链表存储，每个节点包含一条违章记录。
 * 通过 plate 和 driverId 两个"外键"分别关联机动车链表和驾驶员链表，
 * 实现"哪辆车"和"谁驾驶"的关联查询。
 *
 * 字段说明：
 *   plate       - 关联车牌号（外键 → Vehicle.plate）
 *   driverId    - 关联驾驶员身份证号（外键 → Driver.idCard）
 *   time        - 违章时间，格式"YYYY-MM-DD HH:MM"
 *   location    - 违章地点
 *   description - 违章描述，如"超速行驶"、"闯红灯"
 *   handled     - 处理状态：0=未处理，1=已处理
 *   next        - 链表指针，指向下一个节点
 */
typedef struct Violation {
    char plate[MAX_STR];        /* 关联车牌号 */
    char driverId[MAX_STR];     /* 关联驾驶员身份证号 */
    char time[MAX_STR];         /* 违章时间 */
    char location[MAX_STR];     /* 违章地点 */
    char description[MAX_DESC]; /* 违章描述 */
    int  handled;               /* 是否已处理：0=未处理，1=已处理 */
    struct Violation *next;     /* 链表后继指针 */
} Violation;


/* ========================================================================== */
/*                                                                            */
/*                         全局链表头指针                                      */
/*                                                                            */
/*  使用 static 修饰，限制作用域为本文件，避免外部意外访问。                    */
/*  初始化为 NULL 表示链表为空，程序启动时从文件加载或由测试数据填充。          */
/*                                                                            */
/* ========================================================================== */

static Vehicle   *g_vehicleHead   = NULL;  /* 机动车链表头指针 */
static Driver    *g_driverHead    = NULL;  /* 驾驶员链表头指针 */
static Violation *g_violationHead = NULL;  /* 违章链表头指针 */


/* ========================================================================== */
/*                                                                            */
/*                           工具函数                                         */
/*                                                                            */
/*  这些是基础设施函数，提供统一的输入输出接口：                                */
/*  - clearInput()  : 清空 stdin 缓冲区残留字符                               */
/*  - readLine()    : 安全读取一行字符串，自动去除换行符                       */
/*  - readInt()     : 安全读取整数，带输入验证和重试                           */
/*  - printSeparator() / printTitle() : 格式化输出辅助                        */
/*                                                                            */
/* ========================================================================== */

/**
 * 清空输入缓冲区
 *
 * 场景：scanf 系列函数在读取后会在缓冲区留下换行符 '\n'，
 *       后续 fgets 会误读到这个残留字符导致跳过输入。
 *       本函数丢弃缓冲区中直到下一个换行符或 EOF 的所有字符。
 *
 * 复杂度：O(n)，n 为缓冲区中残留字符数
 */
static void clearInput(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

/**
 * 安全读取一行字符串（去除末尾换行符）
 *
 * 设计要点：
 *   1. 使用 fgets 替代 gets，防止缓冲区溢出（gets 已被 C11 废弃）
 *   2. 自动去除 fgets 保留的末尾换行符 '\n'
 *   3. 当输入超过缓冲区大小时，自动清空残留字符防止下次读取异常
 *
 * @param prompt  提示信息，显示在输入前
 * @param buf     目标缓冲区，读取结果写入此处
 * @param size    缓冲区大小（含 '\0' 终止符），推荐传 sizeof(buf)
 */
static void readLine(const char *prompt, char *buf, int size)
{
    printf("%s", prompt);
    if (fgets(buf, size, stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            /*--- 正常情况：输入未超长，去掉末尾换行符 ---*/
            buf[len - 1] = '\0';
        } else if (len > 0) {
            /*--- 异常情况：输入超长，缓冲区中还有残留字符，需要清空 ---*/
            clearInput();
        }
    }
}

/**
 * 安全读取整数
 *
 * 使用 scanf 循环读取直到获得合法整数。
 * 当用户输入非数字字符时，清空缓冲区并提示重新输入，
 * 避免因非法输入导致程序死循环。
 *
 * @param prompt  提示信息
 * @return        读取到的合法整数值
 */
static int readInt(const char *prompt)
{
    int val;
    printf("%s", prompt);
    while (scanf("%d", &val) != 1) {
        printf("输入无效，请重新输入整数：");
        clearInput();
    }
    clearInput();
    return val;
}

/**
 * 打印分隔线（Unicode 制表符，视觉效果优于 ASCII 横线）
 */
static void printSeparator(void)
{
    printf("────────────────────────────────────────────────────\n");
}

/**
 * 打印带格式的标题栏
 *
 * @param title  标题文本
 */
static void printTitle(const char *title)
{
    printf("\n");
    printSeparator();
    printf("  %s\n", title);
    printSeparator();
}


/* ========================================================================== */
/*                                                                            */
/*                        文件读写函数                                        */
/*                                                                            */
/*  持久化策略：                                                              */
/*  - 采用纯文本格式存储，字段间以 '|' 分隔，每行一条记录                     */
/*  - 选择 '|' 而非 ',' 作为分隔符，因为数据中可能包含逗号                     */
/*  - 写入时直接覆盖整个文件（write模式 "w"），保证数据一致性                  */
/*  - 加载时逐行解析，使用 sscanf 的 %63[^|] 宽度限定符防止缓冲区溢出         */
/*  - 文件不存在时静默返回（首次运行场景）                                     */
/*                                                                            */
/*  头插法说明：                                                              */
/*  加载文件时使用"头插法"构建链表，即新节点总是插入到链表头部。               */
/*  这意味着链表中的顺序与文件中的顺序相反（文件最后读取的记录在链表头部）。   */
/*  头插法的优势是插入操作 O(1)，无需遍历到链表尾部。                          */
/*                                                                            */
/* ========================================================================== */

/**
 * 保存机动车链表到文件
 *
 * 文件格式（每行一条）：
 *   车牌号|车架号|品牌|型号|颜色|类型|出厂时间|登记时间|车主|车主身份证号
 *
 * 遍历整个链表，使用 fprintf 按格式写入文件。
 * 写入失败时输出错误提示但不终止程序。
 */
static void saveVehicles(void)
{
    FILE *fp = fopen(FILE_VEHICLE, "w");
    if (!fp) {
        printf("错误：无法打开文件 %s 进行写入！\n", FILE_VEHICLE);
        return;
    }
    Vehicle *p = g_vehicleHead;
    while (p) {
        fprintf(fp, "%s|%s|%s|%s|%s|%s|%s|%s|%s|%s\n",
                p->plate, p->vin, p->brand, p->model, p->color,
                p->type, p->prodDate, p->regDate, p->ownerName, p->ownerId);
        p = p->next;
    }
    fclose(fp);
}

/**
 * 从文件加载机动车链表
 *
 * 加载策略：
 *   1. 以只读模式打开文件，文件不存在时直接返回（首次运行场景）
 *   2. 逐行读取文件内容到 line 缓冲区（1024字节，足够容纳一行完整记录）
 *   3. 使用 sscanf + %63[^|] 格式限定符安全解析各字段，防止缓冲区溢出
 *   4. 解析成功（返回值 >= 10）的记录通过头插法加入链表
 *   5. 解析失败的记录跳过并释放内存，保证程序健壮性
 *
 * 复杂度：O(n)，n 为文件中的记录数
 */
static void loadVehicles(void)
{
    FILE *fp = fopen(FILE_VEHICLE, "r");
    if (!fp) return;  /*--- 文件不存在时静默返回，属于正常情况 ---*/

    char line[1024];
    while (fgets(line, sizeof(line), fp)) {
        Vehicle *v = (Vehicle *)calloc(1, sizeof(Vehicle));
        if (!v) continue;

        /*
         * sscanf 返回值 = 成功匹配的字段数
         * %63[^|] 表示读取最多63个非'|'字符（留1字节给'\0'）
         * %63[^\n] 表示读取最多63个非换行符字符（处理最后一个字段）
         * 10个字段全部匹配才算解析成功
         */
        if (sscanf(line, "%63[^|]|%63[^|]|%63[^|]|%63[^|]|%63[^|]|%63[^|]|%63[^|]|%63[^|]|%63[^|]|%63[^\n]",
                   v->plate, v->vin, v->brand, v->model, v->color,
                   v->type, v->prodDate, v->regDate, v->ownerName, v->ownerId) < 10) {
            free(v);
            continue;
        }

        /*--- 头插法：新节点指向当前头节点，然后更新头指针 ---*/
        v->next = g_vehicleHead;
        g_vehicleHead = v;
    }
    fclose(fp);
}

/**
 * 保存驾驶员链表到文件
 *
 * 文件格式（每行一条）：
 *   姓名|年龄|性别|身份证号|驾驶证类型|获得时间
 *
 * 注意：年龄（int）使用 %d 格式写入，读取时用 %d 解析回 int
 */
static void saveDrivers(void)
{
    FILE *fp = fopen(FILE_DRIVER, "w");
    if (!fp) {
        printf("错误：无法打开文件 %s 进行写入！\n", FILE_DRIVER);
        return;
    }
    Driver *p = g_driverHead;
    while (p) {
        fprintf(fp, "%s|%d|%s|%s|%s|%s\n",
                p->name, p->age, p->gender, p->idCard,
                p->licenseType, p->obtainDate);
        p = p->next;
    }
    fclose(fp);
}

/**
 * 从文件加载驾驶员链表
 *
 * 加载逻辑与 loadVehicles() 类似。
 * 特殊之处：age 字段为 int 类型，使用 %d 格式限定符直接解析。
 *
 * 复杂度：O(n)，n 为文件中的记录数
 */
static void loadDrivers(void)
{
    FILE *fp = fopen(FILE_DRIVER, "r");
    if (!fp) return;

    char line[1024];
    while (fgets(line, sizeof(line), fp)) {
        Driver *d = (Driver *)calloc(1, sizeof(Driver));
        if (!d) continue;

        if (sscanf(line, "%63[^|]|%d|%63[^|]|%63[^|]|%63[^|]|%63[^\n]",
                   d->name, &d->age, d->gender, d->idCard,
                   d->licenseType, d->obtainDate) < 6) {
            free(d);
            continue;
        }

        d->next = g_driverHead;
        g_driverHead = d;
    }
    fclose(fp);
}

/**
 * 保存违章链表到文件
 *
 * 文件格式（每行一条）：
 *   车牌号|驾驶员身份证号|违章时间|地点|描述|处理状态
 *
 * 注意：handled 字段为 int 类型（0或1），使用 %d 格式写入。
 * description 字段使用 %127[^|]，比其他字段的 %63[^|] 更大，
 * 因为违章描述可能较长（MAX_DESC = 128）。
 */
static void saveViolations(void)
{
    FILE *fp = fopen(FILE_VIOLATION, "w");
    if (!fp) {
        printf("错误：无法打开文件 %s 进行写入！\n", FILE_VIOLATION);
        return;
    }
    Violation *p = g_violationHead;
    while (p) {
        fprintf(fp, "%s|%s|%s|%s|%s|%d\n",
                p->plate, p->driverId, p->time, p->location,
                p->description, p->handled);
        p = p->next;
    }
    fclose(fp);
}

/**
 * 从文件加载违章链表
 *
 * 复杂度：O(n)，n 为文件中的记录数
 */
static void loadViolations(void)
{
    FILE *fp = fopen(FILE_VIOLATION, "r");
    if (!fp) return;

    char line[1024];
    while (fgets(line, sizeof(line), fp)) {
        Violation *v = (Violation *)calloc(1, sizeof(Violation));
        if (!v) continue;

        if (sscanf(line, "%63[^|]|%63[^|]|%63[^|]|%63[^|]|%127[^|]|%d",
                   v->plate, v->driverId, v->time, v->location,
                   v->description, &v->handled) < 6) {
            free(v);
            continue;
        }

        v->next = g_violationHead;
        g_violationHead = v;
    }
    fclose(fp);
}

/**
 * 加载所有数据文件
 *
 * 按顺序加载三条链表的数据。
 * 调用时机：程序启动时（正常模式）
 */
static void loadAllData(void)
{
    loadVehicles();
    loadDrivers();
    loadViolations();
    printf("数据加载完成。\n");
}

/**
 * 保存所有数据到文件
 *
 * 将三条链表的数据持久化到各自的文件中。
 * 调用时机：每次增删改操作后、程序退出时
 */
static void saveAllData(void)
{
    saveVehicles();
    saveDrivers();
    saveViolations();
    printf("数据保存完成。\n");
}

/**
 * 释放所有链表内存
 *
 * 在程序退出前调用，防止内存泄漏。
 * 遍历每条链表，逐个释放节点内存，最后将头指针置 NULL。
 *
 * 为什么要手动释放？
 *   虽然程序退出时操作系统会回收所有内存，
 *   但良好的编程习惯要求显式释放动态分配的内存，
 *   这也有助于使用 Valgrind 等工具检测内存泄漏。
 */
static void freeAllData(void)
{
    /*--- 释放机动车链表 ---*/
    Vehicle *vp = g_vehicleHead;
    while (vp) {
        Vehicle *tmp = vp;
        vp = vp->next;
        free(tmp);
    }
    g_vehicleHead = NULL;

    /*--- 释放驾驶员链表 ---*/
    Driver *dp = g_driverHead;
    while (dp) {
        Driver *tmp = dp;
        dp = dp->next;
        free(tmp);
    }
    g_driverHead = NULL;

    /*--- 释放违章链表 ---*/
    Violation *xp = g_violationHead;
    while (xp) {
        Violation *tmp = xp;
        xp = xp->next;
        free(tmp);
    }
    g_violationHead = NULL;
}


/* ========================================================================== */
/*                                                                            */
/*                       机动车管理模块                                       */
/*                                                                            */
/*  提供机动车信息的完整 CRUD 操作：                                           */
/*  - 查找（findVehicle）: O(n) 线性遍历                                      */
/*  - 添加（addVehicle）: 头插法 O(1) + 文件写入                              */
/*  - 修改（modifyVehicle）: 查找 O(n) + 字段替换                             */
/*  - 浏览（listVehicles）: O(n) 全量遍历                                     */
/*  - 删除（deleteVehicle）: O(n) 查找 + O(1) 链表移除                        */
/*                                                                            */
/*  主键：车牌号（plate）                                                     */
/*                                                                            */
/* ========================================================================== */

/**
 * 根据车牌号查找机动车
 *
 * 算法：线性遍历链表，逐一比较车牌号
 * 时间复杂度：O(n)，n 为链表长度
 * 空间复杂度：O(1)
 *
 * @param plate  要查找的车牌号字符串
 * @return       找到则返回节点指针，未找到返回 NULL
 */
static Vehicle *findVehicle(const char *plate)
{
    Vehicle *p = g_vehicleHead;
    while (p) {
        if (strcmp(p->plate, plate) == 0)
            return p;
        p = p->next;
    }
    return NULL;
}

/**
 * 添加机动车信息
 *
 * 操作流程：
 *   1. 分配新节点内存（calloc 自动初始化为零）
 *   2. 读取车牌号并检查唯一性（不允许重复车牌号）
 *   3. 依次读取各字段信息
 *   4. 使用头插法将新节点加入链表
 *   5. 持久化到文件
 *
 * 设计决策：
 *   - 车牌号作为主键，添加前必须检查唯一性
 *   - 使用 calloc 而非 malloc，确保指针字段初始化为 NULL
 *   - 添加后立即保存文件，保证数据不丢失
 */
static void addVehicle(void)
{
    printTitle("添加机动车信息");

    Vehicle *v = (Vehicle *)calloc(1, sizeof(Vehicle));
    if (!v) {
        printf("内存分配失败！\n");
        return;
    }

    readLine("请输入车牌号：", v->plate, MAX_STR);

    /*--- 主键唯一性检查：车牌号不允许重复 ---*/
    if (findVehicle(v->plate)) {
        printf("错误：车牌号 %s 已存在！\n", v->plate);
        free(v);
        return;
    }

    readLine("请输入车架号：", v->vin, MAX_STR);
    readLine("请输入品牌：", v->brand, MAX_STR);
    readLine("请输入型号：", v->model, MAX_STR);
    readLine("请输入颜色：", v->color, MAX_STR);
    readLine("请输入车辆类型（如轿车/SUV/货车）：", v->type, MAX_STR);
    readLine("请输入出厂时间（如 2020-01-01）：", v->prodDate, MAX_STR);
    readLine("请输入登记时间（如 2020-06-15）：", v->regDate, MAX_STR);
    readLine("请输入车主姓名：", v->ownerName, MAX_STR);
    readLine("请输入车主身份证号：", v->ownerId, MAX_STR);

    /*--- 头插法：O(1) 插入到链表头部 ---*/
    v->next = g_vehicleHead;
    g_vehicleHead = v;

    saveVehicles();
    printf("\n√ 机动车信息添加成功！\n");
}

/**
 * 修改机动车信息
 *
 * 操作流程：
 *   1. 按车牌号查找目标节点
 *   2. 显示当前所有字段信息
 *   3. 提供菜单让用户选择要修改的字段
 *   4. 注意：车牌号本身不可修改（作为主键）
 *   5. 修改后持久化到文件
 *
 * 设计决策：
 *   - 采用"选择字段修改"而非"全量重填"，提升用户体验
 *   - 车牌号（主键）不允许在此修改，需删除重建
 */
static void modifyVehicle(void)
{
    printTitle("修改机动车信息");

    char plate[MAX_STR];
    readLine("请输入要修改的车牌号：", plate, MAX_STR);

    Vehicle *v = findVehicle(plate);
    if (!v) {
        printf("未找到车牌号为 %s 的机动车！\n", plate);
        return;
    }

    /*--- 展示当前信息，方便用户确认修改对象 ---*/
    printf("\n当前信息：\n");
    printf("  车牌号：%s\n", v->plate);
    printf("  车架号：%s\n", v->vin);
    printf("  品牌：%s\n", v->brand);
    printf("  型号：%s\n", v->model);
    printf("  颜色：%s\n", v->color);
    printf("  车辆类型：%s\n", v->type);
    printf("  出厂时间：%s\n", v->prodDate);
    printf("  登记时间：%s\n", v->regDate);
    printf("  车主姓名：%s\n", v->ownerName);
    printf("  车主身份证号：%s\n", v->ownerId);

    /*--- 字段选择菜单 ---*/
    printf("\n请选择要修改的字段：\n");
    printf("  1.车架号  2.品牌  3.型号  4.颜色  5.车辆类型\n");
    printf("  6.出厂时间  7.登记时间  8.车主姓名  9.车主身份证号\n");
    printf("  0.取消修改\n");

    int choice = readInt("请输入选项：");
    switch (choice) {
        case 1: readLine("新车架号：", v->vin, MAX_STR); break;
        case 2: readLine("新品牌：", v->brand, MAX_STR); break;
        case 3: readLine("新型号：", v->model, MAX_STR); break;
        case 4: readLine("新颜色：", v->color, MAX_STR); break;
        case 5: readLine("新车辆类型：", v->type, MAX_STR); break;
        case 6: readLine("新出厂时间：", v->prodDate, MAX_STR); break;
        case 7: readLine("新登记时间：", v->regDate, MAX_STR); break;
        case 8: readLine("新车主姓名：", v->ownerName, MAX_STR); break;
        case 9: readLine("新车主身份证号：", v->ownerId, MAX_STR); break;
        case 0: printf("已取消修改。\n"); return;
        default: printf("无效选项！\n"); return;
    }

    saveVehicles();
    printf("\n√ 机动车信息修改成功！\n");
}

/**
 * 浏览所有机动车信息
 *
 * 遍历整条链表，格式化输出每条记录。
 * 记录编号从 1 开始，方便用户引用。
 * 时间复杂度：O(n)
 */
static void listVehicles(void)
{
    printTitle("浏览所有机动车信息");

    if (!g_vehicleHead) {
        printf("暂无机动车信息。\n");
        return;
    }

    int count = 0;
    Vehicle *p = g_vehicleHead;
    while (p) {
        count++;
        printf("\n【第%d条记录】\n", count);
        printf("  车牌号：%s\n", p->plate);
        printf("  车架号：%s\n", p->vin);
        printf("  品牌：%s  型号：%s\n", p->brand, p->model);
        printf("  颜色：%s  车辆类型：%s\n", p->color, p->type);
        printf("  出厂时间：%s  登记时间：%s\n", p->prodDate, p->regDate);
        printf("  车主：%s  身份证号：%s\n", p->ownerName, p->ownerId);
        p = p->next;
    }
    printf("\n共 %d 条记录。\n", count);
}

/**
 * 查询机动车信息
 *
 * 按车牌号精确查询，找到后格式化输出完整信息。
 * 时间复杂度：O(n)
 */
static void searchVehicle(void)
{
    printTitle("查询机动车信息");

    char plate[MAX_STR];
    readLine("请输入要查询的车牌号：", plate, MAX_STR);

    Vehicle *v = findVehicle(plate);
    if (!v) {
        printf("未找到车牌号为 %s 的机动车！\n", plate);
        return;
    }

    printf("\n查询结果：\n");
    printf("  车牌号：%s\n", v->plate);
    printf("  车架号：%s\n", v->vin);
    printf("  品牌：%s  型号：%s\n", v->brand, v->model);
    printf("  颜色：%s  车辆类型：%s\n", v->color, v->type);
    printf("  出厂时间：%s  登记时间：%s\n", v->prodDate, v->regDate);
    printf("  车主：%s  身份证号：%s\n", v->ownerName, v->ownerId);
}

/**
 * 删除机动车信息
 *
 * 操作流程：
 *   1. 遍历链表找到目标节点
 *   2. 显示待删除记录并要求用户确认
 *   3. 通过修改前驱节点的 next 指针跳过目标节点
 *   4. 释放目标节点内存
 *   5. 持久化到文件
 *
 * 链表删除的两种情况：
 *   - 删除头节点：直接将头指针指向 next
 *   - 删除中间/尾部节点：将前驱的 next 指向后继
 *
 * 设计决策：
 *   - 删除前必须确认，防止误操作
 *   - 删除后立即保存，保证数据一致性
 */
static void deleteVehicle(void)
{
    printTitle("删除机动车信息");

    char plate[MAX_STR];
    readLine("请输入要删除的车牌号：", plate, MAX_STR);

    Vehicle *prev = NULL;
    Vehicle *curr = g_vehicleHead;
    while (curr) {
        if (strcmp(curr->plate, plate) == 0) {
            /*--- 显示待删除记录，让用户确认 ---*/
            printf("\n即将删除：\n");
            printf("  车牌号：%s  品牌：%s  型号：%s  车主：%s\n",
                   curr->plate, curr->brand, curr->model, curr->ownerName);

            char confirm[16];
            readLine("确认删除？(y/n)：", confirm, sizeof(confirm));
            if (confirm[0] != 'y' && confirm[0] != 'Y') {
                printf("已取消删除。\n");
                return;
            }

            /*--- 链表删除操作 ---*/
            if (prev)
                prev->next = curr->next;   /* 删除中间/尾部节点 */
            else
                g_vehicleHead = curr->next; /* 删除头节点 */

            free(curr);
            saveVehicles();
            printf("\n√ 机动车信息删除成功！\n");
            return;
        }
        prev = curr;
        curr = curr->next;
    }
    printf("未找到车牌号为 %s 的机动车！\n", plate);
}

/**
 * 机动车管理子菜单
 *
 * 提供机动车信息管理的完整操作入口。
 * 使用 while(1) 循环保持菜单持续显示，直到用户选择返回。
 */
static void vehicleMenu(void)
{
    int choice;
    while (1) {
        printf("\n");
        printTitle("机动车信息管理");
        printf("  1. 添加机动车信息\n");
        printf("  2. 修改机动车信息\n");
        printf("  3. 浏览所有机动车\n");
        printf("  4. 查询机动车信息\n");
        printf("  5. 删除机动车信息\n");
        printf("  0. 返回主菜单\n");
        printSeparator();

        choice = readInt("请输入选项：");
        switch (choice) {
            case 1: addVehicle();    break;
            case 2: modifyVehicle(); break;
            case 3: listVehicles();  break;
            case 4: searchVehicle(); break;
            case 5: deleteVehicle(); break;
            case 0: return;
            default: printf("无效选项，请重新输入！\n");
        }
    }
}


/* ========================================================================== */
/*                                                                            */
/*                       驾驶员管理模块                                       */
/*                                                                            */
/*  与机动车管理模块结构完全对称，操作对象换为驾驶员链表。                      */
/*  主键：身份证号（idCard）                                                  */
/*                                                                            */
/* ========================================================================== */

/**
 * 根据身份证号查找驾驶员
 *
 * 算法：线性遍历链表
 * 时间复杂度：O(n)，n 为驾驶员链表长度
 *
 * @param idCard  要查找的身份证号
 * @return        找到则返回节点指针，未找到返回 NULL
 */
static Driver *findDriver(const char *idCard)
{
    Driver *p = g_driverHead;
    while (p) {
        if (strcmp(p->idCard, idCard) == 0)
            return p;
        p = p->next;
    }
    return NULL;
}

/**
 * 添加驾驶员信息
 *
 * 操作流程：分配内存 → 填充字段 → 唯一性检查 → 头插法入链 → 持久化
 * 注意：先读取身份证号再检查唯一性，如果已存在则释放内存并返回
 */
static void addDriver(void)
{
    printTitle("添加驾驶员信息");

    Driver *d = (Driver *)calloc(1, sizeof(Driver));
    if (!d) {
        printf("内存分配失败！\n");
        return;
    }

    readLine("请输入姓名：", d->name, MAX_STR);
    d->age = readInt("请输入年龄：");
    readLine("请输入性别（男/女）：", d->gender, MAX_STR);
    readLine("请输入身份证号：", d->idCard, MAX_STR);

    /*--- 主键唯一性检查 ---*/
    if (findDriver(d->idCard)) {
        printf("错误：身份证号 %s 已存在！\n", d->idCard);
        free(d);
        return;
    }

    readLine("请输入驾驶证类型（如A1/B1/C1）：", d->licenseType, MAX_STR);
    readLine("请输入获得时间（如 2018-05-20）：", d->obtainDate, MAX_STR);

    /*--- 头插法 ---*/
    d->next = g_driverHead;
    g_driverHead = d;

    saveDrivers();
    printf("\n√ 驾驶员信息添加成功！\n");
}

/**
 * 修改驾驶员信息
 *
 * 流程与 modifyVehicle() 对称：
 * 查找 → 展示 → 选择字段 → 修改 → 持久化
 * 身份证号（主键）不可修改
 */
static void modifyDriver(void)
{
    printTitle("修改驾驶员信息");

    char idCard[MAX_STR];
    readLine("请输入要修改的驾驶员身份证号：", idCard, MAX_STR);

    Driver *d = findDriver(idCard);
    if (!d) {
        printf("未找到身份证号为 %s 的驾驶员！\n", idCard);
        return;
    }

    printf("\n当前信息：\n");
    printf("  姓名：%s\n", d->name);
    printf("  年龄：%d\n", d->age);
    printf("  性别：%s\n", d->gender);
    printf("  身份证号：%s\n", d->idCard);
    printf("  驾驶证类型：%s\n", d->licenseType);
    printf("  获得时间：%s\n", d->obtainDate);

    printf("\n请选择要修改的字段：\n");
    printf("  1.姓名  2.年龄  3.性别  4.驾驶证类型  5.获得时间\n");
    printf("  0.取消修改\n");

    int choice = readInt("请输入选项：");
    switch (choice) {
        case 1: readLine("新姓名：", d->name, MAX_STR); break;
        case 2: d->age = readInt("新年龄："); break;
        case 3: readLine("新性别：", d->gender, MAX_STR); break;
        case 4: readLine("新驾驶证类型：", d->licenseType, MAX_STR); break;
        case 5: readLine("新获得时间：", d->obtainDate, MAX_STR); break;
        case 0: printf("已取消修改。\n"); return;
        default: printf("无效选项！\n"); return;
    }

    saveDrivers();
    printf("\n√ 驾驶员信息修改成功！\n");
}

/**
 * 浏览所有驾驶员信息
 *
 * 遍历驾驶员链表，格式化输出。
 * 时间复杂度：O(n)
 */
static void listDrivers(void)
{
    printTitle("浏览所有驾驶员信息");

    if (!g_driverHead) {
        printf("暂无驾驶员信息。\n");
        return;
    }

    int count = 0;
    Driver *p = g_driverHead;
    while (p) {
        count++;
        printf("\n【第%d条记录】\n", count);
        printf("  姓名：%s  性别：%s  年龄：%d\n", p->name, p->gender, p->age);
        printf("  身份证号：%s\n", p->idCard);
        printf("  驾驶证类型：%s  获得时间：%s\n", p->licenseType, p->obtainDate);
        p = p->next;
    }
    printf("\n共 %d 条记录。\n", count);
}

/**
 * 查询驾驶员信息
 *
 * 按身份证号精确查询。
 * 时间复杂度：O(n)
 */
static void searchDriver(void)
{
    printTitle("查询驾驶员信息");

    char idCard[MAX_STR];
    readLine("请输入要查询的身份证号：", idCard, MAX_STR);

    Driver *d = findDriver(idCard);
    if (!d) {
        printf("未找到身份证号为 %s 的驾驶员！\n", idCard);
        return;
    }

    printf("\n查询结果：\n");
    printf("  姓名：%s  性别：%s  年龄：%d\n", d->name, d->gender, d->age);
    printf("  身份证号：%s\n", d->idCard);
    printf("  驾驶证类型：%s  获得时间：%s\n", d->licenseType, d->obtainDate);
}

/**
 * 删除驾驶员信息
 *
 * 链表删除操作，与 deleteVehicle() 结构对称。
 * 删除前需用户确认，删除后持久化到文件。
 */
static void deleteDriver(void)
{
    printTitle("删除驾驶员信息");

    char idCard[MAX_STR];
    readLine("请输入要删除的驾驶员身份证号：", idCard, MAX_STR);

    Driver *prev = NULL;
    Driver *curr = g_driverHead;
    while (curr) {
        if (strcmp(curr->idCard, idCard) == 0) {
            printf("\n即将删除：\n");
            printf("  姓名：%s  身份证号：%s\n", curr->name, curr->idCard);

            char confirm[16];
            readLine("确认删除？(y/n)：", confirm, sizeof(confirm));
            if (confirm[0] != 'y' && confirm[0] != 'Y') {
                printf("已取消删除。\n");
                return;
            }

            if (prev)
                prev->next = curr->next;
            else
                g_driverHead = curr->next;

            free(curr);
            saveDrivers();
            printf("\n√ 驾驶员信息删除成功！\n");
            return;
        }
        prev = curr;
        curr = curr->next;
    }
    printf("未找到身份证号为 %s 的驾驶员！\n", idCard);
}

/**
 * 驾驶员管理子菜单
 */
static void driverMenu(void)
{
    int choice;
    while (1) {
        printf("\n");
        printTitle("驾驶员信息管理");
        printf("  1. 添加驾驶员信息\n");
        printf("  2. 修改驾驶员信息\n");
        printf("  3. 浏览所有驾驶员\n");
        printf("  4. 查询驾驶员信息\n");
        printf("  5. 删除驾驶员信息\n");
        printf("  0. 返回主菜单\n");
        printSeparator();

        choice = readInt("请输入选项：");
        switch (choice) {
            case 1: addDriver();    break;
            case 2: modifyDriver(); break;
            case 3: listDrivers();  break;
            case 4: searchDriver(); break;
            case 5: deleteDriver(); break;
            case 0: return;
            default: printf("无效选项，请重新输入！\n");
        }
    }
}


/* ========================================================================== */
/*                                                                            */
/*                        违章管理模块                                        */
/*                                                                            */
/*  违章模块与前两个模块的最大区别：                                           */
/*  1. 无独立主键：违章记录通过"车牌号+时间"隐式唯一                          */
/*  2. 外键关联：添加违章时会验证车牌号和驾驶员是否存在于系统中                */
/*  3. 状态管理：每条违章有"已处理/未处理"状态，支持状态变更                   */
/*  4. 多维查询：支持按车牌号、驾驶员、处理状态三种方式查询                    */
/*                                                                            */
/* ========================================================================== */

/**
 * 添加违章信息
 *
 * 操作流程：
 *   1. 分配新节点内存
 *   2. 读取车牌号，并检查是否在机动车链表中存在
 *      - 不存在时给出警告，但允许用户选择继续（灵活设计）
 *   3. 读取驾驶员身份证号，同样检查存在性
 *   4. 读取违章详情（时间、地点、描述）
 *   5. 新违章默认状态为"未处理"（handled = 0）
 *   6. 头插法入链并持久化
 *
 * 设计决策：
 *   - 外键检查采用"警告+可选继续"策略，而非强制阻断
 *   - 原因：实际场景中可能先录入违章再补录车辆/驾驶员信息
 */
static void addViolation(void)
{
    printTitle("添加违章信息");

    Violation *v = (Violation *)calloc(1, sizeof(Violation));
    if (!v) {
        printf("内存分配失败！\n");
        return;
    }

    readLine("请输入车牌号：", v->plate, MAX_STR);

    /*--- 外键检查：验证车牌号是否在机动车链表中 ---*/
    if (!findVehicle(v->plate)) {
        printf("警告：车牌号 %s 不在系统中！\n", v->plate);
        char confirm[16];
        readLine("是否继续？(y/n)：", confirm, sizeof(confirm));
        if (confirm[0] != 'y' && confirm[0] != 'Y') {
            free(v);
            return;
        }
    }

    readLine("请输入驾驶员身份证号：", v->driverId, MAX_STR);

    /*--- 外键检查：验证驾驶员是否在驾驶员链表中 ---*/
    if (!findDriver(v->driverId)) {
        printf("警告：身份证号 %s 的驾驶员不在系统中！\n", v->driverId);
        char confirm[16];
        readLine("是否继续？(y/n)：", confirm, sizeof(confirm));
        if (confirm[0] != 'y' && confirm[0] != 'Y') {
            free(v);
            return;
        }
    }

    readLine("请输入违章时间（如 2025-03-15 14:30）：", v->time, MAX_STR);
    readLine("请输入违章地点：", v->location, MAX_STR);
    readLine("请输入违章描述：", v->description, MAX_DESC);
    v->handled = 0;  /*--- 新增违章默认未处理 ---*/

    v->next = g_violationHead;
    g_violationHead = v;

    saveViolations();
    printf("\n√ 违章信息添加成功！（状态：未处理）\n");
}

/**
 * 查询违章信息
 *
 * 支持三种查询维度：
 *   1. 按车牌号查询 → 显示某辆车的所有违章
 *   2. 按驾驶员身份证号查询 → 显示某人的所有违章
 *   3. 按处理状态查询 → 显示所有未处理违章
 *
 * 算法：每次查询都需要遍历整条链表 O(n)
 * 匹配逻辑：使用 switch-case 根据查询类型选择匹配条件
 */
static void searchViolation(void)
{
    printTitle("查询违章信息");

    printf("  1. 按车牌号查询\n");
    printf("  2. 按驾驶员身份证号查询\n");
    printf("  3. 查询所有未处理违章\n");
    printf("  0. 返回\n");

    int choice = readInt("请输入选项：");
    if (choice == 0) return;

    char keyword[MAX_STR] = {0};
    if (choice == 1) {
        readLine("请输入车牌号：", keyword, MAX_STR);
    } else if (choice == 2) {
        readLine("请输入驾驶员身份证号：", keyword, MAX_STR);
    } else if (choice != 3) {
        printf("无效选项！\n");
        return;
    }

    /*--- 遍历链表，根据查询类型匹配记录 ---*/
    int count = 0;
    Violation *p = g_violationHead;
    while (p) {
        int match = 0;
        switch (choice) {
            case 1: match = (strcmp(p->plate, keyword) == 0);    break; /* 按车牌号 */
            case 2: match = (strcmp(p->driverId, keyword) == 0); break; /* 按身份证号 */
            case 3: match = (p->handled == 0);                   break; /* 未处理状态 */
        }
        if (match) {
            count++;
            printf("\n【第%d条违章记录】\n", count);
            printf("  车牌号：%s\n", p->plate);
            printf("  驾驶员身份证号：%s\n", p->driverId);
            printf("  违章时间：%s\n", p->time);
            printf("  违章地点：%s\n", p->location);
            printf("  违章描述：%s\n", p->description);
            printf("  处理状态：%s\n", p->handled ? "已处理" : "未处理");
        }
        p = p->next;
    }

    if (count == 0)
        printf("\n未找到匹配的违章记录。\n");
    else
        printf("\n共找到 %d 条违章记录。\n", count);
}

/**
 * 处理违章信息
 *
 * 操作流程：
 *   1. 按车牌号查找所有未处理违章
 *   2. 两遍遍历策略：
 *      - 第一遍：统计未处理违章数量（用于分配指针数组）
 *      - 第二遍：收集未处理违章指针并显示列表
 *   3. 用户选择要处理的违章编号
 *   4. 将对应记录的 handled 字段设为 1（已处理）
 *   5. 持久化到文件
 *
 * 为什么使用两遍遍历 + 动态数组？
 *   - 链表无法随机访问，需要先确定数量才能分配数组
 *   - 使用指针数组存储未处理违章的地址，支持用户按编号选择
 *   - 这是一种"空间换时间"的策略：额外 O(k) 空间（k=未处理数），
 *     但避免了用户选择后再次遍历查找
 *
 * 时间复杂度：O(n)，两遍遍历各 O(n)
 * 空间复杂度：O(k)，k 为指定车牌的未处理违章数
 */
static void handleViolation(void)
{
    printTitle("处理违章信息");

    char plate[MAX_STR];
    readLine("请输入车牌号：", plate, MAX_STR);

    /*--- 第一遍遍历：统计未处理违章数量 ---*/
    int total = 0;
    Violation *p = g_violationHead;
    while (p) {
        if (strcmp(p->plate, plate) == 0 && p->handled == 0) {
            total++;
        }
        p = p->next;
    }

    if (total == 0) {
        printf("该车牌没有未处理的违章记录。\n");
        return;
    }

    /*--- 动态分配指针数组，存储未处理违章的地址 ---*/
    Violation **unhandled = (Violation **)calloc((size_t)total, sizeof(Violation *));
    if (!unhandled) {
        printf("内存分配失败！\n");
        return;
    }

    /*--- 第二遍遍历：收集指针并显示列表 ---*/
    int count = 0;
    printf("\n该车牌的未处理违章：\n");
    p = g_violationHead;
    while (p) {
        if (strcmp(p->plate, plate) == 0 && p->handled == 0) {
            unhandled[count] = p;
            count++;
            printf("  %d. 时间：%s  地点：%s  描述：%s\n",
                   count, p->time, p->location, p->description);
        }
        p = p->next;
    }

    /*--- 用户选择要处理的违章编号 ---*/
    int idx = readInt("\n请输入要处理的违章编号（输入0取消）：");
    if (idx <= 0 || idx > count) {
        printf("已取消或编号无效。\n");
        free(unhandled);
        return;
    }

    /*--- 将选中的违章标记为"已处理" ---*/
    unhandled[idx - 1]->handled = 1;
    free(unhandled);
    saveViolations();
    printf("\n√ 违章记录已标记为【已处理】！\n");
}

/**
 * 浏览所有违章信息
 *
 * 遍历违章链表，格式化输出所有记录。
 * 时间复杂度：O(n)
 */
static void listViolations(void)
{
    printTitle("浏览所有违章信息");

    if (!g_violationHead) {
        printf("暂无违章信息。\n");
        return;
    }

    int count = 0;
    Violation *p = g_violationHead;
    while (p) {
        count++;
        printf("\n【第%d条违章记录】\n", count);
        printf("  车牌号：%s  驾驶员身份证号：%s\n", p->plate, p->driverId);
        printf("  时间：%s  地点：%s\n", p->time, p->location);
        printf("  描述：%s\n", p->description);
        printf("  状态：%s\n", p->handled ? "已处理" : "未处理");
        p = p->next;
    }
    printf("\n共 %d 条记录。\n", count);
}

/**
 * 违章管理子菜单
 */
static void violationMenu(void)
{
    int choice;
    while (1) {
        printf("\n");
        printTitle("违章信息管理");
        printf("  1. 添加违章信息\n");
        printf("  2. 查询违章信息\n");
        printf("  3. 处理违章信息\n");
        printf("  4. 浏览所有违章\n");
        printf("  0. 返回主菜单\n");
        printSeparator();

        choice = readInt("请输入选项：");
        switch (choice) {
            case 1: addViolation();    break;
            case 2: searchViolation(); break;
            case 3: handleViolation(); break;
            case 4: listViolations();  break;
            case 0: return;
            default: printf("无效选项，请重新输入！\n");
        }
    }
}


/* ========================================================================== */
/*                                                                            */
/*                        测试数据初始化                                      */
/*                                                                            */
/*  提供一组预置的测试数据，用于快速验证系统功能，无需手动录入。                */
/*                                                                            */
/*  数据设计思路：                                                             */
/*  - 3辆机动车 + 3名驾驶员 + 5条违章记录                                     */
/*  - 故意设计了跨表关联：同一辆车有多条违章、同一驾驶员驾驶不同车辆            */
/*  - 包含已处理和未处理两种状态，便于测试状态查询和处理功能                    */
/*  - 违章类型多样化：超速、闯红灯、违停、酒驾、未系安全带                     */
/*                                                                            */
/* ========================================================================== */

/**
 * 插入内置测试数据
 *
 * 数据关联关系：
 *   车辆京A12345（张三）→ 违章1（超速，已处理）+ 违章3（违停，未处理）
 *   车辆京B67890（李四）→ 违章2（闯红灯，未处理）+ 违章5（未系安全带，已处理）
 *   车辆京C11111（王五）→ 违章4（酒驾，未处理）
 *   驾驶员赵六 → 违章5（驾驶京B67890，未系安全带）
 *
 * 所有数据通过头插法插入，因此链表中的顺序与代码书写顺序相反。
 */
static void initTestData(void)
{
    printf("正在加载测试数据...\n");

    /* ======================== 机动车测试数据 ======================== */
    {
        /*--- 机动车1：大众帕萨特，车主张三 ---*/
        Vehicle *v1 = (Vehicle *)calloc(1, sizeof(Vehicle));
        if (!v1) return;
        strcpy(v1->plate, "京A12345");
        strcpy(v1->vin, "LSVNC16C782012345");
        strcpy(v1->brand, "大众");
        strcpy(v1->model, "帕萨特");
        strcpy(v1->color, "黑色");
        strcpy(v1->type, "轿车");
        strcpy(v1->prodDate, "2020-03-15");
        strcpy(v1->regDate, "2020-04-01");
        strcpy(v1->ownerName, "张三");
        strcpy(v1->ownerId, "110101199001011234");
        v1->next = g_vehicleHead;
        g_vehicleHead = v1;

        /*--- 机动车2：丰田凯美瑞，车主李四 ---*/
        Vehicle *v2 = (Vehicle *)calloc(1, sizeof(Vehicle));
        if (!v2) return;
        strcpy(v2->plate, "京B67890");
        strcpy(v2->vin, "LGWEF4A5XKF123456");
        strcpy(v2->brand, "丰田");
        strcpy(v2->model, "凯美瑞");
        strcpy(v2->color, "白色");
        strcpy(v2->type, "轿车");
        strcpy(v2->prodDate, "2021-07-20");
        strcpy(v2->regDate, "2021-08-10");
        strcpy(v2->ownerName, "李四");
        strcpy(v2->ownerId, "110101198505052345");
        v2->next = g_vehicleHead;
        g_vehicleHead = v2;

        /*--- 机动车3：宝马X5，车主王五 ---*/
        Vehicle *v3 = (Vehicle *)calloc(1, sizeof(Vehicle));
        if (!v3) return;
        strcpy(v3->plate, "京C11111");
        strcpy(v3->vin, "WVWZZZ3CZWE123456");
        strcpy(v3->brand, "宝马");
        strcpy(v3->model, "X5");
        strcpy(v3->color, "银色");
        strcpy(v3->type, "SUV");
        strcpy(v3->prodDate, "2022-01-10");
        strcpy(v3->regDate, "2022-02-28");
        strcpy(v3->ownerName, "王五");
        strcpy(v3->ownerId, "110101199203033456");
        v3->next = g_vehicleHead;
        g_vehicleHead = v3;
    }

    /* ======================== 驾驶员测试数据 ======================== */
    {
        /*--- 驾驶员1：张三，C1驾照 ---*/
        Driver *d1 = (Driver *)calloc(1, sizeof(Driver));
        if (!d1) return;
        strcpy(d1->name, "张三");
        d1->age = 35;
        strcpy(d1->gender, "男");
        strcpy(d1->idCard, "110101199001011234");
        strcpy(d1->licenseType, "C1");
        strcpy(d1->obtainDate, "2010-06-15");
        d1->next = g_driverHead;
        g_driverHead = d1;

        /*--- 驾驶员2：李四，B1驾照 ---*/
        Driver *d2 = (Driver *)calloc(1, sizeof(Driver));
        if (!d2) return;
        strcpy(d2->name, "李四");
        d2->age = 40;
        strcpy(d2->gender, "男");
        strcpy(d2->idCard, "110101198505052345");
        strcpy(d2->licenseType, "B1");
        strcpy(d2->obtainDate, "2008-03-20");
        d2->next = g_driverHead;
        g_driverHead = d2;

        /*--- 驾驶员3：赵六，C1驾照 ---*/
        Driver *d3 = (Driver *)calloc(1, sizeof(Driver));
        if (!d3) return;
        strcpy(d3->name, "赵六");
        d3->age = 28;
        strcpy(d3->gender, "女");
        strcpy(d3->idCard, "110101199707074567");
        strcpy(d3->licenseType, "C1");
        strcpy(d3->obtainDate, "2019-11-01");
        d3->next = g_driverHead;
        g_driverHead = d3;
    }

    /* ======================== 违章测试数据 ======================== */
    {
        /*--- 违章1：张三驾驶京A12345超速（已处理） ---*/
        Violation *r1 = (Violation *)calloc(1, sizeof(Violation));
        if (!r1) return;
        strcpy(r1->plate, "京A12345");
        strcpy(r1->driverId, "110101199001011234");
        strcpy(r1->time, "2025-01-10 08:30");
        strcpy(r1->location, "长安街东段");
        strcpy(r1->description, "超速行驶，限速60km/h，实际80km/h");
        r1->handled = 1;
        r1->next = g_violationHead;
        g_violationHead = r1;

        /*--- 违章2：李四驾驶京B67890闯红灯（未处理） ---*/
        Violation *r2 = (Violation *)calloc(1, sizeof(Violation));
        if (!r2) return;
        strcpy(r2->plate, "京B67890");
        strcpy(r2->driverId, "110101198505052345");
        strcpy(r2->time, "2025-02-20 17:45");
        strcpy(r2->location, "三元桥路口");
        strcpy(r2->description, "闯红灯");
        r2->handled = 0;
        r2->next = g_violationHead;
        g_violationHead = r2;

        /*--- 违章3：张三驾驶京A12345违停（未处理） ---*/
        Violation *r3 = (Violation *)calloc(1, sizeof(Violation));
        if (!r3) return;
        strcpy(r3->plate, "京A12345");
        strcpy(r3->driverId, "110101199001011234");
        strcpy(r3->time, "2025-03-05 14:20");
        strcpy(r3->location, "中关村大街");
        strcpy(r3->description, "违规停车，占用非机动车道");
        r3->handled = 0;
        r3->next = g_violationHead;
        g_violationHead = r3;

        /*--- 违章4：李四驾驶京C11111酒驾（未处理） ---*/
        Violation *r4 = (Violation *)calloc(1, sizeof(Violation));
        if (!r4) return;
        strcpy(r4->plate, "京C11111");
        strcpy(r4->driverId, "110101198505052345");
        strcpy(r4->time, "2025-03-15 23:10");
        strcpy(r4->location, "建国门外大街");
        strcpy(r4->description, "饮酒后驾驶机动车");
        r4->handled = 0;
        r4->next = g_violationHead;
        g_violationHead = r4;

        /*--- 违章5：赵六驾驶京B67890未系安全带（已处理） ---*/
        Violation *r5 = (Violation *)calloc(1, sizeof(Violation));
        if (!r5) return;
        strcpy(r5->plate, "京B67890");
        strcpy(r5->driverId, "110101199707074567");
        strcpy(r5->time, "2025-04-01 10:15");
        strcpy(r5->location, "二环路辅路");
        strcpy(r5->description, "驾驶人未系安全带");
        r5->handled = 1;
        r5->next = g_violationHead;
        g_violationHead = r5;
    }

    /*--- 测试数据写入文件，后续可从文件加载 ---*/
    saveVehicles();
    saveDrivers();
    saveViolations();

    printf("测试数据加载完成！\n");
    printf("  机动车：3条  驾驶员：3条  违章：5条\n");
}


/* ========================================================================== */
/*                                                                            */
/*                            主函数                                          */
/*                                                                            */
/*  程序整体流程：                                                             */
/*                                                                            */
/*  ┌───────────────────┐                                                    */
/*  │  显示欢迎信息      │                                                    */
/*  └────────┬──────────┘                                                    */
/*           │                                                                */
/*           ▼                                                                */
/*  ┌───────────────────┐                                                    */
/*  │  选择启动模式      │  ← 1=正常模式（从文件加载）                         */
/*  │                    │  ← 2=测试模式（加载预置数据）                       */
/*  └────────┬──────────┘                                                    */
/*           │                                                                */
/*           ▼                                                                */
/*  ┌───────────────────┐                                                    */
/*  │  主菜单循环        │  ← 1=机动车管理 → vehicleMenu()                   */
/*  │  (while 循环)      │  ← 2=驾驶员管理 → driverMenu()                    */
/*  │                    │  ← 3=违章管理   → violationMenu()                 */
/*  │                    │  ← 4=手动保存   → saveAllData()                   */
/*  │                    │  ← 0=退出       → save + free + return            */
/*  └───────────────────┘                                                    */
/*                                                                            */
/*  退出时执行：                                                              */
/*  1. saveAllData()  —— 将所有数据持久化到文件                               */
/*  2. freeAllData()  —— 释放所有动态内存，防止内存泄漏                       */
/*                                                                            */
/* ========================================================================== */

int main(void)
{
    /*--- 欢迎信息 ---*/
    printf("╔══════════════════════════════════════════════════╗\n");
    printf("║        机动车违章信息管理系统                    ║\n");
    printf("║        作者：惠俊卓║\n");
    printf("║        班级：华信竞赛队A部║\n");
    printf("╚══════════════════════════════════════════════════╝\n\n");

    /*--- 启动模式选择 ---*/
    printf("请选择启动模式：\n");
    printf("  1. 正常模式（从文件加载数据）\n");
    printf("  2. 测试模式（加载内置测试数据）\n");

    int mode = readInt("请输入选项（1或2）：");

    if (mode == 2) {
        initTestData();    /*--- 测试模式：加载预置数据 ---*/
    } else {
        loadAllData();     /*--- 正常模式：从文件加载 ---*/
    }

    /*--- 主菜单循环 ---*/
    int choice;
    while (1) {
        printf("\n");
        printf("╔══════════════════════════════════════════════════╗\n");
        printf("║               主菜单                            ║\n");
        printf("╠══════════════════════════════════════════════════╣\n");
        printf("║  1. 机动车信息管理                               ║\n");
        printf("║  2. 驾驶员信息管理                               ║\n");
        printf("║  3. 违章信息管理                                 ║\n");
        printf("║  4. 保存所有数据                                 ║\n");
        printf("║  0. 退出系统                                     ║\n");
        printf("╚══════════════════════════════════════════════════╝\n");

        choice = readInt("请输入选项：");
        switch (choice) {
            case 1: vehicleMenu();   break;
            case 2: driverMenu();    break;
            case 3: violationMenu(); break;
            case 4: saveAllData();   break;
            case 0:
                /*--- 退出前：保存数据 → 释放内存 → 告别 ---*/
                saveAllData();
                freeAllData();
                printf("\n感谢使用，再见！\n");
                return 0;
            default:
                printf("无效选项，请重新输入！\n");
        }
    }

    return 0;
}
