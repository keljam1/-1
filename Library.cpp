/* ============================================================================
 * 文件：Library.cpp     职责：★ 系统总控的「函数定义」—— 文件流 / STL / 菜单全在这
 * ----------------------------------------------------------------------------
 * 【答辩定位】老师问什么 → 翻这里
 *   · 文件输入输出流（实验六）  → Library::load（ifstream）/ Library::save（ofstream）
 *   · 三个 txt 分别存什么       → load/save 里 BOOK_FILE / USER_FILE / RECORD_FILE
 *   · 记录怎么「分发」给读者    → load() 第三段：按 account 找人再 push_back
 *   · 对象怎么存进文件          → toLine()（Book.cpp / User.cpp）+ save()
 *   · 一行文本怎么变回对象      → createFromLine()（Book.cpp / User.cpp）
 *   · vector 的增删（实验五）   → push_back / erase / clear / size / begin / end
 *   · 函数模板在哪调用          → findBook / findUser / searchBooks / showAllBooks
 *   · STL 算法                  → showAllBooks 里 std::sort（用重载的 operator<）
 *   · 每个功能对应哪个菜单      → readerMenu / adminMenu 的 switch
 *   · 演示数据从哪来            → initDefaultData()
 * ----------------------------------------------------------------------------
 * 对应评分栏：15% STL 与文件流 / 45% 概念运用与功能实现 / 全部 IDE 调试断点
 * ==========================================================================*/
#include "Library.h"
#include <algorithm>
#include <fstream>
#include <sstream>

const char* Library::BOOK_FILE   = "books.txt";
const char* Library::USER_FILE   = "users.txt";
const char* Library::RECORD_FILE = "records.txt";

Library::Library() : current_(0) {}

/* ==========================================================================
 * 实验六：输入输出流。对象 ↔ 文本文件（'|' 分隔，首列为类型/角色标记）
 * ========================================================================== */
void Library::load() {
    books_.clear();                              // vector::clear（实验五）
    users_.clear();
    current_ = 0;

    // ---- 1. 先读用户：记录要按账号挂到人身上，人必须先存在 ----
    std::ifstream finUser(USER_FILE);
    if (finUser.is_open()) {
        std::string line;
        while (std::getline(finUser, line)) {
            if (trim(line).empty()) continue;
            Person* p = Person::createFromLine(line);
            if (p) users_.push_back(std::unique_ptr<Person>(p));   // push_back
        }
    }
    finUser.close();

    // ---- 2. 读图书 ----
    std::ifstream finBook(BOOK_FILE);
    if (finBook.is_open()) {
        std::string line;
        while (std::getline(finBook, line)) {
            if (trim(line).empty()) continue;
            Book* b = Book::createFromLine(line);
            if (b) books_.push_back(std::unique_ptr<Book>(b));
        }
    }
    finBook.close();

    // ---- 3. 读借阅记录并「分发」给对应读者：扁平文件 → 树形内存 ----
    std::ifstream finRec(RECORD_FILE);
    if (finRec.is_open()) {
        std::string line;
        while (std::getline(finRec, line)) {
            if (trim(line).empty()) continue;
            BorrowRecord r;
            if (!BorrowRecord::fromLine(line, r)) continue;          // 坏行跳过
            Person* owner = findUser(r.account);
            if (!owner) {                                            // 用户已删：不崩，跳过
                std::cout << ">> 警告：记录对应的账号 " << r.account << " 不存在，已跳过。\n";
                continue;
            }
            owner->getRecords().push_back(r);
        }
    }
    finRec.close();

    if (users_.empty()) initDefaultData();       // 首次运行 / 删掉 txt 后自动重建

    std::size_t recCount = 0;
    for (std::size_t i = 0; i < users_.size(); ++i) recCount += users_[i]->getRecords().size();
    std::cout << ">> 数据加载完成：图书 " << books_.size() << " 种，用户 "
              << users_.size() << " 个，借阅记录 " << recCount << " 条。\n";
}

