
#include "controller.h"

#include <algorithm>
#include <cstdint>
#include <orbis/Pad.h>

// Abre o controle do usuário informado.
Controller::Controller(OrbisUserServiceUserId userId) {
    padHandle_ = scePadOpen(
        userId,
        ORBIS_PAD_PORT_TYPE_STANDARD,
        0,
        nullptr
    );

    connected_ = (padHandle_ >= 0);

    if (connected_) {
        const int result = scePadRead(padHandle_, &cur_, 1);
        connected_ = (result == 0 && cur_.connected != 0);

        if (!connected_) {
            cur_ = {};
        }
    }
}

// Fecha o controle ao destruir o objeto.
Controller::~Controller() {
    if (padHandle_ >= 0) {
        scePadClose(padHandle_);
        padHandle_ = -1;
    }
}

// Retorna o índice do primeiro bit ativo do botão.
int Controller::btnIndex(uint32_t button) {
    if (button == 0 || (button & (button - 1)) != 0) {
        return -1;
    }

    int index = 0;

    while ((button & 1u) == 0) {
        button >>= 1;
        ++index;
    }

    return index < 32 ? index : -1;
}

// Atualiza o estado do controle.
void Controller::poll() {
    ++frame_;

    prev_ = cur_;

    if (padHandle_ < 0) {
        cur_ = {};
        connected_ = false;
        return;
    }

    const int result = scePadRead(padHandle_, &cur_, 1);

    if (result != 0 || cur_.connected == 0) {
        cur_ = {};
        connected_ = false;
        return;
    }

    connected_ = true;

    // Registra o início de cada pressionamento.
    for (int i = 0; i < 32; ++i) {
        const uint32_t mask = (1u << i);

        const bool wasHeld = (prev_.buttons & mask) != 0;
        const bool isHeld = (cur_.buttons & mask) != 0;

        if (isHeld && !wasHeld) {
            heldSince_[i] = frame_;
        }

        if (!isHeld) {
            heldSince_[i] = 0;
        }
    }
}

bool Controller::connected() const {
    return connected_;
}

bool Controller::pressed(uint32_t button) const {
    return (cur_.buttons & button) &&
           !(prev_.buttons & button);
}

bool Controller::held(uint32_t button) const {
    return (cur_.buttons & button) != 0;
}

bool Controller::released(uint32_t button) const {
    return !(cur_.buttons & button) &&
           (prev_.buttons & button);
}

// Analógico esquerdo.
float Controller::leftX() const {
    return (static_cast<float>(cur_.leftStick.x) - 128.0f) / 127.0f;
}

float Controller::leftY() const {
    return (static_cast<float>(cur_.leftStick.y) - 128.0f) / 127.0f;
}

// Analógico direito.
float Controller::rightX() const {
    return (static_cast<float>(cur_.rightStick.x) - 128.0f) / 127.0f;
}

float Controller::rightY() const {
    return (static_cast<float>(cur_.rightStick.y) - 128.0f) / 127.0f;
}

// Repetição automática:
// primeiro acionamento imediato;
// depois de 18 frames, repete a cada 9 frames.
bool Controller::repeat(uint32_t button) const {
    if (pressed(button)) {
        return true;
    }

    if (!held(button)) {
        return false;
    }

    const int index = btnIndex(button);

    if (index < 0) {
        return false;
    }

    const uint64_t startFrame = heldSince_[index];

    if (startFrame == 0 || frame_ < startFrame) {
        return false;
    }

    const uint64_t elapsed = frame_ - startFrame;

    if (elapsed < 18) {
        return false;
    }

    return ((elapsed - 18) % 9) == 0;
}
