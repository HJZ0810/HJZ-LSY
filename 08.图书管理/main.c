/**
 * ╔══════════════════════════════════════════════════════════════════════════════╗
 * ║                                                                            ║
 * ║   ██████╗  ██████╗  ██████╗ ██╗  ██╗    ███╗   ███╗ ██████╗ ███╗   ██╗   ║
 * ║  ██╔════╝ ██╔═══██╗██╔═══██╗██║ ██╔╝    ████╗ ████║██╔═══██╗████╗  ██║   ║
 * ║  ██║      ██║   ██║██║   ██║█████╔╝     ██╔████╔██║██║   ██║██╔██╗ ██║   ║
 * ║  ██║      ██║   ██║██║   ██║██╔═██╗     ██║╚██╔╝██║██║   ██║██║╚██╗██║   ║
 * ║  ╚██████╗ ╚██████╔╝╚██████╔╝██║  ██╗    ██║ ╚═╝ ██║╚██████╔╝██║ ╚████║   ║
 * ║   ╚═════╝  ╚═════╝  ╚═════╝ ╚═╝  ╚═╝    ╚═╝     ╚═╝ ╚═════╝ ╚═╝  ╚═══╝   ║
 * ║                                                                            ║
 * ╠══════════════════════════════════════════════════════════════════════════════╣
 * ║  项目名称：图书管理系统 (Library Management System)                         ║
 * ║  文件名称：main.c                                                          ║
 * ║  编程语言：C (C99)                                                         ║
 * ║  编译标准：gcc -std=c99 -Wall -Wextra                                      ║
 * ╠══════════════════════════════════════════════════════════════════════════════╣
 * ║                                                                            ║
 * ║  【学生信息】                                                               ║
 * ║    学生姓名：惠俊卓                                                         ║
 * ║    学号：424123888888                                                   ║
 * ║    班级：华信竞赛队A部║
 * ║    审核：HuiJunzhuo║
 * ║    学年学期：2025-2026学年第二学期算法复习║
 * ║                                                                            ║
 * ╠══════════════════════════════════════════════════════════════════════════════╣
 * ║                                                                            ║
 * ║  【功能概述】                                                               ║
 * ║    本系统实现了图书馆核心业务流程的数字化管理，具体包括：                     ║
 * ║                                                                            ║
 * ║    1. 采编入库 —— 新书信息登记入库，或为已有图书增加库存量                   ║
 * ║    2. 清除库存 —— 从系统中注销指定图书（含确认机制防误删）                   ║
 * ║    3. 借阅管理 —— 库存充足时办理借阅手续，登记借阅者及归还期限               ║
 * ║    4. 归还管理 —— 注销借阅记录，恢复图书库存                                ║
 * ║    5. 查询检索 —— 支持全部列表、按类别、按编号三种查询方式                   ║
 * ║    6. 数据持久化 —— 图书及借阅数据以文本文件格式自动存储与加载               ║
 * ║    7. 菜单驱动 —— 基于终端的交互式菜单界面                                  ║
 * ║                                                                            ║
 * ╠══════════════════════════════════════════════════════════════════════════════╣
 * ║                                                                            ║
 * ║  【数据结构设计】                                                           ║
 * ║                                                                            ║
 * ║    本系统采用"链表 + 链表"的两级嵌套链表结构来组织数据：                     ║
 * ║                                                                            ║
 * ║    ┌──────────┐    ┌──────────┐    ┌──────────┐                            ║
 * ║    │  Book 1  │───?7?4│  Book 2  │───?7?4│  Book 3  │───?7?4 NULL                   ║
 * ║    │  (head)  │    │          │    │          │                            ║
 * ║    └────┬─────┘    └────┬─────┘    └────┬─────┘                            ║
 * ║         │               │               │                                  ║
 * ║         ▼               ▼               ▼                                  ║
 * ║    ┌──────────┐    ┌──────────┐         NULL                               ║
 * ║    │BorrowRec1│    │BorrowRec1│                                              ║
 * ║    └────┬─────┘    └────┬─────┘                                             ║
 * ║         ▼               ▼                                                   ║
 * ║    ┌──────────┐         NULL                                                ║
 * ║    │BorrowRec2│                                                             ║
 * ║    └────┬─────┘                                                             ║
 * ║         ▼                                                                   ║
 * ║        NULL                                                                 ║
 * ║                                                                            ║
 * ║    ?6?1 Book（图书节点）：存储单本图书的元信息（书号、书名、著者、类别、         ║
 * ║      库存量），并通过 borrow_list 指针挂载该书的所有借阅记录。              ║
 * ║      所有图书节点通过 next 指针串联成一条单向链表，由全局头指针              ║
 * ║      g_head 管理。                                                         ║
 * ║                                                                            ║
 * ║    ?6?1 BorrowRecord（借阅记录节点）：存储单次借阅的借阅者证号和归还期限。      ║
 * ║      同一本书的所有借阅记录通过 next 指针串联成一条单向链表。               ║
 * ║                                                                            ║
 * ║    设计优势：                                                               ║
 * ║      - 链表结构天然支持动态增删，无需预分配固定大小的数组                    ║
 * ║      - 两级链表将图书管理与借阅管理解耦，逻辑清晰                           ║
 * ║      - 尾部插入保持数据的录入顺序，便于人工核对                             ║
 * ║                                                                            ║
 * ╠══════════════════════════════════════════════════════════════════════════════╣
 * ║                                                                            ║
 * ║  【文件存储格式】                                                           ║
 * ║    数据以纯文本形式存储于 library.dat，使用制表符(\t)分隔字段。             ║
 * ║    选择制表符而非空格作为分隔符，是因为书名和著者字段可能包含空格，          ║
 * ║    使用空格作为分隔符会导致解析歧义。                                       ║
 * ║                                                                            ║
 * ║    格式结构：                                                               ║
 * ║      第1行：图书总数 N                                                      ║
 * ║      随后 N 组数据，每组包含：                                              ║
 * ║        行1：书号\t书名\t著者\t库存量\t类别\t借阅记录数 M                     ║
 * ║        行2~M+1：图书证号\t归还期限                                          ║
 * ║                                                                            ║
 * ╚══════════════════════════════════════════════════════════════════════════════╝
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ======================== 常量与宏定义 ======================== */

