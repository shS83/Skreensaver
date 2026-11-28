#pragma once

#include <QByteArray>
#include <QElapsedTimer>
#include <QProcess>
#include <QVector>

struct PlaybackLevels {
    float energy = 0;
    float bass = 0;
    float mid = 0;
    float treble = 0;
    QVector<float> spectrum;
    QVector<float> waveform;
};

class PlaybackAudio : public QObject {
public:
    static constexpr int sampleRate = 44100;
    explicit PlaybackAudio(QObject *parent);
    void start();
    void stop();
    PlaybackLevels levels() const;

private:
    void consumeAudio();
    void analyzeFrame(const char *samples);

    QProcess capture_;
    QByteArray pending_;
    QElapsedTimer lastFrame_;
    PlaybackLevels levels_;
};
