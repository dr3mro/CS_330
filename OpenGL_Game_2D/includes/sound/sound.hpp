#include <miniaudio.h>

class Sound {
public:
  Sound();
  int playSound(const char *filename);
  int playMusic(const char *filename);
  ~Sound();

private:
  ma_result result;
  ma_engine m_engine;
  ma_sound m_music;
  bool m_musicLoaded = false;
};
