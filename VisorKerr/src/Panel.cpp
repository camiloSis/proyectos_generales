#include "Panel.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <format>

namespace {

constexpr float kAncho = 345.0f;
constexpr double kKmPorMasaSolar = 1.4766;  // G M / c^2 del Sol
constexpr double kKmPorUa = 1.495979e8;

void ayuda(const char* texto) {
    if (!ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) return;
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 24);
    ImGui::TextUnformatted(texto);
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
}

// Deslizador de un parámetro, con los límites y la ayuda de su ajuste. Ctrl+clic permite escribir.
bool deslizar(Parametros& p, const char* nombre, const char* etiqueta, const char* formato, ImGuiSliderFlags opciones = 0) {
    const Ajuste& a = ajuste(nombre);
    bool cambio = ImGui::SliderFloat(etiqueta, &(p.*a.valor), a.minimo, a.maximo, formato, opciones | ImGuiSliderFlags_AlwaysClamp);
    ayuda(a.ayuda);
    return cambio;
}

std::string enUnidades(double km) {
    if (km > 0.1 * kKmPorUa) return std::format("{:.3g} UA", km / kKmPorUa);
    return std::format("{:.4g} km", km);
}

void fila(const char* nombre, const std::string& valor) {
    ImGui::TextDisabled("%s", nombre);
    ImGui::SameLine(ImGui::GetFontSize() * 6);
    ImGui::TextUnformatted(valor.c_str());
}

constexpr ImGuiWindowFlags kFija = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse;
constexpr ImGuiWindowFlags kSoloTexto = kFija | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize |
                                        ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoFocusOnAppearing;

}  // namespace

Panel::Panel(Ventana& ventana) {
    ImGui::CreateContext();
    // true: ImGui se cuelga de los avisos de GLFW y sigue llamando a los que ya puso Ventana.
    ImGui_ImplGlfw_InitForOpenGL(ventana.id(), true);
    ImGui_ImplOpenGL3_Init("#version 330 core");
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;  // no dejar un imgui.ini en la carpeta desde donde se abra
    io.Fonts->AddFontDefaultVector();
    ImGui::StyleColorsDark();
    ImGuiStyle& estilo = ImGui::GetStyle();
    float escala = ImGui_ImplGlfw_GetContentScaleForWindow(ventana.id());
    estilo.FontSizeBase = 15.0f;
    estilo.WindowRounding = estilo.FrameRounding = estilo.GrabRounding = 4.0f;
    estilo.ScaleAllSizes(escala);
    estilo.FontScaleDpi = escala;
    estilo.Colors[ImGuiCol_WindowBg].w = 0.88f;
}

Panel::~Panel() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

bool Panel::usaRaton() const { return ImGui::GetIO().WantCaptureMouse; }
bool Panel::usaTeclado() const { return ImGui::GetIO().WantCaptureKeyboard; }

void Panel::avisar(std::string texto) {
    aviso_ = std::move(texto);
    avisoHasta_ = ImGui::GetTime() + 6;
}

Panel::Pedido Panel::dibujar(Parametros& parametros, Camara& camara, const Exportador& exportador) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    Pedido pedido;
    if (!exportador.activo()) reproducir(parametros, camara);
    if (visible_) {
        lecturas(parametros, camara);
        ImGui::BeginDisabled(exportador.activo());
        controles(parametros, camara, pedido);
        ImGui::EndDisabled();
    }
    if (exportador.activo()) avance(exportador, pedido);
    mensajes();
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    return pedido;
}

void Panel::lecturas(const Parametros& p, const Camara& camara) const {
    float horizonte = radioHorizonte(p.giro, p.carga), r = camara.radio(p.giro);
    double km = kKmPorMasaSolar * p.masa;
    ImGui::SetNextWindowPos({10, 10});
    ImGui::Begin("Lecturas", nullptr, kSoloTexto);
    ImGui::TextUnformatted(horizonte > 0 ? "Agujero negro" : "Singularidad desnuda");
    ImGui::Separator();
    fila("FPS", std::format("{:.0f}", ImGui::GetIO().Framerate));
    fila("Distancia", std::format("{:.2f} M", camara.distancia()));
    fila("", enUnidades(camara.distancia() * km));
    fila("r / r+", horizonte > 0 ? std::format("{:.2f}", r / horizonte) : "sin horizonte");
    if (horizonte > 0) fila("r+", enUnidades(horizonte * km));
    ImGui::TextDisabled("F1 oculta la interfaz");
    ImGui::End();
}

