/**************************************************************************
*	HyTexturedQuad2d.h
*
*	Harmony Engine
*	Copyright (c) 2015 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#ifndef HyTexturedQuad2d_h__
#define HyTexturedQuad2d_h__

#include "Afx/HyStdAfx.h"
#include "Scene/Nodes/Loadables/Bodies/Drawables/IHyDrawable2d.h"
#include "Utilities/HyMath.h"

class HyTexturedQuad2d : public IHyDrawable2d
{
	HyUvCoord				m_UvCoords;
	glm::vec2				m_vTextureTiling;
	glm::vec2				m_vTextureOffset;

public:
	HyTexturedQuad2d(HyEntity2d *pParent = nullptr);
	HyTexturedQuad2d(const HyNodePath &nodePath, HyEntity2d *pParent = nullptr);
	HyTexturedQuad2d(uint32 uiAtlasFrameChecksum, uint32 uiBankId, HyEntity2d *pParent = nullptr);
	HyTexturedQuad2d(HyTextureQuadHandle hTextureQuadHandle, HyEntity2d *pParent = nullptr);
	HyTexturedQuad2d(std::string sFilePath, HyImageInfo imageInfo, HyTextureInfo textureInfo, HyEntity2d *pParent = nullptr);
	HyTexturedQuad2d(const HyTexturedQuad2d &copyRef);
	HyTexturedQuad2d(HyTexturedQuad2d &&donor) noexcept = delete;
	virtual ~HyTexturedQuad2d();

	HyTexturedQuad2d &operator=(const HyTexturedQuad2d &rhs);
	HyTexturedQuad2d &operator=(HyTexturedQuad2d &&donor) noexcept = delete;

	void Init(uint32 uiAtlasFrameChecksum, uint32 uiBankId, HyEntity2d *pParent);
	void Init(HyTextureQuadHandle hTextureQuadHandle, HyEntity2d *pParent);
	void Init(std::string sFilePath, HyImageInfo imageInfo, HyTextureInfo textureInfo, HyEntity2d *pParent);
	void Uninit();

	virtual void CalcLocalBoundingShape(HyShape2d &shapeOut) override;

	virtual float GetWidth(float fPercent = 1.0f) override; // Get pixel width of the sampled UV coordinates (ignores any scaling)
	virtual float GetHeight(float fPercent = 1.0f) override; // Get pixel height of the sampled UV coordinates  (ignores any scaling)

	void SetUvCoordinates(int iX, int iY, int iWidth, int iHeight);

	int32 GetEntireTextureWidth();
	int32 GetEntireTextureHeight();

	glm::vec2 GetTextureTiling() const;
	void SetTextureTiling(glm::vec2 vTileDimensions);
	glm::vec2 GetTextureOffset() const;
	void SetTextureOffset(glm::vec2 vTileOffset);

	virtual bool IsLoadDataValid() override;

protected:
	virtual IHyNode2d *OnClone(uint32 uiCloneFlags) override;

	virtual void OnDataAcquired() override;
	virtual void OnLoaded() override;

	virtual bool OnIsValidToRender() override;

	virtual void PrepRenderStage(uint32 uiStageIndex, HyRenderMode &eRenderModeOut, HyBlendMode &eBlendModeOut, uint32 &uiNumInstancesOut, uint32 &uiNumVerticesPerInstOut, bool &bIsBatchable) override;
	virtual bool WriteVertexData(uint32 uiNumInstances, HyVertexBuffer &vertexBufferRef, float fExtrapolatePercent) override;

private:
	// Hide inherited Init() and Uninit() functionality, since we overload them with different parameters
	using IHyLoadable2d::Init;
	using IHyLoadable2d::Uninit;

	// Hide any State functionality, as there is only one state
	using IHyLoadable::GetState;
	using IHyLoadable::SetState;
	using IHyLoadable::GetNumStates;
};
typedef HyTexturedQuad2d HyTexturedQuad;

#endif /* HyTexturedQuad2d_h__ */
