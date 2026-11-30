// ============================================================
// PaperBook.cpp : 纸质图书实现
//
// 【本文件解决的三个具体问题】
//   1. 特有字段的合法性：页数、书架不能是空或负数 —— 构造时校验，
//      非法直接抛异常，不给系统留脏数据。
//   2. 借期与罚金标准：用两个一行的虚函数回答，Library 无需知道
//      "纸质书"这个概念，照样能算应还日期和罚金。
//   3. 存盘顺序：8 个公共字段 + 书架 + 页数，与 Book::parse 的解析
//      顺序严格对应，改一处必须改另一处（这是文本格式的固有约束）。
// ============================================================
#include "PaperBook.h"
#include "Util.h"

#include <sstream>

// 默认构造：pages_ 置 0，避免未初始化值
PaperBook::PaperBook()
    : pages_(0) {}

// 重载构造：公共字段交给 Book（其中会做 ISBN / 书名 / 年份 / 数量的校验），
// 自己的两个字段在本体里校验 —— 这叫"分层校验"，谁的数据谁负责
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

// 修改书架：空字符串会让列表显示成 "书架:"，看不出信息，所以直接拒绝
void PaperBook::setShelf(const std::string& shelf) {
    if (trim(shelf).empty()) throw std::invalid_argument("书架位置不能为空");
    shelf_ = trim(shelf);
}

// 修改页数：上界 99999 拦住手滑多按几个 0 的情况
void PaperBook::setPages(int pages) {
    if (!isValidCount(pages, 1, 99999))
        throw std::invalid_argument("页数不合法（应在 1 ~ 99999 之间）");
    pages_ = pages;
}

// ---- 四句"业务规则"，是整条多态链的落点 ----
std::string PaperBook::getType() const { return "纸质书"; }
bool        PaperBook::isDigital() const { return false; }   // 普通读者可借
int         PaperBook::borrowDays() const { return 30; }     // 借期 30 天
double      PaperBook::finePerDay() const { return 0.5; }    // 逾期 0.5 元/天

// 只打印"纸质书特有"的部分：公共字段由 Book::display 统一打印，
// 若在这里重复打印 ISBN，一旦格式变动就要改三处
void PaperBook::displayExtra(std::ostream& os) const {
    os << " 书架:" << shelf_ << " 页数:" << pages_ << "页";
}

// 存盘：首列 "paper" 是还原时的类型线索；available_ 也必须存，
// 否则重启后"借出 1 本"的状态会丢失（变成全部可借）
std::string PaperBook::serialize() const {
    std::ostringstream oss;
    oss << "paper|" << isbn_ << "|" << title_ << "|" << author_ << "|" << publisher_
        << "|" << year_ << "|" << count_ << "|" << available_
        << "|" << shelf_ << "|" << pages_;
    return oss.str();
}

// 深拷贝：编译器生成的拷贝构造会逐成员复制 string 和 int，
// 对本类（无裸指针成员）已经足够，不必手写
Book* PaperBook::clone() const {
    return new PaperBook(*this);
}
