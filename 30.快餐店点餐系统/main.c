/**
 * ============================================================================
 *
 *    ███████╗ █████╗ ███████╗████████╗    ███████╗ ██████╗  ██████╗ ███████╗
 *    ██╔════╝██╔══██╗██╔════╝╚══██╔══╝    ██╔════╝██╔═══██╗██╔═══██╗██╔════╝
 *    █████╗  ███████║███████╗   ██║       ███████╗██║   ██║██║   ██║█████╗
 *    ██╔══╝  ██╔══██║╚════██║   ██║       ╚════██║██║   ██║██║   ██║██╔══╝
 *    ██║     ██║  ██║███████║   ██║       ███████║╚██████╔╝╚██████╔╝██║
 *    ╚═╝     ╚═╝  ╚═╝╚══════╝   ╚═╝       ╚══════╝ ╚═════╝  ╚═════╝ ╚═╝
 *
 *    ██████╗ ██████╗ ████████╗███████╗██████╗     ███████╗██╗   ██╗███████╗
 *    ██╔═══██╗██╔══██╗╚══██╔══╝██╔════╝██╔══██╗    ██╔════╝╚██╗ ██╔╝██╔════╝
 *    ██║   ██║██████╔╝   ██║   █████╗  ██████╔╝    ███████╗ ╚████╔╝ ███████╗
 *    ██║   ██║██╔═══╝    ██║   ██╔══╝  ██╔══██╗    ╚════██║  ╚██╔╝  ╚════██║
 *    ╚██████╔╝██║        ██║   ███████╗██║  ██║    ███████║   ██║   ███████║
 *     ╚═════╝ ╚═╝        ╚═╝   ╚══════╝╚═╝  ╚═╝    ╚══════╝   ╚═╝   ╚══════╝
 *
 * ============================================================================
 *  @file        main.c
 *  @brief       快餐店点餐管理系统 (Fast-Food Restaurant Ordering System)
 *  @version     1.0.0
 *  @date        2026-05-14
 *  @author      惠俊卓
 *
 * ============================================================================
 *
 *  【项目概述】
 *    本系统是一个面向快餐店的综合点餐管理软件，采用纯 C 语言实现，
 *    覆盖从菜品管理、点餐下单、收银结算到数据分析的完整业务闭环。
 *    系统以控制台菜单式交互为核心，适合教学演示和小型快餐店实际使用。
 *
 *  【核心功能】
 *    ┌─────────────┬──────────────────────────────────────────────┐
 *    │ 功能模块     │ 功能点                                       │
 *    ├─────────────┼──────────────────────────────────────────────┤
 *    │ 菜品管理     │ 增删改查 (CRUD)，按编号/名称查询              │
 *    │ 点餐管理     │ 订单创建、修改、删除、查询，支持 VIP 折扣     │
 *    │ 收银结算     │ 按客户汇总未结算订单，自动更新统计             │
 *    │ VIP 系统     │ 自动升级（≥500金卡/≥200银卡），等级折扣       │
 *    │ 统计分析     │ 单品日销售、VIP 消费、员工业绩、客户平均消费  │
 *    │ 数据持久化   │ 二进制文件读写，程序重启后数据完整恢复         │
 *    └─────────────┴──────────────────────────────────────────────┘
 *
 *  【技术栈】
 *    - 语言标准：C99 (ISO/IEC 9899:1999)
 *    - 数据结构：单链表（头插法建表，尾插法加载）
 *    - 持久化：fwrite/fread 二进制序列化
 *    - 交互方式：控制台菜单式 UI
 *    - 依赖库：stdio.h, stdlib.h, string.h, time.h（均为标准库）
 *
 *  【数据结构总览】
 *    本系统使用四条独立的单链表分别管理四类业务实体：
 *
 *    MenuItem (菜品)     ──→  id / name / price / category / sales_count
 *    Order (订单)        ──→  order_id / customer / item / price / discount / settled
 *    VIPCustomer (VIP)   ──→  name / vip_level / total_spent / order_count
 *    Cashier (收银员)    ──→  name / total_sales / order_count
 *
 *    各链表通过全局头指针 (g_*_head) 访问，新节点通过头插法加入。
 *
 *  【编译方式】
 *    gcc -std=c99 -Wall -Wextra -Wpedantic -o main main.c
 *
 *  【版本历史】
 *    v1.0.0 (2026-05-14) - 初始版本
 *      · 实现菜品 CRUD、点餐 CRUD、收银结算
 *      · 实现 VIP 自动升级与折扣体系
 *      · 实现四种统计分析功能
 *      · 实现二进制文件持久化
 *      · 内置 15 种菜品、20 条订单、3 个收银员的测试数据
 *
 * ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>


/* ============================================================================
 *  第一部分：常量与宏定义
 *
 *  【设计原则】
 *    所有"魔法数字"通过宏定义集中管理，遵循以下原则：
 *    1. 单一职责 —— 每个宏只控制一个维度的配置
 *    2. 语义清晰 —— 宏名即文档，无需额外注释即可理解用途
 *    3. 集中管理 —— 修改一处即可全局生效
 *
 *  【缓冲区设计说明】
 *    - MAX_NAME (50)：姓名/名称缓冲区。UTF-8 编码下中文占 3 字节，
 *      50 字节可容纳约 16 个中文字符，覆盖绝大多数姓名和菜名。
 *    - MAX_DATE (20)：日期字符串缓冲区，格式 "YYYY-MM-DD" 需 11 字节，
 *      20 字节留有充足余量。
 *    - MAX_EMP (20)：员工数量上限，当前未实际使用，预留扩展。
 *
 *  【文件路径说明】
 *    所有 .dat 文件存储在程序运行目录下，采用二进制格式。
 *    更换文件名或路径只需修改此处宏定义。
 * ============================================================================
 */

#define MAX_NAME      50      /**< 姓名/名称缓冲区最大长度（含 '\0'） */
#define MAX_DATE      20      /**< 日期字符串最大长度，格式 "YYYY-MM-DD" */
#define MAX_EMP       20      /**< 最大员工数量限制（预留扩展） */

#define FILE_MENU     "menu.dat"      /**< 菜品数据持久化文件 */
#define FILE_ORDER    "order.dat"     /**< 订单数据持久化文件 */
#define FILE_VIP      "vip.dat"       /**< VIP 客户数据持久化文件 */
#define FILE_CASHIER  "cashier.dat"   /**< 收银员数据持久化文件 */


/* ============================================================================
 *  第二部分：数据结构定义
 *
 *  【架构决策】
 *    所有业务实体均采用单链表存储，选择单链表的核心理由：
 *
 *    1. 操作模式匹配 —— 菜品增删、订单增删是高频操作，
 *       头插法 O(1) 插入效率远优于数组的 O(n) 搬移。
 *
 *    2. 数据量适中 —— 快餐店菜品约 15~50 种，日订单约 50~200 笔，
 *       链表遍历开销在百级节点下可忽略不计。
 *
 *    3. 内存灵活性 —— 无需预分配固定大小的数组，
 *       按需 calloc 避免内存浪费，也无需处理数组扩容。
 *
 *    4. 序列化简便 —— 每个节点是独立的结构体，
 *       fwrite 一次写入一个节点，fread 一次读取一个节点，
 *       无需额外的格式解析逻辑。
 *
 *  【头插法 vs 尾插法的权衡】
 *    - 新增节点（运行时）：使用头插法，O(1) 时间复杂度
 *    - 加载节点（文件读取）：使用尾插法，保持节点顺序与写入顺序一致
 *    - 头插法会反转顺序，但本系统通过自增 ID 保证逻辑有序性
 *
 *  【next 指针的序列化问题】
 *    链表节点写入文件时，next 指针也被序列化（因为它在结构体内部），
 *    但该指针值在下次加载时无意义（地址已失效）。
 *    加载时通过尾插法重新构建链表，next 指针被正确覆盖。
 * ============================================================================
 */

/**
 * @brief 菜品节点结构体
 *
 * 表示菜单中的一个菜品项，通过单链表串联所有菜品。
 * 菜品是系统的基础数据，点餐、统计等模块均依赖菜品信息。
 *
 * 【分类编码约定】
 *    1 = 主食（汉堡、卷类等）
 *    2 = 小食（薯条、蛋挞等）
 *    3 = 饮品（可乐、奶茶等）
 *    4 = 套餐（全家桶、情侣套餐等）
 *
 * 【sales_count 说明】
 *    记录当日累计销量，在点餐时累加，在删除订单时回退。
 *    用于统计分析模块的"单品日销售查询"功能。
 */
typedef struct MenuItem {
    int    id;                     /**< 菜品唯一编号（从 1 开始自增，只增不减） */
    char   name[MAX_NAME];         /**< 菜品名称（UTF-8 编码，最多 49 字节） */
    double price;                  /**< 单价（单位：元，保留两位小数） */
    int    category;               /**< 分类编码：1=主食, 2=小食, 3=饮品, 4=套餐 */
    int    sales_count;            /**< 当日累计销量（点餐+1，删单-1） */
    struct MenuItem *next;         /**< 链表指针，指向下一个菜品节点 */
} MenuItem;

/**
 * @brief 订单节点结构体
 *
 * 表示一笔点餐订单，包含完整的交易信息。
 * 一个客户可以有多笔订单，每笔订单对应一个菜品。
 *
 * 【价格计算链】
 *    unit_price × quantity = total_price（原始总价）
 *    total_price × discount = final_price（折后价格）
 *
 * 【状态流转】
 *    新建订单 → settled=0（未结算）
 *    收银结算 → settled=1（已结算）
 *
 * 【设计说明】
 *    每笔订单只对应一个菜品，如果客户点了多个菜品，
 *    会生成多笔订单，通过 customer 字段关联。
 *    这种设计简化了数据结构，但可能导致同一客户产生大量订单。
 */
