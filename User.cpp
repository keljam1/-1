/* ============================================================================
 * 文件：User.cpp        借阅记录 + 人员家族的函数定义：借还流程与角色差异
 * ==========================================================================*/
#include "User.h"
#include "Book.h"
#include <sstream>

/* ---------------- BorrowRecord：借还记录的存取与计算 ---------------- */
BorrowRecord::BorrowRecord() : returned(false), fine(0.0) {}

// 逾期天数 = 结算日 - 应还日；应还日 = 借出日 + 该类资源的借期。
// 未归还时以今天为结算日，已归还时用实际归还日；小于 0 表示没逾期
int BorrowRecord::overdueDays(int borrowDays) const {
    if (borrowDate.size() < 10) return 0;
    std::string due = addDays(borrowDate, borrowDays);
    std::string end = (returned && returnDate.size() >= 10) ? returnDate : today();
    int d = daysBetween(due, end);
    return d > 0 ? d : 0;
}

// 罚金 = 逾期天数 × 该书每天罚金
double BorrowRecord::fineAmount(int borrowDays, double perDay) const {
    return overdueDays(borrowDays) * perDay;
}

// 序列化：7 个字段用 '|' 拼成一行
std::string BorrowRecord::toLine() const {
    std::ostringstream os;
    os << account << '|' << isbn << '|' << title << '|' << borrowDate << '|'
       << returnDate << '|' << (returned ? 1 : 0) << '|' << fine;
    return os.str();
}

// 反序列化：按 '|' 切字段填入；字段不足或关键字段为空都判为坏行
bool BorrowRecord::fromLine(const std::string& line, BorrowRecord& out) {
    std::vector<std::string> f = split(line);
    if (f.size() < 6) return false;               // 字段不足，跳过这行
    out.account    = f[0];
    out.isbn       = f[1];
    out.title      = f[2];
    out.borrowDate = f[3];
    out.returnDate = f[4];
    out.returned   = (f[5] == "1");
    out.fine       = 0.0;
    if (f.size() >= 7) {                          // 兼容没有罚金列的旧文件
        try { out.fine = std::stod(f[6]); } catch (const std::exception&) { out.fine = 0.0; }
    }
    return !out.account.empty() && !out.isbn.empty();
}

/* ---------------- Person 基类：构造、统计、借还、序列化 ---------------- */
Person::Person() {}

Person::Person(const std::string& account, const std::string& password,
               const std::string& name, const std::string& id, const std::string& dept)
    : account_(account), password_(password), name_(name), id_(id), dept_(dept) {}

// 统计未归还本数：遍历自己的记录，只数 returned == false 的
int Person::currentBorrowCount() const {
    int n = 0;
    for (std::size_t i = 0; i < records_.size(); ++i)
        if (!records_[i].returned) ++n;
    return n;
}

// 累计罚金：把各条记录已结算的罚金加起来
double Person::totalFine() const {
    double s = 0.0;
    for (std::size_t i = 0; i < records_.size(); ++i) s += records_[i].fine;
    return s;
}

// 借书：依次过四道关卡（空指针 → 权限 → 库存 → 上限），通过后改书和人的状态。
// 差异全部来自虚函数（canBorrow / maxBorrow / borrowDays），没有类型判断
bool Person::borrow(Book* book, const std::string& date, std::string& msg) {
    if (book == 0) { msg = ">> 未找到该图书。"; return false; }
    if (!canBorrow(*book)) {                       // 权限关卡：不同角色结果不同
        msg = ">> 你的角色【" + roleName() + "】不能借阅【" + book->typeName() + "】。";
        return false;
    }
    if (!book->isAvailable()) {
        msg = ">> 《" + book->getTitle() + "》已无可借复本。";
        return false;
    }
    if (currentBorrowCount() >= maxBorrow()) {     // 上限关卡：不同角色上限不同
        std::ostringstream os;
        os << ">> 已达借阅上限 " << maxBorrow() << " 本。";
        msg = os.str();
        return false;
    }

    book->borrowOne();                             // 改书：可借数减 1
    BorrowRecord r;                                // 造一条新记录
    r.account    = account_;
    r.isbn       = book->getIsbn();
    r.title      = book->getTitle();
    r.borrowDate = date;
    r.returnDate = "";
    r.returned   = false;
    r.fine       = 0.0;
    records_.push_back(r);                         // 改人：记录挂到自己的 vector 上

    std::ostringstream os;
    os << ">> 借阅成功：《" << book->getTitle() << "》，借期 "
       << book->borrowDays() << " 天，应还 " << addDays(date, book->borrowDays()) << "。";
    msg = os.str();                                // 借期按资源类型动态决定
    return true;
}

