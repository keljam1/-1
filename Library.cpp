// ============================================================
// Library.cpp : 图书借阅管理系统实现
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
#include <fstream>
#include <iostream>
#include <sstream>
#include <utility>

const char* Library::BOOK_FILE   = "books.txt";
const char* Library::USER_FILE   = "users.txt";
const char* Library::RECORD_FILE = "records.txt";

// ---------------- 构造 / 拷贝 / 赋值 / 析构（三法则）----------------
Library::Library() : current_(0) {}

// 拷贝构造函数：逐元素调用 clone() 完成深拷贝，
// 这样两个 Library 对象各自持有一套图书和用户，互不影响，也不会二次释放。
Library::Library(const Library& other) : current_(0) {
    for (std::string::size_type i = 0; i < other.books_.size(); ++i) {
        books_.push_back(std::unique_ptr<Book>(other.books_[i]->clone()));
    }
    for (std::string::size_type i = 0; i < other.users_.size(); ++i) {
        users_.push_back(std::unique_ptr<Person>(other.users_[i]->clone()));
    }
    if (other.current_ != 0) current_ = findUser(other.current_->getUsername());
}

// 拷贝赋值：copy-and-swap 惯用法，异常安全且能正确处理自赋值
Library& Library::operator=(const Library& other) {
    if (this != &other) {
        std::string curName = (other.current_ != 0) ? other.current_->getUsername() : "";
        Library tmp(other);
        books_.swap(tmp.books_);
        users_.swap(tmp.users_);
        current_ = curName.empty() ? 0 : findUser(curName);
    }
    return *this;
}

// 析构函数：成员是 unique_ptr，容器销毁时自动 delete 掉每个多态对象
Library::~Library() {}

// ============================================================
// 一、文件读写（实验六：输入输出流）
// ============================================================
void Library::loadData() {
    books_.clear();
    users_.clear();
    current_ = 0;

    std::string line;

    // ---- 1. 用户：role|username|password|name|id|dept|maxBorrow|extra ----
    std::ifstream finUser(USER_FILE);
    if (finUser) {
        int lineNo = 0;
        while (std::getline(finUser, line)) {
            ++lineNo;
            if (trim(line).empty()) continue;
            std::unique_ptr<Person> p = Person::parse(line);
            if (!p) {
                std::cerr << "警告：用户文件第 " << lineNo << " 行无法解析，已跳过 -> " << line << "\n";
                continue;
            }
            if (findUser(p->getUsername()) != 0) {
                std::cerr << "警告：账号 " << p->getUsername() << " 重复，已跳过。\n";
                continue;
            }
            users_.push_back(std::move(p));
        }
    } else {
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

    // ---- 3. 借阅记录：分发给对应的读者（记录是读者的组合成员）----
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
            Reader* reader = findReader(r.username);
            if (reader == 0) {
                std::cerr << "警告：记录中的用户 " << r.username << " 不存在，已跳过。\n";
                continue;
            }
            reader->addRecord(r);
        }
    }

    if (users_.empty()) initDefaultData();

    int recCount = 0;
    for (std::string::size_type i = 0; i < users_.size(); ++i) {
        Reader* r = users_[i]->asReader();
        if (r != 0) recCount += static_cast<int>(r->getRecords().size());
    }

    std::cout << ">> 数据加载完成：图书 " << books_.size() << " 种，用户 "
              << users_.size() << " 个，借阅记录 " << recCount << " 条。\n";
}