/*
 * 以下宏定义了系统中各字段的最大长度（含 '\0' 终止符）。
 * 采用宏而非变量的原因：
 *   1. 编译期常量，零运行时开销
 *   2. 可用于数组声明和 fscanf 的宽度限定符
 *   3. 集中管理，修改一处即可全局生效
 *
 * 长度选择依据：
 *   MAX_ID_LEN(32)    —— 兼容 ISBN-13 及自定义编号格式
 *   MAX_TITLE_LEN(64) —— 覆盖绝大多数中英文书名
 *   MAX_AUTHOR_LEN(32)—— 典型作者姓名长度
 *   MAX_TYPE_LEN(16)  —— 如"计算机"、"数学"等短类别名
 *   MAX_CARD_LEN(20)  —— 学号或图书证号长度
 *   MAX_DATE_LEN(12)  —— "YYYY-MM-DD" 格式需 11 字节，留 1 字节冗余
 */
#define MAX_ID_LEN      32      /* 书号最大长度（含终止符） */
#define MAX_TITLE_LEN   64      /* 书名最大长度（含终止符） */
#define MAX_AUTHOR_LEN  32      /* 著者最大长度（含终止符） */
#define MAX_TYPE_LEN    16      /* 类别最大长度（含终止符） */
#define MAX_CARD_LEN    20      /* 图书证号最大长度（含终止符） */
#define MAX_DATE_LEN    12      /* 日期字符串最大长度，格式 YYYY-MM-DD */
#define DATA_FILE       "library.dat"   /* 数据持久化文件名 */

/* ======================== 数据结构定义 ======================== */

/**
 * struct BorrowRecord —— 借阅记录节点
 *
 * 记录某一本图书的一次借阅行为。同一本书的所有借阅记录
 * 通过 next 指针串联成单向链表，挂在对应 Book 节点的
 * borrow_list 指针下。
 *
 * 字段说明：
 *   card_id  —— 借阅者的图书证号，用于唯一标识借阅人
 *   due_date —— 归还期限，格式为 "YYYY-MM-DD"
 *   next     —— 指向同一本书的下一条借阅记录，链表末尾为 NULL
 */
typedef struct BorrowRecord {
    char card_id[MAX_CARD_LEN];     /* 借阅者图书证号 */
    char due_date[MAX_DATE_LEN];    /* 归还期限 (YYYY-MM-DD) */
    struct BorrowRecord *next;      /* 指向下一条借阅记录 */
} BorrowRecord;

/**
 * struct Book —— 图书节点
 *
 * 存储一本图书的完整信息。所有图书节点通过 next 指针
 * 串联成单向链表，由全局头指针 g_head 管理。
 *
 * 字段说明：
 *   id           —— 书号，系统内唯一标识（如 ISBN）
 *   title        —— 书名
 *   author       —— 著者
 *   stock        —— 当前可借库存量（>= 0）
 *   type         —— 图书类别（如"计算机"、"数学"）
 *   borrow_list  —— 该书当前所有借阅记录的链表头指针
 *   next         —— 指向下一本图书节点，链表末尾为 NULL
 */
typedef struct Book {
    char id[MAX_ID_LEN];            /* 书号（唯一标识） */
    char title[MAX_TITLE_LEN];      /* 书名 */
    char author[MAX_AUTHOR_LEN];    /* 著者 */
    int  stock;                     /* 当前库存量（>= 0） */
    char type[MAX_TYPE_LEN];        /* 类别 */
    BorrowRecord *borrow_list;      /* 借阅记录链表头指针 */
    struct Book *next;              /* 指向下一本图书 */
} Book;

/* ======================== 全局状态 ======================== */

/*
 * 图书链表的全局头指针。
 *
 * 设计决策：使用全局变量而非传递参数，原因是本系统为单文件
 * 实现，所有功能函数都需要访问图书链表。使用全局变量简化了
 * 函数签名，避免了在每个函数中重复传递 head 指针。
 *
 * 注意：程序退出前必须调用 free_all_books() 释放所有节点，
 * 防止内存泄漏。
 */
static Book *g_head = NULL;         /* 图书链表头指针 */

/* ======================== 工具函数 ======================== */

/*
 * 输入缓冲区清理函数。
 *
 * 背景：scanf 在读取数值后，缓冲区中会残留换行符('\n')，
 * 如果不清理，后续的 fgets/read_line 会读到空行。
 * 本函数通过逐字符读取并丢弃的方式，清空缓冲区直到
 * 遇到换行符或 EOF。
 *
 * 调用时机：每次 scanf 读取完成后都应调用此函数。
 */
static void clear_input_buffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

/*
 * 安全的行读取函数。
 *
 * 使用 fgets 替代危险的 gets 函数，避免缓冲区溢出漏洞。
 * fgets 会将换行符保留在字符串末尾，本函数会自动去除。
 *
 * 处理逻辑：
 *   1. 正常情况：输入长度 < size，末尾有 '\n'，将其替换为 '\0'
 *   2. 超长输入：输入长度 >= size，缓冲区满但无 '\n'，
 *      需要调用 clear_input_buffer() 清除残余字符
 *
 * @param buf   目标缓冲区
 * @param size  缓冲区大小（含 '\0' 空间），典型值为 MAX_XXX_LEN
 */
static void read_line(char *buf, int size)
{
    if (fgets(buf, size, stdin) != NULL) {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';        /* 正常情况：去除末尾换行 */
        } else {
            clear_input_buffer();       /* 超长输入：清除残余字符 */
        }
    }
}

