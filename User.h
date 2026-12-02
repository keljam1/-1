/* ============================================================================
 * 文件：User.h          职责：★ 全部人员类 + 借阅记录结构，都在这一个文件
 * ----------------------------------------------------------------------------
 * 【答辩定位】老师问什么 → 翻这里
 *   · 继承树长什么样          → Person（抽象）→ Student / Teacher / Admin
 *   · 组合关系在哪（实验二）  → Person::records_（vector<BorrowRecord> 值成员）
 *   · 依赖关系在哪（实验二）  → class Book; 前置声明 + borrow(Book*) 参数用指针
 *   · 为什么说「地址传递」    → borrow/returnBook 会改书的可借数，必须传地址
 *   · 权限多态                → canBorrow(const Book&) 纯虚（学生不借电子资源）
 *   · 上限多态                → maxBorrow() 纯虚（学生 5 / 教师 10 / 管理员 0）
 *   · 普通虚函数的用法        → idLabel() 默认「编号」，Student→学号、Teacher→工号
 *   · 罚金和逾期怎么算        → BorrowRecord::overdueDays / fineAmount
 *   · 记录为什么不集中存      → 记录挂在各人身上，删用户时一并销毁
 * ----------------------------------------------------------------------------
 * 三棵继承树全貌（答辩可直接画这个）：
 *                 Person（抽象基类）
 *          ┌─────────┼─────────┐
 *       Student    Teacher   Admin
 *        学生        教师     管理员（不借书）
 * ----------------------------------------------------------------------------
 * 对应评分栏：15% 类设计与对象使用（组合/依赖）/ 25% 继承与虚函数多态
 * ==========================================================================*/
#ifndef USER_H
#define USER_H

#include <string>
#include <vector>
#include "Util.h"

class Book;     // 前置声明：依赖关系只需指针/引用，不必 include 整个 Book.h

/* 借阅记录：组合关系里的「部分」。结构定义在 .h，实现在 User.cpp */
struct BorrowRecord {
    std::string account;      // 归属账号（文件里靠它找到主人）
    std::string isbn;
    std::string title;        // 冗余存书名：书被删了历史记录仍可读
    std::string borrowDate;
    std::string returnDate;
    bool        returned;
    double      fine;         // 已归还：结算时存下；未归还：查询时现算

    BorrowRecord();
    int    overdueDays(int borrowDays) const;
    double fineAmount(int borrowDays, double perDay) const;
    std::string toLine() const;
    static bool fromLine(const std::string& line, BorrowRecord& out);
};

class Person {
public:
    Person();
    Person(const std::string& account, const std::string& password,
           const std::string& name, const std::string& id, const std::string& dept);
    virtual ~Person() {}                          // ★ 虚析构

    /* ---- 4 个纯虚函数：不同角色行为不同，统一由基类指针调用 ---- */
    virtual int         maxBorrow()  const = 0;   // 借阅上限
    virtual bool        canBorrow(const Book& b) const = 0;  // 资源权限（多态）
    virtual std::string roleName()   const = 0;   // "学生" / "教师" / "管理员"
    virtual Person*     clone()      const = 0;   // 多态深拷贝

    /* ---- 2 个普通虚函数：给默认实现，个别派生类才覆盖 ---- */
    virtual std::string idLabel() const { return "编号"; }
    virtual bool        isAdmin() const { return false; }

    bool checkPassword(const std::string& p) const { return p == password_; }
    void setPassword(const std::string& p) { password_ = p; }
    void setAccount (const std::string& v) { account_ = v; }
    void setName    (const std::string& v) { name_ = v; }
    void setId      (const std::string& v) { id_ = v; }
    void setDept    (const std::string& v) { dept_ = v; }

    const std::string& getAccount() const { return account_; }
    const std::string& getName()    const { return name_; }
    const std::string& getId()      const { return id_; }
    const std::string& getDept()    const { return dept_; }

    /* 组合：记录是 Person 的值成员，生命周期随人 */
    const std::vector<BorrowRecord>& getRecords() const { return records_; }
    std::vector<BorrowRecord>&       getRecords()       { return records_; }
    int    currentBorrowCount() const;
    double totalFine() const;

    /* ★ 依赖关系：参数是 Book*（地址传递）。借书同时改「人」和「书」的状态，
     *    若按值传 Book，改的只是副本，库存不会真的减少。 */
    bool borrow    (Book* book, const std::string& date, std::string& msg);
    bool returnBook(Book* book, const std::string& date, std::string& msg);

    std::string toLine() const;                    // 实验六：对象 → 一行文本
    static Person* createFromLine(const std::string& line);  // 工厂：首列角色标记

protected:
    void setBase(const std::vector<std::string>& f);
    std::string account_, password_, name_, id_, dept_;
    std::vector<BorrowRecord> records_;           // ★ 组合关系
};

/* ---------------- 派生类：声明在 .h，实现在 User.cpp ---------------- */
class Student : public Person {
public:
    Student() {}
    Student(const std::string& a, const std::string& p, const std::string& n,
            const std::string& i, const std::string& d) : Person(a, p, n, i, d) {}
    int         maxBorrow() const override;
    bool        canBorrow(const Book& b) const override;
    std::string roleName()   const override;
    std::string idLabel()    const override;
    Person*     clone()      const override;
};

class Teacher : public Person {
public:
    Teacher() {}
    Teacher(const std::string& a, const std::string& p, const std::string& n,
            const std::string& i, const std::string& d) : Person(a, p, n, i, d) {}
    int         maxBorrow() const override;
    bool        canBorrow(const Book& b) const override;
    std::string roleName()   const override;
    std::string idLabel()    const override;
    Person*     clone()      const override;
};

class Admin : public Person {
public:
    Admin() {}
    Admin(const std::string& a, const std::string& p, const std::string& n,
          const std::string& i, const std::string& d) : Person(a, p, n, i, d) {}
    int         maxBorrow() const override;
    bool        canBorrow(const Book& b) const override;
    std::string roleName()   const override;
    bool        isAdmin()    const override;
    Person*     clone()      const override;
};

#endif