void Library::saveData() {
    {   // 用户
        std::ofstream fout(USER_FILE);
        if (!fout) {
            std::cerr << "错误：无法写入 " << USER_FILE << "\n";
        } else {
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
// ============================================================
Book* Library::findBookByIsbn(const std::string& isbn) const {
    return findFirstPtr(books_, [&isbn](const Book& b) { return b.getIsbn() == isbn; });
}

Person* Library::findUser(const std::string& username) const {
    return findFirstPtr(users_, [&username](const Person& p) { return p.getUsername() == username; });
}

Reader* Library::findReader(const std::string& username) const {
    Person* p = findUser(username);
    return (p != 0) ? p->asReader() : 0;
}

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
void Library::run() {
    while (mainMenu()) {
        // 循环显示主菜单，直到用户选择退出
    }
    saveData();
    std::cout << "\n所有数据已保存，感谢使用，再见！\n";
}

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
        case 2: createUser(false); return true;
        case 0: return false;
        default: std::cout << ">> 无效选项，请重新输入！\n"; return true;
    }
}

void Library::login() {
    std::cout << "\n---------- 用户登录 ----------\n";
    std::string username = readLine("请输入账号（输入 0 返回主菜单）: ");
    if (username.empty() || username == "0") return;

    std::string pwd = readLine("请输入密码: ");

    Person* p = findUser(username);
    if (p == 0 || !p->checkPassword(pwd)) {
        std::cout << ">> 登录失败：账号或密码错误！\n";
        return;
    }

    current_ = p;
    std::cout << ">> 登录成功！欢迎您，" << p->getRole() << " " << p->getName() << "。\n";

    // 多态：同一个基类指针，调用出不同角色的菜单与权限
    if (p->canManageBooks()) adminMenu();
    else                     readerMenu();

    current_ = 0;
    std::cout << ">> 已退出登录，返回主菜单。\n";
}

// ============================================================
// 四、用户注册 / 添加
// ============================================================
void Library::createUser(bool allowAdmin) {
    std::cout << "\n---------- " << (allowAdmin ? "添加借阅人 / 用户" : "注册读者账号") << " ----------\n"
              << " 1. 学生   2. 教师   3. 普通读者";
    if (allowAdmin) std::cout << "   4. 管理员";
    std::cout << "\n";

    int role = readInt("请选择角色（0 取消）: ");
    std::string roleName;
    int defMax = 0;
    switch (role) {
        case 1: roleName = "student"; defMax = 5;  break;
        case 2: roleName = "teacher"; defMax = 10; break;
        case 3: roleName = "reader";  defMax = 3;  break;
        case 4:
            if (!allowAdmin) { std::cout << ">> 注册时不能创建管理员账号！\n"; return; }
            roleName = "admin"; defMax = 0; break;
        case 0: return;
        default: std::cout << ">> 无效的角色！\n"; return;
    }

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
    std::string pwd2 = readLine("请再次输入密码: ");
    if (pwd != pwd2) {
        std::cout << ">> 两次输入的密码不一致！\n";
        return;
    }

    std::string name = readLine("姓名: ");
    std::string id   = readLine(role == 1 ? "学号: " : "工号: ");
    std::string dept = readLine("院系 / 部门: ");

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
        if (role == 1)      p->setExtraInfo(readLine("专业（可直接回车跳过）: "));
        else if (role == 2) p->setExtraInfo(readLine("职称（可直接回车跳过）: "));

        users_.push_back(std::move(p));
        saveData();
        std::cout << ">> " << (allowAdmin ? "添加" : "注册") << "成功！账号：" << username << "\n";
    } catch (const std::exception& e) {
        std::cout << ">> 创建失败：" << e.what() << "\n";
    }
}

// ============================================================
// 五、菜单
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
            case 6:  createUser(true);   break;
            case 7:  modifyUser();       break;
            case 8:  removeUser();       break;
            case 9:  listUsers();        break;
            case 10: showAllRecords();   break;
            case 11: changePassword();   break;
            default: std::cout << ">> 无效选项，请重新输入！\n";
        }
    }
}

