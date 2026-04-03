cmake_minimum_required(VERSION 3.16)
project(diff_priv_cli LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(dp_core
    src/common/string_utils.cpp
    src/data/csv_loader.cpp
    src/query/query_parser.cpp
    src/query/query_evaluator.cpp
    src/dp/laplace_mechanism.cpp
    src/dp/exponential_mechanism.cpp
    src/security/budget_accountant.cpp
    src/cli/engine.cpp
)

target_include_directories(dp_core PUBLIC src)

add_executable(dp_cli src/main.cpp)
target_link_libraries(dp_cli PRIVATE dp_core)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
