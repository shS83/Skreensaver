#include "playback_audio.h"

#include <QDebug>
#include <QStandardPaths>
#ifdef Q_OS_WIN
#define NOMINMAX
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <cstring>
#endif
#include <QtEndian>
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <numbers>
#include <utility>

namespace {
constexpr int frameSamples = 4096;
constexpr int hopSamples = 512;
constexpr int hopBytes = hopSamples * sizeof(qint16);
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

#ifdef Q_OS_WIN
struct PlaybackAudio::WindowsCapture {
    bool com = false;
    IMMDeviceEnumerator *enumerator = nullptr;
    IMMDevice *device = nullptr;
    IAudioClient *client = nullptr;
    IAudioCaptureClient *capture = nullptr;
    bool started = false;
    ~WindowsCapture() {
        if (started) client->Stop();
        if (capture) capture->Release();
        if (client) client->Release();
        if (device) device->Release();
        if (enumerator) enumerator->Release();
        if (com) CoUninitialize();
    }
};
PlaybackAudio::PlaybackAudio(QObject *parent) : QObject(parent) {
    timer_.setTimerType(Qt::PreciseTimer);
    timer_.setInterval(5);
    connect(&timer_, &QTimer::timeout, this, &PlaybackAudio::pollWindows);
}
bool PlaybackAudio::available() { return true; }
void PlaybackAudio::start() {
    stop();
    auto w = std::make_unique<WindowsCapture>();
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    w->com = SUCCEEDED(hr);
    if (SUCCEEDED(hr) || hr == RPC_E_CHANGED_MODE) {
        hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                              __uuidof(IMMDeviceEnumerator), reinterpret_cast<void **>(&w->enumerator));
        if (SUCCEEDED(hr)) hr = w->enumerator->GetDefaultAudioEndpoint(eRender, eMultimedia, &w->device);
        if (SUCCEEDED(hr)) hr = w->device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void **>(&w->client));
        WAVEFORMATEX format{};
        format.wFormatTag = WAVE_FORMAT_PCM;
        format.nChannels = 1;
        format.nSamplesPerSec = sampleRate;
        format.wBitsPerSample = 16;
        format.nBlockAlign = 2;
        format.nAvgBytesPerSec = sampleRate * 2;
        if (SUCCEEDED(hr)) hr = w->client->Initialize(AUDCLNT_SHAREMODE_SHARED,
            AUDCLNT_STREAMFLAGS_LOOPBACK | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY,
            0, 0, &format, nullptr);
        if (SUCCEEDED(hr)) hr = w->client->GetService(__uuidof(IAudioCaptureClient), reinterpret_cast<void **>(&w->capture));
        if (SUCCEEDED(hr)) hr = w->client->Start();
    }
    if (FAILED(hr)) { qWarning() << "WASAPI loopback initialization failed:" << Qt::hex << quint32(hr); return; }
    w->started = true;
    windows_ = std::move(w);
    timer_.start();
    qInfo() << "WASAPI loopback started (44100 Hz mono PCM)";
}
void PlaybackAudio::pollWindows() {
    if (!windows_) return;
    auto *capture = windows_->capture;
    UINT32 count = 0;
    HRESULT hr = S_OK;
    while (SUCCEEDED(hr = capture->GetNextPacketSize(&count)) && count) {
        BYTE *data = nullptr;
        DWORD flags = 0;
        UINT32 frames = 0;
        hr = capture->GetBuffer(&data, &frames, &flags, nullptr, nullptr);
        if (FAILED(hr)) break;
        const qsizetype bytes = qsizetype(frames) * 2;
        if (flags & AUDCLNT_BUFFERFLAGS_SILENT) pending_.append(QByteArray(bytes, '\0'));
        else if (data) pending_.append(reinterpret_cast<const char *>(data), bytes);
        hr = capture->ReleaseBuffer(frames);
        if (FAILED(hr)) break;
    }
    if (FAILED(hr)) { qWarning() << "WASAPI capture failed:" << Qt::hex << quint32(hr); stop(); return; }
    processPending();
}
void PlaybackAudio::stop() {
    timer_.stop();
    windows_.reset();
    pending_.clear();
    levels_ = {};
    lastFrame_.invalidate();
    bassFloor_=previousLow_=kick_=0;framesSinceBeat_=1000;beatSerial_=0;
    fastProcessed_=0;fastBlock_=0;low1_=low2_=dc_=fastPower_=fullPower_=0;
}
void PlaybackAudio::consumeAudio() {}
#else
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

bool PlaybackAudio::available() { return !QStandardPaths::findExecutable("parec").isEmpty(); }

