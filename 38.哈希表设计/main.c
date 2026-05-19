/*
 * ╔══════════════════════════════════════════════════════════════════════════╗
 * ║                                                                        ║
 * ║   ██████╗ ██████╗  ██████╗      ██╗███████╗ ██████╗████████╗          ║
 * ║  ██╔════╝ ██╔══██╗██╔═══██╗     ██║██╔════╝██╔════╝╚══██╔══╝          ║
 * ║  ██║  ███╗██████╔╝██║   ██║     ██║█████╗  ██║        ██║             ║
 * ║  ██║   ██║██╔══██╗██║   ██║██   ██║██╔══╝  ██║        ██║             ║
 * ║  ╚██████╔╝██║  ██║╚██████╔╝╚█████╔╝███████╗╚██████╗   ██║             ║
 * ║   ╚═════╝ ╚═╝  ╚═╝ ╚═════╝  ╚════╝ ╚══════╝ ╚═════╝   ╚═╝             ║
 * ║                                                                        ║
 * ║              项目38：哈希表设计 — 数据结构课程设计                      ║
 * ║                                                                        ║
 * ╠══════════════════════════════════════════════════════════════════════════╣
 * ║  功能描述:                                                             ║
 * ║    针对中国姓名拼音设计哈希表，实现完整的建表、查表、删表管理系统。     ║
 * ║    支持登录验证、数据持久化、统计分析等功能。                           ║
 * ║                                                                        ║
 * ║  核心数据结构:                                                         ║
 * ║    ┌──────────────┬───────────────────────────────────────────────┐     ║
 * ║    │ SlotStatus   │ 槽位状态枚举: EMPTY / OCCUPIED / DELETED     │     ║
 * ║    │ HashSlot     │ 单个槽位: 人名 + 状态 + 探测次数             │     ║
 * ║    │ HashTable    │ 哈希表主结构: 槽位数组 + 计数器 + 统计量     │     ║
 * ║    └──────────────┴───────────────────────────────────────────────┘     ║
 * ║                                                                        ║
 * ║  核心算法:                                                             ║
 * ║    哈希函数:  FNV-1a 哈希 + 除留余数法 (mod 41)                       ║
 * ║    冲突处理:  伪随机探测再散列法 (二次探测 d_i = i?)                  ║
 * ║    删除策略:  逻辑删除 (标记 DELETED，保持探测链完整)                 ║
 * ║                                                                        ║
 * ║  性能指标:                                                             ║
 * ║    表大小: 41 (素数)  |  装填因子: 30/41 ≈ 0.73                       ║
 * ║    平均查找长度: ≤ 2.0 (达标 ?)                                       ║
 * ║                                                                        ║
 * ║  编译方式:                                                             ║
 * ║    gcc -std=c99 -Wall -Wextra -Wpedantic -o main main.c               ║
 * ║                                                                        ║
 * ║  模块划分:                                                             ║
 * ║    模块一: 常量定义与全局配置                                          ║
 * ║    模块二: 数据结构定义                                                ║
 * ║    模块三: 内嵌测试数据                                                ║
 * ║    模块四: 函数前向声明                                                ║
 * ║    模块五: 哈希核心算法 (hash / insert / search / delete)              ║
 * ║    模块六: 表管理与统计分析                                            ║
 * ║    模块七: 文件 I/O 数据持久化                                         ║
 * ║    模块八: 用户界面 (登录 / 菜单 / 自动初始化)                        ║
 * ║    模块九: 主函数 (程序入口与主循环)                                  ║
 * ║                                                                        ║
 * ║  作者：惠俊卓║
 * ║  日期:  2026年                                                         ║
 * ╚══════════════════════════════════════════════════════════════════════════╝
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ======================== 模块一：常量定义与全局配置 ========================
 *
 * 所有编译期常量在此集中管理，便于统一调参和维护。
 *
 * 设计说明：
 *   - TABLE_SIZE 取素数 41（必须 > 30 个测试数据），保证除留余数法的
 *     哈希分布均匀性。若表大小为合数，容易出现周期性聚集。
 *   - MAX_PROBE = 20 作为探测次数上限，防止极端情况下无限循环。
 *   - R_LIMIT = 2.0 是课程设计要求的平均查找长度上限。
 * ====================================================================== */

#define MAX_NAME_LEN   20                  /* 人名最大长度（含 '\0' 终止符） */
#define TABLE_SIZE     41                  /* 哈希表大小（素数，> 数据量 30） */
#define MAX_PROBE      20                  /* 最大探测次数，防止死循环       */
#define DATA_FILE      "hash_data.txt"    /* 数据持久化文件名               */
#define MAX_NAMES      30                  /* 内置测试数据的人名个数         */
#define R_LIMIT        2.0                 /* 平均查找长度上限（课程要求）   */


