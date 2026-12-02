# 图书馆借阅管理系统（C++ 面向对象课程设计 · 题目3）

> 依据《面向对象程序设计(C++)实验指导书》实验一~六 + 项目答辩要求实现。
>
> **本版特点：全部代码只有 8 个源文件、约 1500 行。每个文件对应评分表的一栏，
> 且每个文件开头都有「答辩定位」注释块 —— 老师问什么，就翻哪个文件。**

评分表四栏：**45%** 概念运用与功能实现 · **15%** 类设计与对象使用 · **25%** 继承派生与虚函数多态 · **15%** STL 与文件输入输出流（后三栏均含 IDE 实现与调试）。

---

## 一、8 个文件，各自管什么

| 文件 | 行数 | 职责 | 主要对应评分栏 |
|---|---|---|---|
| `main.cpp` | 30 | 入口：设控制台编码 → `load()` → `run()` | 45% / IDE |
| `Util.h` | 196 | 工具层：UTF-8 编码、数据校验、日期、**函数模板**、唯一输入口 | 45% / 15% |
| `Book.h` | 148 | ★ **图书继承树**：抽象基类 + 三个派生类的「声明」、运算符重载 | **25%** |
| `Book.cpp` | 125 | 图书类「定义」：虚函数实现、工厂还原、序列化 | 25% / 15% |
| `User.h` | 135 | ★ **人员继承树** + 借阅记录结构 + 组合/依赖关系声明 | 15% / **25%** |
| `User.cpp` | 178 | 借还四道关卡、权限与上限多态、逾期罚金 | 45% / 25% |
| `Library.h` | 86 | 组合类：`vector<unique_ptr<...>>` 容器与接口声明 | 15% |
| `Library.cpp` | 605 | ★ 文件流 `load/save`、STL 操作、菜单、全部功能入口 | **15%** / 45% |

配套：`CMakeLists.txt`（CMake 构建）、`.vscode/tasks.json` + `launch.json`（F5 一键编译调试）。

**三条记忆口诀**
- 问「继承 / 虚函数 / 多态」→ 翻 `Book.h` 和 `User.h`（`virtual`、`= 0`、`override` 只写在 `.h`）
- 问「STL / 文件读写」→ 翻 `Library.h` 和 `Library.cpp`
- 问「某个功能怎么实现」→ 翻 `Library.cpp` 里的同名函数，再按函数名跳到 `Book.cpp` / `User.cpp`

---

## 二、老师问什么 → 精确翻哪里

### 45% 概念运用与功能实现

| 问题 | 位置 |
|---|---|
| 数据合法性验证（实验一） | `Util.h:93` `isValidIsbn`、`Book.cpp:29` `validate()` |
| 默认构造 + 重载构造 | `Book.h:34,35` 声明 / `Book.cpp:18,21` 定义 |
| 访问控制与封装 | 各 `.h` 的 `private` / `protected` 区 |
| 借书四道关卡 | `User.cpp:79` `Person::borrow` |
| 逾期天数与罚金 | `User.cpp:23` `overdueDays` / `User.cpp:31` `fineAmount` |
| 应还日期为何按书变化 | `User.cpp:109` `book->borrowDays()`（虚调用） |
| 查询图书（忽略大小写、支持子串） | `Library.cpp:204` `searchBooks` |
| 增 / 改 / 删 / 增减数量 | `Library.cpp:216 / 247 / 263 / 279` |
| 用户登录 / 注册 / 改密 / 用户管理 | `Library.cpp:405 / 416 / 447 / 460` |
| 按类型显示不同信息 | `Library.cpp:189` `cout << *list[i]` → `operator<<` → 虚 `displayExtra` |
| 乱输入不会写坏文件 | `Util.h:158` `readLine` 过滤 `\|`、`Util.h:168` `readInt` try-catch |
| 中文不乱码 | `Util.h:34` `ConsoleUtf8` + `main.cpp:19` |

