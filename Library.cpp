// ============================================================
// Library.cpp : 图书借阅管理系统实现
//
// 【阅读建议】本文件按十节组织，每节开头都说明了它解决什么问题：
//   一、文件读写       —— 关闭程序后数据不丢（实验六）
//   二、查找工具       —— 复用模板函数，避免四份 for 循环
//   三、主流程与登录   —— 一次虚函数调用决定进哪个菜单
//   四、用户注册/添加  —— 注册与"管理员添加"共用一段逻辑
//   五、菜单           —— 角色与功能项的对应关系
//   六、图书资源管理   —— 增删改查 + 数量增减
//   七、借阅/归还      —— 依赖关系的调用现场
//   八、用户管理       —— 改/删/列，含删除保护
//   九、默认数据       —— 首次运行的演示数据
//   十、输入工具       —— 所有键盘输入的统一出口
//
// 【这个类里"没有"什么】
//   没有借阅权限判断、没有借期天数、没有罚金标准、没有字段校验。
//   它们分别属于 Reader、Book、Record、Person。本类只做三件事：
//   持有对象、驱动流程、读写文件。所以改业务规则时不必读这个文件。
// ============================================================
#include "Library.h"

#include "Admin.h"
#include "EBook.h"
#include "Magazine.h"
#include "PaperBook.h"
#include "Reader.h"
#include "Student.h"
#include "Teacher.h"
#include "Util.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>

// 关键字匹配规则只写一份：查询（searchBooks）与借还书定位
// （findBooksByKeyword）共用，避免出现"这边查得到、那边说找不到"。
// 注意参数 k 已经是小写，函数内部也把字段转小写，中文原样保留。
namespace {
bool matchKeyword(const Book& b, const std::string& k) {
    return toLower(b.getIsbn()).find(k)      != std::string::npos ||
           toLower(b.getTitle()).find(k)     != std::string::npos ||
           toLower(b.getAuthor()).find(k)    != std::string::npos ||
           toLower(b.getPublisher()).find(k) != std::string::npos;
}
}   // 匿名命名空间：只在本文件内可见，不会污染其他文件

// 三个数据文件名集中在此定义（声明在 Library.h 里）。
// 用静态成员而不是全局变量：名字被限定在 Library 作用域内，
// 不会与其他文件的同名常量冲突。
const char* Library::BOOK_FILE   = "books.txt";
const char* Library::USER_FILE   = "users.txt";
const char* Library::RECORD_FILE = "records.txt";

// ============================================================
// 构造 / 拷贝 / 赋值 / 析构（三法则）
//
// 【为什么必须写这三个函数】
//   Library 内部通过 new 创建了图书和用户对象。如果依赖编译器生成的
//   默认拷贝，得到的是"浅拷贝"：两个 Library 的 vector 里存着指向
//   同一批对象的指针。任何一个先析构，另一边的指针就变成野指针，
//   再次使用或析构时程序崩溃（double free）。
//   所以：拷贝 = 逐元素 clone 出全新的对象；析构 = 交给 unique_ptr。
// ============================================================
Library::Library() : current_(0) {}

// 拷贝构造函数：逐元素调用 clone() 完成深拷贝。
// 【为什么用 clone() 而不是 *ptr】只写 *books_[i] 得到的是 Book 对象，
// 派生类部分会被"切片"掉（丢失书架、期号等字段）。clone() 是虚函数，
// 它会按真实类型 new 出完整的派生类对象。
// current_ 不能直接复制指针（那会指向 other 的对象），
// 而是按账号在自己的容器里重新找一遍。
Library::Library(const Library& other) : current_(0) {
    for (std::string::size_type i = 0; i < other.books_.size(); ++i) {
        books_.push_back(std::unique_ptr<Book>(other.books_[i]->clone()));
    }
    for (std::string::size_type i = 0; i < other.users_.size(); ++i) {
        users_.push_back(std::unique_ptr<Person>(other.users_[i]->clone()));
    }
    if (other.current_ != 0) current_ = findUser(other.current_->getUsername());
}

// 拷贝赋值：copy-and-swap 惯用法。
// 【它解决了什么】直接逐成员赋值的话，异常安全无法保证：若复制到一半
// 抛异常，*this 已处于半新半旧的破碎状态。这里的做法是先构造一个
// 临时副本（复制失败就根本不会动 *this），成功后用 swap 交换指针，
// 临时对象析构时自动释放旧数据。
// if (this != &other) 解决自赋值（a = a）问题 —— 否则会先删掉自己再读自己。
Library& Library::operator=(const Library& other) {
    if (this != &other) {
        // 先记下当前登录者的账号：swap 之后 current_ 会指向旧容器里的对象，
        // 必须在新容器里重新绑定，否则成悬空指针
        std::string curName = (other.current_ != 0) ? other.current_->getUsername() : "";
        Library tmp(other);          // 深拷贝一份（可能抛异常，但 *this 未被改动）
        books_.swap(tmp.books_);     // 交换后 tmp 持有旧数据，析构时释放
        users_.swap(tmp.users_);
        current_ = curName.empty() ? 0 : findUser(curName);
    }
    return *this;
}

// 析构函数：本体为空是因为成员是 unique_ptr —— vector 析构时会对每个
// 元素调用 unique_ptr 的析构，进而 delete 掉多态对象。
// 【前提】Book / Person 的析构函数必须声明为 virtual（见各自头文件），
// 否则 delete 基类指针时派生类成员不会被释放。
Library::~Library() {}

// ============================================================
// 一、文件读写（实验六：输入输出流）
//
// 【解决】"关掉程序数据全丢"的问题。
// 思路：每个对象自己会 serialize 成一行文本，Library 只负责按行读写，
// 不需要知道各类的字段细节 —— 加一种新资源类型，本文件一行都不用改。
// ============================================================
void Library::loadData() {
    // 先清空：本函数可能被调用多次（例如将来加"重新加载"功能），
    // 不清空会导致数据重复
    books_.clear();
    users_.clear();
    current_ = 0;

    std::string line;

    // ---- 1. 用户：role|username|password|name|id|dept|maxBorrow|extra ----
    // 【为什么先读用户】借阅记录要挂到读者身上，读者必须先存在。
    std::ifstream finUser(USER_FILE);
    if (finUser) {
        int lineNo = 0;
        while (std::getline(finUser, line)) {
            ++lineNo;
            if (trim(line).empty()) continue;      // 跳过空行（文件末尾常见）
            std::unique_ptr<Person> p = Person::parse(line);
            if (!p) {
                // 【解决】一行数据损坏导致整个文件读不进来的问题：
                // 只警告并跳过这一行，其余几百条照常加载
                std::cerr << "警告：用户文件第 " << lineNo << " 行无法解析，已跳过 -> " << line << "\n";
                continue;
            }
            // 重复账号会让登录出现歧义（找到哪一个？），直接拒绝后一条
            if (findUser(p->getUsername()) != 0) {
                std::cerr << "警告：账号 " << p->getUsername() << " 重复，已跳过。\n";
                continue;
            }
            users_.push_back(std::move(p));   // 转移所有权，不复制
        }
    } else {
        // 文件不存在不是错误（首次运行），下面会用默认数据兜底
        std::cout << "提示：未找到 " << USER_FILE << "，将创建默认数据。\n";
    }

    // ---- 2. 图书：type|isbn|title|author|publisher|year|count|available|extra1|extra2 ----
    std::ifstream finBook(BOOK_FILE);
    if (finBook) {
        int lineNo = 0;
        while (std::getline(finBook, line)) {
            ++lineNo;
            if (trim(line).empty()) continue;
            std::unique_ptr<Book> b = Book::parse(line);
            if (!b) {
                std::cerr << "警告：图书文件第 " << lineNo << " 行无法解析，已跳过 -> " << line << "\n";
                continue;
            }
            if (findBookByIsbn(b->getIsbn()) != 0) {
                std::cerr << "警告：ISBN " << b->getIsbn() << " 重复，已跳过。\n";
                continue;
            }
            books_.push_back(std::move(b));
        }
    }

    // ---- 3. 借阅记录：分发给对应的读者 ----
    // 【为什么记录不单独存在 Library 里】因为 Reader 与记录是组合关系，
    // 记录必须挂在读者身上。若存在 Library 里，删用户时就得手动清理
    // 他的记录，容易漏。
    // 【为什么这里叫"分发"】records.txt 是扁平的，每行带 username，
    // 读进来后要按 username 找主人，塞进那个读者的 records_。
    std::ifstream finRec(RECORD_FILE);
    if (finRec) {
        int lineNo = 0;
        while (std::getline(finRec, line)) {
            ++lineNo;
            if (trim(line).empty()) continue;
            BorrowRecord r = BorrowRecord::parse(line);
            if (r.username.empty() || r.isbn.empty()) {
                std::cerr << "警告：记录文件第 " << lineNo << " 行无法解析，已跳过。\n";
                continue;
            }
            // 【解决】用户被删了但记录还在的情况：findReader 返回 0 就跳过，
            // 不让一条孤儿记录让整个加载失败
            Reader* reader = findReader(r.username);
            if (reader == 0) {
                std::cerr << "警告：记录中的用户 " << r.username << " 不存在，已跳过。\n";
                continue;
            }
            reader->addRecord(r);
        }
    }

    // 【首次运行的处理】用户为空说明三个文件都不存在或全损坏，
    // 此时创建一套默认账号与图书，让程序一启动就能演示
    if (users_.empty()) initDefaultData();

    // 统计记录条数：必须遍历每个读者的 records_ 累加，
    // 因为记录并不是集中存放的（这正是组合关系的体现）
    int recCount = 0;
    for (std::string::size_type i = 0; i < users_.size(); ++i) {
        Reader* r = users_[i]->asReader();
        if (r != 0) recCount += static_cast<int>(r->getRecords().size());
    }

    std::cout << ">> 数据加载完成：图书 " << books_.size() << " 种，用户 "
              << users_.size() << " 个，借阅记录 " << recCount << " 条。\n";
}