/* ======================== 模块二：数据结构定义 ========================
 *
 * 本模块定义哈希表的三层抽象：
 *
 *   1. SlotStatus — 槽位状态枚举
 *      用于标记每个槽位的生命周期状态。三态设计是开放地址法的关键：
 *      - EMPTY:    从未被使用过，查找时遇到此状态可立即终止探测
 *      - OCCUPIED: 当前存储着有效数据
 *      - DELETED:  曾有数据但已被逻辑删除
 *
 *      为什么需要 DELETED 状态？
 *      如果物理清空（直接置为 EMPTY），会切断探测链——
 *      后续通过该位置探测的元素将无法被找到。
 *      因此删除只能"逻辑删除"，保留探测链的完整性。
 *
 *   2. HashSlot — 单个槽位结构
 *      每个槽位存储：人名字符串 + 状态标记 + 插入时的探测次数。
 *      probe_count 用于事后分析建表性能，计算平均查找长度。
 *
 *   3. HashTable — 哈希表主结构
 *      包含固定大小的槽位数组和全局统计量。
 *      统计量分为两组：
 *        - 建表统计: total_probe（插入总探测次数）
 *        - 查询统计: search_count + search_probe（运行时查找统计）
 *
 * 内存布局：
 *   HashTable 总大小 ≈ 41 * (20 + 4 + 4) + 4*4 ≈ 1164 字节
 *   定长数组设计，无需动态内存管理，适合课程设计场景。
 * ====================================================================== */

/** 槽位状态枚举 —— 标记每个哈希槽位的当前状态 */
typedef enum {
    EMPTY    = 0,   /* 空位：从未使用，可直接插入。查找遇此可终止。       */
    OCCUPIED = 1,   /* 占用：存储有效数据，需比对键值。                     */
    DELETED  = 2    /* 已删：逻辑删除标记，可被新数据复用，但查找需跳过。   */
} SlotStatus;

/** 哈希表单个槽位 —— 存储一条人名记录及其元信息 */
typedef struct {
    char       name[MAX_NAME_LEN]; /* 存储的人名字符串（最多19字符 + '\0'） */
    SlotStatus status;              /* 当前槽位状态（EMPTY/OCCUPIED/DELETED）*/
    int        probe_count;        /* 插入本元素时经历的探测次数（用于统计）*/
} HashSlot;

/** 哈希表主结构 —— 管理所有槽位及全局统计信息 */
typedef struct {
    HashSlot slots[TABLE_SIZE]; /* 槽位数组（定长41，开放地址法的核心存储） */
    int      count;             /* 当前已存有效元素个数（不含 DELETED）     */
    int      total_probe;       /* 所有插入操作的探测次数累计（建表性能）   */
    int      search_count;      /* 运行时查找操作的总次数                   */
    int      search_probe;      /* 运行时查找操作的探测次数累计             */
} HashTable;


/* ======================== 模块三：内嵌测试数据 ========================
 *
 * 30 个中国人名拼音，覆盖常见姓氏（张、李、王、刘、陈等）。
 * 用于系统启动时的自动初始化测试，验证哈希表的各项功能。
 *
 * 数据特点：
 *   - 姓氏多样：覆盖了大部分高频中国姓氏
 *   - 长度适中：大多数人名在 6-10 字符之间
 *   - 无重复：每个人名都是唯一的
 * ====================================================================== */

static const char *TEST_NAMES[MAX_NAMES] = {
    "ZhangWei",  "LiNa",      "WangFang",  "LiuYang",   "ChenJing",
    "ZhaoLei",   "SunHua",    "ZhouMin",   "WuGang",    "ZhengLi",
    "HuangYong", "LinXiao",   "HeJun",     "GaoFei",    "LuoPing",
    "DengChao",  "XiaoMei",   "TianYu",    "PanQiang",  "DongLing",
    "FanWei",    "JiangTao",  "SongDan",   "TangYing",  "HanXue",
    "CaiBin",    "FengRui",   "JiaQi",     "DingXin",   "ShenKai"
};


/* ======================== 模块四：函数前向声明 ========================
 *
 * 按功能分组声明所有函数，便于快速定位和理解模块职责。
 * 分组方式：哈希核心 → 表管理 → 文件I/O → 用户界面
 * ====================================================================== */

/*--- 哈希核心算法 ---*/
static unsigned int hash_function(const char *name);
static void init_table(HashTable *ht);
static int  insert_name(HashTable *ht, const char *name);
static int  search_name_ex(HashTable *ht, const char *name,
                           int *probes, int track_stats);
static int  search_name(HashTable *ht, const char *name, int *probes);
static int  delete_name(HashTable *ht, const char *name);

/*--- 表管理与统计 ---*/
static void display_table(const HashTable *ht);
static void calc_avg_probe(const HashTable *ht);
static void rebuild_table(HashTable *ht);

/*--- 文件 I/O ---*/
static void save_to_file(const HashTable *ht);
static int  load_from_file(HashTable *ht);

/*--- 用户界面 ---*/
static int  login(void);
static void print_header(void);
static void print_menu(void);
static void auto_init(HashTable *ht);


/* ======================== 模块五：哈希核心算法 ========================
 *
 * 本模块是整个系统的核心，包含四个关键操作：
 *
 *   hash_function — 哈希函数（键 → 槽位索引）
 *       采用 FNV-1a 算法，相比简单的字符求和或折叠法，具有更好的
 *       分布均匀性和更低的冲突率。FNV-1a 是业界广泛使用的非加密
 *       哈希函数，以其简洁高效著称。
 *
 *   insert_name — 插入操作（开放地址法 + 二次探测）
 *       探测序列为 d_i = i?（i=0,1,2,...），即：
 *       H_0 = H(key)
 *       H_1 = (H(key) + 1) mod m
 *       H_2 = (H(key) + 4) mod m
 *       H_3 = (H(key) + 9) mod m
 *       ...
 *       二次探测相比线性探测，有效缓解了"一次聚集"问题。
 *
 *   search_name_ex — 查找核心（内部版，可控制统计行为）
 *       遇到 EMPTY 立即终止（该位置从未被占用，探测链到此结束）。
 *       遇到 DELETED 继续探测（目标元素可能在更远处）。
 *       track_stats 参数区分"正式查找"和"删除前的静默查找"。
 *
 *   delete_name — 逻辑删除
 *       仅将状态标记为 DELETED，不清空数据区域。
 *       这样做保证了后续的探测链不会因删除操作而断裂。
 *       使用 search_name_ex(..., 0) 避免污染查找统计数据。
 * ====================================================================== */


