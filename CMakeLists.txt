# ============================================================================
# CMake 构建配置：列出 5 个 .cpp，C++11，输出到源码目录，静态链接避免缺 DLL
# ============================================================================
cmake_minimum_required(VERSION 3.10)
project(LibrarySystem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 关键：让 library.exe 落在源码目录，与 books.txt / users.txt / records.txt 同级。
# 程序用相对路径打开数据文件，若 exe 跑到 build/ 里就会找不到数据。
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR})

add_executable(library
    main.cpp
    Book.cpp
    User.cpp
    Admin.cpp
    Library.cpp
)

# 把头文件登记到 target：CLion / VS Code CMake Tools 才会给补全和跳转
target_sources(library PRIVATE
    Util.h
    Book.h
    User.h
    Library.h
)

if(MSVC)
    target_compile_options(library PRIVATE /utf-8 /W4)
else()
    # -static：把 C++ 运行库打进 exe，避免 VS Code 按 F5 时新控制台找不到 DLL 导致窗口空白
    target_compile_options(library PRIVATE -Wall -Wextra)
    set_target_properties(library PROPERTIES LINK_FLAGS "-static")
endif()
