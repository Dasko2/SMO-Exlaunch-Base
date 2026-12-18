#include "core.hpp"
#include <cstring>
#include "game_api.hpp"
#include "io.hpp"

namespace sd::core {
namespace {
Save g;
Config c;
bool animOn = false;
float holdOff = 0.f;           // attente avant les roues, le temps que la cinématique de Lune se termine
float sinceMoon = 99.f;        // secondes depuis la dernière Lune enregistrée
constexpr float kMoonDemoDelay = 7.f;
constexpr const char* kSavePath = "sd:/smo_double/save.bin";
constexpr u32 kMagic = 0x534D4F44, kVersion = 3;

u64 next() {  // xorshift64*, état sauvegardé
  u64 x = g.rng; x ^= x >> 12; x ^= x << 25; x ^= x >> 27; g.rng = x;
  return x * 0x2545F4914F6CDD1DULL;
}
u32 rnd(u32 n) { return n ? (u32)((next() >> 33) % n) : 0; }
int popcount(u64 v) { int n = 0; while (v) { n += v & 1; v >>= 1; } return n; }
bool bonusEligible(int b) {
  switch (b) {
    case B_Coeur: return g.heart < kBonus[b].max;
    case B_Turbo: return g.turbo < kBonus[b].max;
    case B_Ressorts: return g.springs < kBonus[b].max;
    case B_Bouclier: return g.shield < kBonus[b].max;
    case B_Coupon: return g.coupon < kBonus[b].max;
    case B_Etoile: return g.starTime <= 0.f;
    default: return true;  // Jackpot, Double gain (2e tirage = +50), Cadeau
  }
}
void applyBonus(DrawResult& r) {
  switch (r.bonus) {
    case B_Coeur: ++g.heart; break;
    case B_Turbo: ++g.turbo; break;
    case B_Ressorts: ++g.springs; break;
    case B_Jackpot: game::addCoinsRaw(50); break;  // non doublé
    case B_Double:
      if (!g.doubleCoins) g.doubleCoins = 1;
      else { r.bonusSecond = true; game::addCoinsRaw(50); }
      break;
    case B_Bouclier: g.shield = 1; break;
    case B_Coupon: g.coupon = 1; break;
    case B_Cadeau:
      if (g.lost) {
        int n = popcount(g.lost), k = (int)rnd((u32)n);
        for (int i = 0; i < ItemCount; ++i)
          if ((g.lost >> i) & 1 && k-- == 0) { g.lost &= ~(1ULL << i); break; }
      }
      break;
    case B_Etoile: g.starTime = 20.f; break;
  }
}
bool itemEligible(int i, int tier, int highActive) {
  if (!game::implemented(i)) return false;                          // pas de verrou connu : jamais tiré
  if ((g.lost >> i) & 1) return false;                              // jamais un malus déjà actif
  if (kItems[i].tier != tier) return false;
  int k = kItems[i].kingdom;
  if (k >= 0 && !((g.kingdoms >> k) & 1)) return false;             // royaume non visité
  if (tier == T_Eleve && (g.moonsTotal < 4 || highActive >= c.maxHigh || g.lastHigh)) return false;
  return true;
}
void drawOne(DrawResult& r) {
  memset(&r, 0, sizeof(r)); r.tier = -1; r.item = -1;
  bool hadShield = g.shield > 0;
  // --- bonus
  int w[BonusCount], tot = 0;
  for (int b = 0; b < BonusCount; ++b) { w[b] = bonusEligible(b) ? kBonus[b].weight : 0; tot += w[b]; }
  int pick = (int)rnd((u32)tot), b = 0;
  for (; b < BonusCount - 1; ++b) { if (pick < w[b]) break; pick -= w[b]; }
  r.bonus = (u8)b;
  applyBonus(r);
  // --- malus
  int lostN = popcount(g.lost), highActive = 0;
  for (int i = 0; i < ItemCount; ++i) if ((g.lost >> i) & 1 && kItems[i].tier == T_Eleve) ++highActive;
  bool blocked = lostN >= c.maxTotal || (lostN >= 5 && game::coins() < 50);  // plafond / pitié
  int cnt[TierCount] = {0, 0, 0};
  if (!blocked)
    for (int i = 0; i < ItemCount; ++i)
      if (itemEligible(i, kItems[i].tier, highActive)) ++cnt[kItems[i].tier];
  int tw = 0;
  for (int t = 0; t < TierCount; ++t) if (cnt[t]) { r.tierMask |= 1 << t; tw += kTierWeight[t]; }
  if (!r.tierMask) { r.spared = true; g.lastHigh = 0; return; }   // roue « Épargné »
  int p = (int)rnd((u32)tw), tier = 0;
  for (int t = 0; t < TierCount; ++t) {
    if (!(r.tierMask >> t & 1)) continue;
    if (p < kTierWeight[t]) { tier = t; break; }
    p -= kTierWeight[t];
  }
  for (int i = 0; i < ItemCount; ++i) if (itemEligible(i, tier, highActive)) r.pool[r.poolN++] = (u8)i;
  r.tier = (int8_t)tier;
  r.item = r.pool[rnd(r.poolN)];
  if (hadShield) { g.shield = 0; r.shielded = true; g.lastHigh = 0; return; }  // Bouclier : malus annulé
  g.lost |= 1ULL << r.item;
  g.lastHigh = tier == T_Eleve;
}
}  // namespace

void init() {
  c.load("sd:/smo_double/config.txt");
  size_t n = 0;
  if (!io::readFile(kSavePath, &g, sizeof(g), &n) || n != sizeof(g) || g.magic != kMagic || g.version != kVersion) {
    memset(&g, 0, sizeof(g));
    g.magic = kMagic; g.version = kVersion;
    uint64_t t; asm volatile("mrs %0, cntpct_el0" : "=r"(t));
    g.rng = t | 1;
    persist();
  }
}
Save& save() { return g; }
const Config& cfg() { return c; }
void persist() { io::writeFile(kSavePath, &g, sizeof(g)); }
bool isLost(int i) { return (g.lost >> i) & 1; }
int lostCount() { return popcount(g.lost); }
bool locked(int i) { return isLost(i) && !game::scripted(); }

void onMoon(u32 id, bool multi, bool shop) {
  if (sinceMoon < 3.f) return;   // la fonction du jeu peut être appelée plusieurs fois pour une même Lune
  if (id) {                      // identifiant connu : une Lune ne tire jamais deux fois
    for (int i = 0; i < g.nProcessed && i < 256; ++i) if (g.processed[i] == id) return;
    g.processed[g.nProcessed % 256] = id;
    if (g.nProcessed < 0xFFFF) ++g.nProcessed;
  }
  sinceMoon = 0.f;
  holdOff = kMoonDemoDelay;
  ++g.moonsTotal;
  if (!shop && g.queueN < 16) g.queue[g.queueN++] = multi ? 3 : 1;  // Crazy Cap : aucun tirage
  persist();
}
bool takeBatch(Batch& out) {
  int k = game::kingdom();
  if (k >= 0 && k < 32) g.kingdoms |= 1u << k;
  if (!g.queueN || animOn || holdOff > 0.f || !game::hasControl()) return false;
  out.n = g.queue[0];
  memmove(g.queue, g.queue + 1, 15); --g.queueN;
  for (int i = 0; i < out.n; ++i) drawOne(out.r[i]);   // l'un après l'autre, mêmes filtres
  persist();                                           // tiré et sauvegardé avant l'animation
  return true;
}
void tickTimers(float dt) {
  if (g.starTime > 0.f) g.starTime -= dt;
  if (game::rescueT > 0.f) game::rescueT -= dt;
  if (sinceMoon < 99.f) sinceMoon += dt;
  if (holdOff > 0.f) holdOff -= dt;
}
int price(int item) { int p = c.price(item); return g.coupon ? p / 2 : p; }
bool buy(int item) {
  if (!isLost(item)) return false;
  if (!game::spendCoins(price(item))) return false;
  g.lost &= ~(1ULL << item);
  g.coupon = 0;
  persist();
  return true;
}
void restoreFree(int item) { g.lost &= ~(1ULL << item); persist(); }
void restoreAll() { g.lost = 0; persist(); }
void setAnimActive(bool on) { animOn = on; }
bool invulnerable() { return animOn || g.starTime > 0.f || game::rescueT > 0.f; }
}  // namespace sd::core
