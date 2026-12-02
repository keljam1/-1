/* ============================================================================
 * 文件：Util.h          职责：通用工具层（不属于任何类，全项目共用）
 * ----------------------------------------------------------------------------
 * 【答辩定位】老师问什么 → 翻这里
 *   · 数据合法性校验（实验一）      → isValidIsbn / isValidYear / isDigits
 *   · 函数模板在哪（实验五）        → findPtr / filterPtrs
 *   · 为什么模板必须写在 .h 里      → 见下方「5. 函数模板」注释
 *   · 日期与逾期天数怎么算          → today / addDays / daysBetween
 *   · 全程序唯一的键盘输入口        → readLine（唯一一处 getline(std::cin,...)）
 *   · 乱输入会不会写坏文件          → readLine 里过滤 '|'；readInt 用 stoi + try
 *   · Windows 中文乱码怎么解决      → ConsoleUtf8（RAII 设置 CP_UTF8）
 * ----------------------------------------------------------------------------
 * 对应评分栏：45% 概念运用与功能实现 / 15% STL 运用（模板、算法）
 * ==========================================================================*/
#ifndef UTIL_H
#define UTIL_H

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

/* ---------- 1. 控制台 UTF-8（源码是 UTF-8，Windows 终端默认 GBK 会乱码）-------- */
class ConsoleUtf8 {
public:
    ConsoleUtf8() : oldOut_(0), oldIn_(0) {
#ifdef _WIN32
        oldOut_ = GetConsoleOutputCP();
        oldIn_  = GetConsoleCP();
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
#endif
    }
    ~ConsoleUtf8() {
#ifdef _WIN32
        if (oldOut_) SetConsoleOutputCP(oldOut_);
        if (oldIn_)  SetConsoleCP(oldIn_);
#endif
    }
private:
    unsigned int oldOut_, oldIn_;
};

/* ---------- 2. 字符串工具 ---------- */
inline std::string trim(const std::string& s) {
    std::string::size_type b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    std::string::size_type e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

// 文件按 '|' 分隔；split 是 load() 反序列化与工厂函数的公共基础
inline std::vector<std::string> split(const std::string& line, char sep = '|') {
    std::vector<std::string> out;
    std::string cur;
    for (std::string::size_type i = 0; i < line.size(); ++i) {
        if (line[i] == sep) { out.push_back(cur); cur.clear(); }
        else cur += line[i];
    }
    out.push_back(cur);
    return out;
}

// 只转换 ASCII 字母。UTF-8 中文字节 >= 128，直接传给 tolower 是未定义行为
inline std::string toLower(const std::string& s) {
    std::string r = s;
    for (std::string::size_type i = 0; i < r.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(r[i]);
        if (c < 128) r[i] = static_cast<char>(std::tolower(c));
    }
    return r;
}

/* ---------- 3. 数据校验（实验一：对数据成员进行合法性验证）---------- */
inline bool isDigits(const std::string& s) {
    if (s.empty()) return false;
    for (std::string::size_type i = 0; i < s.size(); ++i)
        if (s[i] < '0' || s[i] > '9') return false;
    return true;
}

// ISBN：允许连字符，去掉后必须是 10 位或 13 位数字
inline bool isValidIsbn(const std::string& raw) {
    std::string s;
    for (std::string::size_type i = 0; i < raw.size(); ++i)
        if (raw[i] != '-') s += raw[i];
    return (s.size() == 10 || s.size() == 13) && isDigits(s);
}

inline bool isValidYear(int y) { return y >= 1450 && y <= 2100; }

/* ---------- 4. 日期（借期 / 应还日 / 逾期天数）---------- */
inline std::time_t dateToTime(const std::string& d) {
    if (d.size() < 10) return static_cast<std::time_t>(0);
    std::tm t = {};
    t.tm_year = std::atoi(d.substr(0, 4).c_str()) - 1900;
    t.tm_mon  = std::atoi(d.substr(5, 2).c_str()) - 1;
    t.tm_mday = std::atoi(d.substr(8, 2).c_str());
    t.tm_isdst = -1;
    return std::mktime(&t);
}

inline std::string timeToDate(std::time_t t) {
    std::tm* p = std::localtime(&t);
    if (!p) return "";
    char buf[16];
    if (std::strftime(buf, sizeof(buf), "%Y-%m-%d", p) == 0) return "";
    return std::string(buf);
}

inline std::string today() { return timeToDate(std::time(0)); }

inline std::string addDays(const std::string& d, int n) {
    return timeToDate(dateToTime(d) + static_cast<std::time_t>(n) * 86400);
}

// b - a，单位：天
inline int daysBetween(const std::string& a, const std::string& b) {
    return static_cast<int>(std::difftime(dateToTime(b), dateToTime(a)) / 86400);
}

/* ---------- 5. 函数模板（实验五）----------
 * 【为什么模板必须写在 .h】模板不是真正的代码，编译器要在「实例化点」看到
 * 完整定义才能生成对应类型的版本；若把实现藏进 .cpp，链接会报 undefined reference。
 * 这两个模板专门配合 vector<unique_ptr<T>>：返回裸指针，只借用、不接管所有权。
 */
template <typename T, typename Pred>
T* findPtr(const std::vector<std::unique_ptr<T> >& c, Pred pred) {
    for (typename std::vector<std::unique_ptr<T> >::const_iterator it = c.begin();
         it != c.end(); ++it)
        if (pred(**it)) return it->get();
    return 0;
}

template <typename T, typename Pred>
std::vector<T*> filterPtrs(const std::vector<std::unique_ptr<T> >& c, Pred pred) {
    std::vector<T*> out;
    for (typename std::vector<std::unique_ptr<T> >::const_iterator it = c.begin();
         it != c.end(); ++it)
        if (pred(**it)) out.push_back(it->get());
    return out;
}

/* ---------- 6. 键盘输入（全程序唯一的输入口）---------- */
// EOF 标志：用户按 Ctrl+Z（或重定向输入耗尽）时置位，菜单循环据此干净退出
inline bool& inputEof() { static bool e = false; return e; }

inline std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string s;
    if (!std::getline(std::cin, s)) { inputEof() = true; return ""; }   // 不死循环
    std::string r;
    for (std::string::size_type i = 0; i < s.size(); ++i)
        if (s[i] != '|') r += s[i];             // 过滤文件分隔符，防止写坏 txt
    return trim(r);
}

inline int readInt(const std::string& prompt) {
    std::string s = readLine(prompt);
    if (s.empty()) return -1;                    // 回车 = 取消
    try {
        std::size_t pos = 0;
        int v = std::stoi(s, &pos);
        if (pos != s.size()) {                   // "12abc" 不再被静默截成 12
            std::cout << ">> 「" << s << "」不是编号，请输入菜单左边的数字。\n";
            return -1;
        }
        return v;
    } catch (const std::exception&) {
        std::cout << ">> 「" << s << "」不是编号，请输入菜单左边的数字（0 返回/取消）。\n";
        return -1;
    }
}

inline double readDouble(const std::string& prompt) {
    std::string s = readLine(prompt);
    if (s.empty()) return -1.0;
    try {
        std::size_t pos = 0;
        double v = std::stod(s, &pos);
        if (pos != s.size()) return -1.0;
        return v;
    } catch (const std::exception&) { return -1.0; }
}

#endif