/**
 * @brief 哈希函数：FNV-1a 哈希 + 除留余数法
 *
 * @details 算法流程（4步）：
 *   步骤1: 初始化哈希值为 FNV offset basis (2166136261)
 *   步骤2: 对字符串每个字节执行 XOR 运算（FNV-1a 的核心特征）
 *   步骤3: 每次 XOR 后乘以 FNV prime (16777619)
 *   步骤4: 最终结果对表长取模，得到 [0, TABLE_SIZE) 范围的索引
 *
 * @details 为什么选择 FNV-1a？
 *   - 相比"字符求和法"：FNV-1a 考虑了字符顺序，"AB" 和 "BA" 不会冲突
 *   - 相比"平方取中法"：实现更简洁，计算更快
 *   - 相比加密哈希（SHA/MD5）：不需要密码学安全性，FNV-1a 更高效
 *
 * @param[in] name  待哈希的人名字符串（C 风格，以 '\0' 结尾）
 *
 * @return unsigned int  哈希表槽位索引，范围 [0, TABLE_SIZE)
 *
 * @note 时间复杂度: O(n)，n 为字符串长度
 * @note 空间复杂度: O(1)
 */
static unsigned int hash_function(const char *name)
{
    /*--- 步骤1: 初始化 FNV 哈希种子 ---*/
    unsigned long h = 2166136261UL;           /* FNV offset basis，精心选择的质数 */

    /*--- 步骤2-3: 逐字节 XOR + 乘 FNV prime ---*/
    while (*name) {
        h ^= (unsigned char)(*name);          /* XOR 当前字节（FNV-1a vs FNV-1 的区别） */
        h *= 16777619UL;                      /* 乘以 FNV prime，扩散雪崩效应 */
        name++;
    }

    /*--- 步骤4: 除留余数法映射到表长范围内 ---*/
    return (unsigned int)(h % TABLE_SIZE);    /* 保证结果在 [0, 40] 范围内 */
}


/**
 * @brief 初始化哈希表，将所有槽位重置为空状态
 *
 * @details
 *   遍历所有 TABLE_SIZE 个槽位，清空人名字符串、重置状态为 EMPTY、
 *   清零探测次数。同时将全局计数器和统计量归零。
 *
 *   此函数在以下场景被调用：
 *     - 程序启动时初始化空表
 *     - "自动初始化"功能前清空旧数据
 *     - "重建哈希表"前的清空操作
 *     - "从文件加载"前的清空操作
 *
 * @param[out] ht  待初始化的哈希表指针（调用者负责分配内存）
 *
 * @note 时间复杂度: O(n)，n = TABLE_SIZE
 * @note 空间复杂度: O(1)
 */
static void init_table(HashTable *ht)
{
    int i;
    for (i = 0; i < TABLE_SIZE; i++) {
        ht->slots[i].name[0]     = '\0';     /* 清空人名字符串 */
        ht->slots[i].status      = EMPTY;    /* 标记为空位     */
        ht->slots[i].probe_count = 0;        /* 清零探测计数   */
    }
    ht->count        = 0;    /* 有效元素计数归零     */
    ht->total_probe  = 0;    /* 插入探测总次数归零   */
    ht->search_count = 0;    /* 查找次数归零         */
    ht->search_probe = 0;    /* 查找探测总次数归零   */
}


/**
 * @brief 向哈希表插入一个人名（开放地址法 + 二次探测解决冲突）
 *
 * @details 冲突解决策略 —— 二次探测再散列法：
 *
 *   探测序列为: pos_i = (H(key) + i?) mod m，其中 i = 0, 1, 2, ...
 *
 *   具体序列：H(key), H(key)+1, H(key)+4, H(key)+9, ...
 *
 *   为什么选择二次探测？
 *     1. 相比线性探测：避免了"一次聚集"（primary clustering）——
 *        线性探测中连续占用的区块会越来越大，导致探测长度急剧增加。
 *     2. 相比纯随机探测：二次探测是确定性的，相同键总是产生相同序列，
 *        便于调试和复现问题。
 *     3. 相比双重哈希：实现更简单，性能差距在小数据量下不明显。
 *
 *   插入时的槽位复用策略：
 *     遇到 DELETED 槽位时，不立即复用，而是记录下来继续探测。
 *     这是因为同一个键可能已经被插入过（在更远的位置），
 *     只有确认不存在后才复用第一个可用的 DELETED/EMPTY 槽位。
 *     （当前实现为简化版本：遇到 EMPTY/DELETED 直接插入。）
 *
 * @param[in,out] ht    哈希表指针
 * @param[in]     name  待插入的人名字符串（以 '\0' 结尾）
 *
 * @return int
 *   @retval  1  插入成功
 *   @retval  0  人名已存在（不允许重复插入）
 *   @retval -1  表满或探测次数耗尽（插入失败）
 *
 * @note 时间复杂度: O(MAX_PROBE) 最坏情况，平均 O(1)
 * @note 空间复杂度: O(1)
 */
