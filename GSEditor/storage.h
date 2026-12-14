// ============================================================
//  storage.h - Rutas y archivos portables (PC, Linux, Android)
//
//  Todo el editor pide rutas RELATIVAS al proyecto ("MiJuego/scenes/main.gscn")
//  y aqui se convierten a la ruta real de cada plataforma.
//
//  En main.cpp, ANTES de incluir este archivo:   #define GS_USE_SDL
//  (sin esa linea usa stdio y "./", util para probar fuera de SDL)
//  Una sola vez al iniciar (despues de SDL_Init):  storage_iniciar();
//
//  En Android los proyectos van en Documents/GSEngine/ (visible desde el
//  administrador de archivos). Si esa carpeta no se puede crear o escribir
//  (falta el permiso), usa la carpeta propia de la app y g_storage_en_documents
//  queda en false, para que la interfaz avise.
// ============================================================
#pragma once
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <string>
#include <sys/stat.h>

#ifdef _WIN32
  #include <direct.h>
  #define GS_MKDIR(p) _mkdir(p)
#else
  #define GS_MKDIR(p) mkdir((p), 0755)
#endif

#ifdef GS_USE_SDL
  #include <SDL2/SDL.h>
#endif

static std::string g_storage_base = "./";   // termina siempre en '/'
static bool        g_storage_cambio = false; // true cuando se creo algo (los paneles se refrescan)
static bool        g_storage_en_documents = false; // Android: true si los proyectos estan en Documents

#ifndef GS_ANDROID_DOCS_PATH
  #define GS_ANDROID_DOCS_PATH "/storage/emulated/0/Documents/GSEngine"
#endif



static bool storage_existe(const std::string& ruta) {
    struct stat st;
    return stat(ruta.c_str(), &st) == 0;
}

static bool storage_es_carpeta(const std::string& ruta) {
    struct stat st;
    return stat(ruta.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

// Crea "a/b/c" y las carpetas que falten. true si al final la carpeta existe.
static bool storage_mkdir(const std::string& ruta) {
    std::string actual;
    for (size_t i = 0; i <= ruta.size(); i++) {
        if (i == ruta.size() || ruta[i] == '/' || ruta[i] == '\\') {
            if (!actual.empty() && actual != ".") {
                if (GS_MKDIR(actual.c_str()) != 0 && errno != EEXIST) return false;
            }
            if (i < ruta.size()) actual += '/';
        } else {
            actual += ruta[i];
        }
    }
    bool ok = storage_es_carpeta(ruta);
    if (ok) g_storage_cambio = true;
    return ok;
}

// true si se puede crear un archivo dentro de la carpeta (comprueba el permiso de verdad).
static bool storage_se_puede_escribir(const std::string& carpeta) {
    std::string prueba = carpeta + "/.gs_escritura";
    FILE* f = std::fopen(prueba.c_str(), "wb");
    if (!f) return false;
    std::fclose(f);
    std::remove(prueba.c_str());
    return true;
}

// Carpeta donde el editor guarda los proyectos.
static std::string storage_ruta_datos() {
#ifdef GS_USE_SDL
  #ifdef __ANDROID__
    // 1) Documents/GSEngine: se ve desde el administrador de archivos
    if (storage_mkdir(GS_ANDROID_DOCS_PATH) && storage_se_puede_escribir(GS_ANDROID_DOCS_PATH)) {
        g_storage_en_documents = true;
        return std::string(GS_ANDROID_DOCS_PATH) + "/";
    }
    // 2) plan B: carpeta propia de la app (no necesita permisos, pero no se ve desde fuera)
    const char* ext = SDL_AndroidGetExternalStoragePath();
    if (ext) return std::string(ext) + "/";
  #endif
    char* pref = SDL_GetPrefPath("GSEngine", "GSEditor");    // carpeta de datos del usuario
    std::string r = pref ? pref : "./";
    if (pref) SDL_free(pref);
    return r;
#else
    return "./";
#endif
}

// `base` solo sirve para pruebas; normalmente se llama sin argumentos.
static void storage_iniciar(const char* base = nullptr) {
    g_storage_base = base ? base : storage_ruta_datos();
    if (g_storage_base.empty() || g_storage_base.back() != '/') g_storage_base += '/';
}

static std::string storage_ruta(const std::string& relativa) {
    return g_storage_base + relativa;
}

// Escribe `tam` bytes en un archivo (lo crea o lo reemplaza).
static bool storage_escribir(const std::string& ruta, const void* datos, size_t tam) {
    bool ok;
#ifdef GS_USE_SDL
    SDL_RWops* f = SDL_RWFromFile(ruta.c_str(), "wb");
    if (!f) return false;
    ok = (SDL_RWwrite(f, datos, 1, tam) == tam);
    SDL_RWclose(f);
#else
    FILE* f = std::fopen(ruta.c_str(), "wb");
    if (!f) return false;
    ok = (std::fwrite(datos, 1, tam, f) == tam);
    std::fclose(f);
#endif
    if (ok) g_storage_cambio = true;
    return ok;
}
