/* ============================================================================
 * 文件：Util.h          通用工具层（不属于任何类，全项目共用）
 * 提供：控制台编码 / 字符串处理 / 数据校验 / 日期计算 / 查找模板 / 键盘输入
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

/* ---------- 1. 控制台编码 ----------
 * 源码是 UTF-8，Windows 终端默认 GBK，直接输出中文会乱码。
 * 用 RAII：构造时切到 UTF-8，析构时还原，避免影响其它程序。
 */
class ConsoleUtf8 {
public:
    ConsoleUtf8() : oldOut_(0), oldIn_(0) {
#ifdef _WIN32
        oldOut_ = GetConsoleOutputCP();      // 先记下原来的输出编码
        oldIn_  = GetConsoleCP();            // 先记下原来的输入编码
        SetConsoleOutputCP(CP_UTF8);         // 切换为 UTF-8
        SetConsoleCP(CP_UTF8);
#endif
    }
    ~ConsoleUtf8() {
#ifdef _WIN32
        if (oldOut_) SetConsoleOutputCP(oldOut_);   // 退出时还原原来的编码
        if (oldIn_)  SetConsoleCP(oldIn_);
#endif
    }
private:
    unsigned int oldOut_, oldIn_;            // 保存原编码，供析构时还原
};

/* ---------- 2. 字符串工具 ---------- */
// 去掉字符串首尾的空白字符（空格、制表符、回车、换行）
inline std::string trim(const std::string& s) {
    std::string::size_type b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";   // 全是空白 → 返回空串
    std::string::size_type e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);           // 截取中间有效部分
}

// 按分隔符把一行文本切成字段。txt 用 '|' 分隔，反序列化时靠它拆行
inline std::vector<std::string> split(const std::string& line, char sep = '|') {
    std::vector<std::string> out;
    std::string cur;
    for (std::string::size_type i = 0; i < line.size(); ++i) {
        if (line[i] == sep) { out.push_back(cur); cur.clear(); }  // 遇到分隔符：存下当前字段
        else cur += line[i];                                     // 否则继续拼接
    }
    out.push_back(cur);                      // 收尾：最后一个字段后面没有分隔符
    return out;
}

// 只把 ASCII 大写字母转小写，用于忽略大小写的查询。
// 中文的 UTF-8 字节都 >= 128，交给 tolower 是未定义行为，必须挡住
inline std::string toLower(const std::string& s) {
    std::string r = s;
    for (std::string::size_type i = 0; i < r.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(r[i]);
        if (c < 128) r[i] = static_cast<char>(std::tolower(c));
    }
    return r;
}

/* ---------- 3. 数据校验 ----------
 * 添加图书 / 注册用户 / 从文件还原时，都先过这一层，拦住非法数据。
 */
inline bool isDigits(const std::string& s) {
    if (s.empty()) return false;             // 空串不是数字
    for (std::string::size_type i = 0; i < s.size(); ++i)
        if (s[i] < '0' || s[i] > '9') return false;   // 逐个字符检查
    return true;
}

// ISBN：允许中间带连字符，去掉连字符后必须是 10 位或 13 位数字
inline bool isValidIsbn(const std::string& raw) {
    std::string s;
    for (std::string::size_type i = 0; i < raw.size(); ++i)
        if (raw[i] != '-') s += raw[i];      // 过滤掉连字符
    return (s.size() == 10 || s.size() == 13) && isDigits(s);
}

inline bool isValidYear(int y) { return y >= 1450 && y <= 2100; }  // 出版年份合理范围

// 教师账号：必须是 T + 4 位数字，逐个字符遍历检查，范围即 T0000-T9999
inline bool isValidTeacherAccount(const std::string& s) {
    if (s.size() != 5 || s[0] != 'T') return false;
    for (std::string::size_type i = 1; i < s.size(); ++i)
        if (s[i] < '0' || s[i] > '9') return false;   // 发现非数字立即否决
    return true;
}

// 学生账号：必须是 512025 + 4 位数字，范围即 5120250000-5120259999
inline bool isValidStudentAccount(const std::string& s) {
    if (s.size() != 10) return false;
    const char* prefix = "512025";
    for (std::string::size_type i = 0; i < 6; ++i)
        if (s[i] != prefix[i]) return false;           // 前缀必须完全一致
    for (std::string::size_type i = 6; i < s.size(); ++i)
        if (s[i] < '0' || s[i] > '9') return false;     // 后 4 位逐个检查
    return true;
}

/* ---------- 4. 日期计算 ----------
 * 借期（30/15/7 天）、应还日期、逾期天数都靠这组函数。
 */
