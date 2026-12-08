// フラグメントシェーダー
static const char* SHADOW_MAP_FRAG = {
	"#version 330\n"
	"layout(location = 0) out vec4 out_FragColor;\n"
#ifdef GS_ENABLE_SHADOW_MAP_ALPHA_CUTOFF
	"in vec2 v_TexCoord;\n"
	"uniform vec4 gs_Color;\n"
	"uniform sampler2D gs_DiffuseTexture;\n"
	"uniform vec4 gs_MaterialDiffuse;\n"
#endif
#ifdef GS_ENABLE_DITHER_TRANSPARENCY
	"// ディザ半透明のアルファ値 \n"
	"uniform float gs_DitheredTransparency;\n"
	"// ディザ半透明\n"
	"void DitherTransparency(float alphaValue) {\n"
	"    const float ditherMatrix4x4[16] = float[](\n"
	"         0,  8,  2, 10,\n"
	"        12,  4, 14,  6,\n"
	"         3, 11,  1,  9,\n"
	"        15,  7, 13,  5);\n"
	"    int x = int(mod(gl_FragCoord.x, 4));\n"
	"    int y = int(mod(gl_FragCoord.y, 4));\n"
	"    float ditheredValue = ditherMatrix4x4[(x + y * 4)] / 16.0;\n"
	"    if (ditheredValue >= alphaValue) discard;\n"
	"}\n"
#endif
	"void main() {\n"
#ifdef GS_ENABLE_DITHER_TRANSPARENCY
"    // ディザ半透明\n"
"    DitherTransparency(gs_DitheredTransparency);\n"
#endif
	"    float alpha = 1.0;\n"
#ifdef GS_ENABLE_SHADOW_MAP_ALPHA_CUTOFF
	"    vec4 albedoColor = texture(gs_DiffuseTexture, v_TexCoord) * gs_MaterialDiffuse;\n"
	"    alpha = gs_Color.a * albedoColor.a;\n"
#endif
	"    out_FragColor = vec4(1.0, 1.0, 1.0, alpha);\n"
	"}\n"
};

// シャドウマップ用のフラグメントシェーダー（オクトリー）
static const char* SHADOW_MAP_OCTREE_FRAG = {
	"#version 330\n"
	"layout(location = 0) out vec4 out_FragColor;\n"
#ifdef GS_ENABLE_SHADOW_MAP_ALPHA_CUTOFF
	"in vec2 v_TexCoord;\n"
	"uniform vec4 gs_Color;\n"
	"uniform sampler2D gs_DiffuseTexture;\n"
	"uniform vec4 gs_MaterialDiffuse;\n"
#endif
#ifdef GS_ENABLE_OCTREE_DITHER_TRANSPARENCY
	"// ディザ半透明のアルファ値 \n"
	"uniform float gs_DitheredTransparency;\n"
	"// ディザ半透明\n"
	"void DitherTransparency(float alphaValue) {\n"
	"    const float ditherMatrix4x4[16] = float[](\n"
	"         0,  8,  2, 10,\n"
	"        12,  4, 14,  6,\n"
	"         3, 11,  1,  9,\n"
	"        15,  7, 13,  5);\n"
	"    int x = int(mod(gl_FragCoord.x, 4));\n"
	"    int y = int(mod(gl_FragCoord.y, 4));\n"
	"    float ditheredValue = ditherMatrix4x4[(x + y * 4)] / 16.0;\n"
	"    if (ditheredValue >= alphaValue) discard;\n"
	"}\n"
#endif
	"void main() {\n"
#ifdef GS_ENABLE_OCTREE_DITHER_TRANSPARENCY
"    // ディザ半透明\n"
"    DitherTransparency(gs_DitheredTransparency);\n"
#endif
	"    float alpha = 1.0;\n"
#ifdef GS_ENABLE_SHADOW_MAP_ALPHA_CUTOFF
	"    vec4 albedoColor = texture(gs_DiffuseTexture, v_TexCoord) * gs_MaterialDiffuse;\n"
	"    alpha = gs_Color.a * albedoColor.a;\n"
#endif
	"    out_FragColor = vec4(1.0, 1.0, 1.0, alpha);\n"
	"}\n"
};

