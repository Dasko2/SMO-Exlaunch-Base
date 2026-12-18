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

// --- saut : un seul hook sur PlayerInput::isTriggerJump (saut simple, salto arrière = accroupi immobile, saut en longueur = accroupi en mouvement)
HOOK_DEFINE_TRAMPOLINE(JumpGate) {
  static bool Callback(void* self, u64 a) {
    if (core::locked(I_saut_simple)) return false;
    auto squat = game::fn<bool (*)(void*)>(off::InputHoldSquat);
    auto move = game::fn<bool (*)(void*)>(off::InputIsMove);
    if (squat && move && squat(self)) {
      if (core::locked(move(self) ? I_saut_longueur : I_salto_arriere)) return false;
    }
    return Orig(self, a);
  }
};
// --- triple saut : le compteur de sauts enchaînés ne dépasse pas 1 (double saut seulement)
HOOK_DEFINE_TRAMPOLINE(TripleGate) {
  static void Callback(void* self, const void* dir) {
    Orig(self, dir);
    if (core::locked(I_triple_saut)) { auto& c = *reinterpret_cast<u32*>(reinterpret_cast<char*>(self) + 8); if (c > 1) c = 1; }
  }
};
// --- nage : l'entrée dans l'eau est refusée, Mario revient au dernier point sûr (voir game::tickRescue)
HOOK_DEFINE_TRAMPOLINE(SwimGate) {
  static bool Callback(void* self) {
    bool r = Orig(self);
    if (r && core::locked(I_nage) && game::requestRescue()) return false;
    return r;
  }
};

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
HOOK_DEFINE_TRAMPOLINE(SceneControl) { static void Callback(void* scene) { Orig(scene); game::bind(scene); game::tickRescue(); } };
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
  if (HookInputJump) JumpGate::InstallAtOffset(HookInputJump);
  if (HookContinuousJump) TripleGate::InstallAtOffset(HookContinuousJump);
  if (HookInWater) SwimGate::InstallAtOffset(HookInWater);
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
