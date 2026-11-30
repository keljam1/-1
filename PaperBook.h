// ============================================================
// PaperBook.h : 纸质图书（Book 的派生类）
//
// 【本类解决的问题】
//   1. "不同类型资源规则不同"：纸质书借 30 天、逾期 0.5 元/天。
//      这些数字不写在 Library 里，而是重写 borrowDays() / finePerDay()
//      返回，于是 Library 只发一条消息，具体规则由对象自己回答。
//   2. "显示信息不同"：纸质书有书架和页数，电子书有格式和大小。
//      基类 display() 打印公共字段后调用虚函数 displayExtra()，
//      子类只管补自己的那一段，不必重写整个显示函数。
//   3. "存盘还原"：serialize() 把 8 个公共字段 + 2 个特有字段写成
//      一行，首列 "paper" 让 Book::parse 知道该 new 哪个类。
//   4. "什么时候必须深拷贝"：clone() 提供多态复制入口，
//      Library 拷贝时不需要知道具体子类。
//
//   指导书"一般图书、杂志、电子资源"三类中的「一般图书」即本类。
// ============================================================
#ifndef PAPERBOOK_H
#define PAPERBOOK_H

#include "Book.h"

class PaperBook : public Book {
public:
    PaperBook();                       // 默认构造函数（实验一要求）
    PaperBook(const std::string& isbn,
              const std::string& title,
              const std::string& author,
              const std::string& publisher,
              int year,
              int count,
              const std::string& shelf,   // 书架位置
              int pages);                 // 页数

    // ---- 重写（override）基类纯虚函数，构成运行时多态 ----
    std::string getType() const override;         // "纸质书"
    std::string serialize() const override;       // "paper|..."
    bool        isDigital() const override;       // false
    int         borrowDays() const override;      // 纸质书借期 30 天
    double      finePerDay() const override;      // 逾期 0.5 元/天
    void        displayExtra(std::ostream& os) const override;  // 书架 / 页数
    Book*       clone() const override;           // 多态深拷贝

    const std::string& getShelf() const { return shelf_; }
    int  getPages() const { return pages_; }
    void setShelf(const std::string& shelf);      // 带校验，空值抛异常
    void setPages(int pages);                     // 带校验，非法范围抛异常

private:
    std::string shelf_;   // 书架位置，如 A-01（派生类新增）
    int         pages_;   // 页数（派生类新增）
};

#endif // PAPERBOOK_H
