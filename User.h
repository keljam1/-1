/* ============================================================================
 * 文件：User.h          借阅记录结构 + 人员基类 Person + 学生/教师/管理员
 * ==========================================================================*/
#ifndef USER_H
#define USER_H

#include <string>
#include <vector>
#include "Util.h"

class Book;     // 前置声明：只用指针/引用，不必包含整个 Book.h

// 借阅记录：作为 Person 的值成员存在（组合关系），人没了记录跟着没
struct BorrowRecord {
    std::string account;      // 归属账号：读文件时靠它把记录挂回对应读者
    std::string isbn;
    std::string title;        // 冗余存书名：书被删掉后历史记录仍能显示
    std::string borrowDate;
    std::string returnDate;
    bool        returned;
    double      fine;         // 已归还：结算时存下；未归还：查询时现算

    BorrowRecord();
    int    overdueDays(int borrowDays) const;             // 逾期天数
    double fineAmount(int borrowDays, double perDay) const; // 罚金 = 逾期天数 × 日罚金
    std::string toLine() const;                            // 记录 → 一行文本
    static bool fromLine(const std::string& line, BorrowRecord& out); // 一行文本 → 记录
};

// 人员抽象基类：账号密码等公共字段 + 借还书的公共流程
class Person {
public:
    Person();
    Person(const std::string& account, const std::string& password,
           const std::string& name, const std::string& id, const std::string& dept);
    virtual ~Person() {}                          // 虚析构：经基类指针释放派生类对象

    /* ---- 纯虚函数：不同角色行为不同，统一由基类指针调用 ---- */
    virtual int         maxBorrow()  const = 0;   // 借阅上限：学生 5 / 教师 10 / 管理员 0
    virtual bool        canBorrow(const Book& b) const = 0;  // 资源权限：学生不能借电子资源
    virtual std::string roleName()   const = 0;   // 角色名："学生" / "教师" / "管理员"
    virtual Person*     clone()      const = 0;   // 多态深拷贝

    /* ---- 普通虚函数：基类给默认实现，个别派生类才覆盖 ---- */
    virtual std::string idLabel() const { return "编号"; }  // 学生改"学号"，教师改"工号"
    virtual bool        isAdmin() const { return false; }   // 只有管理员返回 true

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

    /* 组合：借阅记录是 Person 的值成员，生命周期随人 */
    const std::vector<BorrowRecord>& getRecords() const { return records_; }  // 只读访问
    std::vector<BorrowRecord>&       getRecords()       { return records_; }  // 可写：加载/借还时用
    int    currentBorrowCount() const;   // 统计当前未归还的本数
    double totalFine() const;            // 累计已结算的罚金

    /* 依赖：参数是 Book*（地址传递）。借还要同时改「人」的记录和「书」的库存，
     * 按值传 Book 只会改副本，库存不会真的减少。 */
    bool borrow    (Book* book, const std::string& date, std::string& msg);
    bool returnBook(Book* book, const std::string& date, std::string& msg);

    std::string toLine() const;                            // 人员 → 一行文本，首列是角色名
    static Person* createFromLine(const std::string& line); // 工厂：按首列角色还原派生类

protected:
    void setBase(const std::vector<std::string>& f);       // 供工厂回填公共字段
    std::string account_, password_, name_, id_, dept_;
    std::vector<BorrowRecord> records_;                    // 组合：记录挂在本人体内
};

// 学生：可借 5 本，不能借电子资源，编号标签是"学号"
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

// 教师：可借 10 本，所有资源都能借，编号标签是"工号"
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

// 管理员：不借书（上限 0），负责管理；isAdmin() 决定进哪个菜单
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
