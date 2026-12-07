# 图书馆借阅管理系统（C++ 面向对象课程设计 · 题目3）

> 依据《面向对象程序设计(C++)实验指导书》实验一~六 + 项目答辩要求实现。
>
> **全部代码只有 8 个源文件、约 1460 行。每个文件开头写清「这个文件管什么」，
> 每段代码旁注明「这段做什么、为什么这么写」。完整的代码导航见下方第二节。**

评分表四栏：**45%** 概念运用与功能实现 · **15%** 类设计与对象使用 · **25%** 继承派生与虚函数多态 · **15%** STL 与文件输入输出流（后三栏均含 IDE 实现与调试）。

---

## 一、8 个文件，各自管什么

| 文件 | 行数 | 职责 | 主要对应评分栏 |
|---|---|---|---|
| `main.cpp` | 21 | 入口：设控制台编码 → `load()` → `run()` | 45% / IDE |
| `Util.h` | 198 | 工具层：UTF-8 编码、数据校验、日期、**函数模板**、唯一输入口 | 45% / 15% |
| `Book.h` | 133 | ★ **图书继承树**：抽象基类 + 三个派生类的「声明」、运算符重载 | **25%** |
| `Book.cpp` | 124 | 图书类「定义」：虚函数实现、工厂还原、序列化 | 25% / 15% |
| `User.h` | 119 | ★ **人员继承树** + 借阅记录结构 + 组合/依赖关系声明 | 15% / **25%** |
| `User.cpp` | 178 | 借还四道关卡、权限与上限多态、逾期罚金 | 45% / 25% |
| `Library.h` | 73 | 组合类：`vector<unique_ptr<...>>` 容器与接口声明 | 15% |
| `Library.cpp` | 618 | ★ 文件流 `load/save`、STL 操作、菜单、全部功能入口 | **15%** / 45% |

配套：`CMakeLists.txt`（CMake 构建）、`.vscode/tasks.json` + `launch.json`（F5 一键编译调试）。

**三条记忆口诀**
- 问「继承 / 虚函数 / 多态」→ 翻 `Book.h` 和 `User.h`（`virtual`、`= 0`、`override` 只写在 `.h`）
- 问「STL / 文件读写」→ 翻 `Library.h` 和 `Library.cpp`
- 问「某个功能怎么实现」→ 翻 `Library.cpp` 里的同名函数，再按函数名跳到 `Book.cpp` / `User.cpp`

---

## 二、老师问什么 → 精确翻哪里

> 以下行号已按当前源码逐条核对（2026-12-07）。若再改动代码，跳行号前用 Ctrl+G 确认一下。

### 45% 概念运用与功能实现

| 问题 | 位置 |
|---|---|
| 数据合法性验证（实验一） | `Util.h:90` `isValidIsbn`、`Util.h:97` `isValidYear`、`Book.cpp:19` `validate()` |
| 默认构造 + 重载构造 | `Book.h:16,17` / `Book.cpp:8,11`；`User.h:33,34` / `User.cpp:52,54` |
| 访问控制与封装 | `Book.h:82` / `User.h:74` 的 `private` / `protected` 区 |
| 借书四道关卡 | `User.cpp:75` `Person::borrow` |
| 逾期天数与罚金 | `User.cpp:13` `overdueDays` / `User.cpp:22` `fineAmount` |
| 应还日期为何按书变化 | `User.cpp:105` `book->borrowDays()`（虚调用） |
| 查询图书（忽略大小写、支持子串） | `Library.cpp:200` `searchBooks` |
| 增 / 改 / 删 / 增减数量 | `Library.cpp:213 / 245 / 262 / 279` |
| 用户登录 / 注册 / 改密 / 用户管理 | `Library.cpp:410 / 422 / 455 / 469` |
| 按类型显示不同信息 | `Library.cpp:177` `listBooks` → `Book.cpp:26` `display()` → `Book.h:74` `operator<<` |
| 乱输入不会写坏文件 | `Util.h:160` `readLine` 过滤 `\|`、`Util.h:170` `readInt` try-catch |
| 中文不乱码 | `Util.h:27` `ConsoleUtf8` + `main.cpp:10` |

### 15% 类设计与对象使用（含 IDE 调试）

| 问题 | 位置 |
|---|---|
| **组合关系** | `User.h:77` `records_`（值成员）；`Library.h:29,30` 两个 `vector<unique_ptr<...>>` |
| **依赖关系** | `User.h:11` 前置声明 `class Book;` + `User.h:68` `borrow(Book*)` |
| 为什么要传地址（指针） | `User.h:66-67` 注释：借书要同时改「人」和「书」的状态 |
| 禁止拷贝（三法则） | `Library.h:17-21`：`unique_ptr` 独占，显式 `= delete` 拷贝 |
| 对象在哪里生成 | `main.cpp:13` `Library lib;`（栈对象）；`Library.cpp:97` 演示数据 |
| 运算符重载 | `Book.h:72 / 73 / 74` `operator==` / `<` / `<<` |
| 当前登录用户存在哪 | `Library.h:31` `Person* current_`（只指向，不拥有） |

