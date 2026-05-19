/*
 * ╔══════════════════════════════════════════════════════════════════════╗
 * ║                                                                      ║
 * ║              ██╗  ██╗██╗   ██╗   ██████╗ ███████╗███╗   ██╗          ║
 * ║              ██║  ██║██║   ██║   ██╔══██╗██╔════╝████╗  ██║          ║
 * ║              ███████║██║   ██║   ██████╔╝█████╗  ██╔██╗ ██║          ║
 * ║              ██╔══██║██║   ██║   ██╔══██╗██╔══╝  ██║╚██╗██║          ║
 * ║              ██║  ██║╚██████╔╝   ██║  ██║███████╗██║ ╚████║          ║
 * ║              ╚═╝  ╚═╝ ╚═════╝    ╚═╝  ╚═╝╚══════╝╚═╝  ╚═══╝          ║
 * ║                                                                      ║
 * ║                     租 房 信 息 管 理 系 统                           ║
 * ║                  Rental Information Management System                 ║
 * ║                                                                      ║
 * ╠══════════════════════════════════════════════════════════════════════╣
 * ║  项目名称：租房信息管理系统                                           ║
 * ║  作者：惠俊卓                                                   ║
 * ║  学号：424123888888                                                   ║
 * ║  班级：华信竞赛队A部                                                  ║
 * ║  审核：HuiJunzhuo                                                     ║
 * ║  学年学期：2025-2026学年第二学期算法复习                              ║
 * ╠══════════════════════════════════════════════════════════════════════╣
 * ║                                                                      ║
 * ║  系统概述：                                                           ║
 * ║  本系统是一个基于 C 语言的租房信息管理平台，采用单链表作为核心          ║
 * ║  数据结构，实现了房屋、租客和租房登记三大实体的全生命周期管理。         ║
 * ║                                                                      ║
 * ║  核心数据结构：                                                       ║
 * ║    ┌─────────────────────────────────────────────────────────────┐    ║
 * ║    │  House（房屋信息）                                          │    ║
 * ║    │    address    - 房屋地址                                    │    ║
 * ║    │    certNo     - 房产证号（唯一标识，主键）                  │    ║
 * ║    │    layout     - 户型（如"两室一厅"）                        │    ║
 * ║    │    area       - 面积（平方米）                              │    ║
 * ║    │    decoration - 装修等级（简装/精装/豪装）                  │    ║
 * ║    │    monthlyRent- 月租金（元）                                │    ║
 * ║    │    isRented   - 租赁状态（0=空闲，1=已租）                  │    ║
 * ║    ├─────────────────────────────────────────────────────────────┤    ║
 * ║    │  Tenant（租客信息）                                         │    ║
 * ║    │    idCard     - 身份证号（唯一标识，主键）                  │    ║
 * ║    │    name       - 姓名                                        │    ║
 * ║    │    workplace  - 工作单位                                    │    ║
 * ║    │    workYears  - 工龄（年）                                  │    ║
 * ║    │    phone      - 联系方式                                    │    ║
 * ║    │    subsidy    - 租房补贴（元）                              │    ║
 * ║    ├─────────────────────────────────────────────────────────────┤    ║
 * ║    │  Rental（租房登记）                                         │    ║
 * ║    │    tenantId   - 租客身份证号（外键 → Tenant.idCard）       │    ║
 * ║    │    houseCert  - 房屋房产证号（外键 → House.certNo）        │    ║
 * ║    │    checkIn    - 入住时间（YYYY-MM-DD 格式）                │    ║
 * ║    │    contractNo - 合同号（唯一标识，主键）                    │    ║
 * ║    │    remark     - 备注                                        │    ║
 * ║    │    active     - 合同状态（1=在租，0=已退房）                │    ║
 * ║    └─────────────────────────────────────────────────────────────┘    ║
 * ║                                                                      ║
 * ║  数据关系模型：                                                       ║
 * ║    Tenant ──1:N──> Rental ──N:1──> House                            ║
 * ║    （一个租客可有多份租房合同，一份合同对应一套房屋）                 ║
 * ║                                                                      ║
 * ║  编译命令：                                                           ║
 * ║    gcc -std=c99 -Wall -Wextra -o rental main.c -lm                  ║
 * ║                                                                      ║
 * ╚══════════════════════════════════════════════════════════════════════╝
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ======================== 常量定义 ======================== */
/*
 * 系统中使用的全局常量，统一管理便于维护。
 * - MAX_STR：所有字符串字段的统一缓冲区大小，取 128 字节，
 *   足以容纳地址、姓名、身份证号等常见中文字符串。
 * - FILE_*：三类数据的持久化文件名，采用 .dat 扩展名，
 *   使用制表符分隔的文本格式存储，便于人类阅读和调试。
 */
#define MAX_STR      128              /* 字符串最大长度 */
#define FILE_HOUSE   "houses.dat"     /* 房屋数据文件 */
#define FILE_TENANT  "tenants.dat"    /* 租客数据文件 */
#define FILE_RENTAL  "rentals.dat"    /* 租房登记数据文件 */

/* ======================== 数据结构定义 ======================== */

/*
 * 房屋信息结构体（House）
 *
 * 采用单链表存储，每个节点代表一套可出租的房屋。
 * certNo（房产证号）作为全局唯一标识，用于关联租房登记记录。
 *
 * 设计说明：
 * - isRented 字段采用冗余设计，虽然可以通过查询 Rental 链表
 *   判断房屋是否已租，但直接在房屋节点中维护租赁状态可以将
 *   查询时间从 O(n) 降低到 O(1)，以空间换时间。
 * - 所有字符串字段使用固定长度数组而非动态分配，简化内存管理，
 *   避免内存碎片问题。代价是会浪费部分空间，但对于课程项目而言，
 *   这是简洁性与效率之间的合理权衡。
 */
typedef struct House {
    char address[MAX_STR];      /* 房屋地址 */
    char certNo[MAX_STR];       /* 房产证号（唯一标识） */
    char layout[MAX_STR];       /* 户型（如"两室一厅"） */
    double area;                /* 面积（平方米） */
    char decoration[MAX_STR];   /* 装修等级（简装/精装/豪装） */
    double monthlyRent;         /* 月租金（元） */
    int isRented;               /* 租赁状态：0=空闲，1=已租 */
    struct House *next;         /* 链表后继指针 */
} House;

/*
 * 租客信息结构体（Tenant）
 *
 * 每个节点代表一位注册租客。idCard（身份证号）作为唯一标识，
 * 同时作为 Rental 结构体中的外键，建立租客与租房合同的关联。
 *
 * 设计说明：
 * - subsidy 字段记录租客可获得的租房补贴金额，
 *   可用于后续计算实际租金（月租金 - 补贴），
 *   但本版本仅做记录，未做自动计算。
 * - workYears 字段可用于筛选高信用租客（工龄越长通常越稳定）。
 */
typedef struct Tenant {
    char idCard[MAX_STR];       /* 身份证号（唯一标识） */
    char name[MAX_STR];         /* 租客姓名 */
    char workplace[MAX_STR];    /* 工作单位 */
    int workYears;              /* 工龄（年） */
    char phone[MAX_STR];        /* 联系方式 */
    double subsidy;             /* 租房补贴（元/月） */
    struct Tenant *next;        /* 链表后继指针 */
} Tenant;

/*
 * 租房登记结构体（Rental）
 *
 * 作为 House 和 Tenant 之间的关联实体（中间表），
 * 记录每一次租房行为的完整信息。
 *
 * 设计说明：
 * - 使用 tenantId + houseCert 两个外键分别关联租客和房屋，
 *   形成 N:1 的关系（一个租客可签多份合同，一份合同对应一套房）。
 * - active 字段用于标记合同状态：退房时置为 0 而非删除记录，
 *   实现了逻辑删除（软删除），保留历史记录便于审计和查询。
 * - contractNo（合同号）作为租房登记的唯一标识，
 *   用于退房操作时的精确查找。
 */
typedef struct Rental {
    char tenantId[MAX_STR];     /* 租客身份证号（外键） */
    char houseCert[MAX_STR];    /* 房屋房产证号（外键） */
    char checkIn[MAX_STR];      /* 入住时间（YYYY-MM-DD） */
    char contractNo[MAX_STR];   /* 合同号（唯一标识） */
    char remark[MAX_STR];       /* 备注信息 */
    int active;                 /* 合同状态：1=在租，0=已退房 */
    struct Rental *next;        /* 链表后继指针 */
} Rental;