void Library::save() const {
    std::ofstream foutUser(USER_FILE);
    for (std::size_t i = 0; i < users_.size(); ++i)
        foutUser << users_[i]->toLine() << "\n";
    foutUser.close();                            // 实验六：显式关闭流

    std::ofstream foutBook(BOOK_FILE);
    for (std::size_t i = 0; i < books_.size(); ++i)
        foutBook << books_[i]->toLine() << "\n";
    foutBook.close();

    std::ofstream foutRec(RECORD_FILE);
    for (std::size_t i = 0; i < users_.size(); ++i) {
        const std::vector<BorrowRecord>& rs = users_[i]->getRecords();
        for (std::size_t j = 0; j < rs.size(); ++j)
            foutRec << rs[j].toLine() << "\n";
    }
    foutRec.close();
}

void Library::initDefaultData() {
    books_.clear();
    users_.clear();

    const char* bl[] = {
        "一般图书|9787111001|C++ Primer 中文版|Stanley Lippman|人民邮电出版社|2020|99|720|3|2|精装",
        "一般图书|9787111002|算法导论|Thomas Cormen|机械工业出版社|2013|128|780|2|2|平装",
        "杂志|9771000123456|读者|读者杂志社|读者杂志社|2026|12|64|5|5|2026年第12期",
        "电子资源|9787111003|Effective C++|Scott Meyers|电子工业出版社|2011|68|320|5|5|PDF",
        "电子资源|9787111004|深度探索 C++ 对象模型|Stanley Lippman|电子工业出版社|2012|59|400|3|3|EPUB"
    };
    for (int i = 0; i < 5; ++i) {
        Book* b = Book::createFromLine(bl[i]);
        if (b) books_.push_back(std::unique_ptr<Book>(b));
    }
    const char* ul[] = {
        "管理员|admin|admin123|系统管理员|A0001|信息中心",
        "教师|teacher1|123456|王老师|T1001|计算机学院",
        "学生|student1|123456|李同学|S2025001|计科2503班"
    };
    for (int i = 0; i < 3; ++i) {
        Person* p = Person::createFromLine(ul[i]);
        if (p) users_.push_back(std::unique_ptr<Person>(p));
    }
    // 一条演示中的借阅：借出 10 天，30 天借期，未逾期
    BorrowRecord r;
    r.account = "student1"; r.isbn = "9787111001"; r.title = "C++ Primer 中文版";
    r.borrowDate = addDays(today(), -10);
    r.returnDate = ""; r.returned = false; r.fine = 0.0;
    Person* s = findUser("student1");
    if (s) s->getRecords().push_back(r);

    save();
    std::cout << ">> 未找到数据文件，已生成默认演示数据。\n";
}

/* ==========================================================================
 * 查找辅助：全部走 Util.h 的函数模板 findPtr / filterPtrs
 * ========================================================================== */
Book* Library::findBook(const std::string& isbn) const {
    return findPtr(books_, [&isbn](const Book& b) { return b.getIsbn() == isbn; });
}

Person* Library::findUser(const std::string& account) const {
    return findPtr(users_, [&account](const Person& p) { return p.getAccount() == account; });
}

bool Library::hasUnreturned(const std::string& isbn) const {
    for (std::size_t i = 0; i < users_.size(); ++i) {
        const std::vector<BorrowRecord>& rs = users_[i]->getRecords();
        for (std::size_t j = 0; j < rs.size(); ++j)
            if (!rs[j].returned && rs[j].isbn == isbn) return true;
    }
    return false;
}

// ISBN 精确相等优先；否则按 ISBN / 书名模糊匹配（忽略大小写）；多本时列编号选
Book* Library::pickBook(const std::string& key) const {
    if (key.empty() || key == "0") return 0;
    Book* exact = findBook(key);
    if (exact) return exact;
    std::string k = toLower(key);
    std::vector<Book*> hits = filterPtrs(books_, [&k](const Book& b) {
        return toLower(b.getIsbn()).find(k)  != std::string::npos
            || toLower(b.getTitle()).find(k) != std::string::npos;
    });
    if (hits.empty())  { std::cout << ">> 没有找到匹配的图书。\n"; return 0; }
    if (hits.size() == 1) return hits[0];
    std::cout << ">> 找到 " << hits.size() << " 本匹配，请选择：\n";
    for (std::size_t i = 0; i < hits.size(); ++i)
        std::cout << " " << (i + 1) << ". " << *hits[i] << "\n";
    int n = readInt("请输入编号（0 取消）: ");
    if (n <= 0 || n > static_cast<int>(hits.size())) return 0;
    return hits[static_cast<std::size_t>(n - 1)];
}

