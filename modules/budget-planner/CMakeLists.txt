cmake_minimum_required(VERSION 3.16)

add_library(ventusample_budget_planner STATIC
    src/budget_planner.cpp
    include/ventusample/budget_planner.hpp
)
add_library(VentuSample::BudgetPlanner ALIAS ventusample_budget_planner)

target_include_directories(ventusample_budget_planner
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_compile_features(ventusample_budget_planner PUBLIC cxx_std_20)
set_target_properties(ventusample_budget_planner PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    CXX_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(ventusample_budget_planner PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(ventusample_budget_planner PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()
