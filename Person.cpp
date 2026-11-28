// ============================================================
// Person.cpp : 借阅人基类实现 + 工厂方法
// ============================================================
#include "Person.h"
#include "Admin.h"
#include "Reader.h"
#include "Student.h"
#include "Teacher.h"
#include "Util.h"

#include <vector>

// ---------------- 构造函数 ----------------
Person::Person()
    : id_(""), dept_(""), maxBorrow_(0) {}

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

// ---------------- 合法性校验（实验一）----------------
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

bool Person::isValidUsername(const std::string& username) {
    if (username.size() < 3 || username.size() > 20) return false;
    for (std::string::size_type i = 0; i < username.size(); ++i) {
        char c = username[i];
        bool ok = std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_';
        if (!ok) return false;
    }
    return true;
}

bool Person::isValidPassword(const std::string& password) {
    return password.size() >= 6 && password.size() <= 20;
}

// ---------------- 修改数据成员（带校验）----------------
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
void Person::display(std::ostream& os) const {
    os << "[" << getRole() << "]"
       << " 账号:" << username_
       << " 姓名:" << name_
       << " " << getIdLabel() << ":" << id_
       << " 院系:" << dept_
       << " 借阅上限:" << maxBorrow_ << "本";
}

// username|password|name|id|dept|maxBorrow
std::string Person::serializeBase() const {
    std::ostringstream oss;
    oss << username_ << '|' << password_ << '|' << name_ << '|'
        << id_ << '|' << dept_ << '|' << maxBorrow_;
    return oss.str();
}

// 行格式：role|username|password|name|id|dept|maxBorrow|extra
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
        return 0;
    }
}

// 工厂方法：根据角色创建具体的派生类对象
// （解析文件与"注册 / 添加用户"两处复用同一段创建逻辑）
std::unique_ptr<Person> Person::create(const std::string& role,
                                       const std::string& username,
                                       const std::string& password,
                                       const std::string& name,
                                       const std::string& id,
                                       const std::string& dept,
                                       int maxBorrow) {
    if (role == "student") {
        if (maxBorrow < 0) maxBorrow = 5;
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
    return 0;
}