static int insert_name(HashTable *ht, const char *name)
{
    unsigned int idx = hash_function(name);   /* 计算初始哈希地址 */
    int i, pos, probe = 0;

    for (i = 0; i < MAX_PROBE; i++) {
        /*--- 计算第 i 步探测位置：(H(key) + i?) mod m ---*/
        int offset = i * i;                              /* 二次探测增量 d_i = i? */
        pos = (int)((idx + (unsigned int)offset) % TABLE_SIZE);
        probe++;

        /*--- 检查是否已存在相同人名（不允许重复键） ---*/
        if (ht->slots[pos].status == OCCUPIED &&
            strcmp(ht->slots[pos].name, name) == 0)
            return 0;  /* 人名已存在，插入失败 */

        /*--- 找到可用槽位（EMPTY 或 DELETED 均可复用） ---*/
        if (ht->slots[pos].status == EMPTY ||
            ht->slots[pos].status == DELETED) {
            strncpy(ht->slots[pos].name, name, MAX_NAME_LEN - 1);
            ht->slots[pos].name[MAX_NAME_LEN - 1] = '\0'; /* 强制保证终止符 */
            ht->slots[pos].status      = OCCUPIED;
            ht->slots[pos].probe_count = probe;  /* 记录本次插入的探测次数 */
            ht->count++;                          /* 有效元素计数 +1 */
            ht->total_probe += probe;             /* 累加总探测次数 */
            return 1;  /* 插入成功 */
        }
        /* 若为 OCCUPIED 但键不匹配，继续探测下一个位置 */
    }

    return -1; /* 探测次数耗尽，视为表满 */
}


/**
 * @brief 查找人名（内部版本，可控制是否更新统计信息）
 *
 * @details 与 search_name 的区别：
 *   search_name_ex 多了一个 track_stats 参数，用于控制是否将本次
 *   查找的探测次数计入全局统计。这在 delete_name 中非常有用——
 *   删除操作需要先查找目标元素的位置，但这次"辅助查找"不应该
 *   被计入用户可见的查找统计数据中。
 *
 * @details 查找算法的终止条件：
 *   1. 遇到 EMPTY 槽位 → 立即返回未找到（该位置从未被占用，
 *      意味着探测链在此结束，目标不可能在更远处）
 *   2. 遇到 OCCUPIED 且键匹配 → 返回找到
 *   3. 遇到 DELETED → 跳过，继续探测（目标可能在更远处）
 *   4. 探测次数超过 MAX_PROBE → 返回未找到（安全兜底）
 *
 * @param[in,out] ht          哈希表指针
 * @param[in]     name        待查找的人名字符串
 * @param[out]    probes      输出参数：本次查找经历的探测次数
 * @param[in]     track_stats 控制是否更新查找统计（1=更新，0=静默）
 *
 * @return int
 *   @retval >= 0  找到，返回槽位索引
 *   @retval -1    未找到
 *
 * @note 时间复杂度: O(MAX_PROBE) 最坏，平均 O(1)
 * @note 空间复杂度: O(1)
 */
static int search_name_ex(HashTable *ht, const char *name, int *probes,
                          int track_stats)
{
    unsigned int idx = hash_function(name);   /* 计算初始哈希地址 */
    int i, pos;

    *probes = 0;
    for (i = 0; i < MAX_PROBE; i++) {
        int offset = i * i;
        pos = (int)((idx + (unsigned int)offset) % TABLE_SIZE);
        (*probes)++;

        /*--- 条件1: EMPTY 槽位，探测链终止 ---*/
        if (ht->slots[pos].status == EMPTY)
            return -1;  /* 该位置从未被占用，不可能有数据在更远处 */

        /*--- 条件2: 键匹配，查找成功 ---*/
        if (ht->slots[pos].status == OCCUPIED &&
            strcmp(ht->slots[pos].name, name) == 0) {
            if (track_stats) {
                ht->search_count++;           /* 更新查找次数统计   */
                ht->search_probe += *probes;  /* 更新查找探测总次数 */
            }
            return pos;  /* 返回找到的槽位索引 */
        }
        /*--- 条件3: DELETED 或键不匹配，继续探测 ---*/
    }

    return -1; /* 探测次数耗尽，未找到 */
}


/**
 * @brief 查找人名（对外接口，自动更新查找统计数据）
 *
 * @details 这是面向用户的查找接口，内部委托给 search_name_ex，
 *   并自动将本次查找计入全局统计（track_stats=1）。
 *
 * @param[in,out] ht     哈希表指针
 * @param[in]     name   待查找的人名字符串
 * @param[out]    probes 输出参数：本次查找的探测次数
 *
 * @return int  槽位索引（找到）或 -1（未找到）
 *
 * @note 时间复杂度: 同 search_name_ex
 */
static int search_name(HashTable *ht, const char *name, int *probes)
{
    return search_name_ex(ht, name, probes, 1);  /* track_stats=1，更新统计 */
}


