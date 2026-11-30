// ============================================================
// Person.cpp : 借阅人基类实现 + 工厂方法
//
// 【本文件解决的问题】
//   1. 账号密码乱设：validate() 强制"账号 3~20 位字母数字下划线、
//      密码不少于 6 位"，构造时检查一次、修改时再检查一次。
//   2. 一行文本怎么变回正确的用户类型：create() 按角色名 new 对应子类，
//      parse() 解析字段并调用它 —— 注册和读文件共用同一段创建逻辑，
//      不会出现"注册时允许的格式，读文件时却不兼容"。
//   3. 学号/工号标签不统一：getIdLabel() 由各子类给出，显示时调用它。
// ============================================================
#include "Person.h"
#include "Admin.h"
#include "Reader.h"
#include "Student.h"
#include "Teacher.h"
#include "Util.h"

#include <vector>

// ---------------- 构造函数 ----------------
// 默认构造：id_/dept_ 置空、上限置 0，避免未初始化
Person::Person()
    : id_(""), dept_(""), maxBorrow_(0) {}

// 重载构造：先 trim 再校验。若直接校验未 trim 的字符串，
// "  admin  "（长度 9）能通过校验，但存入后带空格，
// 下次登录用户输入 "admin" 就匹配不上。
Person::Person(const std::string& username,
               const std::string& password,
               const std::string& name,
               const std::string& id,
               const std::string& dept,
               int maxBorrow)
    : username_(trim(username)),
      password_(trim(password)),
      name_(trim(name)),
      id_(trim(id)),
      dept_(trim(dept)),
      maxBorrow_(maxBorrow) {
    validate();
}

// ---------------- 合法性校验（实验一要求）----------------
// 【解决】空姓名、超长院系、借阅上限 999 这些脏数据。
// 一旦不合法立刻抛异常，对象根本构造不出来，系统里不存在半合法用户。
void Person::validate() const {
    if (!isValidUsername(username_))
        throw std::invalid_argument("账号不合法（3~20 位，只能是字母、数字或下划线）");
    if (!isValidPassword(password_))
        throw std::invalid_argument("密码不合法（不能少于 6 位）");
    if (name_.empty() || name_.size() > 20)
        throw std::invalid_argument("姓名不合法（1~20 个字符）");
    if (id_.empty() || id_.size() > 20)
        throw std::invalid_argument("学号 / 工号不合法（1~20 个字符）");
    if (dept_.empty() || dept_.size() > 30)
        throw std::invalid_argument("院系 / 部门不合法（1~30 个字符）");
    if (!isValidCount(maxBorrow_, 0, 20))
        throw std::invalid_argument("最大借阅数量不合法（应在 0 ~ 20 之间）");
}

// 【解决】账号里出现中文、空格、特殊符号导致登录时无法输入的问题。
// 只放行字母、数字、下划线，改用 isalnum 前必须转 unsigned char。
bool Person::isValidUsername(const std::string& username) {
    if (username.size() < 3 || username.size() > 20) return false;
    for (std::string::size_type i = 0; i < username.size(); ++i) {
        char c = username[i];
        bool ok = std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_';
        if (!ok) return false;
    }
    return true;
}

// 【解决】"密码设成 1 位"的问题。只校验长度，不强制字符类型 ——
// 课程项目里 123456 是默认密码，若强制含大小写会让示例账号不合法。
bool Person::isValidPassword(const std::string& password) {
    return password.size() >= 6 && password.size() <= 20;
}

// ---------------- 修改数据成员（带校验）----------------
// 与构造函数同样的规则，保证"构造时合法的数据，修改后也合法"
void Person::setName(const std::string& name) {
    if (trim(name).empty() || trim(name).size() > 20)
        throw std::invalid_argument("姓名不合法（1~20 个字符）");
    name_ = trim(name);
}

void Person::setPassword(const std::string& pwd) {
    if (!isValidPassword(pwd))
        throw std::invalid_argument("密码不合法（不能少于 6 位）");
    password_ = pwd;
}

void Person::setId(const std::string& id) {
    if (trim(id).empty() || trim(id).size() > 20)
        throw std::invalid_argument("学号 / 工号不合法");
    id_ = trim(id);
}

