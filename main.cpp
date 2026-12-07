/* ============================================================================
 * 文件：main.cpp        程序入口：设置编码 → 加载数据 → 进入菜单
 * ==========================================================================*/
#include "Util.h"
#include "Library.h"
#include <exception>
#include <iostream>

int main() {
    ConsoleUtf8 console;                 // RAII：构造时切 UTF-8，析构时还原，修中文乱码
    (void)console;
    try {
        Library lib;                     // 系统对象：内部用 vector<unique_ptr<...>> 管资源
        lib.load();                      // 启动时从三个 txt 读入数据
        lib.run();                       // 进入菜单主循环
    } catch (const std::exception& e) {
        std::cout << ">> 程序异常：" << e.what() << "\n";  // 兜底：异常时给出提示而非闪退
        return 1;
    }
    return 0;
}
