#pragma once
// ============================================================================
// OFFSETS SMO 1.0.0 (main.nso). 0 = hook désactivé / fonction absente.
// Lot 1 : les offsets ci-dessous viennent de la table des fonctions d'OdysseyDecomp
// (même base que celle de sead::system::Print = 0xB59E28). Les autres restent à 0.
// ============================================================================
#include <cstdint>
namespace sd::off {
// Fonctions appelées par le mod
constexpr uintptr_t GetHolder = 0;               // inutile : le holder est lu dans StageScene::mHolder (game_api.hpp)
constexpr uintptr_t GetPlayer = 0x4d2d48;        // rs::getPlayerActor(al::Scene const*)                    -> acteur Mario
constexpr uintptr_t GetCoins = 0x529c24;         // GameDataFunction::getCoinNum(GameDataHolderAccessor)
constexpr uintptr_t AddCoins = 0x529c10;         // GameDataFunction::addCoin(GameDataHolderWriter, int)   (aussi hookée : Double gain)
constexpr uintptr_t SubCoins = 0x529c18;         // GameDataFunction::subCoin(GameDataHolderWriter, int)   (dépenses de la boutique)
constexpr uintptr_t IsPause = 0x4ccae4;          // StageScene::isPause() const                             menu pause ouvert
constexpr uintptr_t PlayerHasControl = 0;        // bool  (void* player)
constexpr uintptr_t PlayerOnGround = 0;          // bool  (void* player)
constexpr uintptr_t IsDemoActive = 0x5508ec;     // rs::isActiveDemo(al::Scene const*)                      cinématique en cours
constexpr uintptr_t IsBossBattle = 0;            // bool  (void* holder)
constexpr uintptr_t GetWorldId = 0x528358;       // GameDataFunction::getCurrentWorldId(GameDataHolderAccessor)  (voir data.hpp)
constexpr uintptr_t PlaySe = 0;                  // void  (void* scene, const char*)
constexpr uintptr_t GetSensorHost = 0x8f1ec0;    // al::getSensorHost(al::HitSensor const*) -> LiveActor* (nom de classe d'une capture)
// Lecture des infos d'une Lune obtenue
constexpr uintptr_t ShineGetId = 0;              // int  (const void* shineInfo)
constexpr uintptr_t ShineIsMulti = 0;            // bool (const void* shineInfo)    Multi-Lune
constexpr uintptr_t ShineIsShopBuy = 0;          // bool (const void* shineInfo)    Lune achetée chez Crazy Cap
// Hooks
constexpr uintptr_t HookStageSceneControl = 0x4cc348; // StageScene::control()
constexpr uintptr_t HookStageSceneDtor = 0x4c85f8;    // StageScene::~StageScene() (D0) : on oublie la scène détruite
constexpr uintptr_t HookMoonGet = 0x52896c;           // GameDataFunction::setGotShine(GameDataHolderWriter, ShineInfo const*)
constexpr uintptr_t HookCaptureStart = 0x449138;     // PlayerHackKeeper::startHack(HitSensor*, HitSensor*, LiveActor*) : début d'une capture
constexpr uintptr_t HookDamage = 0x528810;           // GameDataFunction::damagePlayer(GameDataHolderWriter)
constexpr uintptr_t HookMaxLife = 0x528690;          // GameDataFunction::getPlayerHitPointMaxCurrent(GameDataHolderAccessor)
constexpr uintptr_t HookGroundSpeed = 0x43d044;      // PlayerConst::getNormalMaxSpeed() const
constexpr uintptr_t HookJumpPowerMin = 0x43d44c;     // PlayerConst::getJumpPowerMin() const
constexpr uintptr_t HookJumpPowerMax = 0x43d454;     // PlayerConst::getJumpPowerMax() const
}  // namespace sd::off

// Portes des mouvements : fonctions de PlayerInput / PlayerJudge qui renvoient « le mouvement peut démarrer ».
// Un hook par mouvement ; 0 = pas de porte trouvée (le mouvement n'est alors jamais tiré au sort comme malus).
//   roulade PlayerInput::isTriggerRolling | accroupissement ::isHoldSquat | lancer_tournoyant ::isTriggerSpinCap
//   saut_simple ::isTriggerJump | charge_sol ::isTriggerHipDrop | lancer_cappy ::isTriggerAction
//   saut_mural PlayerJudgeWallCatch::judge
#define SD_MOVE_GATES(X) \
  X(roulade, 0x44c888) X(salto_arriere, 0) X(lancer_haut, 0) X(lancer_bas, 0) X(accroupissement, 0x44d2a4) \
  X(accroche_rebord, 0) X(saut_longueur, 0) X(salto_lateral, 0) X(triple_saut, 0) \
  X(lancer_tournoyant, 0x44cddc) X(plongeon, 0) X(nage, 0) X(escalade_poteau, 0) X(saut_simple, 0x44c728) \
  X(saut_mural, 0x45c060) X(rebond_cappy, 0) X(charge_sol, 0x44c7ac) X(lancer_cappy, 0x44c6ec)
