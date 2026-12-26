/**************************************************************************
 *	HySprite2d.h
 *	
 *	Harmony Engine
 *	Copyright (c) 2014 Jason Knobler
 *
 *	MIT License:
 *	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
 *************************************************************************/
#ifndef HySprite2d_h__
#define HySprite2d_h__

#include "Afx/HyStdAfx.h"
#include "Scene/Nodes/Loadables/Bodies/Drawables/IHyDrawable2d.h"
#include "Scene/Nodes/Loadables/Bodies/Drawables/Objects/IHySprite.h"

class HySprite2d;

class HySprite2d : public IHySprite<IHyDrawable2d, HyEntity2d>
{
	// Optional callback invoked upon anim completion/loop
	std::vector<std::function<void(HySprite2d *)>>			m_AnimCallbackList;

public:
	HySprite2d(HyEntity2d *pParent = nullptr);
	HySprite2d(const HyNodePath &nodePath, HyEntity2d *pParent = nullptr);
	HySprite2d(const char *szPrefix, const char *szName, HyEntity2d *pParent = nullptr);
	HySprite2d(const HySprite2d &copyRef);
	HySprite2d(HySprite2d &&donor) noexcept = delete;
	virtual ~HySprite2d(void);

	HySprite2d &operator=(const HySprite2d &rhs);
	HySprite2d &operator=(HySprite2d &&donor) noexcept = delete;

	virtual void CalcLocalBoundingShape(HyShape2d &shapeOut) override;

	//--------------------------------------------------------------------------------------
	// Invoke a callback function when animation loops or completes. The
	// callback will pass this sprite as a pointer with an optional parameter.
	//
	// Leaving default arguments will clear any currently assigned call back.
	//--------------------------------------------------------------------------------------
	void SetAnimCallback(uint32 uiStateIndex, std::function<void(HySprite2d *)> fpAnimFinishedCallBack = HySprite2d::NullAnimCallback);

protected:
	virtual IHyNode2d *OnClone(uint32 uiCloneFlags) override;

	virtual void OnInvokeCallback(uint32 uiStateIndex) override;
	virtual void OnDataAcquired() override;

	virtual void PrepRenderStage(uint32 uiStageIndex, HyRenderMode &eRenderModeOut, HyBlendMode &eBlendModeOut, uint32 &uiNumInstancesOut, uint32 &uiNumVerticesPerInstOut, bool &bIsBatchable) override;
	virtual bool WriteVertexData(uint32 uiNumInstances, HyVertexBuffer &vertexBufferRef, float fExtrapolatePercent) override;
	
	static void NullAnimCallback(HySprite2d *pSelf) { }
};
typedef HySprite2d HySprite;

#endif /* HySprite2d_h__ */
