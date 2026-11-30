// ============================================================
// EBook.cpp : 电子资源实现
//
// 【本类是"用数据表达规则"的最好例子】
//   1. 普通读者不能借电子资源 —— 不是靠到处写 if，而是靠
//      isDigital() 返回 true，让 Reader::canBorrowType 统一处理。
//   2. 不罚款 —— 不是靠 if (type == 电子) return 0，而是
//      finePerDay() 返回 0.0，Record::fineAmount 里 perDay<=0 自然返回 0。
//      规则写在数据里，代码里就没有特例分支。
// ============================================================
#include "EBook.h"
#include "Util.h"

#include <sstream>

EBook::EBook()
    : sizeMB_(0.0) {}

// 重载构造：公共字段交给 Book 校验；格式、大小在本体校验。
// 大小必须 > 0：0 MB 的电子书不是"很小"，而是录入错误。
EBook::EBook(const std::string& isbn,
             const std::string& title,
             const std::string& author,
             const std::string& publisher,
             int year,
             int count,
             const std::string& format,
             double sizeMB)
    : Book(isbn, title, author, publisher, year, count),
      format_(trim(format)), sizeMB_(sizeMB) {
    if (format_.empty())
        throw std::invalid_argument("文件格式不能为空（PDF / EPUB / TXT ...）");
    if (sizeMB_ <= 0.0 || sizeMB_ > 100000.0)
        throw std::invalid_argument("文件大小不合法（应在 0 ~ 100000 MB 之间）");
}

void EBook::setFormat(const std::string& format) {
    if (trim(format).empty()) throw std::invalid_argument("文件格式不能为空");
    format_ = trim(format);
}

void EBook::setSizeMB(double sizeMB) {
    if (sizeMB <= 0.0 || sizeMB > 100000.0)
        throw std::invalid_argument("文件大小不合法（应在 0 ~ 100000 MB 之间）");
    sizeMB_ = sizeMB;
}

// ---- 与其他两类资源的差异，全部落在数据上 ----
std::string EBook::getType() const { return "电子资源"; }
bool        EBook::isDigital() const { return true; }    // 普通读者不能借
int         EBook::borrowDays() const { return 7; }      // 借期 7 天
double      EBook::finePerDay() const { return 0.0; }    // 不罚款（数据即规则）

void EBook::displayExtra(std::ostream& os) const {
    os << " 格式:" << format_ << " 大小:" << sizeMB_ << "MB";
}

// 存盘：首列 "ebook"；大小用 double 原样写出，parse 时 std::stod 还原
std::string EBook::serialize() const {
    std::ostringstream oss;
    oss << "ebook|" << isbn_ << "|" << title_ << "|" << author_ << "|" << publisher_
        << "|" << year_ << "|" << count_ << "|" << available_
        << "|" << format_ << "|" << sizeMB_;
    return oss.str();
}

// 深拷贝：复制出的对象与原件互不影响（改副本的格式不会影响原书）
Book* EBook::clone() const {
    return new EBook(*this);
}