void Panel::controles(Parametros& p, Camara& camara, Pedido& pedido) {
    const ImGuiViewport* vista = ImGui::GetMainViewport();
    float ancho = std::min(kAncho * ImGui::GetStyle().FontScaleDpi, vista->WorkSize.x);
    ImGui::SetNextWindowPos({vista->WorkPos.x + vista->WorkSize.x, vista->WorkPos.y}, ImGuiCond_Always, {1, 0});
    ImGui::SetNextWindowSizeConstraints({ancho, 0}, {ancho, vista->WorkSize.y});
    ImGui::Begin("Controles", nullptr, kFija | ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::PushItemWidth(ImGui::GetFontSize() * 10);

    if (ImGui::CollapsingHeader("Agujero negro", ImGuiTreeNodeFlags_DefaultOpen)) {
        struct Predefinido {
            const char* nombre;
            float giro;
        };
        float mitad = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) / 2;
        bool cambio = false;
        constexpr Predefinido kPredefinidos[] = {{"Schwarzschild", 0}, {"Kerr 0.9", 0.9f}, {"Casi extremo 0.998", 0.998f}, {"Desnuda 1.183", 1.183f}};
        for (int i = 0; i < 4; i++) {
            if (i % 2) ImGui::SameLine();
            if (ImGui::Button(kPredefinidos[i].nombre, {mitad, 0})) {
                p.giro = kPredefinidos[i].giro;
                p.carga = 0;
                cambio = true;
            }
        }
        cambio |= deslizar(p, "giro", "Giro a", "%.3f");
        cambio |= deslizar(p, "carga", "Carga Q", "%.3f");
        deslizar(p, "masa", "Masa (soles)", "%.3g", ImGuiSliderFlags_Logarithmic);
        if (cambio) camara.alejarDelHorizonte(p);
    }
    if (ImGui::CollapsingHeader("Disco", ImGuiTreeNodeFlags_DefaultOpen)) {
        deslizar(p, "disco_opacidad", "Opacidad", "%.2f");
        deslizar(p, "disco_exterior", "Radio exterior", "%.1f");
        // Con horizonte el borde interior no se elige: es la última órbita estable.
        ImGui::BeginDisabled(radioHorizonte(p.giro, p.carga) > 0);
        deslizar(p, "disco_interior_desnuda", "Radio interior", "%.2f");
        ImGui::EndDisabled();
        deslizar(p, "disco_temperatura", "Temperatura", "%.0f K");
        if (p.carga > 0) ImGui::TextWrapped("Con carga, las órbitas del disco son una aproximación.");
    }
    if (ImGui::CollapsingHeader("Cámara", ImGuiTreeNodeFlags_DefaultOpen)) seccionCamara(p, camara);
    if (ImGui::CollapsingHeader("Calidad", ImGuiTreeNodeFlags_DefaultOpen)) {
        deslizar(p, "escala", "Escala interna", "%.2f");
        deslizar(p, "calidad", "Paso h0", "%.3f");
        deslizar(p, "pasos", "Tope de pasos", "%.0f");
    }
    if (ImGui::CollapsingHeader("Depuración")) {
        int modo = static_cast<int>(std::lround(p.modo));
        if (ImGui::Combo("Mostrar", &modo, "Imagen normal\0Número de pasos\0Error de H\0Cuadrícula\0")) p.modo = static_cast<float>(modo);
        if (modo == 1) ImGui::TextWrapped("Azul: pocos pasos. Rojo: la mitad del tope o más.");
        if (modo == 2) ImGui::TextWrapped("Azul: 1e-7 o menos. Rojo: 1e-3 o más. Negro: la sombra.");
        if (modo == 1 || modo == 2) ImGui::TextWrapped("Magenta: se acabaron los pasos. Blanco: chocó con el anillo.");
        if (modo == 3) ImGui::TextWrapped("Líneas cada 15 grados. En negativo, el otro lado del anillo.");
        pedido.recargar = ImGui::Button("Recargar shaders (F5)");
    }
    if (ImGui::CollapsingHeader("Archivo", ImGuiTreeNodeFlags_DefaultOpen)) {
        pedido.capturar = ImGui::Button("Capturar");
        ayuda("Guarda un PNG del tamaño de la ventana, a resolución completa y sin la interfaz, en la carpeta desde donde se abrió el programa.");
        ImGui::SameLine();
        if (ImGui::Button("Restablecer")) {
            p = Parametros();
            camara.colocar(p);
        }
        ayuda("Vuelve a los valores iniciales, también en la cámara.");
        seccionArchivo(p, camara);
    }
    if (ImGui::CollapsingHeader("Exportar")) seccionExportar(p, pedido);
    if (ImGui::CollapsingHeader("Recorrido")) seccionRecorrido(p, camara, pedido);
    ImGui::PopItemWidth();
    ImGui::End();
}