/* ======================== 全局链表头指针 ======================== */
/*
 * 三条链表的全局头指针，采用全局变量而非局部传递的方式，
 * 简化函数间的参数传递。对于课程项目的规模而言，
 * 全局变量是可接受的设计选择。
 *
 * 内存布局示意：
 *   g_houses → [House] → [House] → [House] → NULL
 *   g_tenants→ [Tenant]→ [Tenant]→ NULL
 *   g_rentals→ [Rental]→ [Rental]→ [Rental]→ NULL
 */
House  *g_houses  = NULL;       /* 房屋链表头 */
Tenant *g_tenants = NULL;       /* 租客链表头 */
Rental *g_rentals = NULL;       /* 租房登记链表头 */


/* =================================================================
 *  工具函数模块
 * =================================================================
 *  提供输入输出的基础设施，包括：
 *  - 输入缓冲区管理（防止 scanf 残留字符干扰后续输入）
 *  - 安全的字符串/数值读取（带输入验证）
 *  - 界面美化辅助函数（分隔线、暂停等）
 *
 *  设计原则：
 *  所有用户输入都通过本模块的封装函数完成，
 *  而非直接调用 scanf/fgets，确保输入处理的一致性和健壮性。
 * ================================================================= */

/*
 * clearInput - 清空标准输入缓冲区
 *
 * 功能说明：
 *   消耗 stdin 中剩余的所有字符，直到遇到换行符('\n')或文件结束符(EOF)。
 *   这是处理 scanf 残留数据的标准做法。
 *
 * 使用场景：
 *   scanf 读取数值后，缓冲区中会残留换行符('\n')。
 *   如果不清空，后续的 fgets 会直接读到这个换行符，
 *   导致"跳过输入"的错误现象。
 *
 * 调用时机：
 *   在每次 scanf 之后、fgets 之前调用。
 */
static void clearInput(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

/*
 * readLine - 安全读取一行字符串
 *
 * 功能说明：
 *   显示提示信息后，从标准输入读取一行文本，
 *   自动去除末尾的换行符，提供干净的字符串。
 *
 * 参数说明：
 *   prompt - 显示给用户的提示信息（如"请输入姓名："）
 *   buf    - 目标缓冲区，读取的字符串将存储在此
 *   size   - 缓冲区大小，防止缓冲区溢出
 *
 * 安全性：
 *   - 使用 fgets 而非 gets，限制读取长度防止缓冲区溢出
 *   - 手动去除末尾换行符，使后续字符串比较更方便
 */
static void readLine(const char *prompt, char *buf, int size)
{
    printf("%s", prompt);
    if (fgets(buf, size, stdin) != NULL) {
        int len = (int)strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';    /* 去除换行符 */
        }
    }
}

/*
 * readInt - 循环读取合法整数
 *
 * 功能说明：
 *   持续提示用户输入，直到成功解析出一个合法的整数值。
 *   对非法输入（如字母、特殊字符）进行容错处理。
 *
 * 参数说明：
 *   prompt - 显示给用户的提示信息
 *
 * 返回值：
 *   用户输入的合法整数值
 *
 * 容错机制：
 *   scanf 返回值不为 1 时，说明输入不是整数，
 *   此时清空缓冲区并重新提示，直到获得合法输入。
 */
static int readInt(const char *prompt)
{
    int val;
    printf("%s", prompt);
    while (scanf("%d", &val) != 1) {
        printf("输入无效，请重新输入：");
        clearInput();
    }
    clearInput();
    return val;
}

/*
 * readDouble - 循环读取合法浮点数
 *
 * 功能说明：
 *   与 readInt 类似，持续提示直到成功读取一个合法的浮点数。
 *
 * 参数说明：
 *   prompt - 显示给用户的提示信息
 *
 * 返回值：
 *   用户输入的合法浮点数值
 */
static double readDouble(const char *prompt)
{
    double val;
    printf("%s", prompt);
    while (scanf("%lf", &val) != 1) {
        printf("输入无效，请重新输入：");
        clearInput();
    }
    clearInput();
    return val;
}

/*
 * pauseScreen - 暂停屏幕等待用户确认
 *
 * 功能说明：
 *   在操作完成后暂停界面，让用户有时间查看输出结果。
 *   用户按回车键后继续执行。
 *
 * 实现细节：
 *   使用 getchar() 等待回车。由于前面的 clearInput() 已经
 *   清空了缓冲区，此处的 getchar() 会正确等待用户的新输入。
 */
static void pauseScreen(void)
{
    printf("\n按回车键继续...");
    getchar();
}

/*
 * printDivider - 打印视觉分隔线
 *
 * 功能说明：
 *   在控制台输出一条由连字符组成的分隔线，
 *   用于在表格标题和数据行之间提供视觉分隔，美化界面。
 */
static void printDivider(void)
{
    printf("------------------------------------------------------------\n");
}


/* =================================================================
 *  房屋管理模块
 * =================================================================
 *  实现房屋信息的完整 CRUD（增删改查）操作：
 *
 *  - createHouse()   创建房屋节点（工厂函数）
 *  - addHouse()      添加房屋信息（带唯一性校验）
 *  - listHouses()    浏览所有房屋（表格展示）
 *  - findHouseByCert() 按房产证号查找（核心查找函数）
 *  - queryHouse()    查询单个房屋详情
 *  - modifyHouse()   修改房屋信息（支持部分更新）
 *  - deleteHouse()   删除房屋（带引用完整性检查）
 *
 *  数据一致性约束：
 *  - certNo（房产证号）全局唯一，添加时必须校验
 *  - 已有在租合同的房屋不允许删除（外键完整性）
 * ================================================================= */

/*
 * createHouse - 创建房屋节点（工厂函数）
 *
 * 功能说明：
 *   在堆上分配一块 House 结构体大小的内存，
 *   将传入的参数拷贝到对应字段，并初始化默认状态。
 *
 * 参数说明：
 *   addr   - 房屋地址字符串
 *   cert   - 房产证号字符串
 *   layout - 户型字符串（如"两室一厅"）
 *   area   - 房屋面积（平方米），应为正数
 *   deco   - 装修等级字符串（简装/精装/豪装）
 *   rent   - 月租金（元），应为正数
 *
 * 返回值：
 *   成功：新创建的 House 节点指针
 *   失败：NULL（内存分配失败时）
 *
 * 安全性：
 *   所有字符串字段使用 strncpy 进行长度限制拷贝，
 *   并手动添加 '\0' 终止符，防止缓冲区溢出。
 *   这是 C 语言字符串处理的最佳实践。
 *
 * 初始状态：
 *   isRented = 0（新创建的房屋默认为空闲状态）
 *   next = NULL（孤立节点，尚未加入链表）
 */
static House *createHouse(const char *addr, const char *cert,
                           const char *layout, double area,
                           const char *deco, double rent)
{
    House *h = (House *)malloc(sizeof(House));
    if (!h) {
        printf("内存分配失败！\n");
        return NULL;
    }

    /* 安全拷贝字符串字段，限制长度为 MAX_STR-1，预留终止符位置 */
    strncpy(h->address,    addr,   MAX_STR - 1);
    h->address[MAX_STR - 1]    = '\0';
    strncpy(h->certNo,     cert,   MAX_STR - 1);
    h->certNo[MAX_STR - 1]     = '\0';
    strncpy(h->layout,     layout, MAX_STR - 1);
    h->layout[MAX_STR - 1]     = '\0';
    strncpy(h->decoration, deco,   MAX_STR - 1);
    h->decoration[MAX_STR - 1]  = '\0';

    /* 数值字段直接赋值 */
    h->area        = area;
    h->monthlyRent = rent;
    h->isRented    = 0;     /* 新建房屋默认空闲 */
    h->next        = NULL;  /* 孤立节点，等待插入链表 */

    return h;
}