/*
 * 按书号精确查找图书节点。
 *
 * 算法：线性遍历链表，逐一比较书号字段。
 * 时间复杂度：O(n)，n 为图书总数。
 * 空间复杂度：O(1)，仅使用一个临时指针。
 *
 * 为什么不使用哈希表或二叉搜索树？
 *   - 课程设计规模较小（通常 < 100 本），线性查找完全够用
 *   - 链表结构简单，代码可读性好，适合教学场景
 *   - 如需优化可替换为哈希表，接口不变
 *
 * @param id  要查找的书号字符串
 * @return    找到返回 Book* 节点指针，未找到返回 NULL
 */
static Book *find_book_by_id(const char *id)
{
    Book *p = g_head;
    while (p != NULL) {
        if (strcmp(p->id, id) == 0) {
            return p;
        }
        p = p->next;
    }
    return NULL;
}

/*
 * 释放某本图书的全部借阅记录链表。
 *
 * 遍历借阅链表，逐个 free 节点。释放完毕后将
 * book->borrow_list 置为 NULL，避免悬空指针（dangling pointer）。
 *
 * 注意：此函数仅释放借阅记录节点，不释放图书节点本身。
 *
 * @param book  目标图书节点指针（不能为 NULL）
 */
static void free_borrow_list(Book *book)
{
    BorrowRecord *cur = book->borrow_list;
    while (cur != NULL) {
        BorrowRecord *tmp = cur;
        cur = cur->next;
        free(tmp);
    }
    book->borrow_list = NULL;
}

/*
 * 释放整个图书链表及所有嵌套的借阅记录。
 *
 * 释放顺序（自前向后）：
 *   1. 保存当前节点的 next 指针
 *   2. 释放当前节点的借阅记录链表
 *   3. 释放当前图书节点
 *   4. 移动到下一个节点
 *
 * 释放完毕后将全局头指针 g_head 置为 NULL。
 * 典型调用场景：程序退出、加载新数据前清空旧数据。
 */
static void free_all_books(void)
{
    Book *cur = g_head;
    while (cur != NULL) {
        Book *tmp = cur;
        cur = cur->next;
        free_borrow_list(tmp);
        free(tmp);
    }
    g_head = NULL;
}

/* ======================== 数据持久化模块 ======================== */

/*
 * 【模块说明】
 *
 * 本模块负责图书数据的文件读写，实现数据持久化。
 *
 * 文件格式选择纯文本而非二进制的原因：
 *   1. 可读性强，便于人工检查和调试
 *   2. 跨平台兼容，不受字节序影响
 *   3. 便于版本升级时的格式迁移
 *
 * 分隔符选择制表符('\t')而非空格的原因：
 *   书名和著者字段可能包含空格（如 "Stuart Russell"），
 *   使用空格作为分隔符会导致 sscanf/fscanf 解析错误。
 *   制表符在正常文本中极少出现，是更安全的分隔符选择。
 *
 * 文件结构：
 *   第1行：图书总数 N
 *   然后 N 组数据块，每块结构如下：
 *     行1：书号\t书名\t著者\t库存量\t类别\t借阅记录数 M
 *     行2~M+1：图书证号\t归还期限
 */

/**
 * save_to_file —— 将全部图书数据保存到文件
 *
 * 遍历图书链表，依次写入每本书的基本信息和借阅记录。
 * 使用 fprintf 格式化输出，制表符分隔字段。
 *
 * 注意事项：
 *   - 每次写入操作都会覆盖整个文件（"w" 模式）
 *   - 采用先统计总数再逐条写入的方式，确保文件头部的总数准确
 *   - 若文件打开失败，打印错误信息后静默返回（不崩溃）
 */
static void save_to_file(void)
{
    FILE *fp = fopen(DATA_FILE, "w");
    if (fp == NULL) {
        printf("  [错误] 无法打开文件 %s 进行写入！\n", DATA_FILE);
        return;
    }

    /*--- 第一遍遍历：统计图书总数，写入文件首行 ---*/
    int count = 0;
    Book *p = g_head;
    while (p != NULL) {
        count++;
        p = p->next;
    }
    fprintf(fp, "%d\n", count);

    /*--- 第二遍遍历：逐本写入图书信息 ---*/
    p = g_head;
    while (p != NULL) {

        /* 统计该书当前的借阅记录数量 */
        int borrow_count = 0;
        BorrowRecord *br = p->borrow_list;
        while (br != NULL) {
            borrow_count++;
            br = br->next;
        }

        /* 写入图书基本信息行：书号\t书名\t著者\t库存量\t类别\t借阅记录数 */
        fprintf(fp, "%s\t%s\t%s\t%d\t%s\t%d\n",
                p->id, p->title, p->author,
                p->stock, p->type, borrow_count);

        /* 写入该书的每条借阅记录 */
        br = p->borrow_list;
        while (br != NULL) {
            fprintf(fp, "%s\t%s\n", br->card_id, br->due_date);
            br = br->next;
        }

        p = p->next;
    }

    fclose(fp);
}

/**
 * load_from_file —— 从文件加载图书数据到内存
 *
 * 程序启动时调用，从 library.dat 读取全部图书和借阅记录，
 * 重建内存中的链表结构。
 *
 * 安全策略（防御性编程）：
 *   1. 文件不存在时静默返回（视为首次运行，非错误）
 *   2. 检查 fscanf 返回值，防止格式错误导致数据损坏
 *   3. 检查 calloc 返回值，内存不足时中断加载
 *   4. 加载前先调用 free_all_books() 清空旧数据，防止内存泄漏
 *   5. 使用 %31[^\t] 等宽度限定符，防止缓冲区溢出
 *
 * 节点插入策略：始终插入到链表尾部，保持数据的录入顺序。
 * （虽然头部插入 O(1) 更高效，但尾部插入保持了原始顺序，便于核对）
 */
