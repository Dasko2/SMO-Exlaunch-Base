#include <cmath>
#include <initializer_list>
#include <cstring>
#include "core.hpp"
#include "game_api.hpp"
#include "lib.hpp"

namespace sd::hooks {
// --- portes des mouvements verrouillables (un hook par mouvement, offsets dans offsets.hpp)
#define X(slug, offset) \
  HOOK_DEFINE_TRAMPOLINE(Gate_##slug) { static bool Callback(void* self, u64 a) { if (core::locked(I_##slug)) return false; return Orig(self, a); } };
SD_MOVE_GATES(X)
#undef X

// --- captures : on ne bloque que le DÉMARRAGE (startHack) ; une capture en cours n'est jamais interrompue
HOOK_DEFINE_TRAMPOLINE(CaptureGate) {
  static void Callback(void* keeper, void* s1, void* s2, void* actor) {
    if (core::locked(I_capture)) return;
    for (void* s : {s1, s2})
      if (const char* cls = game::classOf(s))
        for (const auto& c : kCaptureClasses)
          if (!strcmp(c.cls, cls) && core::locked(c.item)) return;
    Orig(keeper, s1, s2, actor);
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

// --- invulnérabilité : animation de la roue et Étoile (20 s)
HOOK_DEFINE_TRAMPOLINE(DamageHook) { static void Callback(void* holder) { if (core::invulnerable()) return; Orig(holder); } };

// --- bonus à vie
HOOK_DEFINE_TRAMPOLINE(MaxLifeHook) { static int Callback(void* s) { return Orig(s) + core::save().heart; } };
HOOK_DEFINE_TRAMPOLINE(SpeedHook) { static float Callback(void* s) { return Orig(s) * (1.f + 0.10f * core::save().turbo); } };
// +8 % de hauteur par niveau ; la hauteur varie avec v² : on prend la racine.
HOOK_DEFINE_TRAMPOLINE(JumpMinHook) { static float Callback(void* s) { return Orig(s) * sqrtf(1.f + 0.08f * core::save().springs); } };
HOOK_DEFINE_TRAMPOLINE(JumpMaxHook) { static float Callback(void* s) { return Orig(s) * sqrtf(1.f + 0.08f * core::save().springs); } };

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
  if (HookJumpPowerMin) JumpMinHook::InstallAtOffset(HookJumpPowerMin);
  if (HookJumpPowerMax) JumpMaxHook::InstallAtOffset(HookJumpPowerMax);
}
}  // namespace sd::hooks
