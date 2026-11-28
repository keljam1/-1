// ============================================================
// Book.cpp : 图书资源抽象基类实现 + 工厂方法
// ============================================================
#include "Book.h"
#include "EBook.h"
#include "Magazine.h"
#include "PaperBook.h"
#include "Util.h"

#include <sstream>
#include <vector>

// ---------------- 构造函数 ----------------
Book::Book()
    : year_(currentYear()), count_(1), available_(1) {}

Book::Book(const std::string& isbn,
           const std::string& title,
           const std::string& author,
           const std::string& publisher,
           int year,
           int count)
    : isbn_(trim(isbn)),
      title_(trim(title)),
      author_(trim(author)),
      publisher_(trim(publisher)),
      year_(year),
      count_(count),
      available_(count) {
    validate();          // 构造即校验，非法数据直接抛出异常
}

// ---------------- 合法性校验（实验一）----------------
void Book::validate() const {
    if (!isValidIsbn(isbn_))
        throw std::invalid_argument("ISBN 不合法（应为 10 位或 13 位，可含 - 分隔符）");
    if (title_.empty())
        throw std::invalid_argument("书名不能为空");
    if (title_.size() > 60)
        throw std::invalid_argument("书名过长（不超过 60 个字符）");
    if (author_.empty())
        throw std::invalid_argument("作者不能为空");
    if (publisher_.empty())
        throw std::invalid_argument("出版社不能为空");
    if (!isValidYear(year_))
        throw std::invalid_argument("出版年份不合法（应在 1900 ~ 当前年份+1 之间）");
    if (!isValidCount(count_, 1, 999))
        throw std::invalid_argument("馆藏数量不合法（应在 1 ~ 999 之间）");
    if (available_ < 0 || available_ > count_)
        throw std::invalid_argument("可借数量不合法");
}

bool Book::isValidIsbn(const std::string& isbn) {
    return ::isValidIsbn(isbn);
}

// ---------------- 修改数据成员（带校验）----------------
void Book::setTitle(const std::string& title) {
    if (trim(title).empty()) throw std::invalid_argument("书名不能为空");
    title_ = trim(title);
}

void Book::setAuthor(const std::string& author) {
    if (trim(author).empty()) throw std::invalid_argument("作者不能为空");
    author_ = trim(author);
}

void Book::setPublisher(const std::string& publisher) {
    if (trim(publisher).empty()) throw std::invalid_argument("出版社不能为空");
    publisher_ = trim(publisher);
}

void Book::setYear(int year) {
    if (!isValidYear(year)) throw std::invalid_argument("出版年份不合法");
    year_ = year;
}

void Book::setCount(int count) {
    int borrowed = count_ - available_;        // 已借出数量不能凭空消失
    if (count < borrowed)
        throw std::invalid_argument("馆藏数量不能小于当前已借出数量");
    if (!isValidCount(count, 1, 999))
        throw std::invalid_argument("馆藏数量不合法（应在 1 ~ 999 之间）");
    count_     = count;
    available_ = count - borrowed;
}

// ---------------- 借还 ----------------
bool Book::borrowOne() {
    if (available_ <= 0) return false;
    --available_;
    return true;
}

bool Book::returnOne() {
    if (available_ >= count_) return false;
    ++available_;
    return true;
}

// ---------------- 显示 ----------------
void Book::display(std::ostream& os) const {
    os << "[" << getType() << "]"
       << " ISBN:" << isbn_
       << " 《" << title_ << "》"
       << " 作者:" << author_
       << " 出版社:" << publisher_
       << " " << year_ << "年";
    displayExtra(os);     // 派生类补充自己特有的信息（多态）
    os << " 馆藏:" << available_ << "/" << count_
       << " 状态:" << (isAvailable() ? "可借" : "已全部借出");
}

// ---------------- 工厂：type|isbn|title|author|publisher|year|count|available|extra1|extra2
std::unique_ptr<Book> Book::parse(const std::string& line) {
    std::vector<std::string> f = splitLine(line);
    if (f.size() < 8) return 0;

    std::unique_ptr<Book> book;
    try {
        int year  = std::stoi(f[5]);
        int count = std::stoi(f[6]);

        if (f[0] == "paper") {
            if (f.size() < 10) return 0;
            book.reset(new PaperBook(f[1], f[2], f[3], f[4], year, count,
                                     f[8], std::stoi(f[9])));
        } else if (f[0] == "magazine") {
            if (f.size() < 10) return 0;
            book.reset(new Magazine(f[1], f[2], f[3], f[4], year, count,
                                    f[8], f[9]));
        } else if (f[0] == "ebook") {
            if (f.size() < 10) return 0;
            book.reset(new EBook(f[1], f[2], f[3], f[4], year, count,
                                 f[8], std::stod(f[9])));
        } else {
            return 0;   // 未知类型
        }

        int avail = std::stoi(f[7]);
        if (avail < 0)                 avail = 0;
        if (avail > book->count_)      avail = book->count_;
        book->available_ = avail;
    } catch (const std::exception&) {
        return 0;       // 数据损坏或非法：由调用方给出警告
    }
    return book;
}
