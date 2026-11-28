// ============================================================
// Util.h : 通用小工具（header-only，全部为 inline / template）
//   1) 字符串处理：trim / splitLine / 全数字判断
//   2) 数据合法性校验：ISBN、年份、数量、日期（实验一：对数据成员进行合法性验证）
//   3) 日期计算：today / addDays / daysBetween（用于逾期判断与罚款）
//   4) 模板工具函数：在 vector<unique_ptr<T>> 中查找 / 筛选
//      （实验五：模板和 vector 容器的使用）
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

// 去掉字符串首尾空白
inline std::string trim(const std::string& s) {
    const char* ws = " \t\r\n";
    std::string::size_type b = s.find_first_not_of(ws);
    if (b == std::string::npos) return "";
    std::string::size_type e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

// 按分隔符切分字符串（默认 '|'）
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

// 是否全部由数字组成
inline bool isAllDigits(const std::string& s) {
    if (s.empty()) return false;
    for (std::string::size_type i = 0; i < s.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    }
    return true;
}

// ------------------------------------------------------------
// 2. 数据合法性校验
// ------------------------------------------------------------

// ISBN 合法性：允许 '-' 与空格作为分隔，校验 10 位或 13 位数字结构
//   10 位：前 9 位为数字，末位为数字或 X
//   13 位：全部为数字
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

// 当前年份
inline int currentYear() {
    std::time_t now = std::time(0);
    std::tm* local = std::localtime(&now);
    return local != 0 ? (local->tm_year + 1900) : 2000;
}

// 出版年份合法性：1900 ~ 当前年份 + 1
inline bool isValidYear(int year) {
    return year >= 1900 && year <= currentYear() + 1;
}

// 整数范围校验（数量、页数、借阅上限等）
inline bool isValidCount(int n, int lo, int hi) {
    return n >= lo && n <= hi;
}

// ------------------------------------------------------------
// 3. 日期工具：统一使用 "YYYY-MM-DD"
// ------------------------------------------------------------

// "YYYY-MM-DD" -> time_t；同时校验年、月、日的取值范围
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

inline bool isValidDate(const std::string& date) {
    std::time_t t;
    return toTimeT(date, t);
}

// 今天的日期字符串
inline std::string today() {
    std::time_t now = std::time(0);
    std::tm* local = std::localtime(&now);
    if (local == 0) return "1970-01-01";
    char buf[16];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d", local);
    return std::string(buf);
}

// 日期加减若干天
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

// 两个日期相差的天数（to - from，同一天为 0，to 早于 from 时为负）
inline int daysBetween(const std::string& from, const std::string& to) {
    std::time_t a = 0, b = 0;
    if (!toTimeT(from, a) || !toTimeT(to, b)) return 0;
    double diff = std::difftime(b, a) / 86400.0;
    return static_cast<int>(diff >= 0 ? diff + 0.5 : diff - 0.5);
}

// ------------------------------------------------------------
// 4. 模板工具函数（实验五：模板 + vector）
//    在 vector<unique_ptr<T>> 中按条件查找 / 筛选，
//    类型参数 T 可以是 Book、Person 等任意类型，函数体只写一遍
// ------------------------------------------------------------

// 查找第一个满足条件 pred 的元素，返回其裸指针（不存在返回 0）
template <typename T, typename Pred>
T* findFirstPtr(const std::vector<std::unique_ptr<T> >& items, Pred pred) {
    for (std::string::size_type i = 0; i < items.size(); ++i) {
        T* p = items[i].get();
        if (p != 0 && pred(*p)) return p;
    }
    return 0;
}

// 收集所有满足条件 pred 的元素，返回裸指针数组（不接管所有权）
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