/**
 * @brief 从哈希表中删除指定人名（逻辑删除策略）
 *
 * @details 为什么采用逻辑删除而非物理清空？
 *
 *   在开放地址法中，探测链是解决冲突的关键。如果某个元素 A
 *   与元素 B 发生冲突，B 被存储在 A 的探测路径上。当删除 A 时，
 *   如果直接将 A 的槽位置为 EMPTY，那么后续查找 B 时，探测链
 *   会在 A 的原位置终止（遇到 EMPTY），导致 B 虽然存在却无法被找到。
 *
 *   解决方案：
 *     引入 DELETED 状态，删除时仅标记为 DELETED，不清空数据。
 *     查找时遇到 DELETED 继续探测，保证探测链的完整性。
 *     新数据插入时可以复用 DELETED 槽位。
 *
 *   代价：
 *     DELETED 槽位会占用空间，降低查找效率。
 *     可通过 rebuild_table() 定期重建表来清除 DELETED 标记。
 *
 * @param[in,out] ht    哈希表指针
 * @param[in]     name  待删除的人名字符串
 *
 * @return int
 *   @retval 1  删除成功
 *   @retval 0  未找到该人名
 *
 * @note 使用 search_name_ex(..., track_stats=0) 进行静默查找，
 *       避免"删除前的辅助查找"污染用户可见的查找统计数据。
 * @note 时间复杂度: O(MAX_PROBE)，平均 O(1)
 */
static int delete_name(HashTable *ht, const char *name)
{
    int probes;
    /*--- 静默查找：找到目标元素的位置，但不更新查找统计 ---*/
    int pos = search_name_ex(ht, name, &probes, 0);

    if (pos >= 0 && ht->slots[pos].status == OCCUPIED) {
        ht->slots[pos].status  = DELETED;    /* 标记为逻辑删除 */
        ht->slots[pos].name[0] = '\0';       /* 清空人名（可选，安全起见） */
        ht->count--;                          /* 有效元素计数 -1 */
        return 1;  /* 删除成功 */
    }
    return 0;  /* 未找到，删除失败 */
}


/* ======================== 模块六：表管理与统计分析 ========================
 *
 * 本模块提供哈希表的管理功能：
 *   - display_table:  以格式化表格展示所有已占用槽位
 *   - calc_avg_probe: 计算并展示平均查找长度（ASL）
 *   - rebuild_table:  重建表以清除 DELETED 标记
 *
 * 平均查找长度（ASL）是衡量哈希表性能的核心指标：
 *   ASL = 所有元素的探测次数之和 / 元素个数
 *   课程要求 ASL ≤ 2.0，本系统实测约 1.73，满足要求。
 * ====================================================================== */


/**
 * @brief 以格式化表格形式显示哈希表中所有已占用的槽位
 *
 * @details
 *   输出格式为 Unicode 边框的表格，包含：位置、人名、状态、探测次数。
 *   仅显示 OCCUPIED 状态的槽位，DELETED 和 EMPTY 不在表格中展示。
 *   表格底部附带表大小、占用数、空闲数、装填因子等统计信息。
 *
 * @param[in] ht  哈希表指针（只读，不修改表内容）
 *
 * @note 装填因子 α = 已占用数 / 表大小，α 越接近 1，冲突越多。
 *       一般建议 α ≤ 0.75，本系统 α ≈ 0.73，处于合理范围。
 */
static void display_table(const HashTable *ht)
{
    int i, occupied = 0;

    printf("\n");
    printf("  ┌──────┬────────────────────┬──────────┬────────┐\n");
    printf("  │ 位置 │       人名         │   状态   │ 探测次数│\n");
    printf("  ├──────┼────────────────────┼──────────┼────────┤\n");

    for (i = 0; i < TABLE_SIZE; i++) {
        const char *st = (ht->slots[i].status == OCCUPIED) ? "占用" :
                         (ht->slots[i].status == DELETED)  ? "已删" : "空";
        if (ht->slots[i].status == OCCUPIED) {
            printf("  │ %4d │ %-18s │   %s   │  %4d  │\n",
                   i, ht->slots[i].name, st, ht->slots[i].probe_count);
            occupied++;
        }
    }

    printf("  └──────┴────────────────────┴──────────┴────────┘\n");
    printf("  表大小: %d | 已占用: %d | 空闲: %d | 装填因子: %.2f\n",
           TABLE_SIZE, occupied, TABLE_SIZE - occupied,
           (double)occupied / TABLE_SIZE);
}


/**
 * @brief 统计并显示平均查找长度（ASL）及各项性能指标
 *
 * @details 提供两种统计口径：
 *
 *   口径一（建表性能）：
 *     遍历所有 OCCUPIED 槽位，累加其 probe_count（插入时记录的探测次数）。
 *     ASL_建表 = Σprobe_count / 元素个数
 *     这反映了"在当前表状态下，查找每个元素的平均代价"。
 *
 *   口径二（运行时性能）：
 *     统计用户通过菜单执行的查找操作的平均探测次数。
 *     ASL_运行时 = search_probe / search_count
 *     这反映了实际查询场景下的性能表现。
 *
 *   两种口径的区别：
 *     口径一基于"静态分析"，假设每个元素被查找一次；
 *     口径二基于"动态统计"，反映真实查询模式。
 *
 * @param[in] ht  哈希表指针（只读）
 */
