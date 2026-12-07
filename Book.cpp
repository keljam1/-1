/* ============================================================================
 * 文件：Book.cpp        图书类的函数定义：基类公共逻辑 + 三种资源的具体参数
 * ==========================================================================*/
#include "Book.h"
#include <sstream>

/* ---------------- Book 基类：构造函数 ---------------- */
Book::Book()
    : year_(0), pages_(0), total_(0), available_(0), price_(0.0) {}

Book::Book(const std::string& isbn, const std::string& title,
           const std::string& author, const std::string& publisher,
           int year, double price, int pages, int total, int available)
    : isbn_(isbn), title_(title), author_(author), publisher_(publisher),
      year_(year), pages_(pages), total_(total), available_(available),
      price_(price) {}

// 数据校验：ISBN 合法、必填项非空、数值非负、可借数不超过馆藏数
bool Book::validate() const {
    return isValidIsbn(isbn_) && !title_.empty() && !author_.empty()
        && isValidYear(year_) && price_ >= 0 && pages_ >= 0
        && total_ >= 0 && available_ >= 0 && available_ <= total_;
}

// 打印图书：公共字段写在这里，末尾的差异字段交给纯虚 displayExtra()
void Book::display(std::ostream& os) const {
    os << "[" << typeName() << "] 《" << title_ << "》 ISBN:" << isbn_
       << " 作者:" << author_ << " 出版社:" << publisher_
       << " 年份:" << year_ << " 定价:" << price_
       << " 页数:" << pages_ << " 馆藏:" << total_ << " 可借:" << available_;
    displayExtra(os);          // 动态绑定：执行对象真实类型的那一份
}

// 序列化：首列写类型名，读文件时靠它判断该还原成哪种派生类
std::string Book::toLine() const {
    std::ostringstream os;
    os << typeName() << '|' << isbn_ << '|' << title_ << '|' << author_ << '|'
       << publisher_ << '|' << year_ << '|' << price_ << '|' << pages_ << '|'
       << total_ << '|' << available_ << '|' << extraToLine();
    return os.str();
}

// 反序列化辅助：把切好的字段回填到基类成员，并修正不合理的数值
void Book::setBase(const std::vector<std::string>& f) {
    isbn_ = f[1]; title_ = f[2]; author_ = f[3]; publisher_ = f[4];
    year_      = std::atoi(f[5].c_str());
    price_     = std::atof(f[6].c_str());
    pages_     = std::atoi(f[7].c_str());
    total_     = std::atoi(f[8].c_str());
    available_ = std::atoi(f[9].c_str());
    if (total_ < 0) total_ = 0;
    if (available_ < 0) available_ = 0;
    if (available_ > total_) available_ = total_;
}

// 工厂函数：按首列类型标记 new 出派生类，填字段并校验；坏行返回 0 让调用方跳过
Book* Book::createFromLine(const std::string& line) {
    std::vector<std::string> f = split(line);
    if (f.size() < 11) return 0;                 // 字段不足，是坏行
    Book* b = 0;
    if      (f[0] == "一般图书") b = new PaperBook();
    else if (f[0] == "杂志")     b = new Magazine();
    else if (f[0] == "电子资源") b = new EBook();
    else return 0;                               // 未知类型，跳过
    try {
        b->setBase(f);
        b->setExtraFromLine(f[10]);
    } catch (const std::exception&) { delete b; return 0; }  // 转换失败：回收对象
    if (!b->validate()) { delete b; return 0; }  // 数据不合法：回收对象
    return b;
}

// 增加馆藏：总数和可借数同时加，数量必须为正
bool Book::addCount(int n) {
    if (n <= 0) return false;
    total_ += n;
    available_ += n;
    return true;
}

// 减少馆藏：已借出去的复本不能减，所以减少量不能超过当前可借数
bool Book::subCount(int n) {
    if (n <= 0 || n > available_) return false;
    total_ -= n;
    available_ -= n;
    return true;
}

/* ---------------- PaperBook：一般图书的 7 个虚函数实现 ----------------
 * 借期 30 天，罚金 0.5 元/天，特有字段是装帧。
 */
PaperBook::PaperBook() : binding_("平装") {}
std::string PaperBook::typeName()   const { return "一般图书"; }
int         PaperBook::borrowDays() const { return 30; }
double      PaperBook::finePerDay() const { return 0.5; }
void PaperBook::displayExtra(std::ostream& os) const { os << " | 装帧:" << binding_; }
std::string PaperBook::extraToLine() const { return binding_; }
void PaperBook::setExtraFromLine(const std::string& s) { binding_ = s.empty() ? "平装" : s; }
Book* PaperBook::clone() const { return new PaperBook(*this); }

/* ---------------- Magazine：杂志的 7 个虚函数实现 ----------------
 * 借期 15 天，罚金 0.3 元/天，特有字段是期号。
 */
Magazine::Magazine() : issue_("第1期") {}
std::string Magazine::typeName()   const { return "杂志"; }
int         Magazine::borrowDays() const { return 15; }
double      Magazine::finePerDay() const { return 0.3; }
void Magazine::displayExtra(std::ostream& os) const { os << " | 期号:" << issue_; }
std::string Magazine::extraToLine() const { return issue_; }
void Magazine::setExtraFromLine(const std::string& s) { issue_ = s.empty() ? "第1期" : s; }
Book* Magazine::clone() const { return new Magazine(*this); }

/* ---------------- EBook：电子资源的实现 ----------------
 * 借期 7 天，罚金 0；isDigital() 返回 true，供借书权限判断使用。
 */
EBook::EBook() : format_("PDF") {}
std::string EBook::typeName()   const { return "电子资源"; }
int         EBook::borrowDays() const { return 7; }
double      EBook::finePerDay() const { return 0.0; }   // 到期不罚款
bool        EBook::isDigital()  const { return true; }  // 只有电子资源返回 true
void EBook::displayExtra(std::ostream& os) const { os << " | 格式:" << format_; }
std::string EBook::extraToLine() const { return format_; }
void EBook::setExtraFromLine(const std::string& s) { format_ = s.empty() ? "PDF" : s; }
Book* EBook::clone() const { return new EBook(*this); }
