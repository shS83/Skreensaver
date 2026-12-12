#pragma once

#include <QByteArray>
#include <QElapsedTimer>
#include <QProcess>
#include <QVector>
#ifdef Q_OS_WIN
#include <QTimer>
#include <memory>
#endif

struct PlaybackLevels {
    float energy = 0;
    float bass = 0;
    float kick = 0;
    quint64 beatSerial = 0;
    float mid = 0;
    float treble = 0;
    QVector<float> spectrum;
    QVector<float> waveform;
};

class PlaybackAudio : public QObject {
public:
    static constexpr int sampleRate = 44100;
    explicit PlaybackAudio(QObject *parent);
    ~PlaybackAudio() override;
    static bool available();
    void start();
    void stop();
    PlaybackLevels levels() const;

private:
    void consumeAudio();
    void analyzeFrame(const char *samples);

    void processPending();
#ifdef Q_OS_WIN
    struct WindowsCapture;
    std::unique_ptr<WindowsCapture> windows_;
    QTimer timer_;
    void pollWindows();
#else
    QProcess capture_;
#endif
    QByteArray pending_;
    QElapsedTimer lastFrame_;
    PlaybackLevels levels_;
    float bassFloor_=0,previousLow_=0,kick_=0;
    int framesSinceBeat_=1000;
    quint64 beatSerial_=0;
    qsizetype fastProcessed_=0;
    int fastBlock_=0;
    float low1_=0,low2_=0,dc_=0,fastPower_=0,fullPower_=0;
};
