#pragma once
#include <cstdint>

enum DS4Buttons : uint32_t {
    DS4_L3        = 0x00000002,
    DS4_R3        = 0x00000004,
    DS4_OPTIONS   = 0x00000008,
    DS4_UP        = 0x00000010,
    DS4_RIGHT     = 0x00000020,
    DS4_DOWN      = 0x00000040,
    DS4_LEFT      = 0x00000080,
    DS4_L2        = 0x00000100,
    DS4_R2        = 0x00000200,
    DS4_L1        = 0x00000400,
    DS4_R1        = 0x00000800,
    DS4_TRIANGLE  = 0x00001000,
    DS4_CIRCLE    = 0x00002000,
    DS4_CROSS     = 0x00004000,
    DS4_SQUARE    = 0x00008000,
    DS4_TOUCHPAD  = 0x00100000
};

struct VirtualPadState {
    uint32_t buttons = 0;
    uint8_t lx = 128;
    uint8_t ly = 128;
    uint8_t rx = 128;
    uint8_t ry = 128;
    uint8_t l2_analog = 0;
    uint8_t r2_analog = 0;
};

struct MouseConfig {
    float sensitivity_x = 3.2f;
    float sensitivity_y = 2.8f;
    float deadzone = 16.0f;
    float smoothing = 0.35f;
    bool invert_y = false;
};

class KbmToPadMapper {
public:
    void SetKeyState(uint8_t hid_key, bool pressed);
    void UpdateMouse(int16_t dx, int16_t dy, int8_t wheel, uint8_t mouse_buttons);
    VirtualPadState Tick();
    void ToggleVehicleMode() { vehicle_mode_ = !vehicle_mode_; }

private:
    bool keys_[256] = {false};
    uint8_t mouse_btns_ = 0;
    int16_t raw_dx_ = 0;
    int16_t raw_dy_ = 0;
    int8_t wheel_ = 0;
    float smooth_dx_ = 0.0f;
    float smooth_dy_ = 0.0f;
    bool vehicle_mode_ = false;
    MouseConfig config_;

    uint8_t ApplyMouseCurve(float delta, float sens);
};