// 【解决】"数据改动后重启丢失"的问题。
// 三个文件分别写，每个包在独立作用域里 —— 这样每个 ofstream 在
// 作用域结束时立即关闭，下一个文件才能正常打开（Windows 上
// 同时打开同名文件可能被占用）。
void Library::saveData() {
    {   // 用户
        std::ofstream fout(USER_FILE);
        if (!fout) {
            std::cerr << "错误：无法写入 " << USER_FILE << "\n";
        } else {
            // 每行一个对象，写什么由对象自己决定（多态 serialize）
            for (std::string::size_type i = 0; i < users_.size(); ++i) {
                fout << users_[i]->serialize() << '\n';
            }
        }
    }
    {   // 图书
        std::ofstream fout(BOOK_FILE);
        if (!fout) {
            std::cerr << "错误：无法写入 " << BOOK_FILE << "\n";
        } else {
            for (std::string::size_type i = 0; i < books_.size(); ++i) {
                fout << books_[i]->serialize() << '\n';
            }
        }
    }
    {   // 借阅记录（记录随着读者一起保存）
        // 遍历所有用户，只有读者有记录（asReader() 返回非 0）；
        // 管理员被自然跳过，不需要判断角色名
        std::ofstream fout(RECORD_FILE);
        if (!fout) {
            std::cerr << "错误：无法写入 " << RECORD_FILE << "\n";
        } else {
            for (std::string::size_type i = 0; i < users_.size(); ++i) {
                Reader* r = users_[i]->asReader();
                if (r == 0) continue;
                const std::vector<BorrowRecord>& recs = r->getRecords();
                for (std::string::size_type j = 0; j < recs.size(); ++j) {
                    fout << recs[j].serialize() << '\n';
                }
            }
        }
    }
}

// ============================================================
// 二、查找工具（使用 Util.h 中的模板函数，T 为具体类型）
//
// 【解决】"按 ISBN 找书""按账号找人"要写两遍几乎一样的 for 循环。
// findFirstPtr 把遍历逻辑写一次，判断条件用 lambda 传进去：
// 编译器按 T=Book / T=Person 生成两份特化代码，写法上只写一遍。
// lambda 里用 [&isbn] 按引用捕获：目标是 string，避免每次比较都复制。
// ============================================================
Book* Library::findBookByIsbn(const std::string& isbn) const {
    return findFirstPtr(books_, [&isbn](const Book& b) { return b.getIsbn() == isbn; });
}

// 【为什么要这个函数】借书、还书两个入口都要求用户"定位一本书"。
// 原先只收 ISBN，可用户手里只有书名 —— 输入书名一律提示"未找到"，
// 看起来就像功能坏了。这里统一支持模糊匹配：
//   1. ISBN 精确相等 → 立刻就是这一本，不再模糊；
//   2. 否则把关键字和四个字段都转小写做子串匹配（中文不受影响）。
std::vector<Book*> Library::findBooksByKeyword(const std::string& key) const {
    std::vector<Book*> hits;
    if (key.empty()) return hits;

    // 第一轮：ISBN 精确命中。ISBN 是唯一标识，命中就不该再列一堆别的书
    for (std::string::size_type i = 0; i < books_.size(); ++i) {
        if (books_[i]->getIsbn() == key) {
            hits.push_back(books_[i].get());
            return hits;
        }
    }

    // 第二轮：子串模糊匹配（与 searchBooks 共用 matchKeyword 规则）
    std::string k = toLower(key);
    for (std::string::size_type i = 0; i < books_.size(); ++i) {
        Book* b = books_[i].get();
        if (matchKeyword(*b, k)) hits.push_back(b);
    }
    return hits;
}

// 把"关键字"翻译成"一本书"：唯一命中直接返回，多本则列出来让用户选编号。
// 返回 0 表示没找到或用户取消 —— 调用方只需判空，不用关心是哪一种。
Book* Library::pickBookByKeyword(const std::string& key) {
    std::vector<Book*> hits = findBooksByKeyword(key);
    if (hits.empty()) {
        std::cout << ">> 没有找到与「" << key << "」匹配的图书。\n"
                  << "   可先用菜单 1 查询确认书名，或直接输入 ISBN。\n";
        return 0;
    }
    if (hits.size() == 1) return hits[0];

    std::cout << "\n>> 找到 " << hits.size() << " 本匹配的图书，请选择：\n";
    for (std::string::size_type i = 0; i < hits.size(); ++i) {
        std::cout << " " << (i + 1) << ". 《" << hits[i]->getTitle() << "》"
                  << " ISBN:" << hits[i]->getIsbn()
                  << " | 类型:" << hits[i]->getType()
                  << " | 可借:" << hits[i]->getAvailable() << "\n";
    }
    int idx = readInt("请输入编号（0 取消）: ");
    if (idx < 1 || static_cast<std::string::size_type>(idx) > hits.size()) {
        std::cout << ">> 已取消。\n";
        return 0;
    }
    return hits[static_cast<std::string::size_type>(idx - 1)];
}

Person* Library::findUser(const std::string& username) const {
    return findFirstPtr(users_, [&username](const Person& p) { return p.getUsername() == username; });
}

// 【解决】"手上只有 Person*，但想调 Reader 的借书函数"的问题。
// 走 asReader()（虚函数）而不是 dynamic_cast：
// Reader 返回 this，Admin 返回 0，于是返回非 0 就说明"这个用户能借书"。
// 好处是调用方不需要知道有哪些具体角色类。
Reader* Library::findReader(const std::string& username) const {
    Person* p = findUser(username);
    return (p != 0) ? p->asReader() : 0;
}

// 【为什么还需要返回下标的版本】删除元素要用 erase(begin() + idx)，
// 光有指针没法删 —— vector 只能按迭代器/下标删。
// 找不到返回 -1，调用方据此提示"未找到"。
int Library::indexOfBook(const std::string& isbn) const {
    for (std::string::size_type i = 0; i < books_.size(); ++i) {
        if (books_[i]->getIsbn() == isbn) return static_cast<int>(i);
    }
    return -1;
}

