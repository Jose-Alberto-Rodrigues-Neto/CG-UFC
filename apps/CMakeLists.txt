add_executable(trabalho_final
    trabalho_final/main.cpp
    trabalho_final/CommandLine.cpp
)
target_link_libraries(trabalho_final PRIVATE cg_core cg_viewer)
# Lets the program find scenes/ when no scene file is given.
target_compile_definitions(trabalho_final PRIVATE CG_PROJECT_DIR="${PROJECT_SOURCE_DIR}")
cg_enable_warnings(trabalho_final)