/*
 * addHouse - 添加房屋信息
 *
 * 功能说明：
 *   交互式地从用户获取房屋信息，经过唯一性校验后
 *   创建节点并插入房屋链表的尾部（尾插法）。
 *
 * 业务流程：
 *   1. 依次提示用户输入房屋的各项信息
 *   2. 遍历链表检查房产证号是否已存在（唯一性约束）
 *   3. 调用 createHouse() 创建新节点
 *   4. 使用尾插法将节点添加到链表末尾
 *
 * 为什么使用尾插法而非头插法：
 *   尾插法保持数据的录入顺序（先录入的在前），
 *   使浏览列表时数据按时间顺序排列，更符合用户预期。
 *   头插法虽然 O(1) 更快，但会反转顺序。
 */
static void addHouse(void)
{
    char addr[MAX_STR], cert[MAX_STR], layout[MAX_STR], deco[MAX_STR];
    double area, rent;

    printf("\n=== 添加房屋信息 ===\n");
    readLine("请输入地址：",                        addr,   MAX_STR);
    readLine("请输入房产证号：",                     cert,   MAX_STR);
    readLine("请输入户型：",                        layout, MAX_STR);
    area = readDouble("请输入面积（平方米）：");
    readLine("请输入装修等级（简装/精装/豪装）：",    deco,   MAX_STR);
    rent = readDouble("请输入月租金（元）：");

    /*--- 唯一性校验：遍历链表检查房产证号是否重复 ---*/
    House *p = g_houses;
    while (p) {
        if (strcmp(p->certNo, cert) == 0) {
            printf("错误：房产证号 %s 已存在！\n", cert);
            return;     /* 重复则直接返回，不创建节点 */
        }
        p = p->next;
    }

    /*--- 创建新节点 ---*/
    House *h = createHouse(addr, cert, layout, area, deco, rent);
    if (!h) return;     /* 内存分配失败 */

    /*--- 尾插法：找到链表末尾，将新节点挂载上去 ---*/
    if (!g_houses) {
        /* 链表为空，新节点直接成为头节点 */
        g_houses = h;
    } else {
        /* 遍历到链表最后一个节点 */
        House *tail = g_houses;
        while (tail->next) tail = tail->next;
        tail->next = h;     /* 将新节点挂到最后 */
    }
    printf("房屋信息添加成功！\n");
}

/*
 * listHouses - 浏览所有房屋信息
 *
 * 功能说明：
 *   以格式化表格的形式遍历并显示链表中所有房屋的概要信息。
 *   包括地址、房产证号、户型、面积、装修、月租金和当前状态。
 *
 * 显示格式：
 *   采用 printf 的格式化输出实现列对齐，
 *   中文字符由于占两个字节宽度，对齐可能不完美，
 *   但在终端中基本可读。
 */
static void listHouses(void)
{
    printf("\n=== 房屋信息列表 ===\n");
    if (!g_houses) {
        printf("暂无房屋信息。\n");
        return;
    }

    /*--- 表头 ---*/
    printDivider();
    printf("%-16s %-16s %-10s %8s %-8s %10s %s\n",
           "地址", "房产证号", "户型", "面积", "装修", "月租金", "状态");
    printDivider();

    /*--- 遍历链表，逐行输出 ---*/
    House *p = g_houses;
    int count = 0;
    while (p) {
        printf("%-16s %-16s %-10s %6.1f㎡ %-8s %8.0f元  %s\n",
               p->address, p->certNo, p->layout,
               p->area, p->decoration, p->monthlyRent,
               p->isRented ? "已租" : "空闲");
        p = p->next;
        count++;
    }

    /*--- 表尾统计 ---*/
    printDivider();
    printf("共 %d 套房屋\n", count);
}

/*
 * findHouseByCert - 按房产证号查找房屋
 *
 * 功能说明：
 *   遍历房屋链表，逐个比较房产证号，返回匹配的节点指针。
 *   这是房屋模块的核心查找函数，被查询、修改、删除等操作复用。
 *
 * 算法分析：
 *   时间复杂度：O(n)，n 为房屋数量（顺序查找）
 *   空间复杂度：O(1)，仅使用一个指针变量
 *
 *   对于课程项目的数据规模（通常 < 1000 条），
 *   顺序查找完全够用。若需优化，可改用哈希表或二叉搜索树。
 *
 * 参数说明：
 *   cert - 要查找的房产证号字符串
 *
 * 返回值：
 *   找到：对应 House 节点的指针
 *   未找到：NULL
 */
static House *findHouseByCert(const char *cert)
{
    House *p = g_houses;
    while (p) {
        if (strcmp(p->certNo, cert) == 0)
            return p;       /* 找到匹配节点 */
        p = p->next;
    }
    return NULL;            /* 遍历完毕未找到 */
}

/*
 * queryHouse - 查询房屋信息
 *
 * 功能说明：
 *   根据用户输入的房产证号，查找并以详情格式显示房屋的全部字段。
 *   与 listHouses 的表格概览不同，本函数显示单个房屋的完整信息。
 */
static void queryHouse(void)
{
    char cert[MAX_STR];
    printf("\n=== 查询房屋信息 ===\n");
    readLine("请输入房产证号：", cert, MAX_STR);

    House *h = findHouseByCert(cert);
    if (!h) {
        printf("未找到房产证号为 %s 的房屋。\n", cert);
        return;
    }

    /*--- 详情展示 ---*/
    printDivider();
    printf("地址：%s\n",       h->address);
    printf("房产证号：%s\n",   h->certNo);
    printf("户型：%s\n",       h->layout);
    printf("面积：%.1f㎡\n",   h->area);
    printf("装修等级：%s\n",   h->decoration);
    printf("月租金：%.0f元\n", h->monthlyRent);
    printf("状态：%s\n",       h->isRented ? "已租" : "空闲");
    printDivider();
}

/*
 * modifyHouse - 修改房屋信息
 *
 * 功能说明：
 *   查找目标房屋后，逐项显示当前值并允许用户输入新值。
 *   用户直接按回车表示不修改该项，实现灵活的部分更新。
 *
 * 交互设计：
 *   - 字符串字段：回车 = 不修改
 *   - 数值字段：输入 0 或负数 = 不修改（使用 atof/atof 判断）
 *   这种设计减少了用户的操作负担，只需修改需要变更的字段。
 *
 * 实现细节：
 *   使用 readLine() 读取用户输入到临时缓冲区，
 *   仅当缓冲区非空时才覆盖原值。
 *   数值字段额外判断 > 0 才更新，避免误输入 0 导致数据丢失。
 */
static void modifyHouse(void)
{
    char cert[MAX_STR];
    printf("\n=== 修改房屋信息 ===\n");
    readLine("请输入要修改的房产证号：", cert, MAX_STR);

    House *h = findHouseByCert(cert);
    if (!h) {
        printf("未找到房产证号为 %s 的房屋。\n", cert);
        return;
    }

    /*--- 显示当前信息，方便用户参考 ---*/
    printf("当前信息：\n");
    printf("  地址：%s | 户型：%s | 面积：%.1f㎡ | 装修：%s | 月租金：%.0f元\n",
           h->address, h->layout, h->area, h->decoration, h->monthlyRent);
    printf("（直接回车表示不修改该项）\n");

    char buf[MAX_STR];

    /*--- 逐项修改：回车跳过，输入新值则覆盖 ---*/
    readLine("新地址：", buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(h->address, buf, MAX_STR - 1);
        h->address[MAX_STR - 1] = '\0';
    }

    readLine("新户型：", buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(h->layout, buf, MAX_STR - 1);
        h->layout[MAX_STR - 1] = '\0';
    }

    readLine("新面积（输入0表示不修改）：", buf, MAX_STR);
    if (strlen(buf) > 0 && atof(buf) > 0) {
        h->area = atof(buf);
    }

    readLine("新装修等级：", buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(h->decoration, buf, MAX_STR - 1);
        h->decoration[MAX_STR - 1] = '\0';
    }

    readLine("新月租金（输入0表示不修改）：", buf, MAX_STR);
    if (strlen(buf) > 0 && atof(buf) > 0) {
        h->monthlyRent = atof(buf);
    }

    printf("房屋信息修改成功！\n");
}

/*
 * deleteHouse - 删除房屋信息
 *
 * 功能说明：
 *   查找并删除指定房产证号的房屋记录。
 *   删除前必须检查该房屋是否有在租合同，确保数据引用完整性。
 *
 * 安全约束（引用完整性）：
 *   遍历 Rental 链表，如果存在 active=1 且 houseCert 匹配的记录，
 *   则拒绝删除，提示用户先办理退房。
 *   这是关系数据一致性的基本保障。
 *
 * 链表删除算法：
 *   使用"前驱-当前"双指针法遍历链表：
 *   1. prev 指向前一个节点，cur 指向当前节点
 *   2. 找到目标节点后：
 *      - 若 prev 为空，说明是头节点，更新 g_houses
 *      - 否则，prev->next = cur->next（跳过当前节点）
 *   3. 释放目标节点内存
 *   时间复杂度：O(n)
 */
