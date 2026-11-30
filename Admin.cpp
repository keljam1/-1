// ============================================================
// Admin.cpp : 管理员实现
//
// 【为什么这个文件只有 48 行】
//   账号、密码、姓名、工号、院系、字段校验、setXxx 接口全部由 Person
//   提供，Admin 只需回答"我和别人哪里不一样"这 6 个问题。
//   代码短不等于功能少，而是把共性上移到了基类 —— 这正是继承的收益。
// ============================================================
#include "Admin.h"

#include <iostream>

// 默认构造函数：成员交给 Person 的默认构造函数初始化
Admin::Admin() {}

// 重载构造函数：把公共字段整体转交基类构造，自己不新增成员
Admin::Admin(const std::string& username,
             const std::string& password,
             const std::string& name,
             const std::string& id,
             const std::string& dept,
             int maxBorrow)
    : Person(username, password, name, id, dept, maxBorrow) {}

// ---- 身份标识 ----
std::string Admin::getRole() const { return "管理员"; }
const char* Admin::getIdLabel() const { return "工号"; }

// 解决"登录后进哪个菜单"：Library::login() 只调用这一个虚函数，
// 全程序没有一处判断过角色名
bool        Admin::canManageBooks() const { return true; }

// 解决"管理员能不能借书"：无论字段被改成多少，这里恒返回 0，
// Reader::borrowBook 的借阅上限判断必定拦下
int         Admin::getMaxBorrow() const { return 0; }

// 深拷贝：Library 的拷贝构造靠它复制出独立的管理员对象，
// 避免两个容器指向同一个对象而二次释放
Admin* Admin::clone() const {
    return new Admin(*this);
}

// 管理员专属菜单。打印内容与 Library::adminMenu() 的 switch 分支一一对应：
// 1~5 管图书资源，6~11 管用户与借阅记录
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

// 存盘格式：admin|username|password|name|id|dept|maxBorrow
// 首列的角色名是下次启动时还原派生类的唯一线索（Person::parse 靠它分派）
std::string Admin::serialize() const {
    return "admin|" + serializeBase();
}
