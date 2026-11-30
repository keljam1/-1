// ============================================================
// Teacher.h : 教师（Reader 的派生类）
//
// 【本类解决的问题】
//   1. 教师借阅上限（10 本）与学生（5 本）、普通读者（3 本）不同：
//      由构造函数默认参数给出，管理员仍可individual调整。
//      这样"上限"是数据而非硬编码，改规则不用改代码。
//   2. 教师比学生多"职称"而非"专业"：各自作为自己的派生类成员，
//      两个子类互不影响，父类 Reader 完全不知道这些字段。
//   3. 教师同样能借电子资源：重写 canBorrowType() 返回 true，
//      与学生的实现分开写 —— 将来若教师政策变了（例如可借更多类型
//      的教学数据库），只改这一个函数即可。
//
//   教师基本信息：工号、姓名、院系、最大借阅图书数量（指导书实验三要求）。
//
//   注意层次：Teacher 与 Student 是**兄弟**关系，都继承 Reader，
//   因此借书、还书、借阅记录全部复用 Reader 的实现。
// ============================================================
#ifndef TEACHER_H
#define TEACHER_H

#include "Reader.h"

class Teacher : public Reader {
public:
    Teacher();                                  // 默认构造函数（实验一要求）
    Teacher(const std::string& username,
            const std::string& password,
            const std::string& name,
            const std::string& id,              // 工号
            const std::string& dept,            // 院系
            int maxBorrow = 10,                 // 教师默认 10 本
            const std::string& title = "");     // 职称（派生类新增）

    std::string getRole() const override;       // "教师"
    const char* getIdLabel() const override;    // 编号叫"工号"

    std::string serialize() const override;     // 存盘："teacher|...|职称"
    Teacher*    clone() const override;              // 协变返回类型
    void        display(std::ostream& os) const override;
    bool        canBorrowType(const Book& book) const override;
    void        setExtraInfo(const std::string& extra) override;

    const std::string& getTitle() const { return title_; }
    void setTitle(const std::string& title);

private:
    std::string title_;   // 职称：教授 / 副教授 / 讲师 / 助教
};

#endif // TEACHER_H