int Library::indexOfUser(const std::string& username) const {
    for (std::string::size_type i = 0; i < users_.size(); ++i) {
        if (users_[i]->getUsername() == username) return static_cast<int>(i);
    }
    return -1;
}

// ============================================================
// 三、主流程
// ============================================================
// 【解决】"程序跑一次就结束"的问题：这里是事件循环，
// 每次迭代显示一次主菜单并处理一个操作，直到用户选 0。
// 退出时保存数据 —— 这是"数据不丢"的最后一道保障（每个修改操作
// 其实都已经及时保存，这里再存一次代价很小）。
void Library::run() {
    while (mainMenu()) {
        // 循环显示主菜单，直到用户选择退出
    }
    saveData();
    std::cout << "\n所有数据已保存，感谢使用，再见！\n";
}

// 主菜单：只有三个选项，因为具体功能在登录后才显示 ——
// 这样未登录的人看不到管理功能，也算一种权限隔离
bool Library::mainMenu() {
    std::cout << "\n==============================================\n"
              << "           图书借阅管理系统\n"
              << "     （支持纸质书 / 杂志 / 电子资源）\n"
              << "==============================================\n"
              << " 1. 登录\n"
              << " 2. 注册读者账号\n"
              << " 0. 退出系统\n";
    int choice = readInt("请选择操作: ");
    switch (choice) {
        case 1: login();        return true;
        case 2: createUser(false); return true;   // false：注册不允许造管理员
        case 0: return false;
        case -1: return true;   // 直接回车或非法输入：readInt 已提示过，重画菜单即可
        default: std::cout << ">> 无效选项，请重新输入！\n"; return true;
    }
}

// 【登录：多态分派的发生地】
// 三个步骤：找人 → 校验密码 → 按权限进不同菜单。
// 注意最后那两行 if：整个程序里**没有一处**写过角色名字符串比较，
// 全靠 canManageBooks() 这一个虚函数分派。
void Library::login() {
    std::cout << "\n---------- 用户登录 ----------\n";
    std::string username = readLine("请输入账号（输入 0 返回主菜单）: ");
    if (username.empty() || username == "0") return;

    std::string pwd = readLine("请输入密码: ");

    // 账号不存在与密码错误给同一句提示：不泄露"这个账号存在"
    Person* p = findUser(username);
    if (p == 0 || !p->checkPassword(pwd)) {
        std::cout << ">> 登录失败：账号或密码错误！\n";
        return;
    }

    // current_ 只是"当前操作者"的观察指针，不拥有对象
    // （对象的生命周期由 users_ 里那个 unique_ptr 负责）
    current_ = p;
    std::cout << ">> 登录成功！欢迎您，" << p->getRole() << " " << p->getName() << "。\n";

    // 多态：同一个基类指针，调用出不同角色的菜单与权限
    if (p->canManageBooks()) adminMenu();
    else                     readerMenu();

    // 退出登录后必须置空：否则后面的函数误以为还有人登录，
    // 会在一个已经"登出"的状态下继续操作
    current_ = 0;
    std::cout << ">> 已退出登录，返回主菜单。\n";
}

// ============================================================
// 四、用户注册 / 添加
//
// 【解决】"注册"和"管理员添加用户"其实是同一件事的问题。
// 用一个 allowAdmin 参数区分，两处共用 60 行输入与校验逻辑；
// 唯一的差别是管理员能创建管理员账号、能指定借阅上限。
// ============================================================
void Library::createUser(bool allowAdmin) {
    std::cout << "\n---------- " << (allowAdmin ? "添加借阅人 / 用户" : "注册读者账号") << " ----------\n"
              << " 1. 学生   2. 教师   3. 普通读者";
    if (allowAdmin) std::cout << "   4. 管理员";
    std::cout << "\n";

    // 角色选择映射成"角色名字符串 + 默认上限"，
    // 后面交给 Person::create 用字符串工厂创建对象
    int role = readInt("请选择角色（0 取消）: ");
    std::string roleName;
    int defMax = 0;
    switch (role) {
        case 1: roleName = "student"; defMax = 5;  break;
        case 2: roleName = "teacher"; defMax = 10; break;
        case 3: roleName = "reader";  defMax = 3;  break;
        case 4:
            // 【权限保护】自助注册入口不能造管理员，否则任何人都能提权
            if (!allowAdmin) { std::cout << ">> 注册时不能创建管理员账号！\n"; return; }
            roleName = "admin"; defMax = 0; break;
        case 0: return;
        default: std::cout << ">> 无效的角色！\n"; return;
    }

    // 【输入阶段就校验，而不是等构造时抛异常】
    // 这样能给出针对性的提示（"账号格式不合法"而不是"参数错误"）。
    // 注意：真正把关的仍是 Person 构造函数里的 validate()，
    // 这里的检查只是为了用户体验，属于"双保险"。
    std::string username = readLine("登录账号（3~20 位字母 / 数字 / 下划线）: ");
    if (!Person::isValidUsername(username)) {
        std::cout << ">> 账号格式不合法（3~20 位，只能是字母、数字或下划线）！\n";
        return;
    }
    if (findUser(username) != 0) {
        std::cout << ">> 该账号已存在，请换一个！\n";
        return;
    }

    std::string pwd = readLine("登录密码（不少于 6 位）: ");
    if (!Person::isValidPassword(pwd)) {
        std::cout << ">> 密码不合法（不能少于 6 位）！\n";
        return;
    }
    // 二次确认：防止手滑输错密码后自己都登不进去
    std::string pwd2 = readLine("请再次输入密码: ");
    if (pwd != pwd2) {
        std::cout << ">> 两次输入的密码不一致！\n";
        return;
    }

    std::string name = readLine("姓名: ");
    // 学生填学号、其他填工号：同一个字段，标签随角色变化
    std::string id   = readLine(role == 1 ? "学号: " : "工号: ");
    std::string dept = readLine("院系 / 部门: ");

    // 只有管理员添加用户时才允许自定义上限；自助注册一律用默认值，
    // 否则用户能给自己设 20 本
    int maxBorrow = defMax;
    if (allowAdmin) {
        int v = readInt("最大借阅数量（直接回车使用默认 " + std::to_string(defMax) + " 本）: ");
        if (v >= 0) maxBorrow = v;
    }

    try {
        std::unique_ptr<Person> p = Person::create(roleName, username, pwd, name, id, dept, maxBorrow);
        if (!p) {
            std::cout << ">> 创建失败：角色不正确！\n";
            return;
        }
        // 第 8 个字段：学生是专业、教师是职称。
        // 调虚函数 setExtraInfo，这里不需要判断角色 ——
        // 管理员基类实现是空，调用也不会出错
        if (role == 1)      p->setExtraInfo(readLine("专业（可直接回车跳过）: "));
        else if (role == 2) p->setExtraInfo(readLine("职称（可直接回车跳过）: "));

        users_.push_back(std::move(p));   // 移入容器，所有权转移
        saveData();                       // 立刻落盘，避免异常退出丢数据
        std::cout << ">> " << (allowAdmin ? "添加" : "注册") << "成功！账号：" << username << "\n";
    } catch (const std::exception& e) {
        // 构造时 validate() 抛出的具体原因（哪个字段不合法）直接显示给用户
        std::cout << ">> 创建失败：" << e.what() << "\n";
    }
}

