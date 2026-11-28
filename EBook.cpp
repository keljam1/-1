// ============================================================
// EBook.cpp : 电子资源实现
// ============================================================
#include "EBook.h"
#include "Util.h"

#include <sstream>

EBook::EBook()
    : sizeMB_(0.0) {}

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

std::string EBook::getType() const { return "电子资源"; }
bool        EBook::isDigital() const { return true; }
int         EBook::borrowDays() const { return 7; }
double      EBook::finePerDay() const { return 0.0; }

void EBook::displayExtra(std::ostream& os) const {
    os << " 格式:" << format_ << " 大小:" << sizeMB_ << "MB";
}

std::string EBook::serialize() const {
    std::ostringstream oss;
    oss << "ebook|" << isbn_ << "|" << title_ << "|" << author_ << "|" << publisher_
        << "|" << year_ << "|" << count_ << "|" << available_
        << "|" << format_ << "|" << sizeMB_;
    return oss.str();
}

Book* EBook::clone() const {
    return new EBook(*this);
}
