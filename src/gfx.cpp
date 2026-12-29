#include "gfx.h"
#include "log.h"
#include <vitaGL.h>
#include <png.h>
#include <psp2/display.h>
#include <psp2/kernel/sysmem.h>
#include <cstring>
#include <string>
#include <cstdio>
#include <vector>

#ifdef VGL_INIT_MARKS
extern "C" uint64_t vgl_init_marks[8];
extern "C" uint64_t vgl_mem_marks[12];  // marcas añadidas a nuestra copia de vitaGL (vitagl/)
#endif

namespace gfx {
struct Target { GLuint fbo; GfxTexture tex; };
}

namespace {
const unsigned MAXV = 196608;  // 3,75 MiB de vértices por frame
std::vector<GfxVertex> g_buf;
const GfxTexture* g_tex = nullptr;
Blend g_blend = Blend::Alpha;
bool g_quads = true;
unsigned g_start = 0, g_count = 0;
unsigned g_calls = 0, g_verts = 0, g_lastCalls = 0, g_lastVerts = 0;
size_t g_texBytes = 0;
int g_tw = 960, g_th = 544;
float g_clear[3] = {0, 0, 0};

void applyBlend(Blend b) {
    switch (b) {
    case Blend::Alpha:    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); break;
    case Blend::Add:      glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); break;
    case Blend::Multiply: glEnable(GL_BLEND); glBlendFunc(GL_DST_COLOR, GL_ZERO); break;
    case Blend::None:     glDisable(GL_BLEND); break;
    }
}

void drawPending() {
    if (!g_count) return;
    const GfxVertex* v = g_buf.data() + g_start;
    if (g_tex) { glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, g_tex->id); glEnableClientState(GL_TEXTURE_COORD_ARRAY); }
    else       { glDisable(GL_TEXTURE_2D); glDisableClientState(GL_TEXTURE_COORD_ARRAY); }
    applyBlend(g_blend);
    glVertexPointer(2, GL_FLOAT, sizeof(GfxVertex), &v->x);
    if (g_tex) glTexCoordPointer(2, GL_FLOAT, sizeof(GfxVertex), &v->u);
    glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(GfxVertex), &v->rgba);
    uint64_t td = logNowUs();
    glDrawArrays(g_quads ? GL_QUADS : GL_TRIANGLES, 0, g_count);
    td = logNowUs() - td;
    if (td > 20000)   // primera combinación de estado → vitaGL compila (o lee de la caché) el shader de función fija
        LOGP("[CPU-bound] glDrawArrays lento: %.1f ms (textura %s, mezcla %d, %u vértices)", td / 1e3, g_tex ? "sí" : "no",
             (int)g_blend, g_count);
    g_calls++; g_verts += g_count;
}

void setProjection(int w, int h, bool flipY) {
    g_tw = w; g_th = h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    if (flipY) glOrtho(0, w, 0, h, -1, 1); else glOrtho(0, w, h, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
}
}  // namespace

