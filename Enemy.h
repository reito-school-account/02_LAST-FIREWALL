#ifndef ENEMY_H_
#define ENEMY_H_

#include "StageDefinition.h"

// 敵の種類ごとの基本性能。
struct EnemyStats
{
	float speed;
	float radius;
	int hp;
	int coreDamage;
	int contactDamage;
	GScolor color;
};

EnemyStats Enemy_GetStats(EnemyKind kind);

// ノックバック速度の減衰（1/秒）。8 なら、初速 v で飛ばされる距離はおよそ v / 8 ピクセル。
constexpr float ENEMY_KNOCKBACK_DECAY = 8.0f;

// 戦場にいる敵1体ぶんの状態。
// ダメージは hp を減らすだけにして、撃破の処理（経験値・ドレイン）は StageRun がまとめて行う。
struct StageEnemy
{
	GSvector2 position;
	EnemyKind kind;
	int hp;
	int maxHp;

	// エンドレスモード等でウェーブ進行に応じて乗る基本倍率。通常ステージでは 1。
	float speedScale = 1.0f;
	float powerScale = 1.0f;

	// コアやダミーにぶつかって消える敵。撃破扱いにしない（経験値もドレインもなし）。
	bool reachedTarget = false;

	// 毎フレーム、範囲効果のオブザーバーが書き込む倍率。範囲外では 1。
	float fieldSlowScale = 1.0f;       // 移動速度の倍率（スロウフィールド）
	float attackScale = 1.0f;          // 敵の攻撃力の倍率（デバフビーコン）
	float damageTakenScale = 1.0f;     // 受けるダメージの倍率（デバフビーコン）

	// 命中で付く足止め（スロウタレット）。残り時間の間だけ効く。
	float hitSlowSeconds = 0.0f;
	float hitSlowScale = 1.0f;

	// ノックバック中の速度（ピクセル/秒）。時間とともに減衰する。
	GSvector2 knockVelocity = { 0.0f, 0.0f };
};

#endif
