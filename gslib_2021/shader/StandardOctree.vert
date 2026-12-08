#version 330
layout(location = 0) in vec4  in_Position;      // 頂点座標
layout(location = 2) in vec3  in_Normal;        // 法線ベクトル
layout(location = 8) in vec2  in_TexCoord;      // テクスチャ座標
layout(location = 9) in vec2  in_TexCoord2;     // テクスチャ座標（ライトマップ用）
layout(location = 14) in vec3 in_Tangent;       // 接ベクトル
layout(location = 15) in vec3 in_Binormal;      // 従法線ベクトル

out vec4 v_WorldPosition;                       // 頂点座標
out vec3 v_WorldNormal;                         // 法線ベクトル
out vec3 v_WorldTangent;                        // 接ベクトル
out vec3 v_WorldBinormal;                       // 従法線ベクトル
out vec2 v_TexCoord;                            // テクスチャ座標
out vec2 v_TexCoord2;                           // ライトマップ用のテクスチャ座標

// 透視変換行列
uniform mat4 gs_ModelViewProjectionMatrix;
// モデルビュー変換行列
uniform mat4 gs_ModelViewMatrix;
// 視点の座標
uniform vec3 gs_ViewPosition;

// フォグパラメータ
uniform int   gs_FogEnable;
uniform int   gs_FogMode;
uniform float gs_FogDensity;
uniform float gs_FogStart;
uniform float gs_FogEnd;
// フォグの影響度
out float v_FogFactor;

// フォグの影響度を計算する
float FogFactor(vec4 worldPosition) {
    if (gs_FogEnable == 0) {
        return 1.0;
    }
    float fogDistance = distance(worldPosition.xyz, gs_ViewPosition.xyz);
    float fogFactor = 0.0;
    if (gs_FogMode == 0) {
        // GL_EXP
	     float fogExpornent = fogDistance * gs_FogDensity;
        fogFactor = exp(-fogExpornent);
    } else if (gs_FogMode == 1) {
        // GL_EXP2
	     float fogExpornent = fogDistance * gs_FogDensity;
        fogExpornent = fogExpornent * fogExpornent;
        fogFactor = exp(-fogExpornent);
    } else {
        // GL_LINEAR
        fogFactor = (gs_FogEnd - fogDistance) / (gs_FogEnd - gs_FogStart);
    }
    return clamp(fogFactor, 0.0, 1.0);
}

// 補助ライトパラメータ
uniform int   gs_AuxLightCount;
uniform vec4  gs_AuxLightDiffuse[16];
uniform vec4  gs_AuxLightPosition[16];
uniform vec3 gs_AuxLightSpotDirection[16];
uniform vec4 gs_AuxLightSpotCutoff[16];
// 補助ライトカラー
out vec3 v_AuxLightColor;
// 円周率
const float PI = 3.1415926;
// 補助ライトの計算
vec3 AuxLightColor(vec3 position, vec3 normal) {
    vec3 col = vec3(0.0, 0.0, 0.0);
    vec3 N = normalize(normal);
    for (int i = 0; i < gs_AuxLightCount; ++i) {
        vec3 L = gs_AuxLightPosition[i].xyz - position;
        float distance = length(L);
        L *= (1.0 / distance);
        float NdL = max(dot(N, L), 0.0);
        float attenuation = smoothstep(gs_AuxLightPosition[i].w, 0.0, distance);
        if (gs_AuxLightSpotCutoff[i].x != 180.0) {
            float spotDot = max(dot(-L, normalize(gs_AuxLightSpotDirection[i])), 0.0); 
	         attenuation *= smoothstep(gs_AuxLightSpotCutoff[i].z, gs_AuxLightSpotCutoff[i].w, spotDot);
        }
        col += gs_AuxLightDiffuse[i].rgb * NdL * PI * attenuation;
    }
    return col;
}

void main(void) {
    // ワールド変換系の頂点座標
    v_WorldPosition = in_Position;
    // ワールド座標系の法線ベクトル
    v_WorldNormal = in_Normal;
    // ワールド座標系の接ベクトル
    v_WorldTangent = in_Tangent;
    // ワールド座標系の従法線ベクトル
    v_WorldBinormal = in_Binormal;
    // テクスチャ座標の出力
    v_TexCoord = in_TexCoord;
    // テクスチャ座標2の出力
    v_TexCoord2 = in_TexCoord2;
    // 透視変換
    gl_Position = gs_ModelViewProjectionMatrix * in_Position;
    // フォグの計算
    v_FogFactor = FogFactor(v_WorldPosition);
    // 補助ライトの計算
    v_AuxLightColor = AuxLightColor(v_WorldPosition.xyz, v_WorldNormal.xyz);
}