void Library::listBooks(const std::vector<Book*>& list) const {
    std::cout << "------------------------------------------------------------\n";
    if (list.empty()) {
        std::cout << "（没有符合条件的图书；直接回车可显示全部）\n";
    } else {
        for (std::size_t i = 0; i < list.size(); ++i)
            std::cout << " " << (i + 1) << ". " << *list[i] << "\n";   // ★ operator<< → 虚 displayExtra
    }
    std::cout << "共 " << list.size() << " 种图书。\n";
    std::cout << "------------------------------------------------------------\n";
}

/* ==========================================================================
 * 图书功能：实验三 1)~5) + 答辩需求 4)~6)
 * ========================================================================== */
void Library::showAllBooks() {
    std::vector<Book*> all = filterPtrs(books_, [](const Book&) { return true; });
    std::sort(all.begin(), all.end(), [](Book* a, Book* b) { return *a < *b; }); // STL + operator<
    listBooks(all);
}

void Library::searchBooks() {
    std::string key = readLine("请输入关键字（书名 / 作者 / ISBN / 出版社，回车显示全部）: ");
    std::string k = toLower(key);
    std::vector<Book*> hits = filterPtrs(books_, [&k](const Book& b) {
        return toLower(b.getTitle()).find(k)     != std::string::npos
            || toLower(b.getAuthor()).find(k)    != std::string::npos
            || toLower(b.getIsbn()).find(k)      != std::string::npos
            || toLower(b.getPublisher()).find(k) != std::string::npos;
    });
    listBooks(hits);
}

void Library::addBook() {
    std::cout << " 1. 一般图书   2. 杂志   3. 电子资源\n";
    int t = readInt("请选择资源类型（0 取消）: ");
    if (t < 1 || t > 3) return;
    std::string isbn = readLine("ISBN / 图书号: ");
    if (isbn.empty() || isbn == "0") return;
    if (!isValidIsbn(isbn)) { std::cout << ">> ISBN 不合法（应为 10 或 13 位数字，可带 -）。\n"; return; }
    if (findBook(isbn))     { std::cout << ">> 该 ISBN 已存在。\n"; return; }

    Book* b = 0;
    if      (t == 1) b = new PaperBook();
    else if (t == 2) b = new Magazine();
    else             b = new EBook();
    b->setIsbn(isbn);
    b->setTitle(readLine("书名: "));
    b->setAuthor(readLine("作者: "));
    b->setPublisher(readLine("出版社: "));
    b->setYear(readInt("出版年份: "));
    double pr = readDouble("定价: ");  b->setPrice(pr < 0 ? 0 : pr);
    b->setPages(readInt("页数: "));
    int n = readInt("馆藏数量: ");
    if (n <= 0) { std::cout << ">> 数量必须为正，已取消。\n"; delete b; return; }
    b->setTotal(n);
    b->setAvailable(n);
    b->setExtraFromLine(readLine("额外信息（装帧 / 期号 / 格式）: "));  // ★ 虚：各存各的
    if (!b->validate()) { std::cout << ">> 信息不完整或不合法，已取消。\n"; delete b; return; }
    books_.push_back(std::unique_ptr<Book>(b));
    save();
    std::cout << ">> 已添加：" << *b << "\n";
}

