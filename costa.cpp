// Costa Neon - Etapa 1 (C++)
// Um arquivo só:
//   PC (teste):  g++ -std=c++17 -O2 costa.cpp -o costa && ./costa
//   PS2:         make   (usa o PS2SDK e gera costa.elf)

#include <cmath>
#include <cstdio>
#include <vector>

// ============================================================
// LÓGICA DO JOGO (igual no PC e no PS2)
// ============================================================

struct Box   { float cx, cz, hx, hz, h; };          // prédio
struct City  { std::vector<Box> buildings; };
struct Car   { float x, z, heading, speed; };        // heading 0 = aponta para +Z
struct Input { float throttle; float steer; };       // -1..1

static const float CAR_RADIUS = 1.2f;
static const float MAX_SPEED  = 34.0f;
static const float ACCEL      = 18.0f;
static const float BRAKE      = 30.0f;
static const float DRAG       = 6.0f;
static const float TURN_RATE  = 2.2f;

static unsigned lcgNext(unsigned& s) {
    s = s * 1664525u + 1013904223u;
    return s;
}

void buildCity(City& city, int blocksX, int blocksZ, float cell, float road, unsigned seed) {
    city.buildings.clear();
    float offX = -(blocksX - 1) * cell * 0.5f;
    float offZ = -(blocksZ - 1) * cell * 0.5f;
    float half = (cell - road) * 0.4f;
    unsigned s = seed;
    for (int i = 0; i < blocksX; ++i) {
        for (int j = 0; j < blocksZ; ++j) {
            Box b;
            b.cx = offX + i * cell;
            b.cz = offZ + j * cell;
            b.hx = half;
            b.hz = half;
            b.h  = 12.0f + (lcgNext(s) % 480) / 10.0f;
            city.buildings.push_back(b);
        }
    }
}

static void pushOut(float& x, float& z, float& speed, const Box& b) {
    float minX = b.cx - b.hx, maxX = b.cx + b.hx;
    float minZ = b.cz - b.hz, maxZ = b.cz + b.hz;
    float qx = x < minX ? minX : (x > maxX ? maxX : x);
    float qz = z < minZ ? minZ : (z > maxZ ? maxZ : z);
    float dx = x - qx, dz = z - qz;
    float d2 = dx * dx + dz * dz;
    if (d2 >= CAR_RADIUS * CAR_RADIUS) return;

    float d = std::sqrt(d2);
    if (d > 1e-4f) {
        float push = (CAR_RADIUS - d) / d;
        x += dx * push;
        z += dz * push;
    } else {
        float left = x - minX, right = maxX - x, back = z - minZ, front = maxZ - z;
        float m = left;
        int face = 0;
        if (right < m) { m = right; face = 1; }
        if (back  < m) { m = back;  face = 2; }
        if (front < m) { m = front; face = 3; }
        if (face == 0) x = minX - CAR_RADIUS;
        if (face == 1) x = maxX + CAR_RADIUS;
        if (face == 2) z = minZ - CAR_RADIUS;
        if (face == 3) z = maxZ + CAR_RADIUS;
    }
    speed *= 0.2f;
}

void updateCar(Car& car, const Input& in, float dt, const City& city) {
    if (in.throttle > 0.0f) {
        car.speed += ACCEL * in.throttle * dt;
    } else if (in.throttle < 0.0f) {
        float k = (car.speed > 0.5f) ? -BRAKE : -ACCEL * 0.5f;
        car.speed += k * (-in.throttle) * dt;
    } else {
        float d = DRAG * dt;
        if (car.speed > 0.0f) car.speed = (car.speed - d < 0.0f) ? 0.0f : car.speed - d;
        else                  car.speed = (car.speed + d > 0.0f) ? 0.0f : car.speed + d;
    }
    if (car.speed >  MAX_SPEED)         car.speed =  MAX_SPEED;
    if (car.speed < -MAX_SPEED * 0.35f) car.speed = -MAX_SPEED * 0.35f;

    float steerK = std::fabs(car.speed) / 10.0f;
    if (steerK > 1.0f) steerK = 1.0f;
    float sign = (car.speed < 0.0f) ? -1.0f : 1.0f;
    car.heading += in.steer * TURN_RATE * steerK * sign * dt;

    float nx = car.x + std::sin(car.heading) * car.speed * dt;
    float nz = car.z + std::cos(car.heading) * car.speed * dt;
    for (const Box& b : city.buildings) pushOut(nx, nz, car.speed, b);
    car.x = nx;
    car.z = nz;
}