static void deleteHouse(void)
{
    char cert[MAX_STR];
    printf("\n=== 删除房屋信息 ===\n");
    readLine("请输入要删除的房产证号：", cert, MAX_STR);

    /*--- 引用完整性检查：该房屋是否有在租合同 ---*/
    Rental *r = g_rentals;
    while (r) {
        if (strcmp(r->houseCert, cert) == 0 && r->active) {
            printf("错误：该房屋尚有在租合同，请先办理退房！\n");
            return;     /* 拒绝删除 */
        }
        r = r->next;
    }

    /*--- 链表删除：前驱-当前双指针法 ---*/
    House *prev = NULL, *cur = g_houses;
    while (cur) {
        if (strcmp(cur->certNo, cert) == 0) {
            if (prev)
                prev->next = cur->next;     /* 中间/末尾节点：跳过 */
            else
                g_houses = cur->next;       /* 头节点：更新头指针 */
            free(cur);                      /* 释放内存 */
            printf("房屋信息删除成功！\n");
            return;
        }
        prev = cur;
        cur = cur->next;
    }
    printf("未找到房产证号为 %s 的房屋。\n", cert);
}


/* =================================================================
 *  租客管理模块
 * =================================================================
 *  实现租客信息的完整 CRUD 操作，结构与房屋管理模块对称。
 *
 *  业务规则：
 *  - idCard（身份证号）全局唯一
 *  - 已有在租合同的租客不允许删除
 *
 *  模块间耦合：
 *  - doRent() 需要调用 findTenantById() 验证租客存在
 *  - deleteTenant() 需要查询 Rental 链表检查活跃合同
 * ================================================================= */

/*
 * createTenant - 创建租客节点（工厂函数）
 *
 * 功能说明：
 *   在堆上分配 Tenant 结构体内存，初始化各字段。
 *   与 createHouse() 对称设计，遵循相同的内存安全策略。
 *
 * 参数说明：
 *   id        - 身份证号字符串
 *   name      - 姓名字符串
 *   workplace - 工作单位字符串
 *   years     - 工龄（年），应为非负整数
 *   phone     - 联系方式字符串
 *   subsidy   - 租房补贴金额（元/月），应为非负数
 *
 * 返回值：
 *   成功：新 Tenant 节点指针；失败：NULL
 */
static Tenant *createTenant(const char *id, const char *name,
                             const char *workplace, int years,
                             const char *phone, double subsidy)
{
    Tenant *t = (Tenant *)malloc(sizeof(Tenant));
    if (!t) {
        printf("内存分配失败！\n");
        return NULL;
    }

    /* 安全拷贝字符串字段 */
    strncpy(t->idCard,    id,        MAX_STR - 1);
    t->idCard[MAX_STR - 1]    = '\0';
    strncpy(t->name,      name,      MAX_STR - 1);
    t->name[MAX_STR - 1]      = '\0';
    strncpy(t->workplace, workplace, MAX_STR - 1);
    t->workplace[MAX_STR - 1] = '\0';
    strncpy(t->phone,     phone,     MAX_STR - 1);
    t->phone[MAX_STR - 1]     = '\0';

    /* 数值字段直接赋值 */
    t->workYears = years;
    t->subsidy   = subsidy;
    t->next      = NULL;

    return t;
}

/*
 * addTenant - 添加租客信息
 *
 * 功能说明：
 *   交互式获取租客信息，校验身份证号唯一性后尾插法插入链表。
 *
 * 业务流程：
 *   1. 提示用户输入租客的各项信息
 *   2. 遍历链表检查身份证号是否已存在
 *   3. 创建节点并尾插到链表
 *
 * 与 addHouse() 保持完全对称的交互模式，
 * 降低用户的学习成本。
 */
static void addTenant(void)
{
    char id[MAX_STR], name[MAX_STR], workplace[MAX_STR], phone[MAX_STR];
    int years;
    double subsidy;

    printf("\n=== 添加租客信息 ===\n");
    readLine("请输入身份证号：",     id,        MAX_STR);
    readLine("请输入姓名：",         name,      MAX_STR);
    readLine("请输入工作单位：",     workplace, MAX_STR);
    years = readInt("请输入工龄（年）：");
    readLine("请输入联系方式：",     phone,     MAX_STR);
    subsidy = readDouble("请输入租房补贴（元）：");

    /*--- 唯一性校验 ---*/
    Tenant *p = g_tenants;
    while (p) {
        if (strcmp(p->idCard, id) == 0) {
            printf("错误：身份证号 %s 已存在！\n", id);
            return;
        }
        p = p->next;
    }

    /*--- 创建并插入 ---*/
    Tenant *t = createTenant(id, name, workplace, years, phone, subsidy);
    if (!t) return;

    /* 尾插法 */
    if (!g_tenants) {
        g_tenants = t;
    } else {
        Tenant *tail = g_tenants;
        while (tail->next) tail = tail->next;
        tail->next = t;
    }
    printf("租客信息添加成功！\n");
}

/*
 * listTenants - 浏览所有租客信息
 *
 * 功能说明：
 *   以表格形式显示所有注册租客的概要信息。
 *   格式与 listHouses() 保持风格一致。
 */
static void listTenants(void)
{
    printf("\n=== 租客信息列表 ===\n");
    if (!g_tenants) {
        printf("暂无租客信息。\n");
        return;
    }

    /*--- 表头 ---*/
    printDivider();
    printf("%-20s %-10s %-16s %6s %-14s %10s\n",
           "身份证号", "姓名", "工作单位", "工龄", "联系方式", "租房补贴");
    printDivider();

    /*--- 遍历输出 ---*/
    Tenant *p = g_tenants;
    int count = 0;
    while (p) {
        printf("%-20s %-10s %-16s %4d年 %-14s %8.0f元\n",
               p->idCard, p->name, p->workplace,
               p->workYears, p->phone, p->subsidy);
        p = p->next;
        count++;
    }

    printDivider();
    printf("共 %d 名租客\n", count);
}

/*
 * findTenantById - 按身份证号查找租客
 *
 * 功能说明：
 *   遍历租客链表，返回身份证号匹配的节点指针。
 *   与 findHouseByCert() 对称设计，是租客模块的核心查找函数。
 *
 * 算法：顺序查找，时间复杂度 O(n)
 *
 * 参数说明：
 *   id - 要查找的身份证号字符串
 *
 * 返回值：找到返回节点指针，未找到返回 NULL
 */
static Tenant *findTenantById(const char *id)
{
    Tenant *p = g_tenants;
    while (p) {
        if (strcmp(p->idCard, id) == 0)
            return p;
        p = p->next;
    }
    return NULL;
}

/*
 * queryTenant - 查询租客信息
 *
 * 功能说明：
 *   根据身份证号查找并显示单个租客的完整详细信息。
 */
static void queryTenant(void)
{
    char id[MAX_STR];
    printf("\n=== 查询租客信息 ===\n");
    readLine("请输入身份证号：", id, MAX_STR);

    Tenant *t = findTenantById(id);
    if (!t) {
        printf("未找到身份证号为 %s 的租客。\n", id);
        return;
    }

    printDivider();
    printf("身份证号：%s\n",   t->idCard);
    printf("姓名：%s\n",       t->name);
    printf("工作单位：%s\n",   t->workplace);
    printf("工龄：%d年\n",     t->workYears);
    printf("联系方式：%s\n",   t->phone);
    printf("租房补贴：%.0f元\n", t->subsidy);
    printDivider();
}

/*
 * modifyTenant - 修改租客信息
 *
 * 功能说明：
 *   查找目标租客后逐项修改，回车跳过不修改的字段。
 *   交互模式与 modifyHouse() 完全一致。
 *
 * 特殊处理：
 *   - workYears（工龄）：输入 -1 表示不修改，输入 >= 0 表示更新
 *   - subsidy（补贴）：输入 -1 表示不修改，输入 >= 0 表示更新
 *   使用负数作为"不修改"的哨兵值，因为 0 是合法的工龄和补贴值。
 */
