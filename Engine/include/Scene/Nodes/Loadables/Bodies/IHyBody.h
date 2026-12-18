/**************************************************************************
*	IHyBody.h
*
*	Harmony Engine
*	Copyright (c) 2018 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#ifndef IHyBody_h__
#define IHyBody_h__

#include "Afx/HyStdAfx.h"
#include "Scene/Nodes/Loadables/IHyLoadable.h"
#include "Renderer/Effects/HyStencil.h"
#include "Utilities/HyMath.h"

class IHyNode;
class HyEntity2d;
class HyEntity3d;

class IHyBody
{
protected:
	int32							m_iWindowIndex;	// -1 (or any negative value) means using world/camera coordinates. Otherwise it represents the Window index
	HyStencilHandle					m_hStencil;

public:
	IHyBody();
	IHyBody(const IHyBody &copyRef);
	IHyBody(IHyBody &&donor) noexcept = delete;
	virtual ~IHyBody();

	IHyBody &operator=(const IHyBody &rhs);
	IHyBody &operator=(IHyBody &&donor) noexcept = delete;

	bool IsStencilSet() const;
	HyStencil *GetStencil() const;
	HyStencilHandle GetStencilHandle() const;
	virtual void SetStencil(HyStencil *pStencil);
	virtual void ClearStencil(bool bUseParentStencil);

	virtual void UseSceneCoordinates();
	virtual void UseWindowCoordinates(int32 iWindowIndex = 0);
	int32 GetWindowIndex() const;

	virtual float GetWidth(float fPercent = 1.0f) = 0;
	virtual float GetHeight(float fPercent = 1.0f) = 0;

protected:
	// Internal Entity propagation function overrides
	virtual void _setStencil(HyStencilHandle hHandle, bool bIsOverriding);
	virtual void _setCoordinateSystem(int32 iWindowIndex, bool bIsOverriding);

private:
	virtual IHyNode &_VisableGetNodeRef() = 0;
	virtual HyEntity2d *_VisableGetParent2dPtr() = 0;
	virtual HyEntity3d *_VisableGetParent3dPtr() = 0;
};

#endif /* IHyBody_h__ */