### 25% 继承派生与虚函数多态（含 IDE 调试）

| 问题 | 位置 |
|---|---|
| 两棵继承树 | `Book.h:14,88,103,118`；`User.h:31,81,94,107` |
| 纯虚函数 / 抽象类 | `Book.h:27-33`（7 个 `= 0`）；`User.h:39-42`（4 个 `= 0`） |
| 虚析构为什么必须 virtual | `Book.h:22`、`User.h:36` |
| `override` 的作用 | `Book.h:91-97 / 106-112 / 121-128`；`User.h:86-90 / 99-103 / 112-116` |
| 普通虚函数 vs 纯虚 | `Book.h:36` `isDigital()`（默认 false，只有 EBook 覆盖）；`User.h:45,46` |
| 多态显示不同信息 | `Book.cpp:26` `display()` 调虚 `displayExtra`；三份实现 `Book.cpp:96,108,121` |
| 多态借期 / 罚金 | `Book.cpp:94,95 / 106,107 / 118,119`（30/0.5、15/0.3、7/0） |
| **权限多态**（不同读者借不同资源） | `User.cpp:161,168,175` `canBorrow` |
| 上限多态 | `User.cpp:160,167,174` `maxBorrow`（5 / 10 / 0） |
| 基类指针统一容器 | `Library.h:29,30` |
| 多态深拷贝 `clone()` | 声明 `Book.h:33`、`User.h:42`；实现 `Book.cpp:99,111,124`、`User.cpp:164,171,178`（当前容器用 `unique_ptr`，作为扩展点保留，无调用点） |
| 工厂：一行文本还原派生类 | `Book.cpp:57`、`User.cpp:145` `createFromLine` |

### 15% STL 与文件输入输出流（含 IDE 调试）

| 问题 | 位置 |
|---|---|
| vector 容器 | `Library.h:29,30` |
| `push_back` / `erase` / `clear` | `Library.cpp:31,43,61 / 239,436` / `272,496` / `20,21,98,99` |
| STL 算法 `std::sort` | `Library.cpp:195`（配合 `Book.h:73` 的 `operator<` 按书名排序） |
| 函数模板 `findPtr` / `filterPtrs` | 定义 `Util.h:136,144`；调用见 `Library.cpp:138,143,162,194,203` |
| 模板为什么必须写在 `.h` | `Util.h:132` 注释块 |
| `ifstream` 读入（实验六） | `Library.cpp:19` `load()`，顺序：用户 `25` → 图书 `37` → 记录 `49` |
| `ofstream` 写出并 `close()` | `Library.cpp:76` `save()`，三个流在 `77 / 82 / 87` |
| 序列化格式 | `Book.cpp:35` / `User.cpp:27,134` `toLine()`；`\|` 分隔、首列类型标记 |
| 记录「分发」给读者 | `Library.cpp:55-61`：扁平文本 → 按 `account` 挂到人身上 |
| 坏行 / 孤儿记录容错 | `Book.cpp:57`、`User.cpp:35,145`、`Library.cpp:55,59` |
| 三个 txt 文件名 | `Library.cpp:10-12` |

---

## 三、编译与运行（课程目标3：IDE）

**VS Code（推荐答辩用）**：打开项目文件夹 → 按 **F5** → 选「运行（独立窗口，推荐答辩用）」。
`tasks.json` 先执行 `g++ -std=c++11 -g -Wall -Wextra -o library.exe main.cpp Book.cpp User.cpp Library.cpp`，`launch.json` 再用 gdb 启动。

**命令行**：

```bash
g++ -std=c++11 -Wall -Wextra -o library.exe main.cpp Book.cpp User.cpp Library.cpp
./library.exe
```

**CMake / CLion**：直接打开含 `CMakeLists.txt` 的目录即可。注意 `CMAKE_RUNTIME_OUTPUT_DIRECTORY` 把 exe 放在源码目录，保证程序用相对路径能找到三个 txt。

> 三个数据文件 `books.txt` / `users.txt` / `records.txt` **不需要手工创建、也不提交到仓库**：
> 首次运行 `initDefaultData()` 自动生成干净的演示数据；每次改动数据后立即 `save()`；退出前再保存一次。
> **想重置成干净演示数据：删掉这三个 txt，重新运行即可。**

---

## 四、演示账号（首次运行自动生成）

