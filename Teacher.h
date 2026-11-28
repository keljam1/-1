// ============================================================
// Teacher.h : 教师（Reader 的派生类）
//   教师基本信息：工号、姓名、院系、最大借阅图书数量
//   派生类新增成员：职称 title_
//   默认借阅上限 10 本；可借阅全部类型资源
// ============================================================
#ifndef TEACHER_H
#define TEACHER_H

#include "Reader.h"

class Teacher : public Reader {
public:
    Teacher();                                  // 默认构造函数
    Teacher(const std::string& username,
            const std::string& password,
            const std::string& name,
            const std::string& id,              // 工号
            const std::string& dept,            // 院系
            int maxBorrow = 10,
            const std::string& title = "");     // 职称

    std::string getRole() const override;
    const char* getIdLabel() const override;

    std::string serialize() const override;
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
