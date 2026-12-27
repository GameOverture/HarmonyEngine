/**************************************************************************
 *	HyEntity2d.h
 *	
 *	Harmony Engine
 *	Copyright (c) 2014 Jason Knobler
 *
 *	MIT License:
 *	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
 *************************************************************************/
#ifndef HyEntity2d_h__
#define HyEntity2d_h__

#include "Afx/HyStdAfx.h"
#include "Scene/Nodes/Loadables/Bodies/IHyBody2d.h"
#include "Scene/Physics/HyPhysicsBody.h"

class IHyFixture2d;

class HyEntity2d : public IHyBody2d
{
	friend class HyScene;
	friend class HyPhysicsBody;

protected:
	std::vector<IHyNode2d *>				m_ChildList;
	std::vector<IHyFixture2d *>				m_FixtureList;

	enum EntityAttributes
	{
		ENTITYATTRIB_IsRegisteredAssemble	= 1 << 0,				// Indicates this entity is registered for the "post-update" assemble step within HyScene
		ENTITYATTRIB_AssembleNeeded			= 1 << 1,				// Flag to indicate this entity requires "post-update" assemble step

		ENTITYATTRIB_MouseInputEnabled		= 1 << 2,
		ENTITYATTRIB_MouseInputHover		= 1 << 3,
		ENTITYATTRIB_MouseInputDown			= 1 << 4,
		ENTITYATTRIB_MouseInputInvalid		= 1 << 5,				// When mouse input was initially pressed outside of bounds

		ENTITYATTRIB_ReverseDisplayOrder	= 1 << 6,

		ENTITYATTRIB_NEXTFLAG				= 1 << 7,
	};
	uint32									m_uiEntityAttribs;

	float									m_fDeferAmt;
	std::function<void(HyEntity2d *)> *		m_fpDeferFinishedFunc;

public:
	HyPhysicsBody							physics;				// Optional physics component

public:
	HyEntity2d(HyEntity2d *pParent = nullptr);
	HyEntity2d(const HyEntity2d &copyRef); // NOTE: This copy constructor does NOT copy children or fixtures, only the entity's attributes. Use Clone() instead if you want to dynamically create new entity+children
	HyEntity2d(HyEntity2d &&donor) noexcept = delete;
	virtual ~HyEntity2d(void);

	HyEntity2d &operator=(const HyEntity2d &rhs); // NOTE: This assignment operator does NOT copy children or fixtures, only the entity's attributes. Use Clone() instead if you want to dynamically create new entity+children
	HyEntity2d &operator=(HyEntity2d &&donor) noexcept = delete;

	// When children are established in the member-initializer list, it doesn't call SetNewChildAttributes().
	// InitChildren() will call SetNewChildAttributes() on all the current children
	void InitChildren();

	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	// OVERRIDES + OVERLOADS
	virtual void SetVisible(bool bEnabled) override;

	virtual void SetPauseUpdate(bool bUpdateWhenPaused) override;
	void SetPauseUpdate(bool bUpdateWhenPaused, bool bOverrideExplicitChildren);

	virtual float GetWidth(float fPercent = 1.0f) override;				// Derived classes encouraged to override with faster implementation
	virtual float GetHeight(float fPercent = 1.0f) override;			// Derived classes encouraged to override with faster implementation
	virtual void CalcLocalBoundingShape(HyShape2d &shapeOut) override;	// Derived classes encouraged to override with faster implementation
	virtual const b2AABB &GetSceneAABB() override;
	
	virtual void SetScissor(const HyRect &scissorRect) override;
	void SetScissor(const HyRect &scissorRect, bool bOverrideExplicitChildren);
	virtual void ClearScissor(bool bUseParentScissor) override;
	void ClearScissor(bool bUseParentScissor, bool bOverrideExplicitChildren);

	virtual void SetStencil(HyStencil *pStencil) override;
	void SetStencil(HyStencil *pStencil, bool bOverrideExplicitChildren);
	virtual void ClearStencil(bool bUseParentStencil) override;
	void ClearStencil(bool bUseParentStencil, bool bOverrideExplicitChildren);

	virtual void UseSceneCoordinates() override;
	void UseSceneCoordinates(bool bOverrideExplicitChildren);

	virtual void UseWindowCoordinates(int32 iWindowIndex = 0) override;
	void UseWindowCoordinates(int32 iWindowIndex, bool bOverrideExplicitChildren);
	
