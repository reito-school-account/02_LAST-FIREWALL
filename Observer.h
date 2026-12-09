#pragma once

#include "Enemy.h"
#include "player.h"
#include <vector>

constexpr int OBSERVER_MAX_LEVEL = 5;
// 進化に必要なレベル。攻撃オブザーバーと、組み合わせる特殊オブザーバーの両方がこのレベルに達していること。
constexpr int OBSERVER_EVOLVE_LEVEL = 3;
constexpr float OBSERVER_RADIUS = 14.0f;

enum class ObserverKind
{
	// 攻撃オブザーバー系
	Cannon,        // 低レート高ダメージ
	Turret,        // 通常
	Gatling,       // 高レート小ダメージ
	// 特殊オブザーバー系
	Healer,        // 回復
	Blast,         // 一定間隔の範囲攻撃
	Dummy,         // 壊されるまで敵のヘイトを集める
	Knockback,     // ダメージなしの押し返し
	SlowField,     // 範囲内の敵の足止め
	DebuffBeacon,  // 敵の攻撃力・防御力を下げる
	// 進化オブザーバー
	Drain,         // 攻撃 + 回復：敵の体力を吸い取る
	Missile,       // 攻撃 + 範囲攻撃：広範囲の爆風
	Bazooka,       // 攻撃 + ノックバック：吹き飛ばし
	SlowTurret,    // 攻撃 + スロウ：足止めしながら攻撃
	Division,      // 攻撃 + デバフ：最大HPの割合ダメージ
	Count
};

constexpr int OBSERVER_KIND_COUNT = static_cast<int>(ObserverKind::Count);

enum class ObserverClass
{
	Attack,
	Special,
	Evolved
};

struct PlacedObserver
{
	ObserverKind kind;
	ObserverKind baseKind;  // 進化したとき、元になった攻撃オブザーバー
	int level;
	GSvector2 position;
	float cooldown;

	float hp;               // ダミー用。0 のあいだは壊れていて、respawnSeconds で復活する
	float respawnSeconds;

	// 直近の攻撃と範囲効果の表示用
	GSvector2 aimTo;
	float effectSeconds;
	GSvector2 pulseCenter;
	float pulseRadius;
	float pulseSeconds;
};

struct ObserverManager
{
	std::vector<PlacedObserver> units;
};

const char* Observer_Name(ObserverKind kind);
const char* Observer_Description(ObserverKind kind);
ObserverClass Observer_Class(ObserverKind kind);
// 特殊オブザーバー special と組み合わせて進化した姿。進化先がなければ ObserverKind::Count。
ObserverKind Observer_EvolvedKind(ObserverKind special);

// 置いてある種類の番号。なければ -1。
int ObserverManager_Find(const ObserverManager& manager, ObserverKind kind);
void ObserverManager_Add(ObserverManager& manager, ObserverKind kind, GSvector2 position);
void ObserverManager_Upgrade(ObserverManager& manager, int index);
void ObserverManager_Evolve(ObserverManager& manager, int attackIndex, ObserverKind evolved);

// 範囲効果の適用、攻撃、回復をまとめて進める。
void ObserverManager_Update(ObserverManager& manager, std::vector<StageEnemy>& enemies, Player& player,
	GSvector2 core, int& coreHp, int coreMaxHp, float deltaSeconds);

// 敵が狙うダミー。壊れている、または置いていなければ nullptr。
PlacedObserver* ObserverManager_FindDecoy(ObserverManager& manager);
void Observer_DamageDecoy(PlacedObserver& decoy, float damage);

void ObserverManager_Draw(const ObserverManager& manager);
