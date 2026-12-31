#include "ui/DestinationMenu.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr float kMargin = 36.0f;
constexpr float kGap = 18.0f;
constexpr float kTop = 104.0f;
constexpr float kRowHeight = 50.0f;
constexpr float kCategoryHeight = 40.0f;
constexpr float kPadding = 20.0f;
constexpr std::size_t kMaxSearch = 32;

constexpr Color kPanel{16, 20, 38, 225};
constexpr Color kSelected{48, 82, 150, 255};
constexpr Color kHover{34, 44, 76, 255};
constexpr Color kAccent{120, 185, 255, 255};
constexpr Color kText{235, 240, 250, 255};
constexpr Color kMuted{150, 162, 188, 255};
constexpr Color kWarning{255, 200, 110, 255};
constexpr Color kObserved{120, 220, 160, 255};

void panel(Rectangle area, Color color) {
    DrawRectangleRounded(area, std::min(16.0f / std::min(area.width, area.height), 1.0f), 8, color);
}

bool pressed(int key) {
    return IsKeyPressed(key) || IsKeyPressedRepeat(key);
}

// "https://www.nasa.gov/algo" -> "www.nasa.gov"
std::string siteOf(const std::string& url) {
    const std::size_t start = url.find("://") == std::string::npos ? 0 : url.find("://") + 3;
    return url.substr(start, url.find('/', start) - start);
}

}  // namespace

DestinationMenu::DestinationMenu(const std::vector<Destination>& destinations, const Fonts& fonts)
    : destinations_(destinations), fonts_(fonts), categories_{"Todos"} {
    for (const Destination& d : destinations_) {
        if (std::find(categories_.begin(), categories_.end(), d.category) == categories_.end()) {
            categories_.push_back(d.category);
        }
        searchKeys_.push_back(normalize(d.name + " " + d.category));
    }
    applyFilter();
}

std::string DestinationMenu::normalize(const std::string& text) {
    std::string out;
    int length = 0;
    for (std::size_t i = 0; i < text.size(); i += static_cast<std::size_t>(std::max(length, 1))) {
        int c = GetCodepointNext(text.c_str() + i, &length);
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        if (c >= 0xC0 && c <= 0xDE) c += 0x20;  // mayúsculas acentuadas
        switch (c) {
            case 0xE1: c = 'a'; break;
            case 0xE9: c = 'e'; break;
            case 0xED: c = 'i'; break;
            case 0xF3: c = 'o'; break;
            case 0xFA: case 0xFC: c = 'u'; break;
            case 0xF1: c = 'n'; break;
            default: break;
        }
        if (c < 128) out += static_cast<char>(c);
    }
    return out;
}

void DestinationMenu::open(int current) {
    current_ = current;
    search_.clear();
    category_ = 0;
    applyFilter();
    row_ = std::clamp(current, 0, static_cast<int>(visible_.size()) - 1);
    moveSelection(0);
    while (GetCharPressed() != 0) {}  // descarta la tecla que abrió el menú
}

int DestinationMenu::selected() const {
    return visible_.empty() ? -1 : visible_[static_cast<std::size_t>(row_)];
}

DestinationMenu::Layout DestinationMenu::layout() const {
    const float width = static_cast<float>(GetScreenWidth());
    const float height = static_cast<float>(GetScreenHeight());
    const float bodyHeight = height - kTop - 58.0f;
    const float inner = width - 2.0f * kMargin - 2.0f * kGap;
    const float left = std::min(inner * 0.24f, 280.0f);
    const float middle = (inner - left) * 0.42f;

    Layout area{};
    area.categories = {kMargin, kTop, left, bodyHeight};
    area.list = {kMargin + left + kGap, kTop, middle, bodyHeight};
    area.card = {area.list.x + middle + kGap, kTop, inner - left - middle, bodyHeight};
    area.search = {area.list.x, 44.0f, middle, 42.0f};
    area.travel = {area.card.x + kPadding, area.card.y + bodyHeight - 68.0f, area.card.width - 2.0f * kPadding, 48.0f};
    return area;
}

