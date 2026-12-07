
#pragma once

#include "../nebula.h"

#include <cstdint>
#include <orbis/Pad.h>
#include <orbis/UserService.h>

class Controller {
public:
    explicit Controller(OrbisUserServiceUserId userId);
    ~Controller();

    Controller(const Controller&) = delete;
    Controller& operator=(const Controller&) = delete;

    void poll();

    bool connected() const;

    bool pressed(uint32_t button) const;
    bool held(uint32_t button) const;
    bool released(uint32_t button) const;

    float leftX() const;
    float leftY() const;
    float rightX() const;
    float rightY() const;

    bool repeat(uint32_t button) const;

private:
    int padHandle_ = -1;

    OrbisPadData cur_{};
    OrbisPadData prev_{};

    uint64_t heldSince_[32]{};
    uint64_t frame_ = 0;

    bool connected_ = false;

    static int btnIndex(uint32_t button);
};
