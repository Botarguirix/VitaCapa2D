// De dónde se leen imágenes, sonidos y fuentes. Por defecto, de app0:datos/ (dentro del VPK); se puede cambiar la carpeta o poner un lector
// propio, por ejemplo para leer del paquete de datos de un juego.
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace archivos {
typedef std::function<bool(const std::string& name, std::vector<uint8_t>& out)> Lector;
void setBase(const std::string& dir);      // carpeta, acabada en /
const std::string& base();
void setLector(Lector l);                  // nullptr = volver a la carpeta
bool read(const std::string& name, std::vector<uint8_t>& out);   // admite nombres que empiezan por ./
}
