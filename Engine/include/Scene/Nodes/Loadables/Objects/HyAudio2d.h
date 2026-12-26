/**************************************************************************
 *	HyAudio2d.h
 *	
 *	Harmony Engine
 *	Copyright (c) 2016 Jason Knobler
 *
 *	MIT License:
 *	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
 *************************************************************************/
#ifndef HyAudio2d_h__
#define HyAudio2d_h__

#include "Afx/HyStdAfx.h"
#include "Scene/Nodes/Loadables/Objects/IHyAudio.h"
#include "Scene/Nodes/Loadables/IHyLoadable2d.h"

class HyAudio2d : public IHyAudio<IHyLoadable2d, HyEntity2d>
{
public:
	HyAudio2d(HyEntity2d *pParent = nullptr);
	HyAudio2d(const HyNodePath &nodePath, HyEntity2d *pParent = nullptr);
	HyAudio2d(const char *szPrefix, const char *szName, HyEntity2d *pParent = nullptr);
	HyAudio2d(uint32 uiSoundChecksum, uint32 uiBankId, HyEntity2d *pParent);
	HyAudio2d(HyAudioHandle hAudioHandle, HyEntity2d *pParent = nullptr);
	HyAudio2d(std::string sFilePath, bool bIsStreaming, int32 iInstanceLimit = 0, int32 iCategoryId = 0, HyEntity2d *pParent = nullptr);
	HyAudio2d(const HyAudio2d &copyRef);
	HyAudio2d(HyAudio2d &&donor) noexcept = delete;
	virtual ~HyAudio2d(void);
	
	HyAudio2d &operator=(const HyAudio2d &rhs);
	HyAudio2d &operator=(HyAudio2d &&donor) noexcept = delete;

	using IHyLoadable2d::Init;
	void Init(uint32 uiAudioChecksum, uint32 uiBankId, HyEntity2d *pParent);
	void Init(HyAudioHandle hAudioHandle, HyEntity2d *pParent);
	void Init(std::string sFilePath, bool bIsStreaming, int32 iInstanceLimit, int32 iCategoryId, HyEntity2d *pParent);

protected:
	virtual IHyNode2d *OnClone(uint32 uiCloneFlags) override;

private:
	// Hide any transform functionality inherited from IHyNode2d
	using IHyNode2d::GetLocalTransform;
	using IHyNode2d::GetSceneTransform;
	using IHyNode2d::pos;
	using IHyNode2d::rot;
	using IHyNode2d::rot_pivot;
	using IHyNode2d::scale;
	using IHyNode2d::scale_pivot;

	using IHyNode::IsVisible;
	using IHyNode::SetVisible;
};

#endif /* HyAudio2d_h__ */
