// Built-in sampler: plays the APU's note stream (and optionally a MIDI file) through a user-chosen instrument.
#pragma once
#include <filesystem>
#include <string>
namespace synth {
bool isInstrument(const std::string& ext);   // lower case, with dot
bool isSong(const std::string& ext);
bool loadInstrument(const std::filesystem::path& p, int rate, std::string& err);
bool loadSong(const std::filesystem::path& p, std::string& err);
void unloadInstrument();
void unloadSong();
bool hasInstrument();
bool midi(int status, int d1, int d2);       // false: no instrument, send it elsewhere
void panic();
void setHeld(bool h);                        // pause / rewind
void render(float* mono, int frames);        // adds into mono; called from the audio thread
}