static void load_from_file(void)
{
    FILE *fp = fopen(DATA_FILE, "r");
    if (fp == NULL) {
        /* 文件不存在 → 首次运行，静默返回 */
        return;
    }

    /*--- 读取图书总数 ---*/
    int count = 0;
    if (fscanf(fp, "%d\n", &count) != 1 || count < 0) {
        fclose(fp);
        return;
    }

    /*--- 清空旧数据，防止重复加载导致内存泄漏 ---*/
    free_all_books();

    /*--- 逐本读取图书信息 ---*/
    for (int i = 0; i < count; i++) {

        /* 分配图书节点（calloc 自动将所有字段置零） */
        Book *new_book = (Book *)calloc(1, sizeof(Book));
        if (new_book == NULL) {
            printf("  [错误] 内存分配失败，已加载 %d/%d 本图书。\n", i, count);
            break;
        }

        /* 读取图书基本信息行
         * %31[^\t] —— 读取直到制表符，最多 31 字节（留 1 字节给 '\0'）
         * \t       —— 匹配并跳过制表符分隔符
         * %d       —— 读取库存量（整数）
         */
        int borrow_count = 0;
        if (fscanf(fp, "%31[^\t]\t%63[^\t]\t%31[^\t]\t%d\t%15[^\t]\t%d\n",
                   new_book->id, new_book->title, new_book->author,
                   &new_book->stock, new_book->type, &borrow_count) != 6) {
            printf("  [错误] 第 %d 本图书数据格式错误，跳过。\n", i + 1);
            free(new_book);
            break;
        }

        /* 将新节点插入到链表尾部 */
        new_book->next = NULL;
        new_book->borrow_list = NULL;
        if (g_head == NULL) {
            g_head = new_book;
        } else {
            Book *tail = g_head;
            while (tail->next != NULL) {
                tail = tail->next;
            }
            tail->next = new_book;
        }

        /*--- 读取该书的借阅记录 ---*/
        for (int j = 0; j < borrow_count; j++) {
            BorrowRecord *rec = (BorrowRecord *)calloc(1, sizeof(BorrowRecord));
            if (rec == NULL) {
                printf("  [错误] 借阅记录内存分配失败！\n");
                break;
            }

            if (fscanf(fp, "%19[^\t]\t%11[^\t]\n",
                       rec->card_id, rec->due_date) != 2) {
                printf("  [错误] 借阅记录格式错误，跳过。\n");
                free(rec);
                break;
            }
            rec->next = NULL;

            /* 插入到该书的借阅链表尾部 */
            if (new_book->borrow_list == NULL) {
                new_book->borrow_list = rec;
            } else {
                BorrowRecord *bt = new_book->borrow_list;
                while (bt->next != NULL) {
                    bt = bt->next;
                }
                bt->next = rec;
            }
        }
    }

    fclose(fp);
    printf("  [提示] 已从文件加载图书数据。\n");
}

/* ======================== 业务功能模块 ======================== */

/**
 * add_book —— 采编入库功能
 *
 * 支持两种入库场景：
 *   A. 图书已存在：仅增加库存量（无需重复录入基本信息）
 *   B. 图书不存在：录入完整信息，创建新节点
 *
 * 交互流程：
 *   1. 提示输入书号
 *   2. 调用 find_book_by_id 查找是否已存在
 *   3. 场景 A：提示当前库存 → 输入增量 → 更新 stock
 *   4. 场景 B：依次输入书名、著者、类别、库存量
 *              → 创建 Book 节点 → 插入链表尾部
 *   5. 调用 save_to_file() 持久化
 *
 * 输入校验：
 *   - 库存量必须为非负整数
 *   - 使用 strncpy + 手动补 '\0' 防止缓冲区溢出
 */
static void add_book(void)
{
    char id[MAX_ID_LEN];
    printf("\n  ── 采编入库 ──\n");
    printf("  请输入书号：");
    read_line(id, MAX_ID_LEN);

    /*--- 检查书号是否已存在 ---*/
    Book *existing = find_book_by_id(id);
    if (existing != NULL) {
        /* 场景 A：图书已存在，仅增加库存 */
        int qty;
        printf("  [提示] 书号 [%s] 已存在，当前库存：%d\n", id, existing->stock);
        printf("  请输入增加数量：");
        if (scanf("%d", &qty) != 1 || qty < 0) {
            if (feof(stdin)) return;
            printf("  [错误] 输入无效！\n");
            clear_input_buffer();
            return;
        }
        clear_input_buffer();
        existing->stock += qty;
        printf("  [成功] 库存已更新，当前库存：%d\n", existing->stock);
        save_to_file();
        return;
    }

    /*--- 场景 B：新书登记 ---*/
    Book *new_book = (Book *)calloc(1, sizeof(Book));
    if (new_book == NULL) {
        printf("  [错误] 内存分配失败！\n");
        return;
    }

    /* 将已输入的书号复制到新节点 */
    strncpy(new_book->id, id, MAX_ID_LEN - 1);
    new_book->id[MAX_ID_LEN - 1] = '\0';

    /* 依次录入其余字段 */
    printf("  请输入书名：");
    read_line(new_book->title, MAX_TITLE_LEN);

    printf("  请输入著者：");
    read_line(new_book->author, MAX_AUTHOR_LEN);

    printf("  请输入类别：");
    read_line(new_book->type, MAX_TYPE_LEN);

    printf("  请输入库存量：");
    if (scanf("%d", &new_book->stock) != 1 || new_book->stock < 0) {
        if (feof(stdin)) { free(new_book); return; }
        printf("  [错误] 输入无效！\n");
        clear_input_buffer();
        free(new_book);
        return;
    }
    clear_input_buffer();

    new_book->borrow_list = NULL;
    new_book->next = NULL;

    /* 插入到链表尾部（保持录入顺序） */
    if (g_head == NULL) {
        g_head = new_book;
    } else {
        Book *tail = g_head;
        while (tail->next != NULL) {
            tail = tail->next;
        }
        tail->next = new_book;
    }

    printf("  [成功] 新书 [%s] 已登记入库，库存：%d\n", new_book->title, new_book->stock);
    save_to_file();
}

