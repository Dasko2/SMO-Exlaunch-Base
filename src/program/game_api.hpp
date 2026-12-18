#pragma once
// Accès au jeu. Toute fonction dont l'offset vaut 0 retombe sur une valeur neutre.
#include <cstring>
#include "lib.hpp"
#include <game/StageScene/StageScene.h>
#include <al/Library/LiveActor/LiveActor.h>
#include "data.hpp"
#include "offsets.hpp"
namespace sd::game {
struct Ctx { void* scene = nullptr; void* holder = nullptr; void* player = nullptr; };
inline Ctx ctx;
inline bool raw = false;  // vrai pendant nos propres ajouts de pièces (pas de doublement)

template <typename F> inline F fn(uintptr_t o) {
  return o ? reinterpret_cast<F>(exl::util::modules::GetTargetOffset(o)) : nullptr;
}
inline void bind(void* scene) {
  ctx.scene = scene;
  if (auto f = fn<void* (*)(void*)>(off::GetHolder)) ctx.holder = f(scene);
  else {
    // GameDataHolderAccessor = un seul pointeur (GameDataHolder*) : on le copie tel quel
    auto* st = reinterpret_cast<StageScene*>(scene);
    void* h = nullptr;
    memcpy(&h, &st->mHolder, sizeof(h));
    ctx.holder = h;
  }
  if (auto f = fn<void* (*)(void*)>(off::GetPlayer)) ctx.player = f(scene);
}
inline void unbind(void* scene) { if (ctx.scene == scene) ctx = Ctx{}; }   // scène détruite : plus de pointeur périmé
inline bool inScene() { return ctx.scene != nullptr; }
inline bool paused() {
  auto f = fn<bool (*)(void*)>(off::IsPause);
  return f && ctx.scene && f(ctx.scene);
}
// Menu pause du jeu : curseur réel de la liste (Continuer, Jouer en duo, Mode d'emploi, Sauvegarder, Options)
struct PauseList { bool main; int cur; int count; };   // main = liste principale affichée
inline PauseList pauseList() {
  PauseList r{false, 0, 0};
  auto* st = reinterpret_cast<StageScene*>(ctx.scene);
  if (!st || !paused()) return r;
  auto* pm = st->mStatePauseMenu;
  auto* sp = pm ? pm->mSelectParts : nullptr;
  if (!sp) return r;
  r.cur = sp->mCursorItemIdx; r.count = sp->mMaxSelectParts;
  bool optionOpen = pm->mStateOption && !pm->mStateOption->isDead();
  r.main = sp->mRootLayout && sp->mRootLayout->mIsAlive && !optionOpen && r.count >= 2 && r.count <= 10 && r.cur >= 0 && r.cur < r.count;
  return r;
}
inline int coins() { auto f = fn<int (*)(void*)>(off::GetCoins); return (f && ctx.holder) ? f(ctx.holder) : 0; }
inline void addCoinsRaw(int n) {
  auto f = fn<void (*)(void*, int)>(off::AddCoins);
  if (!f || !ctx.holder) return;
  raw = true; f(ctx.holder, n); raw = false;
}
inline bool spendCoins(int n) {
  if (coins() < n) return false;
  if (auto f = fn<void (*)(void*, int)>(off::SubCoins)) { if (ctx.holder) f(ctx.holder, n); return true; }
  addCoinsRaw(-n);
  return true;
}
inline bool scripted() {
  auto d = fn<bool (*)(void*)>(off::IsDemoActive);
  auto b = fn<bool (*)(void*)>(off::IsBossBattle);
  return (d && ctx.scene && d(ctx.scene)) || (b && ctx.holder && b(ctx.holder));
}
inline bool hasControl() {
  auto f = fn<bool (*)(void*)>(off::PlayerHasControl);
  return ctx.player && (!f || f(ctx.player)) && !scripted() && !paused();
}
inline bool onGround() {
  auto f = fn<bool (*)(void*)>(off::PlayerOnGround);
  return ctx.player && (!f || f(ctx.player));
}
inline int kingdom() { auto f = fn<int (*)(void*)>(off::GetWorldId); return (f && ctx.holder) ? f(ctx.holder) : -1; }
inline void playTick() { if (auto f = fn<void (*)(void*, const char*)>(off::PlaySe)) if (ctx.scene) f(ctx.scene, "Tick"); }
inline const char* classOf(void* sensor) {   // nom de l'acteur qui possède le capteur (ex. « Kuribo »)
  auto f = fn<void* (*)(const void*)>(off::GetSensorHost);
  if (!f || !sensor) return nullptr;
  auto* a = static_cast<al::LiveActor*>(f(sensor));
  return a ? a->mActorName : nullptr;
}
// Un élément n'est tiré au sort que si le mod sait réellement le verrouiller
inline bool implemented(int id) {
  switch (id) {
    case I_saut_simple: case I_salto_arriere: case I_saut_longueur: return off::HookInputJump != 0;
    case I_triple_saut: return off::HookContinuousJump != 0;
    case I_nage: return off::HookInWater != 0 && off::SafePointGet != 0 && off::SetTrans != 0;
#define X(slug, offset) case I_##slug: return offset != 0;
    SD_MOVE_GATES(X)
#undef X
    case I_capture: return off::HookCaptureStart != 0;
    default: break;
  }
  if (kItems[id].kind != K_Capture || !off::HookCaptureStart || !off::GetSensorHost) return false;
  for (const auto& c : kCaptureClasses) if (c.item == id) return true;
  return false;
}
// --- nage verrouillée : retour au dernier point sûr (comme la bulle du mode assisté)
inline float rescueT = 0.f;          // > 0 : une bulle de retour vient d'avoir lieu (invulnérable, affichage)
inline bool rescuePending = false;
inline void* safePoint() {
  if (!ctx.player) return nullptr;
  void* p = *reinterpret_cast<void**>(reinterpret_cast<char*>(ctx.player) + off::PlayerSafePointField);
  auto valid = fn<bool (*)(const void*)>(off::SafePointIsValid);
  return (p && (!valid || valid(p))) ? p : nullptr;
}
inline bool requestRescue() { if (!safePoint()) return false; rescuePending = true; return true; }   // faux : pas de point sûr, Mario nage normalement
inline void tickRescue() {
  if (!rescuePending) return;
  rescuePending = false;
  void* sp = safePoint();
  auto get = fn<const void* (*)(const void*)>(off::SafePointGet);
  auto set = fn<void (*)(void*, const void*)>(off::SetTrans);
  auto zero = fn<void (*)(void*)>(off::SetVelocityZero);
  if (!sp || !get || !set) return;
  set(ctx.player, get(sp));
  if (zero) zero(ctx.player);
  rescueT = 2.2f;
}
struct MoonInfo { u32 id; bool multi; bool shop; };
inline MoonInfo classify(const void* s) {
  // id = 0 : identifiant inconnu (offset ShineGetId à 0) ; core::onMoon ne déduplique alors pas par identifiant
  auto id = fn<int (*)(const void*)>(off::ShineGetId);
  auto mu = fn<bool (*)(const void*)>(off::ShineIsMulti);
  auto sh = fn<bool (*)(const void*)>(off::ShineIsShopBuy);
  return {id ? (u32)id(s) : 0u, mu && mu(s), sh && sh(s)};
}
}  // namespace sd::game