void PlaybackAudio::start() {
    stop();
    capture_.start("parec", {"--raw", "--device=@DEFAULT_MONITOR@", "--format=s16le",
                            "--channels=1", "--rate=44100", "--latency-msec=15", "--process-time-msec=10",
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
    bassFloor_=previousLow_=kick_=0;framesSinceBeat_=1000;beatSerial_=0;
    fastProcessed_=0;fastBlock_=0;low1_=low2_=dc_=fastPower_=fullPower_=0;
}

#endif
PlaybackAudio::~PlaybackAudio() { stop(); }

PlaybackLevels PlaybackAudio::levels() const {
    if (!lastFrame_.isValid() || lastFrame_.elapsed() > 120)
        return {};
    return levels_;
}

#ifndef Q_OS_WIN
void PlaybackAudio::consumeAudio() {
    pending_ += capture_.readAllStandardOutput();
    processPending();
}
#endif
void PlaybackAudio::processPending() {
    // Capture the newest waveform independently of the FFT's window and cadence.
    const qsizetype bytes=pending_.size() & ~qsizetype(1);
    if(bytes<2)return;
    // Process only newly arrived samples through a fast causal bass filter.
    const qsizetype start=std::min(fastProcessed_,bytes);
    for(qsizetype offset=start;offset<bytes;offset+=2){
        float sample=qFromLittleEndian<qint16>(pending_.constData()+offset)/32768.f;
        // Two cascaded low-pass poles at 120 Hz, then remove frequencies below 30 Hz.
        low1_+=.01695f*(sample-low1_);
        low2_+=.01695f*(low1_-low2_);
        dc_+=.004265f*(low2_-dc_);
        const float band=low2_-dc_;
        const float p=band*band;
        fastPower_+=(p-fastPower_)*(p>fastPower_?.0045f:.00045f);
        fullPower_+=(sample*sample-fullPower_)*.0015f;
        kick_*=.99973f;
        if(++fastBlock_>=220){
            fastBlock_=0;
            const float low=std::sqrt(std::max(0.f,fastPower_));
            const float rise=low-previousLow_;
            ++framesSinceBeat_;
            if(low>.007f && rise>std::max(.0015f,bassFloor_*.09f)
                && low>std::max(.007f,bassFloor_*1.30f)
                && fastPower_>fullPower_*.018f && framesSinceBeat_>=34){
                kick_=std::clamp(.45f+rise*20.f,0.f,1.f);
                ++beatSerial_;framesSinceBeat_=0;
            }
            bassFloor_+=(low-bassFloor_)*.015f;
            previousLow_=low;
        }
    }
    fastProcessed_=bytes;
    const int available=int(std::min<qsizetype>(bytes/2,512));
    QVector<float> fresh(512,0.f);
    const char* tail=pending_.constData()+bytes-available*2;
    for(int i=0;i<available;++i)
        fresh[512-available+i]=qFromLittleEndian<qint16>(tail+i*2)/32768.f;
    // Never replay a queue of obsolete FFT frames after a busy render frame.
    if(bytes>=frameBytes){
        const qsizetype hops=(bytes-frameBytes)/hopBytes+1;
        analyzeFrame(pending_.constData()+bytes-frameBytes);
        // Keep overlap plus unaligned tail; new audio triggers the next analysis.
        pending_.remove(0,hops*hopBytes);
        fastProcessed_-=hops*hopBytes;
    }
    levels_.waveform=std::move(fresh);
    levels_.kick=kick_;levels_.beatSerial=beatSerial_;
    lastFrame_.start();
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
    // Slow spectrum analysis is separate from the streaming kick detector.
    if (rms < .001f){
        levels_.kick=kick_;levels_.beatSerial=beatSerial_;return;
    }

    fft(bins);
    levels_.energy = std::clamp(std::log1p(18.f * rms) / std::log1p(7.2f), 0.f, 1.f);
    levels_.spectrum.resize(frameSamples / 2);
    float lowPower=0,midPower=0,highPower=0;
    for (int i = 1; i < frameSamples / 2; ++i) {
        const float frequency = float(i) * sampleRate / frameSamples;
        const float amplitude = std::abs(bins[i]) * 4.f / frameSamples;
        const float db = 20.f * std::log10(std::max(amplitude, 1e-6f));
        levels_.spectrum[i] = std::clamp((db + 72.f) / 72.f, 0.f, 1.f);
        const float p=amplitude*amplitude;
        if(frequency>=30.f && frequency<=150.f)lowPower+=p;
        else if(frequency>150.f && frequency<2000.f)midPower+=p;
        else if(frequency>=2000.f && frequency<=16000.f)highPower+=p;
    }
    const float low=std::sqrt(lowPower);
    auto level=[](float x){return std::clamp(std::log1p(12.f*x)/std::log1p(6.f),0.f,1.f);};
    levels_.bass=level(low);
    levels_.mid=level(std::sqrt(midPower));
    levels_.treble=level(std::sqrt(highPower));
    levels_.kick=kick_;
    levels_.beatSerial=beatSerial_;
}