typedef struct Order {
    int    order_id;               /**< 订单编号（从 1001 开始自增） */
    char   customer[MAX_NAME];     /**< 客户姓名（作为结算汇总的关联键） */
    char   item_name[MAX_NAME];    /**< 所点菜品名称（引用 MenuItem.name） */
    double unit_price;             /**< 菜品单价（下单时从 MenuItem 读取） */
    int    quantity;               /**< 点餐数量（必须 > 0） */
    double total_price;            /**< 原始总价 = unit_price × quantity */
    double discount;               /**< 折扣系数：1.0=无折扣, 0.9=九折, 0.8=八折 */
    double final_price;            /**< 折后价格 = total_price × discount */
    char   cashier[MAX_NAME];      /**< 经办收银员姓名（引用 Cashier.name） */
    char   date[MAX_DATE];         /**< 点餐日期，格式 "YYYY-MM-DD" */
    int    is_vip;                 /**< 是否 VIP 客户：0=普通, 1=VIP */
    int    settled;                /**< 结算状态：0=未结算, 1=已结算 */
    struct Order *next;            /**< 链表指针，指向下一个订单节点 */
} Order;

/**
 * @brief VIP 客户节点结构体
 *
 * 维护 VIP 客户的消费统计信息，在收银结算时自动更新。
 * VIP 系统采用"消费累计自动升级"机制，无需人工干预。
 *
 * 【等级升级规则】
 *    ┌────────┬───────────────┬──────────┐
 *    │ 等级   │ 累计消费门槛   │ 折扣系数 │
 *    ├────────┼───────────────┼──────────┤
 *    │ 金卡(3)│ ≥ 500 元       │ 0.80     │
 *    │ 银卡(2)│ ≥ 200 元       │ 0.90     │
 *    │ 普通(1)│ < 200 元       │ 1.00     │
 *    └────────┴───────────────┴──────────┘
 *
 * 【设计说明】
 *    VIP 记录以客户姓名作为唯一标识键。
 *    find_or_create_vip() 函数实现"查找或创建"语义，
 *    确保每个客户在链表中恰好有一个 VIP 节点。
 */
typedef struct VIPCustomer {
    char   name[MAX_NAME];         /**< 客户姓名（作为 VIP 唯一标识键） */
    int    vip_level;              /**< VIP 等级：1=普通, 2=银卡, 3=金卡 */
    double total_spent;            /**< 累计消费金额（单位：元） */
    int    order_count;            /**< 历史订单总数（含已结算和未结算） */
    struct VIPCustomer *next;      /**< 链表指针，指向下一个 VIP 节点 */
} VIPCustomer;

/**
 * @brief 收银员节点结构体
 *
 * 记录每位收银员的销售业绩，在收银结算时自动累加。
 * 用于"员工销售统计"功能模块，支持绩效考核分析。
 *
 * 【数据更新时机】
 *    收银员统计在结算时更新（而非点餐时），这是因为：
 *    - 点餐后订单可能被修改或删除，提前统计会导致数据不一致
 *    - 结算是订单的最终状态确认点，此时统计最为准确
 */
typedef struct Cashier {
    char   name[MAX_NAME];         /**< 收银员姓名（唯一标识） */
    double total_sales;            /**< 累计销售总额（折后价，单位：元） */
    int    order_count;            /**< 处理订单总数 */
    struct Cashier *next;          /**< 链表指针，指向下一个收银员节点 */
} Cashier;


/* ============================================================================
 *  第三部分：全局变量
 *
 *  【设计决策】
 *    使用 static 全局变量存储链表头指针和 ID 计数器。
 *
 *    为什么用 static？
 *    - 作用域限制：static 限定符将变量作用域限制在本文件内，
 *      防止其他编译单元意外访问或修改。
 *    - 命名空间保护：避免与外部库的同名符号冲突。
 *
 *    为什么用全局变量而非参数传递？
 *    - 本系统是单文件架构，所有模块共享同一批数据
 *    - 全局头指针简化了函数签名，减少参数传递开销
 *    - 如果未来需要多文件拆分，可将全局变量改为 extern
 *
 *  【ID 自增策略】
 *    - 菜品编号从 1 开始，订单编号从 1001 开始
 *    - 编号只增不减，删除后不回收，保证全局唯一性
 *    - ID 计数器随数据持久化到文件，程序重启后恢复连续性
 * ============================================================================
 */

static MenuItem    *g_menu_head    = NULL;   /**< 菜品链表头指针 */
static Order       *g_order_head   = NULL;   /**< 订单链表头指针 */
static VIPCustomer *g_vip_head     = NULL;   /**< VIP 客户链表头指针 */
static Cashier     *g_cashier_head = NULL;   /**< 收银员链表头指针 */
static int          g_next_order_id = 1001;  /**< 下一个订单编号（自增） */
static int          g_next_menu_id  = 1;     /**< 下一个菜品编号（自增） */
static char         g_current_date[MAX_DATE] = "2026-05-14"; /**< 当前日期 */


/* ============================================================================
 *  第四部分：工具函数模块
 *
 *  【功能定位】
 *    提供界面装饰、输入辅助等基础工具函数。
 *    这些函数被其他业务模块广泛调用，属于系统的底层支撑层。
 *    将其独立为一个模块，体现了"关注点分离"的设计原则。
 *
 *  【函数清单】
 *    print_line()      —— 打印水平横线，用于界面分隔
 *    print_title()      —— 打印居中标题栏，用于模块标题展示
 *    print_menu_item()  —— 打印菜单选项，统一格式
 *    pause_screen()     —— 暂停屏幕，等待用户确认
 *    get_current_date() —— 获取系统当前日期
 * ============================================================================
 */

/**
 * @brief 打印装饰性水平横线
 *
 * 用指定字符重复打印指定次数，形成视觉分隔线。
 * 用于菜单选项之间、表格头尾等位置，增强界面层次感。
 *
 * @param ch   横线字符（常用：'=', '-', '*', '~'）
 * @param len  横线长度（字符数，建议 50~80）
 */
void print_line(char ch, int len)
{
    int i;
    for (i = 0; i < len; i++) {
        putchar(ch);
    }
    putchar('\n');
}

/**
 * @brief 打印居中对齐的标题栏
 *
 * 在等号横线之间居中显示标题文字，用于各功能模块的标题展示。
 * 居中算法：padding = (总宽度 - 标题字节长度) / 2
 *
 * @param title  标题字符串（UTF-8 编码，中文按字节计算宽度）
 *
 * @note 由于 UTF-8 中文字符占 3 字节但显示宽度为 2，
 *       居中效果在纯中文标题下可能略有偏移，但不影响使用。
 */
void print_title(const char *title)
{
    int len = 60;
    int title_len = (int)strlen(title);
    int pad = (len - title_len) / 2;
    int i;
    print_line('=', len);
    for (i = 0; i < pad; i++) {
        putchar(' ');
    }
    printf("%s\n", title);
    print_line('=', len);
}

/**
 * @brief 打印带编号的菜单选项
 *
 * 统一格式：[编号] 描述文字，左对齐，视觉整齐。
 *
 * @param num   选项编号（通常 0~9）
 * @param desc  选项描述文字
 */
void print_menu_item(int num, const char *desc)
{
    printf("  [%d] %s\n", num, desc);
}

/**
 * @brief 暂停屏幕，等待用户按回车继续
 *
 * 【实现说明】
 *    scanf() 读取输入后会在缓冲区留下换行符 '\n'。
 *    如果直接调用 getchar()，会立即读到这个残留的换行符而跳过等待。
 *    因此需要先用 while 循环消耗掉缓冲区中的所有残留字符，
 *    再等待用户输入新的回车。
 */
void pause_screen(void)
{
    int ch;
    printf("\n  按回车键继续...");
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* 循环丢弃缓冲区残留字符 */
    }
}

/**
 * @brief 获取当前系统日期字符串
 *
 * 使用标准库 time() + localtime() + strftime() 获取本地时间，
 * 格式化为 "YYYY-MM-DD" 格式存入缓冲区。
 *
 * @param[out] buf   输出缓冲区，至少 MAX_DATE 字节
 * @param      size  缓冲区大小（防止溢出）
 */
void get_current_date(char *buf, size_t size)
{
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    strftime(buf, size, "%Y-%m-%d", tm_info);
}


/* ============================================================================
 *  第五部分：文件读写模块（数据持久化层）
 *
 *  【设计思路】
 *    采用二进制文件直接序列化链表节点结构体，相比文本格式：
 *
 *    ┌────────────┬─────────────────────┬─────────────────────┐
 *    │ 对比维度    │ 二进制格式（本系统） │ 文本格式             │
 *    ├────────────┼─────────────────────┼─────────────────────┤
 *    │ 读写效率    │ 高（直接内存映射）   │ 低（需格式解析）     │
 *    │ 实现复杂度  │ 简单（fwrite/fread）│ 较高（fprintf/fscanf）│
 *    │ 存储空间    │ 紧凑（无冗余字符）   │ 较大（数字转文本）   │
 *    │ 可读性      │ 不可直接阅读         │ 人类可读             │
 *    │ 跨平台性    │ 差（字节序/对齐依赖）│ 好                   │
 *    └────────────┴─────────────────────┴─────────────────────┘
 *
 *  【文件格式约定】
 *    菜品文件 (menu.dat)：
 *      [g_next_menu_id: int] [MenuItem_1] [MenuItem_2] ...
 *    订单文件 (order.dat)：
 *      [g_next_order_id: int] [Order_1] [Order_2] ...
 *    VIP 文件 (vip.dat)：
 *      [VIPCustomer_1] [VIPCustomer_2] ...
 *    收银员文件 (cashier.dat)：
 *      [Cashier_1] [Cashier_2] ...
 *
 *  【注意事项】
 *    - 文件打开失败时静默返回，不影响程序运行
 *    - 首次运行时各 .dat 文件不存在属正常情况
 *    - next 指针虽被写入文件，但加载时不使用，通过尾插法重建
 * ============================================================================
 */