/**
 * remove_book —— 清除库存功能（注销图书）
 *
 * 从系统中永久删除指定图书及其所有借阅记录。
 * 为防止误操作，删除前会显示图书详情并要求用户确认。
 *
 * 交互流程：
 *   1. 输入书号，查找图书节点
 *   2. 显示图书摘要信息，要求确认 (y/n)
 *   3. 若确认：从链表中摘除节点 → 释放借阅记录 → 释放图书节点
 *   4. 持久化保存
 *
 * 链表删除算法（经典双指针法）：
 *   使用 prev 和 cur 两个指针同步遍历：
 *   - cur 指向当前节点，prev 指向前驱节点
 *   - 找到目标后，prev->next = cur->next 完成摘除
 *   - 特殊情况：目标为头节点时，直接 g_head = cur->next
 */
static void remove_book(void)
{
    char id[MAX_ID_LEN];
    printf("\n  ── 清除库存 ──\n");
    printf("  请输入要注销的书号：");
    read_line(id, MAX_ID_LEN);

    /*--- 双指针遍历查找目标节点 ---*/
    Book *prev = NULL;
    Book *cur = g_head;
    while (cur != NULL) {
        if (strcmp(cur->id, id) == 0) {
            break;
        }
        prev = cur;
        cur = cur->next;
    }

    if (cur == NULL) {
        printf("  [错误] 未找到书号为 [%s] 的图书！\n", id);
        return;
    }

    /*--- 确认删除（防误删机制） ---*/
    printf("  即将注销图书：[%s] %s（著者：%s，库存：%d）\n",
           cur->id, cur->title, cur->author, cur->stock);
    printf("  确认注销？(y/n)：");
    char confirm[4];
    read_line(confirm, 4);
    if (confirm[0] != 'y' && confirm[0] != 'Y') {
        printf("  [提示] 已取消。\n");
        return;
    }

    /*--- 从链表中摘除节点 ---*/
    if (prev == NULL) {
        /* 目标是头节点，更新全局头指针 */
        g_head = cur->next;
    } else {
        /* 目标是中间或尾部节点，前驱节点跳过当前节点 */
        prev->next = cur->next;
    }

    /* 释放该节点的所有内存 */
    free_borrow_list(cur);
    free(cur);

    printf("  [成功] 图书已注销。\n");
    save_to_file();
}

/**
 * borrow_book —— 借阅图书功能
 *
 * 业务规则：
 *   - 只有库存 > 0 时才允许借阅
 *   - 每次借阅创建一条 BorrowRecord，库存减 1
 *   - 借阅记录插入到该书的借阅链表尾部
 *
 * 交互流程：
 *   1. 输入书号，查找图书
 *   2. 校验库存是否充足
 *   3. 输入借阅者图书证号和归还期限
 *   4. 创建借阅记录节点，挂载到图书节点下
 *   5. 库存量递减，持久化保存
 *
 * 库存与借阅记录的一致性保证：
 *   库存变化和记录创建在同一函数内完成，且完成后立即保存，
 *   确保数据不会因程序异常退出而产生不一致。
 */
static void borrow_book(void)
{
    char id[MAX_ID_LEN];
    printf("\n  ── 借阅图书 ──\n");
    printf("  请输入书号：");
    read_line(id, MAX_ID_LEN);

    /*--- 查找目标图书 ---*/
    Book *book = find_book_by_id(id);
    if (book == NULL) {
        printf("  [错误] 未找到书号为 [%s] 的图书！\n", id);
        return;
    }

    /*--- 库存校验 ---*/
    if (book->stock <= 0) {
        printf("  [错误] 图书 [%s] 当前无库存，无法借阅！\n", book->title);
        return;
    }

    /*--- 采集借阅信息 ---*/
    char card_id[MAX_CARD_LEN];
    char due_date[MAX_DATE_LEN];

    printf("  当前库存：%d\n", book->stock);
    printf("  请输入借阅者图书证号：");
    read_line(card_id, MAX_CARD_LEN);

    printf("  请输入归还期限 (YYYY-MM-DD)：");
    read_line(due_date, MAX_DATE_LEN);

    /*--- 创建借阅记录节点 ---*/
    BorrowRecord *rec = (BorrowRecord *)calloc(1, sizeof(BorrowRecord));
    if (rec == NULL) {
        printf("  [错误] 内存分配失败！\n");
        return;
    }
    strncpy(rec->card_id, card_id, MAX_CARD_LEN - 1);
    rec->card_id[MAX_CARD_LEN - 1] = '\0';
    strncpy(rec->due_date, due_date, MAX_DATE_LEN - 1);
    rec->due_date[MAX_DATE_LEN - 1] = '\0';
    rec->next = NULL;

    /*--- 将记录插入到该书的借阅链表尾部 ---*/
    if (book->borrow_list == NULL) {
        book->borrow_list = rec;
    } else {
        BorrowRecord *tail = book->borrow_list;
        while (tail->next != NULL) {
            tail = tail->next;
        }
        tail->next = rec;
    }

    /*--- 更新库存并持久化 ---*/
    book->stock--;

    printf("  [成功] 图书 [%s] 已借出给 %s，剩余库存：%d\n",
           book->title, card_id, book->stock);
    save_to_file();
}

/**
 * return_book —— 归还图书功能
 *
 * 业务流程：
 *   1. 输入书号，查找图书
 *   2. 展示该书当前所有借阅者的列表（带序号）
 *   3. 用户选择要归还的序号
 *   4. 删除对应借阅记录，库存量加 1
 *   5. 持久化保存
 *
 * 借阅记录删除算法：
 *   与 remove_book 中的链表删除类似，使用双指针定位。
 *   不同之处在于这里通过序号（而非键值）定位目标节点，
 *   需要先遍历到指定位置再执行删除。
 */
