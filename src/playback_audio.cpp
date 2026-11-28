#include "playback_audio.h"

#include <QDebug>
#include <QtEndian>
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <numbers>

namespace {
constexpr int frameSamples = 2048;
constexpr int frameBytes = frameSamples * sizeof(qint16);
using Complex = std::complex<float>;

void fft(std::array<Complex, frameSamples> &bins) {
    for (int i = 1, reversed = 0; i < frameSamples; ++i) {
        int bit = frameSamples >> 1;
        while (reversed & bit) {
            reversed ^= bit;
            bit >>= 1;
        }
        reversed ^= bit;
        if (i < reversed)
            std::swap(bins[i], bins[reversed]);
    }
    for (int width = 2; width <= frameSamples; width *= 2) {
        const Complex step = std::polar(1.f, -2.f * std::numbers::pi_v<float> / width);
        const int half = width / 2;
        for (int start = 0; start < frameSamples; start += width) {
            Complex weight{1.f, 0.f};
            for (int i = start; i < start + half; ++i) {
                const Complex even = bins[i];
                const Complex odd = bins[i + half] * weight;
                bins[i] = even + odd;
                bins[i + half] = even - odd;
                weight *= step;
            }
        }
    }
}
}

PlaybackAudio::PlaybackAudio(QObject *parent) : QObject(parent) {
    connect(&capture_, &QProcess::readyReadStandardOutput, this, &PlaybackAudio::consumeAudio);
    connect(&capture_, &QProcess::readyReadStandardError, this, [this] {
        qWarning().noquote() << capture_.readAllStandardError().trimmed();
    });
    connect(&capture_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            qWarning().noquote() << "Could not start parec:" << capture_.errorString();
    });
}

void PlaybackAudio::start() {
    stop();
    capture_.start("parec", {"--raw", "--device=@DEFAULT_MONITOR@", "--format=s16le",
                            "--channels=1", "--rate=44100", "--latency-msec=45",
                            "--client-name=Skreensaver"});
}

void PlaybackAudio::stop() {
    if (capture_.state() != QProcess::NotRunning) {
        capture_.kill();
        capture_.waitForFinished(250);
    }
    pending_.clear();
    levels_ = {};
    lastFrame_.invalidate();
}

PlaybackLevels PlaybackAudio::levels() const {
    if (!lastFrame_.isValid() || lastFrame_.elapsed() > 350)
        return {};
    return levels_;
}

void PlaybackAudio::consumeAudio() {
    pending_ += capture_.readAllStandardOutput();
    const qsizetype complete = pending_.size() / frameBytes * frameBytes;
    if (!complete)
        return;
    analyzeFrame(pending_.constData() + complete - frameBytes);
    pending_.remove(0, complete);
}

void PlaybackAudio::analyzeFrame(const char *samples) {
    static const auto window = [] {
        std::array<float, frameSamples> result{};
        for (int i = 0; i < frameSamples; ++i)
            result[i] = .5f - .5f * std::cos(2.f * std::numbers::pi_v<float> * i / (frameSamples - 1));
        return result;
    }();

    std::array<Complex, frameSamples> bins{};
    float power = 0;
    for (int i = 0; i < frameSamples; ++i) {
        const float sample = qFromLittleEndian<qint16>(samples + i * sizeof(qint16)) / 32768.f;
        power += sample * sample;
        bins[i] = sample * window[i];
    }
    const float rms = std::sqrt(power / frameSamples);
    levels_ = {};
    lastFrame_.start();
    if (rms < .001f)
        return;

    levels_.waveform.resize(512);
    for (int i = 0; i < 512; ++i)
        levels_.waveform[i] = qFromLittleEndian<qint16>(samples + i * (frameSamples / 512) * sizeof(qint16)) / 32768.f;
    fft(bins);
    levels_.energy = std::clamp(std::log1p(18.f * rms) / std::log1p(7.2f), 0.f, 1.f);
    levels_.spectrum.resize(frameSamples / 2);
    for (int i = 1; i < frameSamples / 2; ++i) {
        const float frequency = float(i) * sampleRate / frameSamples;
        const float amplitude = std::abs(bins[i]) * 4.f / frameSamples;
        const float db = 20.f * std::log10(std::max(amplitude, 1e-6f));
        levels_.spectrum[i] = std::clamp((db + 72.f) / 72.f, 0.f, 1.f);
        float &band = frequency < 180.f ? levels_.bass
                     : frequency < 2000.f ? levels_.mid : levels_.treble;
        band = std::max(band, std::clamp(3.f * std::sqrt(amplitude), 0.f, 1.f));
    }
}
