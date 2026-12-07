#include "geometry/MeshFactory.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace cg::mesh {
namespace {

constexpr int kMinPolygonVertices = 3;

std::runtime_error objError(const std::filesystem::path& path, int line, const std::string& what) {
    return std::runtime_error(path.string() + ":" + std::to_string(line) + ": " + what);
}

/// Index of the vertex referenced by a face token such as "7", "7/2" or "-1//3".
int parseFaceIndex(const std::string& token, int vertexCount) {
    const int index = std::stoi(token.substr(0, token.find('/')));
    return index > 0 ? index - 1 : vertexCount + index;
}

} // namespace

TriangleMesh makeBox(const Point3f& corner, const Point3f& oppositeCorner) {
    const Point3f lo = componentMin(corner, oppositeCorner);
    const Point3f hi = componentMax(corner, oppositeCorner);
    std::vector<Point3f> vertices = {{lo.x, lo.y, lo.z}, {hi.x, lo.y, lo.z}, {hi.x, hi.y, lo.z},
                                     {lo.x, hi.y, lo.z}, {lo.x, lo.y, hi.z}, {hi.x, lo.y, hi.z},
                                     {hi.x, hi.y, hi.z}, {lo.x, hi.y, hi.z}};
    // Counter-clockwise seen from outside.
    std::vector<Triangle> triangles = {
        {0, 3, 2}, {0, 2, 1}, // z = min (normal -z)
        {4, 5, 6}, {4, 6, 7}, // z = max (normal +z)
        {0, 4, 7}, {0, 7, 3}, // x = min (normal -x)
        {1, 2, 6}, {1, 6, 5}, // x = max (normal +x)
        {0, 1, 5}, {0, 5, 4}, // y = min (normal -y)
        {3, 7, 6}, {3, 6, 2}, // y = max (normal +y)
    };
    return TriangleMesh(std::move(vertices), std::move(triangles));
}

TriangleMesh readObj(const std::filesystem::path& path) {
    std::ifstream in(path);
    if (!in) {
        throw std::runtime_error("cannot open OBJ file: " + path.string());
    }
    std::vector<Point3f> vertices;
    std::vector<Triangle> triangles;
    std::string line;
    for (int lineNumber = 1; std::getline(in, line); ++lineNumber) {
        std::istringstream fields(line);
        std::string statement;
        if (!(fields >> statement)) {
            continue;
        }
        if (statement == "v") {
            float x = 0;
            float y = 0;
            float z = 0;
            if (!(fields >> x >> y >> z)) {
                throw objError(path, lineNumber, "invalid vertex");
            }
            vertices.emplace_back(x, y, z);
        } else if (statement == "f") {
            std::vector<int> polygon;
            for (std::string token; fields >> token;) {
                polygon.push_back(parseFaceIndex(token, static_cast<int>(vertices.size())));
            }
            if (std::ssize(polygon) < kMinPolygonVertices) {
                throw objError(path, lineNumber, "face with fewer than 3 vertices");
            }
            for (std::size_t k = 1; k + 1 < polygon.size(); ++k) {
                triangles.push_back({polygon[0], polygon[k], polygon[k + 1]});
            }
        }
    }
    return TriangleMesh(std::move(vertices), std::move(triangles));
}

} // namespace cg::mesh