static void return_book(void)
{
    char id[MAX_ID_LEN];
    printf("\n  ── 归还图书 ──\n");
    printf("  请输入书号：");
    read_line(id, MAX_ID_LEN);

    /*--- 查找目标图书 ---*/
    Book *book = find_book_by_id(id);
    if (book == NULL) {
        printf("  [错误] 未找到书号为 [%s] 的图书！\n", id);
        return;
    }

    /*--- 检查是否有借阅记录 ---*/
    if (book->borrow_list == NULL) {
        printf("  [提示] 图书 [%s] 当前无借阅记录。\n", book->title);
        return;
    }

    /*--- 展示借阅者列表 ---*/
    printf("  当前借阅者列表：\n");
    printf("  %-4s %-20s %-14s\n", "序号", "图书证号", "归还期限");
    printf("  ─────────────────────────────────────────\n");

    int idx = 0;
    BorrowRecord *br = book->borrow_list;
    while (br != NULL) {
        idx++;
        printf("  %-4d %-20s %-14s\n", idx, br->card_id, br->due_date);
        br = br->next;
    }

    /*--- 用户选择归还者 ---*/
    int choice;
    printf("  请输入要归还的序号：");
    if (scanf("%d", &choice) != 1 || choice < 1 || choice > idx) {
        if (feof(stdin)) return;
        printf("  [错误] 输入无效！\n");
        clear_input_buffer();
        return;
    }
    clear_input_buffer();

    /*--- 定位并删除对应借阅记录（双指针法） ---*/
    BorrowRecord *prev = NULL;
    BorrowRecord *cur = book->borrow_list;
    for (int i = 1; i < choice; i++) {
        prev = cur;
        cur = cur->next;
    }

    printf("  [成功] 图书证号 [%s] 已归还 [%s]。\n", cur->card_id, book->title);

    /* 摘除节点 */
    if (prev == NULL) {
        book->borrow_list = cur->next;
    } else {
        prev->next = cur->next;
    }
    free(cur);

    /*--- 恢复库存并持久化 ---*/
    book->stock++;
    printf("  [成功] 当前库存已更新为：%d\n", book->stock);
    save_to_file();
}

/* ======================== 查询与展示模块 ======================== */

/**
 * print_book_detail —— 打印单本图书的详细信息
 *
 * 使用 Unicode 框线字符（┌│└）绘制美观的信息展示框。
 * 若该书有借阅记录，则逐条列出借阅者证号和归还期限。
 *
 * @param book  图书节点指针（不能为 NULL）
 */
static void print_book_detail(const Book *book)
{
    printf("  ┌─────────────────────────────────────────────────\n");
    printf("  │ 书号：%s\n", book->id);
    printf("  │ 书名：%s\n", book->title);
    printf("  │ 著者：%s\n", book->author);
    printf("  │ 类别：%s\n", book->type);
    printf("  │ 库存：%d\n", book->stock);

    if (book->borrow_list != NULL) {
        printf("  │ 借阅记录：\n");
        BorrowRecord *br = book->borrow_list;
        while (br != NULL) {
            printf("  │   - 证号：%s，归还期限：%s\n", br->card_id, br->due_date);
            br = br->next;
        }
    } else {
        printf("  │ 借阅记录：无\n");
    }
    printf("  └─────────────────────────────────────────────────\n");
}

/**
 * list_all_books —— 以表格形式列出所有图书
 *
 * 使用 printf 的 %-Ns 格式实现左对齐的等宽列，
 * 确保表格在不同长度的数据下保持对齐。
 * 链表为空时给出友好提示而非空表头。
 */
static void list_all_books(void)
{
    printf("\n  ── 全部图书列表 ──\n");

    if (g_head == NULL) {
        printf("  [提示] 当前无图书数据。\n");
        return;
    }

    /* 表头 */
    printf("  %-12s %-20s %-12s %-8s %-10s\n",
           "书号", "书名", "著者", "库存", "类别");
    printf("  ──────────────────────────────────────────────────────────────\n");

    /* 表体 */
    Book *p = g_head;
    int total = 0;
    while (p != NULL) {
        printf("  %-12s %-20s %-12s %-8d %-10s\n",
               p->id, p->title, p->author, p->stock, p->type);
        total++;
        p = p->next;
    }

    /* 表尾 */
    printf("  ──────────────────────────────────────────────────────────────\n");
    printf("  共计 %d 种图书\n", total);
}

/**
 * query_by_type —— 按类别查询图书
 *
 * 遍历整个链表，逐一比较类别字段（精确匹配）。
 * 匹配的图书调用 print_book_detail 显示详情。
 * 最后统计并显示匹配数量。
 *
 * 注意：此处使用 strcmp 进行精确匹配。
 * 若需模糊搜索（如包含"计算"匹配"计算机"），可改用 strstr。
 */
static void query_by_type(void)
{
    char type[MAX_TYPE_LEN];
    printf("\n  ── 按类别查询 ──\n");
    printf("  请输入类别：");
    read_line(type, MAX_TYPE_LEN);

    Book *p = g_head;
    int found = 0;
    while (p != NULL) {
        if (strcmp(p->type, type) == 0) {
            print_book_detail(p);
            found++;
        }
        p = p->next;
    }

    if (found == 0) {
        printf("  [提示] 未找到类别为 [%s] 的图书。\n", type);
    } else {
        printf("  共找到 %d 本类别为 [%s] 的图书。\n", found, type);
    }
}

/**
 * query_by_id —— 按编号查询图书（精确匹配）
 *
 * 复用 find_book_by_id 进行查找，找到后调用 print_book_detail 显示详情。
 * 时间复杂度：O(n)。
 */
static void query_by_id(void)
{
    char id[MAX_ID_LEN];
    printf("\n  ── 按编号查询 ──\n");
    printf("  请输入书号：");
    read_line(id, MAX_ID_LEN);

    Book *book = find_book_by_id(id);
    if (book == NULL) {
        printf("  [错误] 未找到书号为 [%s] 的图书！\n", id);
    } else {
        print_book_detail(book);
    }
}

