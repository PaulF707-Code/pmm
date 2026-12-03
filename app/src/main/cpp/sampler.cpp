#include <jni.h>
#include <oboe/Oboe.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

namespace {

constexpr int kMaxVoices = 32;
constexpr uint32_t kQueueSize = 64;  // power of two
constexpr int kRootNote = 28;        // E1, the pitch of BassE.wav
constexpr float kVoiceGain = 0.3f;
constexpr double kFadeFrames = 2048.0;

struct NoteRequest {
    int note = 0;
    float velocity = 0.0f;
};

struct Voice {
    bool active = false;
    double pos = 0.0;
    double step = 1.0;
    float gain = 0.0f;
    uint64_t order = 0;
};

uint16_t rd16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }
uint32_t rd32(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

class Engine : public oboe::AudioStreamDataCallback {
public:
    // Reads a PCM 16-bit WAV (any number of channels, mixed to mono).
    // Only call while the engine is stopped.
    bool load(const uint8_t* d, size_t n) {
        if (stream_) return false;
        if (n < 12 || memcmp(d, "RIFF", 4) != 0 || memcmp(d + 8, "WAVE", 4) != 0) return false;
        size_t p = 12;
        uint16_t format = 0, channels = 0, bits = 0;
        uint32_t rate = 0;
        bool haveFmt = false;
        while (p + 8 <= n) {
            const uint8_t* chunk = d + p;
            size_t size = rd32(chunk + 4);
            const uint8_t* body = chunk + 8;
            size_t avail = n - (p + 8);
            if (memcmp(chunk, "fmt ", 4) == 0 && size >= 16 && avail >= 16) {
                format = rd16(body);
                channels = rd16(body + 2);
                rate = rd32(body + 4);
                bits = rd16(body + 14);
                haveFmt = true;
            } else if (memcmp(chunk, "data", 4) == 0 && haveFmt) {
                if (size > avail) size = avail;
                if (format != 1 || bits != 16 || channels < 1) return false;
                size_t frames = size / (2u * channels);
                std::vector<float> s(frames);
                for (size_t i = 0; i < frames; ++i) {
                    float sum = 0.0f;
                    for (unsigned c = 0; c < channels; ++c) {
                        const uint8_t* q = body + (i * channels + c) * 2;
                        sum += (int16_t)rd16(q) / 32768.0f;
                    }
                    s[i] = sum / (float)channels;
                }
                sample_ = std::move(s);
                fileRate_ = rate;
                return !sample_.empty();
            }
            p += 8 + size + (size & 1);
        }
        return false;
    }

    bool start() {
        if (stream_ || sample_.empty()) return false;
        oboe::AudioStreamBuilder builder;
        oboe::Result r = builder.setDirection(oboe::Direction::Output)
                             ->setPerformanceMode(oboe::PerformanceMode::LowLatency)
                             ->setSharingMode(oboe::SharingMode::Exclusive)
                             ->setFormat(oboe::AudioFormat::Float)
                             ->setChannelCount(oboe::ChannelCount::Stereo)
                             ->setDataCallback(this)
                             ->openStream(stream_);
        if (r != oboe::Result::OK) {
            stream_.reset();
            return false;
        }
        streamRate_ = stream_->getSampleRate();
        for (auto& v : voices_) v.active = false;
        head_.store(0);
        tail_.store(0);
        r = stream_->requestStart();
        if (r != oboe::Result::OK) {
            stream_->close();
            stream_.reset();
            return false;
        }
        return true;
    }

    void stop() {
        if (stream_) {
            stream_->stop();
            stream_->close();
            stream_.reset();
        }
    }

    // Called from the UI thread; the audio thread picks requests up.
    void noteOn(int note, int velocity) {
        uint32_t h = head_.load(std::memory_order_relaxed);
        uint32_t t = tail_.load(std::memory_order_acquire);
        if (h - t >= kQueueSize) return;
        NoteRequest req;
        req.note = note;
        req.velocity = (float)std::clamp(velocity, 1, 127) / 127.0f;
        queue_[h % kQueueSize] = req;
        head_.store(h + 1, std::memory_order_release);
    }

    oboe::DataCallbackResult onAudioReady(oboe::AudioStream* stream, void* audioData,
                                          int32_t numFrames) override {
        auto* out = static_cast<float*>(audioData);
        const int channels = stream->getChannelCount();
        std::fill(out, out + (size_t)numFrames * channels, 0.0f);

        uint32_t t = tail_.load(std::memory_order_relaxed);
        const uint32_t h = head_.load(std::memory_order_acquire);
        for (; t != h; ++t) startVoice(queue_[t % kQueueSize]);
        tail_.store(t, std::memory_order_release);

        const size_t size = sample_.size();
        const float* data = sample_.data();
        for (auto& v : voices_) {
            if (!v.active) continue;
            for (int f = 0; f < numFrames; ++f) {
                size_t i = (size_t)v.pos;
                if (i + 1 >= size) {
                    v.active = false;
                    break;
                }
                float frac = (float)(v.pos - (double)i);
                float s = data[i] + (data[i + 1] - data[i]) * frac;
                double left = (double)size - v.pos;
                float fade = left < kFadeFrames ? (float)(left / kFadeFrames) : 1.0f;
                s *= v.gain * fade;
                for (int c = 0; c < channels; ++c) out[f * channels + c] += s;
                v.pos += v.step;
            }
        }
        for (int i = 0; i < numFrames * channels; ++i) out[i] = std::clamp(out[i], -1.0f, 1.0f);
        return oboe::DataCallbackResult::Continue;
    }

private:
    void startVoice(const NoteRequest& r) {
        Voice* pick = nullptr;
        for (auto& v : voices_) {
            if (!v.active) {
                pick = &v;
                break;
            }
        }
        if (!pick) {  // pool full: steal the oldest note
            pick = &voices_[0];
            for (auto& v : voices_) {
                if (v.order < pick->order) pick = &v;
            }
        }
        pick->active = true;
        pick->pos = 0.0;
        pick->step = std::pow(2.0, (r.note - kRootNote) / 12.0) * (double)fileRate_ /
                     (double)streamRate_;
        pick->gain = r.velocity * kVoiceGain;
        pick->order = ++counter_;
    }

    std::vector<float> sample_;
    uint32_t fileRate_ = 44100;
    int32_t streamRate_ = 48000;
    std::shared_ptr<oboe::AudioStream> stream_;
    Voice voices_[kMaxVoices];
    NoteRequest queue_[kQueueSize];
    std::atomic<uint32_t> head_{0};
    std::atomic<uint32_t> tail_{0};
    uint64_t counter_ = 0;
};

Engine gEngine;

}  // namespace

extern "C" {

JNIEXPORT jboolean JNICALL
Java_io_github_paulf707code_pmm_AudioEngine_nativeLoadSample(JNIEnv* env, jobject, jbyteArray bytes) {
    jsize n = env->GetArrayLength(bytes);
    jbyte* p = env->GetByteArrayElements(bytes, nullptr);
    bool ok = gEngine.load(reinterpret_cast<const uint8_t*>(p), (size_t)n);
    env->ReleaseByteArrayElements(bytes, p, JNI_ABORT);
    return ok ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_io_github_paulf707code_pmm_AudioEngine_nativeStart(JNIEnv*, jobject) {
    return gEngine.start() ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_io_github_paulf707code_pmm_AudioEngine_nativeStop(JNIEnv*, jobject) {
    gEngine.stop();
}

JNIEXPORT void JNICALL
Java_io_github_paulf707code_pmm_AudioEngine_nativeNoteOn(JNIEnv*, jobject, jint note, jint velocity) {
    gEngine.noteOn(note, velocity);
}

}  // extern "C"