// ============================================================
// 六、图书资源管理
// ============================================================
void Library::searchBooks() {
    std::cout << "\n---------- 查询图书 / 电子资源 ----------\n"
              << " 1. 按关键字查询（书名 / 作者 / ISBN / 出版社）\n"
              << " 2. 按资源类型查询\n"
              << " 3. 显示全部（按书名排序）\n";
    int mode = readInt("请选择查询方式（0 取消）: ");
    if (mode == 0) return;

    std::vector<Book*> list;

    if (mode == 1) {
        std::string key = readLine("请输入关键字（直接回车显示全部）: ");
        list = filterPtrs(books_, [&key](const Book& b) {
            return b.getTitle().find(key)     != std::string::npos ||
                   b.getAuthor().find(key)    != std::string::npos ||
                   b.getIsbn().find(key)      != std::string::npos ||
                   b.getPublisher().find(key) != std::string::npos;
        });
        printBookList(list);
    } else if (mode == 2) {
        std::cout << " 1. 纸质书   2. 杂志   3. 电子资源\n";
        int type = readInt("请选择类型: ");
        std::string typeName;
        if (type == 1)      typeName = "纸质书";
        else if (type == 2) typeName = "杂志";
        else if (type == 3) typeName = "电子资源";
        else { std::cout << ">> 无效的类型！\n"; return; }

        list = filterPtrs(books_, [&typeName](const Book& b) { return b.getType() == typeName; });
        printBookList(list);
    } else if (mode == 3) {
        for (std::string::size_type i = 0; i < books_.size(); ++i) {
            list.push_back(books_[i].get());
        }
        // 使用重载的 operator< 按书名排序
        std::sort(list.begin(), list.end(), [](Book* a, Book* b) { return *a < *b; });
        printBookList(list);
    } else {
        std::cout << ">> 无效的查询方式！\n";
    }
}

void Library::printBookList(const std::vector<Book*>& list) const {
    std::cout << "------------------------------------------------------------\n";
    if (list.empty()) {
        std::cout << "（没有符合条件的图书）\n";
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

void Library::addBook() {
    std::cout << "\n---------- 添加图书 / 资源 ----------\n"
              << " 1. 纸质书   2. 杂志   3. 电子资源\n";
    int type = readInt("请选择资源类型（0 取消）: ");
    if (type == 0) return;
    if (type < 1 || type > 3) {
        std::cout << ">> 无效的资源类型！\n";
        return;
    }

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
    std::string author    = readLine(type == 2 ? "主办单位: " : "作者: ");
    std::string publisher = readLine("出版社: ");
    int year  = readInt("出版年份: ");
    int count = readInt("馆藏数量: ");

    try {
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
        std::cout << ">> 添加失败：" << e.what() << "\n";
    }
}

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
                // 类型特有信息：借助 dynamic_cast 判断真实的派生类类型
                PaperBook* pb = dynamic_cast<PaperBook*>(b);
                Magazine*  mg = dynamic_cast<Magazine*>(b);
                EBook*     eb = dynamic_cast<EBook*>(b);
                if (pb != 0) {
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
        std::cout << ">> 修改成功！修改后：" << *b << "\n";
    } catch (const std::exception& e) {
        std::cout << ">> 修改失败：" << e.what() << "\n";
    }
}

void Library::removeBook() {
    std::string isbn = readLine("请输入要删除的图书 ISBN（0 取消）: ");
    if (isbn.empty() || isbn == "0") return;

    int idx = indexOfBook(isbn);
    if (idx < 0) {
        std::cout << ">> 未找到该图书！\n";
        return;
    }

    Book* b = books_[idx].get();
    int borrowed = b->getCount() - b->getAvailable();
    if (borrowed > 0) {
        std::cout << ">> 该图书还有 " << borrowed << " 本尚未归还，不能删除！\n";
        return;
    }

    std::cout << "即将删除：" << *b << "\n";
    if (!confirm("确认删除吗？(y/n): ")) {
        std::cout << ">> 已取消删除。\n";
        return;
    }

    books_.erase(books_.begin() + idx);   // vector 的 erase 删除对象并释放内存
    saveData();
    std::cout << ">> 删除成功！\n";
}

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
            b->setCount(b->getCount() + n);
        } else if (op == 2) {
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
// ============================================================
void Library::borrowBook() {
    Reader* reader = current_->asReader();
    if (reader == 0) {
        std::cout << ">> 管理员不参与图书借阅！\n";
        return;
    }

    std::string isbn = readLine("请输入要借阅的图书 ISBN（0 取消）: ");
    if (isbn.empty() || isbn == "0") return;

    Book* b = findBookByIsbn(isbn);
    if (b == 0) {
        std::cout << ">> 未找到该图书！\n";
        return;
    }
    std::cout << "图书信息：" << *b << "\n";

    std::string msg;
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

    std::string isbn = readLine("请输入要归还的图书 ISBN（0 取消）: ");
    if (isbn.empty() || isbn == "0") return;

    Book* b = findBookByIsbn(isbn);
    if (b == 0) {
        std::cout << ">> 未找到该图书！\n";
        return;
    }

    std::string msg;
    if (reader->returnBook(b, today(), msg)) {
        saveData();
    }
    std::cout << msg << "\n";
}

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
        Book* b = findBookByIsbn(rec.isbn);
        int    days   = (b != 0) ? b->borrowDays() : 30;
        double perDay = (b != 0) ? b->finePerDay() : 0.0;
        int    overdue = rec.overdueDays(now, days);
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
}