/**
 * query_menu —— 查询子菜单
 *
 * 提供三种查询方式的子菜单循环入口。
 * 使用无限循环 + break/return 控制菜单退出，
 * 这是 C 语言菜单驱动程序的标准模式。
 *
 * 子菜单选项：
 *   1 —— 显示全部图书（表格视图）
 *   2 —— 按类别筛选查询
 *   3 —— 按书号精确查询
 *   0 —— 返回上级菜单
 */
static void query_menu(void)
{
    int choice;
    while (1) {
        printf("\n  ╔══════════════════════════════════╗\n");
        printf("  ║        查询图书                  ║\n");
        printf("  ╠══════════════════════════════════╣\n");
        printf("  ║  1. 显示全部图书                 ║\n");
        printf("  ║  2. 按类别查询                   ║\n");
        printf("  ║  3. 按编号查询                   ║\n");
        printf("  ║  0. 返回主菜单                   ║\n");
        printf("  ╚══════════════════════════════════╝\n");
        printf("  请选择操作 [0-3]：");

        if (scanf("%d", &choice) != 1) {
            if (feof(stdin)) return;    /* 输入流结束（如管道重定向时） */
            clear_input_buffer();
            printf("  [错误] 请输入有效数字！\n");
            continue;
        }
        clear_input_buffer();

        switch (choice) {
        case 1: list_all_books();   break;
        case 2: query_by_type();    break;
        case 3: query_by_id();      break;
        case 0: return;
        default:
            printf("  [错误] 无效选项，请重新选择。\n");
            break;
        }
    }
}

/* ======================== 测试数据模块 ======================== */

/**
 * create_book_node —— 创建图书节点的辅助工厂函数
 *
 * 封装 calloc + 字段赋值的重复逻辑，减少 insert_test_data 中的样板代码。
 * 使用 strncpy + 手动补 '\0' 的方式确保不会溢出目标缓冲区。
 *
 * @param id      书号字符串
 * @param title   书名字符串
 * @param author  著者字符串
 * @param type    类别字符串
 * @param stock   初始库存量（>= 0）
 * @return        成功返回 Book*，calloc 失败返回 NULL
 */
static Book *create_book_node(const char *id, const char *title,
                              const char *author, const char *type,
                              int stock)
{
    Book *b = (Book *)calloc(1, sizeof(Book));
    if (b == NULL) {
        return NULL;
    }
    strncpy(b->id, id, MAX_ID_LEN - 1);
    b->id[MAX_ID_LEN - 1] = '\0';
    strncpy(b->title, title, MAX_TITLE_LEN - 1);
    b->title[MAX_TITLE_LEN - 1] = '\0';
    strncpy(b->author, author, MAX_AUTHOR_LEN - 1);
    b->author[MAX_AUTHOR_LEN - 1] = '\0';
    strncpy(b->type, type, MAX_TYPE_LEN - 1);
    b->type[MAX_TYPE_LEN - 1] = '\0';
    b->stock = stock;
    b->borrow_list = NULL;
    b->next = NULL;
    return b;
}

/**
 * create_borrow_record —— 创建借阅记录节点的辅助工厂函数
 *
 * @param card_id   借阅者图书证号
 * @param due_date  归还期限 (YYYY-MM-DD)
 * @return          成功返回 BorrowRecord*，calloc 失败返回 NULL
 */
static BorrowRecord *create_borrow_record(const char *card_id,
                                          const char *due_date)
{
    BorrowRecord *r = (BorrowRecord *)calloc(1, sizeof(BorrowRecord));
    if (r == NULL) {
        return NULL;
    }
    strncpy(r->card_id, card_id, MAX_CARD_LEN - 1);
    r->card_id[MAX_CARD_LEN - 1] = '\0';
    strncpy(r->due_date, due_date, MAX_DATE_LEN - 1);
    r->due_date[MAX_DATE_LEN - 1] = '\0';
    r->next = NULL;
    return r;
}

/**
 * append_borrow_record —— 将借阅记录追加到图书的借阅链表尾部
 *
 * 追加到尾部而非头部的原因：保持借阅记录的时间顺序，
 * 先借阅的排在前面，符合直觉和归还时的序号选择逻辑。
 *
 * @param book  目标图书节点
 * @param rec   要追加的借阅记录节点
 */
static void append_borrow_record(Book *book, BorrowRecord *rec)
{
    if (book->borrow_list == NULL) {
        book->borrow_list = rec;
    } else {
        BorrowRecord *tail = book->borrow_list;
        while (tail->next != NULL) {
            tail = tail->next;
        }
        tail->next = rec;
    }
}

/**
 * insert_test_data —— 插入预设的测试数据
 *
 * 创建 10 本图书和 6 条借阅记录，用于系统演示和功能测试。
 *
 * 测试数据设计思路：
 *   - 覆盖多个类别（计算机、数学、物理）
 *   - 库存量从 2 到 10 不等，测试不同的库存场景
 *   - 借阅记录分布在不同图书上，其中"大学物理"有 3 条借阅记录
 *     （测试多条记录的展示和归还选择）
 *   - 使用结构化数组组织数据，代码清晰易维护
 *
 * 注意：调用此函数会先清空所有现有数据。
 */
