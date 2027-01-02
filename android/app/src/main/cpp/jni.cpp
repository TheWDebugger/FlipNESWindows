#include <jni.h>
#include <android/bitmap.h>
#include <algorithm>
#include <cstring>
#include <string>
#include <vector>
#include "nes.h"

static std::vector<jshort> audio;
static void sink(const float* a, int n) {
    if (n < 0) { audio.clear(); return; }
    for (int i = 0; i < n; i++) audio.push_back((jshort)(std::max(-1.f, std::min(1.f, a[i])) * 32767));
}
#define FN(r, name) extern "C" JNIEXPORT r JNICALL Java_com_flipnes_android_MainActivity_##name

FN(void, init)(JNIEnv*, jclass, jint rate) { nes::hooks.audio = sink; nes::init(); nes::setOutputRate(rate); }

FN(jstring, load)(JNIEnv* e, jclass, jbyteArray rom) {
    std::vector<uint8_t> d(e->GetArrayLength(rom));
    e->GetByteArrayRegion(rom, 0, d.size(), (jbyte*)d.data());
    std::string err;
    if (!nes::loadRom(d.data(), d.size(), err)) return e->NewStringUTF(err.c_str());
    nes::running = true; audio.clear();
    return nullptr;
}
// Runs one frame, copies the picture into the bitmap, returns the number of samples written to out.
FN(jint, frame)(JNIEnv* e, jclass, jint keys, jobject bmp, jshortArray out) {
    nes::keys = keys;
    nes::runFrame();
    void* px;
    if (AndroidBitmap_lockPixels(e, bmp, &px) == 0) { memcpy(px, nes::fb, sizeof nes::fb); AndroidBitmap_unlockPixels(e, bmp); }
    int n = std::min<int>(audio.size(), e->GetArrayLength(out));
    e->SetShortArrayRegion(out, 0, n, audio.data());
    audio.clear();
    return n;
}
FN(jbyteArray, getSram)(JNIEnv* e, jclass) {
    if (!nes::hasBattery || nes::sram.empty()) return nullptr;
    jbyteArray a = e->NewByteArray(nes::sram.size());
    e->SetByteArrayRegion(a, 0, nes::sram.size(), (const jbyte*)nes::sram.data());
    return a;
}
FN(void, setSram)(JNIEnv* e, jclass, jbyteArray a) {
    int n = std::min<int>(e->GetArrayLength(a), nes::sram.size());
    e->GetByteArrayRegion(a, 0, n, (jbyte*)nes::sram.data());
}