void Panel::seccionCamara(Parametros& p, Camara& camara) {
    // La cámara también se mueve con el teclado: primero se copia a los parámetros dónde está.
    camara.anotar(p);
    bool cambio = deslizar(p, "distancia", "Distancia", "%.2f M", ImGuiSliderFlags_Logarithmic);
    cambio |= deslizar(p, "altura", "Altura", "%.1f°");
    cambio |= deslizar(p, "vuelta", "Vuelta", "%.1f°");
    if (ImGui::Button("Mirar al agujero")) {
        p.desvio = p.cabeceo = 0;
        cambio = true;
    }
    if (cambio) camara.colocar(p);
    Vec3 x = camara.posicion();
    ImGui::TextDisabled("x %.2f   y %.2f   z %.2f", x.x, x.y, x.z);
    deslizar(p, "campo", "Campo de visión", "%.0f°");
}

template <typename Guardar, typename Cargar>
void Panel::guardarYCargar(char (&nombre)[256], Guardar guardar, Cargar cargar) {
    ImGui::PushID(nombre);
    ImGui::InputText("##archivo", nombre, sizeof nombre);
    ayuda("Archivo de texto con líneas clave=valor.");
    ImGui::SameLine();
    bool quiereGuardar = ImGui::Button("Guardar");
    ImGui::SameLine();
    bool quiereCargar = ImGui::Button("Cargar");
    ImGui::PopID();
    if (!quiereGuardar && !quiereCargar) return;
    try {
        if (quiereGuardar) guardar();
        else cargar();
        avisar((quiereGuardar ? "Guardado " : "Cargado ") + std::filesystem::absolute(nombre).string());
    } catch (const std::exception& e) {
        avisar(std::string("Error: ") + e.what());
    }
}

void Panel::seccionArchivo(Parametros& p, Camara& camara) {
    guardarYCargar(
        archivo_,
        [&] {
            camara.anotar(p);
            guardarParametros(p, archivo_);
        },
        [&] {
            p = cargarParametros(archivo_);
            camara.colocar(p);
        });
}

namespace {

struct Tamano {
    int ancho, alto;
};
constexpr Tamano kTamanos[] = {{0, 0}, {1920, 1080}, {3840, 2160}, {7680, 4320}};
constexpr int kFps[] = {30, 60};

}  // namespace

void Panel::seccionExportar(Parametros& p, Pedido& pedido) {
    ImGui::Combo("Tamaño", &tamano_, "Como la ventana\0" "1920 x 1080\0" "3840 x 2160 (4K)\0" "7680 x 4320 (8K)\0");
    ayuda("De la imagen y del video.");
    deslizar(p, "muestras", "Muestras", "%.0f por lado");
    pedido.imagen = ImGui::Button("Exportar imagen");
    pedido.ancho = kTamanos[tamano_].ancho;
    pedido.alto = kTamanos[tamano_].alto;
}