// ============================================================
// 五、菜单
//
// 【两套菜单为什么要分成两个函数】
// 功能项数量（6 vs 11）与语义完全不同，硬塞进一个函数会变成
// 大 switch + 一堆 if。分成两个，每个只处理本角色的选项，
// 编号与各自 printMenu() 的输出一一对应。
//
// 【共同点】循环条件的 current_ != 0：一旦登出（被置空）就退出循环，
// 不用额外的标志变量。
// ============================================================
void Library::readerMenu() {
    while (current_ != 0) {
        current_->printMenu();      // 虚函数：不同角色显示不同菜单
        int choice = readInt("请选择操作: ");
        switch (choice) {
            case 0: return;
            case 1: searchBooks();    break;
            case 2: borrowBook();     break;
            case 3: returnBook();     break;
            case 4: showMyRecords();  break;
            case 5: changeMyInfo();   break;
            case 6: changePassword(); break;
            case -1: break;           // 回车/非法输入：readInt 已提示，直接重画菜单
            default: std::cout << ">> 无效选项，请重新输入！\n";
        }
    }
}

void Library::adminMenu() {
    while (current_ != 0) {
        current_->printMenu();
        int choice = readInt("请选择操作: ");
        switch (choice) {
            case 0:  return;
            case 1:  searchBooks();      break;
            case 2:  addBook();          break;
            case 3:  modifyBook();       break;
            case 4:  removeBook();       break;
            case 5:  changeBookCount();  break;
            case 6:  createUser(true);   break;   // true：管理员可造管理员
            case 7:  modifyUser();       break;
            case 8:  removeUser();       break;
            case 9:  listUsers();        break;
            case 10: showAllRecords();   break;
            case 11: changePassword();   break;
            case -1: break;              // 回车/非法输入：readInt 已提示，直接重画菜单
            default: std::cout << ">> 无效选项，请重新输入！\n";
        }
    }
}

// ============================================================
// 六、图书资源管理
// ============================================================
// 【解决】"只能看全部，没法按条件找"的问题。三种查询方式：
//   1) 关键字：书名/作者/ISBN/出版社 任一包含即命中（用户往往记不全）
//   2) 按类型：纸质书 / 杂志 / 电子资源
//   3) 全部并按书名排序
void Library::searchBooks() {
    std::cout << "\n---------- 查询图书 / 电子资源 ----------\n"
              << " 1. 按关键字查询（书名 / 作者 / ISBN / 出版社）\n"
              << " 2. 按资源类型查询\n"
              << " 3. 显示全部（按书名排序）\n";
    // 【为什么不用 readInt】这一层只认 1/2/3，但用户手里拿的是书名，
    // 经常直接把书名敲进来。用 readLine 拿到原文后就能兼容：
    //   数字 1/2/3 → 走对应方式；非法数字 → 明确提示；
    //   非数字文字 → 直接当成关键字查询，并顺带告诉他规范操作。
    // 这样既不会让用户白输一遍，也避免了"不是编号 + 无效的查询方式"双重报错。
    std::string line = readLine("请选择查询方式（1/2/3，0 取消；也可直接输入书名）: ");
    if (line.empty() || line == "0") return;

    if (line != "1" && line != "2" && line != "3") {
        bool allDigits = (line.find_first_not_of("0123456789") == std::string::npos);
        if (allDigits) {
            std::cout << ">> 没有「" << line << "」这个查询方式，请输入 1 / 2 / 3（0 取消）。\n";
            return;
        }
        std::cout << ">> 已按「" << line << "」直接查询。\n"
                  << "   （规范操作：先输 1，再在下一个提示里输关键字）\n";
        std::vector<Book*> list = findBooksByKeyword(line);
        printBookList(list);
        return;
    }
    int mode = line[0] - '0';

    std::vector<Book*> list;   // 只存指针，不复制对象（不拥有所有权）

    if (mode == 1) {
        std::string key = readLine("请输入关键字（直接回车显示全部）: ");
        // 【为什么统一转小写】原来直接用 find 比较是区分大小写的，
        // 输入 "c++" 就查不到《C++ Primer》—— 用户被迫记住书名的大小写。
        // 现在关键字和字段都过一遍 toLower 再比，c++ / C++ 都能命中；
        // 中文不受影响（toLower 只处理 ASCII 字节）。
        // 空关键字时 matchKeyword 里的 find("") 恒为 0 → 返回全部，
        // 所以不必单独写"显示全部"的分支。
        std::string k = toLower(key);
        list = filterPtrs(books_, [&k](const Book& b) { return matchKeyword(b, k); });
        printBookList(list);
    } else if (mode == 2) {
        std::cout << " 1. 纸质书   2. 杂志   3. 电子资源\n";
        int type = readInt("请选择类型: ");
        if (type == -1) return;   // readInt 已回显原话并提示，不再叠加"无效的类型"
        std::string typeName;
        if (type == 1)      typeName = "纸质书";
        else if (type == 2) typeName = "杂志";
        else if (type == 3) typeName = "电子资源";
        else { std::cout << ">> 无效的类型！\n"; return; }

        // 用 getType()（虚函数）比较而不是 dynamic_cast：
        // 加一种资源类型时，这里不用改（只需保证新类返回自己的类型名）
        list = filterPtrs(books_, [&typeName](const Book& b) { return b.getType() == typeName; });
        printBookList(list);
    } else if (mode == 3) {
        for (std::string::size_type i = 0; i < books_.size(); ++i) {
            list.push_back(books_[i].get());   // .get() 取出裸指针，不转移所有权
        }
        // 使用重载的 operator< 按书名排序。
        // 注意排序的是指针数组，books_ 本身的顺序不变 ——
        // 这样"按书名看"和"入库顺序"两个视图可以共存
        std::sort(list.begin(), list.end(), [](Book* a, Book* b) { return *a < *b; });
        printBookList(list);
    } else {
        std::cout << ">> 无效的查询方式！\n";
    }
}

// 【解决】"三种书打印格式不一致"的问题。
// 这里只写一句 cout << *list[i]，输出格式由 Book::display（虚函数）
// 决定：公共字段一致，特有字段各自补。加新类型不用改这里。
void Library::printBookList(const std::vector<Book*>& list) const {
    std::cout << "------------------------------------------------------------\n";
    if (list.empty()) {
        // 【为什么要加提示】原来只输出一句"没有符合条件的图书"，
        // 用户容易误以为是自己输入格式错了，而不是"确实没这本书"。
        // 这里明确告诉他下一步能怎么做。
        std::cout << "（没有符合条件的图书）\n"
                  << "  提示：直接回车显示全部；也可以换成书名 / 作者 / ISBN 的\n"
                  << "        一小段再试（关键字不区分大小写）。\n";
        std::cout << "------------------------------------------------------------\n";
        return;
    }
    for (std::string::size_type i = 0; i < list.size(); ++i) {
        // operator<< 内部调用虚函数 display，不同类型打印不同信息
        std::cout << " " << (i + 1) << ". " << *list[i] << "\n";
    }
    std::cout << "------------------------------------------------------------\n"
              << "共 " << list.size() << " 种图书。\n";
}