// シャドウマップ用のフラグメントシェーダー（インダイレクトメッシュ用）
static const char* SHADOW_MAP_INDIRECT_MESH_FRAG = {
	"#version 330\n"
	"layout(location = 0) out vec4 out_FragColor;\n"
#ifdef GS_ENABLE_SHADOW_MAP_ALPHA_CUTOFF
	"in vec2 v_TexCoord;\n"
	"uniform vec4 gs_Color;\n"
	"uniform sampler2D gs_DiffuseTexture;\n"
	"uniform vec4 gs_MaterialDiffuse;\n"
#endif
#ifdef GS_ENABLE_INDIRECT_MESH_DITHER_TRANSPARENCY
	"// ディザ半透明のアルファ値 \n"
	"uniform float gs_DitheredTransparency;\n"
	"// ディザ半透明\n"
	"void DitherTransparency(float alphaValue) {\n"
	"    const float ditherMatrix4x4[16] = float[](\n"
	"         0,  8,  2, 10,\n"
	"        12,  4, 14,  6,\n"
	"         3, 11,  1,  9,\n"
	"        15,  7, 13,  5);\n"
	"    int x = int(mod(gl_FragCoord.x, 4));\n"
	"    int y = int(mod(gl_FragCoord.y, 4));\n"
	"    float ditheredValue = ditherMatrix4x4[(x + y * 4)] / 16.0;\n"
	"    if (ditheredValue >= alphaValue) discard;\n"
	"}\n"
#endif
	"void main() {\n"
#ifdef GS_ENABLE_INDIRECT_MESH_DITHER_TRANSPARENCY
"    // ディザ半透明\n"
"    DitherTransparency(gs_DitheredTransparency);\n"
#endif
	"    float alpha = 1.0;\n"
#ifdef GS_ENABLE_SHADOW_MAP_ALPHA_CUTOFF
	"    vec4 albedoColor = texture(gs_DiffuseTexture, v_TexCoord) * gs_MaterialDiffuse;\n"
	"    alpha = gs_Color.a * albedoColor.a;\n"
#endif
	"    out_FragColor = vec4(1.0, 1.0, 1.0, alpha);\n"
	"}\n"
};

/* 頂点シェーダー(メッシュ用) */
static const char* SHADOW_MAP_MESH_VERT = {
	"#version 330\n"
	"layout(location = 0) in vec4 in_Position;\n"
#ifdef GS_ENABLE_SHADOW_MAP_ALPHA_CUTOFF
	"layout(location = 8) in vec2 in_TexCoord;\n"
	"out vec2 v_TexCoord;\n"
#endif
	"uniform mat4 gs_ModelViewProjectionMatrix;\n"
	"void main(void) {\n"
#ifdef GS_ENABLE_SHADOW_MAP_ALPHA_CUTOFF
	"    v_TexCoord = in_TexCoord;\n"
#endif
	"    gl_Position = gs_ModelViewProjectionMatrix * in_Position;\n"
	"}\n"
};

/* 頂点シェーダー(スキニングメッシュ用） */
static const char* SHADOW_MAP_SKIN_MESH_VERT = {
	"#version 330\n"
	"layout(location = 0) in vec4 in_Position;\n"
	"layout(location = 1) in vec4 in_BoneWeight;\n"
	"layout(location = 7) in vec4 in_BoneIndices; \n"
#ifdef GS_ENABLE_SHADOW_MAP_ALPHA_CUTOFF
	"layout(location = 8) in vec2 in_TexCoord;\n"
	"out vec2 v_TexCoord;\n"
#endif
	"uniform mat4 gs_ModelViewProjectionMatrix;\n"
	"uniform mat4 gs_BoneMatrices[200];\n"
	"void main(void) {\n"
#ifdef GS_ENABLE_SHADOW_MAP_ALPHA_CUTOFF
	"    v_TexCoord = in_TexCoord;\n"
#endif
	"    mat4 matLocal = gs_BoneMatrices[int(in_BoneIndices.x)] * in_BoneWeight.x\n"
	"                  + gs_BoneMatrices[int(in_BoneIndices.y)] * in_BoneWeight.y\n"
	"                  + gs_BoneMatrices[int(in_BoneIndices.z)] * in_BoneWeight.z\n"
	"                  + gs_BoneMatrices[int(in_BoneIndices.w)] * in_BoneWeight.w;\n"
	"    vec4 localPosition = matLocal * in_Position;\n"
	"    gl_Position = gs_ModelViewProjectionMatrix * localPosition;\n"
	"}\n"
};

/* 頂点シェーダー(インダイレクトメッシュ用) */
static const char* SHADOW_MAP_INDIRECT_MESH_VERT = {
	"#version 430\n"
	"#extension GL_ARB_shader_draw_parameters : require\n"
	"layout(location = 0) in vec4 in_Position;\n"
#ifdef GS_ENABLE_SHADOW_MAP_ALPHA_CUTOFF
	"layout(location = 8) in vec2 in_TexCoord;\n"
	"out vec2 v_TexCoord;\n"
#endif
	"uniform mat4 gs_ModelMatrix;\n"
	"uniform mat4 gs_ViewMatrix;\n"
	"uniform mat4 gs_ProjectionMatrix;\n"
	"struct InstanceParam {\n"
	"	mat4 WorldMatrix;\n"
	"	mat4 NormalMatrix;\n"
	"   vec2 LightmapScale;\n"
	"   vec2 LightmapOffset;\n"
	"};\n"
	"layout(std430, binding = 0) buffer InstanceParams {\n"
	"	InstanceParam Params[];\n"
	"};\n"
	"void main(void) {\n"
#ifdef GS_ENABLE_SHADOW_MAP_ALPHA_CUTOFF
	"    v_TexCoord = in_TexCoord;\n"
#endif
	"    int InstanceID = gl_BaseInstanceARB + gl_InstanceID;\n"
	"    vec4 WorldPosition = Params[InstanceID].WorldMatrix * in_Position;\n"
	"    WorldPosition = gs_ModelMatrix * WorldPosition;\n"
	"    vec4 ViewPosition = gs_ViewMatrix * WorldPosition;\n"
	"    gl_Position = gs_ProjectionMatrix * ViewPosition;\n"
	"}\n"
};
