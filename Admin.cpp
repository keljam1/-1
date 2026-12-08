/* ============================================================================
 * 文件：Admin.cpp       管理员类的函数实现：账号解析、角色行为、多态克隆
 * ==========================================================================*/
#include "Admin.h"

Admin::Admin() {}
Admin::Admin(const std::string& a, const std::string& p, const std::string& n,
             const std::string& d) : Person(a, p, n, d) {}

int         Admin::maxBorrow() const { return 0; }
bool        Admin::canBorrow(const Book& /*b*/) const { return false; }
std::string Admin::roleName()  const { return "管理员"; }
Person*     Admin::clone()     const { return new Admin(*this); }
bool        Admin::isValidAccount() const { return true; }   // 管理员账号规则由管理界面维护
bool        Admin::isAdmin()   const { return true; }

// 从 admins.txt 的一行还原管理员；兼容旧版 6 列和新版 5 列
Admin* Admin::createFromLine(const std::string& line) {
    std::vector<std::string> f = split(line);
    if (f.size() < 5 || f[0] != "管理员") return 0;
    Admin* p = new Admin();
    p->setBase(f);
    if (p->account_.empty()) { delete p; return 0; }
    return p;
}