static void modifyTenant(void)
{
    char id[MAX_STR];
    printf("\n=== 修改租客信息 ===\n");
    readLine("请输入要修改的身份证号：", id, MAX_STR);

    Tenant *t = findTenantById(id);
    if (!t) {
        printf("未找到身份证号为 %s 的租客。\n", id);
        return;
    }

    printf("当前信息：\n");
    printf("  姓名：%s | 工作单位：%s | 工龄：%d年 | 联系方式：%s | 补贴：%.0f元\n",
           t->name, t->workplace, t->workYears, t->phone, t->subsidy);
    printf("（直接回车表示不修改该项）\n");

    char buf[MAX_STR];

    readLine("新姓名：", buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(t->name, buf, MAX_STR - 1);
        t->name[MAX_STR - 1] = '\0';
    }

    readLine("新工作单位：", buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(t->workplace, buf, MAX_STR - 1);
        t->workplace[MAX_STR - 1] = '\0';
    }

    readLine("新工龄（输入-1表示不修改）：", buf, MAX_STR);
    if (strlen(buf) > 0 && atoi(buf) >= 0) {
        t->workYears = atoi(buf);
    }

    readLine("新联系方式：", buf, MAX_STR);
    if (strlen(buf) > 0) {
        strncpy(t->phone, buf, MAX_STR - 1);
        t->phone[MAX_STR - 1] = '\0';
    }

    readLine("新租房补贴（输入-1表示不修改）：", buf, MAX_STR);
    if (strlen(buf) > 0 && atof(buf) >= 0) {
        t->subsidy = atof(buf);
    }

    printf("租客信息修改成功！\n");
}

/*
 * deleteTenant - 删除租客信息
 *
 * 功能说明：
 *   查找并删除指定身份证号的租客。
 *   删除前检查该租客是否有在租合同（引用完整性）。
 *
 * 链表删除算法与 deleteHouse() 相同：
 *   前驱-当前双指针法，时间复杂度 O(n)
 */
static void deleteTenant(void)
{
    char id[MAX_STR];
    printf("\n=== 删除租客信息 ===\n");
    readLine("请输入要删除的身份证号：", id, MAX_STR);

    /*--- 引用完整性检查 ---*/
    Rental *r = g_rentals;
    while (r) {
        if (strcmp(r->tenantId, id) == 0 && r->active) {
            printf("错误：该租客尚有在租合同，请先办理退房！\n");
            return;
        }
        r = r->next;
    }

    /*--- 链表删除 ---*/
    Tenant *prev = NULL, *cur = g_tenants;
    while (cur) {
        if (strcmp(cur->idCard, id) == 0) {
            if (prev)
                prev->next = cur->next;
            else
                g_tenants = cur->next;
            free(cur);
            printf("租客信息删除成功！\n");
            return;
        }
        prev = cur;
        cur = cur->next;
    }
    printf("未找到身份证号为 %s 的租客。\n", id);
}


/* =================================================================
 *  租房登记管理模块
 * =================================================================
 *  实现租房（入住）和退房的核心业务操作。
 *
 *  业务流程：
 *  - 租房（doRent）：
 *    验证租客 → 验证房屋 → 验证房屋空闲 → 检查合同号唯一
 *    → 创建登记记录 → 标记房屋已租
 *
 *  - 退房（doCheckout）：
 *    查找在租合同 → 释放房屋状态 → 标记合同已退房
 *
 *  这两个操作是系统最核心的业务逻辑，
 *  涉及跨模块的数据一致性维护。
 * ================================================================= */

/*
 * createRental - 创建租房登记节点（工厂函数）
 *
 * 功能说明：
 *   分配内存并初始化租房登记结构体。
 *   active 字段默认设为 1（在租状态），
 *   因为新创建的登记记录一定是刚刚办理的入住。
 *
 * 参数说明：
 *   tid      - 租客身份证号
 *   hcert    - 房屋房产证号
 *   checkin  - 入住时间（YYYY-MM-DD 格式）
 *   contract - 合同号
 *   remark   - 备注信息（可为空字符串）
 *
 * 返回值：成功返回 Rental 节点指针，失败返回 NULL
 */
static Rental *createRental(const char *tid, const char *hcert,
                             const char *checkin, const char *contract,
                             const char *remark)
{
    Rental *r = (Rental *)malloc(sizeof(Rental));
    if (!r) {
        printf("内存分配失败！\n");
        return NULL;
    }

    /* 安全拷贝所有字符串字段 */
    strncpy(r->tenantId,   tid,      MAX_STR - 1);
    r->tenantId[MAX_STR - 1]   = '\0';
    strncpy(r->houseCert,  hcert,    MAX_STR - 1);
    r->houseCert[MAX_STR - 1]  = '\0';
    strncpy(r->checkIn,    checkin,  MAX_STR - 1);
    r->checkIn[MAX_STR - 1]    = '\0';
    strncpy(r->contractNo, contract, MAX_STR - 1);
    r->contractNo[MAX_STR - 1] = '\0';
    strncpy(r->remark,     remark,   MAX_STR - 1);
    r->remark[MAX_STR - 1]     = '\0';

    r->active = 1;      /* 新登记默认为在租状态 */
    r->next   = NULL;

    return r;
}

/*
 * doRent - 租房登记操作
 *
 * 功能说明：
 *   完成一次完整的租房业务流程，是系统最核心的业务函数。
 *
 * 业务流程（严格按顺序执行）：
 *   步骤 1：验证租客存在 —— 通过身份证号在 Tenant 链表中查找
 *   步骤 2：验证房屋存在 —— 通过房产证号在 House 链表中查找
 *   步骤 3：验证房屋空闲 —— 检查 House.isRented 标志
 *   步骤 4：输入合同信息 —— 入住时间、合同号、备注
 *   步骤 5：验证合同号唯一 —— 在 Rental 链表中检查（仅检查 active=1 的）
 *   步骤 6：创建登记记录 —— 调用 createRental() 并尾插到链表
 *   步骤 7：更新房屋状态 —— 将 House.isRented 置为 1
 *
 * 为什么步骤 3 在步骤 4 之前：
 *   如果房屋已被租出，没必要让用户继续输入其他信息，
 *   尽早失败（Fail Fast）提升用户体验。
 *
 * 为什么步骤 5 只检查 active=1 的合同号：
 *   已退房的合同号可以被复用（软删除设计），
 *   只有在租合同的合同号才需要保持唯一。
 */
static void doRent(void)
{
    char tid[MAX_STR], hcert[MAX_STR], checkin[MAX_STR];
    char contract[MAX_STR], remark[MAX_STR];

    printf("\n=== 租房登记 ===\n");
    readLine("请输入租客身份证号：", tid, MAX_STR);
    readLine("请输入房屋房产证号：", hcert, MAX_STR);

    /*--- 步骤 1：验证租客存在 ---*/
    Tenant *t = findTenantById(tid);
    if (!t) {
        printf("错误：未找到身份证号为 %s 的租客，请先添加租客信息。\n", tid);
        return;
    }

    /*--- 步骤 2：验证房屋存在 ---*/
    House *h = findHouseByCert(hcert);
    if (!h) {
        printf("错误：未找到房产证号为 %s 的房屋。\n", hcert);
        return;
    }

    /*--- 步骤 3：验证房屋空闲 ---*/
    if (h->isRented) {
        printf("错误：该房屋已被租出。\n");
        return;
    }

    /*--- 步骤 4：输入合同详细信息 ---*/
    readLine("请输入入住时间（YYYY-MM-DD）：", checkin, MAX_STR);
    readLine("请输入合同号：", contract, MAX_STR);
    readLine("请输入备注（可留空）：", remark, MAX_STR);

    /*--- 步骤 5：验证合同号唯一性（仅检查在租合同） ---*/
    Rental *r = g_rentals;
    while (r) {
        if (strcmp(r->contractNo, contract) == 0 && r->active) {
            printf("错误：合同号 %s 已存在且在租！\n", contract);
            return;
        }
        r = r->next;
    }

    /*--- 步骤 6：创建登记记录并加入链表 ---*/
    Rental *rental = createRental(tid, hcert, checkin, contract, remark);
    if (!rental) return;

    /* 尾插法 */
    if (!g_rentals) {
        g_rentals = rental;
    } else {
        Rental *tail = g_rentals;
        while (tail->next) tail = tail->next;
        tail->next = rental;
    }

    /*--- 步骤 7：更新房屋租赁状态 ---*/
    h->isRented = 1;

    /*--- 操作结果确认 ---*/
    printf("\n租房登记成功！\n");
    printf("租客：%s（%s）\n", t->name, t->idCard);
    printf("房屋：%s（%s）\n", h->address, h->certNo);
    printf("合同号：%s\n", contract);
}

