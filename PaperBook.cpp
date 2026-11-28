// ============================================================
// PaperBook.cpp : 纸质图书实现
// ============================================================
#include "PaperBook.h"
#include "Util.h"

#include <sstream>

PaperBook::PaperBook()
    : pages_(0) {}

PaperBook::PaperBook(const std::string& isbn,
                     const std::string& title,
                     const std::string& author,
                     const std::string& publisher,
                     int year,
                     int count,
                     const std::string& shelf,
                     int pages)
    : Book(isbn, title, author, publisher, year, count),
      shelf_(trim(shelf)), pages_(pages) {
    if (!isValidCount(pages_, 1, 99999))
        throw std::invalid_argument("页数不合法（应在 1 ~ 99999 之间）");
}

void PaperBook::setShelf(const std::string& shelf) {
    if (trim(shelf).empty()) throw std::invalid_argument("书架位置不能为空");
    shelf_ = trim(shelf);
}

void PaperBook::setPages(int pages) {
    if (!isValidCount(pages, 1, 99999))
        throw std::invalid_argument("页数不合法（应在 1 ~ 99999 之间）");
    pages_ = pages;
}

std::string PaperBook::getType() const { return "纸质书"; }
bool        PaperBook::isDigital() const { return false; }
int         PaperBook::borrowDays() const { return 30; }
double      PaperBook::finePerDay() const { return 0.5; }

void PaperBook::displayExtra(std::ostream& os) const {
    os << " 书架:" << shelf_ << " 页数:" << pages_ << "页";
}

std::string PaperBook::serialize() const {
    std::ostringstream oss;
    oss << "paper|" << isbn_ << "|" << title_ << "|" << author_ << "|" << publisher_
        << "|" << year_ << "|" << count_ << "|" << available_
        << "|" << shelf_ << "|" << pages_;
    return oss.str();
}

Book* PaperBook::clone() const {
    return new PaperBook(*this);   // 使用编译器生成的拷贝构造函数完成深拷贝
}