Rectangle DestinationMenu::categoryRow(int index) const {
    const Rectangle area = layout().categories;
    return {area.x + 8.0f, area.y + 8.0f + static_cast<float>(index) * kCategoryHeight, area.width - 16.0f,
            kCategoryHeight - 4.0f};
}

Rectangle DestinationMenu::listRow(int index) const {
    const Rectangle area = layout().list;
    return {area.x + 8.0f, area.y + 8.0f + static_cast<float>(index) * kRowHeight - scroll_, area.width - 16.0f,
            kRowHeight - 4.0f};
}

void DestinationMenu::applyFilter() {
    const std::string key = normalize(search_);
    visible_.clear();
    for (std::size_t i = 0; i < destinations_.size(); ++i) {
        const bool inCategory = category_ == 0 || destinations_[i].category == categories_[static_cast<std::size_t>(category_)];
        if (inCategory && searchKeys_[i].find(key) != std::string::npos) visible_.push_back(static_cast<int>(i));
    }
    row_ = 0;
    scroll_ = 0.0f;
    cardWidth_ = 0.0f;
}

void DestinationMenu::setCategory(int category) {
    const int count = static_cast<int>(categories_.size());
    category_ = (category + count) % count;
    applyFilter();
}

void DestinationMenu::moveSelection(int delta) {
    if (visible_.empty()) return;
    row_ = std::clamp(row_ + delta, 0, static_cast<int>(visible_.size()) - 1);
    cardWidth_ = 0.0f;
    // Desplaza lo justo para que la fila elegida se vea completa.
    const float view = layout().list.height - 16.0f;
    const float top = static_cast<float>(row_) * kRowHeight;
    scroll_ = std::clamp(scroll_, top + kRowHeight - view, top);
}

void DestinationMenu::typeSearch() {
    bool changed = false;
    for (int c = GetCharPressed(); c != 0; c = GetCharPressed()) {
        if (c < 32 || search_.size() >= kMaxSearch) continue;
        int bytes = 0;
        const char* encoded = CodepointToUTF8(c, &bytes);
        search_.append(encoded, static_cast<std::size_t>(bytes));
        changed = true;
    }
    if (pressed(KEY_BACKSPACE) && !search_.empty()) {
        // Borra el carácter completo aunque ocupe varios bytes (á, ñ).
        while (!search_.empty() && (static_cast<unsigned char>(search_.back()) & 0xC0) == 0x80) search_.pop_back();
        if (!search_.empty()) search_.pop_back();
        changed = true;
    }
    if (changed) applyFilter();
}

void DestinationMenu::updateCard() {
    const float width = layout().card.width - 2.0f * kPadding;
    if (visible_.empty() || width == cardWidth_) return;
    cardWidth_ = width;
    const Destination& d = destinations_[static_cast<std::size_t>(selected())];
    card_.description = fonts_.wrap(d.description, 18.0f, width);
    card_.note = fonts_.wrap(d.note, 16.0f, width);
    std::string sites;
    for (const std::string& url : d.sources) {
        const std::string site = siteOf(url);
        if (sites.find(site) == std::string::npos) sites += (sites.empty() ? "Fuentes: " : ", ") + site;
    }
    card_.sources = fonts_.wrap(sites, 14.0f, width);
}

