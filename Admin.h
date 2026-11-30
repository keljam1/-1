// ============================================================
// Admin.h : 管理员（Person 的直接派生类）
//
// 【本类解决的问题】
//   1. 权限判断散落各处的问题：如果到处写 if (role == "admin")，
//      每加一种角色就要把所有分支改一遍。这里让 Person 声明
//      canManageBooks() 纯虚函数，管理员返回 true、读者返回 false，
//      调用方只问"你能管书吗"，从此不用再改任何判断。
//   2. 菜单硬编码的问题：管理员 11 项功能、读者 6 项功能完全不同。
//      用虚函数 printMenu()，同一句 current_->printMenu()，
//      两种身份看到两份不同菜单。
//   3. 继承层次设计的问题：管理员不借书，若继承 Reader 就会白拿
//      borrowBook()、records_ 这些用不上的东西，属于错误的 is-a。
//      因此本类直接挂在 Person 下，与 Reader 分支并列。
//   4. "管理员能不能借书"的问题：重写 getMaxBorrow() 恒返回 0，
//      即使有人把 maxBorrow_ 字段改大，借阅上限判断依然会拦住。
//
//   指导书实验三要求对用户做继承派生（学生 / 教师 / 管理员），
//   本类即其中的管理员。
// ============================================================
#ifndef ADMIN_H
#define ADMIN_H

#include "Person.h"

class Admin : public Person {
public:
    Admin();                                  // 默认构造函数（实验一要求）
    Admin(const std::string& username,        // 重载构造函数（实验一要求）
          const std::string& password,
          const std::string& name,
          const std::string& id,              // 工号
          const std::string& dept,            // 部门
          int maxBorrow = 0);                 // 管理员默认不借书

    // ---- 重写基类纯虚函数：通过 Person* 调用时按真实类型分派 ----
    std::string getRole() const override;     // 显示为"管理员"
    const char* getIdLabel() const override;  // 编号叫"工号"而非"学号"

    bool        canManageBooks() const override;   // true → 登录后进管理菜单
    void        printMenu() const override;        // 管理员专属 11 项菜单
    std::string serialize() const override;        // 存盘写成 "admin|..."
    Admin*      clone() const override;            // 深拷贝（协变返回 Admin*）
    int         getMaxBorrow() const override;     // 恒为 0：管理员不借书
};

#endif // ADMIN_H
