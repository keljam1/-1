// ============================================================
// Library.h : 图书借阅管理系统（整体类）
//
//   * 组合关系（实验二）：Library 以 vector 成员变量的形式"拥有"
//     全部图书资源和全部用户，图书 / 用户销毁时随 Library 一起销毁。
//   * 实验四：vector<unique_ptr<Book>> 与 vector<unique_ptr<Person>>
//     把多种派生类对象统一到基类指针容器中，通过基类指针调用虚函数。
//   * 实验五：vector 组织多个对象，push_back / erase / size 完成增删。
//   * 实验六：fstream 保存 / 加载全部对象，实现关闭程序后数据不丢失。
//   * 封装：所有文件格式、查找逻辑、流程控制都藏在类内部，
//     外部只通过 loadData() / run() / saveData() 三个接口使用。
// ============================================================
#ifndef LIBRARY_H
#define LIBRARY_H

#include <memory>
#include <string>
#include <vector>

#include "Book.h"
#include "Person.h"
#include "Record.h"

class Reader;

class Library {
public:
    Library();
    // 三法则：由于内部持有 new 出来的对象，拷贝必须做深拷贝，析构必须释放
    Library(const Library& other);              // 拷贝构造：深拷贝
    Library& operator=(const Library& other);   // 拷贝赋值：copy-and-swap
    ~Library();                                 // 析构：释放全部对象

    void loadData();        // 启动时从文件加载
    void saveData();        // 数据变化 / 退出时保存
    void run();             // 主循环

private:
    // ---------------- 数据成员（组合关系）----------------
    std::vector<std::unique_ptr<Book> >   books_;    // 全部图书资源
    std::vector<std::unique_ptr<Person> > users_;    // 全部用户（多态）
    Person* current_;                                // 当前登录用户（不拥有对象）

    static const char* BOOK_FILE;
    static const char* USER_FILE;
    static const char* RECORD_FILE;

    // ---------------- 查找（使用 Util.h 中的模板函数）----------------
    Book*   findBookByIsbn(const std::string& isbn) const;
    Person* findUser(const std::string& username) const;
    Reader* findReader(const std::string& username) const;
    int     indexOfBook(const std::string& isbn) const;
    int     indexOfUser(const std::string& username) const;

    // ---------------- 界面流程 ----------------
    bool mainMenu();                    // 返回 false 表示退出系统
    void login();
    void createUser(bool allowAdmin);   // 注册 / 管理员添加用户
    void readerMenu();
    void adminMenu();

    // ---------------- 图书资源管理 ----------------
    void searchBooks();
    void printBookList(const std::vector<Book*>& list) const;
    void addBook();
    void modifyBook();
    void removeBook();
    void changeBookCount();

    // ---------------- 借阅 ----------------
    void borrowBook();
    void returnBook();
    void showMyRecords();
    void showAllRecords();

    // ---------------- 用户管理 ----------------
    void modifyUser();
    void removeUser();
    void listUsers() const;
    void changeMyInfo();
    void changePassword();

    void initDefaultData();             // 首次运行写入默认数据

    // ---------------- 输入工具 ----------------
    static std::string readLine(const std::string& prompt);
    static int         readInt(const std::string& prompt);
    static double      readDouble(const std::string& prompt);
    static bool        confirm(const std::string& prompt);
};

#endif // LIBRARY_H
