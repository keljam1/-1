/* ============================================================================
 * 文件：Library.h       职责：★ 系统总控类（组合类 / 业务编排 / 数据容器）
 * ----------------------------------------------------------------------------
 * 【答辩定位】老师问什么 → 翻这里
 *   · STL 用在哪（实验五）      → books_ / users_ 两个 vector<unique_ptr<...>>
 *   · 为什么放基类指针          → 一个 vector 统一装三种资源 / 三种角色（多态前提）
 *   · 组合关系在哪              → Library 包含 vector<unique_ptr<Book>>（整体-部分）
 *   · 为什么用 unique_ptr       → 自动释放，不需要手写 new/delete 配对
 *   · 三法则为什么不用手写      → 见下方「关于三法则」注释
 *   · 文件输入输出流（实验六）  → load() / save() 声明（实现在 Library.cpp）
 *   · 当前登录用户存在哪        → Person* current_（只指向，不拥有对象）
 *   · 老师问「功能在哪」        → 下面 private 区按功能分组列了全部函数
 * ----------------------------------------------------------------------------
 * 对应评分栏：15% STL 与文件流 / 15% 类设计（组合）/ 45% 功能实现
 * ==========================================================================*/
#ifndef LIBRARY_H
#define LIBRARY_H

#include <memory>
#include <string>
#include <vector>
#include "Book.h"
#include "User.h"

class Library {
public:
    Library();

    /* 【关于三法则】指导书实验一讲过：析构/拷贝构造/赋值运算符要么全写要么全不写。
     * 本类用 unique_ptr 独占堆对象，编译器生成的「按字节浅拷贝」在语义上是错的，
     * 所以这里显式禁用拷贝（C++11 的 = delete）。若真要拷贝，需逐元素调用 clone()
     * 做多态深拷贝 —— clone() 已在 Book / Person 里定义为纯虚函数。 */
    Library(const Library&) = delete;
    Library& operator=(const Library&) = delete;

    void load();                 // 实验六：ifstream 读三个 txt
    void save() const;           // 实验六：ofstream 写三个 txt
    void run();                  // 主循环

private:
    /* ★ STL + 多态：一个容器统一装所有派生类对象 */
    std::vector<std::unique_ptr<Book> >   books_;
    std::vector<std::unique_ptr<Person> > users_;
    Person* current_;            // 当前登录用户：指向 users_ 里的对象，不拥有

    static const char* BOOK_FILE;
    static const char* USER_FILE;
    static const char* RECORD_FILE;

    /* ---- 菜单与会话 ---- */
    bool mainMenu();
    void readerMenu();
    void adminMenu();
    bool login();
    void logout() { current_ = 0; }

    /* ---- 用户（答辩需求：用户管理）---- */
    void registerUser();
    void changeMyInfo();
    void changePassword();
    void userManage();

    /* ---- 图书（实验三/答辩需求：增删改查 + 增减数量）---- */
    void listBooks(const std::vector<Book*>& list) const;
    void showAllBooks();
    void searchBooks();
    void addBook();
    void modifyBook();
    void removeBook();
    void changeCount();

    /* ---- 借还（实验二依赖关系、实验四多态罚金）---- */
    void borrowBook();
    void returnBook();
    void showMyRecords();
    void showAllRecords();

    /* ---- 查找辅助 ---- */
    Book*   findBook(const std::string& isbn) const;
    Person* findUser(const std::string& account) const;
    Book*   pickBook(const std::string& key) const;   // ISBN 精确 / 书名模糊 / 多选一
    bool    hasUnreturned(const std::string& isbn) const;
    void    initDefaultData();
};

#endif
