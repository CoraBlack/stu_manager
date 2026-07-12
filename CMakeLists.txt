cmake_minimum_required(VERSION 3.20)

project(stu_manager C CXX)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/src)

# third_party
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/third_party)

set(SRCS
    "./src/main.cpp"
    "./src/db/database.cpp"
    "./src/ui/app.cpp"
    "./src/ui/student/student_screen.cpp"
    "./src/ui/course/course_screen.cpp"
    "./src/ui/grade/grade_screen.cpp"
    "./src/ui/grade/grade_render.cpp"
    "./src/ui/grade/grade_events.cpp"
    "./src/ui/query/query_screen.cpp"
    "./src/ui/report/report_screen.cpp"
    "./src/ui/export/export_screen.cpp"
    "./src/export/csv_export.cpp"
)

add_executable(${CMAKE_PROJECT_NAME} ${SRCS})
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE SQLite3)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE ftxui::ftxui)