static unsigned g_texCreated = 0;
static bool g_dxt = false;
static size_t g_texStored = 0;
namespace gfx {
unsigned texturesCreated() { return g_texCreated; }
bool init(int ramMiB) {
    uint64_t t0 = logNowUs();
    // El recolector de vitaGL (prioridad normal, cualquier núcleo) puede quedar detrás de tus hilos del núcleo 1: el
    // primer dibujo con textura llegó a esperar 1,87 s. Por eso va al núcleo 2.
    vglSetupGarbageCollector(0x10000100, 0x40000 /* núcleo 2 */);
    // Reservar RAM cuesta ~17 ms por MiB (172 MiB, 3,06 s): se reserva solo lo
    // pedido, y PHYCONT/CDLG quedan fuera.
    if (ramMiB < 16) ramMiB = 16;
    SceKernelFreeMemorySizeInfo fm = {}; fm.size = sizeof fm;
    sceKernelGetFreeMemorySize(&fm);
    int ramThreshold = fm.size_user > ramMiB * 1048576 ? fm.size_user - ramMiB * 1048576 : 16 * 1048576;
    vglInitWithCustomThreshold(0, 960, 544, ramThreshold, 0, fm.size_phycont, 0x8C6000 /* sin pool CDLG */,
                               SCE_GXM_MULTISAMPLE_NONE);
    LOGP("gfx: vglInitExtended %.0f ms", (logNowUs() - t0) / 1e3);
#ifdef VGL_INIT_MARKS
    {   // tiempos por paso (marcas añadidas a nuestra copia de vitaGL, vitagl/)
        static const char* n[] = {"carpetas de caché", "init_gxm", "pools de memoria", "contexto gxm", "superficies de pantalla",
                                  "shaders internos", "resto"};
        for (int i = 1; i < 8; i++)
            if (vgl_init_marks[i] && vgl_init_marks[i - 1])
                LOGP("gfx: vglInit · %s %.0f ms", n[i - 1], (vgl_init_marks[i] - vgl_init_marks[i - 1]) / 1e3);
        // dentro de vgl_mem_init: reservar, mapear para la GPU y montar el heap de cada pool
        static const char* pn[] = {"VRAM", "RAM", "PHYCONT", "CDLG"};
        uint64_t prev = vgl_init_marks[2];
        for (int p = 0; p < 4; p++) {
            uint64_t a = vgl_mem_marks[p * 3], m = vgl_mem_marks[p * 3 + 1], h = vgl_mem_marks[p * 3 + 2];
            if (!a) continue;
            LOGP("gfx: vgl_mem_init · %s: reservar %.0f ms", pn[p], (a - prev) / 1e3);
            prev = a;
        }
        for (int p = 0; p < 4; p++) {
            uint64_t m = vgl_mem_marks[p * 3 + 1], h = vgl_mem_marks[p * 3 + 2];
            if (!m) continue;
            LOGP("gfx: vgl_mem_init · %s: mapear para la GPU %.0f ms, heap %.0f ms", pn[p], (m - prev) / 1e3, (h - m) / 1e3);
            prev = h;
        }
    }
#endif
    vglWaitVblankStart(GL_TRUE);   // vitaGL espera la sincronía en el swap; main ya no espera otra vez
    g_buf.resize(MAXV);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE);
    glEnableClientState(GL_VERTEX_ARRAY); glEnableClientState(GL_COLOR_ARRAY);
    setProjection(960, 544, false);
    LOGI("gfx: vitaGL, lote de %u vértices por frame", MAXV);
    return true;
}

void setClearColor(float r, float g, float b) { g_clear[0] = r; g_clear[1] = g; g_clear[2] = b; }

void beginFrame() {
    g_lastCalls = g_calls; g_lastVerts = g_verts; g_calls = g_verts = 0;
    g_start = g_count = 0; g_tex = nullptr;
    // Un rectángulo del lote en vez de glClear: en Vita3K glClear no pintaba nada y quedaba el fotograma anterior. Cuesta lo mismo.
    const uint32_t c = 0xFF000000u | (uint32_t)(g_clear[2] * 255 + .5f) << 16 | (uint32_t)(g_clear[1] * 255 + .5f) << 8 | (uint32_t)(g_clear[0] * 255 + .5f);
    const float w = g_tw, h = g_th;
    if (GfxVertex* v = reserve(nullptr, Blend::None, 4, true)) { v[0] = {0, 0, 0, 0, c}; v[1] = {w, 0, 0, 0, c}; v[2] = {w, h, 0, 0, c}; v[3] = {0, h, 0, 0, c}; }
}

void flush() { drawPending(); g_start += g_count; g_count = 0; }

