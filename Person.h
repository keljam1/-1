// ============================================================
// Person.h : 借阅人抽象基类
//   * 抽象类：printMenu / getRole / serialize 等纯虚函数统一接口
//   * 实验一：默认构造函数 + 重载构造函数 + 数据成员合法性校验
//   * 实验三：派生 Reader（普通读者）→ Student（学生）/ Teacher（教师）；
//             以及 Admin（管理员）
//   * 实验四：虚析构函数 + 虚函数多态（通过基类指针统一管理不同角色）
//   学生基本信息：学号、姓名、院系、最大借阅图书数量
//   教师基本信息：工号、姓名、院系、最大借阅图书数量
// ============================================================
#ifndef PERSON_H
#define PERSON_H

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

class Reader;   // 前置声明

class Person {
public:
    // ---- 默认构造函数 ----
    Person();
    // ---- 重载构造函数 ----
    Person(const std::string& username,
           const std::string& password,
           const std::string& name,
           const std::string& id,
           const std::string& dept,
           int maxBorrow);

    // 基类析构函数必须为 virtual
    virtual ~Person() {}

    // ---------------- 纯虚函数：统一接口 ----------------
    virtual std::string getRole() const = 0;              // 角色名
    virtual bool        canManageBooks() const = 0;       // 是否具备管理权限
    virtual void        printMenu() const = 0;            // 打印本人菜单
    virtual std::string serialize() const = 0;            // 序列化为一行文本
    virtual Person*     clone() const = 0;                // 多态深拷贝

    // ---------------- 虚函数 ----------------
    virtual void display(std::ostream& os) const;         // 显示基本信息
    virtual int  getMaxBorrow() const { return maxBorrow_; }
    virtual const char* getIdLabel() const { return "编号"; }   // 学号 / 工号 的显示名称

    // 返回可借阅视角的自身（Reader 重写，管理员返回 0）：
    // 让「借书」这一依赖关系的实现落在 Reader 类里，而不是 Library 里
    virtual Reader* asReader() { return 0; }

    // 各角色特有的附加信息（学生专业 / 教师职称），默认忽略
    virtual void setExtraInfo(const std::string& extra) { (void)extra; }

    // ---------------- 访问 / 修改 ----------------
    const std::string& getUsername() const { return username_; }
    const std::string& getPassword() const { return password_; }
    const std::string& getName()     const { return name_; }
    const std::string& getId()       const { return id_; }      // 学号 / 工号
    const std::string& getDept()     const { return dept_; }    // 院系

    bool checkPassword(const std::string& pwd) const { return password_ == pwd; }

    // 以下修改函数内部做合法性校验（实验一：对数据成员进行合法性验证）
    void setName(const std::string& name);
    void setPassword(const std::string& pwd);
    void setId(const std::string& id);
    void setDept(const std::string& dept);
    void setMaxBorrow(int maxBorrow);

    // ---------------- 静态工具 ----------------
    static bool isValidUsername(const std::string& username);
    static bool isValidPassword(const std::string& password);
    static std::unique_ptr<Person> parse(const std::string& line);   // 工厂：由一行文本创建对象
    static std::unique_ptr<Person> create(const std::string& role,
                                          const std::string& username,
                                          const std::string& password,
                                          const std::string& name,
                                          const std::string& id,
                                          const std::string& dept,
                                          int maxBorrow);            // 工厂：按角色创建对象

protected:
    void validate() const;                       // 数据成员合法性校验
    std::string serializeBase() const;           // role 之后的公共字段

    std::string username_;    // 登录账号
    std::string password_;    // 登录密码
    std::string name_;        // 姓名
    std::string id_;          // 学号 / 工号
    std::string dept_;        // 院系 / 部门
    int         maxBorrow_;   // 最大借阅数量
};

#endif // PERSON_H