inline std::time_t dateToTime(const std::string& d) {
    if (d.size() < 10) return static_cast<std::time_t>(0);   // "YYYY-MM-DD" 至少 10 字符
    std::tm t = {};
    t.tm_year = std::atoi(d.substr(0, 4).c_str()) - 1900;    // tm_year 从 1900 起算
    t.tm_mon  = std::atoi(d.substr(5, 2).c_str()) - 1;       // tm_mon 从 0 起算
    t.tm_mday = std::atoi(d.substr(8, 2).c_str());
    t.tm_isdst = -1;                                        // 让系统自动判断夏令时
    return std::mktime(&t);
}

inline std::string timeToDate(std::time_t t) {
    std::tm* p = std::localtime(&t);
    if (!p) return "";
    char buf[16];
    if (std::strftime(buf, sizeof(buf), "%Y-%m-%d", p) == 0) return "";
    return std::string(buf);                                // 统一输出 "YYYY-MM-DD"
}

inline std::string today() { return timeToDate(std::time(0)); }  // 取当前日期

inline std::string addDays(const std::string& d, int n) {
    return timeToDate(dateToTime(d) + static_cast<std::time_t>(n) * 86400);  // 一天 86400 秒
}

// b - a，单位：天（逾期天数就是 应还日 到 结算日 的差）
inline int daysBetween(const std::string& a, const std::string& b) {
    return static_cast<int>(std::difftime(dateToTime(b), dateToTime(a)) / 86400);
}

/* ---------- 5. 函数模板 ----------
 * 专门配合 vector<unique_ptr<T>>：返回裸指针，只借用、不接管所有权。
 * 模板必须写在 .h：编译器要在「实例化点」看到完整定义才能生成对应类型的版本，
 * 把实现藏进 .cpp 会导致链接时报 undefined reference。
 */
template <typename T, typename Pred>
T* findPtr(const std::vector<std::unique_ptr<T> >& c, Pred pred) {
    for (typename std::vector<std::unique_ptr<T> >::const_iterator it = c.begin();
         it != c.end(); ++it)
        if (pred(**it)) return it->get();   // 条件成立就返回第一个匹配的裸指针
    return 0;                               // 没找到返回空指针
}

template <typename T, typename Pred>
std::vector<T*> filterPtrs(const std::vector<std::unique_ptr<T> >& c, Pred pred) {
    std::vector<T*> out;
    for (typename std::vector<std::unique_ptr<T> >::const_iterator it = c.begin();
         it != c.end(); ++it)
        if (pred(**it)) out.push_back(it->get());   // 收集所有满足条件的指针
    return out;
}

/* ---------- 6. 键盘输入 ----------
 * 全程序唯一的输入口：所有菜单输入都经过 readLine。
 * 好处是校验、过滤、防死循环只在一处维护。
 */
// EOF 标志：用户按 Ctrl+Z（或重定向输入耗尽）时置位，菜单循环据此干净退出
inline bool& inputEof() { static bool e = false; return e; }

inline std::string readLine(const std::string& prompt) {
    std::cout << prompt;                     // 先打印提示语
    std::string s;
    if (!std::getline(std::cin, s)) { inputEof() = true; return ""; }  // 读不到就标记 EOF，不死循环
    std::string r;
    for (std::string::size_type i = 0; i < s.size(); ++i)
        if (s[i] != '|') r += s[i];          // 过滤 '|'：它是文件字段分隔符，不能让用户输进来
    return trim(r);                          // 顺手去掉首尾空白
}

inline int readInt(const std::string& prompt) {
    std::string s = readLine(prompt);
    if (s.empty()) return -1;                // 直接回车 = 取消
    try {
        std::size_t pos = 0;
        int v = std::stoi(s, &pos);
        if (pos != s.size()) {               // "12abc" 不再被静默截成 12
            std::cout << ">> 「" << s << "」不是编号，请输入菜单左边的数字。\n";
            return -1;
        }
        return v;
    } catch (const std::exception&) {
        std::cout << ">> 「" << s << "」不是编号，请输入菜单左边的数字（0 返回/取消）。\n";
        return -1;                           // 非法输入统一当取消，绝不崩溃
    }
}

inline double readDouble(const std::string& prompt) {
    std::string s = readLine(prompt);
    if (s.empty()) return -1.0;
    try {
        std::size_t pos = 0;
        double v = std::stod(s, &pos);
        if (pos != s.size()) return -1.0;    // 有残留字符视为非法
        return v;
    } catch (const std::exception&) { return -1.0; }
}

#endif
