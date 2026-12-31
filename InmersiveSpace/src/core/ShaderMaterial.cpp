#include "core/ShaderMaterial.h"

#include "core/AssetManager.h"

ShaderMaterial::ShaderMaterial(const char* vertex, const char* fragment) : material_(LoadMaterialDefault()) {
    blank_ = material_.maps[MATERIAL_MAP_DIFFUSE].texture;
    ready_ = assets::loadShader(material_, vertex, fragment);
    if (!ready_) return;
    material_.shader.locs[SHADER_LOC_MAP_CUBEMAP] = GetShaderLocation(material_.shader, "skyHere");
    material_.shader.locs[SHADER_LOC_MAP_IRRADIANCE] = GetShaderLocation(material_.shader, "skyThere");
}

ShaderMaterial::~ShaderMaterial() {
    setCubemaps({}, {});
    setTexture(blank_);  // UnloadMaterial libera la textura asignada
    UnloadMaterial(material_);
}

void ShaderMaterial::drawInstanced(const Mesh& mesh, const std::vector<Matrix>& instances) const {
    if (!ready_ || instances.empty()) return;
    DrawMeshInstanced(mesh, material_, instances.data(), static_cast<int>(instances.size()));
}

void ShaderMaterial::send(const char* name, const void* value, int type) const {
    if (!ready_) return;
    auto it = locations_.find(name);
    if (it == locations_.end()) it = locations_.emplace(name, GetShaderLocation(material_.shader, name)).first;
    if (it->second >= 0) SetShaderValue(material_.shader, it->second, value, type);
}

void ShaderMaterial::set(const char* name, float value) const { send(name, &value, SHADER_UNIFORM_FLOAT); }
void ShaderMaterial::set(const char* name, int value) const { send(name, &value, SHADER_UNIFORM_INT); }
void ShaderMaterial::setCubemaps(Texture2D here, Texture2D there) const {
    material_.maps[MATERIAL_MAP_CUBEMAP].texture = here;
    material_.maps[MATERIAL_MAP_IRRADIANCE].texture = there;
}

void ShaderMaterial::set(const char* name, Vector2 value) const { send(name, &value, SHADER_UNIFORM_VEC2); }
void ShaderMaterial::set(const char* name, Vector3 value) const { send(name, &value, SHADER_UNIFORM_VEC3); }
void ShaderMaterial::set(const char* name, Vector4 value) const { send(name, &value, SHADER_UNIFORM_VEC4); }
