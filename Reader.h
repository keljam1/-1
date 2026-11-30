// ============================================================
// Reader.h : 借阅者（Person 的派生类，Student / Teacher 的基类）
//
// 【本类为什么是整个设计的核心】
//   指导书实验二要求说清楚类与类之间的两种关系，本类同时体现两种：
//
//   (1) 组合关系（has-a）：Reader 以 vector<BorrowRecord> 作为成员变量，
//       即「读者 —— 借阅记录」。读者销毁时，他的记录随之销毁；
//       借阅记录不可能脱离某个读者独立存在 —— 这就是组合与聚合的区别。
//
//   (2) 依赖关系（use-a）：Reader::borrowBook / returnBook 的形参是
//       Book 的指针，Reader 只在成员函数里"使用"Book，不持有它。
//
//   【为什么借书必须传指针而不是传值】
//     借书要改变"这本书还剩几本可借"。若写成 borrowBook(Book b)，
//     改的是副本，函数返回后图书库里的原对象毫无变化 —— 用户看到
//     "借阅成功"，但库存没减。传指针才能改到调用方持有的那个对象。
//
//   【为什么这里只前置声明 class Book; 而不 #include "Book.h"】
//     本头文件只需要知道"有个类型叫 Book"，用到 Book* 就够
//     （指针大小固定，编译器不必知道 Book 的布局）。这不只是编译速度
//     的优化，更是设计意图的声明：Reader 依赖 Book 的接口，
//     不依赖它的定义。完整定义放在 Reader.cpp 里 include。
//     反过来看，records_ 那行必须包含 Record.h，因为 vector 需要知道
//     元素类型的大小 —— 组合要求完整定义，依赖只要求一个名字，
//     这个语法差异正好对应两种关系的强弱差别。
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
    Reader();                          // 默认构造函数（实验一要求）
    Reader(const std::string& username,
           const std::string& password,
           const std::string& name,
           const std::string& id,
           const std::string& dept,
           int maxBorrow);

    // ---- 重写基类纯虚函数 ----
    std::string getRole() const override;       // "普通读者"
    bool        canManageBooks() const override;// false → 进读者菜单
    void        printMenu() const override;     // 读者 6 项菜单
    std::string serialize() const override;     // 存盘："reader|..."
    Reader*     clone() const override;         // 协变返回类型：返回 Reader*
    void        display(std::ostream& os) const override;

    // 把自己交给 Library 当"能借书的用户"用（Admin 返回 0）
    Reader* asReader() override { return this; }

    // 能否借阅某类资源（虚函数：普通读者不能借电子资源，学生 / 教师可以）
    // 【多态的关键落点】同一个消息，四种身份给出不同答案
    virtual bool canBorrowType(const Book& book) const;

    // ---- 依赖关系：借书 / 还书，参数为 Book 的指针 ----
    //  成功返回 true，msg 中带回给用户看的提示信息
    //  【为什么错误信息用 msg 出参而不是直接打印】
    //    Reader 是业务逻辑，不该负责界面。把"借不了的原因"写成字符串
    //    返回，Library 决定打印到哪（屏幕/日志），职责才分得清。
    bool borrowBook(Book* book, const std::string& date, std::string& msg);
    bool returnBook(Book* book, const std::string& date, std::string& msg);

    // ---- 借阅情况 ----
    int  currentBorrowCount() const;                 // 当前借阅中数量（未归还）
    double totalFine() const;                        // 累计已产生罚金
    const std::vector<BorrowRecord>& getRecords() const { return records_; }
    void addRecord(const BorrowRecord& r);           // 从文件加载记录时使用

protected:
    // 【组合关系】读者拥有自己的借阅记录：用值存储（不是指针），
    // 读者对象销毁时 vector 自动析构所有记录，无需手动 delete
    std::vector<BorrowRecord> records_;
};

#endif // READER_H
