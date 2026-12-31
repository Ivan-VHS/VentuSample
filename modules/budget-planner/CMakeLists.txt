add_library(ventusample_budget_planner STATIC
    src/budget_planner.cpp
    include/ventusample/budget_planner.hpp
)

target_include_directories(ventusample_budget_planner
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_compile_features(ventusample_budget_planner PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(ventusample_budget_planner PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(ventusample_budget_planner PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()