### 15% 类设计与对象使用（含 IDE 调试）

| 问题 | 位置 |
|---|---|
| **组合关系** | `User.h:95` `records_`（值成员）；`Library.h:42,43` 两个 `vector<unique_ptr<...>>` |
| **依赖关系** | `User.h:30` 前置声明 `class Book;` + `User.h:86` `borrow(Book*)` |
| 为什么要传地址（指针） | `User.cpp:79` 注释：借书要同时改「人」和「书」的状态 |
| 三法则 | `Library.h:29-34` 注释：用 `unique_ptr` 独占，故显式 `= delete` 拷贝；真要拷贝需 `clone()` |
| 对象在哪里生成 | `main.cpp:22` `Library lib;`（栈对象）；`Library.cpp:107` 演示数据 |
| 运算符重载 | `Book.h:89-94` `operator==` / `<` / `<<` |
| 当前登录用户存在哪 | `Library.h:44` `Person* current_`（只指向，不拥有） |

### 25% 继承派生与虚函数多态（含 IDE 调试）

| 问题 | 位置 |
|---|---|
| 两棵继承树 | `Book.h:32,105,119,133`；`User.h:49,99,111,123` |
| 纯虚函数 / 抽象类 | `Book.h:43-49`（7 个 `= 0`）；`User.h:57-60`（4 个 `= 0`） |
| 虚析构为什么必须 virtual | `Book.h:40`、`User.h:54` |
| `override` 的作用 | 两个 `.h` 里全部 `override` 标记 |
| 普通虚函数 vs 纯虚 | `Book.h:52` `isDigital()`（默认 false，只有 EBook 覆盖）；`User.h:63,64` |
| 多态显示不同信息 | `Book.cpp:36` `display()` 调虚 `displayExtra`；三份实现 `Book.cpp:101,111,122` |
| 多态借期 / 罚金 | `Book.cpp:99,109,119`（30/0.5、15/0.3、7/0） |
| **权限多态**（不同读者借不同资源） | `User.cpp:161,168,175` `canBorrow` |
| 上限多态 | `User.cpp:160,167,174` `maxBorrow`（5 / 10 / 0） |
| 基类指针统一容器 | `Library.h:42,43` |
| 多态深拷贝 `clone()` | `Book.h:49`、`User.h:60` |
| 工厂：一行文本还原派生类 | `Book.cpp:66`、`User.cpp:146` `createFromLine` |

### 15% STL 与文件输入输出流（含 IDE 调试）

| 问题 | 位置 |
|---|---|
| vector 容器 | `Library.h:42,43` |
| `push_back` / `erase` / `clear` / `size` / `begin` / `end` | `Library.cpp:44,56,74`、`Library.cpp:273,487`、`Library.cpp:33,108`、`Library.cpp:200,271` |
| STL 算法 | `Library.cpp:200` `std::sort`（配合重载的 `operator<`） |
| 函数模板 `findPtr` / `filterPtrs` | `Util.h:138,146`；调用见 `Library.cpp:147,151,169,199,207` |
| 模板为什么必须写在 `.h` | `Util.h:132` 注释块 |
| `ifstream` 读入（实验六） | `Library.cpp:32` `load()`，顺序：用户 → 图书 → 记录 |
| `ofstream` 写出并 `close()` | `Library.cpp:87` `save()` |
| 序列化格式 | `Book.cpp:45` / `User.cpp:35,137` `toLine()`；`\|` 分隔、首列类型标记 |
| 记录「分发」给读者 | `Library.cpp:68-77`：扁平文本 → 按 `account` 挂到人身上 |
| 坏行 / 孤儿记录容错 | `Book.cpp:66`、`User.cpp:42`、`Library.cpp:70` |
| 三个 txt 文件名 | `Library.cpp:23-25` |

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
| 管理员 | `admin` | `admin123` | 0 | 不借书，11 项管理菜单 |
| 教师 | `teacher1` | `123456` | 10 | 可借全部资源（含电子资源） |
| 学生 | `student1` | `123456` | 5 | 可借一般图书 / 杂志，**不可借电子资源** |

