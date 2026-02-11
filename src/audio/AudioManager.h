#pragma once

#include <string>

// Stub audio manager - call playSound() to hook in real WAV playback later (e.g. miniaudio/OpenAL)
class AudioManager {
public:
    static AudioManager& getInstance() {
        static AudioManager instance;
        return instance;
    }
    void playSound(const std::string& id) { (void)id; }
    void playJump() { playSound("jump"); }
    void playLand() { playSound("land"); }
    void playPickup() { playSound("pickup"); }
    void playHit() { playSound("hit"); }
    void playDeath() { playSound("death"); }
    void playUISelect() { playSound("ui_select"); }
private:
    AudioManager() = default;
};
