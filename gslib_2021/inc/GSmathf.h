#ifndef GS_MATHF_H_
#define GS_MATHF_H_

#ifdef __cplusplus

#include <cmath>
#include <limits>
#include <algorithm>

// UnityのMathfクラス互換クラス
struct GSmathf {
public:
	// 円周率
	static float pi() {
		return 3.14159265358979f;
	}
	// 度からラジアンに変換する定数
	static float deg_to_rad() {
		return  pi() * 2.0f / 360.0f;
	}
	// ラジアンから度に変換する定数
	static float rad_to_deg() {
		return 1.0f / deg_to_rad();
	}
	// f の符号を返します
	static float sign(float f) {
		return f >= 0.0f ? 1.0f : -1.0f;
	}
	// 無限大を表現します
	static float infinity() {
		return std::numeric_limits<float>::infinity();
	}
	// 負の無限大を表現します
	static float negativeInfinity() {
		return -std::numeric_limits<float>::infinity();
	}
	// 与えられた最小 float 値と最大 float 値の範囲に値を制限します
	static float clamp(float value, float min, float max) {
		return (value < min) ? min : (value > max) ? max : value;
	}
	// 0 と 1 の間に値を制限し、その値を返します
	static float clamp01(float value) {
		return clamp(value, 0.0f, 1.0f);
	}
	// current から target まで、maxDelta のスピードで移動します
	static float moveTowards(float current, float target, float max_delta) {
		if (std::abs(target - current) <= max_delta)
			return target;
		return current + sign(target - current) * max_delta;
	}
	// a と b の間で t による線形補間します
	static float lerp(float a, float b, float t) {
		return a + (b - a) * clamp01(t);
	}
	// a と b の間で t による線形補間します。t に制限はありません
	static float lerpUnclamped(float a, float b, float t) {
		return a + (b - a) * t;
	}
	// 値 t は length より大きくはならず 0 より小さくはならず、その間をループします
	static float repeat(float t, float length) {
		return clamp(t - std::floor(t / length) * length, 0.0f, length);
	}
	// 値 t を行き来させます。 t は length より大きくなることも 0 より小さくなることもありません
	static float pingPong(float t, float length) {
		t = repeat(t, length * 2.0f);
		return length - std::abs(t - length);
	}
	// [a, b] の範囲内で補間する値 value を生成する線形パラメーター t を計算します
	static float inverseLerp(float a, float b, float value) {
		if (a != b)
			return clamp01((value - a) / (b - a));
		return 0.0f;
	}
	// 与えられた 2 つの角度（単位は度）間の最小の差を計算します
	static float deltaAngle(float current, float target) {
		float delta = repeat((target - current), 360.0f);
		if (delta > 180.0f)
			delta -= 360.0f;
		return delta;
	}
	// 角度用のlerpです。360 度の回転の場合は、正しく補間されないので注意してください。
	static float lerpAngle(float a, float b, float t) {
		float delta = repeat((b - a), 360.0f);
		if (delta > 180.0f)
			delta -= 360.0f;
		return a + delta * clamp01(t);
	}
	// 角度用のmoveTowardsです。360 度の回転の場合は、正しく補間されないので注意してください。
	static float moveTowardsAngle(float current, float target, float maxDelta) {
		float delta = deltaAngle(current, target);
		if (-maxDelta < delta && delta < maxDelta)
			return target;
		target = current + delta;
		return moveTowards(current, target, maxDelta);
	}
	// 徐々に時間をかけて望む目標に向かって値を変更します
	static float smoothDamp(float current, float target, float& currentVelocity, float smoothTime, float maxSpeed, float deltaTime) {
		// Based on Game Programming Gems 4 Chapter 1.10
		smoothTime = std::max(0.0001f, smoothTime);
		float omega = 2.0f / smoothTime;

		float x = omega * deltaTime;
		float exp = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
		float change = current - target;
		float originalTo = target;

		// Clamp maximum speed
		float maxChange = maxSpeed * smoothTime;
		change = clamp(change, -maxChange, maxChange);
		target = current - change;

		float temp = (currentVelocity + omega * change) * deltaTime;
		currentVelocity = (currentVelocity - omega * temp) * exp;
		float output = target + (change + temp) * exp;

		// Prevent overshooting
		if (originalTo - current > 0.0F == output > originalTo)
		{
			output = originalTo;
			currentVelocity = (output - originalTo) / deltaTime;
		}
		return output;
	}
	// 目標とする角度に向けて徐々に時間をかけて角度を変更します。度単位で指定します
	static float smoothDampAngle(float current, float target, float& currentVelocity, float smoothTime, float maxSpeed, float deltaTime) {
		target = current + deltaAngle(current, target);
		return smoothDamp(current, target, currentVelocity, smoothTime, maxSpeed, deltaTime);
	}
	// Min と Max の間で制限したスムージングで補間します。
	static float smoothStep(float from, float to, float t) {
		t = clamp01(t);
		t = -2.0f * t * t * t + 3.0f * t * t;
		return to * t + from * (1.0f - t);
	}
};

#endif

#endif
