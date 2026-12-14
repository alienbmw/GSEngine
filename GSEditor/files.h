// ============================================================
//  files.h - Panel "Archivos" para el editor (Dear ImGui)
//  Explorador de carpetas con iconos DIBUJADOS (sin imagenes ni fuentes).
//
//  Uso en main.cpp (build unico, igual que tus otros includes):
//      #include "files.h"                   // despues de los includes de ImGui
//      archivos_iniciar();                  // una vez, despues de SDL_Init
//      panel_archivos();                    // dentro del bucle, entre NewFrame y Render
//
//  Usa dirent.h (POSIX): funciona en Android (NDK), Linux y CxxDroid.
// ============================================================
#pragma once
#include <dirent.h>
#include <sys/stat.h>
#include <algorithm>
#include <string>
#include <vector>

#include "storage.h"           // g_storage_cambio: se pone en true al crear carpetas/archivos

struct EntradaArchivo {
    std::string nombre;
    bool        carpeta;
};

static std::string                 g_ruta_raiz;       // de aqui no se sube mas
static std::string                 g_ruta_actual;
static std::string                 g_ruta_cache;
static std::vector<EntradaArchivo> g_entradas;
static std::string                 g_seleccionado;    // archivo elegido (ruta completa)

// Lista una carpeta: primero las carpetas, luego los archivos, ambos por nombre.
static std::vector<EntradaArchivo> listar_carpeta(const std::string& ruta) {
    std::vector<EntradaArchivo> v;
    DIR* d = opendir(ruta.c_str());
    if (!d) return v;
    while (dirent* e = readdir(d)) {
        std::string n = e->d_name;
        if (n == "." || n == "..") continue;
        if (n[0] == '.') continue;                    // oculta archivos ocultos
        struct stat st;
        bool es_dir = (stat((ruta + "/" + n).c_str(), &st) == 0) && S_ISDIR(st.st_mode);
        v.push_back({n, es_dir});
    }
    closedir(d);
    std::sort(v.begin(), v.end(), [](const EntradaArchivo& a, const EntradaArchivo& b) {
        if (a.carpeta != b.carpeta) return a.carpeta;  // carpetas primero
        return a.nombre < b.nombre;
    });
    return v;
}

// ---- Iconos dibujados con formas (escalan con el tamano del texto) ----
static void icono_carpeta(ImDrawList* dl, ImVec2 p, float s, ImU32 col) {
    dl->AddRectFilled(ImVec2(p.x,           p.y + s * 0.12f),
                      ImVec2(p.x + s * 0.45f, p.y + s * 0.40f), col, s * 0.06f);   // pestana
    dl->AddRectFilled(ImVec2(p.x,           p.y + s * 0.28f),
                      ImVec2(p.x + s,       p.y + s * 0.90f), col, s * 0.08f);     // cuerpo
}

static void icono_archivo(ImDrawList* dl, ImVec2 p, float s, ImU32 col) {
    float x0 = p.x + s * 0.12f, x1 = p.x + s * 0.88f;
    float y0 = p.y + s * 0.05f, y1 = p.y + s * 0.95f;
    float c  = s * 0.28f;                                                           // esquina doblada
    ImVec2 pts[5] = { ImVec2(x0, y0), ImVec2(x1 - c, y0), ImVec2(x1, y0 + c),
                      ImVec2(x1, y1), ImVec2(x0, y1) };
    dl->AddConvexPolyFilled(pts, 5, col);
    dl->AddTriangleFilled(ImVec2(x1 - c, y0), ImVec2(x1, y0 + c), ImVec2(x1 - c, y0 + c),
                          IM_COL32(0, 0, 0, 90));
}

// Una sola vez. En Android empieza en la carpeta propia de la app (no pide permisos).
static void archivos_iniciar(const char* ruta_inicial = nullptr) {
    std::string r = ruta_inicial ? ruta_inicial : ".";
    while (r.size() > 1 && r.back() == '/') r.pop_back();     // sin '/' al final
    g_ruta_raiz   = r;
    g_ruta_actual = r;
    g_ruta_cache.clear();
}

static void panel_archivos() {
    ImGui::Begin("Archivos");

    // refrescar la lista cuando cambia la carpeta o cuando se creo algo nuevo
    if (g_storage_cambio) { g_ruta_cache.clear(); g_storage_cambio = false; }
    if (g_ruta_cache != g_ruta_actual) {
        g_entradas   = listar_carpeta(g_ruta_actual);
        g_ruta_cache = g_ruta_actual;
    }

    bool puede_subir = g_ruta_actual != g_ruta_raiz;
    if (!puede_subir) ImGui::BeginDisabled();
    if (ImGui::Button("< Subir")) {
        size_t p = g_ruta_actual.find_last_of('/');
        g_ruta_actual = (p == std::string::npos) ? g_ruta_raiz : g_ruta_actual.substr(0, p);
        if (g_ruta_actual.size() < g_ruta_raiz.size()) g_ruta_actual = g_ruta_raiz;
    }
    if (!puede_subir) ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Refrescar")) g_ruta_cache.clear();       // por si pusiste archivos desde fuera
    ImGui::SameLine();
    ImGui::TextWrapped("%s", g_ruta_actual.c_str());
    ImGui::Separator();

    float s = ImGui::GetTextLineHeight();
    const ImU32 col_carpeta = IM_COL32(240, 190, 70, 255);
    const ImU32 col_archivo = IM_COL32(190, 200, 215, 255);

    if (g_entradas.empty()) ImGui::TextDisabled("(carpeta vacia)");

    std::string ir_a;                                   // carpeta a abrir (despues del bucle)
    for (const EntradaArchivo& e : g_entradas) {
        ImGui::PushID(e.nombre.c_str());

        ImVec2 p = ImGui::GetCursorScreenPos();
        ImGui::Dummy(ImVec2(s, s));                     // reserva el espacio del icono
        if (e.carpeta) icono_carpeta(ImGui::GetWindowDrawList(), p, s, col_carpeta);
        else           icono_archivo(ImGui::GetWindowDrawList(), p, s, col_archivo);
        ImGui::SameLine();

        std::string completa = g_ruta_actual + "/" + e.nombre;
        bool elegido = (!e.carpeta && g_seleccionado == completa);
        if (ImGui::Selectable(e.nombre.c_str(), elegido)) {
            if (e.carpeta) ir_a = completa;             // un toque abre la carpeta
            else           g_seleccionado = completa;   // un toque elige el archivo
        }
        ImGui::PopID();
    }
    if (!ir_a.empty()) g_ruta_actual = ir_a;

    ImGui::Separator();
    ImGui::TextDisabled("Elegido: %s", g_seleccionado.empty() ? "-" : g_seleccionado.c_str());
    ImGui::End();
}