static std::string g_shot;
void saveScreen(const char* path) { g_shot = path; }
static void writeShot() {
    static std::vector<uint8_t> px(960 * 544 * 4), out(54 + 960 * 544 * 3);
    glFinish();
    glReadPixels(0, 0, 960, 544, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    memset(out.data(), 0, 54);
    const uint32_t size = out.size(), off = 54, hdr = 40, w = 960, h = 544;
    out[0] = 'B'; out[1] = 'M'; memcpy(&out[2], &size, 4); memcpy(&out[10], &off, 4); memcpy(&out[14], &hdr, 4);
    memcpy(&out[18], &w, 4); memcpy(&out[22], &h, 4); out[26] = 1; out[28] = 24;
    for (size_t i = 0; i < 960 * 544; i++) { out[54 + i * 3] = px[i * 4 + 2]; out[55 + i * 3] = px[i * 4 + 1]; out[56 + i * 3] = px[i * 4]; }
    if (FILE* f = fopen(g_shot.c_str(), "wb")) { fwrite(out.data(), 1, out.size(), f); fclose(f); LOGI("captura: %s", g_shot.c_str()); }
    g_shot.clear();
}
static std::string g_recPath; static float g_recFrom = -1, g_recEvery = 0; static int g_recMax = 0;
void record(const char* path, float from, float every, int frames) { g_recPath = path; g_recFrom = from; g_recEvery = every; g_recMax = frames; }
static void stepRecord() {   // solo pruebas
    static std::vector<uint16_t> film; static std::vector<uint8_t> px; static int n = 0; static uint64_t t0 = 0, last = 0;
    const size_t F = 480 * 272; const uint64_t now = logNowUs(); if (!t0) t0 = now;
    if ((now - t0) / 1e6f < g_recFrom || (n && (now - last) / 1e6f < g_recEvery)) return;
    if (!n) { film.resize(F * g_recMax); px.resize(960 * 544 * 4); LOGI("grabacion: empieza"); }
    last = now; glFinish(); glReadPixels(0, 0, 960, 544, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    uint16_t* o = &film[F * n];
    for (int y = 0; y < 272; y++) for (int x = 0; x < 480; x++) { const uint8_t* q = &px[((543 - y * 2) * 960 + x * 2) * 4]; *o++ = (q[0] >> 3) << 11 | (q[1] >> 2) << 5 | q[2] >> 3; }
    if (++n < g_recMax) return;
    LOGI("grabacion: %d fotogramas en %.2f s", n, (logNowUs() - t0) / 1e6f - g_recFrom);
    if (FILE* f = fopen(g_recPath.c_str(), "wb")) { fwrite(film.data(), 2, film.size(), f); fclose(f); LOGI("grabacion: guardada"); }
    std::vector<uint16_t>().swap(film); g_recMax = 0;
}
void endFrame() {
    flush();
    if (g_recMax) stepRecord();
    if (!g_shot.empty()) writeShot();
    vglSwapBuffers(GL_FALSE);
}

GfxVertex* reserve(const GfxTexture* tex, Blend b, unsigned n, bool quads) {
    if (g_start + g_count + n > MAXV) { flush(); static int told = 0; if (told++ < 20) LOGE("[CPU-bound] lote lleno: %u vértices en un frame", MAXV); return nullptr; }
    if (tex != g_tex || b != g_blend || quads != g_quads) { flush(); g_tex = tex; g_blend = b; g_quads = quads; }
    GfxVertex* v = g_buf.data() + g_start + g_count;
    g_count += n;
    return v;
}

GfxTexture* createTexture(int w, int h, const void* rgba) {
    GfxTexture* t = new GfxTexture;
    t->w = w; t->h = h;
    glGenTextures(1, &t->id);
    glBindTexture(GL_TEXTURE_2D, t->id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    // DXT5: vitaGL comprime al vuelo si el formato interno es S3TC . Solo con datos, w y h
    // múltiplos de 4 (los destinos de dibujo y las texturas que se rellenan por partes van siempre en RGBA).
    bool dx = g_dxt && rgba && !(w & 3) && !(h & 3);
    glTexImage2D(GL_TEXTURE_2D, 0, dx ? GL_COMPRESSED_RGBA_S3TC_DXT5_EXT : GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    t->dxt = dx;
    g_texBytes += (size_t)w * h * 4;
    g_texStored += (size_t)w * h * (dx ? 1 : 4);
    g_texCreated++;
    g_tex = nullptr;  // el lote debe volver a enlazar
    return t;
}

GfxTexture* createTextureDxt5(int w, int h, const void* blocks) {
    GfxTexture* t = new GfxTexture;
    t->w = w; t->h = h; t->dxt = true;
    glGenTextures(1, &t->id);
    glBindTexture(GL_TEXTURE_2D, t->id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glCompressedTexImage2D(GL_TEXTURE_2D, 0, GL_COMPRESSED_RGBA_S3TC_DXT5_EXT, w, h, 0, w * h, blocks);
    g_texBytes += (size_t)w * h * 4;
    g_texStored += (size_t)w * h;
    g_texCreated++;
    g_tex = nullptr;
    return t;
}

bool decodePng(const uint8_t* data, size_t size, int& w, int& h, std::vector<uint8_t>& rgba) {
    png_image img; memset(&img, 0, sizeof img); img.version = PNG_IMAGE_VERSION;
    if (!png_image_begin_read_from_memory(&img, data, size)) return false;
    img.format = PNG_FORMAT_RGBA;
    rgba.resize(PNG_IMAGE_SIZE(img));
    if (!png_image_finish_read(&img, nullptr, rgba.data(), 0, nullptr)) { png_image_free(&img); return false; }
    w = img.width; h = img.height;
    return true;
}

GfxTexture* loadPng(const uint8_t* data, size_t size) {
    png_image img; memset(&img, 0, sizeof img); img.version = PNG_IMAGE_VERSION;
    if (!png_image_begin_read_from_memory(&img, data, size)) return nullptr;
    img.format = PNG_FORMAT_RGBA;
    std::vector<uint8_t> px(PNG_IMAGE_SIZE(img));
    if (!png_image_finish_read(&img, nullptr, px.data(), 0, nullptr)) { png_image_free(&img); return nullptr; }
    return createTexture(img.width, img.height, px.data());
}

void updateTexture(GfxTexture* t, int x, int y, int w, int h, const void* rgba) {
    flush();
    glBindTexture(GL_TEXTURE_2D, t->id);
    glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, w, h, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    g_tex = nullptr;
}

void destroyTexture(GfxTexture* t) {
    if (!t) return;
    flush();
    glDeleteTextures(1, &t->id);
    g_texBytes -= (size_t)t->w * t->h * 4;
    g_texStored -= (size_t)t->w * t->h * (t->dxt ? 1 : 4);
    delete t;
}

Target* createTarget(int w, int h) {
    Target* t = new Target;
    GfxTexture* tx = createTexture(w, h, nullptr);
    t->tex = *tx; delete tx;
    glGenFramebuffers(1, &t->fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, t->fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t->tex.id, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return t;
}
GfxTexture* targetTexture(Target* t) { return &t->tex; }
void bindTarget(Target* t) {
    static Target* current = nullptr;
    static bool first = true;
    if (!first && t == current) return;   // mismo destino: no vaciar el lote
    first = false; current = t;
    flush();
    glBindFramebuffer(GL_FRAMEBUFFER, t ? t->fbo : 0);
    // Con esta proyección, la fila de arriba del dibujo es la primera de la textura: no hay que girarla al usarla.
    if (t) setProjection(t->tex.w, t->tex.h, true); else setProjection(960, 544, false);
}

unsigned drawCalls() { return g_lastCalls; }
unsigned vertices() { return g_lastVerts; }
size_t textureBytes() { return g_texBytes; }
size_t textureBytesStored() { return g_texStored; }
void setDxt(bool on) { g_dxt = on; }
bool dxt() { return g_dxt; }
Pools pools() {
    Pools p;
    p.vramTotal = vglMemTotal(VGL_MEM_VRAM); p.vramFree = vglMemFree(VGL_MEM_VRAM);
    p.ramTotal = vglMemTotal(VGL_MEM_RAM); p.ramFree = vglMemFree(VGL_MEM_RAM);
    p.phyTotal = vglMemTotal(VGL_MEM_PHYCONT); p.phyFree = vglMemFree(VGL_MEM_PHYCONT);
    p.cdlgTotal = vglMemTotal(VGL_MEM_BUDGET); p.cdlgFree = vglMemFree(VGL_MEM_BUDGET);
    return p;
}
void logPools(const char* when) {
    Pools p = pools();
    const double M = 1048576.0;
    LOGP("pools de vitaGL %s: VRAM %.1f/%.1f MiB libres | RAM %.1f/%.1f | PHYCONT %.1f/%.1f | CDLG %.1f/%.1f | texturas %.1f MiB (%.1f en memoria%s)",
         when, p.vramFree / M, p.vramTotal / M, p.ramFree / M, p.ramTotal / M, p.phyFree / M, p.phyTotal / M, p.cdlgFree / M,
         p.cdlgTotal / M, g_texBytes / M, g_texStored / M, g_dxt ? ", DXT5" : "");
}
}  // namespace gfx
