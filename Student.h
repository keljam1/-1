// ============================================================
// Student.h : 学生（Reader 的派生类）
//   学生基本信息：学号、姓名、院系、最大借阅图书数量
//   派生类新增成员：专业 major_
//   默认借阅上限 5 本；可借阅全部类型资源
// ============================================================
#ifndef STUDENT_H
#define STUDENT_H

#include "Reader.h"

class Student : public Reader {
public:
    Student();                                  // 默认构造函数
    Student(const std::string& username,
            const std::string& password,
            const std::string& name,
            const std::string& id,              // 学号
            const std::string& dept,            // 院系
            int maxBorrow = 5,
            const std::string& major = "");     // 专业

    std::string getRole() const override;
    const char* getIdLabel() const override;

    std::string serialize() const override;
    Student*    clone() const override;              // 协变返回类型
    void        display(std::ostream& os) const override;
    bool        canBorrowType(const Book& book) const override;
    void        setExtraInfo(const std::string& extra) override;

    const std::string& getMajor() const { return major_; }
    void setMajor(const std::string& major);

private:
    std::string major_;   // 专业
};

#endif // STUDENT_H
