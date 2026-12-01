// ============================================================
// Library.h : 图书借阅管理系统（整体类）
//
// 【本类解决的问题：把散落的规则组织成一个可运行的系统】
//   前面那些类各自解决了"一本书怎么校验""一个读者怎么借书"，
//   本类解决的是"这些对象放在哪、由谁调度、怎么存盘"：
//
//   1. 数据放哪（组合关系，实验二）：Library 以 vector 成员的形式
//      拥有全部图书和全部用户。它们不可能脱离 Library 存在，
//      Library 销毁时一并销毁 —— 这是组合，不是聚合。
//   2. 不同类型的对象怎么装进同一个容器（实验四/五）：
//      vector<unique_ptr<Book>> 与 vector<unique_ptr<Person>>，
//      基类指针装派生类对象，遍历时调用虚函数即得各自行为。
//      用 unique_ptr 而不是裸指针：容器析构时自动 delete，
//      即使中途抛异常也不会漏内存。
//   3. 数据怎么持久化（实验六）：loadData / saveData 用 fstream
//      读写三个 txt，重启不丢数据。
//   4. 拷贝时怎么不二次释放（三法则）：内部持有 new 出来的对象，
//      编译器默认的浅拷贝会让两个 Library 指向同一批对象，
//      析构时重复 delete 直接崩溃。因此显式实现深拷贝构造、
//      拷贝赋值（copy-and-swap）与析构。
//   5. 界面与逻辑怎么分开：本类只管"问什么、显示什么"，
//      "能不能借"由 Reader::borrowBook 判断，"借几天、罚多少"
//      由 Book 的虚函数给出。这样改规则不用动 900 行的界面代码。
//
//   对外只暴露三个接口：loadData() / run() / saveData()，
//   其余全部 private —— 外部无法绕过流程直接改容器。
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
    // 三法则：由于内部持有 new 出来的对象，拷贝必须做深拷贝，析构必须释放。
    // 三个函数必须同时存在 —— 只写析构不写拷贝，默认浅拷贝依然会双删。
    Library(const Library& other);              // 拷贝构造：逐元素 clone
    Library& operator=(const Library& other);   // 拷贝赋值：copy-and-swap
    ~Library();                                 // 析构：unique_ptr 自动释放

    void loadData();        // 启动时从文件加载（文件不存在则建默认数据）
    void saveData();        // 数据变化 / 退出时保存
    void run();             // 主循环

private:
    // ---------------- 数据成员（组合关系）----------------
    // 用 unique_ptr 的理由：容器里装的是派生类对象，必须用指针才能多态；
    // 用 unique_ptr 而非裸指针的理由：所有权明确，析构自动，异常安全
    std::vector<std::unique_ptr<Book> >   books_;    // 全部图书资源
    std::vector<std::unique_ptr<Person> > users_;    // 全部用户（多态）
    Person* current_;                                // 当前登录用户（不拥有对象）

    // 文件名集中定义：改文件名只改这三行（定义在 Library.cpp 顶部）
    static const char* BOOK_FILE;
    static const char* USER_FILE;
    static const char* RECORD_FILE;

    // ---------------- 查找（使用 Util.h 中的模板函数）----------------
    // 两类接口的分工：
    //   findXxx  → 返回指针，用于"取出来看/改"
    //   indexOfXxx → 返回下标，用于 erase（vector 删除必须给迭代器）
    Book*   findBookByIsbn(const std::string& isbn) const;
    // 关键字模糊找书：ISBN / 书名 / 作者 / 出版社，忽略大小写。
    // 借书、还书时用户往往只记得书名，不该逼他背 13 位 ISBN。
    std::vector<Book*> findBooksByKeyword(const std::string& key) const;
    Book*   pickBookByKeyword(const std::string& key);   // 命中多本时交互选一本
    Person* findUser(const std::string& username) const;
    Reader* findReader(const std::string& username) const;   // 内部走 asReader()
    int     indexOfBook(const std::string& isbn) const;
    int     indexOfUser(const std::string& username) const;

    // ---------------- 界面流程 ----------------
    bool mainMenu();                    // 返回 false 表示退出系统
    void login();
    void createUser(bool allowAdmin);   // 注册（false）/ 管理员添加用户（true）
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
    // 静态函数：不依赖对象状态，纯粹是"读一行、转数字"的脏活
    static std::string readLine(const std::string& prompt);
    static int         readInt(const std::string& prompt);
    static double      readDouble(const std::string& prompt);
    static bool        confirm(const std::string& prompt);
};

#endif // LIBRARY_H
