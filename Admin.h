// ============================================================
// Admin.h : 管理员（Person 的直接派生类）
//   管理员不参与借阅（借阅上限 0），只负责图书资源与用户的管理。
//   与 Reader 分支并列，同属 Person 家族 —— 体现继承层次的分支设计。
// ============================================================
#ifndef ADMIN_H
#define ADMIN_H

#include "Person.h"

class Admin : public Person {
public:
    Admin();                                  // 默认构造函数
    Admin(const std::string& username,
          const std::string& password,
          const std::string& name,
          const std::string& id,              // 工号
          const std::string& dept,            // 部门
          int maxBorrow = 0);

    std::string getRole() const override;
    const char* getIdLabel() const override;

    bool        canManageBooks() const override;
    void        printMenu() const override;
    std::string serialize() const override;
    Admin*      clone() const override;       // 协变返回类型
    int         getMaxBorrow() const override;    // 管理员不借书
};

#endif // ADMIN_H
