/* ============================================================================
 * 文件：Admin.h         管理员类：独立于学生/教师，仍继承 Person，数据单独保存
 * ==========================================================================*/
#ifndef ADMIN_H
#define ADMIN_H

#include "User.h"

// 管理员：不借书（上限 0），登录后还必须通过密钥认证才能进入管理菜单
class Admin : public Person {
public:
    Admin();
    Admin(const std::string& a, const std::string& p, const std::string& n,
          const std::string& d);

    int         maxBorrow()      const override;
    bool        canBorrow(const Book& b) const override;
    std::string roleName()       const override;
    Person*     clone()          const override;
    bool        isValidAccount() const override;
    bool        isAdmin()        const override;

    static Admin* createFromLine(const std::string& line);  // 只从 admins.txt 还原管理员
};

#endif
