#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "raylib.h"

// Material con shader propio. Si el shader falta, conserva el básico y
// los parámetros se ignoran.
class ShaderMaterial {
public:
    ShaderMaterial(const char* vertex, const char* fragment);
    ~ShaderMaterial();
    ShaderMaterial(const ShaderMaterial&) = delete;
    ShaderMaterial& operator=(const ShaderMaterial&) = delete;

    bool ready() const { return ready_; }
    void set(const char* name, float value) const;
    void set(const char* name, int value) const;
    void set(const char* name, Vector2 value) const;
    void set(const char* name, Vector3 value) const;
    void set(const char* name, Vector4 value) const;
    void setColor(Color color) const { material_.maps[MATERIAL_MAP_DIFFUSE].color = color; }
    void setTexture(Texture2D texture) const { material_.maps[MATERIAL_MAP_DIFFUSE].texture = texture; }
    // En el shader se llaman skyHere y skyThere.
    void setCubemaps(Texture2D here, Texture2D there) const;
    void draw(const Mesh& mesh, Matrix transform) const { DrawMesh(mesh, material_, transform); }
    // En el shader la matriz de cada copia se llama instanceTransform.
    void drawInstanced(const Mesh& mesh, const std::vector<Matrix>& instances) const;

private:
    void send(const char* name, const void* value, int type) const;

    Material material_{};
    Texture2D blank_{};  // la del material por defecto; las demás no son suyas
    mutable std::unordered_map<std::string, int> locations_;
    bool ready_ = false;
};