void Library::modifyBook() {
    Book* b = pickBook(readLine("请输入要修改的 ISBN 或书名（0 取消）: "));
    if (!b) return;
    std::cout << "当前信息：" << *b << "\n";
    std::string s = readLine("新书名（回车不改）: ");      if (!s.empty()) b->setTitle(s);
    s = readLine("新作者（回车不改）: ");                  if (!s.empty()) b->setAuthor(s);
    s = readLine("新出版社（回车不改）: ");                if (!s.empty()) b->setPublisher(s);
    s = readLine("新年份（回车不改）: ");                  if (!s.empty()) { try { b->setYear(std::stoi(s)); } catch (const std::exception&) {} }
    s = readLine("新定价（回车不改）: ");                  if (!s.empty()) { try { b->setPrice(std::stod(s)); } catch (const std::exception&) {} }
    s = readLine("新页数（回车不改）: ");                  if (!s.empty()) { try { b->setPages(std::stoi(s)); } catch (const std::exception&) {} }
    s = readLine("新额外信息（回车不改）: ");              if (!s.empty()) b->setExtraFromLine(s);
    if (!b->validate()) { std::cout << ">> 修改后数据不合法，请检查（未保存）。\n"; return; }
    save();
    std::cout << ">> 已修改：" << *b << "\n";
}

void Library::removeBook() {
    Book* b = pickBook(readLine("请输入要删除的 ISBN 或书名（0 取消）: "));
    if (!b) return;
    if (hasUnreturned(b->getIsbn())) {
        std::cout << ">> 该书仍有读者未归还，不能删除（否则历史记录无法结算）。\n";
        return;
    }
    std::string isbn = b->getIsbn();
    for (std::vector<std::unique_ptr<Book> >::iterator it = books_.begin();
         it != books_.end(); ++it) {
        if (it->get()->getIsbn() == isbn) { books_.erase(it); break; }   // vector::erase（实验五）
    }
    save();
    std::cout << ">> 已删除 ISBN:" << isbn << "\n";
}

void Library::changeCount() {
    Book* b = pickBook(readLine("请输入 ISBN 或书名（0 取消）: "));
    if (!b) return;
    std::cout << "当前：" << *b << "\n";
    std::cout << " 1. 增加馆藏数量   2. 减少馆藏数量\n";
    int op = readInt("请选择（0 取消）: ");
    if (op != 1 && op != 2) return;
    int n = readInt(op == 1 ? "增加数量: " : "减少数量: ");
    bool ok = (op == 1) ? b->addCount(n) : b->subCount(n);
    if (!ok) {
        std::cout << ">> 操作失败：数量必须为正，且减少量不能超过当前可借数（已借出的不能减）。\n";
        return;
    }
    save();
    std::cout << ">> 已更新：" << *b << "\n";
}

/* ==========================================================================
 * 借还：实验二依赖关系 + 实验四多态（借期 / 罚金 / 权限）
 * ========================================================================== */
void Library::borrowBook() {
    if (!current_) return;
    Book* b = pickBook(readLine("请输入要借阅的 ISBN 或书名（0 取消）: "));
    if (!b) return;
    std::string msg;
    if (current_->borrow(b, today(), msg)) save();   // 四道关卡 + 多态都在 User.cpp
    std::cout << msg << "\n";
}

void Library::returnBook() {
    if (!current_) return;
    const std::vector<BorrowRecord>& rs = current_->getRecords();
    std::vector<std::size_t> pending;
    std::cout << "---------- 我的未归还借阅 ----------\n";
    for (std::size_t i = 0; i < rs.size(); ++i) {
        if (rs[i].returned) continue;
        pending.push_back(i);
        Book* pb = findBook(rs[i].isbn);
        int days = pb ? pb->borrowDays() : 30;
        std::cout << " " << pending.size() << ". 《" << rs[i].title << "》 ISBN:" << rs[i].isbn
                  << " 借出:" << rs[i].borrowDate
                  << " 应还:" << addDays(rs[i].borrowDate, days) << "\n";
    }
    if (pending.empty()) { std::cout << "（你没有未归还的图书）\n"; return; }
    std::string key = readLine("请输入要归还的编号 / 书名 / ISBN（0 取消）: ");
    if (key.empty() || key == "0") return;
    Book* b = 0;
    if (isDigits(key)) {
        int n = std::atoi(key.c_str());
        if (n >= 1 && n <= static_cast<int>(pending.size())) {
            b = findBook(rs[pending[static_cast<std::size_t>(n - 1)]].isbn);
            if (!b) { std::cout << ">> 该书已从馆藏删除，无法归还，请联系管理员。\n"; return; }
        }
    }
    if (!b) b = pickBook(key);                 // ISBN 是 13 位数字，自然走关键字分支
    if (!b) return;
    std::string msg;
    if (current_->returnBook(b, today(), msg)) save();
    std::cout << msg << "\n";
}