// 【解决】"新增资源要分别写三套输入流程"的问题。
// 公共字段只问一次，只有特有字段按类型分别问，
// 最后统一 push_back 到同一个 vector<unique_ptr<Book>>。
void Library::addBook() {
    std::cout << "\n---------- 添加图书 / 资源 ----------\n"
              << " 1. 纸质书   2. 杂志   3. 电子资源\n";
    int type = readInt("请选择资源类型（0 取消）: ");
    if (type == 0) return;
    if (type < 1 || type > 3) {
        std::cout << ">> 无效的资源类型！\n";
        return;
    }

    // 【ISBN 先查重】为什么不能直接再加一条：同一个 ISBN 出现两次，
    // 按 ISBN 借书时只会找到第一条，另一条的库存永远不变，账就乱了。
    // 想要更多复本应该走"增加馆藏数量"。
    std::string isbn = readLine("ISBN（10 位或 13 位，可含 - 分隔）: ");
    if (!Book::isValidIsbn(isbn)) {
        std::cout << ">> ISBN 不合法（应为 10 位或 13 位）！\n";
        return;
    }
    if (findBookByIsbn(isbn) != 0) {
        std::cout << ">> 该 ISBN 已存在，请使用「增加 / 减少馆藏数量」功能！\n";
        return;
    }

    std::string title     = readLine("书名: ");
    // 杂志没有"作者"，填的是主办单位 —— 同一字段，标签不同
    std::string author    = readLine(type == 2 ? "主办单位: " : "作者: ");
    std::string publisher = readLine("出版社: ");
    int year  = readInt("出版年份: ");
    int count = readInt("馆藏数量: ");

    try {
        // 【为什么用 new 之后再包进 unique_ptr】
        // 直接 unique_ptr<Book>(new PaperBook(...)) 是"先构造再托管"，
        // 若构造函数抛异常（字段不合法），new 出来的内存由编译器自动释放，
        // 不会泄漏。参数从 readLine 里拿，所以必须先问完再 new。
        if (type == 1) {
            std::string shelf = readLine("书架位置（如 A-01）: ");
            int pages = readInt("页数: ");
            books_.push_back(std::unique_ptr<Book>(
                new PaperBook(isbn, title, author, publisher, year, count, shelf, pages)));
        } else if (type == 2) {
            std::string issue = readLine("期号（如 2024-03）: ");
            std::string cycle = readLine("刊期（周刊 / 半月刊 / 月刊 / 季刊）: ");
            books_.push_back(std::unique_ptr<Book>(
                new Magazine(isbn, title, author, publisher, year, count, issue, cycle)));
        } else {
            std::string format = readLine("文件格式（PDF / EPUB / TXT）: ");
            double sizeMB = readDouble("文件大小（MB）: ");
            books_.push_back(std::unique_ptr<Book>(
                new EBook(isbn, title, author, publisher, year, count, format, sizeMB)));
        }
        saveData();
        std::cout << ">> 添加成功！\n";
    } catch (const std::exception& e) {
        // validate() 或子类校验抛出：都在这一个 catch 里处理，
        // 因为它们的异常类型都是 std::invalid_argument（is-a std::exception）
        std::cout << ">> 添加失败：" << e.what() << "\n";
    }
}

// 【解决】"改书只能删了重加"的问题。
// 公共字段用基类的 setXxx（自带校验）；
// 特有字段必须知道具体类型，这里用 dynamic_cast 逐个试。
// 【为什么这里用 dynamic_cast 而不用虚函数】
//   改造特有字段需要"写"，每种类型的字段名和数量都不同
//   （书架+页数 / 期号+刊期 / 格式+大小），很难用一个统一接口表达。
//   dynamic_cast 在这里是合适的工具：它是"运行时类型查询"，
//   转换失败返回 0，不会抛异常（对指针而言）。
void Library::modifyBook() {
    std::string isbn = readLine("请输入要修改的图书 ISBN（0 取消）: ");
    if (isbn.empty() || isbn == "0") return;

    Book* b = findBookByIsbn(isbn);
    if (b == 0) {
        std::cout << ">> 未找到该图书！\n";
        return;
    }
    std::cout << "当前信息：" << *b << "\n"
              << " 1. 书名   2. 作者   3. 出版社   4. 出版年份   5. 该类型特有信息\n";
    int field = readInt("请选择要修改的字段（0 取消）: ");
    if (field == 0) return;

    try {
        switch (field) {
            case 1: b->setTitle(readLine("新书名: "));         break;
            case 2: b->setAuthor(readLine("新作者 / 主办单位: ")); break;
            case 3: b->setPublisher(readLine("新出版社: "));    break;
            case 4: b->setYear(readInt("新年份: "));            break;
            case 5: {
                // 类型特有信息：借助 dynamic_cast 判断真实的派生类类型。
                // 三个里最多只有一个非 0（因为它们是互斥的派生类）。
                PaperBook* pb = dynamic_cast<PaperBook*>(b);
                Magazine*  mg = dynamic_cast<Magazine*>(b);
                EBook*     eb = dynamic_cast<EBook*>(b);
                if (pb != 0) {
                    // 回车表示不改：避免"只想改页数却被迫重输书架"
                    std::string shelf = readLine("新书架位置（回车保持不变）: ");
                    int pages = readInt("新页数（0 表示保持不变）: ");
                    if (!shelf.empty()) pb->setShelf(shelf);
                    if (pages > 0)      pb->setPages(pages);
                } else if (mg != 0) {
                    std::string issue = readLine("新期号（回车保持不变）: ");
                    std::string cycle = readLine("新刊期（回车保持不变）: ");
                    if (!issue.empty()) mg->setIssue(issue);
                    if (!cycle.empty()) mg->setCycle(cycle);
                } else if (eb != 0) {
                    std::string format = readLine("新文件格式（回车保持不变）: ");
                    double sizeMB = readDouble("新文件大小 MB（0 表示保持不变）: ");
                    if (!format.empty()) eb->setFormat(format);
                    if (sizeMB > 0.0)    eb->setSizeMB(sizeMB);
                }
                break;
            }
            default:
                std::cout << ">> 无效的字段！\n";
                return;
        }
        saveData();
        // 改完立刻回显完整信息：用户能确认改动生效，也能发现改错
        std::cout << ">> 修改成功！修改后：" << *b << "\n";
    } catch (const std::exception& e) {
        std::cout << ">> 修改失败：" << e.what() << "\n";
    }
}

// 【解决】"书被借走还能被删掉"的问题。
// 如果允许删除已借出的书，那么读者还书时会找不到 ISBN，
// 借阅记录变成孤儿，罚金也算不出来。
void Library::removeBook() {
    std::string isbn = readLine("请输入要删除的图书 ISBN（0 取消）: ");
    if (isbn.empty() || isbn == "0") return;

    int idx = indexOfBook(isbn);
    if (idx < 0) {
        std::cout << ">> 未找到该图书！\n";
        return;
    }

    // 【删除保护】已借出 = 总量 - 可借。只要还有人没还，就拒绝删除。
    // 这是"组合/依赖关系"在业务上的一处体现：书被读者依赖着，不能随便拿走。
    Book* b = books_[idx].get();
    int borrowed = b->getCount() - b->getAvailable();
    if (borrowed > 0) {
        std::cout << ">> 该图书还有 " << borrowed << " 本尚未归还，不能删除！\n";
        return;
    }

    // 删除前回显 + 二次确认：不可逆操作必须让用户看清删的是哪一条
    std::cout << "即将删除：" << *b << "\n";
    if (!confirm("确认删除吗？(y/n): ")) {
        std::cout << ">> 已取消删除。\n";
        return;
    }

    // erase 会销毁该位置的 unique_ptr，进而 delete 掉 Book 对象
    // （虚析构保证派生类部分也被正确释放）
    books_.erase(books_.begin() + idx);   // vector 的 erase 删除对象并释放内存
    saveData();
    std::cout << ">> 删除成功！\n";
}

// 【解决】"同一本书要加 3 本只能新建 3 条记录"的问题。
// 拆成"增加/减少"两个方向，减少时不能减到比已借出还少。
void Library::changeBookCount() {
    std::string isbn = readLine("请输入图书 ISBN（0 取消）: ");
    if (isbn.empty() || isbn == "0") return;

    Book* b = findBookByIsbn(isbn);
    if (b == 0) {
        std::cout << ">> 未找到该图书！\n";
        return;
    }
    std::cout << "当前：" << *b << "\n"
              << " 1. 增加馆藏数量   2. 减少馆藏数量\n";
    int op = readInt("请选择操作（0 取消）: ");
    if (op == 0) return;

    int n = readInt("数量: ");
    if (n <= 0) {
        std::cout << ">> 数量必须大于 0！\n";
        return;
    }

    try {
        if (op == 1) {
            // 增加：setCount 内部会按"已借出数"重算可借数
            b->setCount(b->getCount() + n);
        } else if (op == 2) {
            // 【减少时的双重保护】
            //   这里先检查"可借数量是否够减"（业务层：不能把已借出的书减掉）；
            //   Book::setCount 里还有一道"新总量不得小于已借出数"（数据层）。
            //   两层都保留：前者给出更友好的提示，后者保证任何调用路径都安全。
            if (n > b->getAvailable()) {
                std::cout << ">> 可借数量不足（当前可借 " << b->getAvailable()
                          << " 本），不能减少 " << n << " 本！\n";
                return;
            }
            b->setCount(b->getCount() - n);
        } else {
            std::cout << ">> 无效的操作！\n";
            return;
        }
        saveData();
        std::cout << ">> 调整成功：" << *b << "\n";
    } catch (const std::exception& e) {
        std::cout << ">> 调整失败：" << e.what() << "\n";
    }
}

