// ============================================================
// EBook.h : 电子资源（Book 的派生类）
//   派生类新增成员：文件格式 format_、文件大小 sizeMB_
//   电子资源无实体复本，逾期不产生罚金
// ============================================================
#ifndef EBOOK_H
#define EBOOK_H

#include "Book.h"

class EBook : public Book {
public:
    EBook();                           // 默认构造函数
    EBook(const std::string& isbn,
          const std::string& title,
          const std::string& author,
          const std::string& publisher,
          int year,
          int count,
          const std::string& format,
          double sizeMB);

    std::string getType() const override;
    std::string serialize() const override;
    bool        isDigital() const override;
    int         borrowDays() const override;      // 电子资源借期 7 天
    double      finePerDay() const override;      // 电子资源不收取逾期罚金
    void        displayExtra(std::ostream& os) const override;
    Book*       clone() const override;

    const std::string& getFormat() const { return format_; }
    double getSizeMB() const { return sizeMB_; }
    void setFormat(const std::string& format);
    void setSizeMB(double sizeMB);

private:
    std::string format_;   // 文件格式：PDF / EPUB / TXT ...
    double      sizeMB_;   // 文件大小（MB）
};

#endif // EBOOK_H
