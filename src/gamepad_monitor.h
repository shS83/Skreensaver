#pragma once
#include <QObject>
#include <QTimer>
#include <SDL3/SDL.h>
#include <unordered_map>

class GamepadMonitor : public QObject {
    Q_OBJECT
public:
    explicit GamepadMonitor(QObject *parent = nullptr);
    ~GamepadMonitor() override;
    bool available() const { return initialized_; }
    void setEnabled(bool enabled);
signals:
    void activity();
private:
    void poll();
    QTimer timer_;
    bool initialized_ = false;
    std::unordered_map<SDL_JoystickID, SDL_Gamepad *> pads_;
};
