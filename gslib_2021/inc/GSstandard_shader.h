#ifndef GS_STANDARD_SHADER_H_
#define GS_STANDARD_SHADER_H_

#include <gslib.h>
#include <fstream>

/* 標準シェーダーID */
#ifndef GS_STANDARD_SPRITE2D_INSTANCED_SHADER
#define GS_STANDARD_SPRITE2D_INSTANCED_SHADER	1014
#endif
#ifndef GS_STANDARD_SPRITE3D_INSTANCED_SHADER
#define GS_STANDARD_SPRITE3D_INSTANCED_SHADER	1015
#endif
#ifndef GS_STANDARD_MESH_SHADER
#define GS_STANDARD_MESH_SHADER					1016
#endif
#ifndef GS_STANDARD_SKIN_MESH_SHADER
#define GS_STANDARD_SKIN_MESH_SHADER			1017
#endif
#ifndef GS_STANDARD_OCTREE_SHADER
#define GS_STANDARD_OCTREE_SHADER				1018
#endif
#ifndef GS_STANDARD_INDIRECT_MESH_SHADER
#define GS_STANDARD_INDIRECT_MESH_SHADER		1019
#endif

/* シャドウマップ用シェーダーID */
#ifndef GS_SHADOW_MAP_MESH_SHADER
#define GS_SHADOW_MAP_MESH_SHADER				1020 
#endif
#ifndef GS_SHADOW_MAP_SKIN_MESH_SHADER
#define GS_SHADOW_MAP_SKIN_MESH_SHADER			1021
#endif
#ifndef GS_SHADOW_MAP_OCTREE_SHADER
#define GS_SHADOW_MAP_OCTREE_SHADER				1022
#endif
#ifndef GS_SHADOW_MAP_INDIRECT_MESH_SHADER
#define GS_SHADOW_MAP_INDIRECT_MESH_SHADER		1023
#endif

/* デフォルトシェーダーの初期化 */
static void gsInitDefaultShader() {
	#include "GSstandard_mesh_shader.h"
	#include "GSstandard_skin_mesh_shader.h"
	#include "GSstandard_octree_shader.h"
	#include "GSstandard_indirect_mesh_shader.h"
	#include "GSstandard_shadow_map_shader.h"
	#include "GSstandard_sprite2d_shader.h"
	#include "GSstandard_sprite3d_shader.h"
	/* デフォルトシェーダーを有効にする */
	gsEnable(GS_DEFAULT_SHADER_MODE);
	/* デフォルトシェーダーを作成 */
	gsLoadShaderFromString(GS_STANDARD_SPRITE2D_INSTANCED_SHADER, STANDARD_SPRITE2D_INSTANCED_VERT, STANDARD_SPRITE2D_INSTANCED_FRAG);
	gsLoadShaderFromString(GS_STANDARD_SPRITE3D_INSTANCED_SHADER, STANDARD_SPRITE3D_INSTANCED_VERT, STANDARD_SPRITE3D_INSTANCED_FRAG);
	gsLoadShaderFromString(GS_STANDARD_MESH_SHADER, STANDARD_MESH_VERT, STANDARD_MESH_FRAG);
	gsLoadShaderFromString(GS_STANDARD_OCTREE_SHADER, STANDARD_OCTREE_VERT, STANDARD_OCTREE_FRAG);
	gsLoadShaderFromString(GS_STANDARD_SKIN_MESH_SHADER, STANDARD_SKIN_MESH_VERT, STANDARD_SKIN_MESH_FRAG);
	gsLoadShaderFromString(GS_STANDARD_INDIRECT_MESH_SHADER, STANDARD_INDIRECT_MESH_VERT, STANDARD_INDIRECT_MESH_FRAG);
	/* 通常描画用のシェーダーをバインドする */
	gsBindDefaultMeshShader(GS_STANDARD_MESH_SHADER);
	gsBindDefaultSkinMeshShader(GS_STANDARD_SKIN_MESH_SHADER);
	gsBindDefaultOctreeShader(GS_STANDARD_OCTREE_SHADER);
	gsBindDefaultIndirectMeshShader(GS_STANDARD_INDIRECT_MESH_SHADER);
	/* シャドウマップシェーダーを作成 */
	gsLoadShaderFromString(GS_SHADOW_MAP_MESH_SHADER, SHADOW_MAP_MESH_VERT, SHADOW_MAP_FRAG);
	gsLoadShaderFromString(GS_SHADOW_MAP_SKIN_MESH_SHADER, SHADOW_MAP_SKIN_MESH_VERT, SHADOW_MAP_FRAG);
	gsLoadShaderFromString(GS_SHADOW_MAP_OCTREE_SHADER, SHADOW_MAP_MESH_VERT, SHADOW_MAP_OCTREE_FRAG);
	gsLoadShaderFromString(GS_SHADOW_MAP_INDIRECT_MESH_SHADER, SHADOW_MAP_INDIRECT_MESH_VERT, SHADOW_MAP_INDIRECT_MESH_FRAG);
	/* シャドウマップ用のシェーダーをバインドする*/
	gsBindShadowMapMeshShader(GS_SHADOW_MAP_MESH_SHADER);
	gsBindShadowMapSkinMeshShader(GS_SHADOW_MAP_SKIN_MESH_SHADER);
	gsBindShadowMapOctreeShader(GS_SHADOW_MAP_OCTREE_SHADER);
	gsBindShadowMapInstacedMeshShader(GS_SHADOW_MAP_INDIRECT_MESH_SHADER);
}

