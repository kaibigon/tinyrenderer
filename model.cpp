#include "model.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

static int parse_obj_vertex_index_0_based(const std::string& vert_spec) {
    // vert_spec can be: "v", "v/vt", "v//vn", "v/vt/vn"
    // We only care about the leading vertex index.
    const auto slash = vert_spec.find('/');
    const std::string idx_str = (slash == std::string::npos) ? vert_spec : vert_spec.substr(0, slash);
    if (idx_str.empty()) throw std::runtime_error("Invalid face vertex spec: '" + vert_spec + "'");
    const int idx_1_based = std::stoi(idx_str);
    if (idx_1_based <= 0) throw std::runtime_error("OBJ vertex index must be >= 1");
    return idx_1_based - 1;
}

Model::Model(const std::string filename) {
    std::ifstream in(filename);
    if (!in) throw std::runtime_error("Could not open OBJ file: " + filename);

    std::string line;
    while (std::getline(in, line)) {
        if (line.size() < 2) continue;

        if (line.rfind("v ", 0) == 0) {
            std::istringstream iss(line);
            char v;
            vec3 pos{};
            iss >> v >> pos.x >> pos.y >> pos.z;
            if (iss) verts.push_back(pos);
            continue;
        }

        if (line.rfind("f ", 0) == 0) {
            std::istringstream iss(line);
            char f;
            iss >> f;

            // Faces are often triangles in this repo, but support n-gons by fan triangulation.
            std::vector<int> face;
            std::string vert_spec;
            while (iss >> vert_spec) {
                face.push_back(parse_obj_vertex_index_0_based(vert_spec));
            }

            if (face.size() >= 3) {
                for (size_t i = 1; i + 1 < face.size(); ++i) {
                    facet_vrt.push_back(face[0]);
                    facet_vrt.push_back(face[i]);
                    facet_vrt.push_back(face[i + 1]);
                }
            }
            continue;
        }
    }
}

int Model::nverts() const {
    return static_cast<int>(verts.size());
}

int Model::nfaces() const {
    return static_cast<int>(facet_vrt.size() / 3);
}

vec3 Model::vert(const int i) const {
    return verts[static_cast<size_t>(i)];
}

vec3 Model::vert(const int iface, const int nthvert) const {
    const int idx = facet_vrt[static_cast<size_t>(iface) * 3 + static_cast<size_t>(nthvert)];
    return verts[static_cast<size_t>(idx)];
}