void Library::showAllRecords() {
    std::cout << "\n---------- 全部借阅记录 ----------\n";
    std::string now = today();
    int    total = 0;
    double fineSum = 0.0;

    for (std::string::size_type i = 0; i < users_.size(); ++i) {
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
void Library::modifyUser() {
    std::string username = readLine("请输入要修改的用户账号（0 取消）: ");
    if (username.empty() || username == "0") return;

    Person* p = findUser(username);
    if (p == 0) {
        std::cout << ">> 未找到该用户！\n";
        return;
    }
    std::cout << "当前信息：";
    p->display(std::cout);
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

void Library::removeUser() {
    std::string username = readLine("请输入要删除的用户账号（0 取消）: ");
    if (username.empty() || username == "0") return;

    Person* p = findUser(username);
    if (p == 0) {
        std::cout << ">> 未找到该用户！\n";
        return;
    }
    if (p == current_) {
        std::cout << ">> 不能删除当前登录的账号！\n";
        return;
    }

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

    int idx = indexOfUser(username);
    users_.erase(users_.begin() + idx);
    saveData();
    std::cout << ">> 删除成功！\n";
}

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
// ============================================================
void Library::initDefaultData() {
    std::cout << ">> 检测到首次运行，正在创建默认账号和图书资源...\n";

    users_.push_back(std::unique_ptr<Person>(
        new Admin("admin", "admin123", "系统管理员", "A0001", "信息中心", 0)));
    users_.push_back(std::unique_ptr<Person>(
        new Teacher("teacher1", "123456", "张老师", "T1001", "计算机科学与技术学院", 10, "副教授")));
    users_.push_back(std::unique_ptr<Person>(
        new Student("student1", "123456", "李同学", "S2025001", "计算机科学与技术学院", 5, "软件工程")));
    users_.push_back(std::unique_ptr<Person>(
        new Reader("reader1", "123456", "王读者", "R0001", "外国语学院", 3)));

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
    Book*   demo  = findBookByIsbn("9787111001");
    Reader* reader = findReader("student1");
    if (demo != 0 && reader != 0) {
        demo->borrowOne();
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
    std::cout << ">> 默认数据创建完成。\n"
              << "   管理员账号: admin    / admin123\n"
              << "   教师账号:   teacher1 / 123456\n"
              << "   学生账号:   student1 / 123456\n"
              << "   读者账号:   reader1  / 123456\n";
}

// ============================================================
// 十、输入工具
// ============================================================
std::string Library::readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string s;
    if (!std::getline(std::cin, s)) {
        // 输入流结束（Ctrl+Z 或重定向读完）时安全退出，避免死循环
        std::cout << "\n";
        return "0";
    }
    // 数据文件使用 '|' 作为字段分隔符，输入内容中的 '|' 统一替换掉，避免破坏格式
    for (std::string::size_type i = 0; i < s.size(); ++i) {
        if (s[i] == '|') s[i] = '/';
    }
    return trim(s);
}

int Library::readInt(const std::string& prompt) {
    std::string s = readLine(prompt);
    if (s.empty()) return -1;
    try {
        return std::stoi(s);
    } catch (const std::exception&) {
        return -1;
    }
}

double Library::readDouble(const std::string& prompt) {
    std::string s = readLine(prompt);
    if (s.empty()) return 0.0;
    try {
        return std::stod(s);
    } catch (const std::exception&) {
        return 0.0;
    }
}

bool Library::confirm(const std::string& prompt) {
    std::string s = readLine(prompt);
    return (s == "y" || s == "Y" || s == "yes" || s == "YES");
}