	virtual void SetDisplayOrder(int32 iOrderValue) override;
	void SetDisplayOrder(int32 iOrderValue, bool bOverrideExplicitChildren);
	virtual void ResetDisplayOrder() override; // Will override all children's display order explicit flags, and assign them their 'sibling display order'
	
	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	// CHILDREN NODES
	void ChildAppend(IHyNode2d &childRef);
	virtual void ChildPrepend(IHyNode2d &childRef);
	virtual bool ChildInsert(IHyNode2d &insertBefore, IHyNode2d &childRef);
	virtual bool ChildInsertAfter(IHyNode2d &insertAfter, IHyNode2d &childRef);
	bool ChildExists(IHyNode2d &childRef);
	virtual bool ChildRemove(IHyNode2d *pChild);
	virtual void ChildrenTransfer(HyEntity2d &newParent);
	virtual uint32 ChildCount();
	virtual IHyNode2d *ChildGet(uint32 uiIndex);
	void ForEachChild(std::function<void(IHyNode2d *)> func);
	std::vector<IHyNode2d *> FindChildren(std::function<bool(IHyNode2d *)> func);
	IHyNode2d *FindNextChildSibling(const IHyNode2d *pChild) const;

	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	// FIXTURES
	void FixtureAppend(IHyFixture2d &fixtureRef);
	bool FixtureRemove(IHyFixture2d &fixtureRef);
	uint32 FixtureCount() const;
	IHyFixture2d *FixtureGet(uint32 uiIndex);

	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	// MOUSE INPUT & SHAPES (hitboxes and/or collision)
	bool IsMouseInputEnabled() const;
	void SetMouseInput(bool bEnable);
	void EnableMouseInput();
	void DisableMouseInput();
	bool IsMouseHover();
	bool IsMouseDown() const;

	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	// DISPLAY ORDER
	bool IsReverseDisplayOrder() const;
	void ReverseDisplayOrder(bool bReverse);
	int32 SetChildrenDisplayOrder(bool bOverrideExplicitChildren);
	
	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	// LOAD/UNLOAD ALL CHILDREN
	virtual void Load() override;
	virtual void Unload() override;

	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void Defer(float fTime, std::function<void(HyEntity2d *)> fpFunc);
	bool IsDeferring() const;

	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	// OPTIONAL ASSEMBLE (post-update) STEP
	bool IsRegisteredAssembleEntity() const;
	void RegisterAssembleEntity(bool bRegister = true);
	void SetAssembleNeeded();
	void Assemble();
	
protected:
	virtual IHyNode2d *OnClone(uint32 uiCloneFlags) override;

	virtual void SetDirty(uint32 uiDirtyFlags) override;
	virtual void Update() override;
	
	virtual bool IsChildrenLoaded() const override final;
	virtual void SetNewChildAttributes(IHyNode2d &childRef);

	virtual void SetParentsVisible(bool bParentsVisible) override final;
	virtual void _setPauseUpdate(bool bUpdateWhenPaused, bool bIsOverriding) override final;
	virtual void _setScissorStencil(HyStencilHandle hHandle, bool bIsOverriding) override final;
	virtual void _setStencil(HyStencilHandle hHandle, bool bIsOverriding) override final;
	virtual void _setCoordinateSystem(int32 iWindowIndex, bool bIsOverriding) override final;
	virtual int32 _setDisplayOrder(int32 iOrderValue, bool bIsOverriding) override final;

	bool CalcMouseInBounds();

	void SyncPhysicsFixtures();
	void SyncPhysicsBody();		// Tell physics simulation to take current transformation

	// Optional user overrides below
	virtual void OnUpdate() { }
	virtual void OnAssemble() { }
	virtual void OnMouseEnter() { }
	virtual void OnMouseLeave() { }
	virtual void OnMouseDown() { }
	virtual void OnMouseUp() { }			// If considered 'mouse down' and the mouse is released (regardless of where)
	virtual void OnMouseClicked() { }		// If considered 'mouse down' and the mouse is released inside of bounds of this (IsMouseHover() == true)

	friend void HyNodeCtorAppend(HyEntity2d *pEntity, IHyNode2d *pChildNode);

protected: // Hide inherited functionality that doesn't exist for entities, but leave it protected for derived classes to optionally use
	using IHyLoadable::GetState;
	using IHyLoadable::SetState;
	using IHyLoadable::GetNumStates;
private: // Hide inherited functionality that doesn't exist for entities
	using IHyLoadable::GetPath;
	using IHyLoadable::GetName;
	using IHyLoadable::GetPrefix;
	using IHyLoadable2d::Init;
	using IHyLoadable2d::Uninit;
};
typedef HyEntity2d HyEntity;

#endif /* HyEntity2d_h__ */
