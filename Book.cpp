// ============================================================
// Book.cpp : 图书资源抽象基类实现 + 工厂方法
//
// 【本文件解决的问题】
//   1. 非法数据入库：构造时校验，ISBN/书名/年份/数量不对就抛异常。
//   2. 数量守恒：改馆藏总量时自动重算可借数，杜绝"总量 3 本、可借 5 本"。
//   3. 修改字段绕过校验：所有 setXxx 都自带校验，改一个字段不会引入脏数据。
//   4. 显示格式统一：公共字段只在 display() 里写一次，派生类补差异。
//   5. 一行文本无法变回对象：parse() 读首列类型名，new 对应的子类。
// ============================================================
#include "Book.h"
#include "EBook.h"
#include "Magazine.h"
#include "PaperBook.h"
#include "Util.h"

#include <sstream>
#include <vector>

// ---------------- 构造函数 ----------------
// 默认构造：年份给当前年、数量给 1，保证派生类默认构造出来的对象
// 也能通过 validate()，不会一构造就抛异常
Book::Book()
    : year_(currentYear()), count_(1), available_(1) {}

// 重载构造：available_ 初始等于 count_（新书全部可借），随后立即校验。
// 注意"构造即校验"——如果等到入库时才检查，系统里就可能存在
// 一个 ISBN 是乱码的 Book 对象，任何一处忘了检查都会出错。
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

// ---------------- 合法性校验（实验一要求）----------------
// 【解决】"空书名""ISBN 只有 5 位""年份 0""馆藏 -2" 这些垃圾数据。
// 一律抛 std::invalid_argument，由调用方 catch 后提示用户，
// 而不是默默把脏数据存进文件。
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

// 转发给 Util.h 里的全局函数：把"ISBN 怎么算合法"这件事只定义一次，
// 静态成员函数只是给外部一个 Book::isValidIsbn 的调用入口
bool Book::isValidIsbn(const std::string& isbn) {
    return ::isValidIsbn(isbn);
}

// ---------------- 修改数据成员（带校验）----------------
// 【解决】"改了字段之后系统里出现脏数据"的问题。
// 若把这些字段设为 public，b->title_ = "" 就能直接写进去；
// 设为 private + 提供 setXxx 校验，非法值根本进不来。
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

// 【核心：数量守恒】
// 问题：假设馆藏 3 本、已借出 2 本（可借 1 本）。管理员把总量改成 2 本，
//      若只是 count_ = 2，就会出现"可借 1 本，但总量只有 2 本、已借 2 本"
//      —— 借出数超过总量，数据自相矛盾。
// 做法：先算出"已借出 = 总数 - 可借"，新总量不得小于已借出数，
//      然后把可借数重算为"新总量 - 已借出"。这样 count_ 与 available_
//      在任何时刻都满足 available_ = count_ - 已借出。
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
// 【解决】"书已经全借出去了还能再借"的问题。
// 判断与修改放在同一个函数里，任何调用方都无法绕过检查。
bool Book::borrowOne() {
    if (available_ <= 0) return false;
    --available_;
    return true;
}

// 【解决】"还书把可借数还超过总量"的问题（例如重复点归还两次）。
// available_ >= count_ 说明已经全部在馆，再还就是异常。
bool Book::returnOne() {
    if (available_ >= count_) return false;
    ++available_;
    return true;
}

// ---------------- 显示 ----------------
// 【模板方法】公共字段在这里打印，然后交给虚函数 displayExtra 补差异。
// 好处：三种资源的显示格式天然对齐；改公共部分的排版只改这一处。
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

// ---------------- 工厂 ----------------
// 【解决】"文件里一行文本，怎么变成对应的派生类对象"的问题。
// 文本格式（与各子类 serialize 一一对应）：
//   type|isbn|title|author|publisher|year|count|available|extra1|extra2
// 首列 type 是唯一线索：paper → PaperBook，magazine → Magazine，ebook → EBook。
// 没有它就只能猜字段数，非常脆弱。
std::unique_ptr<Book> Book::parse(const std::string& line) {
    std::vector<std::string> f = splitLine(line);
    if (f.size() < 8) return 0;      // 字段数不足：坏行，交给调用方跳过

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
            return 0;   // 未知类型（可能是旧版本文件）
        }

        // 【解决】"重启后借出状态丢失"的问题。
        // 构造时 available_ 默认等于 count_（全新状态），这里必须用
        // 文件里存的值覆盖，否则借出去的书重启后会变成全部在馆。
        // 同时做边界钳制：文件被手工改坏（可借 99 > 总量 3）也不会崩。
        int avail = std::stoi(f[7]);
        if (avail < 0)                 avail = 0;
        if (avail > book->count_)      avail = book->count_;
        book->available_ = avail;
    } catch (const std::exception&) {
        return 0;       // 数字解析失败 / 构造校验失败：由调用方给出警告
    }
    return book;
}