// ============================================================
// 七、借阅 / 归还（依赖关系：把 Book* 交给 Reader 的成员函数处理）
//
// 【本节的写法是整份代码里最值得注意的一处】
//   Library 拿到 ISBN 后只做三件事：找到书的指针、把它交给 reader、
//   打印 reader 返回的消息。借不借得到、借几天、算不算逾期 —— 一句判断
//   都没有。这正是"依赖关系"与"职责分离"的体现：
//   Library::borrowBook 依赖 Reader::borrowBook，Reader 依赖 Book 的接口。
// ============================================================
void Library::borrowBook() {
    // 【为什么先取 Reader*】借书是读者的行为，管理员没有这个能力。
    // asReader() 在 Admin 里返回 0，于是这里一句判断就拦住了管理员 ——
    // 不用写"if (角色 == 管理员)"。
    Reader* reader = current_->asReader();
    if (reader == 0) {
        std::cout << ">> 管理员不参与图书借阅！\n";
        return;
    }

    std::string key = readLine("请输入要借阅图书的 ISBN 或书名（0 取消）: ");
    if (key.empty() || key == "0") return;

    // 【为什么不再只认 ISBN】用户手里只有书名，背不出 13 位数字。
    // pickBookByKeyword 会先试 ISBN 精确匹配，再按书名/作者模糊找；
    // 命中多本时列出来让他选，避免"输入正确却说找不到"的错觉。
    Book* b = pickBookByKeyword(key);
    if (b == 0) return;
    std::cout << "图书信息：" << *b << "\n";   // 借之前让用户确认是哪一本

    std::string msg;
    // 【关键一行】把书指针交给读者。borrowBook 内部会做四项检查
    // （存在、权限、库存、上限），并通过指针真正修改库存。
    // 只有真的借成功了才存盘，失败时不产生任何写操作。
    if (reader->borrowBook(b, today(), msg)) {   // 依赖：Reader 使用 Book 指针
        saveData();
    }
    std::cout << msg << "\n";
}

void Library::returnBook() {
    Reader* reader = current_->asReader();
    if (reader == 0) {
        std::cout << ">> 管理员不参与图书归还！\n";
        return;
    }

    // 【为什么先列"我的未归还记录"，而不是让用户背 ISBN】
    // 还书时用户脑子里只有书名，ISBN 根本记不住。原来只收 ISBN，
    // 输书名就提示"未找到"，看起来像功能坏了。这里直接把本人还没还的
    // 书记出来编号，点一下就能还，同时顺带让他确认还的是哪一本。
    const std::vector<BorrowRecord>& recs = reader->getRecords();
    std::vector<int> pending;               // 存下标而不是拷贝记录，省一次深拷贝
    for (std::string::size_type i = 0; i < recs.size(); ++i) {
        if (!recs[i].returned) pending.push_back(static_cast<int>(i));
    }
    if (pending.empty()) {
        std::cout << ">> 你当前没有未归还的图书。\n";
        return;
    }

    std::cout << "\n---------- 我的未归还借阅 ----------\n";
    for (std::string::size_type j = 0; j < pending.size(); ++j) {
        const BorrowRecord& r = recs[static_cast<std::string::size_type>(pending[j])];
        // 书的借期由类型决定；书若已被删除，退化成默认 30 天，只影响显示
        Book* pb   = findBookByIsbn(r.isbn);
        int   days = (pb != 0) ? pb->borrowDays() : 30;
        std::cout << " " << (j + 1) << ". 《" << r.bookTitle << "》"
                  << " ISBN:" << r.isbn
                  << " | 借出:" << r.borrowDate
                  << " | 应还:" << addDays(r.borrowDate, days) << "\n";
    }

    std::string line = readLine("请输入要归还的编号（也可输入书名/ISBN，0 取消）: ");
    if (line.empty() || line == "0") return;

    Book* b = 0;
    // 纯数字且落在列表范围内 → 当"编号"解释；其余一律当"书名/ISBN"关键字。
    // 注意 ISBN 本身也是数字，但它远超列表长度，会自然落到关键字分支。
    bool allDigits = (line.find_first_not_of("0123456789") == std::string::npos);
    if (allDigits && std::stoi(line) >= 1 &&
        std::stoi(line) <= static_cast<int>(pending.size())) {
        int chosen = std::stoi(line);                                            // 用户看到的编号（从 1 开始）
        int recIdx = pending[static_cast<std::string::size_type>(chosen - 1)];    // 编号 → 真实记录下标
        b = findBookByIsbn(recs[static_cast<std::string::size_type>(recIdx)].isbn);
        if (b == 0) {
            std::cout << ">> 这本书已从馆藏中删除，无法在系统里归还，请联系管理员。\n";
            return;
        }
    } else {
        b = pickBookByKeyword(line);
        if (b == 0) return;
    }

    std::string msg;
    // returnBook 内部负责：确认这本书确实是本人借的、结算逾期天数与罚金、
    // 把库存 +1、把记录标记为已归还。Library 只等结果。
    if (reader->returnBook(b, today(), msg)) {
        saveData();
    }
    std::cout << msg << "\n";
}

// 【解决】"读者不知道自己借了几本、什么时候该还"的问题。
// 逐个记录显示借出/应还/归还日期，并现算未还记录的逾期与罚金。
void Library::showMyRecords() {
    Reader* reader = current_->asReader();
    if (reader == 0) {
        std::cout << ">> 管理员没有借阅记录！\n";
        return;
    }
    std::cout << "\n---------- 我的借阅记录 ----------\n";

    const std::vector<BorrowRecord>& recs = reader->getRecords();
    if (recs.empty()) {
        std::cout << "（暂无借阅记录）\n";
        return;
    }

    std::string now = today();
    int    borrowing = 0;
    double totalFine = 0.0;

    for (std::string::size_type i = 0; i < recs.size(); ++i) {
        const BorrowRecord& rec = recs[i];
        // 【为什么要用 ISBN 再查一次书】借期和日罚金由图书类型决定，
        // 而记录里只存了 ISBN 和书名。查不到时给默认值（30 天、不罚款），
        // 保证书被删了也还能显示记录，只是不精确。
        Book* b = findBookByIsbn(rec.isbn);
        int    days   = (b != 0) ? b->borrowDays() : 30;
        double perDay = (b != 0) ? b->finePerDay() : 0.0;
        int    overdue = rec.overdueDays(now, days);
        // 已归还：用结算时定下的 fine；未归还：按今天现算，让用户看到
        // "再拖下去要交多少"
        double fine    = rec.returned ? rec.fine : rec.fineAmount(now, days, perDay);

        if (!rec.returned) ++borrowing;
        totalFine += fine;

        std::cout << " " << (i + 1) << ". "
                  << (rec.returned ? "[已归还] " : "[借阅中] ")
                  << "《" << rec.bookTitle << "》"
                  << " ISBN:" << rec.isbn
                  << " | 借出:" << rec.borrowDate
                  << " | 应还:" << addDays(rec.borrowDate, days)
                  << " | 归还:" << (rec.returned ? rec.returnDate : std::string("--"));
        if (overdue > 0) std::cout << " | 逾期 " << overdue << " 天，罚金 " << fine << " 元";
        std::cout << "\n";
    }

    std::cout << "------------------------------------------------------------\n"
              << " 共 " << recs.size() << " 条记录，其中借阅中 " << borrowing << " 本，"
              << "累计罚金 " << totalFine << " 元（借阅上限 " << current_->getMaxBorrow() << " 本）。\n";
    // 【为什么补这一句】记录前面的 1. 2. 只是序号，很容易被当成菜单项，
    // 用户回到菜单后接着输入序号或书名，就被判成"无效选项"。
    // 这里明确一次，避免"看着像可点、点了没反应"的误会。
    std::cout << "（以上 1、2… 仅为记录序号，不是菜单项；要归还图书请回菜单选 3）\n";
}