void Person::setDept(const std::string& dept) {
    if (trim(dept).empty() || trim(dept).size() > 30)
        throw std::invalid_argument("院系 / 部门不合法");
    dept_ = trim(dept);
}

void Person::setMaxBorrow(int maxBorrow) {
    if (!isValidCount(maxBorrow, 0, 20))
        throw std::invalid_argument("最大借阅数量不合法（应在 0 ~ 20 之间）");
    maxBorrow_ = maxBorrow;
}

// ---------------- 显示 ----------------
// 公共字段在这里打印；getIdLabel() 是虚函数，所以学生显示"学号"、
// 教师和管理员显示"工号"，不用在显示函数里写分支
void Person::display(std::ostream& os) const {
    os << "[" << getRole() << "]"
       << " 账号:" << username_
       << " 姓名:" << name_
       << " " << getIdLabel() << ":" << id_
       << " 院系:" << dept_
       << " 借阅上限:" << maxBorrow_ << "本";
}

// 公共字段的存盘片段，各子类的 serialize() 在前面加上自己的角色名：
//   username|password|name|id|dept|maxBorrow
// 注意：密码是明文保存（课程项目常见做法，真实系统应加盐哈希）
std::string Person::serializeBase() const {
    std::ostringstream oss;
    oss << username_ << '|' << password_ << '|' << name_ << '|'
        << id_ << '|' << dept_ << '|' << maxBorrow_;
    return oss.str();
}

// 【工厂 1：解析一行文本】
// 行格式：role|username|password|name|id|dept|maxBorrow|extra
// 两个细节：
//   1) extra 可能不存在（管理员没有第 8 字段），缺省为空串
//   2) setExtraInfo 是虚函数，学生存专业、教师存职称，这里统一调用，
//      不需要知道第 8 个字段的含义
std::unique_ptr<Person> Person::parse(const std::string& line) {
    std::vector<std::string> f = splitLine(line);
    if (f.size() < 7) return 0;

    std::string extra = (f.size() >= 8) ? f[7] : "";
    try {
        int maxBorrow = std::stoi(f[6]);
        std::unique_ptr<Person> p = create(f[0], f[1], f[2], f[3], f[4], f[5], maxBorrow);
        if (p) p->setExtraInfo(extra);
        return p;
    } catch (const std::exception&) {
        return 0;    // 校验失败或数字解析失败：交给调用方记为坏行
    }
}

// 【工厂 2：按角色创建对象】
// 为什么两处共用一段代码：
//   "读文件还原"和"注册新用户"本质上都是"给定字段，造一个用户"。
//   如果各写一份，就会出现"注册时允许管理员上限 0、读文件时却给了 5"
//   这类不一致的 bug。集中在这里，规则只有一份。
// 同时它解决了"基类不知道有哪些派生类"的问题：
//   Library 只调用 Person::create(role, ...)，new 哪个子类由这里决定。
std::unique_ptr<Person> Person::create(const std::string& role,
                                       const std::string& username,
                                       const std::string& password,
                                       const std::string& name,
                                       const std::string& id,
                                       const std::string& dept,
                                       int maxBorrow) {
    if (role == "student") {
        if (maxBorrow < 0) maxBorrow = 5;      // 未指定则用学生默认值
        return std::unique_ptr<Person>(new Student(username, password, name, id, dept, maxBorrow));
    }
    if (role == "teacher") {
        if (maxBorrow < 0) maxBorrow = 10;
        return std::unique_ptr<Person>(new Teacher(username, password, name, id, dept, maxBorrow));
    }
    if (role == "reader") {
        if (maxBorrow < 0) maxBorrow = 3;
        return std::unique_ptr<Person>(new Reader(username, password, name, id, dept, maxBorrow));
    }
    if (role == "admin") {
        if (maxBorrow < 0) maxBorrow = 0;
        return std::unique_ptr<Person>(new Admin(username, password, name, id, dept, maxBorrow));
    }
    return 0;    // 未知角色（旧文件或手工改坏）：调用方记为坏行跳过
}
