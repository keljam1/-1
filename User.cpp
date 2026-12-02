/* ============================================================================
 * 文件：User.cpp        职责：BorrowRecord + Person 家族的「函数定义」
 * ----------------------------------------------------------------------------
 * 【答辩定位】老师问什么 → 翻这里
 *   · 借书四道关卡（45%）      → Person::borrow（空指针 / 权限 / 库存 / 上限）
 *   · 多态到底体现在哪        → borrow 里一句 canBorrow(*book) 和 book->borrowDays()
 *                                 全程没有一处 if (类型 == 电子资源)
 *   · 不同类型读者不同权限    → 搜 canBorrow：Student 拒绝电子，Teacher 全放行
 *   · 罚金是查询时现算的吗    → 是。returnBook 才结算并存进 fine 字段
 *   · 一行文本还原成记录对象  → BorrowRecord::fromLine
 *   · 文件里记录怎么找到主人  → Library.cpp 的 load() 按 account 分发
 * ----------------------------------------------------------------------------
 * 对应评分栏：45% 功能实现 / 25% 虚函数多态 / 15% 组合与依赖关系
 * ==========================================================================*/
#include "User.h"
#include "Book.h"
#include <sstream>

/* ---------------- BorrowRecord ---------------- */
BorrowRecord::BorrowRecord() : returned(false), fine(0.0) {}

// 逾期天数 = max(0, 结算日 - 应还日)。应还日 = 借出日 + 该类资源的借期
int BorrowRecord::overdueDays(int borrowDays) const {
    if (borrowDate.size() < 10) return 0;
    std::string due = addDays(borrowDate, borrowDays);
    std::string end = (returned && returnDate.size() >= 10) ? returnDate : today();
    int d = daysBetween(due, end);
    return d > 0 ? d : 0;
}

double BorrowRecord::fineAmount(int borrowDays, double perDay) const {
    return overdueDays(borrowDays) * perDay;
}

std::string BorrowRecord::toLine() const {
    std::ostringstream os;
    os << account << '|' << isbn << '|' << title << '|' << borrowDate << '|'
       << returnDate << '|' << (returned ? 1 : 0) << '|' << fine;
    return os.str();
}

bool BorrowRecord::fromLine(const std::string& line, BorrowRecord& out) {
    std::vector<std::string> f = split(line);
    if (f.size() < 6) return false;               // 坏行跳过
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

/* ---------------- Person 基类 ---------------- */
Person::Person() {}

Person::Person(const std::string& account, const std::string& password,
               const std::string& name, const std::string& id, const std::string& dept)
    : account_(account), password_(password), name_(name), id_(id), dept_(dept) {}

int Person::currentBorrowCount() const {
    int n = 0;
    for (std::size_t i = 0; i < records_.size(); ++i)
        if (!records_[i].returned) ++n;
    return n;
}

double Person::totalFine() const {
    double s = 0.0;
    for (std::size_t i = 0; i < records_.size(); ++i) s += records_[i].fine;
    return s;
}

// 借书：四道关卡 + 同时改人和书的状态。全部差异都来自虚函数，无类型判断
bool Person::borrow(Book* book, const std::string& date, std::string& msg) {
    if (book == 0) { msg = ">> 未找到该图书。"; return false; }
    if (!canBorrow(*book)) {                       // ★ 虚：不同角色权限不同
        msg = ">> 你的角色【" + roleName() + "】不能借阅【" + book->typeName() + "】。";
        return false;
    }
    if (!book->isAvailable()) {
        msg = ">> 《" + book->getTitle() + "》已无可借复本。";
        return false;
    }
    if (currentBorrowCount() >= maxBorrow()) {     // ★ 虚：不同角色上限不同
        std::ostringstream os;
        os << ">> 已达借阅上限 " << maxBorrow() << " 本。";
        msg = os.str();
        return false;
    }

    book->borrowOne();                             // ★ 改书的状态（地址传递才改得到）
    BorrowRecord r;
    r.account    = account_;
    r.isbn       = book->getIsbn();
    r.title      = book->getTitle();
    r.borrowDate = date;
    r.returnDate = "";
    r.returned   = false;
    r.fine       = 0.0;
    records_.push_back(r);                         // ★ 改人的状态（组合：记录挂在我身上）

    std::ostringstream os;
    os << ">> 借阅成功：《" << book->getTitle() << "》，借期 "
       << book->borrowDays() << " 天，应还 " << addDays(date, book->borrowDays()) << "。";
    msg = os.str();                               // ★ 虚：不同资源借期不同
    return true;
}

// 还书：找本人未归还记录 → 现算逾期与罚金 → 加回库存
bool Person::returnBook(Book* book, const std::string& date, std::string& msg) {
    if (book == 0) { msg = ">> 未找到该图书。"; return false; }
    for (std::size_t i = 0; i < records_.size(); ++i) {
        BorrowRecord& r = records_[i];
        if (r.returned || r.isbn != book->getIsbn()) continue;
        int    days = book->borrowDays();          // ★ 虚：借期按资源类型
        double per  = book->finePerDay();          // ★ 虚：罚金按资源类型
        double f    = r.fineAmount(days, per);
        r.returnDate = date;
        r.returned   = true;
        r.fine       = f;
        book->returnOne();
        std::ostringstream os;
        os << ">> 归还成功：《" << book->getTitle() << "》，逾期 "
           << r.overdueDays(days) << " 天，罚金 " << f << " 元。";
        msg = os.str();
        return true;
    }
    msg = ">> 你名下没有这本未归还的图书。";
    return false;
}

std::string Person::toLine() const {
    return roleName() + "|" + account_ + "|" + password_ + "|" + name_
           + "|" + id_ + "|" + dept_;
}

void Person::setBase(const std::vector<std::string>& f) {
    account_ = f[1]; password_ = f[2]; name_ = f[3]; id_ = f[4]; dept_ = f[5];
}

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

/* ---------------- Student：学生 ---------------- */
int         Student::maxBorrow() const { return 5; }
bool        Student::canBorrow(const Book& b) const { return !b.isDigital(); }  // 不借电子资源
std::string Student::roleName()   const { return "学生"; }
std::string Student::idLabel()    const { return "学号"; }
Person*     Student::clone()      const { return new Student(*this); }

/* ---------------- Teacher：教师 ---------------- */
int         Teacher::maxBorrow() const { return 10; }
bool        Teacher::canBorrow(const Book& /*b*/) const { return true; }        // 全部资源可借
std::string Teacher::roleName()   const { return "教师"; }
std::string Teacher::idLabel()    const { return "工号"; }
Person*     Teacher::clone()      const { return new Teacher(*this); }

/* ---------------- Admin：管理员（只管理，不借书）---------------- */
int         Admin::maxBorrow() const { return 0; }
bool        Admin::canBorrow(const Book& /*b*/) const { return false; }
std::string Admin::roleName()   const { return "管理员"; }
bool        Admin::isAdmin()    const { return true; }
Person*     Admin::clone()      const { return new Admin(*this); }
