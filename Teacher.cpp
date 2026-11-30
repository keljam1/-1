// ============================================================
// Teacher.cpp : 教师实现
//
// 【与 Student.cpp 的对称性】
//   两个文件结构几乎一致，差异只在：角色名、编号标签、默认上限、
//   新增字段名（职称 vs 专业）。这种"对称"本身就是继承层次合理的
//   证据 —— 如果两个子类的实现差得很远，就说明基类抽象错了。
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

// 教师可以使用全部资源类型。参数未使用，(void)book 消除 -Wextra 警告。
// 与 Reader::canBorrowType（!isDigital()）形成多态对照
bool Teacher::canBorrowType(const Book& book) const {
    (void)book;
    return true;
}

void Teacher::setTitle(const std::string& title) {
    title_ = title;
}

// 从 users.txt 还原对象时，把第 8 个字段解释为职称
void Teacher::setExtraInfo(const std::string& extra) {
    title_ = extra;
}

// 显示：Person 打公共字段 → 补职称 → 补借阅统计
void Teacher::display(std::ostream& os) const {
    Person::display(os);
    if (!title_.empty()) os << " 职称:" << title_;
    os << " 借阅中:" << currentBorrowCount() << "本"
       << " 累计罚金:" << totalFine() << "元";
}

// 存盘：角色名 + 公共字段 + 职称（第 8 个字段）
std::string Teacher::serialize() const {
    return "teacher|" + serializeBase() + "|" + title_;
}

// 深拷贝：协变返回 Teacher*
Teacher* Teacher::clone() const {
    return new Teacher(*this);
}
