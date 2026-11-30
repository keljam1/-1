// ============================================================
// Student.h : 学生（Reader 的派生类）
//
// 【本类解决的问题】
//   1. "学生能借电子资源、普通读者不能"这类差异化规则：如果写在
//      Reader::borrowBook 里判断角色名，每加一种身份都要改那个函数。
//      这里重写 canBorrowType() 恒返回 true，判断就落到了具体类里。
//   2. 学生比普通读者多一个"专业"字段：作为派生类新增成员 major_，
//      父类完全不知道它的存在，加字段不影响任何已有代码。
//   3. 借阅上限不同（学生 5 本）：构造函数默认参数给出，同时允许
//      管理员在用户管理里改成别的值。
//   4. 基类指针取不到派生类成员的问题：clone() 用协变返回类型
//      返回 Student*，复制时不用再做任何类型转换。
//
//   学生基本信息：学号、姓名、院系、最大借阅图书数量（指导书实验三要求）。
// ============================================================
#ifndef STUDENT_H
#define STUDENT_H

#include "Reader.h"

class Student : public Reader {
public:
    Student();                                  // 默认构造函数（实验一要求）
    Student(const std::string& username,
            const std::string& password,
            const std::string& name,
            const std::string& id,              // 学号
            const std::string& dept,            // 院系
            int maxBorrow = 5,                  // 学生默认 5 本
            const std::string& major = "");     // 专业（派生类新增）

    std::string getRole() const override;       // "学生"
    const char* getIdLabel() const override;    // 编号叫"学号"

    std::string serialize() const override;     // 存盘："student|...|专业"
    Student*    clone() const override;              // 协变返回类型
    void        display(std::ostream& os) const override;
    bool        canBorrowType(const Book& book) const override;  // 全部类型可借
    void        setExtraInfo(const std::string& extra) override; // 从文件读专业

    const std::string& getMajor() const { return major_; }
    void setMajor(const std::string& major);

private:
    std::string major_;   // 专业：派生类新增的成员，父类不知道它的存在
};

#endif // STUDENT_H
