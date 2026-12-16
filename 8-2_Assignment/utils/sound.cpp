#include "sound.hpp"
#include <stdexcept>

Sound::Sound() {
    result = ma_engine_init(NULL, &m_engine);
    if (result != MA_SUCCESS) {
        throw std::runtime_error("Failed to initialize sound engine");
    }
}

Sound::~Sound() {
    if (m_musicLoaded) {
        ma_sound_uninit(&m_music);
    }
    ma_engine_uninit(&m_engine);
}

int Sound::playSound(const char* filename) {
    // The engine is already running (constructor); let it load, play and free
    // the sound itself.
    result = ma_engine_play_sound(&m_engine, filename, NULL);
    return result == MA_SUCCESS ? 0 : -1;
}

int Sound::playMusic(const char* filename) {
    // Keep the music as a member sound so it can loop until the game closes.
    if (m_musicLoaded) {
        ma_sound_uninit(&m_music);
        m_musicLoaded = false;
    }
    result = ma_sound_init_from_file(&m_engine, filename, MA_SOUND_FLAG_STREAM,
        NULL, NULL, &m_music);
    if (result != MA_SUCCESS) {
        return -1;
    }
    m_musicLoaded = true;
    ma_sound_set_looping(&m_music, MA_TRUE);
    result = ma_sound_start(&m_music);
    return result == MA_SUCCESS ? 0 : -1;
}
