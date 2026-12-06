#include <cstdint>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <orbis/libkernel.h>
#include <orbis/Sysmodule.h>
#include <orbis/Pad.h>
#include <orbis/Usbd.h>

// Botones estándar del DualShock 4
enum DS4Buttons : uint32_t {
    DS4_L3       = 0x00000002,
    DS4_R3       = 0x00000004,
    DS4_OPTIONS  = 0x00000008,
    DS4_UP       = 0x00000010,
    DS4_RIGHT    = 0x00000020,
    DS4_DOWN     = 0x00000040,
    DS4_LEFT     = 0x00000080,
    DS4_L2       = 0x00000100,
    DS4_R2       = 0x00000200,
    DS4_L1       = 0x00000400,
    DS4_R1       = 0x00000800,
    DS4_TRIANGLE = 0x00001000,
    DS4_CIRCLE   = 0x00002000,
    DS4_CROSS    = 0x00004000,
    DS4_SQUARE   = 0x00008000,
    DS4_TOUCHPAD = 0x00100000
};

struct VirtualPad {
    uint32_t buttons = 0;
    uint8_t lx = 128, ly = 128;
    uint8_t rx = 128, ry = 128;
    uint8_t l2 = 0, r2 = 0;
};

static VirtualPad g_pad;
static bool g_keys[256] = {false};
static int16_t g_mouse_dx = 0, g_mouse_dy = 0;
static int8_t g_mouse_wheel = 0;
static uint8_t g_mouse_btns = 0;
static bool g_vehicle_mode = false;
static bool g_running = true;

// Parámetros base para GTA V (CUSA00411)
constexpr float SENS_X = 3.2f;
constexpr float SENS_Y = 2.8f;
constexpr float DEADZONE = 16.0f;
constexpr float SMOOTHING = 0.35f;

static uint8_t ApplyMouseCurve(float delta, float sens) {
    if (std::abs(delta) < 0.05f) return 128;
    float sign = (delta > 0.0f) ? 1.0f : -1.0f;
    float mag = DEADZONE + std::pow(std::abs(delta), 0.85f) * sens * 6.0f;
    mag = std::min(mag, 127.0f);
    int val = 128 + static_cast<int>(sign * mag);
    return static_cast<uint8_t>(std::clamp(val, 0, 255));
}

static void UpdatePadFrame(float &smooth_dx, float &smooth_dy) {
    VirtualPad p;

    // WASD -> Stick Izquierdo (0x04=A, 0x07=D, 0x16=S, 0x1A=W)
    int mx = (g_keys[0x07] ? 1 : 0) - (g_keys[0x04] ? 1 : 0);
    int my = (g_keys[0x16] ? 1 : 0) - (g_keys[0x1A] ? 1 : 0);

    if (!g_vehicle_mode) {
        p.lx = (mx == 0) ? 128 : (mx > 0 ? 255 : 0);
        p.ly = (my == 0) ? 128 : (my > 0 ? 255 : 0);
    } else {
        p.lx = (mx == 0) ? 128 : (mx > 0 ? 255 : 0);
        if (g_keys[0x1A]) { p.buttons |= DS4_R2; p.r2 = 255; } // W Acelerar
        if (g_keys[0x16]) { p.buttons |= DS4_L2; p.l2 = 255; } // S Frenar
    }

    // Ratón -> Stick Derecho
    smooth_dx = smooth_dx * SMOOTHING + g_mouse_dx * (1.0f - SMOOTHING);
    smooth_dy = smooth_dy * SMOOTHING + g_mouse_dy * (1.0f - SMOOTHING);
    p.rx = ApplyMouseCurve(smooth_dx, SENS_X);
    p.ry = ApplyMouseCurve(smooth_dy, SENS_Y);
    g_mouse_dx = 0;
    g_mouse_dy = 0;

    // Botones del ratón
    if (g_mouse_btns & 0x01) { p.buttons |= DS4_R2; p.r2 = 255; } // Clic Izq -> Disparar
    if (g_mouse_btns & 0x02) { p.buttons |= DS4_L2; p.l2 = 255; } // Clic Der -> Apuntar
    if (g_mouse_btns & 0x04) { p.buttons |= DS4_R3; }             // Clic Central -> Zoom mira

    // Teclas de acción en GTA V
    if (g_keys[0xE1]) p.buttons |= DS4_CROSS;                     // LShift -> Correr
    if (g_keys[0x2C]) p.buttons |= (g_vehicle_mode ? DS4_R1 : DS4_SQUARE); // Espacio -> Saltar / Freno mano
    if (g_keys[0x09] || g_keys[0x08]) p.buttons |= DS4_TRIANGLE;  // F / E -> Entrar vehículo
    if (g_keys[0x15]) p.buttons |= DS4_CIRCLE;                    // R -> Recargar
    if (g_keys[0x14]) p.buttons |= DS4_R1;                        // Q -> Cubrirse
    if (g_keys[0xE0]) p.buttons |= DS4_L3;                        // LCtrl -> Agacharse / Sigilo
    if (g_keys[0x19]) p.buttons |= DS4_TOUCHPAD;                  // V -> Cambiar cámara
    if (g_keys[0x29] || g_keys[0x10]) p.buttons |= DS4_OPTIONS;   // ESC / M -> Pausa / Mapa

    if (g_mouse_wheel != 0) {
        p.buttons |= DS4_L1; // Rueda -> Cambiar arma
        g_mouse_wheel = 0;
    }

    g_pad = p;
}

static void* HidWorkerThread(void*) {
    sceSysmoduleLoadModule(ORBIS_SYSMODULE_USBD);
    sceUsbdInit();

    float smooth_dx = 0.0f, smooth_dy = 0.0f;
    while (g_running) {
        UpdatePadFrame(smooth_dx, smooth_dy);
        sceKernelUsleep(8000); // ~125 Hz
    }
    return nullptr;
}

extern "C" int module_start(size_t argc, const void *args) {
    ScePthread thread;
    scePthreadCreate(&thread, nullptr, HidWorkerThread, nullptr, "KbmGta5Thread");
    return 0;
}

extern "C" int module_stop(size_t argc, const void *args) {
    g_running = false;
    return 0;
}
