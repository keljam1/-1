// ============================================================
// Teacher.cpp : 教师实现
// ============================================================
#include "Teacher.h"
#include "Book.h"

#include <sstream>

Teacher::Teacher() {}

Teacher::Teacher(const std::string& username,
                 const std::string& password,
                 const std::string& name,
                 const std::string& id,
                 const std::string& dept,
                 int maxBorrow,
                 const std::string& title)
    : Reader(username, password, name, id, dept, maxBorrow),
      title_(title) {}

std::string Teacher::getRole() const { return "教师"; }
const char* Teacher::getIdLabel() const { return "工号"; }

bool Teacher::canBorrowType(const Book& book) const {
    (void)book;
    return true;
}

void Teacher::setTitle(const std::string& title) {
    title_ = title;
}

void Teacher::setExtraInfo(const std::string& extra) {
    title_ = extra;
}

void Teacher::display(std::ostream& os) const {
    Person::display(os);
    if (!title_.empty()) os << " 职称:" << title_;
    os << " 借阅中:" << currentBorrowCount() << "本"
       << " 累计罚金:" << totalFine() << "元";
}

std::string Teacher::serialize() const {
    return "teacher|" + serializeBase() + "|" + title_;
}

Teacher* Teacher::clone() const {
    return new Teacher(*this);
}