// 还书：找到本人未归还的同 ISBN 记录 → 现算罚金 → 标记归还 → 库存加回
bool Person::returnBook(Book* book, const std::string& date, std::string& msg) {
    if (book == 0) { msg = ">> 未找到该图书。"; return false; }
    for (std::size_t i = 0; i < records_.size(); ++i) {
        BorrowRecord& r = records_[i];
        if (r.returned || r.isbn != book->getIsbn()) continue;  // 跳过已还的和别的书
        int    days = book->borrowDays();          // 借期按资源类型
        double per  = book->finePerDay();          // 日罚金按资源类型
        double f    = r.fineAmount(days, per);     // 结算罚金
        r.returnDate = date;
        r.returned   = true;
        r.fine       = f;
        book->returnOne();                         // 库存加回
        std::ostringstream os;
        os << ">> 归还成功：《" << book->getTitle() << "》，逾期 "
           << r.overdueDays(days) << " 天，罚金 " << f << " 元。";
        msg = os.str();
        return true;
    }
    msg = ">> 你名下没有这本未归还的图书。";         // 没找到对应记录
    return false;
}

// 序列化：首列写角色名，读文件时据此还原派生类
std::string Person::toLine() const {
    return roleName() + "|" + account_ + "|" + password_ + "|" + name_
           + "|" + id_ + "|" + dept_;
}

// 反序列化辅助：把切好的字段回填到公共成员
void Person::setBase(const std::vector<std::string>& f) {
    account_ = f[1]; password_ = f[2]; name_ = f[3]; id_ = f[4]; dept_ = f[5];
}

// 工厂函数：按首列角色名创建 Student / Teacher / Admin，账号为空则判坏行
Person* Person::createFromLine(const std::string& line) {
    std::vector<std::string> f = split(line);
    if (f.size() < 6) return 0;
    Person* p = 0;
    if      (f[0] == "学生")   p = new Student();
    else if (f[0] == "教师")   p = new Teacher();
    else if (f[0] == "管理员") p = new Admin();
    else return 0;
    p->setBase(f);
    if (p->account_.empty()) { delete p; return 0; }
    return p;
}

/* ---------------- 三种角色的差异实现 ---------------- */
// 学生：上限 5；不能借电子资源；编号显示"学号"
int         Student::maxBorrow() const { return 5; }
bool        Student::canBorrow(const Book& b) const { return !b.isDigital(); }
std::string Student::roleName()   const { return "学生"; }
std::string Student::idLabel()    const { return "学号"; }
Person*     Student::clone()      const { return new Student(*this); }

// 教师：上限 10；所有资源都能借；编号显示"工号"
int         Teacher::maxBorrow() const { return 10; }
bool        Teacher::canBorrow(const Book& /*b*/) const { return true; }
std::string Teacher::roleName()   const { return "教师"; }
std::string Teacher::idLabel()    const { return "工号"; }
Person*     Teacher::clone()      const { return new Teacher(*this); }

// 管理员：上限 0，不能借书；isAdmin() 为 true 决定进入管理菜单
int         Admin::maxBorrow() const { return 0; }
bool        Admin::canBorrow(const Book& /*b*/) const { return false; }
std::string Admin::roleName()   const { return "管理员"; }
bool        Admin::isAdmin()    const { return true; }
Person*     Admin::clone()      const { return new Admin(*this); }
