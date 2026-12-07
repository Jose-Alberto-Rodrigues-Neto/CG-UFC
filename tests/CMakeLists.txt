# One test program per module of cg_core. Each prints one line per check and returns a non-zero
# exit code if any check fails. Run them with `ctest --test-dir <build-dir> --output-on-failure`.
set(CG_TESTS
    geometry_test
    transforms_test
    texture_test
    lighting_test
    projection_test
    pick_test
    scene_loader_test
)

foreach(test_name IN LISTS CG_TESTS)
    add_executable(${test_name} ${test_name}.cpp)
    target_include_directories(${test_name} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(${test_name} PRIVATE cg_core)
    cg_enable_warnings(${test_name})
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()
