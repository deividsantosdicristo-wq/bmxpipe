#include <mod/amlmod.h>
#include <mod/logger.h>
#include <chrono>
#include <cstdint>

MYMOD(net.bmxpipe.gtasa, BMXPipe, 0.1, BMXPipe)
NEEDGAME(com.rockstargames.gtasa)

// Ajustes
static const int   STICK_LIMITE = 80;     // quanto precisa mover o analogico (0-128)
static const int   JANELA_MS    = 300;    // tempo maximo entre baixo e cima
static const int   ESPERA_MS    = 1200;   // intervalo entre pulos
static const float FORCA_MIN    = 9.0f;
static const float FORCA_MAX    = 17.0f;

struct Vec { float x, y, z; };
// Inicio de CPad::NewState
struct Sticks { int16_t lx, ly, rx, ry; };

static void* (*GetPad)(int);
static void* (*FindPlayerVehicle)(int, bool);
static void  (*ApplyMoveForce)(void*, Vec);

static long long Agora() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

DECL_HOOKv(BmxProcessControl, void* self) {
    BmxProcessControl(self);
    if (self != FindPlayerVehicle(-1, false)) return;

    Sticks* s = (Sticks*)GetPad(0);
    static long long baixoEm = 0, puloEm = 0;
    long long t = Agora();

    if (s->ry > STICK_LIMITE) baixoEm = t;   // puxou para baixo
    else if (s->ry < -STICK_LIMITE && baixoEm && t - puloEm > ESPERA_MS) {
        long long dt = t - baixoEm;
        if (dt <= JANELA_MS) {
            // quanto mais rapido o movimento, mais alto o pulo
            float k = 1.0f - (float)dt / JANELA_MS;
            ApplyMoveForce(self, Vec{0.0f, 0.0f, FORCA_MIN + (FORCA_MAX - FORCA_MIN) * k});
            puloEm = t;
            logger->Info("Bunny hop: %lld ms", dt);
        }
        baixoEm = 0;
    }
}

ON_MOD_LOAD() {
    logger->SetTag("BMXPipe");
    void* h = aml->GetLibHandle("libGTASA.so");
    if (!h) { logger->Error("libGTASA.so nao encontrada"); return; }

    SET_TO(GetPad, aml->GetSym(h, "_ZN4CPad6GetPadEi"));
    SET_TO(FindPlayerVehicle, aml->GetSym(h, "_Z17FindPlayerVehicleib"));
    SET_TO(ApplyMoveForce, aml->GetSym(h, "_ZN9CPhysical14ApplyMoveForceE7CVector"));
    void* pc = (void*)aml->GetSym(h, "_ZN4CBmx14ProcessControlEv");

    if (!GetPad || !FindPlayerVehicle || !ApplyMoveForce || !pc) {
        logger->Error("Simbolo nao encontrado, mod desativado");
        return;
    }
    HOOK(BmxProcessControl, pc);
    logger->Info("Carregado");
}
