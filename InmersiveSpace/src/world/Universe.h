#pragma once

#include "raylib.h"
#include "world/Galaxy.h"
#include "world/GravityLens.h"
#include "world/Planet.h"
#include "world/SkyCapture.h"
#include "world/Skybox.h"
#include "world/StarField.h"

// Todo lo que rodea a la nave, del fondo hacia adelante.
class Universe {
public:
    explicit Universe(unsigned int seed);

    // displacement: lo que avanzó la nave en este cuadro.
    // deepSpace: incluye los planetas generados; en los destinos no aparecen.
    void update(Vector3 shipPosition, Vector3 displacement, float dt, bool deepSpace);
    // Hace pasar las estrellas junto a la nave durante un salto.
    void rushStars(Vector3 shipPosition, Vector3 displacement);
    // Mueve el mundo completo; se usa al recentrar el origen en la nave.
    void shift(Vector3 offset, bool deepSpace);
    // skyBrightness: 1 normal; menos para que resalten los objetos tenues.
    void drawBackground(const Camera3D& camera, const BodyPainter& painter, bool deepSpace, float skyBrightness) const;
    // Prepara los cielos que se verán a través de un agujero negro o de gusano.
    void captureSky(Vector3 eye, bool bothSides);
    // Fondo con la luz curvada, en lugar de drawBackground.
    void drawLensed(const Camera3D& camera, const LensScene& scene, float time) const;
    bool canLens() const { return lens_.ready(); }
    // lensed: las estrellas lejanas ya están en el fondo; solo asoman durante un salto.
    void drawStars(const Camera3D& camera, Vector3 direction, float stretch, bool lensed, Vector4 lens) const;

    const PlanetField& planets() const { return planets_; }

private:
    Skybox skybox_;
    GalaxyField galaxies_;
    PlanetField planets_;
    StarField farStars_;
    StarField nearStars_;
    Skybox otherSky_;  // del otro lado del agujero de gusano
    SkyCapture here_;
    SkyCapture there_;
    GravityLens lens_;
};
