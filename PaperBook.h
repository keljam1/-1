// ============================================================
// PaperBook.h : 纸质图书（Book 的派生类）
//   派生类新增成员：书架位置 shelf_、页数 pages_
//   重写基类虚函数：类型名、序列化、显示、借期、罚金标准、深拷贝
// ============================================================
#ifndef PAPERBOOK_H
#define PAPERBOOK_H

#include "Book.h"

class PaperBook : public Book {
public:
    PaperBook();                       // 默认构造函数
    PaperBook(const std::string& isbn,
              const std::string& title,
              const std::string& author,
              const std::string& publisher,
              int year,
              int count,
              const std::string& shelf,
              int pages);

    // ---- 重写（override）基类纯虚函数，构成运行时多态 ----
    std::string getType() const override;
    std::string serialize() const override;
    bool        isDigital() const override;
    int         borrowDays() const override;      // 纸质书借期 30 天
    double      finePerDay() const override;      // 逾期 0.5 元/天
    void        displayExtra(std::ostream& os) const override;
    Book*       clone() const override;           // 协变返回类型

    const std::string& getShelf() const { return shelf_; }
    int  getPages() const { return pages_; }
    void setShelf(const std::string& shelf);
    void setPages(int pages);

private:
    std::string shelf_;   // 书架位置
    int         pages_;   // 页数
};

#endif // PAPERBOOK_H
