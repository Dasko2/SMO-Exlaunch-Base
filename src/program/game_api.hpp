#pragma once
// Accès au jeu. Toute fonction dont l'offset vaut 0 retombe sur une valeur neutre.
#include "lib.hpp"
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
  if (auto f = fn<void* (*)(void*)>(off::GetPlayer)) ctx.player = f(scene);
}
inline int coins() { auto f = fn<int (*)(void*)>(off::GetCoins); return (f && ctx.holder) ? f(ctx.holder) : 0; }
inline void addCoinsRaw(int n) {
  auto f = fn<void (*)(void*, int)>(off::AddCoins);
  if (!f || !ctx.holder) return;
  raw = true; f(ctx.holder, n); raw = false;
}
inline bool spendCoins(int n) { if (coins() < n) return false; addCoinsRaw(-n); return true; }
inline bool scripted() {
  auto d = fn<bool (*)(void*)>(off::IsDemoActive);
  auto b = fn<bool (*)(void*)>(off::IsBossBattle);
  return (d && ctx.scene && d(ctx.scene)) || (b && ctx.holder && b(ctx.holder));
}
inline bool hasControl() {
  auto f = fn<bool (*)(void*)>(off::PlayerHasControl);
  return ctx.player && (!f || f(ctx.player)) && !scripted();
}
inline bool onGround() {
  auto f = fn<bool (*)(void*)>(off::PlayerOnGround);
  return ctx.player && (!f || f(ctx.player));
}
inline int kingdom() { auto f = fn<int (*)(void*)>(off::GetWorldId); return (f && ctx.holder) ? f(ctx.holder) : -1; }
inline void playTick() { if (auto f = fn<void (*)(void*, const char*)>(off::PlaySe)) if (ctx.scene) f(ctx.scene, "Tick"); }
inline const char* classOf(void* sensor) {
  auto f = fn<const char* (*)(void*)>(off::ActorClassOfSensor);
  return (f && sensor) ? f(sensor) : nullptr;
}
struct MoonInfo { u32 id; bool multi; bool shop; };
inline MoonInfo classify(const void* s) {
  static u32 fallback = 1;
  auto id = fn<int (*)(const void*)>(off::ShineGetId);
  auto mu = fn<bool (*)(const void*)>(off::ShineIsMulti);
  auto sh = fn<bool (*)(const void*)>(off::ShineIsShopBuy);
  return {id ? (u32)id(s) : fallback++, mu && mu(s), sh && sh(s)};
}
}  // namespace sd::game