void Library::showMyRecords() {
    if (!current_) return;
    const std::vector<BorrowRecord>& rs = current_->getRecords();
    std::cout << "---------- 我的借阅记录 ----------\n";
    if (rs.empty()) { std::cout << "（暂无记录）\n"; return; }
    int borrowing = 0;
    double money = 0.0;
    for (std::size_t i = 0; i < rs.size(); ++i) {
        const BorrowRecord& r = rs[i];
        Book* b = findBook(r.isbn);
        int    days = b ? b->borrowDays()  : 30;      // 书被删了退化为默认，不崩
        double per  = b ? b->finePerDay() : 0.0;
        std::cout << " " << (i + 1) << ". 《" << r.title << "》 ISBN:" << r.isbn
                  << " 借出:" << r.borrowDate;
        if (r.returned) {
            std::cout << " 归还:" << r.returnDate << " 罚金:" << r.fine << " 元";
            money += r.fine;
        } else {
            ++borrowing;
            double f = r.fineAmount(days, per);        // 未归还：查询时现算
            std::cout << " [借阅中] 应还:" << addDays(r.borrowDate, days)
                      << " 逾期:" << r.overdueDays(days) << " 天 预计罚金:" << f << " 元";
            money += f;
        }
        std::cout << "\n";
    }
    std::cout << "共 " << rs.size() << " 条，借阅中 " << borrowing << " 本，累计罚金 "
              << money << " 元（借阅上限 " << current_->maxBorrow() << " 本）。\n";
    std::cout << "（以上 1、2… 仅为记录序号，不是菜单项；要还书请回菜单选「归还图书」）\n";
}

void Library::showAllRecords() {
    std::cout << "---------- 全馆借阅记录 ----------\n";
    int total = 0, borrowing = 0;
    double money = 0.0;
    for (std::size_t i = 0; i < users_.size(); ++i) {
        const std::vector<BorrowRecord>& rs = users_[i]->getRecords();
        for (std::size_t j = 0; j < rs.size(); ++j) {
            const BorrowRecord& r = rs[j];
            ++total;
            Book* b = findBook(r.isbn);
            int    days = b ? b->borrowDays()  : 30;
            double per  = b ? b->finePerDay() : 0.0;
            std::cout << " [" << users_[i]->getAccount() << "] 《" << r.title
                      << "》 ISBN:" << r.isbn << " 借出:" << r.borrowDate;
            if (r.returned) {
                std::cout << " 归还:" << r.returnDate << " 罚金:" << r.fine << " 元";
                money += r.fine;
            } else {
                ++borrowing;
                double f = r.fineAmount(days, per);
                std::cout << " [借阅中] 应还:" << addDays(r.borrowDate, days)
                          << " 预计罚金:" << f << " 元";
                money += f;
            }
            std::cout << "\n";
        }
    }
    std::cout << "共 " << total << " 条，借阅中 " << borrowing
              << " 本，累计罚金 " << money << " 元。\n";
}

/* ==========================================================================
 * 用户与登录
 * ========================================================================== */
bool Library::login() {
    std::string acc = readLine("账号: ");
    std::string pwd = readLine("密码: ");
    Person* p = findUser(acc);
    if (!p || !p->checkPassword(pwd)) { std::cout << ">> 账号或密码错误。\n"; return false; }
    current_ = p;                                   // 只指向 users_ 里的对象，不拥有
    std::cout << ">> 登录成功，欢迎【" << p->roleName() << "】" << p->getName()
              << "（" << p->idLabel() << ":" << p->getId() << "）\n";
    return true;
}

