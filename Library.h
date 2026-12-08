/* ============================================================================
 * 文件：Library.h        系统总控类：数据容器 + 全部功能函数的声明
 * ==========================================================================*/
#ifndef LIBRARY_H
#define LIBRARY_H

#include <memory>
#include <string>
#include <vector>
#include "Book.h"
#include "User.h"
#include "Admin.h"

class Library {
public:
    Library();

    /* 容器里存的是 unique_ptr 独占的堆对象，编译器生成的浅拷贝语义是错的，
     * 所以显式禁用拷贝。需要深拷贝时应逐元素调用 clone()。
     */
    Library(const Library&) = delete;
    Library& operator=(const Library&) = delete;

    void load();                 // 从四个 txt 读入数据
    void save() const;           // 把全部数据写回四个 txt
    void run();                  // 程序主循环

private:
    /* 用 vector<unique_ptr<基类>>：一个容器统一装所有派生类，既实现多态又自动释放 */
    std::vector<std::unique_ptr<Book> >   books_;    // 全部图书资源
    std::vector<std::unique_ptr<Person> > users_;    // 学生 / 教师，与管理员分开
    std::vector<std::unique_ptr<Admin> >  admins_;   // 管理员，独立存储和独立菜单
    Person* current_;            // 当前登录用户：可指向 users_ 或 admins_，不拥有

    static const char* BOOK_FILE;
    static const char* USER_FILE;
    static const char* ADMIN_FILE;
    static const char* RECORD_FILE;

    /* ---- 菜单与会话 ---- */
    bool mainMenu();                 // 未登录时的主菜单
    void readerMenu();               // 读者菜单（学生 / 教师共用）
    void adminMenu();                // 管理员菜单
    bool login();                    // 账号密码校验
    void logout() { current_ = 0; }  // 退出登录：清掉当前用户指针

    /* ---- 用户管理 ---- */
    void registerUser();             // 注册学生 / 教师
    void changeMyInfo();             // 修改本人姓名、院系、编号
    void changePassword();           // 修改密码
    void userManage();               // 管理员的学生 / 教师管理子菜单
    void adminManage();              // 管理员的账号管理子菜单（增删改，需密钥）

    /* ---- 图书管理：增删改查 + 增减数量 ---- */
    void listBooks(const std::vector<Book*>& list) const;  // 打印一组图书
    void showAllBooks();                 // 显示全部（按书名排序）
    void searchBooks();                  // 按关键字查询
    void addBook();                      // 添加图书
    void modifyBook();                   // 修改图书
    void removeBook();                   // 删除图书
    void changeCount();                  // 增减馆藏数量

    /* ---- 借还 ---- */
    void borrowBook();                   // 借书入口：选书后交给 Person::borrow
    void returnBook();                   // 还书入口：列未归还记录再结算
    void showMyRecords();                // 查看本人借阅记录
    void showAllRecords();               // 管理员查看全馆记录

    /* ---- 查找辅助 ---- */
    Book*   findBook(const std::string& isbn) const;      // 按 ISBN 精确查找
    Person* findUser(const std::string& account) const;   // 在学生 / 教师中按账号查找
    Admin*  findAdmin(const std::string& account) const;  // 在管理员中按账号查找
    Book*   pickBook(const std::string& key) const;       // ISBN 精确 / 书名模糊 / 多本时选编号
    bool    hasUnreturned(const std::string& isbn) const; // 该书是否有人未还（删书前检查）
    void    initDefaultData();                            // 首次运行时造演示数据
};

#endif
