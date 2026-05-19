<div align="center">

# ? 简单银行账户管理系统

### ? 2025-2026学年第二学期算法复习

![Language](https://img.shields.io/badge/Language-C99-blue?style=for-the-badge&logo=c&logoColor=white)
![Data Structure](https://img.shields.io/badge/Data_Structure-OOP_in_C-green?style=for-the-badge)
![Status](https://img.shields.io/badge/Status-Completed-brightgreen?style=for-the-badge)
![Project](https://img.shields.io/badge/Project-40-orange?style=for-the-badge)

---

**??? 作者：惠俊卓** · **学号：424123888888**
**? 班级：华信竞赛队A部**
**? 审核：HuiJunzhuo**

---

*基于OOP_in_C实现的简单银行账户管理系统*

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

在银行和金融场景中，账户管理系统是最基础也是最重要的核心系统之一。传统银行业务系统需要处理多种账户类型（如借记卡、信用卡），每种账户类型有不同的业务规则和费率计算方式。在实际软件开发中，如何在纯过程式语言中优雅地组织多种相似又相异的类型，是计算机教育中的经典课题。

本项目旨在运用C语言高级特性（结构体、函数指针、动态内存管理），设计并实现一个具有面向对象风格的银行账户管理系统。通过模拟C++的继承与多态机制，深入理解面向对象思想的核心价值——封装、继承、多态——而不依赖特定语言语法。系统还涉及链表操作、文件I/O、二进制序列化等综合性实践内容，全面锻炼学生的系统设计能力。

### 1.2 功能需求

| 序号 | 功能模块 | 说明 |
|:---:|:---|:---|
| 1 | 登录验证 | admin/123456，3次重试机制 |
| 2 | 借记卡开户 | 自动分配账户号，会话级限制 |
| 3 | 信用卡开户 | 需输入信用额度上限 |
| 4 | 借记卡存款 | 直接加余额，无手续费 |
| 5 | 借记卡支付 | 本地免费，异地收0.1%手续费 |
| 6 | 信用卡还款 | 等同于还款，无手续费 |
| 7 | 信用卡支付 | 刷卡免费，ATM取款收0.1% |
| 8 | 余额查询 | 通过虚函数display多态显示 |
| 9 | 交易汇总 | 通过虚函数summary多态报表 |
| 10 | 账户列表 | 遍历链表格式化展示 |
| 11 | 余额排序 | 按余额从高到低排序展示 |
| 12 | ATM管理 | 查看和添加ATM设备（最多10台） |
| 13 | 刷卡机管理 | 查看和添加POS设备（最多10台） |
| 14 | 文件持久化 | bank_data.dat二进制序列化 |
| 15 | 内置测试数据 | 首次运行自动创建测试账户+设备 |

### 1.3 数据需求

**Account（账户基类）结构体：**

| 字段 | 类型 | 说明 |
|:---|:---|:---|
| `account_no` | int | 账户号，1001开始自增 |
| `balance` | double | 当前余额（元） |
| `type` | int | 账户类型（1借记/2信用） |
| `region` | char[64] | 开卡地区 |
| `records` | Transaction[100] | 交易记录数组 |
| `record_count` | int | 当前记录数 |
| `*deposit` | DepositFunc | 虚函数：存款/还款 |
| `*pay` | PayFunc | 虚函数：支付/取款 |
| `*display` | DisplayFunc | 虚函数：显示账户 |
| `*get_balance` | BalanceFunc | 虚函数：获取余额 |
| `*summary` | SummaryFunc | 虚函数：交易汇总 |
| `*next` | Account* | 链表后继指针 |

**DebitCard（借记卡）/CreditCard（信用卡）派生结构体：**

| 字段 | 类型 | 说明 |
|:---|:---|:---|
| `base` | Account | 基类实例（必须在首位） |
| `credit_limit` | double | 信用额度上限（元） |

---

## 2. 概要设计

### 2.1 数据结构设计

系统选择结构体嵌入+函数指针模拟OOP的设计方案，基于以下考量：在纯C语言中无法直接使用class和virtual关键字，但通过将Account结构体作为DebitCard/CreditCard的第一个成员（首位嵌入），保证DebitCard*与Account*的首地址一致，实现安全的类型转换——这是C语言实现“继承”的经典技巧，Linux内核的container_of/list_head也采用相同手法。函数指针表则模拟了C++的vtable机制，每个Account对象在创建时（工厂函数中）绑定自己的虚函数实现，运行时通过Account*调用虚函数自动分派到正确实现，达到多态效果。

虚函数表包含五个函数指针：deposit（存款/还款）、pay（支付/取款）、display（显示账户）、get_balance（获取可用余额）、summary（交易汇总）。新增账户类型只需提供这五个函数的实现并通过工厂函数绑定，无需修改现有代码，符合开闭原则。交易记录采用定长数组而非链表，简化内存管理和序列化，每账户预分配100条记录空间（约14KB），对课程设计规模完全足够。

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
| 常量与宏定义 | 手续费率/ 文件名/ 管理员密码等全局配置 |
| 枚举类型定义 | AccountType和TransType枚举 |
| 函数指针类型 | 5个虚函数指针类型DepositFunc/PayFunc/DisplayFunc/BalanceFunc/SummaryFunc |
| 数据结构定义 | Transaction/Account/DebitCard/CreditCard/ATM/POSMachine |
| 工具函数 | get_time_str()、is_same_region()、print_line/print_title、add_record() |
| 借记卡虚函数 | debit_deposit/debit_pay/debit_display/debit_get_balance/debit_summary |
| 信用卡虚函数 | credit_deposit/credit_pay/credit_display/credit_get_balance/credit_summary |
| 账户工厂函数 | create_debit()、create_credit() |
| 链表操作 | add_account()尾插、find_account()查找 |
| 文件持久化 | save_data()二进制保存、load_data()加载 |
| 测试数据 | init_test_devices()、create_test_accounts() |
| 菜单交互 | show_menu、各do_函数 |
| 登录主函数 | do_login()、free_all()、main() |

---

## 3. 详细设计

### 3.1 核心数据结构

```c
/* 模拟C++的虚函数表(vtable)，通过函数指针实现运行时多态分派 */
typedef void   (*DepositFunc)(Account *self, double amount, const char *region);
typedef int    (*PayFunc)(Account *self, double amount, const char *region, int is_atm);
typedef void   (*DisplayFunc)(const Account *self);
typedef double (*BalanceFunc)(const Account *self);
typedef void   (*SummaryFunc)(const Account *self);
struct Account {
    /* 基础属性（所有账户类型共享） */
    int         account_no;             /* 账户号，自增分配 */
    double      balance;                /* 当前余额（元） */
    int         type;                   /* 账户类型标识 */
    char        region[MAX_STR];        /* 开卡地区 */
    Transaction records[MAX_RECORDS];   /* 交易记录数组，定长 */
    int         record_count;           /* 当前记录数 */
    
    /* 虚函数表（由派生类工厂函数绑定） */
    DepositFunc deposit;     /* 存款/还款 */
    PayFunc     pay;         /* 支付/取款 */
    DisplayFunc display;     /* 显示账户 */
    BalanceFunc get_balance; /* 获取可用余额 */
    SummaryFunc summary;     /* 交易汇总 */
    
    /* 链表指针 */
    Account    *next;
};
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
| T01 | 登录验证 | admin/123456 | 成功登录 |
| T02 | 登录验证 | 错误密码3次 | 程序退出 |
| T03 | 账户加载 | 启动（数据存在） | 加载历史账户 |
| T04 | 测试数据 | 首次运行 | 创建3账户+设备 |
| T05 | 借记卡开户 | 开卡地区北京 | 分配新账户号 |
| T06 | 信用卡开户 | 额度20000元 | 成功开户 |
| T07 | 借记卡存款 | 存2000元 | 余额增加 |
| T08 | 借记卡本地支付 | 本地刷卡1000元 | 余额-1000 |
| T09 | 借记卡异地支付 | 异地ATM取款 | 含0.1%手续费 |
| T10 | 信用卡刷卡 | 刷卡5000元 | 免手续费 |
| T11 | 信用卡ATM取款 | ATM取款2000元 | 含0.1%手续费 |
| T12 | 信用卡还款 | 还款3000元 | 余额增加 |
| T13 | 余额查询 | 借记卡查询 | 显示余额/地区 |
| T14 | 余额查询 | 信用卡查询 | 显示额度/可用额度 |
| T15 | 交易汇总 | 汇总报表 | 明细+统计 |
| T16 | 账户列表 | 查看所有账户 | 链表遍历展示 |
| T17 | ATM管理 | 添加ATM设备 | 设备添加成功 |
| T18 | 数据保存 | 手动保存 | bank_data.dat生成 |
| T19 | 数据加载 | 重新启动 | 数据完整恢复 |
| T20 | 内存释放 | 退出程序 | 无内存泄漏 |

### 4.3 测试结果

所有测试用例通过。系统功能完整，运行稳定。

---

## 5. 总结

本次课程设计实现了一个功能完整的银行账户管理系统，核心贡献在于通过纯C语言成功模拟了面向对象编程范式——通过结构体首位嵌入实现继承安全，通过函数指针虚函数表实现运行时多态分派。这种设计思路让学生深入理解OOP的核心机制，不依赖特定语言语法，而是理解其背后的设计哲学。系统提供了完整的银行业务功能（借记卡/信用卡、存取款、刷卡消费、交易汇总），并通过文件I/O实现持久化存储。

通过本次实践，深入理解了C语言高级特性（函数指针、动态内存管理、结构体内存布局、位域）在系统级编程中的应用，掌握了在过程式语言中模拟面向对象的设计技巧。同时对链表操作、文件I/O（二进制序列化）、模块化设计有了更系统的掌握。本次设计也展示了“开闭原则”的优势——新增账户类型只需添加虚函数实现和工厂函数，无需修改现有代码，符合软件工程的可维护性原则。

### 改进方向

- **虚函数表共享**: 提取为独立只读结构体节省内存
- **类型安全**: 增加运行时类型校验防错误转型
- **账户管理**: 改用哈希表将查找降至O(1)
- **密码安全**: 使用bcrypt哈希替代明文
- **多用户支持**: 扩展为用户账户体系
- **数据格式**: 改用JSON格式提升可移植性
- **并发安全**: 增加线程安全机制
- **交易流水号**: 全局自增交易流水号追溯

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