/*
 * doCheckout - 退房操作
 *
 * 功能说明：
 *   根据合同号找到在租记录，解除租客-房屋的租赁关系。
 *
 * 业务流程：
 *   1. 根据合同号在 Rental 链表中查找 active=1 的记录
 *   2. 找到对应的房屋节点，将 isRented 置为 0（释放房屋）
 *   3. 将 Rental.active 置为 0（标记合同已退房）
 *
 * 设计说明：
 *   退房并不删除 Rental 记录，而是将 active 从 1 改为 0。
 *   这是软删除（逻辑删除）策略，保留了历史记录，
 *   便于后续查询"某租客曾租过哪些房屋"等历史信息。
 *
 *   退房后，该房屋可被新的租房操作再次出租，
 *   合同号也可以被新的合同复用（因为 doRent 只检查 active=1 的合同号）。
 */
static void doCheckout(void)
{
    char contract[MAX_STR];
    printf("\n=== 退房操作 ===\n");
    readLine("请输入合同号：", contract, MAX_STR);

    Rental *r = g_rentals;
    while (r) {
        if (strcmp(r->contractNo, contract) == 0 && r->active) {
            /*--- 释放房屋：将租赁状态改为空闲 ---*/
            House *h = findHouseByCert(r->houseCert);
            if (h) {
                h->isRented = 0;
            }

            /*--- 标记合同为已退房（软删除） ---*/
            r->active = 0;

            printf("退房成功！\n");
            printf("租客身份证：%s\n", r->tenantId);
            printf("房屋房产证号：%s\n", r->houseCert);
            return;
        }
        r = r->next;
    }
    printf("未找到合同号为 %s 的在租合同。\n", contract);
}

/*
 * listRentals - 浏览所有租房登记
 *
 * 功能说明：
 *   以表格形式显示所有租房登记记录，包括在租和已退房的历史记录。
 *   不做 active 过滤，展示完整的租赁历史。
 */
static void listRentals(void)
{
    printf("\n=== 租房登记列表 ===\n");
    if (!g_rentals) {
        printf("暂无租房登记信息。\n");
        return;
    }

    /*--- 表头 ---*/
    printDivider();
    printf("%-20s %-16s %-12s %-16s %-6s %s\n",
           "租客身份证号", "房屋房产证号", "入住时间", "合同号", "状态", "备注");
    printDivider();

    /*--- 遍历输出 ---*/
    Rental *p = g_rentals;
    int count = 0;
    while (p) {
        printf("%-20s %-16s %-12s %-16s %-6s %s\n",
               p->tenantId, p->houseCert, p->checkIn,
               p->contractNo, p->active ? "在租" : "已退", p->remark);
        p = p->next;
        count++;
    }

    printDivider();
    printf("共 %d 条记录\n", count);
}


/* =================================================================
 *  数据持久化模块（文件读写）
 * =================================================================
 *  实现三类数据的文件存储和加载，确保程序退出后数据不丢失。
 *
 *  文件格式设计：
 *  - 采用纯文本格式（.dat），便于人工检查和调试
 *  - 字段之间使用制表符（\t）分隔
 *  - 每条记录占一行，以换行符结尾
 *  - 使用 %[^\t] 格式说明符读取含空格的字符串
 *
 *  为什么选择制表符分隔而非逗号分隔（CSV）：
 *   因为地址、备注等字段可能包含逗号，
 *   使用制表符作为分隔符可以避免字段内容中的逗号造成解析错误。
 *
 *  持久化时机：
 *   - 用户主动选择"保存数据到文件"
 *   - 程序退出时自动保存
 *   - 不做实时自动保存（避免频繁磁盘 IO 影响性能）
 * ================================================================= */

/*
 * saveHouses - 保存房屋数据到文件
 *
 * 功能说明：
 *   遍历房屋链表，将每条记录以制表符分隔的格式写入 houses.dat。
 *
 * 输出格式（每行）：
 *   地址\t房产证号\t户型\t面积\t装修\t月租金\t租赁状态\n
 *
 * 注意：
 *   使用 "w" 模式打开文件，会覆盖原有内容（全量写入），
 *   而非追加模式，确保文件内容与内存数据完全一致。
 */
static void saveHouses(void)
{
    FILE *fp = fopen(FILE_HOUSE, "w");
    if (!fp) {
        printf("警告：无法打开 %s 进行写入。\n", FILE_HOUSE);
        return;
    }

    House *p = g_houses;
    while (p) {
        fprintf(fp, "%s\t%s\t%s\t%.1f\t%s\t%.0f\t%d\n",
                p->address, p->certNo, p->layout,
                p->area, p->decoration, p->monthlyRent, p->isRented);
        p = p->next;
    }
    fclose(fp);
}

/*
 * loadHouses - 从文件加载房屋数据
 *
 * 功能说明：
 *   读取 houses.dat 文件，逐行解析字段并创建房屋节点加入链表。
 *
 * 格式说明符解析：
 *   %127[^\t] — 读取最多 127 个非制表符字符（即一个字段）
 *   %lf       — 读取双精度浮点数
 *   %d        — 读取整数
 *   前导空格  — 跳过行首空白字符（兼容不同换行格式）
 *
 * 返回值检查：
 *   fscanf 返回成功匹配的字段数，必须等于预期值（7）才处理。
 *   如果文件格式损坏或字段数不匹配，该行会被跳过，
 *   避免将错误数据加载到内存中。
 *
 * 容错设计：
 *   文件不存在时静默返回（首次运行时 .dat 文件尚未创建），
 *   不输出错误信息，避免吓到用户。
 */
static void loadHouses(void)
{
    FILE *fp = fopen(FILE_HOUSE, "r");
    if (!fp) return;  /* 文件不存在时静默返回 */

    char addr[MAX_STR], cert[MAX_STR], layout[MAX_STR], deco[MAX_STR];
    double area, rent;
    int rented;

    while (fscanf(fp, " %127[^\t]\t%127[^\t]\t%127[^\t]\t%lf\t%127[^\t]\t%lf\t%d",
                  addr, cert, layout, &area, deco, &rent, &rented) == 7) {
        House *h = createHouse(addr, cert, layout, area, deco, rent);
        if (h) {
            h->isRented = rented;   /* 恢复租赁状态 */
            /* 尾插法保持原始顺序 */
            if (!g_houses) {
                g_houses = h;
            } else {
                House *tail = g_houses;
                while (tail->next) tail = tail->next;
                tail->next = h;
            }
        }
    }
    fclose(fp);
}

/*
 * saveTenants - 保存租客数据到文件
 *
 * 功能说明：
 *   遍历租客链表，以制表符分隔格式写入 tenants.dat。
 *
 * 输出格式（每行）：
 *   身份证号\t姓名\t工作单位\t工龄\t联系方式\t补贴\n
 */
static void saveTenants(void)
{
    FILE *fp = fopen(FILE_TENANT, "w");
    if (!fp) {
        printf("警告：无法打开 %s 进行写入。\n", FILE_TENANT);
        return;
    }

    Tenant *p = g_tenants;
    while (p) {
        fprintf(fp, "%s\t%s\t%s\t%d\t%s\t%.0f\n",
                p->idCard, p->name, p->workplace,
                p->workYears, p->phone, p->subsidy);
        p = p->next;
    }
    fclose(fp);
}

/*
 * loadTenants - 从文件加载租客数据
 *
 * 功能说明：
 *   读取 tenants.dat，逐行解析并创建租客节点加入链表。
 *   格式与 loadHouses() 对称设计。
 */
