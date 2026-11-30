// ============================================================
// Person.h : 借阅人抽象基类
//
// 【本类解决的问题】
//   1. "四种身份怎么统一管理"：学生、教师、普通读者、管理员的字段和
//      权限都不同。抽出公共部分（账号/密码/姓名/学号工号/院系/上限）
//      后，一个 vector<unique_ptr<Person>> 就能装下全部用户，
//      登录、查找、列用户都只写一遍。
//   2. "权限判断散落各处"：canManageBooks() 纯虚函数，管理员 true、
//      读者 false，登录后进哪个菜单由对象自己决定。
//   3. "登录后显示不同菜单"：printMenu() 纯虚函数，同一句调用两种结果。
//   4. "学号/工号怎么统一"：Student 叫"学号"、Teacher/Admin 叫"工号"，
//      字段都是 id_，显示标签由虚函数 getIdLabel() 给出。
//   5. "基类指针怎么变回 Reader"：asReader() 虚函数，Reader 返回 this、
//      Admin 返回 0。这样 Library 想借书时只需问一句"你是读者吗"，
//      不用写 dynamic_cast 到处试（详见 asReader 的注释）。
//   6. "改密码不校验（123 也能设）"：setPassword 校验长度，
//      构造时 validate() 也检查一遍（实验一要求）。
//
//   指导书实验三要求用户信息包含：学号、姓名、院系、最大借阅数量，
//   并做继承派生 —— 学生/教师/管理员三种身份由本类统一抽象。
// ============================================================
#ifndef PERSON_H
#define PERSON_H

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

class Reader;   // 前置声明：asReader() 只需返回指针，无需完整定义

class Person {
public:
    // ---- 默认构造函数（实验一要求）----
    Person();
    // ---- 重载构造函数（实验一要求）----
    Person(const std::string& username,
           const std::string& password,
           const std::string& name,
           const std::string& id,
           const std::string& dept,
           int maxBorrow);

    // 【关键】虚析构：users_ 里存的是 unique_ptr<Person>，实际指向
    // Student/Teacher/Admin。析构不是虚函数时，delete 基类指针只会
    // 调用 Person 的析构，派生类新增的 string（专业/职称）不会被释放。
    virtual ~Person() {}

    // ---------------- 纯虚函数：统一接口 ----------------
    virtual std::string getRole() const = 0;              // 角色名
    virtual bool        canManageBooks() const = 0;       // 是否具备管理权限
    virtual void        printMenu() const = 0;            // 打印本人菜单
    virtual std::string serialize() const = 0;            // 序列化为一行文本
    virtual Person*     clone() const = 0;                // 多态深拷贝

    // ---------------- 虚函数（有默认实现）----------------
    virtual void display(std::ostream& os) const;         // 显示基本信息
    virtual int  getMaxBorrow() const { return maxBorrow_; }
    virtual const char* getIdLabel() const { return "编号"; }   // 学号 / 工号 的显示名称

    // 【设计要点：不用 dynamic_cast 也能拿到 Reader 视角】
    //   Library 借书时需要 Reader*（因为借书是 Reader 的成员函数），
    //   而它手上只有 Person*。两种做法：
    //     A. Reader* r = dynamic_cast<Reader*>(p);  // 每次调用都要转型
    //     B. 让基类提供 asReader()，Reader 返回 this，Admin 返回 0
    //   这里选 B：调用方只写 p->asReader()，看到非 0 就知道"这是个
    //   能借书的用户"。加一种新角色（比如"访客"）时，只需在该类里
    //   决定返回 this 还是 0，Library 一行都不用改。
    //   同时这也把"借书"这项依赖关系留在了 Reader 类里，
    //   而不是搬进 Library。
    virtual Reader* asReader() { return 0; }

    // 各角色特有的附加信息（学生专业 / 教师职称），默认忽略。
    // 文件里多出来的第 8 个字段交给它处理，基类不需要知道是什么。
    virtual void setExtraInfo(const std::string& extra) { (void)extra; }

    // ---------------- 访问 / 修改 ----------------
    const std::string& getUsername() const { return username_; }
    const std::string& getPassword() const { return password_; }
    const std::string& getName()     const { return name_; }
    const std::string& getId()       const { return id_; }      // 学号 / 工号
    const std::string& getDept()     const { return dept_; }    // 院系

    bool checkPassword(const std::string& pwd) const { return password_ == pwd; }

    // 以下修改函数内部做合法性校验（实验一：对数据成员进行合法性验证）。
    // 对外只开这些接口，成员保持 protected —— 外部无法绕过校验改数据。
    void setName(const std::string& name);
    void setPassword(const std::string& pwd);
    void setId(const std::string& id);
    void setDept(const std::string& dept);
    void setMaxBorrow(int maxBorrow);

    // ---------------- 静态工具 ----------------
    static bool isValidUsername(const std::string& username);   // 3~20 位字母数字下划线
    static bool isValidPassword(const std::string& password);   // 6~20 位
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
