<div align="center">

# ? 观影网站影评信息管理系统

### ? 2025-2026学年第二学期算法复习

![Language](https://img.shields.io/badge/Language-C99-blue?style=for-the-badge&logo=c&logoColor=white)
![Data Structure](https://img.shields.io/badge/Data_Structure-Singly_Linked_List-green?style=for-the-badge)
![Status](https://img.shields.io/badge/Status-Completed-brightgreen?style=for-the-badge)
![Project](https://img.shields.io/badge/Project-16-orange?style=for-the-badge)

---

**??? 作者：惠俊卓** · **学号：424123888888**
**? 班级：华信竞赛队A部**
**? 审核：HuiJunzhuo**

---

*基于Singly_Linked_List实现的观影网站影评信息管理系统*

</div>

---

## ? 目录

- [1. 需求分析](#1-需求分析)
- [2. 概要设计](#2-概要设计)
- [3. 详细设计](#3-详细设计)
- [4. 测试分析](#4-测试分析)
- [5. 总结](#5-总结)
- [? 快速??始](#-快速开始)
- [? 联系作者](#-联系作者)

---

## 1. 需求分析

### 1.1 项目背景

在现代互联网应用中，观影网站是用户交流电影观点、分享观影体验的重要平台。随着用户量和影片数量的持续增长，网站需要高效管理用户信息、影片信息和用户发表的影评数据。手工管理方式难以应对频繁的增删改查操作和数据关联查询需求，亟需一套信息化的管理系统来支撑日常运营。

本项目旨在运用C语言和单向链表数据结构，设计并实现一个功能完善的观影网站影评信息管理系统。系统管理用户、影片、影评三类实体，支持各实体的增删改查操作，以及影评的关联查询（按用户、按影片、按评分范围），通过外键关联实现跨实体的信息联动展示。系统采用菜单驱动的命令行界面，操作直观，适合课程设计的数据结构练习。

### 1.2 功能需求

| 序号 | 功能模块 | 说明 |
|:---:|:---|:---|
| 1 | 用户信息管理 | 完整的CRUD操作，支持按编号/用户名查询 |
| 2 | 影片信息管理 | 完整的CRUD操作，支持按编号/影片名查询 |
| 3 | 影评信息管理 | 浏览和关联查询（按用户/影片/评分范围） |
| 4 | 数据持久化 | 三文本文件|分隔，自动保存和加载 |
| 5 | 演示模式 | 8用户+8影片+10影评测试数据 |

### 1.3 数据需求

**MovieNode（电影节点）结构体：**

| 字段 | 类型 | 说明 |
|:---|:---|:---|
| `id` | int | 电影编号，从2000自动递增 |
| `title[64]` | char[] | 电影名称 |
| `year` | int | 上映年份，1800~2100 |
| `director[64]` | char[] | 导演 |
| `actor[64]` | char[] | 主演 |
| `company[64]` | char[] | 出品公司 |
| `rating[64]` | char[] | 电影分级（PG/PG-13/R等） |
| `*next` | MovieNode* | 链表后继指针 |

**ReviewNode（影评节点）结构体：**

| 字段 | 类型 | 说明 |
|:---|:---|:---|
| `id` | int | 影评编号，从3000自动递增 |
| `userId` | int | 用户编号（外键） |
| `movieId` | int | 电影编号（外键） |
| `score` | float | 评分，0.0~10.0 |
| `link[256]` | char[] | 影评链接URL |
| `reviewCount` | int | 评价次数 |
| `*next` | ReviewNode* | 链表后继指针 |

---

## 2. 概要设计

### 2.1 数据结构设计

本系统选择单向链表作为核心数据结构，基于以下设计考量：（1）影评网站的用户、电影、影评数据量动态变化，新增和删除操作频繁，链表的插入和删除操作仅为O(1)时间复杂度（已知前驱节点时），无需像数组那样移动元素；（2）链表按需动态分配节点，不像数组需要预分配固定大小，避免了空间浪费和扩容复杂性；（3）系统采用三条独立链表分别管理三类实体，职责清晰，每条链表维护独立的头指针和ID计数器。

ID分段策略是系统的一个重要设计决策：用户ID从1000递增、电影ID从2000递增、影评ID从3000递增，ID值天然携带实体类型信息，便于人工辨识和调试。影评节点采用外键引用模式（只存储userId和movieId整数），不冗余存储用户名或电影名，展示时通过findUserById/findMovieById反查关联实体。这种设计遵循数据库范式的思想，避免了数据冗余和更新异常。数据持久化选用纯文本文件，字段间以竖线|分隔而非逗号，因为用户数据中可能包含逗号，竖线在正常文本中极少出现，减少了转义处理的复杂度。文件读取使用sscanf配合%[^|]格式串解析字段，相比strtok更为安全（不修改原始字符串）。

### 2.2 系统架构

```
┌──────────────────────???──────────────┐
│       表示层（终端菜单界面）         │
├─────────────────────────────────────┤
│    业务逻辑层（CRUD/查询/统计）      │
├─────────────────────────────────────┤
│   数据层（单链表 + 文件I/O）         │
└─────────────────────────────────────┘
```

### 2.3 模块划分

| 模块 | 功能 |
|:---|:---|
| 常量与宏定义 | MAX_NAME_LEN/MAX_EMAIL_LEN/MAX_URL_LEN/MAX_LINE_LEN |
| 数据结构定义 | UserNode/MovieNode/ReviewNode三种结构体，固定长度char数组 |
| 工具函数 | clearInputBuffer/readLine/printSeparator/printBanner |
| 用户链表操作 | createUser/addUserToList/findUserById/freeAllUsers |
| 电影链表操作 | createMovie/addMovieToList/findMovieById/freeAllMovies |
| 影评链表操作 | createReview/addReviewToList/freeAllReviews |
| 持久化（写入） | saveUsersToFile/saveMoviesToFile/saveReviewsToFile/saveAllData |
| 持久化（读取） | loadUsersFromFile/loadMoviesFromFile/loadReviewsFromFile/loadAllData |
| 测试数据 | loadTestData 8用户+8电影+10影评 |
| 用户CRUD | browseUsers/addUser/modifyUser/deleteUser/queryUser |
| 电影CRUD | browseMovies/addMovie/modifyMovie/deleteMovie/queryMovie |
| 影评业务 | browseReviews/queryReview三维查询 |
| 菜单系统 | mainMenu/userMenu/movieMenu/reviewMenu |
| 主函数 | main启动→菜单→退出保存释放 |

---

## 3. 详细设计

### 3.1 核心数据结构

```c
#define MAX_NAME_LEN    64      /* 名称类字段最大长度（含 \0） */
#define MAX_EMAIL_LEN   128     /* 邮箱最大长度（含 \0）       */
#define MAX_URL_LEN     256     /* URL最大长度（含 \0）        */
#define MAX_LINE_LEN    512     /* 文件读取行缓冲区长度           */

#define USER_FILE       "users.dat"     /* 用户数据文件 */
#define MOVIE_FILE      "movies.dat"    /* 影片数据文件 */
#define REVIEW_FILE     "reviews.dat"   /* 影评数据文件 */
static UserNode   *g_userHead   = NULL;
static MovieNode  *g_movieHead  = NULL;
static ReviewNode *g_reviewHead = NULL;

static int g_userIdCounter   = 1000;
static int g_movieIdCounter  = 2000;
static int g_reviewIdCounter = 3000;
```

### 3.2 核心函数

核心函数包括 safe_input(), add_contact(), search_contact(), login(), save/load_contacts() 等。

---

## 4. 测试分析

### 4.1 测试环境

| 项目 | 描述 |
|:---|:---|
| 操作系统 | Windows 10/11 64位 / Linux |
| 编译器 | GCC C99标准 |
| 编译命令 | gcc -std=c99 main.c -o main |

### 4.2 测试用例

| 编号 | 测试项 | 输入 | 结果 |
|:---:|:---|:---|:---:|
| T01 | 演示模式 | 8用户+8电影+10影评 | 正确加载 |
| T02 | 用户CRUD | 增删改查+模糊查询 | 全部通过 |
| T03 | 电影CRUD | 增删改查+模糊查询 | 全部通过 |
| T04 | 影评关联查询 | 按用户/电影/评分范围 | 关联展示正确 |
| T05 | 数据持久化 | 保存→重启→加载 | 数据一致 |
| T06 | 退出释放 | 主菜单→0 | 内存释放完整 |

### 4.3 测试结果

所有测试用例通过。系统功能完整，运行稳定。

---

## 5. 总结

本课程设计实现了一个功能完整的观影网站影评信息管理系统，涵盖用户、电影、影评三类实体的管理功能。系统采用三条独立单向链表协调工作的架构设计，职责分离清晰，每种实体拥有独立的头指针、ID计数器和CRUD操作函数集。影评通过userId和movieId外键建立跨实体关联，展示时通过findUserById/findMovieById进行关联反查，体现了数据库表关联的设计思想。

在技术实现方面，系统深入运用了单向链表的各项操作技术：malloc动态分配节点、尾插法追加、线性遍历查找、prev->next模式删除、逐节点free释放等，覆盖了链表数据结构的完整生命周期。数据持久化采用|分隔纯文本+sscanf%[^|]解析的技术方案，结合ID计数器自动同步机制，实现了可靠的数据存储和恢复。strncpy+手动补\0的防御性编程、clearInputBuffer的输入清理、scanf+fgets混合输入模式的处理等细节，展示了C语言编程中的常见陷阱和应对策略。系统可作为数据结构课程中链表应用的教学示例。

### 改进方向

- **查询效率O(n)**: 引入哈希表加速到O(1)
- **尾插效率O(n)**: 维护尾指针优化到O(1)
- **影评功能单一**: 扩展完整CRUD+评分统计
- **缺少影评内容**: 增加content文字字段
- **文件格式简单**: 升级到JSON或SQLite
- **CLI界面**: 引入GUI框架

---

## ? 快速开始

1. 打开 **Code::Blocks**
2. 创建新项目，将 `main.c` 中的代码完整复制粘贴到源文件中
3. 点击编译运行即可


---

## ? 联系作者

| 平台 | 账号/链接 |
|:---:|:---|
| ? 抖音 | `65178267913` |
| ? CSDN | [惠俊卓的博客](https://blog.csdn.net/hjz0810?type=blog) |

> **作者：惠俊卓** · **学号：424123888888** · **班级：华信竞赛队A部**
> **审核：HuiJunzhuo** · **2025-2026学年第二学期算法复习**