static void loadTenants(void)
{
    FILE *fp = fopen(FILE_TENANT, "r");
    if (!fp) return;

    char id[MAX_STR], name[MAX_STR], workplace[MAX_STR], phone[MAX_STR];
    int years;
    double subsidy;

    while (fscanf(fp, " %127[^\t]\t%127[^\t]\t%127[^\t]\t%d\t%127[^\t]\t%lf",
                  id, name, workplace, &years, phone, &subsidy) == 6) {
        Tenant *t = createTenant(id, name, workplace, years, phone, subsidy);
        if (t) {
            if (!g_tenants) {
                g_tenants = t;
            } else {
                Tenant *tail = g_tenants;
                while (tail->next) tail = tail->next;
                tail->next = t;
            }
        }
    }
    fclose(fp);
}

/*
 * saveRentals - 保存租房登记数据到文件
 *
 * 功能说明：
 *   遍历租房登记链表，以制表符分隔格式写入 rentals.dat。
 *
 * 输出格式（每行）：
 *   租客身份证号\t房屋房产证号\t入住时间\t合同号\t备注\t状态\n
 *
 * 注意：active 字段以整数（0/1）形式存储，
 *   加载时直接恢复，不需要字符串到枚举的转换。
 */
static void saveRentals(void)
{
    FILE *fp = fopen(FILE_RENTAL, "w");
    if (!fp) {
        printf("警告：无法打开 %s 进行写入。\n", FILE_RENTAL);
        return;
    }

    Rental *p = g_rentals;
    while (p) {
        fprintf(fp, "%s\t%s\t%s\t%s\t%s\t%d\n",
                p->tenantId, p->houseCert, p->checkIn,
                p->contractNo, p->remark, p->active);
        p = p->next;
    }
    fclose(fp);
}

/*
 * loadRentals - 从文件加载租房登记数据
 *
 * 功能说明：
 *   读取 rentals.dat，逐行解析并创建登记节点加入链表。
 *   加载后 r->active 会被设为文件中保存的状态值。
 */
static void loadRentals(void)
{
    FILE *fp = fopen(FILE_RENTAL, "r");
    if (!fp) return;

    char tid[MAX_STR], hcert[MAX_STR], checkin[MAX_STR];
    char contract[MAX_STR], remark[MAX_STR];
    int active;

    while (fscanf(fp, " %127[^\t]\t%127[^\t]\t%127[^\t]\t%127[^\t]\t%127[^\t]\t%d",
                  tid, hcert, checkin, contract, remark, &active) == 6) {
        Rental *r = createRental(tid, hcert, checkin, contract, remark);
        if (r) {
            r->active = active;     /* 恢复合同状态 */
            if (!g_rentals) {
                g_rentals = r;
            } else {
                Rental *tail = g_rentals;
                while (tail->next) tail = tail->next;
                tail->next = r;
            }
        }
    }
    fclose(fp);
}

/*
 * saveAll - 保存所有数据到文件
 *
 * 功能说明：
 *   依次调用三个保存函数，将内存中的全部数据持久化到磁盘。
 *   调用时机：用户手动保存 或 程序退出时自动保存。
 */
static void saveAll(void)
{
    saveHouses();
    saveTenants();
    saveRentals();
    printf("所有数据已保存到文件。\n");
}

/*
 * loadAll - 从文件加载所有数据
 *
 * 功能说明：
 *   程序启动时依次加载三类数据到内存链表中。
 *   如果某个文件不存在，对应的 load 函数会静默跳过。
 */
static void loadAll(void)
{
    loadHouses();
    loadTenants();
    loadRentals();
}


/* =================================================================
 *  内存释放模块
 * =================================================================
 *  程程退出前释放所有动态分配的链表节点内存。
 *
 *  为什么需要手动释放：
 *   虽然程序退出时操作系统会回收所有内存，
 *   但良好的编程习惯要求显式释放每个 malloc 分配的内存。
 *   这有助于使用 Valgrind 等工具检测真正的内存泄漏。
 *
 *  释放策略：
 *   遍历每条链表，用临时指针保存当前节点，
 *   移动到下一个节点后释放当前节点，最后将头指针置为 NULL。
 * ================================================================= */

/*
 * freeAll - 释放所有链表内存
 *
 * 功能说明：
 *   遍历三条全局链表（房屋、租客、租房登记），
 *   逐个释放节点内存，最后将头指针置为 NULL。
 *
 * 释放模式（以房屋链表为例）：
 *   while (h) {
 *       House *tmp = h;   // 保存当前节点
 *       h = h->next;      // 移动到下一个
 *       free(tmp);         // 释放当前节点
 *   }
 *   这是链表遍历释放的标准模式，避免释放后访问已释放内存。
 */
static void freeAll(void)
{
    /*--- 释放房屋链表 ---*/
    House *h = g_houses;
    while (h) {
        House *tmp = h;
        h = h->next;
        free(tmp);
    }
    g_houses = NULL;

    /*--- 释放租客链表 ---*/
    Tenant *t = g_tenants;
    while (t) {
        Tenant *tmp = t;
        t = t->next;
        free(tmp);
    }
    g_tenants = NULL;

    /*--- 释放租房登记链表 ---*/
    Rental *r = g_rentals;
    while (r) {
        Rental *tmp = r;
        r = r->next;
        free(tmp);
    }
    g_rentals = NULL;
}


/* =================================================================
 *  测试数据模块
 * =================================================================
 *  提供内置的测试数据集，用于快速体验和验证系统功能。
 *  测试数据直接在内存中构建，不经过文件读写。
 *
 *  测试数据规模：
 *   - 房屋：5 套（3 套已租，2 套空闲）
 *   - 租客：5 名
 *   - 租房登记：3 条（对应 3 套已租房屋）
 *
 *  数据设计意图：
 *   已租房屋数（3）< 租客数（5），说明有 2 名租客尚未租房，
 *   用户可以尝试为他们办理租房登记，验证系统的业务流程。
 * ================================================================= */

/*
 * loadTestData - 加载内置测试数据
 *
 * 功能说明：
 *   在内存中直接创建测试数据的链表结构，不依赖文件。
 *   用于快速验证系统各模块功能是否正常工作。
 *
 * 测试场景覆盖：
 *   - 5 套房屋中 3 套已租、2 套空闲 → 可测试租房和退房
 *   - 5 名租客中有 2 名未租房 → 可测试新租房流程
 *   - 3 条在租记录 → 可测试退房操作
 *   - 数据包含各种户型、装修等级 → 测试显示格式的兼容性
 */
static void loadTestData(void)
{
    printf("\n正在加载测试数据...\n");

    /*--- 创建 5 套测试房屋 ---*/
    House *h1 = createHouse("朝阳区幸福路88号",  "BJ20250001", "两室一厅", 85.5,  "精装", 6500);
    House *h2 = createHouse("海淀区学院路12号",  "BJ20250002", "三室两厅", 120.0, "豪装", 12000);
    House *h3 = createHouse("西城区长安街1号",   "BJ20250003", "一室一厅", 50.0,  "简装", 4000);
    House *h4 = createHouse("丰台区南四环55号",  "BJ20250004", "两室一厅", 78.0,  "精装", 5800);
    House *h5 = createHouse("通州区梨园路20号",  "BJ20250005", "三室一厅", 95.0,  "简装", 4500);

    /* 手动串成链表（比尾插法更直观，适合初始化场景） */
    g_houses = h1;
    h1->next = h2; h2->next = h3; h3->next = h4; h4->next = h5;

    /*--- 创建 5 名测试租客 ---*/
    Tenant *t1 = createTenant("110105199001011234", "张三", "中关村科技公司",  5, "13800001111", 800);
    Tenant *t2 = createTenant("110108199202022345", "李四", "望京互联网公司",  3, "13900002222", 600);
    Tenant *t3 = createTenant("110102198803033456", "王五", "金融街投资公司",  8, "13700003333", 1200);
    Tenant *t4 = createTenant("110106199504044567", "赵六", "国贸广告公司",    2, "13600004444", 500);
    Tenant *t5 = createTenant("110111199105055678", "钱七", "亦庄生物科技园",  6, "13500005555", 900);

    /* 手动串成链表 */
    g_tenants = t1;
    t1->next = t2; t2->next = t3; t3->next = t4; t4->next = t5;

    /*--- 创建 3 条测试租房登记 ---*/
    Rental *r1 = createRental("110105199001011234", "BJ20250001", "2025-03-01", "HT20250301001", "首次签约");
    Rental *r2 = createRental("110108199202022345", "BJ20250002", "2025-04-15", "HT20250415001", "公司担保");
    Rental *r3 = createRental("110102198803033456", "BJ20250004", "2025-05-01", "HT20250501001", "半年短租");

    /* 手动串成链表 */
    g_rentals = r1;
    r1->next = r2; r2->next = r3;

    /*--- 同步房屋租赁状态 ---*/
    /* 有 3 条租房登记，对应 3 套房屋需要标记为已租 */
    h1->isRented = 1;   /* 朝阳区幸福路88号 — 张三租住 */
    h2->isRented = 1;   /* 海淀区学院路12号 — 李四租住 */
    h4->isRented = 1;   /* 丰台区南四环55号 — 王五租住 */

    /* h3 和 h5 保持 isRented=0（空闲），可供新租客选择 */

    printf("测试数据加载完成！\n");
    printf("  - 房屋 5 套（3 套已租，2 套空闲）\n");
    printf("  - 租客 5 名\n");
    printf("  - 租房登记 3 条\n");
}