void Panel::seccionRecorrido(Parametros& p, Camara& camara, Pedido& pedido) {
    auto& puntos = recorrido_.puntos;
    if (puntos.empty()) ImGui::TextWrapped("Coloca la cámara y agrega un punto; muévela y agrega otro. El video los une con una curva suave.");
    int borrar = -1;
    for (int i = 0; i < static_cast<int>(puntos.size()); i++) {
        const Parametros& q = puntos[i].parametros;
        ImGui::PushID(i);
        if (ImGui::SmallButton("Ir")) {
            p = q;
            camara.colocar(p);
            reproduccion_ = -1;
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Quitar")) borrar = i;
        ImGui::SameLine();
        ImGui::Text("%.1f s: giro %.3f, %.1f M", puntos[i].segundo, q.giro, q.distancia);
        ImGui::PopID();
    }
    if (borrar >= 0) {
        puntos.erase(puntos.begin() + borrar);
        // El recorrido siempre empieza en 0.
        if (!puntos.empty()) {
            float inicio = puntos.front().segundo;
            for (Recorrido::Punto& punto : puntos) punto.segundo -= inicio;
        }
        reproduccion_ = -1;
    }
    ImGui::SliderFloat("Tramo", &tramo_, 0.5f, 20, "%.1f s", ImGuiSliderFlags_AlwaysClamp);
    ayuda("Segundos entre el último punto y el que se agregue.");
    if (ImGui::Button("Agregar punto")) {
        camara.anotar(p);
        puntos.push_back({puntos.empty() ? 0 : puntos.back().segundo + tramo_, p});
    }
    ayuda("Guarda la cámara y también los demás valores: el giro o el disco pueden cambiar durante el video.");
    ImGui::SameLine();
    ImGui::BeginDisabled(puntos.size() < 2);
    if (ImGui::Button(reproduccion_ < 0 ? "Reproducir" : "Detener")) reproduccion_ = reproduccion_ < 0 ? 0 : -1;
    ImGui::EndDisabled();
    guardarYCargar(
        archivoRecorrido_, [&] { guardarRecorrido(recorrido_, archivoRecorrido_); },
        [&] {
            recorrido_ = cargarRecorrido(archivoRecorrido_);
            reproduccion_ = -1;
        });
    ImGui::Combo("Cuadros", &fps_, "30 por segundo\0" "60 por segundo\0");
    ImGui::BeginDisabled(puntos.size() < 2);
    pedido.video = ImGui::Button("Exportar video");
    ImGui::EndDisabled();
    ayuda("Con el tamaño y las muestras de Exportar. Guarda los cuadros en una carpeta y los une con ffmpeg.");
    if (pedido.video) {
        reproduccion_ = -1;
        // Las muestras del panel mandan sobre las que hubiera al agregar cada punto.
        for (Recorrido::Punto& punto : puntos) punto.parametros.muestras = p.muestras;
        pedido.ancho = kTamanos[tamano_].ancho;
        pedido.alto = kTamanos[tamano_].alto;
        pedido.fps = kFps[fps_];
    }
}

void Panel::reproducir(Parametros& p, Camara& camara) {
    if (reproduccion_ < 0) return;
    float escala = p.escala;  // se conserva la de la ventana, que se elige por velocidad
    p = recorrido_.en(reproduccion_);
    p.escala = escala;
    camara.colocar(p);
    reproduccion_ += ImGui::GetIO().DeltaTime;
    if (reproduccion_ > recorrido_.duracion()) reproduccion_ = -1;
}

void Panel::avance(const Exportador& exportador, Pedido& pedido) const {
    ImVec2 centro = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(centro, ImGuiCond_Always, {0.5f, 0.5f});
    ImGui::Begin("Exportando", nullptr, kFija | ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::TextUnformatted(exportador.estado().c_str());
    ImGui::ProgressBar(exportador.progreso(), {ImGui::GetFontSize() * 18, 0});
    pedido.cancelar = ImGui::Button("Cancelar");
    ImGui::End();
}

void Panel::mensajes() const {
    bool aviso = !aviso_.empty() && ImGui::GetTime() < avisoHasta_;
    if (!aviso && error_.empty()) return;
    const ImGuiViewport* vista = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos({10, vista->WorkSize.y - 10}, ImGuiCond_Always, {0, 1});
    ImGui::Begin("Mensajes", nullptr, kSoloTexto);
    ImGui::PushTextWrapPos(std::max(200.0f, vista->WorkSize.x - (kAncho + 40) * ImGui::GetStyle().FontScaleDpi));
    if (!error_.empty()) {
        ImGui::TextUnformatted("Los shaders tienen errores; se sigue con los anteriores:");
        ImGui::PushStyleColor(ImGuiCol_Text, {1.0f, 0.55f, 0.5f, 1.0f});
        ImGui::TextUnformatted(error_.c_str());
        ImGui::PopStyleColor();
    }
    if (aviso) ImGui::TextUnformatted(aviso_.c_str());
    ImGui::PopTextWrapPos();
    ImGui::End();
}
