/* ============================================================================
 * 文件：User.h          借阅记录 + 人员基类 Person + 学生/教师（管理员独立在 Admin.h）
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
    int    overdueDays(int borrowDays) const;
    double fineAmount(int borrowDays, double perDay) const;
    std::string toLine() const;
    static bool fromLine(const std::string& line, BorrowRecord& out);
};

// 人员抽象基类：账号、密码、姓名、学院 + 借还书公共流程
class Person {
public:
    Person();
    Person(const std::string& account, const std::string& password,
           const std::string& name, const std::string& dept);
    virtual ~Person() {}

    /* ---- 纯虚函数：不同角色行为不同，统一由基类指针调用 ---- */
    virtual int         maxBorrow()     const = 0;   // 学生 5 / 教师 10 / 管理员 0
    virtual bool        canBorrow(const Book& b) const = 0;
    virtual std::string roleName()      const = 0;
    virtual Person*     clone()         const = 0;
    virtual bool        isValidAccount() const = 0;  // 账号格式：老师 T+4 位、学生 512025+4 位

    virtual bool isAdmin() const { return false; }   // 只有管理员返回 true

    bool checkPassword(const std::string& p) const { return p == password_; }
    void setPassword(const std::string& p) { password_ = p; }
    void setAccount (const std::string& v) { account_ = v; }
    void setName    (const std::string& v) { name_ = v; }
    void setDept    (const std::string& v) { dept_ = v; }

    const std::string& getAccount() const { return account_; }
    const std::string& getName()    const { return name_; }
    const std::string& getDept()    const { return dept_; }

    const std::vector<BorrowRecord>& getRecords() const { return records_; }
    std::vector<BorrowRecord>&       getRecords()       { return records_; }
    int    currentBorrowCount() const;
    double totalFine() const;

    /* 依赖：参数是 Book*，借还要同时改「人」的记录和「书」的库存 */
    bool borrow    (Book* book, const std::string& date, std::string& msg);
    bool returnBook(Book* book, const std::string& date, std::string& msg);

    std::string toLine() const;                            // 人员 → 一行文本，首列是角色名
    static Person* createFromLine(const std::string& line); // 工厂：只还原学生 / 教师

protected:
    void setBase(const std::vector<std::string>& f);       // 回填公共字段，兼容旧版 6 列数据
    std::string account_, password_, name_, dept_;
    std::vector<BorrowRecord> records_;
};

// 学生：账号 5120250000-5120259999，学院固定计算机学院，可借 5 本
class Student : public Person {
public:
    Student() {}
    Student(const std::string& a, const std::string& p, const std::string& n,
            const std::string& d) : Person(a, p, n, d) {}
    int         maxBorrow()      const override;
    bool        canBorrow(const Book& b) const override;
    std::string roleName()       const override;
    Person*     clone()          const override;
    bool        isValidAccount() const override;
};

// 教师：账号 T0000-T9999，学院固定计算机学院，可借 10 本
class Teacher : public Person {
public:
    Teacher() {}
    Teacher(const std::string& a, const std::string& p, const std::string& n,
            const std::string& d) : Person(a, p, n, d) {}
    int         maxBorrow()      const override;
    bool        canBorrow(const Book& b) const override;
    std::string roleName()       const override;
    Person*     clone()          const override;
    bool        isValidAccount() const override;
};

#endif
