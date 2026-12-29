#pragma once

#include <string>
#include <vector>

#include "raylib.h"
#include "ui/Fonts.h"
#include "world/Destination.h"

// Lista de destinos con categorías, buscador y ficha.
class DestinationMenu {
public:
    enum class Action { None, Close, Travel };

    DestinationMenu(const std::vector<Destination>& destinations, const Fonts& fonts);

    void open(int current);
    Action update();
    void draw() const;
    // Índice del destino elegido en la lista completa; -1 si no hay resultados.
    int selected() const;

    // Para el buscador: sin mayúsculas ni acentos.
    static std::string normalize(const std::string& text);

private:
    struct Layout {
        Rectangle search, categories, list, card, travel;
    };
    struct CardText {
        std::vector<std::string> description, note, sources;
    };

    Layout layout() const;
    Rectangle categoryRow(int index) const;
    Rectangle listRow(int index) const;
    void typeSearch();
    void moveSelection(int delta);
    void setCategory(int category);
    void applyFilter();
    void updateCard();
    void drawCard(const Layout& area) const;

    const std::vector<Destination>& destinations_;
    const Fonts& fonts_;
    std::vector<std::string> categories_;     // la primera es "Todos"
    std::vector<std::string> searchKeys_;     // nombre y categoría normalizados
    std::vector<int> visible_;                // índices que pasan el filtro
    std::string search_;
    CardText card_;
    float cardWidth_ = 0.0f;  // ancho con el que se partió el texto
    int category_ = 0;
    int row_ = 0;             // posición dentro de visible_
    int current_ = 0;         // destino donde está la nave
    float scroll_ = 0.0f;     // píxeles
};
