// ============================================================
// Util.h : 通用小工具（header-only，全部为 inline / template）
//
// 【这个文件解决什么问题】
//   程序里反复出现的、与业务无关的脏活，集中在这里一次性写好：
//     1) 字符串清洗：用户输错时前后带空格、文件里有多余空白
//     2) 数据校验：ISBN / 年份 / 数量 / 日期是否合法（实验一要求）
//     3) 日期运算：算"应还日期"、"逾期几天"、"今天"（借还功能的基础）
//     4) 模板查找：在 vector<unique_ptr<T>> 里按条件找元素（实验五要求）
//
//   为什么单独放一个头文件：
//     这些函数被 Book / Person / Reader / Library 多处共用。若各写一份，
//     校验规则就会不一致（比如管理员入口允许 1800 年，读者入口不允许）。
//     集中一处 = 全系统只有一套规则。
//
//   为什么用 inline / template 写在头文件里：
//     inline 让多个 .cpp 包含同一份定义而不会重复定义报错；
//     template 必须放在头文件里，编译器才能在实例化时看到函数体。
// ============================================================
#ifndef UTIL_H
#define UTIL_H

#include <cctype>
#include <cstdio>
#include <ctime>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

// ------------------------------------------------------------
// 1. 字符串工具
// ------------------------------------------------------------

// 【解决】用户输入 "  admin  " 时登录失败的问题 —— 手滑多打的空格
// 不应算作账号的一部分。全部输入入口都过一遍 trim，比较才算公平。
// 实现要点：全空白字符串 find_first_not_of 返回 npos，必须单独判断，
// 否则 substr(npos, ...) 会抛 out_of_range。
inline std::string trim(const std::string& s) {
    const char* ws = " \t\r\n";
    std::string::size_type b = s.find_first_not_of(ws);
    if (b == std::string::npos) return "";
    std::string::size_type e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

// 【解决】输入小写 "c++" 查不到《C++ Primer 中文版》的问题。
// 原实现直接用 find 比较，区分大小写 —— 用户必须精确记住书名里的大小写。
// 现在把关键字和字段都转小写再比，输入 c++ / C++ / Cpp 都能命中。
//
// 【为什么不整串统一转小写】只处理 ASCII 字母，其余字节原样保留：
//   1) 中文在 UTF-8 里每字节都 > 127，直接传给 tolower 是未定义行为，
//      所以先转 unsigned char，并且只处理 c < 128 的字节 —— 中文不会被破坏。
//   2) 这样转出来的串只用于比较，不会回写到数据里。
inline std::string toLower(const std::string& s) {
    std::string r = s;
    for (std::string::size_type i = 0; i < r.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(r[i]);
        if (c < 128) r[i] = static_cast<char>(std::tolower(c));
    }
    return r;
}

// 【解决】把文件里的一行 "paper|9787...|C++ Primer|..." 变成 10 个字段。
// 用 stringstream + getline 而不是 strtok：前者不会修改原字符串，
// 也不会把连续分隔符（空字段）丢掉 —— 空字段对还原对象很重要。
// 末尾那个 if 解决 "a|b|" 这种以分隔符结尾的行：getline 会少返回一个
// 空字段，导致字段数比预期少 1，这里补回来。
inline std::vector<std::string> splitLine(const std::string& line, char delim = '|') {
    std::vector<std::string> result;
    if (line.empty()) return result;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, delim)) {
        result.push_back(item);
    }
    if (line.back() == delim) result.push_back("");
    return result;
}

// 【解决】判断"这一串是不是纯数字"，用于 ISBN 13 位校验。
// 必须先转 unsigned char：isdigit 对负值（中文的 char 为负）是未定义行为。
inline bool isAllDigits(const std::string& s) {
    if (s.empty()) return false;
    for (std::string::size_type i = 0; i < s.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    }
    return true;
}

// ------------------------------------------------------------
// 2. 数据合法性校验（实验一：对数据成员进行合法性验证）
// ------------------------------------------------------------

// 【解决】ISBN 乱填的问题。允许用户输入带 "-" 或空格的写法
// （978-7-111-00123-4 是人的习惯），先剔除分隔符再判长度：
//   10 位：前 9 位数字，末位数字或 X（ISBN-10 的校验位可以是 X）
//   13 位：全部数字
// 这里只校验"格式像不像"，不校验校验位算法 —— 对课程项目足够，
// 且不会因为示例数据随手编的号码而被拒。
inline bool isValidIsbn(const std::string& isbn) {
    std::string s;
    for (std::string::size_type i = 0; i < isbn.size(); ++i) {
        char c = isbn[i];
        if (c == '-' || c == ' ') continue;
        s.push_back(c);
    }
    if (s.size() == 10) {
        for (int i = 0; i < 9; ++i) {
            if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
        }
        char last = s[9];
        return std::isdigit(static_cast<unsigned char>(last)) != 0 || last == 'X' || last == 'x';
    }
    if (s.size() == 13) return isAllDigits(s);
    return false;
}

// 【解决】年份上限不能写死的问题。如果写死 2024，明年录入新书就被拒。
// 取系统当前年份，让校验规则自动跟着时间走。
inline int currentYear() {
    std::time_t now = std::time(0);
    std::tm* local = std::localtime(&now);
    return local != 0 ? (local->tm_year + 1900) : 2000;
}

// 【解决】"出版年份 9999" 或 "0" 这种明显错误的数据。
// 上界给当前年份 + 1：允许录入明年的新书预告。
inline bool isValidYear(int year) {
    return year >= 1900 && year <= currentYear() + 1;
}