DestinationMenu::Action DestinationMenu::update() {
    if (IsKeyPressed(KEY_ESCAPE)) return Action::Close;
    typeSearch();
    if (pressed(KEY_DOWN)) moveSelection(1);
    if (pressed(KEY_UP)) moveSelection(-1);
    if (pressed(KEY_PAGE_DOWN)) moveSelection(8);
    if (pressed(KEY_PAGE_UP)) moveSelection(-8);
    if (pressed(KEY_RIGHT)) setCategory(category_ + 1);
    if (pressed(KEY_LEFT)) setCategory(category_ - 1);

    const Layout area = layout();
    const Vector2 mouse = GetMousePosition();
    const float content = static_cast<float>(visible_.size()) * kRowHeight + 16.0f;
    if (CheckCollisionPointRec(mouse, area.list)) scroll_ -= GetMouseWheelMove() * kRowHeight;
    scroll_ = std::clamp(scroll_, 0.0f, std::max(content - area.list.height, 0.0f));

    bool travel = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        for (int i = 0; i < static_cast<int>(categories_.size()); ++i) {
            if (CheckCollisionPointRec(mouse, categoryRow(i))) {
                setCategory(i);
                break;
            }
        }
        if (CheckCollisionPointRec(mouse, area.list)) {
            for (int i = 0; i < static_cast<int>(visible_.size()); ++i) {
                if (!CheckCollisionPointRec(mouse, listRow(i))) continue;
                moveSelection(i - row_);
                break;
            }
        }
        travel = travel || CheckCollisionPointRec(mouse, area.travel);
    }
    updateCard();
    return travel && !visible_.empty() ? Action::Travel : Action::None;
}

void DestinationMenu::draw() const {
    const Layout area = layout();
    const Vector2 mouse = GetMousePosition();
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.55f));
    fonts_.draw("Destinos", kMargin, 40.0f, 42.0f, kText, true);

    panel(area.search, kPanel);
    DrawRectangleRoundedLinesEx(area.search, 0.38f, 8, 1.5f, Fade(kAccent, 0.6f));
    if (search_.empty()) {
        fonts_.draw("Escribe para buscar", area.search.x + 14.0f, area.search.y + 10.0f, 20.0f, kMuted);
    } else {
        fonts_.draw(search_.c_str(), area.search.x + 14.0f, area.search.y + 10.0f, 20.0f, kText);
    }
    if (std::fmod(GetTime(), 1.0) < 0.5) {
        const float x = area.search.x + 14.0f + (search_.empty() ? 0.0f : fonts_.width(search_.c_str(), 20.0f) + 2.0f);
        DrawRectangleRec({x, area.search.y + 10.0f, 2.0f, 22.0f}, kAccent);
    }

    panel(area.categories, kPanel);
    for (int i = 0; i < static_cast<int>(categories_.size()); ++i) {
        const Rectangle row = categoryRow(i);
        if (i == category_) {
            panel(row, kSelected);
        } else if (CheckCollisionPointRec(mouse, row)) {
            panel(row, kHover);
        }
        fonts_.draw(categories_[static_cast<std::size_t>(i)].c_str(), row.x + 12.0f, row.y + 8.0f, 19.0f,
                    i == category_ ? kText : kMuted, i == category_);
    }

    panel(area.list, kPanel);
    BeginScissorMode(static_cast<int>(area.list.x), static_cast<int>(area.list.y) + 6, static_cast<int>(area.list.width),
                     static_cast<int>(area.list.height) - 12);
    for (int i = 0; i < static_cast<int>(visible_.size()); ++i) {
        const Rectangle row = listRow(i);
        if (row.y + row.height < area.list.y || row.y > area.list.y + area.list.height) continue;
        const int index = visible_[static_cast<std::size_t>(i)];
        const Destination& d = destinations_[static_cast<std::size_t>(index)];
        if (i == row_) {
            panel(row, kSelected);
        } else if (CheckCollisionPointRec(mouse, row) && CheckCollisionPointRec(mouse, area.list)) {
            panel(row, kHover);
        }
        fonts_.draw(d.name.c_str(), row.x + 12.0f, row.y + 3.0f, 20.0f, kText, true);
        const char* detail = index == current_ ? "Estás aquí" : d.category.c_str();
        fonts_.draw(detail, row.x + 12.0f, row.y + 25.0f, 15.0f, index == current_ ? kAccent : kMuted);
    }
    EndScissorMode();
    const float content = static_cast<float>(visible_.size()) * kRowHeight + 16.0f;
    if (content > area.list.height) {
        const float bar = area.list.height * area.list.height / content;
        const float y = area.list.y + (area.list.height - bar) * scroll_ / (content - area.list.height);
        DrawRectangleRounded({area.list.x + area.list.width - 6.0f, y + 6.0f, 3.0f, bar - 12.0f}, 1.0f, 4, Fade(kAccent, 0.7f));
    }
    if (visible_.empty()) {
        fonts_.drawCentered("Sin resultados", area.list.x + area.list.width / 2.0f, area.list.y + 30.0f, 20.0f, kMuted);
    }

    panel(area.card, kPanel);
    if (!visible_.empty()) drawCard(area);

    fonts_.draw("Flechas: elegir y cambiar categoría      Enter: viajar      Esc: volver", kMargin,
                static_cast<float>(GetScreenHeight()) - 42.0f, 17.0f, kMuted);
}