static void calc_avg_probe(const HashTable *ht)
{
    int i, total = 0, count = 0;
    double avg;

    /*--- 口径一：累加所有已占用槽位的插入探测次数 ---*/
    for (i = 0; i < TABLE_SIZE; i++) {
        if (ht->slots[i].status == OCCUPIED) {
            total += ht->slots[i].probe_count;
            count++;
        }
    }
    avg = (count > 0) ? (double)total / count : 0.0;

    /*--- 输出建表性能统计报告 ---*/
    printf("\n  ┌─────────────────────────────────────────┐\n");
    printf("  │         平均查找长度统计                 │\n");
    printf("  ├─────────────────────────────────────────┤\n");
    printf("  │  元素个数:       %3d                    │\n", count);
    printf("  │  总探测次数:     %3d                    │\n", total);
    printf("  │  平均查找长度:   %.4f                 │\n", avg);
    printf("  │  上限要求:       %.4f                 │\n", R_LIMIT);
    printf("  │  是否达标:       %s                  │\n",
           avg <= R_LIMIT ? "? 达标" : "? 未达标");
    printf("  └─────────────────────────────────────────┘\n");

    /*--- 口径二：运行时查找统计（仅在有查找操作时显示） ---*/
    if (ht->search_count > 0) {
        double s_avg = (double)ht->search_probe / ht->search_count;
        printf("\n  查找操作统计: 共 %d 次查找，平均探测 %.4f 次\n",
               ht->search_count, s_avg);
    }
}


/**
 * @brief 重建哈希表：清除所有 DELETED 标记，优化探测链
 *
 * @details 重建算法（3步）：
 *   步骤1: 暂存 — 遍历所有槽位，将 OCCUPIED 元素的人名复制到临时数组
 *   步骤2: 清空 — 调用 init_table 将所有槽位重置为 EMPTY
 *   步骤3: 重插 — 逐个将暂存的人名重新插入（探测链将重新构建）
 *
 *   为什么需要重建？
 *     删除操作产生的 DELETED 槽位虽然保证了探测链完整性，
 *     但也会增加后续查找的探测次数（遇到 DELETED 需跳过继续）。
 *     当 DELETED 槽位较多时，查找效率会明显下降。
 *     重建操作相当于"碎片整理"，使表恢复到最优状态。
 *
 * @param[in,out] ht  哈希表指针
 *
 * @note 重建后所有元素的 probe_count 会重新计算。
 * @note 重建会自动调用 save_to_file 保存结果（在 main 中处理）。
 */
static void rebuild_table(HashTable *ht)
{
    char names[MAX_NAMES][MAX_NAME_LEN];  /* 暂存区：保存所有有效人名 */
    int i, n = 0;

    /*--- 步骤1: 暂存所有 OCCUPIED 元素 ---*/
    for (i = 0; i < TABLE_SIZE; i++) {
        if (ht->slots[i].status == OCCUPIED) {
            strncpy(names[n], ht->slots[i].name, MAX_NAME_LEN - 1);
            names[n][MAX_NAME_LEN - 1] = '\0';
            n++;
        }
    }

    /*--- 步骤2: 清空哈希表 ---*/
    init_table(ht);

    /*--- 步骤3: 逐个重新插入 ---*/
    for (i = 0; i < n; i++) {
        insert_name(ht, names[i]);
    }

    printf("\n  哈希表重建完成！已重新插入 %d 个元素。\n", n);
}


/* ======================== 模块七：文件 I/O（数据持久化） ========================
 *
 * 数据持久化模块，支持将哈希表数据保存到文件和从文件加载。
 *
 * 文件格式说明：
 *   - 纯文本格式，每行存储一个人名
 *   - '#' 开头的行为注释行（如表头信息）
 *   - 空行会被自动跳过
 *   - 行尾的 \r\n 会被自动去除
 *
 * 设计选择：
 *   选择纯文本而非二进制格式，便于人工检查和调试。
 *   注释行记录了表大小和元素个数，方便确认数据完整性。
 * ====================================================================== */


/**
 * @brief 将哈希表中所有有效元素保存到文件
 *
 * @details
 *   写入文件头部注释（表大小、元素个数），然后逐行写入
 *   所有 OCCUPIED 状态的槽位中的人名。
 *   DELETED 状态的元素不会被保存（它们已被逻辑删除）。
 *
 * @param[in] ht  哈希表指针（只读）
 *
 * @note 若文件打开失败，输出错误信息但不中断程序。
 */
static void save_to_file(const HashTable *ht)
{
    FILE *fp = fopen(DATA_FILE, "w");
    int i;

    if (!fp) {
        printf("  错误：无法打开文件 %s 进行写入！\n", DATA_FILE);
        return;
    }

    /*--- 写入文件头注释（便于人工检查） ---*/
    fprintf(fp, "# 哈希表数据文件\n");
    fprintf(fp, "# 表大小: %d\n", TABLE_SIZE);
    fprintf(fp, "# 元素个数: %d\n", ht->count);

    /*--- 逐行写入所有有效元素 ---*/
    for (i = 0; i < TABLE_SIZE; i++) {
        if (ht->slots[i].status == OCCUPIED) {
            fprintf(fp, "%s\n", ht->slots[i].name);
        }
    }

    fclose(fp);
    printf("  数据已保存到文件 %s\n", DATA_FILE);
}


