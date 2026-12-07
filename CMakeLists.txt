cmake_minimum_required(VERSION 3.20)
project(ScheduleManager VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# ============================================================
#  依赖全部放在 third_party/，配置阶段不联网
#  （若目录缺失，运行 tools/fetch_deps.ps1 重新下载）
# ============================================================
set(TP ${CMAKE_CURRENT_SOURCE_DIR}/third_party)

if(NOT EXISTS ${TP}/glfw/CMakeLists.txt)
  message(FATAL_ERROR "缺少 third_party/glfw，请先运行 tools/fetch_deps.ps1")
endif()
if(NOT EXISTS ${TP}/imgui/imgui.cpp)
  message(FATAL_ERROR "缺少 third_party/imgui，请先运行 tools/fetch_deps.ps1")
endif()
if(NOT EXISTS ${TP}/nlohmann/json.hpp)
  message(FATAL_ERROR "缺少 third_party/nlohmann/json.hpp，请先运行 tools/fetch_deps.ps1")
endif()

# ---------------- GLFW ----------------
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
add_subdirectory(${TP}/glfw ${CMAKE_BINARY_DIR}/glfw EXCLUDE_FROM_ALL)

# ---------------- Dear ImGui（无 CMakeLists，手动建库） ----------------
add_library(imgui STATIC
  ${TP}/imgui/imgui.cpp
  ${TP}/imgui/imgui_draw.cpp
  ${TP}/imgui/imgui_tables.cpp
  ${TP}/imgui/imgui_widgets.cpp
  ${TP}/imgui/backends/imgui_impl_glfw.cpp
  ${TP}/imgui/backends/imgui_impl_opengl3.cpp)

target_include_directories(imgui PUBLIC
  ${TP}/imgui
  ${TP}/imgui/backends)

target_link_libraries(imgui PUBLIC glfw)

# ---------------- nlohmann/json（单头文件） ----------------
add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json INTERFACE ${TP})

# ============================================================
#  主程序
# ============================================================
add_executable(ScheduleManager
  src/main.cpp
  src/scheduler.cpp
  src/store.cpp)

target_link_libraries(ScheduleManager PRIVATE imgui nlohmann_json)

if(WIN32)
  target_link_libraries(ScheduleManager PRIVATE opengl32)
endif()

# 静态链接 C++ 运行时，exe 可拷到别的机器演示
if(MINGW)
  target_link_options(ScheduleManager PRIVATE -static-libgcc -static-libstdc++)
endif()

# GUI 应用：不弹控制台窗口（MinGW 下等价于 -mwindows）
set_target_properties(ScheduleManager PROPERTIES WIN32_EXECUTABLE TRUE)
