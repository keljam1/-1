// ============================================================
// Reader.h : 借阅者（Person 的派生类，Student / Teacher 的基类）
//
//   本类集中体现指导书实验二的两种类关系：
//   (1) 组合关系（has-a）：Reader 以 vector<BorrowRecord> 作为成员变量，
//       即「读者 —— 借阅记录」，读者销毁时记录随之销毁。
//   (2) 依赖关系（use-a）：Reader::borrowBook / returnBook 的形参是
//       Book 的指针，Reader 只在成员函数中"使用"Book，
//       通过指针修改图书对象的可借数量 —— 书的状态变化要反映到原对象上，
//       所以必须传地址（指针）而不能传值。
//       为了让依赖只停留在接口层面，这里只对 Book 做前置声明，
//       不 #include "Book.h"（编译器无需知道 Book 的布局）。
// ============================================================
#ifndef READER_H
#define READER_H

#include <string>
#include <vector>

#include "Person.h"
#include "Record.h"

class Book;   // 前置声明：体现"依赖"而非"包含"

class Reader : public Person {
public:
    Reader();                          // 默认构造函数
    Reader(const std::string& username,
           const std::string& password,
           const std::string& name,
           const std::string& id,
           const std::string& dept,
           int maxBorrow);

    // ---- 重写基类纯虚函数 ----
    std::string getRole() const override;
    bool        canManageBooks() const override;
    void        printMenu() const override;
    std::string serialize() const override;
    Reader*     clone() const override;     // 协变返回类型：返回 Reader*
    void        display(std::ostream& os) const override;

    Reader* asReader() override { return this; }

    // 能否借阅某类资源（虚函数：普通读者不能借电子资源，学生 / 教师可以）
    virtual bool canBorrowType(const Book& book) const;

    // ---- 依赖关系：借书 / 还书，参数为 Book 的指针 ----
    //  成功返回 true，msg 中带回给用户看的提示信息
    bool borrowBook(Book* book, const std::string& date, std::string& msg);
    bool returnBook(Book* book, const std::string& date, std::string& msg);

    // ---- 借阅情况 ----
    int  currentBorrowCount() const;                 // 当前借阅中数量
    double totalFine() const;                        // 累计已产生罚金
    const std::vector<BorrowRecord>& getRecords() const { return records_; }
    void addRecord(const BorrowRecord& r);           // 从文件加载记录时使用

protected:
    std::vector<BorrowRecord> records_;   // 组合关系：读者拥有自己的借阅记录
};

#endif // READER_H
