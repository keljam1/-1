/* ============================================================================
 * 文件：Book.cpp        职责：Book 基类 + 三个派生类的「函数定义」
 * ----------------------------------------------------------------------------
 * 【答辩定位】老师问什么 → 翻这里
 *   · 虚函数的「定义」长什么样  → 下面每个 Xxx::typeName / borrowDays 都没有 virtual 字样
 *                                  （virtual 只写在 .h 里，.cpp 里看不到）
 *   · 三种资源借期罚金差异      → 搜 borrowDays / finePerDay（30/0.5、15/0.3、7/0）
 *   · 按类型显示不同信息        → 搜 displayExtra（分别打印装帧 / 期号 / 格式）
 *   · 一行文本如何还原成对象    → Book::createFromLine（首列类型标记 + 工厂）
 *   · 坏行为什么不会让程序崩    → createFromLine 里字段数校验 + try + validate
 * ----------------------------------------------------------------------------
 * 对应评分栏：25% 虚函数多态 / 15% 文件输入输出流 / 45% 功能实现
 * ==========================================================================*/
#include "Book.h"
#include <sstream>

/* ---------------- Book 基类 ---------------- */
Book::Book()
    : year_(0), pages_(0), total_(0), available_(0), price_(0.0) {}

Book::Book(const std::string& isbn, const std::string& title,
           const std::string& author, const std::string& publisher,
           int year, double price, int pages, int total, int available)
    : isbn_(isbn), title_(title), author_(author), publisher_(publisher),
      year_(year), pages_(pages), total_(total), available_(available),
      price_(price) {}

// 实验一：数据成员合法性验证。添加图书 / 从文件还原时都会过这一关
bool Book::validate() const {
    return isValidIsbn(isbn_) && !title_.empty() && !author_.empty()
        && isValidYear(year_) && price_ >= 0 && pages_ >= 0
        && total_ >= 0 && available_ >= 0 && available_ <= total_;
}

// 模板方法：不变的流程留在基类，变化点交给纯虚 displayExtra()
void Book::display(std::ostream& os) const {
    os << "[" << typeName() << "] 《" << title_ << "》 ISBN:" << isbn_
       << " 作者:" << author_ << " 出版社:" << publisher_
       << " 年份:" << year_ << " 定价:" << price_
       << " 页数:" << pages_ << " 馆藏:" << total_ << " 可借:" << available_;
    displayExtra(os);          // ★ 动态绑定：执行对象真实类型的那一份
}

// 实验六：对象 → 一行文本。首列写类型名，供 createFromLine 还原派生类
std::string Book::toLine() const {
    std::ostringstream os;
    os << typeName() << '|' << isbn_ << '|' << title_ << '|' << author_ << '|'
       << publisher_ << '|' << year_ << '|' << price_ << '|' << pages_ << '|'
       << total_ << '|' << available_ << '|' << extraToLine();
    return os.str();
}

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

// 工厂函数：按首列类型标记 new 出正确的派生类，再统一填基类字段与特有字段
Book* Book::createFromLine(const std::string& line) {
    std::vector<std::string> f = split(line);
    if (f.size() < 11) return 0;                 // 坏行：字段不足，跳过
    Book* b = 0;
    if      (f[0] == "一般图书") b = new PaperBook();
    else if (f[0] == "杂志")     b = new Magazine();
    else if (f[0] == "电子资源") b = new EBook();
    else return 0;                               // 未知类型，跳过
    try {
        b->setBase(f);
        b->setExtraFromLine(f[10]);
    } catch (const std::exception&) { delete b; return 0; }
    if (!b->validate()) { delete b; return 0; } // 数据不合法，跳过
    return b;
}

bool Book::addCount(int n) {
    if (n <= 0) return false;
    total_ += n;
    available_ += n;
    return true;
}

bool Book::subCount(int n) {
    if (n <= 0 || n > available_) return false;  // 已借出的复本不能减掉
    total_ -= n;
    available_ -= n;
    return true;
}

/* ---------------- PaperBook：一般图书 ---------------- */
PaperBook::PaperBook() : binding_("平装") {}
std::string PaperBook::typeName()   const { return "一般图书"; }
int         PaperBook::borrowDays() const { return 30; }
double      PaperBook::finePerDay() const { return 0.5; }
void PaperBook::displayExtra(std::ostream& os) const { os << " | 装帧:" << binding_; }
std::string PaperBook::extraToLine() const { return binding_; }
void PaperBook::setExtraFromLine(const std::string& s) { binding_ = s.empty() ? "平装" : s; }
Book* PaperBook::clone() const { return new PaperBook(*this); }

/* ---------------- Magazine：杂志 ---------------- */
Magazine::Magazine() : issue_("第1期") {}
std::string Magazine::typeName()   const { return "杂志"; }
int         Magazine::borrowDays() const { return 15; }
double      Magazine::finePerDay() const { return 0.3; }
void Magazine::displayExtra(std::ostream& os) const { os << " | 期号:" << issue_; }
std::string Magazine::extraToLine() const { return issue_; }
void Magazine::setExtraFromLine(const std::string& s) { issue_ = s.empty() ? "第1期" : s; }
Book* Magazine::clone() const { return new Magazine(*this); }

/* ---------------- EBook：电子资源 ---------------- */
EBook::EBook() : format_("PDF") {}
std::string EBook::typeName()   const { return "电子资源"; }
int         EBook::borrowDays() const { return 7; }
double      EBook::finePerDay() const { return 0.0; }   // 到期不罚款
bool        EBook::isDigital()  const { return true; }  // ★ 权限判断靠这个虚函数
void EBook::displayExtra(std::ostream& os) const { os << " | 格式:" << format_; }
std::string EBook::extraToLine() const { return format_; }
void EBook::setExtraFromLine(const std::string& s) { format_ = s.empty() ? "PDF" : s; }
Book* EBook::clone() const { return new EBook(*this); }