初始数据：图书 5 种（一般图书 2 / 杂志 1 / 电子资源 2）、用户 3 个、借阅记录 1 条。

**最值钱的一次演示（权限多态，30 秒）**
1. `student1` 登录 → 选 3 借阅 → 输入 `9787111003` → **被拒绝**：「你的角色【学生】不能借阅【电子资源】」
2. 退出登录，换 `teacher1` → 借同一本 → **成功**，且提示「借期 7 天」
3. 讲：`User.cpp:161,168` 的 `canBorrow` 是虚函数，`User.cpp:79` 里只有一句 `canBorrow(*book)`，**没有任何 `if (类型 == 电子资源)`**

顺带可演：借杂志提示 15 天、借一般图书 30 天（`Book.cpp:99,109`），全部来自 `borrowDays()` 这一个纯虚函数。

---

## 五、六次实验 → 代码落点

| 实验 | 要求 | 本项目实现 |
|---|---|---|
| 一 类与对象 | 多文件、访问控制、默认/重载构造、数据校验 | `Book.h/.cpp`、`User.h`；`validate()` / `isValidIsbn()` |
| 二 组合与依赖 | has-a 与 use-a，地址传递 | `User.h:95` 组合、`User.h:30,86` 依赖 + `borrow(Book*)` |
| 三 继承与派生 | 图书资源基类 + 一般图书/杂志/电子资源，增删改查、增减数量、借还 | `Book.h` 继承树 + `Library.cpp` 管理功能 |
| 四 多态与虚函数 | 虚函数声明/定义/调用、虚析构、基类指针数组 | `Book.h:43-49,52`、`User.h:57-64`、`Library.h:42,43` |
| 五 模板与 vector | vector 增删、模板 | `Util.h:138,146` 模板 + `Library.cpp` 的 push_back/erase/clear/sort |
| 六 输入输出流 | fstream 存对象、重启可读、关闭时保存 | `Library.cpp:32 load()` / `Library.cpp:87 save()` |
| 答辩 | 用户登录、用户管理、完整小型系统 | `Library.cpp:405-511` + 全部菜单 |

---

## 六、三个调试断点（IDE 调试分，建议现场演）

| 断点 | 位置 | 看点 |
|---|---|---|
| 借书入口 | `User.cpp:79` | 监视 `book` 的真实类型；F10 走过四道关卡；看 `canBorrow(*book)` 与 `book->borrowDays()` 走的是哪个派生类 |
| 权限差异 | `User.cpp:161` | 学生借电子资源时看 `b.isDigital()` 返回 true，`canBorrow` 返回 false |
| 反序列化 | `Library.cpp:68` | 左边 `line` 是文件原文，右边 `BorrowRecord` 是填好的对象；观察扁平文本如何挂到人身上 |

---

## 七、常见问题

- **找不到数据 / 提示生成默认数据**：程序用相对路径打开三个 txt，工作目录必须是项目根目录。VS Code F5 和双击 exe 都满足；换目录启动 exe 会另建一套数据。
- **中文乱码**：`main.cpp:19` 的 `ConsoleUtf8` 已把控制台切到 UTF-8；若用 MSVC 编译，`CMakeLists.txt` 里加了 `/utf-8`。
- **exe 被占用导致编译失败**：先关闭正在运行的程序窗口再编译。
- **`12abc` 之类的输入**：`readInt` 会回显原文并提示输编号，不会静默截成 12。
- **想重置演示数据**：删除 `books.txt` / `users.txt` / `records.txt` 后重新运行。

> 行号绑定本版源码。答辩前若改动代码，指行号前用 Ctrl+G 跳一下确认。