void Library::registerUser() {
    std::cout << " 1. 学生   2. 教师\n";
    int t = readInt("请选择注册类型（0 取消）: ");
    if (t < 1 || t > 2) return;
    std::string acc = readLine("账号: ");
    if (acc.empty() || acc == "0") return;
    if (findUser(acc)) { std::cout << ">> 账号已存在。\n"; return; }
    std::string pwd  = readLine("密码: ");
    std::string name = readLine("姓名: ");
    std::string id   = readLine(t == 1 ? "学号: " : "工号: ");
    std::string dept = readLine("院系 / 班级: ");
    if (pwd.empty() || name.empty()) { std::cout << ">> 信息不完整，注册取消。\n"; return; }
    Person* p = (t == 1) ? static_cast<Person*>(new Student(acc, pwd, name, id, dept))
                         : static_cast<Person*>(new Teacher(acc, pwd, name, id, dept));
    users_.push_back(std::unique_ptr<Person>(p));
    save();
    std::cout << ">> 注册成功，请返回登录。（管理员账号由系统预置，不允许自助注册）\n";
}

void Library::changeMyInfo() {
    if (!current_) return;
    std::cout << "当前信息：【" << current_->roleName() << "】" << current_->getName()
              << " " << current_->idLabel() << ":" << current_->getId()
              << " 院系:" << current_->getDept() << "\n";
    std::string s = readLine("新姓名（回车不改）: ");          if (!s.empty()) current_->setName(s);
    s = readLine("新院系 / 班级（回车不改）: ");              if (!s.empty()) current_->setDept(s);
    s = readLine("新" + current_->idLabel() + "（回车不改）: "); if (!s.empty()) current_->setId(s);
    save();
    std::cout << ">> 已保存。\n";
}

void Library::changePassword() {
    if (!current_) return;
    if (!current_->checkPassword(readLine("原密码: "))) {
        std::cout << ">> 原密码错误。\n";
        return;
    }
    std::string np = readLine("新密码: ");
    if (np.empty()) { std::cout << ">> 密码不能为空。\n"; return; }
    current_->setPassword(np);
    save();
    std::cout << ">> 密码已修改。\n";
}

void Library::userManage() {
    while (!inputEof()) {
        std::cout << "\n---------- 用户管理 ----------\n";
        for (std::size_t i = 0; i < users_.size(); ++i) {
            const Person& p = *users_[i];
            std::cout << " " << (i + 1) << ". [" << p.roleName() << "] " << p.getAccount()
                      << " " << p.getName() << " " << p.idLabel() << ":" << p.getId()
                      << " 院系:" << p.getDept() << " 上限:" << p.maxBorrow()
                      << " 本 借阅中:" << p.currentBorrowCount() << " 本\n";
        }
        std::cout << " 1. 添加用户   2. 删除用户   3. 修改用户信息   0. 返回\n";
        int op = readInt("请选择: ");
        if (op == 0) return;
        if (op == 1) { registerUser(); continue; }
        if (op == 2) {
            std::string acc = readLine("请输入要删除的账号（0 取消）: ");
            if (acc.empty() || acc == "0") continue;
            if (current_ && acc == current_->getAccount()) {
                std::cout << ">> 不能删除当前登录账号。\n"; continue;
            }
            Person* target = findUser(acc);
            if (!target) { std::cout << ">> 用户不存在。\n"; continue; }
            if (target->currentBorrowCount() > 0) {
                std::cout << ">> 该用户还有未归还图书，不能删除。\n"; continue;
            }
            for (std::vector<std::unique_ptr<Person> >::iterator it = users_.begin();
                 it != users_.end(); ++it) {
                if (it->get()->getAccount() == acc) { users_.erase(it); break; }  // vector::erase
            }
            save();
            std::cout << ">> 已删除用户：" << acc << "\n";
            continue;
        }
        if (op == 3) {
            std::string acc = readLine("请输入要修改的账号（0 取消）: ");
            if (acc.empty() || acc == "0") continue;
            Person* p = findUser(acc);
            if (!p) { std::cout << ">> 用户不存在。\n"; continue; }
            std::string s = readLine("新姓名（回车不改）: "); if (!s.empty()) p->setName(s);
            s = readLine("新院系（回车不改）: ");             if (!s.empty()) p->setDept(s);
            s = readLine("新编号（回车不改）: ");             if (!s.empty()) p->setId(s);
            save();
            std::cout << ">> 已保存。\n";
            continue;
        }
        if (op == -1) continue;
        std::cout << ">> 没有该选项。\n";
    }
}

