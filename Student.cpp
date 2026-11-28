// ============================================================
// Student.cpp : 学生实现
// ============================================================
#include "Student.h"
#include "Book.h"

#include <sstream>

Student::Student() {}

Student::Student(const std::string& username,
                 const std::string& password,
                 const std::string& name,
                 const std::string& id,
                 const std::string& dept,
                 int maxBorrow,
                 const std::string& major)
    : Reader(username, password, name, id, dept, maxBorrow),
      major_(major) {}

std::string Student::getRole() const { return "学生"; }
const char* Student::getIdLabel() const { return "学号"; }

// 学生可以使用全部资源类型（纸质书 / 杂志 / 电子资源）
bool Student::canBorrowType(const Book& book) const {
    (void)book;
    return true;
}

void Student::setMajor(const std::string& major) {
    major_ = major;
}

void Student::setExtraInfo(const std::string& extra) {
    major_ = extra;
}

void Student::display(std::ostream& os) const {
    Person::display(os);
    if (!major_.empty()) os << " 专业:" << major_;
    os << " 借阅中:" << currentBorrowCount() << "本"
       << " 累计罚金:" << totalFine() << "元";
}

std::string Student::serialize() const {
    return "student|" + serializeBase() + "|" + major_;
}

Student* Student::clone() const {
    return new Student(*this);
}