/* =================================================================
 *  子菜单模块
 * =================================================================
 *  每个管理模块拥有独立的子菜单，采用 do-while 循环
 *  持续显示菜单直到用户选择返回（输入 0）。
 *
 *  菜单设计模式：
 *   do {
 *       显示菜单选项
 *       读取用户选择
 *       switch 分发到对应功能函数
 *   } while (choice != 0);
 *
 *   这种模式保证菜单至少显示一次，
 *   且用户可以连续执行多项操作而无需返回主菜单。
 * ================================================================= */

/*
 * menuHouse - 房屋管理子菜单
 *
 * 功能说明：
 *   提供房屋信息的增删改查五项操作入口，
 *   输入 0 返回主菜单。
 *
 * 菜单选项：
 *   1 - 添加：录入新的房屋信息
 *   2 - 浏览：以表格查看所有房屋
 *   3 - 查询：按房产证号查看详情
 *   4 - 修改：更新已有房屋信息
 *   5 - 删除：移除房屋记录（需无在租合同）
 *   0 - 返回主菜单
 */
static void menuHouse(void)
{
    int choice;
    do {
        printf("\n");
        printDivider();
        printf("          【房屋信息管理】\n");
        printDivider();
        printf("  1. 添加房屋信息\n");
        printf("  2. 浏览房屋信息\n");
        printf("  3. 查询房屋信息\n");
        printf("  4. 修改房屋信息\n");
        printf("  5. 删除房屋信息\n");
        printf("  0. 返回主菜单\n");
        printDivider();
        choice = readInt("请选择操作：");

        switch (choice) {
            case 1: addHouse();    break;
            case 2: listHouses();  break;
            case 3: queryHouse();  break;
            case 4: modifyHouse(); break;
            case 5: deleteHouse(); break;
            case 0: break;
            default: printf("无效选择，请重新输入。\n");
        }
    } while (choice != 0);
}

/*
 * menuTenant - 租客管理子菜单
 *
 * 功能说明：
 *   提供租客信息的增删改查五项操作入口。
 *   菜单结构与 menuHouse() 完全对称。
 */
static void menuTenant(void)
{
    int choice;
    do {
        printf("\n");
        printDivider();
        printf("          【租客信息管理】\n");
        printDivider();
        printf("  1. 添加租客信息\n");
        printf("  2. 浏览租客信息\n");
        printf("  3. 查询租客信息\n");
        printf("  4. 修改租客信息\n");
        printf("  5. 删除租客信息\n");
        printf("  0. 返回主菜单\n");
        printDivider();
        choice = readInt("请选择操作：");

        switch (choice) {
            case 1: addTenant();    break;
            case 2: listTenants();  break;
            case 3: queryTenant();  break;
            case 4: modifyTenant(); break;
            case 5: deleteTenant(); break;
            case 0: break;
            default: printf("无效选择，请重新输入。\n");
        }
    } while (choice != 0);
}

/*
 * menuRental - 租房登记管理子菜单
 *
 * 功能说明：
 *   提供租房登记、退房和浏览三项操作入口。
 *   这是系统业务逻辑最集中的模块。
 */
static void menuRental(void)
{
    int choice;
    do {
        printf("\n");
        printDivider();
        printf("          【租房登记管理】\n");
        printDivider();
        printf("  1. 租房登记\n");
        printf("  2. 退房操作\n");
        printf("  3. 浏览所有登记\n");
        printf("  0. 返回主菜单\n");
        printDivider();
        choice = readInt("请选择操作：");

        switch (choice) {
            case 1: doRent();      break;
            case 2: doCheckout();  break;
            case 3: listRentals(); break;
            case 0: break;
            default: printf("无效选择，请重新输入。\n");
        }
    } while (choice != 0);
}


/* =================================================================
 *  主菜单与程序入口
 * ================================================================= */

/*
 * menuMain - 主菜单（系统核心控制循环）
 *
 * 功能说明：
 *   系统的顶层控制中心，提供五大功能入口：
 *   1. 房屋信息管理 → 进入子菜单 menuHouse()
 *   2. 租客信息管理 → 进入子菜单 menuTenant()
 *   3. 租房登记管理 → 进入子菜单 menuRental()
 *   4. 保存数据到文件 → 手动触发持久化
 *   0. 退出系统 → 自动保存数据后退出
 *
 * 设计说明：
 *   退出时自动调用 saveAll()，确保数据不丢失。
 *   即使用户忘记手动保存，退出时也会自动持久化。
 */
static void menuMain(void)
{
    int choice;
    do {
        printf("\n");
        printDivider();
        printf("    ╔══════════════════════════════════════╗\n");
        printf("    ║      租 房 信 息 管 理 系 统        ║\n");
        printf("    ╠══════════════════════════════════════╣\n");
        printf("    ║  1. 房屋信息管理                     ║\n");
        printf("    ║  2. 租客信息管理                     ║\n");
        printf("    ║  3. 租房登记管理                     ║\n");
        printf("    ║  4. 保存数据到文件                   ║\n");
        printf("    ║  0. 退出系统                         ║\n");
        printf("    ╚══════════════════════════════════════╝\n");
        printDivider();
        choice = readInt("请选择操作：");

        switch (choice) {
            case 1: menuHouse();  break;
            case 2: menuTenant(); break;
            case 3: menuRental(); break;
            case 4: saveAll();    break;
            case 0:
                /*--- 退出前自动保存所有数据 ---*/
                saveAll();
                printf("感谢使用，再见！\n");
                break;
            default: printf("无效选择，请重新输入。\n");
        }
    } while (choice != 0);
}

/*
 * main - 程序入口函数
 *
 * 功能说明：
 *   程序的起点和终点，负责：
 *   1. 显示欢迎信息和作者信息
 *   2. 让用户选择启动模式（测试数据 / 文件加载）
 *   3. 进入主菜单循环
 *   4. 退出前释放所有动态内存
 *
 * 整体流程：
 *   启动 → 欢迎界面 → 选择模式 → 加载数据 → 主菜单循环 → 保存数据 → 释放内存 → 退出
 *
 * 两种启动模式：
 *   模式 1（测试数据）：加载预设的 5 套房屋、5 名租客、3 条登记，
 *          适合首次体验和功能验证，无需准备数据文件。
 *   模式 2（文件加载）：从 .dat 文件读取历史数据，
 *          适合正常使用，数据在多次运行间保持持久化。
 *
 * 返回值：
 *   0 — 程序正常退出
 */
int main(void)
{
    /*--- 欢迎界面 ---*/
    printf("\n");
    printDivider();
    printf("  欢迎使用 租房信息管理系统\n");
    printf("  作者：惠俊卓\n");
    printDivider();

    /*--- 选择启动模式 ---*/
    printf("\n请选择启动模式：\n");
    printf("  1. 加载测试数据（快速体验系统功能）\n");
    printf("  2. 从文件加载数据（正常使用模式）\n");
    int mode = readInt("请输入选择：");

    if (mode == 1) {
        /* 测试模式：加载预设数据，方便快速体验 */
        loadTestData();
    } else {
        /* 正常模式：从文件恢复历史数据 */
        loadAll();
        printf("数据加载完成。\n");
    }

    /* 暂停让用户查看启动信息 */
    pauseScreen();

    /*--- 进入主菜单循环 ---*/
    menuMain();

    /*--- 程序退出前清理：释放所有链表内存 ---*/
    freeAll();

    return 0;
}
