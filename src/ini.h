// Lector y escritor de .ini propio (código propio, sin dependencias).
// Formato: [sección], clave = valor, comentarios con ; o # al principio de línea. Claves y secciones sin distinguir mayúsculas.
#pragma once
#include <map>
#include <string>

// Escribe un archivo de texto sin pedir sitio nuevo si ya existe: encima, y lo que sobra, líneas vacías. Con la tarjeta casi llena, pedir
// sitio por primera vez tarda de 5 a 18 s
bool writeReusing(const char* path, const std::string& text);

class Ini {
public:
    bool load(const char* path);                 // false si no existe o no se puede leer
    bool loadFromMemory(const char* text, size_t len);
    bool save(const char* path) const;           // reescribe el archivo entero (sin comentarios)
    bool has(const std::string& sec, const std::string& key) const;
    std::string get(const std::string& sec, const std::string& key, const std::string& def = "") const;
    int getInt(const std::string& sec, const std::string& key, int def) const;
    float getFloat(const std::string& sec, const std::string& key, float def) const;
    bool getBool(const std::string& sec, const std::string& key, bool def) const;   // 1/0, si/no, true/false, on/off
    void set(const std::string& sec, const std::string& key, const std::string& value);
    size_t size() const;
private:
    static std::string lower(std::string s);
    std::map<std::string, std::map<std::string, std::string>> data_;
};
