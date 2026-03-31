cmake_minimum_required(VERSION 3.11)
project(VibeChess VERSION 1.0)

# Cài đặt chuẩn C99
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Tự động tải thư viện Raylib bản mới nhất từ Github
include(FetchContent)
FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG master
)
FetchContent_MakeAvailable(raylib)

# Thêm thư mục include để chứa các file .h sau này
include_directories(include)

# Khai báo file thực thi chính
add_executable(VibeChess WIN32 src/main.c)

# Liên kết Raylib vào dự án của chúng ta
target_link_libraries(VibeChess PRIVATE raylib)