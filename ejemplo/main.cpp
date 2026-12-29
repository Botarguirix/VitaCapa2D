// Ejemplo: sprites, figuras, texto, RenderTexture, mando, táctil, efectos y música, todo con material propio.
#include "../src/archivos.h"
#include "../src/audio.h"
#include "../src/ini.h"
#include "../src/log.h"
#include "../src/sf/Audio.hpp"
#include "../src/sf/Graphics.hpp"
#include "../src/sf/Text.hpp"
#include "../src/sf/Window.hpp"
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <cstdlib>

#define DATA_DIR "ux0:data/vitacapa2d"
int _newlib_heap_size_user = 96 * 1024 * 1024;
// vita-elf-create puede cerrarse si el código acaba muy cerca del segmento de datos: build.sh reintenta con más relleno
extern const char kRelleno[RELLENO * 1024] __attribute__((used)) = {1};

struct Bola { sf::Vector2f p, v; float giro; sf::Color c; };

int main() {
    sceIoMkdir(DATA_DIR, 0777);
    logOpen(DATA_DIR "/registro.log");
    LOGI("VitaCapa2D: ejemplo (relleno %u KiB)", (unsigned)(sizeof kRelleno / 1024));
    Ini cfg; cfg.load(DATA_DIR "/config.ini");
    const int total = std::max(1, std::min(4000, cfg.getInt("ejemplo", "sprites", 300)));
    const float captura = cfg.getFloat("ejemplo", "captura", 0);   // cada cuántos segundos guardar la pantalla en captura.bmp (0 = nunca)

    gfx::init(cfg.getInt("video", "ram_vitagl", 32));
    audio::init();
    sf::RenderWindow win;
    sf::View vista(sf::FloatRect(0, 0, 480, 272));   // píxeles dobles

    sf::Texture tex; sf::Font fuente; sf::SoundBuffer bip; sf::Music musica;
    const bool ok = tex.loadFromFile("bola.png") & fuente.loadFromFile("fuente.ttf") & bip.loadFromFile("bip.wav") & musica.openFromFile("musica.ogg");
    LOGI("datos: %s", ok ? "todos leidos" : "FALTA ALGUNO");
    fuente.setPixel(true);
    sf::Sound sonido(bip); sonido.setVolume(60);
    musica.setLoop(true); musica.setVolume(50); musica.play();
    LOGI("musica: %s", musica.getStatus() == sf::Music::Playing ? "sonando" : "NO SUENA");

    // Mapa pequeño dibujado una vez en una textura
    sf::RenderTexture panel; panel.create(64, 64);
    panel.clear(sf::Color(30, 40, 70));
    sf::CircleShape circ(20); circ.setPosition(sf::Vector2f(4, 4)); circ.setFillColor(sf::Color(240, 190, 70)); panel.draw(circ);
    sf::RectangleShape marca(sf::Vector2f(16, 8)); marca.setPosition(sf::Vector2f(44, 52)); marca.setFillColor(sf::Color(230, 80, 90)); panel.draw(marca);
    panel.display();

    std::vector<Bola> bolas;
    srand(7);
    auto nueva = [](float x, float y) {
        return Bola{{x, y}, {(float)(rand() % 160 - 80), (float)(rand() % 160 - 80)}, (float)(rand() % 360),
                    sf::Color(120 + rand() % 136, 120 + rand() % 136, 120 + rand() % 136)};
    };
    for (int i = 0; i < total; i++) bolas.push_back(nueva(rand() % 460 + 10, rand() % 252 + 10));

    sf::Text titulo("VitaCapa2D", fuente, 16), ayuda("\uE000 sonido   \uE001 musica   \uE008\uE009 mover", fuente, 8), datos("", fuente, 8);
    titulo.setPosition(sf::Vector2f(8, 6)); titulo.setOutlineThickness(1);
    ayuda.setPosition(sf::Vector2f(8, 256)); datos.setPosition(sf::Vector2f(8, 28));
    sf::Vector2f jugador(240, 136);
    sf::Clock reloj, medida, ultima;
    int frames = 0; float peor = 0; bool a0 = false, b0 = false, suena = true;
    // Cada letra nueva se sube al atlas la primera vez que sale y en la Vita puede costar varios fotogramas: se preparan antes
    datos.setString("0123456789. fpsritelamd"); datos.getLocalBounds();
    logRelease();

    for (;;) {
        const float real = reloj.restart().asSeconds(), dt = std::min(real, 0.05f);
        frames++; peor = std::max(peor, real);
        sf::vitainput::poll();
        const bool a = sf::Joystick::isButtonPressed(0, 0), b = sf::Joystick::isButtonPressed(0, 1);
        if (a && !a0) sonido.play();
        if (b && !b0) { suena = !suena; if (suena) musica.play(); else musica.stop(); }
        a0 = a; b0 = b;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Left)) jugador.x -= 120 * dt;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Right)) jugador.x += 120 * dt;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Up)) jugador.y -= 120 * dt;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Down)) jugador.y += 120 * dt;
        float tx, ty;
        if (sf::vitainput::tap(tx, ty)) { bolas.push_back(nueva(tx / 2, ty / 2)); sonido.play(); }
        for (auto& o : bolas) {
            o.p += o.v * dt; o.giro += 90 * dt;
            if (o.p.x < 8 || o.p.x > 472) { o.v.x = -o.v.x; o.p.x = std::max(8.f, std::min(472.f, o.p.x)); }
            if (o.p.y < 8 || o.p.y > 264) { o.v.y = -o.v.y; o.p.y = std::max(8.f, std::min(264.f, o.p.y)); }
        }

        win.clear(sf::Color(18, 20, 32));
        win.setView(vista);
        sf::Sprite s(tex); s.setOrigin(sf::Vector2f(8, 8));
        for (auto& o : bolas) { s.setPosition(o.p); s.setRotation(o.giro); s.setColor(o.c); win.draw(s); }
        sf::Sprite mapa(panel.getTexture()); mapa.setPosition(sf::Vector2f(408, 8)); win.draw(mapa);
        sf::CircleShape anillo(10); anillo.setOrigin(sf::Vector2f(10, 10)); anillo.setPosition(jugador);
        anillo.setFillColor(sf::Color(0, 0, 0, 0)); anillo.setOutlineThickness(2); anillo.setOutlineColor(sf::Color::White); win.draw(anillo);
        win.draw(titulo); win.draw(ayuda); win.draw(datos);
        if (captura > 0 && ultima.getElapsedTime().asSeconds() >= captura) { ultima.restart(); gfx::saveScreen(DATA_DIR "/captura.bmp"); }
        win.display();

        if (medida.getElapsedTime().asSeconds() >= 2) {
            const float fps = frames / medida.restart().asSeconds();
            char l[160]; snprintf(l, sizeof l, "%.1f fps  %u sprites  %u llamadas", fps, (unsigned)bolas.size(), gfx::drawCalls());
            datos.setString(l);
            LOGP("%s, peor frame %.1f ms, mezclador %.0f us, cortes de musica %u", l, peor * 1000, audio::mixCostUs(), audio::underruns());
            frames = 0; peor = 0;
        }
    }
}