/* デフォルトシェーダーをファイルに保存する */
static void gsSaveDefaultShader(GSuint shader, const char* vertFilePath, const char* fragFilePath) {
	#include "GSstandard_mesh_shader.h"
	#include "GSstandard_skin_mesh_shader.h"
	#include "GSstandard_octree_shader.h"
	#include "GSstandard_indirect_mesh_shader.h"
	#include "GSstandard_shadow_map_shader.h"
	#include "GSstandard_sprite2d_shader.h"
	#include "GSstandard_sprite3d_shader.h"
	std::ofstream vertFile{ vertFilePath };
	std::ofstream fragFile{ fragFilePath };
	if (shader == GS_STANDARD_SPRITE2D_INSTANCED_SHADER) {
		vertFile << STANDARD_SPRITE2D_INSTANCED_VERT;
		fragFile << STANDARD_SPRITE2D_INSTANCED_FRAG;
	}
	if (shader == GS_STANDARD_SPRITE3D_INSTANCED_SHADER) {
		vertFile << STANDARD_SPRITE3D_INSTANCED_VERT;
		fragFile << STANDARD_SPRITE3D_INSTANCED_FRAG;
	}
	if (shader == GS_STANDARD_MESH_SHADER) {
		vertFile << STANDARD_MESH_VERT;
		fragFile << STANDARD_MESH_FRAG;
	}
	if (shader == GS_STANDARD_OCTREE_SHADER) {
		vertFile << STANDARD_OCTREE_VERT;
		fragFile << STANDARD_OCTREE_FRAG;
	}
	if (shader == GS_STANDARD_SKIN_MESH_SHADER) {
		vertFile << STANDARD_SKIN_MESH_VERT;
		fragFile << STANDARD_SKIN_MESH_FRAG;
	}
	if (shader == GS_STANDARD_INDIRECT_MESH_SHADER) {
		vertFile << STANDARD_INDIRECT_MESH_VERT;
		fragFile << STANDARD_INDIRECT_MESH_FRAG;
	}
	if (shader == GS_SHADOW_MAP_MESH_SHADER) {
		vertFile << SHADOW_MAP_MESH_VERT;
		fragFile << SHADOW_MAP_FRAG;
	}
	if (shader == GS_SHADOW_MAP_SKIN_MESH_SHADER) {
		vertFile << SHADOW_MAP_SKIN_MESH_VERT;
		fragFile << SHADOW_MAP_FRAG;
	}
	if (shader == GS_SHADOW_MAP_OCTREE_SHADER) {
		vertFile << SHADOW_MAP_MESH_VERT;
		fragFile << SHADOW_MAP_OCTREE_FRAG;
	}
	if (shader == GS_SHADOW_MAP_INDIRECT_MESH_SHADER) {
		vertFile << SHADOW_MAP_INDIRECT_MESH_VERT;
		fragFile << SHADOW_MAP_INDIRECT_MESH_FRAG;
	}
}

#endif