/**
 * @brief 保存菜品链表到文件
 *
 * 文件格式：[g_next_menu_id (int)] [MenuItem_1] [MenuItem_2] ...
 *
 * 【算法步骤】
 *   1. 以二进制写模式打开 menu.dat
 *   2. 将 g_next_menu_id 写入文件头部（恢复编号连续性）
 *   3. 遍历链表，逐节点写入完整结构体
 *   4. 关闭文件
 *
 * @note 写入失败时输出错误提示但不终止程序
 */
void save_menu(void)
{
    FILE *fp = fopen(FILE_MENU, "wb");
    MenuItem *p = g_menu_head;
    if (!fp) {
        printf("  错误：无法保存菜品数据！\n");
        return;
    }
    fwrite(&g_next_menu_id, sizeof(int), 1, fp);
    while (p) {
        fwrite(p, sizeof(MenuItem), 1, fp);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief 从文件加载菜品链表
 *
 * 读取二进制文件并重建单链表。使用尾插法保持节点顺序与文件一致。
 *
 * 【算法步骤】
 *   1. 以二进制读模式打开 menu.dat（文件不存在则静默返回）
 *   2. 读取头部的 g_next_menu_id 计数器
 *   3. 循环：calloc 分配节点 → fread 读取数据 → 尾插法链接
 *   4. fread 返回值不为 1 时说明已到文件末尾，释放临时节点
 *   5. 关闭文件
 *
 * 【为什么用尾插法？】
 *    如果用头插法，加载后的链表顺序会与写入顺序相反。
 *    虽然不影响功能正确性（ID 保证逻辑有序），但尾插法更直观。
 *    代价是需要维护一个 tail 指针，但遍历开销 O(n) 是可接受的。
 */
void load_menu(void)
{
    FILE *fp = fopen(FILE_MENU, "rb");
    MenuItem *p, *tail = NULL;
    if (!fp) return;
    fread(&g_next_menu_id, sizeof(int), 1, fp);
    while (1) {
        p = (MenuItem *)calloc(1, sizeof(MenuItem));
        if (fread(p, sizeof(MenuItem), 1, fp) != 1) {
            free(p);
            break;
        }
        p->next = NULL;
        if (!g_menu_head) {
            g_menu_head = p;
            tail = p;
        } else {
            tail->next = p;
            tail = p;
        }
    }
    fclose(fp);
}

/**
 * @brief 保存订单链表到文件
 *
 * 文件格式：[g_next_order_id (int)] [Order_1] [Order_2] ...
 */
void save_orders(void)
{
    FILE *fp = fopen(FILE_ORDER, "wb");
    Order *p = g_order_head;
    if (!fp) {
        printf("  错误：无法保存订单数据！\n");
        return;
    }
    fwrite(&g_next_order_id, sizeof(int), 1, fp);
    while (p) {
        fwrite(p, sizeof(Order), 1, fp);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief 从文件加载订单链表
 *
 * @see load_menu() 算法说明相同（读取头部计数器 + 尾插法重建链表）
 */
void load_orders(void)
{
    FILE *fp = fopen(FILE_ORDER, "rb");
    Order *p, *tail = NULL;
    if (!fp) return;
    fread(&g_next_order_id, sizeof(int), 1, fp);
    while (1) {
        p = (Order *)calloc(1, sizeof(Order));
        if (fread(p, sizeof(Order), 1, fp) != 1) {
            free(p);
            break;
        }
        p->next = NULL;
        if (!g_order_head) {
            g_order_head = p;
            tail = p;
        } else {
            tail->next = p;
            tail = p;
        }
    }
    fclose(fp);
}

/**
 * @brief 保存 VIP 客户链表到文件
 *
 * 文件格式：[VIPCustomer_1] [VIPCustomer_2] ...
 * 无头部计数器，VIP 数据通过结算时动态更新。
 */
void save_vips(void)
{
    FILE *fp = fopen(FILE_VIP, "wb");
    VIPCustomer *p = g_vip_head;
    if (!fp) {
        printf("  错误：无法保存VIP数据！\n");
        return;
    }
    while (p) {
        fwrite(p, sizeof(VIPCustomer), 1, fp);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief 从文件加载 VIP 客户链表
 */
void load_vips(void)
{
    FILE *fp = fopen(FILE_VIP, "rb");
    VIPCustomer *p, *tail = NULL;
    if (!fp) return;
    while (1) {
        p = (VIPCustomer *)calloc(1, sizeof(VIPCustomer));
        if (fread(p, sizeof(VIPCustomer), 1, fp) != 1) {
            free(p);
            break;
        }
        p->next = NULL;
        if (!g_vip_head) {
            g_vip_head = p;
            tail = p;
        } else {
            tail->next = p;
            tail = p;
        }
    }
    fclose(fp);
}

/**
 * @brief 保存收银员链表到文件
 *
 * 文件格式：[Cashier_1] [Cashier_2] ...
 */
void save_cashiers(void)
{
    FILE *fp = fopen(FILE_CASHIER, "wb");
    Cashier *p = g_cashier_head;
    if (!fp) {
        printf("  错误：无法保存收银员数据！\n");
        return;
    }
    while (p) {
        fwrite(p, sizeof(Cashier), 1, fp);
        p = p->next;
    }
    fclose(fp);
}

/**
 * @brief 从文件加载收银员链表
 */
void load_cashiers(void)
{
    FILE *fp = fopen(FILE_CASHIER, "rb");
    Cashier *p, *tail = NULL;
    if (!fp) return;
    while (1) {
        p = (Cashier *)calloc(1, sizeof(Cashier));
        if (fread(p, sizeof(Cashier), 1, fp) != 1) {
            free(p);
            break;
        }
        p->next = NULL;
        if (!g_cashier_head) {
            g_cashier_head = p;
            tail = p;
        } else {
            tail->next = p;
            tail = p;
        }
    }
    fclose(fp);
}

/**
 * @brief 保存所有数据到文件
 *
 * 依次调用四个模块的保存函数，确保数据一致性。
 * 在以下关键操作后调用：
 *   - 退出程序时
 *   - 完成点餐时
 *   - 完成结算时
 *   - 手动保存时
 */
void save_all(void)
{
    save_menu();
    save_orders();
    save_vips();
    save_cashiers();
    printf("  所有数据已保存到文件。\n");
}

/**
 * @brief 从文件加载所有数据
 *
 * 程序启动时调用，恢复上次运行的完整状态。
 * 首次运行时各文件不存在，函数静默返回，各链表保持为空。
 */
void load_all(void)
{
    load_menu();
    load_orders();
    load_vips();
    load_cashiers();
}


/* ============================================================================
 *  第六部分：菜品管理模块
 *
 *  【功能概述】
 *    实现菜品的完整 CRUD（Create/Read/Update/Delete）操作，
 *    是系统的基础数据管理模块。菜品数据是点餐和统计的基础。
 *
 *  【操作复杂度分析】
 *    ┌──────────┬──────────────┬────────────────────────────┐
 *    │ 操作      │ 时间复杂度   │ 说明                        │
 *    ├──────────┼──────────────┼────────────────────────────┤
 *    │ 新增      │ O(1)         │ 头插法，直接插入链表头部     │
 *    │ 删除      │ O(n)         │ 需遍历查找，维护前驱指针     │
 *    │ 修改      │ O(n)         │ 按 ID 查找后原地修改         │
 *    │ 查询      │ O(n)         │ 遍历链表匹配                │
 *    └──────────┴──────────────┴────────────────────────────┘
 *
 *  【数据一致性保障】
 *    所有 CRUD 操作完成后自动调用 save_menu() 持久化，
 *    确保内存数据与文件数据始终一致。
 * ============================================================================
 */

/**
 * @brief 按菜品编号查找菜品节点
 *
 * 遍历菜品链表，返回第一个 id 匹配的节点。
 * 菜品编号是自增的，理论上不会有重复，但函数仍返回首个匹配。
 *
 * @param id  要查找的菜品编号（正整数）
 * @return    匹配的 MenuItem 指针，未找到返回 NULL
 *
 * @note 时间复杂度 O(n)，空间复杂度 O(1)
 */
MenuItem *find_menu_by_id(int id)
{
    MenuItem *p = g_menu_head;
    while (p) {
        if (p->id == id) return p;
        p = p->next;
    }
    return NULL;
}

/**
 * @brief 按菜品名称查找菜品节点
 *
 * 使用 strcmp 进行精确匹配，区分大小写。
 * 菜品名称在添加时已做重名检查，理论上不会重复。
 *
 * @param name  要查找的菜品名称（精确匹配）
 * @return      匹配的 MenuItem 指针，未找到返回 NULL
 *
 * @note 时间复杂度 O(n)，空间复杂度 O(1)
 */
MenuItem *find_menu_by_name(const char *name)
{
    MenuItem *p = g_menu_head;
    while (p) {
        if (strcmp(p->name, name) == 0) return p;
        p = p->next;
    }
    return NULL;
}

/**
 * @brief 以表格形式显示所有菜品
 *
 * 输出格式化的菜品列表，包含编号、名称、单价、分类、销量。
 * 分类字段通过 cat_names 数组映射为中文显示。
 *
 * 【输出格式】
 *    编号  菜品名称        单价(元)    分类    销量
 *    ----  --------        --------    ----    ----
 *    1     香辣鸡腿堡      18.00       主食    5
 */
void show_all_menu(void)
{
    MenuItem *p = g_menu_head;
    const char *cat_names[] = {"", "主食", "小食", "饮品", "套餐"};
    print_line('-', 60);
    printf("  %-4s %-16s %-10s %-8s %-6s\n",
           "编号", "菜品名称", "单价(元)", "分类", "销量");
    print_line('-', 60);
    while (p) {
        printf("  %-4d %-16s %-10.2f %-8s %-6d\n",
               p->id, p->name, p->price,
               (p->category >= 1 && p->category <= 4) ?
               cat_names[p->category] : "未知",
               p->sales_count);
        p = p->next;
    }
    print_line('-', 60);
}

/**
 * @brief 添加新菜品
 *
 * 【交互流程】
 *   1. 输入菜品名称 → 检查是否重名（重名则拒绝）
 *   2. 输入单价 → 验证大于 0
 *   3. 输入分类 → 验证范围 1~4
 *   4. 分配节点，分配自增 ID，头插法加入链表
 *   5. 自动保存到文件
 *
 * 【输入安全】
 *    使用 scanf("%49s") 限制输入长度为 49 字节（留 1 字节给 '\0'），
 *    防止缓冲区溢出攻击。
 *
 * @note 头插法时间复杂度 O(1)，新菜品始终插入链表头部
 */
void add_menu_item(void)
{
    MenuItem *item = (MenuItem *)calloc(1, sizeof(MenuItem));
    char name[MAX_NAME];
    double price;
    int cat;

    print_title("添加新菜品");

    printf("  请输入菜品名称：");
    scanf("%49s", name);
    if (find_menu_by_name(name)) {
        printf("  错误：菜品 [%s] 已存在！\n", name);
        free(item);
        return;
    }

    printf("  请输入单价：");
    scanf("%lf", &price);
    if (price <= 0) {
        printf("  错误：单价必须大于0！\n");
        free(item);
        return;
    }

    printf("  请选择分类 (1主食 2小食 3饮品 4套餐)：");
    scanf("%d", &cat);
    if (cat < 1 || cat > 4) {
        printf("  错误：分类必须为1-4！\n");
        free(item);
        return;
    }

    /*--- 填充节点字段，设置自增 ID ---*/
    item->id = g_next_menu_id++;
    strcpy(item->name, name);
    item->price = price;
    item->category = cat;
    item->sales_count = 0;

    /*--- 头插法：O(1) 插入链表头部 ---*/
    item->next = g_menu_head;
    g_menu_head = item;

    save_menu();
    printf("\n  ★ 菜品 [%s] 添加成功！编号：%d\n", item->name, item->id);
}

/**
 * @brief 删除指定编号的菜品
 *
 * 【算法说明】
 *    遍历链表查找目标节点，同时维护前驱指针 prev。
 *    找到后：
 *    - 若有前驱：prev->next = p->next（跳过当前节点）
 *    - 若无前驱（即头节点）：g_menu_head = p->next（更新头指针）
 *    然后释放节点内存。
 *
 * 【边界情况】
 *    - 删除头节点：需特殊处理，更新 g_menu_head
 *    - 删除不存在的节点：输出错误提示
 *    - 删除后不影响已存在的订单记录（订单引用的是菜品名称，非指针）
 */
void delete_menu_item(void)
{
    int id;
    MenuItem *p = g_menu_head, *prev = NULL;

    print_title("删除菜品");
    show_all_menu();
    printf("  请输入要删除的菜品编号：");
    scanf("%d", &id);

    while (p) {
        if (p->id == id) {
            if (prev) {
                prev->next = p->next;
            } else {
                g_menu_head = p->next;
            }
            printf("  ★ 菜品 [%s] 已删除！\n", p->name);
            free(p);
            save_menu();
            return;
        }
        prev = p;
        p = p->next;
    }
    printf("  错误：未找到编号为 %d 的菜品！\n", id);
}

/**
 * @brief 修改菜品信息
 *
 * 支持单项修改（名称/单价/分类）或全部修改。
 * 先按 ID 查找节点，然后根据用户选择修改对应字段。
 *
 * 【修改选项】
 *    1 = 仅修改名称
 *    2 = 仅修改单价
 *    3 = 仅修改分类
 *    4 = 全部修改
 */
void modify_menu_item(void)
{
    int id, choice;
    MenuItem *p;

    print_title("修改菜品");
    show_all_menu();
    printf("  请输入要修改的菜品编号：");
    scanf("%d", &id);
    p = find_menu_by_id(id);
    if (!p) {
        printf("  错误：未找到编号为 %d 的菜品！\n", id);
        return;
    }

    printf("  当前信息：名称=%s 单价=%.2f 分类=%d\n",
           p->name, p->price, p->category);
    printf("  修改：1-名称 2-单价 3-分类 4-全部：");
    scanf("%d", &choice);

    if (choice == 1 || choice == 4) {
        printf("  新名称：");
        scanf("%49s", p->name);
    }
    if (choice == 2 || choice == 4) {
        printf("  新单价：");
        scanf("%lf", &p->price);
    }
    if (choice == 3 || choice == 4) {
        printf("  新分类 (1主食 2小食 3饮品 4套餐)：");
        scanf("%d", &p->category);
    }

    save_menu();
    printf("  ★ 菜品信息修改成功！\n");
}

/**
 * @brief 查询菜品信息
 *
 * 支持三种查询方式：
 *   1. 按编号查询：精确匹配，返回单条记录
 *   2. 按名称查询：精确匹配，返回单条记录
 *   3. 显示全部：调用 show_all_menu() 展示完整列表
 */
void query_menu_item(void)
{
    int choice, id;
    char name[MAX_NAME];
    MenuItem *p;

    print_title("查询菜品");
    printf("  1-按编号查询  2-按名称查询  3-显示全部\n");
    printf("  请选择：");
    scanf("%d", &choice);

    if (choice == 1) {
        printf("  请输入编号：");
        scanf("%d", &id);
        p = find_menu_by_id(id);
        if (p) {
            printf("  编号:%d 名称:%s 单价:%.2f 销量:%d\n",
                   p->id, p->name, p->price, p->sales_count);
        } else {
            printf("  未找到该菜品！\n");
        }
    } else if (choice == 2) {
        printf("  请输入名称：");
        scanf("%49s", name);
        p = find_menu_by_name(name);
        if (p) {
            printf("  编号:%d 名称:%s 单价:%.2f 销量:%d\n",
                   p->id, p->name, p->price, p->sales_count);
        } else {
            printf("  未找到该菜品！\n");
        }
    } else {
        show_all_menu();
    }
}

/**
 * @brief 菜品管理子菜单循环
 *
 * 提供菜品管理的入口菜单，循环接受用户输入直到选择返回。
 * 采用 while(1) + break 模式实现菜单循环，这是 C 语言中
 * 控制台菜单的经典实现模式。
 */
void menu_management(void)
{
    int choice;
    while (1) {
        print_title("菜品管理");
        print_menu_item(1, "查看所有菜品");
        print_menu_item(2, "添加新菜品");
        print_menu_item(3, "修改菜品信息");
        print_menu_item(4, "删除菜品");
        print_menu_item(5, "查询菜品");
        print_menu_item(0, "返回主菜单");
        print_line('-', 60);
        printf("  请选择操作：");
        scanf("%d", &choice);
        if (choice == 0) break;
        switch (choice) {
            case 1: show_all_menu();     break;
            case 2: add_menu_item();     break;
            case 3: modify_menu_item();  break;
            case 4: delete_menu_item();  break;
            case 5: query_menu_item();   break;
            default: printf("  无效选择！\n");
        }
    }
}


/* ============================================================================
 *  第七部分：点餐管理模块
 *
 *  【功能概述】
 *    实现点餐订单的完整生命周期管理：创建 → 查询 → 修改 → 删除。
 *    点餐是系统的核心业务操作，自动关联菜品信息和 VIP 折扣。
 *
 *  【业务流程】
 *    客户到店 → 选择收银员 → 浏览菜单 → 选择菜品 → 输入数量
 *    → VIP 折扣计算 → 生成订单 → 保存数据
 *
 *  【VIP 折扣机制】
 *    点餐时系统自动检查客户是否为 VIP：
 *    - 是 VIP → 根据等级应用折扣（金卡8折/银卡9折）
 *    - 非 VIP → 用户可选择是否注册为 VIP
 *    - 折扣系数在订单创建时确定，后续不会因等级变化而改变
 *
 *  【设计说明】
 *    点餐时不直接更新收银员统计，收银员统计在结算时统一更新。
 *    这是因为订单可能在结算前被修改或删除，提前统计会导致不一致。
 * ============================================================================
 */

/**
 * @brief 按姓名查找收银员节点
 *
 * @param name  收银员姓名（精确匹配）
 * @return      匹配的 Cashier 指针，未找到返回 NULL
 */
Cashier *find_cashier(const char *name)
{
    Cashier *p = g_cashier_head;
    while (p) {
        if (strcmp(p->name, name) == 0) return p;
        p = p->next;
    }
    return NULL;
}

/**
 * @brief 查找或创建 VIP 客户记录
 *
 * 实现"查找或创建"(find-or-create)语义：
 *   - 在 VIP 链表中查找匹配的客户，找到则返回
 *   - 未找到则创建新节点（默认为普通会员，level=1），头插法加入链表
 *
 * @param name  客户姓名
 * @return      VIPCustomer 指针（已存在或新创建）
 *
 * @note 新创建的 VIP 默认为普通会员（level=1），无折扣
 * @note 时间复杂度 O(n) 查找，O(1) 创建
 */
VIPCustomer *find_or_create_vip(const char *name)
{
    VIPCustomer *p = g_vip_head;
    while (p) {
        if (strcmp(p->name, name) == 0) return p;
        p = p->next;
    }
    /*--- 未找到，创建新 VIP 节点 ---*/
    p = (VIPCustomer *)calloc(1, sizeof(VIPCustomer));
    strcpy(p->name, name);
    p->vip_level = 1;
    p->total_spent = 0;
    p->order_count = 0;
    p->next = g_vip_head;
    g_vip_head = p;
    return p;
}

/**
 * @brief 根据 VIP 等级返回折扣系数
 *
 * 【折扣规则表】
 *    金卡 (level=3) → 0.80（8 折）
 *    银卡 (level=2) → 0.90（9 折）
 *    普通 (level=1) → 1.00（无折扣）
 *
 * @param level  VIP 等级（1/2/3）
 * @return       折扣系数（0.0 ~ 1.0），默认 1.00
 */
double get_vip_discount(int level)
{
    switch (level) {
        case 3:  return 0.80;
        case 2:  return 0.90;
        default: return 1.00;
    }
}

/**
 * @brief 创建新的点餐订单
 *
 * 【完整业务流程】
 *   1. 输入客户姓名和收银员姓名
 *   2. 验证收银员是否存在（收银员必须预先注册）
 *   3. 展示菜单，输入菜品名称
 *   4. 验证菜品是否存在
 *   5. 输入数量（必须 > 0）
 *   6. 判断是否 VIP → 计算折扣系数
 *   7. 创建订单节点，计算价格，头插法加入链表
 *   8. 更新菜品销量统计
 *   9. 保存所有数据
 *
 * 【价格计算】
 *    total_price = unit_price × quantity（原始总价）
 *    final_price = total_price × discount（折后价格）
 *
 * @note 新订单默认 settled=0（未结算），等待收银结算模块处理
 */
void add_order(void)
{
    Order *order;
    MenuItem *item;
    Cashier *cashier;
    VIPCustomer *vip;
    char item_name[MAX_NAME], customer[MAX_NAME], cashier_name[MAX_NAME];
    int qty, is_vip;
    double discount;

    print_title("新点餐");

    printf("  客户姓名：");
    scanf("%49s", customer);
    printf("  收银员姓名：");
    scanf("%49s", cashier_name);

    /*--- 验证收银员身份 ---*/
    cashier = find_cashier(cashier_name);
    if (!cashier) {
        printf("  错误：收银员 [%s] 不存在！\n", cashier_name);
        return;
    }

    /*--- 展示菜单供用户选择 ---*/
    show_all_menu();
    printf("  菜品名称：");
    scanf("%49s", item_name);
    item = find_menu_by_name(item_name);
    if (!item) {
        printf("  错误：菜品 [%s] 不存在！\n", item_name);
        return;
    }

    printf("  数量：");
    scanf("%d", &qty);
    if (qty <= 0) {
        printf("  错误：数量必须大于0！\n");
        return;
    }

    /*--- VIP 折扣处理 ---*/
    printf("  是否VIP (0否 1是)：");
    scanf("%d", &is_vip);
    discount = 1.0;
    if (is_vip) {
        vip = find_or_create_vip(customer);
        discount = get_vip_discount(vip->vip_level);
        printf("  VIP等级：%d级，折扣：%.2f\n", vip->vip_level, discount);
    }

    /*--- 创建订单节点 ---*/
    order = (Order *)calloc(1, sizeof(Order));
    order->order_id = g_next_order_id++;
    strcpy(order->customer, customer);
    strcpy(order->item_name, item_name);
    order->unit_price = item->price;
    order->quantity = qty;
    order->total_price = item->price * qty;
    order->discount = discount;
    order->final_price = order->total_price * discount;
    strcpy(order->cashier, cashier_name);
    strcpy(order->date, g_current_date);
    order->is_vip = is_vip;
    order->settled = 0;

    /*--- 头插法加入订单链表 ---*/
    order->next = g_order_head;
    g_order_head = order;

    /*--- 更新菜品当日销量 ---*/
    item->sales_count += qty;

    printf("\n  ★ 点餐成功！订单号：%d\n", order->order_id);
    printf("  菜品：%s x%d 原价：%.2f 折后：%.2f\n",
           item_name, qty, order->total_price, order->final_price);
    save_all();
}

/**
 * @brief 以表格形式显示所有订单
 *
 * 输出包含订单号、客户、菜品、数量、原价、折后价、收银员、结算状态。
 * 结算状态使用中文标识："已结算" / "未结算"。
 */
void show_all_orders(void)
{
    Order *p = g_order_head;
    print_line('-', 80);
    printf("  %-6s %-8s %-14s %-6s %-8s %-8s %-8s %-6s\n",
           "订单号", "客户", "菜品", "数量", "原价", "折后", "收银员", "状态");
    print_line('-', 80);
    while (p) {
        printf("  %-6d %-8s %-14s %-6d %-8.2f %-8.2f %-8s %-6s\n",
               p->order_id, p->customer, p->item_name, p->quantity,
               p->total_price, p->final_price, p->cashier,
               p->settled ? "已结算" : "未结算");
        p = p->next;
    }
    print_line('-', 80);
}

/**
 * @brief 按订单号查找订单节点
 *
 * @param id  订单编号
 * @return    匹配的 Order 指针，未找到返回 NULL
 */
Order *find_order_by_id(int id)
{
    Order *p = g_order_head;
    while (p) {
        if (p->order_id == id) return p;
        p = p->next;
    }
    return NULL;
}

/**
 * @brief 删除指定订单
 *
 * 【数据一致性保障】
 *    删除订单时同时回退菜品销量统计，保持数据一致性。
 *    使用前驱指针法实现链表节点删除。
 *
 * 【操作步骤】
 *   1. 遍历查找目标订单
 *   2. 从链表中摘除节点（维护前驱指针）
 *   3. 回退对应菜品的 sales_count
 *   4. 释放节点内存
 *   5. 保存所有数据（因为同时影响菜品数据）
 */
void delete_order(void)
{
    int id;
    Order *p = g_order_head, *prev = NULL;
    MenuItem *item;

    print_title("删除订单");
    show_all_orders();
    printf("  请输入要删除的订单号：");
    scanf("%d", &id);

    while (p) {
        if (p->order_id == id) {
            if (prev) {
                prev->next = p->next;
            } else {
                g_order_head = p->next;
            }
            /*--- 回退菜品销量统计 ---*/
            item = find_menu_by_name(p->item_name);
            if (item) {
                item->sales_count -= p->quantity;
            }
            printf("  ★ 订单 %d 已删除！\n", p->order_id);
            free(p);
            save_all();
            return;
        }
        prev = p;
        p = p->next;
    }
    printf("  错误：未找到订单号 %d！\n", id);
}

/**
 * @brief 修改订单数量
 *
 * 修改订单数量后自动重新计算总价和折后价格，
 * 同步更新菜品销量统计（按差值调整，而非重新计算）。
 *
 * 【销量调整公式】
 *    新销量 = 旧销量 + (新数量 - 旧数量)
 *    例如：原数量 3，改为 5，则销量 +2
 */
void modify_order(void)
{
    int id, qty;
    Order *p;
    MenuItem *item;

    print_title("修改订单");
    show_all_orders();
    printf("  请输入要修改的订单号：");
    scanf("%d", &id);
    p = find_order_by_id(id);
    if (!p) {
        printf("  错误：未找到订单号 %d！\n", id);
        return;
    }

    printf("  当前：菜品=%s 数量=%d 总价=%.2f\n",
           p->item_name, p->quantity, p->final_price);
    printf("  请输入新数量：");
    scanf("%d", &qty);
    if (qty <= 0) {
        printf("  错误：数量必须大于0！\n");
        return;
    }

    /*--- 更新菜品销量：按差值调整 ---*/
    item = find_menu_by_name(p->item_name);
    if (item) {
        item->sales_count += (qty - p->quantity);
    }

    /*--- 重新计算价格 ---*/
    p->quantity = qty;
    p->total_price = p->unit_price * qty;
    p->final_price = p->total_price * p->discount;

    save_all();
    printf("  ★ 订单修改成功！新总价：%.2f\n", p->final_price);
}

/**
 * @brief 查询订单信息
 *
 * 支持三种查询方式：
 *   1. 按订单号查询：精确匹配，返回单条记录
 *   2. 按客户名查询：返回该客户的所有订单（可能多条）
 *   3. 显示全部：展示完整订单列表
 */
void query_order(void)
{
    int choice, id;
    char name[MAX_NAME];
    Order *p;

    print_title("查询订单");
    printf("  1-按订单号查询  2-按客户名查询  3-显示全部\n");
    printf("  请选择：");
    scanf("%d", &choice);

    if (choice == 1) {
        printf("  请输入订单号：");
        scanf("%d", &id);
        p = find_order_by_id(id);
        if (p) {
            printf("  订单号:%d 客户:%s 菜品:%s 数量:%d 折后:%.2f\n",
                   p->order_id, p->customer, p->item_name,
                   p->quantity, p->final_price);
        } else {
            printf("  未找到该订单！\n");
        }
    } else if (choice == 2) {
        int found = 0;
        printf("  请输入客户名：");
        scanf("%49s", name);
        p = g_order_head;
        while (p) {
            if (strcmp(p->customer, name) == 0) {
                printf("  订单号:%d 菜品:%s 数量:%d 折后:%.2f\n",
                       p->order_id, p->item_name, p->quantity,
                       p->final_price);
                found = 1;
            }
            p = p->next;
        }
        if (!found) {
            printf("  未找到该客户的订单！\n");
        }
    } else {
        show_all_orders();
    }
}

/**
 * @brief 点餐管理子菜单循环
 */
void order_management(void)
{
    int choice;
    while (1) {
        print_title("点餐管理");
        print_menu_item(1, "新点餐");
        print_menu_item(2, "查看所有订单");
        print_menu_item(3, "修改订单");
        print_menu_item(4, "删除订单");
        print_menu_item(5, "查询订单");
        print_menu_item(0, "返回主菜单");
        print_line('-', 60);
        printf("  请选择操作：");
        scanf("%d", &choice);
        if (choice == 0) break;
        switch (choice) {
            case 1: add_order();       break;
            case 2: show_all_orders(); break;
            case 3: modify_order();    break;
            case 4: delete_order();    break;
            case 5: query_order();     break;
            default: printf("  无效选择！\n");
        }
    }
}


/* ============================================================================
 *  第八部分：收银结算模块
 *
 *  【功能概述】
 *    实现按客户汇总结算功能，是订单从"未结算"到"已结算"的状态转换点。
 *    结算是系统中最关键的业务操作，触发以下连锁更新：
 *
 *    结算操作 → ① 订单状态标记为已结算
 *             → ② 收银员业绩累加
 *             → ③ VIP 客户消费统计累加
 *             → ④ VIP 等级自动升级判定
 *
 *  【设计决策：先展示后确认】
 *    采用"先展示后确认"模式，用户确认后才执行结算操作。
 *    这是出于数据安全的考虑：
 *    - 结算操作涉及多个数据结构的联动修改
 *    - 一旦执行难以回退（没有撤销机制）
 *    - 确认步骤给用户一个"冷静期"，防止误操作
 *
 *  【VIP 自动升级算法】
 *    累计消费 ≥ 500 元 且 当前等级 < 3 → 升级为金卡
 *    累计消费 ≥ 200 元 且 当前等级 < 2 → 升级为银卡
 *    升级后下次消费即享受新等级折扣（当次结算仍用旧折扣）
 * ============================================================================
 */

/**
 * @brief 收银结算功能
 *
 * 【算法流程】
 *   1. 输入客户姓名
 *   2. 遍历订单链表，筛选该客户所有未结算订单并展示
 *   3. 汇总金额，请求用户确认
 *   4. 确认后执行三阶段更新：
 *      阶段一：标记已结算 + 更新收银员统计
 *      阶段二：更新 VIP 客户消费统计
 *      阶段三：VIP 等级自动升级判定
 *   5. 保存所有数据
 *
 * 【时间复杂度】
 *    O(n) —— 需要遍历整个订单链表两次
 *    （第一次展示，第二次标记结算）
 */
void cashier_settle(void)
{
    char customer[MAX_NAME];
    Order *p = g_order_head;
    double total = 0;
    int count = 0;
    Cashier *cashier;
    VIPCustomer *vip;

    print_title("收银结算");
    printf("  请输入客户姓名：");
    scanf("%49s", customer);

    /*=== 阶段一：展示该客户的所有未结算订单 ===*/
    print_line('-', 70);
    printf("  客户 [%s] 的未结算订单：\n", customer);
    print_line('-', 70);
    printf("  %-6s %-14s %-6s %-10s %-10s\n",
           "订单号", "菜品", "数量", "原价", "折后价");
    print_line('-', 70);

    while (p) {
        if (strcmp(p->customer, customer) == 0 && !p->settled) {
            printf("  %-6d %-14s %-6d %-10.2f %-10.2f\n",
                   p->order_id, p->item_name, p->quantity,
                   p->total_price, p->final_price);
            total += p->final_price;
            count++;
        }
        p = p->next;
    }

    if (count == 0) {
        printf("  没有找到未结算的订单！\n");
        return;
    }

    /*=== 阶段二：汇总并请求确认 ===*/
    print_line('-', 70);
    printf("  共 %d 项，合计：%.2f 元\n", count, total);
    printf("  确认结算？(1确认 0取消)：");
    {
        int confirm;
        scanf("%d", &confirm);
        if (confirm != 1) {
            printf("  已取消结算。\n");
            return;
        }
    }

    /*=== 阶段三：标记已结算 + 更新收银员统计 ===*/
    p = g_order_head;
    while (p) {
        if (strcmp(p->customer, customer) == 0 && !p->settled) {
            p->settled = 1;
            cashier = find_cashier(p->cashier);
            if (cashier) {
                cashier->total_sales += p->final_price;
                cashier->order_count++;
            }
        }
        p = p->next;
    }

    /*=== 阶段四：更新 VIP 统计 + 自动升级 ===*/
    vip = find_or_create_vip(customer);
    vip->total_spent += total;
    vip->order_count += count;

    if (vip->total_spent >= 500 && vip->vip_level < 3) {
        vip->vip_level = 3;
        printf("  ★ 恭喜！客户 [%s] 升级为金卡VIP！\n", customer);
    } else if (vip->total_spent >= 200 && vip->vip_level < 2) {
        vip->vip_level = 2;
        printf("  ★ 恭喜！客户 [%s] 升级为银卡VIP！\n", customer);
    }

    printf("  ★ 结算成功！总计：%.2f 元\n", total);
    save_all();
}


/* ============================================================================
 *  第九部分：统计分析模块
 *
 *  【功能概述】
 *    提供四个维度的数据分析功能，帮助管理者了解经营状况：
 *
 *    ┌──────┬──────────────────┬─────────────────────────────────┐
 *    │ 序号 │ 功能              │ 分析维度                        │
 *    ├──────┼──────────────────┼─────────────────────────────────┤
 *    │  1   │ 单品日销售查询    │ 特定菜品 × 特定日期 的销售数据   │
 *    │  2   │ VIP 销售统计      │ 所有 VIP 客户的消费排名          │
 *    │  3   │ 员工销售统计      │ 各收银员的业绩对比               │
 *    │  4   │ 客户平均消费      │ 人均消费额分析                   │
 *    └──────┴──────────────────┴─────────────────────────────────┘
 *
 *  【性能说明】
 *    统计数据通过遍历链表实时计算，未使用缓存机制。
 *    对于当前数据量级（百级节点），遍历开销 O(n) 可忽略不计。
 *    如果数据量增长到万级以上，应考虑引入索引或缓存机制。
 * ============================================================================
 */

/**
 * @brief 查询某菜品在指定日期的销售情况
 *
 * 遍历订单链表，筛选匹配菜品名称和日期的订单，
 * 累加销售数量和销售金额。
 *
 * @note 时间复杂度 O(n)，n 为订单总数
 */
void query_item_daily_sales(void)
{
    char item_name[MAX_NAME], date[MAX_DATE];
    Order *p = g_order_head;
    int total_qty = 0;
    double total_amount = 0;

    print_title("单品日销售查询");
    printf("  请输入菜品名称：");
    scanf("%49s", item_name);
    printf("  请输入日期 (如 %s)：", g_current_date);
    scanf("%19s", date);

    print_line('-', 60);
    while (p) {
        if (strcmp(p->item_name, item_name) == 0 &&
            strcmp(p->date, date) == 0) {
            total_qty += p->quantity;
            total_amount += p->final_price;
        }
        p = p->next;
    }

    printf("  菜品：%s\n", item_name);
    printf("  日期：%s\n", date);
    printf("  销售数量：%d 份\n", total_qty);
    printf("  销售总额：%.2f 元\n", total_amount);
    if (total_qty > 0) {
        printf("  平均单价：%.2f 元\n", total_amount / total_qty);
    }
    print_line('-', 60);
}

/**
 * @brief 统计所有 VIP 客户的消费情况
 *
 * 输出 VIP 客户列表，包含等级、累计消费、订单数、平均消费。
 * 用于分析 VIP 客群的消费特征和价值贡献。
 */
void stat_vip_sales(void)
{
    VIPCustomer *p = g_vip_head;
    const char *level_names[] = {"", "普通", "银卡", "金卡"};

    print_title("VIP销售统计");
    print_line('-', 60);
    printf("  %-12s %-8s %-12s %-8s %-10s\n",
           "客户名", "VIP等级", "累计消费", "订单数", "平均消费");
    print_line('-', 60);

    while (p) {
        double avg = (p->order_count > 0) ?
                     p->total_spent / p->order_count : 0;
        printf("  %-12s %-8s %-12.2f %-8d %-10.2f\n",
               p->name,
               (p->vip_level >= 1 && p->vip_level <= 3) ?
               level_names[p->vip_level] : "未知",
               p->total_spent, p->order_count, avg);
        p = p->next;
    }
    print_line('-', 60);
}

/**
 * @brief 统计所有收银员的销售业绩
 *
 * 输出收银员列表，包含总销售额、订单数、平均单价。
 * 用于绩效考核和业务分析。
 */
void stat_employee_sales(void)
{
    Cashier *p = g_cashier_head;

    print_title("员工销售统计");
    print_line('-', 60);
    printf("  %-12s %-12s %-8s %-12s\n",
           "收银员", "总销售额", "订单数", "平均单价");
    print_line('-', 60);

    while (p) {
        double avg = (p->order_count > 0) ?
                     p->total_sales / p->order_count : 0;
        printf("  %-12s %-12.2f %-8d %-12.2f\n",
               p->name, p->total_sales, p->order_count, avg);
        p = p->next;
    }
    print_line('-', 60);
}

/**
 * @brief 统计每个客户的平均消费额
 *
 * 输出所有客户的消费明细和人均消费汇总。
 * 在遍历过程中同步累计总消费额和客户总数，
 * 最后输出整体统计信息。
 */
void stat_customer_avg(void)
{
    VIPCustomer *p = g_vip_head;
    double grand_total = 0;
    int total_customers = 0;

    print_title("客户平均消费统计");
    print_line('-', 50);
    printf("  %-12s %-12s %-8s %-12s\n",
           "客户名", "累计消费", "订单数", "平均消费");
    print_line('-', 50);

    while (p) {
        double avg = (p->order_count > 0) ?
                     p->total_spent / p->order_count : 0;
        printf("  %-12s %-12.2f %-8d %-12.2f\n",
               p->name, p->total_spent, p->order_count, avg);
        grand_total += p->total_spent;
        total_customers++;
        p = p->next;
    }

    print_line('-', 50);
    if (total_customers > 0) {
        printf("  客户总数：%d\n", total_customers);
        printf("  总消费额：%.2f 元\n", grand_total);
        printf("  人均消费：%.2f 元\n", grand_total / total_customers);
    }
    print_line('-', 50);
}

/**
 * @brief 统计分析子菜单循环
 */
void statistics_menu(void)
{
    int choice;
    while (1) {
        print_title("统计分析");
        print_menu_item(1, "单品日销售查询");
        print_menu_item(2, "VIP销售统计");
        print_menu_item(3, "员工销售统计");
        print_menu_item(4, "客户平均消费统计");
        print_menu_item(0, "返回主菜单");
        print_line('-', 60);
        printf("  请选择操作：");
        scanf("%d", &choice);
        if (choice == 0) break;
        switch (choice) {
            case 1: query_item_daily_sales(); break;
            case 2: stat_vip_sales();         break;
            case 3: stat_employee_sales();    break;
            case 4: stat_customer_avg();      break;
            default: printf("  无效选择！\n");
        }
    }
}


/* ============================================================================
 *  第十部分：测试数据初始化模块
 *
 *  【功能概述】
 *    提供系统内置的测试数据，用于演示和验证各功能模块。
 *    测试数据的设计遵循以下原则：
 *
 *    1. 覆盖性 —— 覆盖所有业务场景（VIP/普通客户、多收银员、多菜品）
 *    2. 真实性 —— 模拟真实快餐店的点餐模式（一个客户点多份菜品）
 *    3. 一致性 —— 各数据结构之间的关联关系正确（销量、统计、等级）
 *
 *  【测试数据规模】
 *    - 15 种菜品（4 类：主食×4, 小食×4, 饮品×4, 套餐×3）
 *    - 3 个收银员（张三、李四、王五）
 *    - 20 条订单（5 个客户：赵一/钱二/孙三为 VIP，李四客/王五客为普通）
 *
 *  【数据关联说明】
 *    订单引用菜品名称（非 ID），结算时通过名称反查菜品。
 *    收银员统计在测试数据初始化时直接计算，与正式结算流程逻辑一致。
 *    VIP 等级根据累计消费自动计算，测试数据中已结算所有订单。
 * ============================================================================
 */

/**
 * @brief 初始化测试菜品数据
 *
 * 内置 15 种快餐菜品，使用倒序遍历实现"正序"头插。
 *
 * 【为什么用倒序遍历？】
 *    头插法会反转顺序：第一个插入的节点在链表尾部。
 *    为了让链表顺序与数组定义顺序一致（ID 1~15），
 *    需要从数组末尾开始倒序遍历，这样 ID=1 的节点最后插入，
 *    成为链表头部，ID=15 的节点最先插入，在链表尾部。
 */
void init_test_menu(void)
{
    const char *names[] = {
        "香辣鸡腿堡", "劲脆鸡腿堡", "老北京鸡肉卷", "墨西哥鸡肉卷",
        "薯条(大)", "薯条(小)", "鸡米花", "蛋挞",
        "可乐(大)", "可乐(小)", "奶茶", "橙汁",
        "全家桶", "儿童套餐", "情侣套餐"
    };
    const double prices[] = {
        18.0, 18.0, 15.0, 15.0,
        12.0,  8.0, 10.0,  6.0,
        10.0,  7.0, 12.0,  8.0,
        68.0, 35.0, 52.0
    };
    const int cats[] = {
        1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4
    };
    int i, n = 15;
    MenuItem *item;

    /*--- 倒序遍历 + 头插法 = 正序链表 ---*/
    for (i = n - 1; i >= 0; i--) {
        item = (MenuItem *)calloc(1, sizeof(MenuItem));
        item->id = g_next_menu_id++;
        strcpy(item->name, names[i]);
        item->price = prices[i];
        item->category = cats[i];
        item->sales_count = 0;
        item->next = g_menu_head;
        g_menu_head = item;
    }
}

/**
 * @brief 初始化测试收银员数据
 *
 * 创建 3 个收银员：张三、李四、王五。
 * 倒序遍历 + 头插法保持顺序。
 */
void init_test_cashiers(void)
{
    const char *names[] = {"张三", "李四", "王五"};
    int i;
    for (i = 2; i >= 0; i--) {
        Cashier *c = (Cashier *)calloc(1, sizeof(Cashier));
        strcpy(c->name, names[i]);
        c->total_sales = 0;
        c->order_count = 0;
        c->next = g_cashier_head;
        g_cashier_head = c;
    }
}

/**
 * @brief 初始化测试订单数据
 *
 * 创建 20 条测试订单，模拟真实点餐场景。
 *
 * 【测试数据设计要点】
 *   - 5 个客户（赵一、钱二、孙三为 VIP，李四客、王五客为普通）
 *   - 3 个收银员均被分配订单
 *   - 每个客户有多笔订单，测试结算汇总功能
 *   - 所有测试订单默认已结算（settled=1）
 *   - VIP 折扣在创建时自动计算
 *
 * 【初始化的三个阶段】
 *   阶段一：创建订单节点并加入链表（含菜品销量更新）
 *   阶段二：更新收银员销售统计
 *   阶段三：重新计算 VIP 消费统计并自动升级
 *
 * @note 初始化完成后自动保存所有数据到文件
 */
void init_test_orders(void)
{
    /*--- 测试订单数据表 ---*/
    typedef struct {
        const char *customer, *item, *cashier;
        int qty, is_vip;
    } TestData;

    TestData data[] = {
        {"赵一",   "香辣鸡腿堡",   "张三", 2, 1},
        {"赵一",   "可乐(大)",     "张三", 2, 1},
        {"钱二",   "劲脆鸡腿堡",   "李四", 1, 1},
        {"钱二",   "薯条(大)",     "李四", 1, 1},
        {"钱二",   "可乐(小)",     "李四", 2, 1},
        {"孙三",   "全家桶",       "王五", 1, 1},
        {"孙三",   "奶茶",         "王五", 3, 1},
        {"李四客", "老北京鸡肉卷", "张三", 2, 0},
        {"李四客", "鸡米花",       "张三", 1, 0},
        {"王五客", "墨西哥鸡肉卷", "李四", 1, 0},
        {"王五客", "蛋挞",         "李四", 4, 0},
        {"赵一",   "儿童套餐",     "王五", 1, 1},
        {"赵一",   "薯条(小)",     "王五", 2, 1},
        {"钱二",   "情侣套餐",     "张三", 1, 1},
        {"孙三",   "香辣鸡腿堡",   "李四", 3, 1},
        {"孙三",   "橙汁",         "李四", 3, 1},
        {"李四客", "奶茶",         "张三", 2, 0},
        {"王五客", "鸡米花",       "王五", 2, 0},
        {"赵一",   "蛋挞",         "张三", 6, 1},
        {"钱二",   "可乐(大)",     "李四", 2, 1},
    };
    int i, n = 20;
    VIPCustomer *vip;

    /*=== 阶段一：创建订单节点并加入链表 ===*/
    for (i = 0; i < n; i++) {
        Order *o = (Order *)calloc(1, sizeof(Order));
        MenuItem *item = find_menu_by_name(data[i].item);
        double price = item ? item->price : 10.0;
        double disc = 1.0;

        if (data[i].is_vip) {
            vip = find_or_create_vip(data[i].customer);
            disc = get_vip_discount(vip->vip_level);
        }

        o->order_id = g_next_order_id++;
        strcpy(o->customer, data[i].customer);
        strcpy(o->item_name, data[i].item);
        o->unit_price = price;
        o->quantity = data[i].qty;
        o->total_price = price * data[i].qty;
        o->discount = disc;
        o->final_price = o->total_price * disc;
        strcpy(o->cashier, data[i].cashier);
        strcpy(o->date, g_current_date);
        o->is_vip = data[i].is_vip;
        o->settled = 1;  /* 测试数据默认已结算 */

        o->next = g_order_head;
        g_order_head = o;

        if (item) {
            item->sales_count += data[i].qty;
        }
    }

    /*=== 阶段二：更新收银员销售统计 ===*/
    for (i = 0; i < n; i++) {
        Cashier *c = find_cashier(data[i].cashier);
        MenuItem *item = find_menu_by_name(data[i].item);
        double price = item ? item->price : 10.0;
        double disc = 1.0;
        if (data[i].is_vip) {
            vip = find_or_create_vip(data[i].customer);
            disc = get_vip_discount(vip->vip_level);
        }
        if (c) {
            c->total_sales += price * data[i].qty * disc;
            c->order_count++;
        }
    }

    /*=== 阶段三：重新计算 VIP 消费统计（保证数据一致性） ===*/
    {
        Order *p;
        /*--- 清零所有 VIP 的统计数据 ---*/
        vip = g_vip_head;
        while (vip) {
            vip->total_spent = 0;
            vip->order_count = 0;
            vip = vip->next;
        }
        /*--- 遍历所有已结算的 VIP 订单，重新累加 ---*/
        p = g_order_head;
        while (p) {
            if (p->is_vip && p->settled) {
                vip = find_or_create_vip(p->customer);
                vip->total_spent += p->final_price;
                vip->order_count++;
            }
            p = p->next;
        }
        /*--- 根据累计消费自动判定 VIP 等级 ---*/
        vip = g_vip_head;
        while (vip) {
            if (vip->total_spent >= 500) {
                vip->vip_level = 3;    /* 金卡 */
            } else if (vip->total_spent >= 200) {
                vip->vip_level = 2;    /* 银卡 */
            } else {
                vip->vip_level = 1;    /* 普通 */
            }
            vip = vip->next;
        }
    }
}


/* ============================================================================
 *  第十一部分：内存释放模块
 *
 *  【功能概述】
 *    提供各链表的内存释放函数，防止内存泄漏。
 *    在初始化测试数据前和程序退出前调用。
 *
 *  【释放策略】
 *    遍历链表，逐节点释放：
 *    1. 保存当前节点的 next 指针
 *    2. 释放当前节点
 *    3. 移动到下一个节点
 *    4. 循环直到链表为空
 *    5. 将头指针置 NULL（防止悬空指针）
 * ============================================================================
 */

/**
 * @brief 释放菜品链表内存
 */
void free_menu(void)
{
    MenuItem *p = g_menu_head, *tmp;
    while (p) {
        tmp = p->next;
        free(p);
        p = tmp;
    }
    g_menu_head = NULL;
}

/**
 * @brief 释放订单链表内存
 */
void free_orders(void)
{
    Order *p = g_order_head, *tmp;
    while (p) {
        tmp = p->next;
        free(p);
        p = tmp;
    }
    g_order_head = NULL;
}

/**
 * @brief 释放 VIP 客户链表内存
 */
void free_vips(void)
{
    VIPCustomer *p = g_vip_head, *tmp;
    while (p) {
        tmp = p->next;
        free(p);
        p = tmp;
    }
    g_vip_head = NULL;
}

/**
 * @brief 释放收银员链表内存
 */
void free_cashiers(void)
{
    Cashier *p = g_cashier_head, *tmp;
    while (p) {
        tmp = p->next;
        free(p);
        p = tmp;
    }
    g_cashier_head = NULL;
}


/* ============================================================================
 *  第十二部分：测试数据初始化入口
 *
 *  【功能概述】
 *    初始化所有测试数据的统一入口函数。
 *    执行顺序：释放旧数据 → 重置计数器 → 初始化各模块 → 保存文件
 *
 *  【警告】
 *    此操作会覆盖所有现有数据，调用前应提示用户确认。
 * ============================================================================
 */

/**
 * @brief 初始化所有测试数据
 *
 * 【执行流程】
 *   1. 释放所有现有链表内存（防止内存泄漏）
 *   2. 重置 ID 计数器（菜品从 1 开始，订单从 1001 开始）
 *   3. 初始化菜品测试数据（15 种菜品）
 *   4. 初始化收银员测试数据（3 个收银员）
 *   5. 初始化订单测试数据（20 条订单 + VIP 统计）
 *   6. 保存所有数据到文件
 */
void init_test_data(void)
{
    free_menu();
    free_orders();
    free_vips();
    free_cashiers();

    g_next_menu_id = 1;
    g_next_order_id = 1001;

    init_test_menu();
    init_test_cashiers();
    init_test_orders();

    save_all();
    printf("  测试数据初始化完成！\n");
}


/* ============================================================================
 *  第十三部分：登录认证模块
 *
 *  【功能概述】
 *    提供简单的用户名/密码验证机制，作为系统的安全入口。
 *
 *  【安全说明】
 *    当前采用硬编码凭证（admin/123456），仅作演示用途。
 *    生产环境应替换为：
 *    - 数据库存储的加盐哈希密码（如 bcrypt/SHA-256+salt）
 *    - 多因素认证（MFA）
 *    - 登录日志审计
 *
 *  【防暴力破解】
 *    限制登录尝试次数（3 次），全部失败后程序直接退出。
 *    不提供重试机会，防止密码猜测攻击。
 * ============================================================================
 */

/**
 * @brief 用户登录验证
 *
 * @return 1=登录成功, 0=登录失败（超过最大尝试次数）
 *
 * @note 最多允许 3 次尝试，全部失败后程序退出
 */
int login(void)
{
    char username[MAX_NAME], password[MAX_NAME];
    int attempts = 3;

    print_title("快餐店点餐系统 - 登录");

    while (attempts > 0) {
        printf("  用户名：");
        scanf("%49s", username);
        printf("  密  码：");
        scanf("%49s", password);

        if (strcmp(username, "admin") == 0 &&
            strcmp(password, "123456") == 0) {
            printf("\n  ★ 登录成功！欢迎回来，管理员！\n");
            return 1;
        }
        attempts--;
        printf("  用户名或密码错误！剩余尝试次数：%d\n", attempts);
    }

    printf("  登录失败次数过多，程序退出。\n");
    return 0;
}


/* ============================================================================
 *  第十四部分：主菜单与程序入口
 *
 *  【程序启动流程】
 *
 *    ┌─────────────────┐
 *    │  程序启动         │
 *    └────────┬────────┘
 *             ▼
 *    ┌─────────────────┐
 *    │  获取当前系统日期  │  get_current_date()
 *    └────────┬────────┘
 *             ▼
 *    ┌─────────────────┐
 *    │  加载持久化数据    │  load_all()
 *    └────────┬────────┘
 *             ▼
 *    ┌─────────────────┐
 *    │  登录验证         │  login()  ← 失败则退出
 *    └────────┬────────┘
 *             ▼
 *    ┌─────────────────┐
 *    │  主菜单循环       │  while(1) { show_main_menu(); ... }
 *    └────────┬────────┘
 *             ▼
 *    ┌─────────────────┐
 *    │  保存数据并退出    │  save_all()
 *    └─────────────────┘
 *
 *  【菜单路由】
 *    1 → menu_management()   菜品管理子模块
 *    2 → order_management()  点餐管理子模块
 *    3 → cashier_settle()    收银结算
 *    4 → statistics_menu()   统计分析子模块
 *    5 → save_all()          手动保存数据
 *    6 → init_test_data()    重置测试数据
 *    0 → 退出系统
 * ============================================================================
 */

/**
 * @brief 显示系统主菜单
 *
 * 主菜单包含 7 个功能选项，使用星号横线装饰。
 */
void show_main_menu(void)
{
    print_line('*', 60);
    printf("  *              快餐店点餐管理系统              *\n");
    print_line('*', 60);
    print_menu_item(1, "菜品管理");
    print_menu_item(2, "点餐管理");
    print_menu_item(3, "收银结算");
    print_menu_item(4, "统计分析");
    print_menu_item(5, "保存数据");
    print_menu_item(6, "初始化测试数据");
    print_menu_item(0, "退出系统");
    print_line('*', 60);
}

/**
 * @brief 程序主入口函数
 *
 * 启动流程概述：
 *   1. 设置当前日期（用于订单日期字段）
 *   2. 从文件加载所有持久化数据（首次运行时为空）
 *   3. 执行登录验证（失败则终止）
 *   4. 进入主菜单循环，持续接受用户操作
 *   5. 退出时保存所有数据并释放资源
 *
 * @return 0=正常退出, 1=登录失败退出
 */
int main(void)
{
    int choice;

    /*--- 步骤 1：初始化当前日期 ---*/
    get_current_date(g_current_date, MAX_DATE);

    /*--- 步骤 2：加载持久化数据 ---*/
    load_all();

    /*--- 步骤 3：登录验证 ---*/
    if (!login()) {
        return 1;
    }

    /*--- 步骤 4：主菜单循环 ---*/
    while (1) {
        show_main_menu();
        printf("  请选择操作：");
        scanf("%d", &choice);

        switch (choice) {
            case 1: menu_management();   break;
            case 2: order_management();  break;
            case 3: cashier_settle();    break;
            case 4: statistics_menu();   break;
            case 5: save_all();          break;
            case 6: init_test_data();    break;
            case 0:
                save_all();
                printf("\n  感谢使用，再见！\n\n");
                return 0;
            default:
                printf("  无效选择，请重新输入！\n");
        }
    }

    return 0;
}