void DestinationMenu::drawCard(const Layout& area) const {
    const Destination& d = destinations_[static_cast<std::size_t>(selected())];
    const float x = area.card.x + kPadding;
    const float width = area.card.width - 2.0f * kPadding;
    float y = area.card.y + 16.0f;

    // Nombres largos: reduce el tamaño hasta que quepan.
    float titleSize = 32.0f;
    while (titleSize > 20.0f && fonts_.width(d.name.c_str(), titleSize, true) > width) titleSize -= 1.0f;
    fonts_.draw(d.name.c_str(), x, y, titleSize, kText, true);
    y += 40.0f;
    fonts_.draw(d.category.c_str(), x, y, 17.0f, kAccent);
    const bool observed = d.evidence == Evidence::Observed;
    const char* backing = observed ? "OBSERVADO" : d.evidence == Evidence::Theoretical ? "TEÓRICO" : "LICENCIA DEL JUEGO";
    const Color backingColor = observed ? kObserved : d.evidence == Evidence::Theoretical ? kAccent : kWarning;
    const float badge = x + fonts_.width(d.category.c_str(), 17.0f) + 14.0f;
    const float badgeWidth = fonts_.width(backing, 14.0f, true) + 18.0f;
    DrawRectangleRounded({badge, y - 1.0f, badgeWidth, 21.0f}, 0.5f, 6, Fade(backingColor, 0.25f));
    fonts_.draw(backing, badge + 9.0f, y + 2.0f, 14.0f, backingColor, true);
    y += 32.0f;

    BeginScissorMode(static_cast<int>(area.card.x), static_cast<int>(y), static_cast<int>(area.card.width),
                     static_cast<int>(area.travel.y - y - 6.0f));
    for (const std::string& line : card_.description) {
        fonts_.draw(line.c_str(), x, y, 18.0f, kText);
        y += 23.0f;
    }
    y += 10.0f;
    if (d.scene.type != SceneType::Free && !isScenario(d.scene.type)) {
        const struct {
            const char* label;
            const Quantity& value;
        } rows[] = {{"Distancia", d.distance}, {"Masa", d.mass}, {"Radio", d.radius}};
        for (const auto& row : rows) {
            fonts_.draw(row.label, x, y, 17.0f, kMuted);
            fonts_.draw(row.value.known ? row.value.text.c_str() : "Sin dato verificado", x + 84.0f, y, 17.0f,
                        row.value.known ? kText : kMuted);
            y += 24.0f;
        }
        y += 8.0f;
    }
    for (const std::string& line : card_.note) {
        fonts_.draw(line.c_str(), x, y, 16.0f, kWarning);
        y += 20.0f;
    }
    y += 8.0f;
    for (const std::string& line : card_.sources) {
        fonts_.draw(line.c_str(), x, y, 14.0f, kMuted);
        y += 18.0f;
    }
    EndScissorMode();

    const bool hover = CheckCollisionPointRec(GetMousePosition(), area.travel);
    panel(area.travel, hover ? ColorBrightness(kSelected, 0.2f) : kSelected);
    fonts_.drawCentered("Viajar", area.travel.x + area.travel.width / 2.0f, area.travel.y + 12.0f, 23.0f, kText, true);
}
