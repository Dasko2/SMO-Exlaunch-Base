#pragma once
#include "config.hpp"
#include "data.hpp"
namespace sd::core {
struct Save {                      // POD sauvegardé tel quel dans sd:/smo_double/save.bin
  u32 magic, version;
  u64 rng;
  u64 lost;                        // éléments verrouillés (= malus actifs)
  u8 heart, turbo, springs;        // niveaux des bonus à vie
  u8 doubleCoins, shield, coupon;
  u8 lastHigh;                     // le dernier tirage a donné un malus élevé
  u8 queueN; u8 queue[16];         // tirages en attente par Lune (1 ou 3)
  float starTime;                  // Étoile restante (s)
  u32 moonsTotal, kingdoms;        // Lunes obtenues, royaumes visités (masque)
  u16 nProcessed; u32 processed[256];  // identifiants de Lunes déjà traitées
};
struct DrawResult {
  u8 bonus; bool bonusSecond;      // Double gain tiré une 2e fois : +50 pièces
  u8 tierMask;                     // paliers éligibles (roue des paliers)
  int8_t tier; int16_t item;       // palier/élément du malus, -1 si épargné
  bool spared, shielded;
  u8 poolN; u8 pool[64];           // éléments de la roue d'éléments
};
struct Batch { int n; DrawResult r[3]; };

void init();
Save& save();
const Config& cfg();
void persist();
bool isLost(int item);
int lostCount();
bool locked(int item);             // pour les hooks (verrous suspendus en cinématique/boss)
void onMoon(u32 id, bool multi, bool shop);
bool takeBatch(Batch& out);        // tire si une Lune attend et que Mario a la main
void tickTimers(float dt);
int price(int item);               // prix courant (Coupon inclus)
bool buy(int item);
void restoreFree(int item);        // menu debug : sans pièces ni Coupon
void restoreAll();
void setAnimActive(bool on);
bool invulnerable();
}  // namespace sd::core
