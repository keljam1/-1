// ============================================================
// Admin.cpp : 管理员实现
// ============================================================
#include "Admin.h"

#include <iostream>

Admin::Admin() {}

Admin::Admin(const std::string& username,
             const std::string& password,
             const std::string& name,
             const std::string& id,
             const std::string& dept,
             int maxBorrow)
    : Person(username, password, name, id, dept, maxBorrow) {}

std::string Admin::getRole() const { return "管理员"; }
const char* Admin::getIdLabel() const { return "工号"; }
bool        Admin::canManageBooks() const { return true; }
int         Admin::getMaxBorrow() const { return 0; }

Admin* Admin::clone() const {
    return new Admin(*this);
}

void Admin::printMenu() const {
    std::cout << "\n===== 【管理员】" << getName()
              << "（工号:" << getId() << "，部门:" << getDept() << "）=====\n"
              << " ---------- 图书资源管理 ----------\n"
              << " 1. 查询图书 / 电子资源\n"
              << " 2. 添加图书 / 资源\n"
              << " 3. 修改图书 / 资源信息\n"
              << " 4. 删除图书 / 资源\n"
              << " 5. 增加 / 减少馆藏数量\n"
              << " ---------- 用户管理 ----------\n"
              << " 6. 添加借阅人（用户）\n"
              << " 7. 修改借阅人信息\n"
              << " 8. 删除借阅人\n"
              << " 9. 查看全部用户\n"
              << "10. 查看全部借阅记录\n"
              << "11. 修改密码\n"
              << " 0. 退出登录\n";
}

std::string Admin::serialize() const {
    return "admin|" + serializeBase();
}
