# cg_core: the ray caster as a library (no window system). Everything that renders, loads or
# tests a scene links against it.
add_library(cg_core STATIC
    math/AffineTransforms.cpp
    math/Aabb.cpp
    math/Matrix4.cpp
    math/Quaternion.cpp
    image/Image.cpp
    image/Ppm.cpp
    material/Texture.cpp
    material/TextureMapping.cpp
)
target_include_directories(cg_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(cg_core PUBLIC cxx_std_20)
cg_enable_warnings(cg_core)