/* ==========================================================================
 * 菜单与主循环
 * ========================================================================== */
bool Library::mainMenu() {
    std::cout << "\n===== 图书馆借阅管理系统 =====\n"
              << " 1. 登录\n"
              << " 2. 注册（学生 / 教师）\n"
              << " 0. 退出\n";
    int op = readInt("请选择: ");
    if (op == 1) { login(); return true; }
    if (op == 2) { registerUser(); return true; }
    if (op == 0) return false;
    if (op == -1) return true;                  // 非法输入已由 readInt 回显，不重复报错
    std::cout << ">> 没有该选项。\n";
    return true;
}

void Library::readerMenu() {
    while (current_ && !inputEof()) {
        std::cout << "\n===== 【" << current_->roleName() << "】" << current_->getName()
                  << "（" << current_->idLabel() << ":" << current_->getId()
                  << "，上限 " << current_->maxBorrow() << " 本，借阅中 "
                  << current_->currentBorrowCount() << " 本）=====\n"
                  << " 1. 查询图书 / 资源\n"
                  << " 2. 显示全部图书（按书名排序）\n"
                  << " 3. 借阅图书\n"
                  << " 4. 归还图书\n"
                  << " 5. 我的借阅记录（含逾期与罚金）\n"
                  << " 6. 修改我的信息\n"
                  << " 7. 修改密码\n"
                  << " 0. 退出登录\n";
        int op = readInt("请选择: ");
        if (op == 0) { logout(); return; }
        switch (op) {
            case  1: searchBooks();    break;
            case  2: showAllBooks();   break;
            case  3: borrowBook();     break;
            case  4: returnBook();     break;
            case  5: showMyRecords();  break;
            case  6: changeMyInfo();   break;
            case  7: changePassword(); break;
            case -1: break;
            default: std::cout << ">> 没有该选项。\n";
        }
    }
}

void Library::adminMenu() {
    while (current_ && !inputEof()) {
        std::cout << "\n===== 【管理员】" << current_->getName() << " =====\n"
                  << " 1. 显示全部图书（按书名排序）\n"
                  << " 2. 查询图书 / 资源\n"
                  << " 3. 添加图书 / 资源\n"
                  << " 4. 修改图书 / 资源\n"
                  << " 5. 增减馆藏数量\n"
                  << " 6. 删除图书 / 资源\n"
                  << " 7. 用户管理\n"
                  << " 8. 查看全馆借阅记录\n"
                  << " 9. 修改我的信息\n"
                  << " 10. 修改密码\n"
                  << " 0. 退出登录\n";
        int op = readInt("请选择: ");
        if (op == 0) { logout(); return; }
        switch (op) {
            case  1: showAllBooks();    break;
            case  2: searchBooks();     break;
            case  3: addBook();         break;
            case  4: modifyBook();      break;
            case  5: changeCount();     break;
            case  6: removeBook();      break;
            case  7: userManage();      break;
            case  8: showAllRecords();  break;
            case  9: changeMyInfo();    break;
            case 10: changePassword();  break;
            case -1: break;
            default: std::cout << ">> 没有该选项。\n";
        }
    }
}

void Library::run() {
    std::cout << "========================================\n"
              << "   图书馆借阅管理系统（C++ 课程设计）\n"
              << "========================================\n";
    while (!inputEof()) {
        if (current_ == 0) {
            if (!mainMenu()) break;
        } else if (current_->isAdmin()) {   // ★ 虚：菜单由对象真实类型决定
            adminMenu();
        } else {
            readerMenu();
        }
    }
    save();                                  // 退出前最后保障
    std::cout << ">> 数据已保存到 books.txt / users.txt / records.txt，再见！\n";
}
