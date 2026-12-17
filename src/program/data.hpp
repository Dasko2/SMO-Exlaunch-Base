#pragma once
// Tables de données : éléments verrouillables, paliers, bonus.
#include <cstdint>
namespace sd {
using u8 = uint8_t; using u16 = uint16_t; using u32 = uint32_t; using u64 = uint64_t;

enum Tier : u8 { T_Faible, T_Moyen, T_Eleve, TierCount };
enum Kind : u8 { K_Move, K_Capture };

constexpr int kTierWeight[TierCount] = {50, 35, 15};
constexpr int kTierDefaultPrice[TierCount] = {300, 800, 2000};
constexpr const char* kTierName[TierCount] = {"Faible", "Moyen", "Élevé"};

// Royaumes (indices) : 0 Chapeau, 1 Cascade, 2 Sable, 3 Lac, 4 Forêt, 5 Nuages,
// 6 Perdu, 7 Métro, 8 Neige, 9 Mer, 10 Festin, 11 Ruines, 12 Bowser, 13 Lune, 14 Champignon.
// -1 = disponible dès le départ. Table réglable : mettre -1 en cas de doute.
#define SD_ITEMS(X) \
 X(roulade,"Roulade",K_Move,T_Faible,-1) X(salto_arriere,"Salto arrière",K_Move,T_Faible,-1) \
 X(lancer_haut,"Lancer haut",K_Move,T_Faible,-1) X(lancer_bas,"Lancer bas",K_Move,T_Faible,-1) \
 X(accroupissement,"Accroupissement",K_Move,T_Faible,-1) X(accroche_rebord,"Accroche de rebord",K_Move,T_Faible,-1) \
 X(saut_longueur,"Saut en longueur",K_Move,T_Moyen,-1) X(salto_lateral,"Salto latéral",K_Move,T_Moyen,-1) \
 X(triple_saut,"Triple saut",K_Move,T_Moyen,-1) X(lancer_tournoyant,"Lancer tournoyant",K_Move,T_Moyen,-1) \
 X(plongeon,"Plongeon",K_Move,T_Moyen,-1) X(nage,"Nage",K_Move,T_Moyen,-1) \
 X(escalade_poteau,"Escalade de poteau",K_Move,T_Moyen,-1) \
 X(saut_simple,"Saut simple",K_Move,T_Eleve,-1) X(saut_mural,"Saut mural",K_Move,T_Eleve,-1) \
 X(rebond_cappy,"Rebond sur Cappy",K_Move,T_Eleve,-1) X(charge_sol,"Charge au sol",K_Move,T_Eleve,-1) \
 X(lancer_cappy,"Lancer de Cappy",K_Move,T_Eleve,-1) X(capture,"Capture (action)",K_Move,T_Eleve,-1) \
 X(goomba,"Goomba",K_Capture,T_Faible,0) X(lakitu,"Lakitu",K_Capture,T_Faible,-1) \
 X(grenouille,"Grenouille",K_Capture,T_Faible,0) X(jumelles,"Jumelles",K_Capture,T_Faible,-1) \
 X(plaque_egout,"Plaque d'égout",K_Capture,T_Faible,7) X(moe_eye,"Moe-Eye",K_Capture,T_Faible,2) \
 X(pylone,"Pylône électrique",K_Capture,T_Faible,7) X(bulle_lave,"Bulle de lave",K_Capture,T_Faible,-1) \
 X(taxi,"Taxi",K_Capture,T_Faible,7) X(scooter,"Scooter",K_Capture,T_Faible,7) \
 X(voiture_tc,"Voiture télécommandée",K_Capture,T_Faible,7) X(cactus,"Cactus",K_Capture,T_Faible,2) \
 X(statue,"Statue",K_Capture,T_Faible,-1) \
 X(cheep_cheep,"Cheep Cheep",K_Capture,T_Moyen,-1) X(pokio,"Pokio",K_Capture,T_Moyen,-1) \
 X(frere_marteau,"Frère Marteau",K_Capture,T_Moyen,-1) X(frere_feu,"Frère Feu",K_Capture,T_Moyen,-1) \
 X(frere_boomerang,"Frère Boomerang",K_Capture,T_Moyen,-1) X(chomp,"Chomp",K_Capture,T_Moyen,1) \
 X(chenille,"Chenille tropicale",K_Capture,T_Moyen,-1) X(glydon,"Glydon",K_Capture,T_Moyen,-1) \
 X(jaxi,"Jaxi",K_Capture,T_Moyen,2) X(coffre,"Coffre à pièces",K_Capture,T_Moyen,-1) \
 X(parabones,"Parabones",K_Capture,T_Moyen,-1) X(plante_piranha,"Plante piranha empoisonnée",K_Capture,T_Moyen,-1) \
 X(volbonan,"Volbonan",K_Capture,T_Moyen,-1) X(gushen,"Gushen",K_Capture,T_Moyen,-1) \
 X(sherm,"Sherm",K_Capture,T_Moyen,-1) X(mini_fusee,"Mini-fusée",K_Capture,T_Moyen,-1) \
 X(fermeture_eclair,"Fermeture éclair",K_Capture,T_Moyen,-1) \
 X(bill_balle,"Bill Balle",K_Capture,T_Eleve,-1) X(banzai_bill,"Banzai Bill",K_Capture,T_Eleve,-1) \
 X(trex,"T-Rex",K_Capture,T_Eleve,1) X(uproot,"Uproot",K_Capture,T_Eleve,4) \
 X(mechawiggler,"Mechawiggler",K_Capture,T_Eleve,4) X(yoshi,"Yoshi",K_Capture,T_Eleve,4) \
 X(bowser,"Bowser",K_Capture,T_Eleve,12)

enum ItemId : u8 {
#define X(s, l, k, t, r) I_##s,
  SD_ITEMS(X)
#undef X
  ItemCount
};
static_assert(ItemCount <= 64, "le masque des éléments perdus tient sur 64 bits");

struct ItemInfo { const char* slug; const char* label; Kind kind; Tier tier; int kingdom; };
inline constexpr ItemInfo kItems[ItemCount] = {
#define X(s, l, k, t, r) {#s, l, k, t, r},
  SD_ITEMS(X)
#undef X
};

// Noms de classe d'acteur du jeu pour filtrer les captures (À VÉRIFIER sur la 1.0.0).
struct CaptureClass { ItemId item; const char* cls; };
inline constexpr CaptureClass kCaptureClasses[] = {
  {I_goomba, "Kuribo"}, {I_lakitu, "Tsukkun"}, {I_grenouille, "Frog"}, {I_plaque_egout, "Manhole"},
  {I_moe_eye, "Gamane"}, {I_frere_marteau, "HammerBros"}, {I_frere_feu, "FireBros"},
  {I_frere_boomerang, "BoomerangBros"}, {I_chomp, "Wanwan"}, {I_trex, "TRex"}, {I_yoshi, "Yoshi"},
  {I_bowser, "Koopa"}, {I_banzai_bill, "KillerLauncherMagnum"}, {I_bill_balle, "KillerLauncher"},
};

enum BonusId : u8 { B_Coeur, B_Turbo, B_Ressorts, B_Jackpot, B_Double, B_Bouclier, B_Coupon, B_Cadeau, B_Etoile, BonusCount };
struct BonusInfo { const char* label; int weight; int max; };  // max 0 = sans limite de niveaux
inline constexpr BonusInfo kBonus[BonusCount] = {
  {"Cœur en plus", 14, 3}, {"Turbo", 14, 3}, {"Ressorts", 12, 3}, {"Jackpot", 20, 0}, {"Double gain", 10, 0},
  {"Bouclier", 8, 1}, {"Coupon", 10, 1}, {"Cadeau", 7, 0}, {"Étoile", 5, 0}};  // total 100
}  // namespace sd
