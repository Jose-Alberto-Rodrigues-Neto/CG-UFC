# Applies the project's warning set to a target. Third-party code (Dear ImGui)
# is built in its own target and does not receive these flags.
function(cg_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
    endif()
endfunction()
