#include "core/AssetManager.h"

#include <fstream>

#include "rlgl.h"

namespace assets {

std::string path(const std::string& relative) {
    static const std::string root = [] {
        const std::string app = GetApplicationDirectory();
        for (const std::string& candidate : {app + "assets/", app + "../assets/"}) {
            if (DirectoryExists(candidate.c_str())) return candidate;
        }
        return std::string("assets/");
    }();
    return root + relative;
}

namespace {

// GLSL no tiene #include: aquí se reemplaza cada línea #include "archivo".
bool readShader(const std::string& name, std::string& code) {
    const std::string file = path("shaders/" + name);
    std::ifstream input(file);
    if (!input) {
        TraceLog(LOG_WARNING, "RECURSOS: falta '%s', se usa el shader basico", file.c_str());
        return false;
    }
    const std::string mark = "#include \"";
    for (std::string line; std::getline(input, line);) {
        if (line.rfind(mark, 0) == 0) {
            if (!readShader(line.substr(mark.size(), line.rfind('"') - mark.size()), code)) return false;
        } else {
            code += line + "\n";
        }
    }
    return true;
}

}  // namespace

Shader loadShader(const std::string& vertex, const std::string& fragment) {
    std::string vertexCode, fragmentCode;
    if ((vertex.empty() || readShader(vertex + ".vs", vertexCode)) && readShader(fragment + ".fs", fragmentCode)) {
        const Shader shader = LoadShaderFromMemory(vertex.empty() ? nullptr : vertexCode.c_str(), fragmentCode.c_str());
        if (IsShaderValid(shader) && shader.id != rlGetShaderIdDefault()) return shader;
        TraceLog(LOG_WARNING, "RECURSOS: el shader '%s' no compila, se usa el basico", fragment.c_str());
    }
    return LoadShaderFromMemory(nullptr, nullptr);
}

bool loadShader(Material& material, const std::string& vertex, const std::string& fragment) {
    const Shader shader = loadShader(vertex, fragment);
    if (shader.id == rlGetShaderIdDefault()) return false;
    material.shader = shader;
    return true;
}

}  // namespace assets
