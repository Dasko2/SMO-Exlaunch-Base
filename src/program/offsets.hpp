#pragma once
// ============================================================================
// OFFSETS SMO 1.0.0 (main.nso) — À REMPLIR. 0 = hook désactivé / fonction absente.
// Je n'ai pas la carte des symboles ici : prends-les dans ta map (Ghidra/OdysseyDecomp).
// ============================================================================
#include <cstdint>
namespace sd::off {
// Fonctions appelées par le mod
constexpr uintptr_t GetHolder = 0;        // void* (void* scene)             -> GameDataHolder
constexpr uintptr_t GetPlayer = 0;        // void* (void* scene)             -> acteur Mario
constexpr uintptr_t GetCoins = 0;         // int   (void* holder)
constexpr uintptr_t AddCoins = 0;         // void  (void* holder, int n)     (aussi hookée : Double gain)
constexpr uintptr_t PlayerHasControl = 0; // bool  (void* player)            Mario a repris la main
constexpr uintptr_t PlayerOnGround = 0;   // bool  (void* player)
constexpr uintptr_t IsDemoActive = 0;     // bool  (void* scene)             cinématique / séquence scriptée
constexpr uintptr_t IsBossBattle = 0;     // bool  (void* holder)
constexpr uintptr_t GetWorldId = 0;       // int   (void* holder)            royaume courant (voir data.hpp)
constexpr uintptr_t PlaySe = 0;           // void  (void* scene, const char*) son « tic » (optionnel)
constexpr uintptr_t ActorClassOfSensor = 0; // const char* (void* sensor)
// Lecture des infos d'une Lune obtenue
constexpr uintptr_t ShineGetId = 0;       // int  (const void* shineInfo)
constexpr uintptr_t ShineIsMulti = 0;     // bool (const void* shineInfo)    Multi-Lune
constexpr uintptr_t ShineIsShopBuy = 0;   // bool (const void* shineInfo)    Lune achetée chez Crazy Cap
// Hooks
constexpr uintptr_t HookStageSceneControl = 0; // void (void* scene)
constexpr uintptr_t HookMoonGet = 0;           // void (void* holder, const void* shineInfo)
constexpr uintptr_t HookCaptureStart = 0;      // bool (void* hackKeeper, void* sensor) : démarre une capture
constexpr uintptr_t HookDamage = 0;            // u64  (void* self, a, b, c)       dégâts subis par Mario
constexpr uintptr_t HookMaxLife = 0;           // int  (void* self)
constexpr uintptr_t HookGroundSpeed = 0;       // float(void* self)
constexpr uintptr_t HookJumpPower = 0;         // float(void* self)               vitesse initiale du saut
}  // namespace sd::off

// Portes des mouvements : bool f(void* self) qui renvoie « le mouvement peut démarrer ».
// Un hook par mouvement ; la marche n'en a pas (jamais verrouillée).
#define SD_MOVE_GATES(X) \
  X(roulade, 0) X(salto_arriere, 0) X(lancer_haut, 0) X(lancer_bas, 0) X(accroupissement, 0) \
  X(accroche_rebord, 0) X(saut_longueur, 0) X(salto_lateral, 0) X(triple_saut, 0) \
  X(lancer_tournoyant, 0) X(plongeon, 0) X(nage, 0) X(escalade_poteau, 0) X(saut_simple, 0) \
  X(saut_mural, 0) X(rebond_cappy, 0) X(charge_sol, 0) X(lancer_cappy, 0)