// 【解决】数量类字段的取值范围校验。抽成一个函数，
// 页数(1~99999)、馆藏(1~999)、借阅上限(0~20) 都复用它，
// 改规则只改调用处，不用改八份 if。
inline bool isValidCount(int n, int lo, int hi) {
    return n >= lo && n <= hi;
}

// ------------------------------------------------------------
// 3. 日期工具：统一使用 "YYYY-MM-DD" 字符串
//    为什么不用 time_t 直接在对象里存：字符串能直接写进文本文件，
//    也能直接显示给用户；只在进行"相差几天"的计算时才转成时间。
// ------------------------------------------------------------

// 【解决】日期字符串转时间戳，同时拦住 2024-13-45 这类假日期。
// 两个关键细节：
//   1) 先做范围检查，再 mktime —— mktime 对 13 月会"顺延"成次年 1 月，
//      不检查就会把非法日期悄悄变成合法日期。
//   2) tm_hour 固定为 12（正午）而不是 0 —— 若取 0 点，遇到夏令时切换
//      的那一天，加减一天可能得到 23 或 25 小时，除以 86400 后天数算错。
//      取正午留出 12 小时余量，任何时区偏移都不会跨过一天。
inline bool toTimeT(const std::string& date, std::time_t& out) {
    int y = 0, m = 0, d = 0;
    if (std::sscanf(date.c_str(), "%d-%d-%d", &y, &m, &d) != 3) return false;
    if (y < 1900 || y > 2200) return false;
    if (m < 1 || m > 12)      return false;
    if (d < 1 || d > 31)      return false;

    std::tm t;
    t.tm_year  = y - 1900;
    t.tm_mon   = m - 1;
    t.tm_mday  = d;
    t.tm_hour  = 12;      // 取正午，避免时区 / 夏令时边界造成 ±1 天误差
    t.tm_min   = 0;
    t.tm_sec   = 0;
    t.tm_isdst = -1;
    out = std::mktime(&t);
    return out != static_cast<std::time_t>(-1);
}

// 只要判断真假时用这个，不必自己定义 time_t 变量
inline bool isValidDate(const std::string& date) {
    std::time_t t;
    return toTimeT(date, t);
}

// 【解决】"今天是几号"的问题 —— 借书要写借出日期，还书要写归还日期，
// 逾期要拿今天去比。取本地时间而非 UTC，否则东八区在下午 4 点后
// 会算成"明天"，导致借出日期提前一天。
inline std::string today() {
    std::time_t now = std::time(0);
    std::tm* local = std::localtime(&now);
    if (local == 0) return "1970-01-01";
    char buf[16];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d", local);
    return std::string(buf);
}

// 【解决】"应还日期 = 借出日期 + 借期天数"的计算。
// 失败时返回原日期而不是空串：宁可显示一个略错的日期，
// 也不要让界面出现空白，把错误暴露在可读的位置。
inline std::string addDays(const std::string& date, int days) {
    std::time_t t;
    if (!toTimeT(date, t)) return date;
    t += static_cast<std::time_t>(days) * 24 * 60 * 60;
    std::tm* local = std::localtime(&t);
    if (local == 0) return date;
    char buf[16];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d", local);
    return std::string(buf);
}

// 【解决】"逾期了几天"的计算。参数顺序是 (from → to)，结果为正表示
// to 在 from 之后。取整用 +0.5 / -0.5 而不是直接截断：
// 因为两个时刻都取正午，理论上差值正好是整数天，但浮点误差可能
// 得到 29.9999，直接 (int) 会变成 29 天 —— 少算一天罚金。
inline int daysBetween(const std::string& from, const std::string& to) {
    std::time_t a = 0, b = 0;
    if (!toTimeT(from, a) || !toTimeT(to, b)) return 0;
    double diff = std::difftime(b, a) / 86400.0;
    return static_cast<int>(diff >= 0 ? diff + 0.5 : diff - 0.5);
}

// ------------------------------------------------------------
// 4. 模板工具函数（实验五：模板 + vector）
//
//   【解决】"查找"和"筛选"这两件事在每个容器上都要写一遍的问题：
//   Library 里要按 ISBN 找书、按账号找人、按关键字筛书、按类型筛书……
//   如果每处都写一个 for 循环，代码会重复四遍，且改逻辑要改四处。
//   这里用函数模板把"怎么遍历"写一次，"判断条件"作为参数传入。
//   类型参数 T 可以是 Book、Person 或任何类型，编译器按需生成实例。
// ------------------------------------------------------------

// 找到第一个满足 pred 的元素，返回其裸指针；找不到返回 0。
// 返回裸指针而不返回 unique_ptr 引用：调用方只是"借用"来看/改，
// 不接管所有权，所有权仍在容器里。
template <typename T, typename Pred>
T* findFirstPtr(const std::vector<std::unique_ptr<T> >& items, Pred pred) {
    for (std::string::size_type i = 0; i < items.size(); ++i) {
        T* p = items[i].get();
        if (p != 0 && pred(*p)) return p;
    }
    return 0;
}

// 收集所有满足 pred 的元素，返回裸指针数组（同样不接管所有权）。
// 用于"关键字查询"和"按类型查询"——结果是原容器的视图，
// 排序这个数组不会影响 books_ 里的实际顺序。
template <typename T, typename Pred>
std::vector<T*> filterPtrs(const std::vector<std::unique_ptr<T> >& items, Pred pred) {
    std::vector<T*> out;
    for (std::string::size_type i = 0; i < items.size(); ++i) {
        T* p = items[i].get();
        if (p != 0 && pred(*p)) out.push_back(p);
    }
    return out;
}

#endif // UTIL_H
