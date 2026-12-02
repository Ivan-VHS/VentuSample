add_library(ventusample_budget_planner STATIC
    src/budget_planner.cpp
    include/ventusample/budget_planner.hpp
)

target_include_directories(ventusample_budget_planner
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(ventusample_budget_planner PUBLIC cxx_std_20)
set_target_properties(ventusample_budget_planner PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)

if(MSVC)
    target_compile_options(ventusample_budget_planner PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(ventusample_budget_planner PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow
    )
endif()
