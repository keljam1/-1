// ============================================================
// main.cpp : 程序入口
//   实验一要求"采用多文件方式组织代码"：
//   类的声明放在 .h，成员函数的定义放在 .cpp，
//   对象的创建与使用放在 main.cpp（本文件）。
//
//   另外在这里统一处理控制台编码：源码是 UTF-8，而中文 Windows
//   控制台默认用 936(GBK) 解码，直接把 UTF-8 字节打出去就会显示成
//   "鏁版嵁鍔犺浇瀹屾垚" 一类的乱码。做法是在程序启动时把控制台
//   代码页切到 UTF-8，退出时再还原，这样不必事先手动执行 chcp 65001。
// ============================================================
#include "Library.h"

#include <exception>
#include <iostream>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace {

// 控制台编码守卫（RAII）：
//   构造时把控制台输入/输出代码页切到 UTF-8，析构时还原为进入前的值。
//   还原是为了不影响同一个终端窗口里后续运行的其他程序。
//   在没有控制台的环境（例如输出被管道/重定向）下 GetConsole*CP 返回 0，
//   此时不做任何设置，避免无意义的调用。
#ifdef _WIN32
class ConsoleUtf8Guard {
public:
    ConsoleUtf8Guard() : oldOut_(GetConsoleOutputCP()), oldIn_(GetConsoleCP()) {
        if (oldOut_ != 0) {
            SetConsoleOutputCP(CP_UTF8);
        }
        if (oldIn_ != 0) {
            SetConsoleCP(CP_UTF8);
        }
    }

    ~ConsoleUtf8Guard() {
        if (oldOut_ != 0) {
            SetConsoleOutputCP(oldOut_);
        }
        if (oldIn_ != 0) {
            SetConsoleCP(oldIn_);
        }
    }

private:
    // 禁止拷贝：守卫对象只应在 main 的作用域里存在一份
    ConsoleUtf8Guard(const ConsoleUtf8Guard&);
    ConsoleUtf8Guard& operator=(const ConsoleUtf8Guard&);

    UINT oldOut_;   // 进入前的输出代码页
    UINT oldIn_;    // 进入前的输入代码页
};
#else
// 非 Windows 平台终端本身就是 UTF-8，无需处理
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