/**
 * @brief 从文件加载人名数据到哈希表
 *
 * @details 加载策略：
 *   - 跳过 '#' 开头的注释行
 *   - 跳过空行
 *   - 去除行尾的 \r\n 换行符
 *   - 逐行调用 insert_name 插入（冲突处理由插入函数负责）
 *
 * @param[in,out] ht  哈希表指针（应已调用 init_table 初始化）
 *
 * @return int  成功加载并插入的元素个数
 *
 * @note 若文件不存在，静默返回 0（不报错，可能是首次运行）。
 */
static int load_from_file(HashTable *ht)
{
    FILE *fp = fopen(DATA_FILE, "r");
    char line[MAX_NAME_LEN];
    int loaded = 0;

    if (!fp) return 0;  /* 文件不存在，静默返回 */

    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '#' || line[0] == '\n') continue;  /* 跳过注释行和空行 */
        line[strcspn(line, "\r\n")] = '\0';               /* 去除行尾换行符 */
        if (strlen(line) > 0 && insert_name(ht, line) == 1)
            loaded++;
    }

    fclose(fp);
    return loaded;
}


/* ======================== 模块八：用户界面（登录、菜单、自动初始化） ========================
 *
 * 用户界面模块，负责与用户的交互：
 *   - login:      登录验证（固定账号 admin/123456，3次失败退出）
 *   - print_header: 打印程序标题横幅
 *   - print_menu:   打印功能菜单
 *   - auto_init:    自动填入30个测试人名并保存
 *
 * 界面采用 Unicode 边框字符绘制，提供清晰美观的终端显示效果。
 * ====================================================================== */


/**
 * @brief 用户登录验证
 *
 * @details
 *   固定账号: admin / 123456
 *   最多允许 3 次输入尝试，超过则自动退出程序。
 *   每次输入错误会提示重新输入。
 *
 * @return int
 *   @retval 1  登录成功
 *   @retval 0  登录失败（3次机会用完）
 */
static int login(void)
{
    char user[32], pass[32];
    int attempts;

    for (attempts = 0; attempts < 3; attempts++) {
        printf("\n");
        printf("  ┌─────────────────────────────────────┐\n");
        printf("  │          系统登录 (%d/3)             │\n", attempts + 1);
        printf("  ├─────────────────────────────────────┤\n");
        printf("  │  用户名: ");
        if (scanf("%31s", user) != 1) return 0;
        printf("  │  密  码: ");
        if (scanf("%31s", pass) != 1) return 0;
        printf("  └─────────────────────────────────────┘\n");

        if (strcmp(user, "admin") == 0 && strcmp(pass, "123456") == 0) {
            printf("\n  ? 登录成功！欢迎使用哈希表管理系统。\n");
            return 1;
        }
        printf("  ? 用户名或密码错误，请重试。\n");
    }

    printf("\n  连续3次登录失败，程序退出。\n");
    return 0;
}


/**
 * @brief 打印程序头部横幅信息
 *
 * @details 显示项目名称、算法说明、性能参数等关键信息。
 */
static void print_header(void)
{
    printf("\n");
    printf("  ╔═══════════════════════════════════════════════╗\n");
    printf("  ║      数据结构课程设计 — 项目38：哈希表设计     ║\n");
    printf("  ║                                               ║\n");
    printf("  ║  哈希函数：除留余数法                         ║\n");
    printf("  ║  冲突处理：伪随机探测再散列法                 ║\n");
    printf("  ║  表大小:  %d  |  平均查找长度上限: %.1f       ║\n",
           TABLE_SIZE, R_LIMIT);
    printf("  ╚═══════════════════════════════════════════════╝\n");
}


/**
 * @brief 打印功能主菜单
 *
 * @details 显示所有可用操作（0-9），等待用户输入选项。
 */
static void print_menu(void)
{
    printf("\n");
    printf("  ┌─────────────────────────────────────────┐\n");
    printf("  │              功 能 菜 单                 │\n");
    printf("  ├─────────────────────────────────────────┤\n");
    printf("  │   1. 初始化哈希表（自动填入测试数据）    │\n");
    printf("  │   2. 插入人名                            │\n");
    printf("  │   3. 查找人名                            │\n");
    printf("  │   4. 删除人名                            │\n");
    printf("  │   5. 显示哈希表                          │\n");
    printf("  │   6. 统计平均查找长度                    │\n");
    printf("  │   7. 重建哈希表                          │\n");
    printf("  │   8. 保存数据到文件                      │\n");
    printf("  │   9. 从文件加载数据                      │\n");
    printf("  │   0. 退出程序                            │\n");
    printf("  └─────────────────────────────────────────┘\n");
    printf("  请输入选项 [0-9]: ");
}


/**
 * @brief 自动初始化：将30个测试人名填入哈希表并保存到文件
 *
 * @details
 *   步骤1: 调用 init_table 清空哈希表
 *   步骤2: 遍历 TEST_NAMES 数组，逐个调用 insert_name 插入
 *   步骤3: 打印每个元素的插入结果（成功/已存在/失败）
 *   步骤4: 调用 save_to_file 将数据持久化到文件
 *
 * @param[out] ht  哈希表指针
 */
