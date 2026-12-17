#include <cmath>
#include <cstring>
#include "core.hpp"
#include "game_api.hpp"
#include "lib.hpp"

namespace sd::hooks {
// --- portes des mouvements verrouillables (un hook par mouvement, offsets dans offsets.hpp)
#define X(slug, offset) \
  HOOK_DEFINE_TRAMPOLINE(Gate_##slug) { static bool Callback(void* self) { if (core::locked(I_##slug)) return false; return Orig(self); } };
SD_MOVE_GATES(X)
#undef X

// --- captures : on ne bloque que le DÉMARRAGE ; une capture en cours n'est jamais interrompue
HOOK_DEFINE_TRAMPOLINE(CaptureGate) {
  static bool Callback(void* keeper, void* sensor) {
    if (core::locked(I_capture)) return false;
    if (const char* cls = game::classOf(sensor))
      for (const auto& c : kCaptureClasses)
        if (!strcmp(c.cls, cls) && core::locked(c.item)) return false;
    return Orig(keeper, sensor);
  }
};

// --- Lune obtenue : file d'attente des tirages (rien pour une Lune de la boutique Crazy Cap)
HOOK_DEFINE_TRAMPOLINE(MoonGet) {
  static void Callback(void* holder, const void* info) {
    Orig(holder, info);
    auto m = game::classify(info);
    core::onMoon(m.id, m.multi, m.shop);
  }
};
HOOK_DEFINE_TRAMPOLINE(SceneControl) { static void Callback(void* scene) { Orig(scene); game::bind(scene); } };
// --- scène détruite : on oublie ses pointeurs (évite d'appeler le jeu avec une scène qui n'existe plus)
HOOK_DEFINE_TRAMPOLINE(SceneDtor) { static void Callback(void* self) { game::unbind(self); Orig(self); } };

// --- pièces : Double gain (x2 sur les gains normaux, pas sur nos ajouts bruts ni les dépenses)
HOOK_DEFINE_TRAMPOLINE(AddCoinsHook) {
  static void Callback(void* h, int n) {
    if (!game::raw && n > 0 && core::save().doubleCoins) n *= 2;
    Orig(h, n);
  }
};

// --- invulnérabilité : animation des roues et Étoile (20 s)
HOOK_DEFINE_TRAMPOLINE(DamageHook) {
  static u64 Callback(void* self, u64 a, u64 b, u64 c) {
    if (core::invulnerable()) return 0;
    return Orig(self, a, b, c);
  }
};

// --- bonus à vie
HOOK_DEFINE_TRAMPOLINE(MaxLifeHook) { static int Callback(void* s) { return Orig(s) + core::save().heart; } };
HOOK_DEFINE_TRAMPOLINE(SpeedHook) { static float Callback(void* s) { return Orig(s) * (1.f + 0.10f * core::save().turbo); } };
HOOK_DEFINE_TRAMPOLINE(JumpHook) {
  // +8 % de hauteur par niveau. Si l'offset vise une vitesse initiale, la hauteur varie avec v² : on prend la racine.
  static float Callback(void* s) { return Orig(s) * sqrtf(1.f + 0.08f * core::save().springs); }
};

void installAll() {
  using namespace off;
#define X(slug, offset) if (offset) Gate_##slug::InstallAtOffset(offset);
  SD_MOVE_GATES(X)
#undef X
  if (HookCaptureStart) CaptureGate::InstallAtOffset(HookCaptureStart);
  if (HookMoonGet) MoonGet::InstallAtOffset(HookMoonGet);
  if (HookStageSceneControl) SceneControl::InstallAtOffset(HookStageSceneControl);
  if (HookStageSceneDtor) SceneDtor::InstallAtOffset(HookStageSceneDtor);
  if (AddCoins) AddCoinsHook::InstallAtOffset(AddCoins);
  if (HookDamage) DamageHook::InstallAtOffset(HookDamage);
  if (HookMaxLife) MaxLifeHook::InstallAtOffset(HookMaxLife);
  if (HookGroundSpeed) SpeedHook::InstallAtOffset(HookGroundSpeed);
  if (HookJumpPower) JumpHook::InstallAtOffset(HookJumpPower);
}
}  // namespace sd::hooks
