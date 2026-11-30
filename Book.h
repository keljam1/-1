// ============================================================
// Book.h : 图书资源抽象基类
//
// 【本类解决的问题】
//   1. "三种资源怎么统一管理"：纸质书、杂志、电子资源的字段和规则都不同，
//      若各写一套，Library 里就要为每种资源写一套增删改查。这里抽出
//      公共字段（ISBN/书名/作者/出版社/年份/数量）和统一接口，派生类只
//      补差异 —— 于是一个 vector<unique_ptr<Book>> 就能装下全部。
//   2. "规则写在哪"：借期 30/15/7 天、罚金 0.5/0.3/0 元，这些是各资源
//      自己的知识。用纯虚函数 borrowDays() / finePerDay() 让对象自己回答，
//      Library 永远不写 if (类型 == ...) 这样的分支。
//   3. "抽象类不能实例化"：Book 有 7 个纯虚函数，编译器直接禁止
//      new Book(...)，从语法层面保证不会出现"四不像"的资源对象。
//   4. "通过基类指针 delete 会漏析构"：虚析构函数解决这个问题 ——
//      没有 virtual ~Book()，delete 基类指针时派生类的成员不会被释放。
//   5. "数据先校验再入库"：validate() 在构造函数里调用，非法数据直接
//      抛 std::invalid_argument，系统里不存在半合法对象（实验一要求）。
//   6. "库里已有 ISBN 再添加"：operator== 让查找写成 findBookByIsbn，
//      不必到处比较字符串（实验四要求：运算符重载）。
//   7. "按书名排序"：operator< 让 std::sort 直接可用，排序逻辑不散在
//      调用处（实验四）。
//   8. "一行文本怎么变回对象"：静态工厂 parse() 读首列类型名，决定
//      new 哪个子类（实验六：文件持久化）。
//   9. "拷贝 Library 时怎么复制资源"：clone() 提供多态深拷贝，
//      调用方不需要知道具体是哪种书。
//
//   指导书对应：实验一（构造/校验）、实验三（继承派生）、
//   实验四（虚函数/运算符重载）、实验五（容器）、实验六（文件）。
// ============================================================
#ifndef BOOK_H
#define BOOK_H

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

class Book {
public:
    // ---- 默认构造函数（实验一要求：每个类都要有）----
    // 存在的意义：允许派生类先构造再赋值，也让"对象数组"这类写法可行
    Book();
    // ---- 重载构造函数（实验一要求）----
    Book(const std::string& isbn,
         const std::string& title,
         const std::string& author,
         const std::string& publisher,
         int year,
         int count);

    // 【关键】基类析构必须 virtual：
    // Library 里存的是 unique_ptr<Book>，实际指向 PaperBook 等派生类对象。
    // 若析构不是虚函数，delete 时只调 Book 的析构，派生类成员（shelf_ 等
    // 的 string 内存）不会被释放 —— 这就是"多态删除不完整"的经典陷阱。
    virtual ~Book() {}

    // ---------------- 纯虚函数：统一接口（=0 表示派生类必须实现）----------------
    virtual std::string getType() const = 0;                 // 资源类型名
    virtual std::string serialize() const = 0;               // 序列化为一行文本
    virtual bool        isDigital() const = 0;               // 是否电子资源（决定权限）
    virtual int         borrowDays() const = 0;              // 允许借阅天数
    virtual double      finePerDay() const = 0;              // 逾期罚金（元 / 天）
    virtual void        displayExtra(std::ostream& os) const = 0; // 各类型特有的信息
    virtual Book*       clone() const = 0;                   // 多态深拷贝

    // ---------------- 虚函数：统一显示（有默认实现）----------------
    // 【解决】三种资源显示格式不一致的问题。
    // 做法是"模板方法"：公共字段在这里打印一次，然后调用 displayExtra()
    // 让派生类补自己那段。子类不需要重写整个 display，只补差异，
    // 也就保证了"书名在哪个位置显示"在所有类型里完全一致。
    virtual void display(std::ostream& os) const;

    // ---------------- 通用访问接口 ----------------
    const std::string& getIsbn()      const { return isbn_; }
    const std::string& getTitle()     const { return title_; }
    const std::string& getAuthor()    const { return author_; }
    const std::string& getPublisher() const { return publisher_; }
    int  getYear()      const { return year_; }
    int  getCount()     const { return count_; }      // 馆藏总数量
    int  getAvailable() const { return available_; }  // 当前可借数量

    // 修改接口都带校验：不合法直接抛异常，绝不写进成员
    void setTitle(const std::string& title);
    void setAuthor(const std::string& author);
    void setPublisher(const std::string& publisher);
    void setYear(int year);
    void setCount(int count);      // 修改馆藏总量（不得小于已借出数量）

    // ---------------- 借还操作 ----------------
    // 【解决】"借出 3 本、还剩几本可借"的计数问题。
    // count_ 是总量（管理员可改），available_ 是可借数（借还时变），
    // 两者分开存：否则无法在运行时回答"还有几本没还回来"。
    bool isAvailable() const { return available_ > 0; }  // 是否可借
    bool borrowOne();                                    // 可借则数量 -1
    bool returnOne();                                    // 归还则数量 +1

    // ---------------- 运算符重载（实验四要求）----------------
    // operator== 两种重载：既能比较两个 Book 对象，也能直接和 ISBN 字符串比，
    // 于是 b == "9787111001" 这种写法合法，调用处更自然
    bool operator==(const Book& rhs) const { return isbn_ == rhs.isbn_; }
    bool operator==(const std::string& isbn) const { return isbn_ == isbn; }
    bool operator<(const Book& rhs) const { return title_ < rhs.title_; }  // 按书名排序

    // 【解决】"打印一本书"要写 b.display(cout) 的问题：
    // 重载 << 后可以写 cout << *b，与内置类型用法一致。
    // 关键点：内部调的是虚函数 display，所以 cout << 基类引用 也能
    // 正确打印派生类的特有信息 —— 这是"运算符 + 多态"的组合。
    friend std::ostream& operator<<(std::ostream& os, const Book& b) {
        b.display(os);   // 通过虚函数完成多态输出
        return os;
    }

    // ---------------- 静态工具 ----------------
    static bool isValidIsbn(const std::string& isbn);          // 校验 ISBN 合法性
    static std::unique_ptr<Book> parse(const std::string& line); // 工厂：由一行文本创建具体对象

protected:
    void validate() const;   // 数据成员合法性校验，非法时抛 std::invalid_argument

    std::string isbn_;
    std::string title_;
    std::string author_;
    std::string publisher_;
    int year_;
    int count_;       // 馆藏总数量
    int available_;   // 当前可借数量（= count_ - 已借出数）
};

#endif // BOOK_H
