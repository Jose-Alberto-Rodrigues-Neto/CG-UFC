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
    geometry/AxialBody.cpp
    geometry/Cone.cpp
    geometry/Cylinder.cpp
    geometry/MeshFactory.cpp
    geometry/Plane.cpp
    geometry/Sphere.cpp
    geometry/TriangleMesh.cpp
    lighting/SpotLight.cpp
    camera/Camera.cpp
    camera/CameraFrame.cpp
    camera/Projection.cpp
    camera/ViewWindow.cpp
    scene/FirstOctantCheck.cpp
    scene/SceneObject.cpp
    render/PhongShader.cpp
    render/RayCaster.cpp
    render/Renderer.cpp
)
target_include_directories(cg_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(cg_core PUBLIC cxx_std_20)
cg_enable_warnings(cg_core)

# OpenMP (optional) parallelizes the rows of renderImage.
find_package(OpenMP QUIET)
if(OpenMP_CXX_FOUND)
    target_link_libraries(cg_core PUBLIC OpenMP::OpenMP_CXX)
endif()
