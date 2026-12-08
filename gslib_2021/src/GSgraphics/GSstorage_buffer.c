/******************************************************************************
* File Name : GSstorage_buffer.c                 Ver : 1.00  Date : 2024-02-16
*
* Description :
*
*       ストレージバッファ管理  ソースファイル．
*
* Author : Moriharu Ohzu.
*
******************************************************************************/
#include "GSstorage_buffer.h"
#include "heap.h"
#include <opengl_ext.h>

/*=============================================================================
*
* Purpose : ストレージバッファの生成．
*
* Return  : ストレージバッファを返す．
*
*============================================================================*/
extern GSstorageBuffer*
gsStorageBufferNew
(
	GLsizei				Size,			/* バッファデータサイズ */
	const GLvoid*		pData,			/* バッファデータ		*/
    GLenum				usage	        /* バッファの使用法		*/
)
{
	GSstorageBuffer* pStorageBuffer;
	pStorageBuffer = new_object(sizeof(GSstorageBuffer));
	pStorageBuffer->dwSize = Size;
	glGenBuffers(1, &pStorageBuffer->dwName);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, pStorageBuffer->dwName);
	glBufferData(GL_SHADER_STORAGE_BUFFER, Size, pData, usage);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
	return pStorageBuffer;
}

/*=============================================================================
*
* Purpose : ストレージバッファの消滅．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsStorageBufferDelete
(
	GSstorageBuffer*	pStrageBuffer	/* ストレージバッファ		*/
)
{
	glDeleteBuffers(1, &pStrageBuffer->dwName);
	del_object(pStrageBuffer);
}

/*=============================================================================
*
* Purpose : ストレージバッファのデータの更新．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsStorageBufferUpdate
(
	GSstorageBuffer*	pStrageBuffer,	/* ストレージバッファ		        */
	GLsizei				Size,			/* 更新するバッファデータのバイト数 */
	GLsizei				Offset,			/* 更新する場所のオフセット         */
	const GLvoid*		pData			/* 更新するバッファデータ           */
)
{
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, pStrageBuffer->dwName);
	glBufferSubData(GL_SHADER_STORAGE_BUFFER, Offset, Size, pData);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}

/*=============================================================================
*
* Purpose : ストレージバッファのデータサイズの取得．
*
* Return  : なし．
*
*============================================================================*/
extern GSuint
gsStorageBufferGetSize
(
	GSstorageBuffer*	pStrageBuffer	/* ストレージバッファ		        */
)
{
	return pStrageBuffer->dwSize;
}

/*=============================================================================
*
* Purpose : ストレージバッファからデータを取得する．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsStorageBufferGetData
(
    GSstorageBuffer*	pStrageBuffer,	/* ストレージバッファ		        */
    GLsizei				Size,			/* データサイズ					    */
	GLsizei				Offset,			/* オフセット					    */
	void*				pData			/* 出力データ					    */
)
{
	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, pStrageBuffer->dwName);
    glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, Offset, Size, pData);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}

/*=============================================================================
*
* Purpose : ストレージバッファのバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsStorageBufferBind
(
	GSstorageBuffer*	pStrageBuffer,	/* ストレージバッファ		        */
	GSuint				index			/* バインド先のインデックス         */
) 
{
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, index, pStrageBuffer->dwName);
}

/*=============================================================================
*
* Purpose : ストレージバッファのアンバインド．
*
* Return  : なし．
*
*============================================================================*/
extern void
gsStorageBufferUnbind
(
	GSstorageBuffer*	pStrageBuffer,	/* ストレージバッファ		        */
	GSuint				index			/* アンバインド先のインデックス     */
) 
{
	(void)pStrageBuffer;
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, index, 0);
}

/********** End of File ******************************************************/
