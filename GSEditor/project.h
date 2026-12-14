// ============================================================
//  project.h - Crear proyectos nuevos
//
//  "Nuevo proyecto" + nombre  ->  carpeta con ese nombre y adentro:
//
//     MiJuego/
//     |-- project.gs            (nombre, codigo del juego, escena principal)
//     |-- scenes/main.gscn      (escena inicial con un "player")
//     |-- images/
//     |-- audio/
//     `-- tilemaps/
//
//  En main.cpp, DESPUES de incluir el core (engine.c, objects.c, scene.c ...):
//      #include "storage.h"
//      #include "project.h"
//  En el bucle, entre NewFrame y Render:   panel_nuevo_proyecto();
// ============================================================
#pragma once
#include <string>
#include <vector>

#include "Imgui/imgui.h"
#include "storage.h"
#include "../GSCore/engine.h"
#include "../GSCore/objects.h"
#include "../GSCore/scene.h"

static std::string g_proyecto_actual;       // nombre del ultimo proyecto creado/abierto

// Quita espacios al principio y al final.
static std::string proyecto_limpiar(const std::string& n) {
    size_t a = n.find_first_not_of(' ');
    if (a == std::string::npos) return "";
    size_t b = n.find_last_not_of(' ');
    return n.substr(a, b - a + 1);
}

// Solo letras (A-Z), numeros, espacio, '-' y '_'. Asi el nombre nunca puede
// salirse de la carpeta de proyectos (no admite '/', '\' ni '..').
static bool proyecto_nombre_valido(const std::string& n, std::string& error) {
    if (n.empty())      { error = "Escribe un nombre para el proyecto."; return false; }
    if (n.size() > 32)  { error = "El nombre es muy largo (maximo 32 letras)."; return false; }
    for (char c : n) {
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                  (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '_';
        if (!ok) {
            error = "El nombre solo puede tener letras sin tildes, numeros, espacio, - y _.";
            return false;
        }
    }
    return true;
}

// Codigo de juego de 4 letras para el header de la ROM ("Mi Juego" -> "MIJU").
static std::string proyecto_codigo_juego(const std::string& n) {
    std::string c;
    for (char ch : n) {
        if (c.size() == 4) break;
        if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
        if ((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9')) c += ch;
    }
    while (c.size() < 4) c += 'X';
    return c;
}

static std::string proyecto_texto_gs(const std::string& nombre) {
    std::string t;
    t += "config_version=1\n\n";
    t += "[application]\n";
    t += "config/name=\"" + nombre + "\"\n";
    t += "config/game_code=\"" + proyecto_codigo_juego(nombre) + "\"\n";
    t += "config/maker_code=\"01\"\n";
    t += "run/main_scene=\"res://scenes/main.gscn\"\n\n";
    t += "[audio]\n";
    t += "default_rate=16384\n";
    return t;
}

// Escena inicial: un objeto "player" en el centro de la pantalla (240x160).
static bool proyecto_escena_inicial(std::vector<uint8_t>& out) {
    static Engine tmp;                       // grande (~20 KB): fuera de la pila
    engine_init(&tmp);
    Object* p = object_create(&tmp, "player", OBJ_FLAG_SPRITE | OBJ_FLAG_COLLIDER, 120, 80, 1);
    if (!p) return false;
    object_set_sprite_size(p, 16, 16);
    object_set_collider_size(p, 16, 16);

    SceneInfo info;
    scene_info_init(&info);
    uint32_t tam = scene_size(&tmp, 1);
    if (tam == 0) return false;
    out.assign(tam, 0);
    int32_t n = scene_save(&tmp, &info, out.data(), tam, 1);   // 1 = con nombres
    if (n <= 0) return false;
    out.resize((size_t)n);
    return true;
}

// Crea el proyecto completo. En caso de fallo, `error` dice por que.
static bool proyecto_crear(const std::string& nombre_escrito, std::string& error) {
    std::string nombre = proyecto_limpiar(nombre_escrito);
    if (!proyecto_nombre_valido(nombre, error)) return false;

    std::string base = storage_ruta(nombre);
    if (storage_existe(base)) {
        error = "Ya existe un proyecto llamado \"" + nombre + "\".";
        return false;
    }

    const char* subcarpetas[] = { "", "/scenes", "/images", "/audio", "/tilemaps" };
    for (const char* s : subcarpetas) {
        if (!storage_mkdir(base + s)) { error = "No se pudo crear la carpeta " + base + s; return false; }
    }

    std::string gs = proyecto_texto_gs(nombre);
    if (!storage_escribir(base + "/project.gs", gs.data(), gs.size())) {
        error = "No se pudo escribir project.gs";
        return false;
    }

    std::vector<uint8_t> escena;
    if (!proyecto_escena_inicial(escena) ||
        !storage_escribir(base + "/scenes/main.gscn", escena.data(), escena.size())) {
        error = "No se pudo crear la escena inicial.";
        return false;
    }

    g_proyecto_actual = nombre;
    return true;
}

// ---- Panel de ImGui ----
static void panel_nuevo_proyecto() {
    static char        nombre[40] = "";
    static std::string mensaje;
    static bool        mensaje_ok = false;

    ImGui::Begin("Nuevo proyecto");
    ImGui::InputTextWithHint("##nombre_proyecto", "Nombre del proyecto", nombre, sizeof(nombre));
    if (ImGui::Button("Crear proyecto")) {
        std::string error;
        if (proyecto_crear(nombre, error)) {
            mensaje = "Proyecto creado: " + proyecto_limpiar(nombre);
            mensaje_ok = true;
            nombre[0] = 0;
        } else {
            mensaje = error;
            mensaje_ok = false;
        }
    }
    if (!mensaje.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, mensaje_ok ? IM_COL32(120, 220, 120, 255)
                                                        : IM_COL32(240, 110, 110, 255));
        ImGui::TextWrapped("%s", mensaje.c_str());
        ImGui::PopStyleColor();
    }
    ImGui::End();
}