// ============================================================
// PS2 (só compila com o PS2SDK, flag -DPS2)
// ============================================================
#ifdef PS2
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <libpad.h>
#include <gsKit.h>
#include <dmaKit.h>

static char padBuf[256] __attribute__((aligned(64)));

static void initPad() {
    SifInitRpc(0);
    SifLoadModule("rom0:SIO2MAN", 0, NULL);
    SifLoadModule("rom0:PADMAN", 0, NULL);
    padInit(0);
    padPortOpen(0, 0, padBuf);
    while (padGetState(0, 0) != PAD_STATE_STABLE &&
           padGetState(0, 0) != PAD_STATE_FINDCTRL) { }
}

static u64 color(int r, int g, int b) { return GS_SETREG_RGBAQ(r, g, b, 0x80, 0x00); }

static const float SCALE = 2.0f;              // pixels por metro
static const float SW = 640.0f, SH = 448.0f;

static void toScreen(float wx, float wz, const Car& car, float& sx, float& sy) {
    sx = SW * 0.5f + (wx - car.x) * SCALE;
    sy = SH * 0.5f - (wz - car.z) * SCALE;
}

int main() {
    GSGLOBAL* gs = gsKit_init_global();
    dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STD_OFF, D_CTRL_RCYC_OFF, D_CTRL_ENABLE_ON);
    dmaKit_chan_init(DMA_CHANNEL_GIF);
    gsKit_init_screen(gs);
    gsKit_mode_switch(gs, GS_ONESHOT);
    initPad();

    City city;
    buildCity(city, 8, 8, 74.0f, 12.0f, 1234u);
    Car car{0.0f, 0.0f, 0.0f, 0.0f};

    while (true) {
        struct padButtonStatus pad;
        padRead(0, 0, &pad);
        Input in;
        in.throttle = (128.0f - pad.ljoy_v) / 128.0f;   // cima = acelera
        in.steer    = (pad.ljoy_h - 128.0f) / 128.0f;    // direita = vira à direita
        updateCar(car, in, 1.0f / 60.0f, city);

        gsKit_clear(gs, color(0x10, 0x10, 0x30));
        for (const Box& b : city.buildings) {
            float x1, y1, x2, y2;
            toScreen(b.cx - b.hx, b.cz + b.hz, car, x1, y1);
            toScreen(b.cx + b.hx, b.cz - b.hz, car, x2, y2);
            gsKit_prim_sprite(gs, x1, y1, x2, y2, 1, color(0x5a, 0x4a, 0x8a));
        }
        gsKit_prim_sprite(gs, SW * 0.5f - 6, SH * 0.5f - 6, SW * 0.5f + 6, SH * 0.5f + 6,
                          1, color(0xff, 0xd2, 0x3f));
        gsKit_queue_exec(gs);
        gsKit_sync_flip(gs);
    }
    return 0;
}

// ============================================================
// PC (teste): dirige o carro e confere se ele atravessa prédios
// ============================================================
#else
int main() {
    City city;
    buildCity(city, 8, 8, 74.0f, 12.0f, 1234u);
    Car car{0.0f, 0.0f, 0.0f, 0.0f};
    Input acelera{1.0f, 0.0f};
    Input vira{0.6f, 0.4f};
    const float dt = 1.0f / 60.0f;
    int violations = 0;

    for (int frame = 0; frame < 60 * 40; ++frame) {
        updateCar(car, (frame < 60 * 25) ? acelera : vira, dt, city);
        for (const Box& b : city.buildings) {
            float qx = std::fmax(b.cx - b.hx, std::fmin(car.x, b.cx + b.hx));
            float qz = std::fmax(b.cz - b.hz, std::fmin(car.z, b.cz + b.hz));
            if (std::hypot(car.x - qx, car.z - qz) < CAR_RADIUS - 0.01f) { ++violations; break; }
        }
        if (frame % 300 == 0)
            std::printf("t=%5.1fs  x=%8.2f  z=%8.2f  vel=%6.2f m/s\n",
                        frame * dt, car.x, car.z, car.speed);
    }
    std::printf("prédios: %zu | atravessou: %d vezes\n", city.buildings.size(), violations);
    return violations == 0 ? 0 : 1;
}
#endif
