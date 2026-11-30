// ============================================================
// Magazine.cpp : 杂志实现
//
// 【为什么这个类值得单独存在】
//   它证明了继承体系是可扩展的：新增一种资源只需写一个 .h/.cpp，
//   重写 7 个虚函数，Library 的查询、借阅、存盘、显示逻辑一行都不用动。
//   如果当初把"纸质书 30 天 0.5 元"写死在 Library 里，加杂志就要
//   到处加 if (type == "magazine")。
// ============================================================
#include "Magazine.h"
#include "Util.h"

#include <sstream>

Magazine::Magazine() {}

// 重载构造：公共字段交给 Book 校验，期号 / 刊期在本体校验。
// 期号为空会导致列表里出现"期号:"后面什么都没有，所以必须拦住。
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

// ---- 与纸质书的实质差异：借期更短、罚金更低 ----
std::string Magazine::getType() const { return "杂志"; }
bool        Magazine::isDigital() const { return false; }   // 普通读者可借
int         Magazine::borrowDays() const { return 15; }     // 借期 15 天
double      Magazine::finePerDay() const { return 0.3; }    // 逾期 0.3 元/天

void Magazine::displayExtra(std::ostream& os) const {
    os << " 期号:" << issue_ << " 刊期:" << cycle_;
}

// 存盘：首列 "magazine"，其后 8 个公共字段 + 期号 + 刊期
std::string Magazine::serialize() const {
    std::ostringstream oss;
    oss << "magazine|" << isbn_ << "|" << title_ << "|" << author_ << "|" << publisher_
        << "|" << year_ << "|" << count_ << "|" << available_
        << "|" << issue_ << "|" << cycle_;
    return oss.str();
}

// 深拷贝
Book* Magazine::clone() const {
    return new Magazine(*this);
}
