// ============================================================
// Magazine.cpp : 杂志实现
// ============================================================
#include "Magazine.h"
#include "Util.h"

#include <sstream>

Magazine::Magazine() {}

Magazine::Magazine(const std::string& isbn,
                   const std::string& title,
                   const std::string& author,
                   const std::string& publisher,
                   int year,
                   int count,
                   const std::string& issue,
                   const std::string& cycle)
    : Book(isbn, title, author, publisher, year, count),
      issue_(trim(issue)), cycle_(trim(cycle)) {
    if (issue_.empty())
        throw std::invalid_argument("期号不能为空（例如 2024-03）");
    if (cycle_.empty())
        throw std::invalid_argument("刊期不能为空（周刊 / 半月刊 / 月刊 / 季刊）");
}

void Magazine::setIssue(const std::string& issue) {
    if (trim(issue).empty()) throw std::invalid_argument("期号不能为空");
    issue_ = trim(issue);
}

void Magazine::setCycle(const std::string& cycle) {
    if (trim(cycle).empty()) throw std::invalid_argument("刊期不能为空");
    cycle_ = trim(cycle);
}

std::string Magazine::getType() const { return "杂志"; }
bool        Magazine::isDigital() const { return false; }
int         Magazine::borrowDays() const { return 15; }
double      Magazine::finePerDay() const { return 0.3; }

void Magazine::displayExtra(std::ostream& os) const {
    os << " 期号:" << issue_ << " 刊期:" << cycle_;
}

std::string Magazine::serialize() const {
    std::ostringstream oss;
    oss << "magazine|" << isbn_ << "|" << title_ << "|" << author_ << "|" << publisher_
        << "|" << year_ << "|" << count_ << "|" << available_
        << "|" << issue_ << "|" << cycle_;
    return oss.str();
}

Book* Magazine::clone() const {
    return new Magazine(*this);
}
