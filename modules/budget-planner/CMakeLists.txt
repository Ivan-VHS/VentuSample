add_library(ventusample_budget_planner STATIC
    src/budget_planner.cpp
    include/ventusample/budget_planner.hpp
)
add_library(VentuSample::BudgetPlanner ALIAS ventusample_budget_planner)

target_include_directories(ventusample_budget_planner PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_compile_features(ventusample_budget_planner PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(ventusample_budget_planner PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(ventusample_budget_planner PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(VENTU_BUILD_TESTS)
    add_executable(ventusample_budget_planner_tests
        tests/test_budget_planner.cpp
    )
    target_link_libraries(ventusample_budget_planner_tests PRIVATE
        VentuSample::BudgetPlanner)
    target_compile_features(ventusample_budget_planner_tests PRIVATE cxx_std_20)
    add_test(NAME ventusample-budget-planner
        COMMAND ventusample_budget_planner_tests)
endif()
