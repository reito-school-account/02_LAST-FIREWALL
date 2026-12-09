#include "Enemy.h"

EnemyStats Enemy_GetStats(EnemyKind kind)
{
	switch (kind)
	{
	case EnemyKind::Runner:
		return { 167.0f, 10.0f, 12, 8, 9, { 1.0f, 0.73f, 0.30f, 1.0f } };
	case EnemyKind::Brute:
		return { 69.0f, 17.0f, 48, 16, 16, { 0.83f, 0.45f, 1.0f, 1.0f } };
	default:
		return { 109.0f, 13.0f, 24, 10, 12, { 1.0f, 0.32f, 0.42f, 1.0f } };
	}
}