| 角色 | 账号 | 密码 | 上限 | 权限 |
|---|---|---|---|---|
| 管理员 | `admin` | `admin123` | 0 | 不借书，10 项管理菜单 |
| 教师 | `teacher1` | `123456` | 10 | 可借全部资源（含电子资源） |
| 学生 | `student1` | `123456` | 5 | 可借一般图书 / 杂志，**不可借电子资源** |

初始数据：图书 5 种（一般图书 2 / 杂志 1 / 电子资源 2）、用户 3 个、借阅记录 1 条。

**最值钱的一次演示（权限多态，30 秒）**
1. `student1` 登录 → 选 **3** 借阅 → 输入 `9787111003` → **被拒绝**：「你的角色【学生】不能借阅【电子资源】」
2. 退出登录，换 `teacher1` → 选 **3** 借同一本 → **成功**，且提示「借期 7 天」
3. 讲：`User.cpp:161,168` 的 `canBorrow` 是虚函数，`User.cpp:75` 里只有一句 `canBorrow(*book)`（第 77 行），**没有任何 `if (类型 == 电子资源)`**

顺带可演：借杂志提示 15 天、借一般图书 30 天（`Book.cpp:94,106`），全部来自 `borrowDays()` 这一个纯虚函数。

读者菜单编号（`Library.cpp:538`）：1 查询 · 2 显示全部 · 3 借阅 · 4 归还 · 5 我的记录 · 6 改信息 · 7 改密码 · 0 退出。
管理员菜单编号（`Library.cpp:569`）：1 显示全部 · 2 查询 · 3 添加 · 4 修改 · 5 增减数量 · 6 删除 · 7 用户管理 · 8 全馆记录 · 9 改信息 · 10 改密码 · 0 退出。

---

## 五、六次实验 → 代码落点

| 实验 | 要求 | 本项目实现 |
|---|---|---|
| 一 类与对象 | 多文件、访问控制、默认/重载构造、数据校验 | `Book.h/.cpp`、`User.h`；`Book.cpp:19` `validate()` / `Util.h:90` `isValidIsbn()` |
| 二 组合与依赖 | has-a 与 use-a，地址传递 | `User.h:77` 组合、`User.h:11,68` 依赖 + `borrow(Book*)` |
| 三 继承与派生 | 图书资源基类 + 一般图书/杂志/电子资源，增删改查、增减数量、借还 | `Book.h` 继承树 + `Library.cpp:213/245/262/279/300/310` |
| 四 多态与虚函数 | 虚函数声明/定义/调用、虚析构、基类指针数组 | `Book.h:27-36`、`User.h:39-46`、`Library.h:29,30` |
| 五 模板与 vector | vector 增删、模板 | `Util.h:136,144` 模板 + `Library.cpp` 的 push_back/erase/clear/sort |
| 六 输入输出流 | fstream 存对象、重启可读、关闭时保存 | `Library.cpp:19 load()` / `Library.cpp:76 save()` |
| 答辩 | 用户登录、用户管理、完整小型系统 | `Library.cpp:410-522` + 全部菜单 |

---

## 六、三个调试断点（IDE 调试分，建议现场演）

| 断点 | 位置 | 看点 |
|---|---|---|
| 借书入口 | `User.cpp:75` | 监视 `book` 的真实类型；F10 走过四道关卡；看 `canBorrow(*book)`（77）与 `book->borrowDays()`（105）走的是哪个派生类 |
| 权限差异 | `User.cpp:161` | 学生借电子资源时看 `b.isDigital()` 返回 true，`canBorrow` 返回 false |
| 反序列化 | `Library.cpp:55` | 左边 `line` 是文件原文，右边 `BorrowRecord` 是填好的对象；看 61 行如何按账号挂到人身上 |

---

## 七、常见问题

- **找不到数据 / 提示生成默认数据**：程序用相对路径打开三个 txt，工作目录必须是项目根目录。VS Code F5 和双击 exe 都满足；换目录启动 exe 会另建一套数据。
- **中文乱码**：`main.cpp:10` 的 `ConsoleUtf8` 已把控制台切到 UTF-8；若用 MSVC 编译，`CMakeLists.txt` 里加了 `/utf-8`。
- **exe 被占用导致编译失败**：先关闭正在运行的程序窗口再编译。
- **`12abc` 之类的输入**：`Util.h:170` 的 `readInt` 会回显原文并提示输编号，不会静默截成 12。
- **想重置演示数据**：删除 `books.txt` / `users.txt` / `records.txt` 后重新运行。

> 行号绑定 2026-12-07 这版源码（8 文件 / 1464 行）。答辩前若改动代码，指行号前用 Ctrl+G 跳一下确认。
