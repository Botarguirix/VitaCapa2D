// Registro en un archivo, escrito por un hilo aparte. Cada línea de rendimiento o error dice qué limita: [CPU-bound], [GPU-bound]...
#pragma once
#include <cstdint>
void logOpen(const char* path);
void logClose();
void logRelease();   // llámala cuando termine tu carga: el registro puede ir a la tarjeta
void logLine(const char* lvl, const char* fmt, ...);
uint64_t logNowUs();
#define LOGI(...) logLine("I", __VA_ARGS__)
#define LOGE(...) logLine("E", __VA_ARGS__)
#define LOGP(...) logLine("P", __VA_ARGS__)