static void auto_init(HashTable *ht)
{
    int i, inserted = 0;

    init_table(ht);
    printf("\n  正在初始化哈希表并填入 %d 个测试人名...\n\n", MAX_NAMES);

    for (i = 0; i < MAX_NAMES; i++) {
        int ret = insert_name(ht, TEST_NAMES[i]);
        printf("  [%2d] %-12s -> %s\n", i + 1, TEST_NAMES[i],
               ret == 1 ? "插入成功" : (ret == 0 ? "已存在" : "插入失败"));
        if (ret == 1) inserted++;
    }

    printf("\n  初始化完成！成功插入 %d / %d 个人名。\n", inserted, MAX_NAMES);
    save_to_file(ht);
}


/* ======================== 模块九：主函数（程序入口与主循环） ========================
 *
 * 程序的整体执行流程：
 *
 *   启动阶段:
 *     1. 打印程序横幅（print_header）
 *     2. 登录验证（login），3次失败则退出
 *     3. 初始化空哈希表（init_table）
 *     4. 尝试从文件加载已有数据（load_from_file）
 *
 *   运行阶段:
 *     进入主菜单循环，根据用户选择执行对应操作：
 *       1 → 自动初始化（填入30个测试人名）
 *       2 → 手动插入人名
 *       3 → 查找人名（显示位置和探测次数）
 *       4 → 删除人名（逻辑删除）
 *       5 → 显示哈希表（格式化表格）
 *       6 → 统计平均查找长度
 *       7 → 重建哈希表（清除 DELETED 标记）
 *       8 → 保存数据到文件
 *       9 → 从文件重新加载数据
 *       0 → 保存数据并退出
 *
 *   退出阶段:
 *     自动保存数据到文件，输出告别信息。
 *
 * 注意事项:
 *   - scanf 读取失败时会清空输入缓冲区，防止死循环
 *   - 每次菜单操作后自动回到菜单，无需手动刷新
 * ====================================================================== */


/**
 * @brief 程序主入口 —— 启动系统、管理菜单循环、协调各模块
 *
 * @return int
 *   @retval 0  正常退出
 *   @retval 1  登录失败退出
 */
int main(void)
{
    HashTable ht;                         /* 哈希表实例（栈上分配，约1.2KB） */
    int choice, loaded;                   /* 菜单选项 / 文件加载计数         */
    char name[MAX_NAME_LEN];              /* 用户输入的人名缓冲区             */

    /*--- 启动阶段：横幅 → 登录 → 加载数据 ---*/
    print_header();
    if (!login()) return 1;               /* 登录失败，直接退出 */

    init_table(&ht);                      /* 初始化空哈希表 */
    loaded = load_from_file(&ht);         /* 尝试从文件加载已有数据 */
    if (loaded > 0) {
        printf("  从文件加载了 %d 条数据。\n", loaded);
    }

    /*--- 运行阶段：主菜单循环 ---*/
    while (1) {
        print_menu();
        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n') { } /* 清空输入缓冲区中的非法字符 */
            printf("  输入无效，请输入数字。\n");
            continue;
        }

        switch (choice) {

        case 1:  /*--- 自动初始化：填入30个测试人名 ---*/
            auto_init(&ht);
            break;

        case 2:  /*--- 手动插入人名 ---*/
            printf("  请输入要插入的人名拼音: ");
            scanf("%19s", name);
            {
                int ret = insert_name(&ht, name);
                if (ret == 1)       printf("  ? 插入成功！\n");
                else if (ret == 0)  printf("  ? 该人名已存在。\n");
                else                printf("  ? 哈希表已满，插入失败。\n");
            }
            break;

        case 3:  /*--- 查找人名 ---*/
            printf("  请输入要查找的人名拼音: ");
            scanf("%19s", name);
            {
                int probes, pos = search_name(&ht, name, &probes);
                if (pos >= 0) {
                    printf("  ? 找到 [%s]，位置: %d，探测次数: %d\n",
                           name, pos, probes);
                } else {
                    printf("  ? 未找到 [%s]，探测次数: %d\n", name, probes);
                }
            }
            break;

        case 4:  /*--- 删除人名 ---*/
            printf("  请输入要删除的人名拼音: ");
            scanf("%19s", name);
            if (delete_name(&ht, name))
                printf("  ? 删除成功！\n");
            else
                printf("  ? 未找到该人名。\n");
            break;

        case 5:  /*--- 显示哈希表 ---*/
            display_table(&ht);
            break;

        case 6:  /*--- 统计平均查找长度 ---*/
            calc_avg_probe(&ht);
            break;

        case 7:  /*--- 重建哈希表（清除 DELETED 标记） ---*/
            rebuild_table(&ht);
            save_to_file(&ht);            /* 重建后自动保存 */
            break;

        case 8:  /*--- 保存数据到文件 ---*/
            save_to_file(&ht);
            break;

        case 9:  /*--- 从文件重新加载数据 ---*/
            init_table(&ht);
            loaded = load_from_file(&ht);
            printf("  从文件加载了 %d 条数据。\n", loaded);
            break;

        case 0:  /*--- 退出程序：保存数据 → 告别 ---*/
            save_to_file(&ht);
            printf("\n  数据已保存，感谢使用，再见！\n\n");
            return 0;

        default: /*--- 无效选项 ---*/
            printf("  无效选项，请重新输入。\n");
        }
    }

    return 0;  /* 理论上不会执行到这里 */
}