static void insert_test_data(void)
{
    /*--- 清空已有数据 ---*/
    free_all_books();

    /*--- 定义测试图书数据（结构化数组） ---*/
    struct {
        const char *id, *title, *author, *type;
        int stock;
    } test_books[] = {
        {"ISBN-001", "数据结构",       "严蔚敏",           "计算机", 5},
        {"ISBN-002", "C程序设计",      "谭浩强",           "计算机", 3},
        {"ISBN-003", "高等数学",       "同济大学",         "数学",   8},
        {"ISBN-004", "计算机网络",     "谢希仁",           "计算机", 2},
        {"ISBN-005", "线性代数",       "同济大学",         "数学",   6},
        {"ISBN-006", "操作系统",       "汤小丹",           "计算机", 4},
        {"ISBN-007", "大学物理",       "马文蔚",           "物理",   10},
        {"ISBN-008", "编译原理",       "Alfred V.Aho",     "计算机", 3},
        {"ISBN-009", "概率论",         "浙江大学",         "数学",   7},
        {"ISBN-010", "人工智能",       "Stuart Russell",   "计算机", 2},
    };
    int book_count = (int)(sizeof(test_books) / sizeof(test_books[0]));

    /*--- 批量创建图书节点，构建链表 ---*/
    Book *tail = NULL;
    for (int i = 0; i < book_count; i++) {
        Book *b = create_book_node(test_books[i].id, test_books[i].title,
                                   test_books[i].author, test_books[i].type,
                                   test_books[i].stock);
        if (b == NULL) {
            printf("  [错误] 测试数据内存分配失败！\n");
            free_all_books();
            return;
        }
        /* 维护尾指针，实现 O(1) 尾部插入 */
        if (g_head == NULL) {
            g_head = b;
        } else {
            tail->next = b;
        }
        tail = b;
    }

    /*--- 定义借阅记录
     *   stock_delta 表示每条借阅对库存的影响（-1 = 借出一本）
     *   这种设计将借阅操作和库存变化统一在数据定义中，
     *   避免了在循环中编写重复的 stock-- 逻辑。
     */
    struct {
        const char *book_id;
        const char *card_id;
        const char *due_date;
        int stock_delta;    /* 库存变化量（-1 表示借出） */
    } test_borrows[] = {
        {"ISBN-001", "STU-20240001", "2026-06-15", -1},
        {"ISBN-001", "STU-20240002", "2026-06-20", -1},
        {"ISBN-003", "STU-20240003", "2026-06-10", -1},
        {"ISBN-007", "STU-20240004", "2026-06-25", -1},
        {"ISBN-007", "STU-20240005", "2026-06-30", -1},
        {"ISBN-007", "STU-20240006", "2026-07-05", -1},
    };
    int borrow_count = (int)(sizeof(test_borrows) / sizeof(test_borrows[0]));

    /*--- 批量添加借阅记录并同步更新库存 ---*/
    for (int i = 0; i < borrow_count; i++) {
        Book *book = find_book_by_id(test_borrows[i].book_id);
        if (book == NULL) continue;

        BorrowRecord *rec = create_borrow_record(test_borrows[i].card_id,
                                                  test_borrows[i].due_date);
        if (rec == NULL) {
            printf("  [错误] 借阅记录内存分配失败！\n");
            break;
        }
        append_borrow_record(book, rec);
        book->stock += test_borrows[i].stock_delta;
    }

    /*--- 持久化并提示 ---*/
    save_to_file();
    printf("  [成功] 已插入 %d 本测试图书及部分借阅记录。\n", book_count);
}

/* ======================== 主菜单与程序入口 ======================== */

/**
 * show_main_menu —— 显示系统主菜单
 *
 * 使用 Unicode 框线字符绘制菜单界面，提供 7 个功能选项。
 * 菜单编号约定：0 为退出，1-6 为功能选项。
 */
static void show_main_menu(void)
{
    printf("\n");
    printf("  ╔══════════════════════════════════════════╗\n");
    printf("  ║          图 书 管 理 系 统              ║\n");
    printf("  ╠══════════════════════════════════════════╣\n");
    printf("  ║  1. 采编入库（新书登记/增加库存）       ║\n");
    printf("  ║  2. 清除库存（注销图书）                ║\n");
    printf("  ║  3. 借阅图书                            ║\n");
    printf("  ║  4. 归还图书                            ║\n");
    printf("  ║  5. 查询图书                            ║\n");
    printf("  ║  6. 加载测试数据                        ║\n");
    printf("  ║  0. 退出系统                            ║\n");
    printf("  ╚══════════════════════════════════════════╝\n");
    printf("  请选择操作 [0-6]：");
}

/**
 * main —— 程序主入口
 *
 * 程序启动流程：
 *   1. load_from_file() —— 从磁盘加载已有数据（若文件存在）
 *   2. 显示欢迎信息和学生信息
 *   3. 进入主菜单循环，等待用户输入
 *   4. 根据用户选择分发到对应的功能函数
 *   5. 用户选择退出（0）时释放所有内存并结束
 *
 * 菜单循环设计：
 *   使用 while(1) 无限循环 + switch-case 分发，
 *   这是 C 语言交互式程序的经典模式。
 *   scanf 返回值检查用于处理非数字输入和 EOF 情况。
 *
 * @return  0 表示正常退出
 */
int main(void)
{
    /*--- 步骤 1：启动时加载已有数据 ---*/
    load_from_file();

    /*--- 步骤 2：显示欢迎信息 ---*/
    printf("\n");
    printf("  ══════════════════════════════════════\n");
    printf("    欢迎使用图书管理系统\n");
    printf("    学生：惠俊卓 | 学号：424123888888\n");
    printf("    班级：华信竞赛队A部\n");
    printf("  ══════════════════════════════════════\n");

    /*--- 步骤 3-4：主菜单循环 ---*/
    int choice;
    while (1) {
        show_main_menu();

        if (scanf("%d", &choice) != 1) {
            if (feof(stdin)) break;     /* 输入流结束（管道测试场景） */
            clear_input_buffer();
            printf("  [错误] 请输入有效数字！\n");
            continue;
        }
        clear_input_buffer();

        switch (choice) {
        case 1: add_book();         break;  /* 采编入库 */
        case 2: remove_book();      break;  /* 清除库存 */
        case 3: borrow_book();      break;  /* 借阅图书 */
        case 4: return_book();      break;  /* 归还图书 */
        case 5: query_menu();       break;  /* 查询子菜单 */
        case 6: insert_test_data(); break;  /* 加载测试数据 */
        case 0:
            /*--- 正常退出：释放内存并结束 ---*/
            printf("\n  [提示] 感谢使用，再见！\n\n");
            free_all_books();
            return 0;
        default:
            printf("  [错误] 无效选项，请重新选择。\n");
            break;
        }
    }

    /*--- 异常退出（如 EOF）：也要释放内存 ---*/
    free_all_books();
    return 0;
}
