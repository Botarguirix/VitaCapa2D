#include "archivos.h"
#include <psp2/io/fcntl.h>

namespace archivos {
static std::string g_base = "app0:datos/";
static Lector g_lector;
void setBase(const std::string& dir) { g_base = dir; }
const std::string& base() { return g_base; }
void setLector(Lector l) { g_lector = l; }

bool read(const std::string& name, std::vector<uint8_t>& out) {
    const std::string n = name.compare(0, 2, "./") == 0 ? name.substr(2) : name;
    if (g_lector) return g_lector(n, out);
    SceUID f = sceIoOpen((g_base + n).c_str(), SCE_O_RDONLY, 0);
    if (f < 0) return false;
    const SceOff size = sceIoLseek(f, 0, SCE_SEEK_END);
    sceIoLseek(f, 0, SCE_SEEK_SET);
    out.resize(size > 0 ? (size_t)size : 0);
    size_t got = 0;
    while (got < out.size()) {
        const int r = sceIoRead(f, out.data() + got, out.size() - got);
        if (r <= 0) break;
        got += r;
    }
    sceIoClose(f);
    return size > 0 && got == out.size();
}
}
