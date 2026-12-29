#include "Audio.hpp"
#include "../log.h"
#include "../archivos.h"
#include <psp2/io/stat.h>
#include <vector>

namespace sf {
const Time Time::Zero;

Clock::Clock() : start_(logNowUs()) {}
Time Clock::getElapsedTime() const { return Time((int64_t)(logNowUs() - start_)); }
Time Clock::restart() { uint64_t n = logNowUs(); Time t((int64_t)(n - start_)); start_ = n; return t; }

static std::string aacPath(const std::string& n) { return archivos::base() + n.substr(0, n.rfind('.')) + ".aac"; }

bool SoundBuffer::loadFromFile(const std::string& name) {
    std::vector<uint8_t> b;
    if (!archivos::read(name, b)) { LOGE("[I/O] sonido no se puede leer: %s", name.c_str()); return false; }
    return sb_.loadWav(b.data(), b.size());
}

void Sound::play() {
    if (!buf_) return;
    stop();
    voice_ = audio::play(&buf_->native(), vol_ / 100.f, pan_, pitch_);
    startUs_ = logNowUs();
}
SoundSource::Status Sound::getStatus() const {
    if (voice_ < 0 || !buf_) return Stopped;
    // La voz se libera sola al acabar; basta con comparar la duración (ajustada al tono).
    float dur = buf_->getDuration().asSeconds() / (pitch_ > 0 ? pitch_ : 1);
    return (logNowUs() - startUs_) / 1e6f < dur ? Playing : Stopped;
}

bool Music::openFromFile(const std::string& name) {
    name_ = name.compare(0, 2, "./") == 0 ? name.substr(2) : name;
    SceIoStat st;
    return sceIoGetstat(aacPath(name_).c_str(), &st) >= 0 || sceIoGetstat((archivos::base() + name_).c_str(), &st) >= 0;
}
void Music::play() {
    playing_ = audio::playMusicAac(aacPath(name_).c_str(), loop_, vol_ / 100.f);
    if (!playing_) {
        LOGE("[audio] sin AAC para %s: OGG por software [CPU-bound si dura]", name_.c_str());
        std::vector<uint8_t> b;
        if (archivos::read(name_, b)) playing_ = audio::playMusic(b, loop_, vol_ / 100.f);
    }
}
void Music::stop() { if (playing_) audio::stopMusic(); playing_ = false; }

}  // namespace sf
