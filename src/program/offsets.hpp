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
// Entrées / états de Mario
constexpr uintptr_t HookInputJump = 0x44c728;        // PlayerInput::isTriggerJump() const : saut simple, salto arrière, saut en longueur
constexpr uintptr_t InputHoldSquat = 0x44d2a4;       // PlayerInput::isHoldSquat() const
constexpr uintptr_t InputIsMove = 0x44c3bc;          // PlayerInput::isMove() const
constexpr uintptr_t HookContinuousJump = 0x43e26c;   // PlayerContinuousJump::countUp(Vector3f const&) : compteur du triple saut
constexpr uintptr_t HookInWater = 0x459cac;          // PlayerJudgeInWater::judge() const : Mario entre dans l'eau (nage)
constexpr uintptr_t SafePointIsValid = 0x460c90;     // PlayerRecoverySafetyPoint::isValid() const
constexpr uintptr_t SafePointGet = 0x460d48;         // PlayerRecoverySafetyPoint::getSafetyPoint() const -> Vector3f const&
constexpr uintptr_t SetTrans = 0x8ee364;             // al::setTrans(LiveActor*, Vector3f const&)
constexpr uintptr_t SetVelocityZero = 0x8e2c68;      // al::setVelocityZero(LiveActor*)
constexpr uintptr_t PlayerSafePointField = 0x270;    // PlayerActorHakoniwa::mRecoverySafetyPoint
}  // namespace sd::off

// Portes des mouvements : fonctions qui renvoient « le mouvement peut démarrer ». 0 = pas de porte (jamais tiré au sort).
// Gérés à part dans hooks.cpp : saut_simple / salto_arriere / saut_longueur (HookInputJump), triple_saut (HookContinuousJump),
// nage (HookInWater : retour au dernier point sûr).
#define SD_MOVE_GATES(X) \
  X(roulade, 0x44c888) X(lancer_haut, 0) X(lancer_bas, 0) X(accroupissement, 0x44d2a4) \
  X(accroche_rebord, 0x45c060) X(salto_lateral, 0x43f0c4) X(lancer_tournoyant, 0x44cddc) \
  X(plongeon, 0x44c7e8) X(escalade_poteau, 0x45a8b0) X(saut_mural, 0x45d3f4) \
  X(rebond_cappy, 0x458c84) X(charge_sol, 0x44c7ac) X(lancer_cappy, 0x44c6ec)
