#include "gamepad_monitor.h"
#include <QDebug>
#include <cmath>

namespace {
constexpr int deadzone = 4915; // 15% of the signed axis range
bool activeAxis(SDL_GamepadAxis axis, Sint16 value) {
    if (axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER || axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)
        return value > deadzone;
    return std::abs(int(value)) > deadzone;
}
}

GamepadMonitor::GamepadMonitor(QObject *parent) : QObject(parent) {
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    initialized_ = SDL_InitSubSystem(SDL_INIT_GAMEPAD);
    if (!initialized_) {
        qWarning() << "Gamepad initialization failed:" << SDL_GetError();
        return;
    }
    timer_.setInterval(50);
    connect(&timer_, &QTimer::timeout, this, &GamepadMonitor::poll);
}

GamepadMonitor::~GamepadMonitor() {
    timer_.stop();
    for (auto &[id, pad] : pads_)
        SDL_CloseGamepad(pad);
    if (initialized_)
        SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
}

void GamepadMonitor::setEnabled(bool enabled) {
    if (!initialized_)
        return;
    if (enabled) {
        if (!timer_.isActive()) {
            SDL_FlushEvents(SDL_EVENT_GAMEPAD_AXIS_MOTION, SDL_EVENT_GAMEPAD_REMAPPED);
            timer_.start();
        }
    } else {
        timer_.stop();
        for (auto &[id, pad] : pads_)
            SDL_CloseGamepad(pad);
        pads_.clear();
    }
}

void GamepadMonitor::poll() {
    SDL_PumpEvents();
    for (auto it = pads_.begin(); it != pads_.end();) {
        if (!SDL_GamepadConnected(it->second)) {
            SDL_CloseGamepad(it->second);
            it = pads_.erase(it);
        } else {
            ++it;
        }
    }
    int count = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&count);
    for (int i = 0; ids && i < count; ++i) {
        if (!pads_.contains(ids[i])) {
            if (auto *pad = SDL_OpenGamepad(ids[i]))
                pads_.emplace(ids[i], pad);
        }
    }
    SDL_free(ids);

    bool active = false;
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ||
            event.type == SDL_EVENT_GAMEPAD_BUTTON_UP)
            active = true;
        else if (event.type == SDL_EVENT_GAMEPAD_AXIS_MOTION &&
                 activeAxis(static_cast<SDL_GamepadAxis>(event.gaxis.axis), event.gaxis.value))
            active = true;
    }
    // Held buttons and sticks also count: games may use long continuous inputs.
    for (const auto &[id, pad] : pads_) {
        for (int b = 0; b < SDL_GAMEPAD_BUTTON_COUNT; ++b)
            active |= SDL_GetGamepadButton(pad, static_cast<SDL_GamepadButton>(b));
        for (int a = 0; a < SDL_GAMEPAD_AXIS_COUNT; ++a) {
            const auto axis = static_cast<SDL_GamepadAxis>(a);
            active |= activeAxis(axis, SDL_GetGamepadAxis(pad, axis));
        }
    }
    if (active)
        emit activity();
}
