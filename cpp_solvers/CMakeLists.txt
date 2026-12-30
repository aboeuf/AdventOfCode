add_library(cpp_solvers
  STATIC
    include/aoc.hpp
    include/base_conversion.hpp
    include/converters.hpp
    include/dcel.hpp
    include/details/linear_system.ipp
    include/geometry.hpp
    include/integer_aabb_plannar_arrangement.hpp
    include/integer_geometry.hpp
    include/linear_system.hpp
    include/parsers.hpp
    include/result.hpp
    include/solvers.hpp
    include/utils.hpp
    src/2015/solver_2015_01.cpp
    src/2015/solver_2015_02.cpp
    src/2015/solver_2015_03.cpp
    src/2015/solver_2015_04.cpp
    src/2015/solver_2015_05.cpp
    src/2015/solver_2015_06.cpp
    src/2025/solver_2025_01.cpp
    src/2025/solver_2025_02.cpp
    src/2025/solver_2025_03.cpp
    src/2025/solver_2025_04.cpp
    src/2025/solver_2025_05.cpp
    src/2025/solver_2025_06.cpp
    src/2025/solver_2025_08.cpp
    src/2026/solver_2026_01.cpp
    src/2026/solver_2026_02.cpp
    src/2026/solver_2026_03.cpp
    src/2026/solver_2026_04.cpp
    src/2026/solver_2026_05.cpp
    src/2026/solver_2026_06.cpp
    src/2026/solver_2026_07.cpp
    src/2026/solver_2026_08.cpp
    src/2026/solver_2026_09.cpp
    src/2026/solver_2026_10.cpp
    src/2026/solver_2026_11.cpp
    src/aoc.cpp
    src/converters.cpp
    src/geometry.cpp
    src/integer_aabb_plannar_arrangement.cpp
    src/integer_geometry.cpp
    src/parsers.cpp
    src/utils.cpp
)

target_include_directories(cpp_solvers PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(cpp_solvers PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(CMAKE_SHARED_MODULE_PREFIX "")

find_package(Python3 COMPONENTS Interpreter Development REQUIRED)
set(boost_python_component python${Python3_VERSION_MAJOR}${Python3_VERSION_MINOR})
find_package(Boost CONFIG REQUIRED COMPONENTS ${boost_python_component})

add_library(aoc_bindings MODULE src/bindings.cpp)

set_target_properties(aoc_bindings PROPERTIES OUTPUT_NAME "aoc")

target_include_directories(aoc_bindings PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)

target_link_libraries(aoc_bindings
  cpp_solvers
  Boost::${boost_python_component}
  Python3::Module
)
