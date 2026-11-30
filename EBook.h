// ============================================================
// EBook.h : 电子资源（Book 的派生类）
//
// 【本类解决的问题】
//   1. "同一种资源在不同人眼里权限不同"：电子资源没有实体复本，
//      校外普通读者不能借 —— 靠 isDigital() 返回 true 表达，
//      Reader::canBorrowType 据此拒绝，未来加"仅限校园网"等规则
//      也只改这一处判断。
//   2. 借期更短（7 天）且不罚款：电子资源到期自动失效，不存在
//      "书被占着回不来"的问题，所以 finePerDay() 返回 0。
//      注意这是用"数据"表达规则，不是用 if 判断类型。
//   3. 特有字段：文件格式（PDF/EPUB）、文件大小（MB），作为派生类
//      成员存在，父类 Book 不需要为它们留位置。
//   4. 数量语义：电子资源的 count_ 代表"可同时借阅的并发数"，
//      逻辑上仍是"借一本少一个可用名额"，因此复用基类的 borrowOne。
// ============================================================
#ifndef EBOOK_H
#define EBOOK_H

#include "Book.h"

class EBook : public Book {
public:
    EBook();                           // 默认构造函数（实验一要求）
    EBook(const std::string& isbn,
          const std::string& title,
          const std::string& author,
          const std::string& publisher,
          int year,
          int count,
          const std::string& format,   // 文件格式
          double sizeMB);              // 文件大小

    std::string getType() const override;         // "电子资源"
    std::string serialize() const override;       // "ebook|..."
    bool        isDigital() const override;       // true → 普通读者不能借
    int         borrowDays() const override;      // 电子资源借期 7 天
    double      finePerDay() const override;      // 0：不收取逾期罚金
    void        displayExtra(std::ostream& os) const override;  // 格式 / 大小
    Book*       clone() const override;

    const std::string& getFormat() const { return format_; }
    double getSizeMB() const { return sizeMB_; }
    void setFormat(const std::string& format);
    void setSizeMB(double sizeMB);

private:
    std::string format_;   // 文件格式：PDF / EPUB / TXT ...（派生类新增）
    double      sizeMB_;   // 文件大小（MB）（派生类新增）
};

#endif // EBOOK_H