// 【解决】"管理员看不到全馆借阅情况"的问题。
// 与 showMyRecords 的差别：这里遍历所有用户，跳过没有记录能力的角色。
void Library::showAllRecords() {
    std::cout << "\n---------- 全部借阅记录 ----------\n";
    std::string now = today();
    int    total = 0;
    double fineSum = 0.0;

    for (std::string::size_type i = 0; i < users_.size(); ++i) {
        // 用 asReader() 过滤：管理员返回 0，自然跳过，
        // 不需要写 if (角色 == 管理员) continue
        Reader* r = users_[i]->asReader();
        if (r == 0) continue;
        const std::vector<BorrowRecord>& recs = r->getRecords();
        for (std::string::size_type j = 0; j < recs.size(); ++j) {
            const BorrowRecord& rec = recs[j];
            Book* b = findBookByIsbn(rec.isbn);
            int    days   = (b != 0) ? b->borrowDays() : 30;
            double perDay = (b != 0) ? b->finePerDay() : 0.0;
            int    overdue = rec.overdueDays(now, days);
            double fine    = rec.returned ? rec.fine : rec.fineAmount(now, days, perDay);

            ++total;
            fineSum += fine;

            // 记录里带了 username，所以不必再显示"这是谁的第几条"
            std::cout << " " << total << ". "
                      << (rec.returned ? "[已归还] " : "[借阅中] ")
                      << "用户:" << rec.username
                      << " | 《" << rec.bookTitle << "》"
                      << " | 借出:" << rec.borrowDate
                      << " | 归还:" << (rec.returned ? rec.returnDate : std::string("--"));
            if (overdue > 0) std::cout << " | 逾期 " << overdue << " 天，罚金 " << fine << " 元";
            std::cout << "\n";
        }
    }
    if (total == 0) {
        std::cout << "（暂无借阅记录）\n";
    } else {
        std::cout << "------------------------------------------------------------\n"
                  << " 共 " << total << " 条记录，累计罚金 " << fineSum << " 元。\n";
    }
}

// ============================================================
// 八、用户管理
// ============================================================
// 【解决】"用户改名、换院系只能重注册"的问题。
// 全部通过 Person 的 setXxx 接口修改，校验在那些函数里，
// 这里不需要重复检查 —— 也不该重复，否则两处规则容易不一致。
void Library::modifyUser() {
    std::string username = readLine("请输入要修改的用户账号（0 取消）: ");
    if (username.empty() || username == "0") return;

    Person* p = findUser(username);
    if (p == 0) {
        std::cout << ">> 未找到该用户！\n";
        return;
    }
    std::cout << "当前信息：";
    p->display(std::cout);     // 虚函数：显示的是该角色自己的完整信息
    std::cout << "\n"
              << " 1. 姓名   2. 院系   3. 学号 / 工号   4. 最大借阅数量   5. 重置密码\n";
    int field = readInt("请选择要修改的字段（0 取消）: ");
    if (field == 0) return;

    try {
        switch (field) {
            case 1: p->setName(readLine("新姓名: "));                 break;
            case 2: p->setDept(readLine("新院系 / 部门: "));           break;
            case 3: p->setId(readLine("新学号 / 工号: "));             break;
            case 4: p->setMaxBorrow(readInt("新的最大借阅数量: "));    break;
            // 管理员重置密码不需要知道原密码 —— 这正是"管理员"的语义
            case 5: p->setPassword(readLine("新密码（不少于 6 位）: ")); break;
            default:
                std::cout << ">> 无效的字段！\n";
                return;
        }
        saveData();
        std::cout << ">> 修改成功！";
        p->display(std::cout);
        std::cout << "\n";
    } catch (const std::exception& e) {
        std::cout << ">> 修改失败：" << e.what() << "\n";
    }
}

// 【解决】"删用户后他的借阅记录没人管"的问题。
// 三道保护：不能删自己、不能删还有书没还的人、删除前二次确认。
void Library::removeUser() {
    std::string username = readLine("请输入要删除的用户账号（0 取消）: ");
    if (username.empty() || username == "0") return;

    Person* p = findUser(username);
    if (p == 0) {
        std::cout << ">> 未找到该用户！\n";
        return;
    }
    // 【保护一】删掉自己会让 current_ 变成悬空指针，
    // 而且管理员把自己删了就再也进不来了
    if (p == current_) {
        std::cout << ">> 不能删除当前登录的账号！\n";
        return;
    }

    // 【保护二】还有书没还就删人，书就永远回不来了（库存永久 -1），
    // 借阅记录也会成为查不到主人的孤儿数据
    Reader* r = p->asReader();
    if (r != 0 && r->currentBorrowCount() > 0) {
        std::cout << ">> 该用户还有 " << r->currentBorrowCount() << " 本图书未归还，不能删除！\n";
        return;
    }

    std::cout << "即将删除用户：";
    p->display(std::cout);
    std::cout << "\n";
    if (!confirm("确认删除吗？(y/n): ")) {
        std::cout << ">> 已取消删除。\n";
        return;
    }

    // erase 会销毁 unique_ptr，进而 delete 该用户对象；
    // 他的 records_ 作为成员随之析构（组合关系：人走记录走）
    int idx = indexOfUser(username);
    users_.erase(users_.begin() + idx);
    saveData();
    std::cout << ">> 删除成功！\n";
}

// 【解决】"管理员不知道系统里有谁"的问题。
// 一句 p->display 就能输出各角色的完整信息：虚函数把"显示什么"
// 交给了对象自己，这里不用写任何 if。
void Library::listUsers() const {
    std::cout << "\n---------- 全部用户 ----------\n";
    if (users_.empty()) {
        std::cout << "（暂无用户）\n";
        return;
    }
    for (std::string::size_type i = 0; i < users_.size(); ++i) {
        std::cout << " " << (i + 1) << ". ";
        users_[i]->display(std::cout);     // 虚函数：不同角色显示各自信息
        std::cout << "\n";
    }
    std::cout << "------------------------------------------------------------\n"
              << "共 " << users_.size() << " 个用户。\n";
}

// 【解决】"读者改自己信息要麻烦管理员"的问题。
// 与 modifyUser 的区别：这里只能改自己，且不允许改借阅上限与密码
// （上限是管理员权限，密码走单独的 changePassword 流程要验原密码）。
void Library::changeMyInfo() {
    std::cout << "\n---------- 修改我的信息 ----------\n"
              << " 1. 姓名   2. 院系   3. 学号 / 工号   4. 专业 / 职称\n";
    int field = readInt("请选择要修改的字段（0 取消）: ");
    if (field == 0) return;

    try {
        switch (field) {
            case 1: current_->setName(readLine("新姓名: "));        break;
            case 2: current_->setDept(readLine("新院系 / 部门: "));  break;
            case 3: current_->setId(readLine("新学号 / 工号: "));    break;
            // setExtraInfo 是虚函数：学生改的是专业、教师改的是职称，
            // 这里一句 if 都不用写
            case 4: current_->setExtraInfo(readLine("新专业 / 职称: ")); break;
            default:
                std::cout << ">> 无效的字段！\n";
                return;
        }
        saveData();
        std::cout << ">> 修改成功！";
        current_->display(std::cout);
        std::cout << "\n";
    } catch (const std::exception& e) {
        std::cout << ">> 修改失败：" << e.what() << "\n";
    }
}

