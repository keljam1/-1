// ============================================================
// main.cpp : 程序入口
//
// 【本文件解决两个问题】
//   1. 多文件组织（实验一要求）：类的声明在 .h、定义在 .cpp、
//      对象的创建与使用在 main.cpp。main 只有十几行，说明分层清楚 ——
//      入口不需要知道任何业务规则。
//   2. Windows 控制台中文乱码：源码是 UTF-8，而中文 Windows 控制台
//      默认按 936(GBK) 解码，直接把 UTF-8 字节打出去就变成
//      "鏁版嵁鍔犺浇瀹屾垚" 这种乱码。解决办法是在程序启动时把控制台
//      代码页切到 UTF-8，退出时还原，这样不必事先手动执行 chcp 65001，
//      双击运行也不会乱码。
// ============================================================
#include "Library.h"

#include <exception>
#include <iostream>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN      // 不引入 winsock 等无关头，缩短编译时间
#endif
#include <windows.h>
#endif

namespace {

// 控制台编码守卫（RAII）：构造时切 UTF-8，析构时还原。
//
// 【为什么用 RAII 而不是在 main 末尾裸调】
//   如果写成"main 开始 SetConsoleOutputCP(CP_UTF8)，结尾再设回来"，
//   那么中途任何一处 return 1 或抛异常，还原代码就被跳过了。
//   用对象的析构函数做还原，无论怎么退出都一定会执行。
//
// 【为什么还要还原】
//   不还原会污染用户这个终端窗口：跑完本程序后再运行其他按 GBK
//   输出的老程序，它们的输出就变乱码了。程序不该改变环境状态。
//
// 【为什么判断 != 0】
//   没有控制台时（例如输出被管道重定向到文件），GetConsoleOutputCP
//   返回 0，此时 SetConsoleOutputCP 本身就是无效调用，跳过更干净。
#ifdef _WIN32
class ConsoleUtf8Guard {
public:
    ConsoleUtf8Guard() : oldOut_(GetConsoleOutputCP()), oldIn_(GetConsoleCP()) {
        if (oldOut_ != 0) {
            SetConsoleOutputCP(CP_UTF8);    // 输出按 UTF-8（中文正常显示）
        }
        if (oldIn_ != 0) {
            SetConsoleCP(CP_UTF8);          // 输入也按 UTF-8（中文姓名可输入）
        }
    }

    ~ConsoleUtf8Guard() {
        if (oldOut_ != 0) {
            SetConsoleOutputCP(oldOut_);    // 还原，不污染终端
        }
        if (oldIn_ != 0) {
            SetConsoleCP(oldIn_);
        }
    }

private:
    // 禁止拷贝：守卫对象只应在 main 的作用域里存在一份。
    // 若允许拷贝，就可能出现两份守卫各还原一次，把代码页越改越乱。
    // 声明为 private 且不实现（C++11 也可写 = delete）即可。
    ConsoleUtf8Guard(const ConsoleUtf8Guard&);
    ConsoleUtf8Guard& operator=(const ConsoleUtf8Guard&);

    UINT oldOut_;   // 进入前的输出代码页
    UINT oldIn_;    // 进入前的输入代码页
};
#else
// 非 Windows 平台终端本身就是 UTF-8，无需处理。
// 保留同名空类，让 main 里的写法在两种平台下完全一致。
class ConsoleUtf8Guard {
public:
    ConsoleUtf8Guard() {}
};
#endif

}  // namespace

int main() {
#ifdef _WIN32
    ConsoleUtf8Guard consoleGuard;   // 让控制台按 UTF-8 正确显示中文
#endif

    // 【为什么 main 要包 try-catch】
    //   Book/Person 的构造函数在数据非法时会抛 std::invalid_argument。
    //   若异常一路冒到 main 之外，程序会直接崩溃并打印一堆编译器相关的
    //   信息；在这里兜住，能给出可读的提示并正常返回退出码。
    try {
        Library library;        // 定义对象：构造函数完成初始化
        library.loadData();     // 从文件加载数据（实验六）
        library.run();          // 进入主循环，调用成员函数发挥作用
    } catch (const std::exception& e) {
        // 兜底：任何未预期的异常都不让程序直接崩溃
        std::cerr << "程序异常终止：" << e.what() << std::endl;
        return 1;
    }
    return 0;
}
