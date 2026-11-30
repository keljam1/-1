// ============================================================
// Student.cpp : 学生实现
//
// 【实现要点】
//   本文件真正"新写"的逻辑只有三处：canBorrowType 返回 true、
//   多一个 major_ 字段的读写、display/serialize 里补上专业。
//   借书、还书、记录、罚金全部继承自 Reader，一行都不用重写 ——
//   这就是"父类定共性、子类定差异"。
// ============================================================
#include "Student.h"
#include "Book.h"

#include <sstream>

Student::Student() {}

// 重载构造函数：公共字段交给 Reader → Person 逐层构造，
// 只有 major_ 是本类自己的活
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

// 【核心差异】学生可以使用全部资源类型（纸质书 / 杂志 / 电子资源）。
// 与 Reader::canBorrowType 的 !isDigital() 形成对照：
// 同一句 reader->canBorrowType(*book)，普通读者被拒、学生放行，
// 这就是指导书要求"不同类型学生借阅不同类型的图书或资源"的多态落点。
// 参数未使用，用 (void)book 显式标记，避免 -Wextra 警告。
bool Student::canBorrowType(const Book& book) const {
    (void)book;
    return true;
}

void Student::setMajor(const std::string& major) {
    major_ = major;
}

// 从 users.txt 还原对象时，只需给出"第 8 个字段是专业"，
// 不用知道具体类型 —— 由基类 Person::parse 统一调用
void Student::setExtraInfo(const std::string& extra) {
    major_ = extra;
}

// 显示：先让 Person 打印公共字段（账号/姓名/学号/院系/上限），
// 再补自己特有的专业，最后补借阅统计
void Student::display(std::ostream& os) const {
    Person::display(os);
    if (!major_.empty()) os << " 专业:" << major_;
    os << " 借阅中:" << currentBorrowCount() << "本"
       << " 累计罚金:" << totalFine() << "元";
}

// 存盘：角色名 + 公共字段 + 专业（第 8 个字段）
std::string Student::serialize() const {
    return "student|" + serializeBase() + "|" + major_;
}

// 深拷贝：协变返回 Student*，调用方拿到就是 Student*，无需转型
Student* Student::clone() const {
    return new Student(*this);
}