// 【解决】"改密码不验原密码"的安全问题：别人趁你离开电脑就能改。
// 流程：验原密码 → 校验新密码格式 → 二次确认 → 写入。
void Library::changePassword() {
    std::string oldPwd = readLine("请输入原密码（0 取消）: ");
    if (oldPwd == "0") return;
    if (!current_->checkPassword(oldPwd)) {
        std::cout << ">> 原密码错误，修改失败！\n";
        return;
    }

    std::string newPwd = readLine("请输入新密码（不少于 6 位）: ");
    if (!Person::isValidPassword(newPwd)) {
        std::cout << ">> 新密码不合法（不能少于 6 位）！\n";
        return;
    }
    std::string again = readLine("请再次输入新密码: ");
    if (newPwd != again) {
        std::cout << ">> 两次输入的密码不一致！\n";
        return;
    }

    current_->setPassword(newPwd);
    saveData();
    std::cout << ">> 密码修改成功！\n";
}

// ============================================================
// 九、首次运行的默认数据
//
// 【解决】"程序第一次跑起来一片空白，什么也演示不了"的问题。
// 四个账号覆盖四种身份（含管理员），五种资源覆盖三种类型（含杂志），
// 外加一条示例借阅记录 —— 这样一启动就能看到"馆藏 2/3"这样的真实状态，
// 而不是所有书都显示满库存。
// ============================================================
void Library::initDefaultData() {
    std::cout << ">> 检测到首次运行，正在创建默认账号和图书资源...\n";

    // 三种身份 + 管理员。注意 Admin 的上限传 0 —— 与 getMaxBorrow() 恒返回 0
    // 形成双保险
    users_.push_back(std::unique_ptr<Person>(
        new Admin("admin", "admin123", "系统管理员", "A0001", "信息中心", 0)));
    users_.push_back(std::unique_ptr<Person>(
        new Teacher("teacher1", "123456", "张老师", "T1001", "计算机科学与技术学院", 10, "副教授")));
    users_.push_back(std::unique_ptr<Person>(
        new Student("student1", "123456", "李同学", "S2025001", "计算机科学与技术学院", 5, "软件工程")));
    users_.push_back(std::unique_ptr<Person>(
        new Reader("reader1", "123456", "王读者", "R0001", "外国语学院", 3)));

    // 两种纸质书 + 一种杂志 + 两种电子资源：
    // 故意让每种类型都有，才能在演示"按类型查询"和"权限差异"时有数据
    books_.push_back(std::unique_ptr<Book>(
        new PaperBook("9787111001", "C++ Primer 中文版", "Stanley B. Lippman",
                      "人民邮电出版社", 2013, 3, "A-01", 838)));
    books_.push_back(std::unique_ptr<Book>(
        new PaperBook("9787111002", "算法导论", "Thomas H. Cormen",
                      "机械工业出版社", 2012, 2, "A-02", 1200)));
    books_.push_back(std::unique_ptr<Book>(
        new Magazine("9771000123456", "程序员", "CSDN 编辑部",
                     "《程序员》杂志社", 2024, 4, "2024-03", "月刊")));
    books_.push_back(std::unique_ptr<Book>(
        new EBook("9787111003", "Effective C++", "Scott Meyers",
                  "电子工业出版社", 2005, 5, "PDF", 15.6)));
    books_.push_back(std::unique_ptr<Book>(
        new EBook("9787111004", "深度探索 C++ 对象模型", "Stanley B. Lippman",
                  "电子工业出版社", 2012, 3, "EPUB", 8.2)));

    // 生成一条示例借阅记录：student1 借阅《C++ Primer 中文版》
    // 【为什么要造这条记录】让界面第一次打开就呈现"馆藏 2/3"的真实状态，
    // 否则所有书都是满库存，看不出"可借数"和"总量"的区别。
    // 借出日期设为 10 天前（纸质书借期 30 天），所以显示"借阅中"但不逾期。
    Book*   demo  = findBookByIsbn("9787111001");
    Reader* reader = findReader("student1");
    if (demo != 0 && reader != 0) {
        demo->borrowOne();      // 库存 -1：总量 3 → 可借 2
        BorrowRecord r;
        r.username   = "student1";
        r.isbn       = demo->getIsbn();
        r.bookTitle  = demo->getTitle();
        r.borrowDate = addDays(today(), -10);   // 10 天前借出，尚未逾期
        r.returnDate = "";
        r.returned   = false;
        r.fine       = 0.0;
        reader->addRecord(r);
    }

    saveData();
    // 把账号密码打印出来：首次运行的用户不可能知道密码是什么，
    // 直接显示比让他去翻 users.txt 友好得多
    std::cout << ">> 默认数据创建完成。\n"
              << "   管理员账号: admin    / admin123\n"
              << "   教师账号:   teacher1 / 123456\n"
              << "   学生账号:   student1 / 123456\n"
              << "   读者账号:   reader1  / 123456\n";
}

// ============================================================
// 十、输入工具
//
// 【解决】"用户输入乱七八糟导致程序崩溃"的问题，分三类：
//   1) 只输回车 → 返回空串 / -1，由调用方当作"取消"处理
//   2) 输 "abc" 要数字 → stoi 抛异常，这里 catch 后返回 -1
//   3) 输入流结束（Ctrl+Z 或被重定向读完）→ 不死循环
// 所有键盘输入都走这三个函数，等于给输入加了一层"防弹衣"，
// 业务函数里就不用到处写 try-catch 了。
// ============================================================
std::string Library::readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string s;
    if (!std::getline(std::cin, s)) {
        // 输入流结束（Ctrl+Z 或重定向读完）时安全退出，避免死循环。
        // 返回 "0" 而不是空串：各菜单里 0 都是"取消/退出"，
        // 这样管道喂数据结束时程序能正常收尾。
        std::cout << "\n";
        return "0";
    }
    // 数据文件使用 '|' 作为字段分隔符。若用户确实输入了 '|'
    // （比如书名里带），存盘时会把一行切成两行，整个文件就废了。
    // 这里统一替换成 '/'，属于"从源头保护文件格式"。
    for (std::string::size_type i = 0; i < s.size(); ++i) {
        if (s[i] == '|') s[i] = '/';
    }
    return trim(s);
}

int Library::readInt(const std::string& prompt) {
    std::string s = readLine(prompt);
    if (s.empty()) return -1;      // 直接回车 = -1（多数菜单里表示"取消"）
    try {
        std::string::size_type pos = 0;
        int v = std::stoi(s, &pos);
        // "12abc" 以前会被截成 12，用户以为输入生效了。这里把尾部残留
        // 的非空白字符视为非法，行为更可预期。
        while (pos < s.size() && std::isspace(static_cast<unsigned char>(s[pos]))) ++pos;
        if (pos != s.size()) throw std::invalid_argument("trailing chars");
        return v;
    } catch (const std::exception&) {
        // 【为什么要回显原话】只提示"无效选项"时，用户不知道程序到底收到了
        // 什么（多半是刚才那行字被当成菜单输入了）。把原话打出来，
        // 一眼就能看出"哦，我把书名输到菜单里了"。
        std::cout << ">> 「" << s << "」不是编号。请输入菜单左边的数字（0 表示返回/取消）。\n";
        return -1;                 // 非法输入统一当作取消，绝不崩溃
    }
}

double Library::readDouble(const std::string& prompt) {
    std::string s = readLine(prompt);
    if (s.empty()) return 0.0;
    try {
        return std::stod(s);
    } catch (const std::exception&) {
        return 0.0;                // 0.0 在调用处统一解释为"保持不变"
    }
}

// 【解决】"删除前的二次确认"问题。
// 只认 y/Y/yes/YES，其他一律视为取消 —— 宁可让用户多按一次，
// 也不能让误触删掉数据。
bool Library::confirm(const std::string& prompt) {
    std::string s = readLine(prompt);
    return (s == "y" || s == "Y" || s == "yes" || s == "YES");
}
