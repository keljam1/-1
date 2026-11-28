// ============================================================
// Reader.cpp : 借阅者实现
//   借书 / 还书是「依赖关系」的具体体现：
//   成员函数的参数是 Book 的指针，通过指针改变图书对象的可借数量，
//   书对象的状态变化因此能反映到图书库中的原对象上。
// ============================================================
#include "Reader.h"
#include "Book.h"
#include "Util.h"

#include <iostream>
#include <sstream>

Reader::Reader() {}

Reader::Reader(const std::string& username,
               const std::string& password,
               const std::string& name,
               const std::string& id,
               const std::string& dept,
               int maxBorrow)
    : Person(username, password, name, id, dept, maxBorrow) {}

// ---------------- 角色信息 ----------------
std::string Reader::getRole() const { return "普通读者"; }
bool        Reader::canManageBooks() const { return false; }

Reader* Reader::clone() const {
    return new Reader(*this);
}

void Reader::display(std::ostream& os) const {
    Person::display(os);
    os << " 借阅中:" << currentBorrowCount() << "本"
       << " 累计罚金:" << totalFine() << "元";
}

void Reader::printMenu() const {
    std::cout << "\n===== 【" << getRole() << "】" << getName()
              << "（" << getIdLabel() << ":" << getId() << "，借阅上限 " << getMaxBorrow()
              << " 本，借阅中 " << currentBorrowCount() << " 本）=====\n"
              << " 1. 查询图书 / 电子资源\n"
              << " 2. 借阅图书\n"
              << " 3. 归还图书\n"
              << " 4. 我的借阅记录（含逾期与罚金）\n"
              << " 5. 修改我的信息\n"
              << " 6. 修改密码\n"
              << " 0. 退出登录\n";
}

std::string Reader::serialize() const {
    return "reader|" + serializeBase();
}

// ---------------- 借阅类型权限（多态：同一消息，不同读者行为不同）----------------
bool Reader::canBorrowType(const Book& book) const {
    // 校外普通读者不能使用电子资源
    return !book.isDigital();
}

// ---------------- 借书（依赖关系）----------------
bool Reader::borrowBook(Book* book, const std::string& date, std::string& msg) {
    if (book == 0) {
        msg = ">> 借阅失败：图书不存在！";
        return false;
    }
    if (!canBorrowType(*book)) {
        msg = ">> 借阅失败：你的账号类型不能借阅【" + book->getType() + "】，请咨询管理员！";
        return false;
    }
    if (!book->isAvailable()) {
        msg = ">> 借阅失败：《" + book->getTitle() + "》已全部借出，请稍后再来！";
        return false;
    }
    if (currentBorrowCount() >= getMaxBorrow()) {
        std::ostringstream oss;
        oss << ">> 借阅失败：已达借阅上限（" << getMaxBorrow() << " 本），请先归还图书！";
        msg = oss.str();
        return false;
    }

    book->borrowOne();      // 通过指针修改图书对象的状态

    BorrowRecord r;
    r.username   = getUsername();
    r.isbn       = book->getIsbn();
    r.bookTitle  = book->getTitle();
    r.borrowDate = date;
    r.returnDate = "";
    r.returned   = false;
    r.fine       = 0.0;
    records_.push_back(r);   // 组合关系：记录随读者一起保存

    std::ostringstream oss;
    oss << ">> 借阅成功！《" << book->getTitle() << "》"
        << " 借出日期:" << date
        << "，应还日期:" << addDays(date, book->borrowDays())
        << "（" << book->getType() << "借期 " << book->borrowDays() << " 天）";
    msg = oss.str();
    return true;
}

// ---------------- 还书（依赖关系 + 逾期罚款）----------------
bool Reader::returnBook(Book* book, const std::string& date, std::string& msg) {
    if (book == 0) {
        msg = ">> 归还失败：图书不存在！";
        return false;
    }

    // 找到本人借阅该书中最近一条尚未归还的记录
    int idx = -1;
    for (int i = static_cast<int>(records_.size()) - 1; i >= 0; --i) {
        if (records_[i].isbn == book->getIsbn() && !records_[i].returned) {
            idx = i;
            break;
        }
    }
    if (idx < 0) {
        msg = ">> 归还失败：你没有借阅《" + book->getTitle() + "》！";
        return false;
    }

    int    overdue = records_[idx].overdueDays(date, book->borrowDays());
    double fine    = records_[idx].fineAmount(date, book->borrowDays(), book->finePerDay());

    records_[idx].returned   = true;
    records_[idx].returnDate = date;
    records_[idx].fine       = fine;

    book->returnOne();      // 通过指针把书交还图书库

    std::ostringstream oss;
    oss << ">> 归还成功！《" << book->getTitle() << "》 归还日期:" << date;
    if (overdue > 0) {
        oss << "\n   逾期 " << overdue << " 天，应缴罚金 " << fine << " 元"
            << "（" << book->getType() << " " << book->finePerDay() << " 元/天）";
    } else {
        oss << "，未逾期，感谢按时归还！";
    }
    msg = oss.str();
    return true;
}

// ---------------- 借阅情况统计 ----------------
int Reader::currentBorrowCount() const {
    int n = 0;
    for (std::vector<BorrowRecord>::size_type i = 0; i < records_.size(); ++i) {
        if (!records_[i].returned) ++n;
    }
    return n;
}

double Reader::totalFine() const {
    double sum = 0.0;
    for (std::vector<BorrowRecord>::size_type i = 0; i < records_.size(); ++i) {
        sum += records_[i].fine;
    }
    return sum;
}

void Reader::addRecord(const BorrowRecord& r) {
    records_.push_back(r);
}
