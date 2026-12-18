/**************************************************************************
*	IHyNode.h
*
*	Harmony Engine
*	Copyright (c) 2017 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#ifndef IHyNode_h__
#define IHyNode_h__

#include "Afx/HyStdAfx.h"

class HyAnimFloat;
class HyScene;

class IHyNode
{
	friend class HyScene;
	friend class HyAnimFloat;
	friend class IHyBody;
	friend class HyChain2d;
	friend class HyEntity2d;
	friend class HyPhysicsCtrl2d;

protected:
	static HyScene *				sm_pScene;

	HyTag							m_iTag;	// This 'tag' isn't used by the engine, and solely used for whatever purpose the application wants (tracking, unique ID, etc.)

public:
	// These flags describe this Node's C++ object type and are set upon construction, and are then immutable
	enum TypeFlag
	{
		NODETYPE_HyType				= 0xF,		// First 4 bits are reserved for the HyType
		NODETYPE_Is2d				= 1 << 4,
		NODETYPE_IsLoadable			= 1 << 5,
		NODETYPE_IsBody				= 1 << 6,	// Must at least be a 'body' to participate in physics and collisions
		NODETYPE_IsDrawable			= 1 << 7,
		NODETYPE_IsGui				= 1 << 8,	// Is a GUI entity (derives from IHyGuiBase)
		NODETYPE_IsGuiLayout		= 1 << 9,	// A container that holds and displays GUI nodes (UI widgets and other layouts)
		NODETYPE_IsGuiSpacer		= 1 << 10,	// A special GUI widget that applies its own widget spacing
	};
	// These flags get set by HyAnimFloat's when their corresponding respective values are manipulated
	enum DirtyFlag // NOTE: continue the bits in TypeFlag (stored in same 32bit member 'm_uiFlags')
	{
		DIRTY_FromUpdater			= 1 << 11,
		DIRTY_SceneAABB				= 1 << 12,
		DIRTY_Collision				= 1 << 13,	// Not used - TODO: Possibly repurpose this to mark a flag when the local BV is changed, and cache a HyShape in IHyBody. This improves GetWidth()/GetHeight(), but fattens the node size
		DIRTY_Transform				= 1 << 14,
		DIRTY_Color					= 1 << 15,
		DIRTY_ScissorStencil		= 1 << 16,
		DIRTY_Audio					= 1 << 17,

		DIRTY_ALL =					DIRTY_FromUpdater | DIRTY_Collision | DIRTY_SceneAABB | DIRTY_Transform | DIRTY_Color | DIRTY_ScissorStencil | DIRTY_Audio
	};
	// When directly manipulating a node, store a flag to indicate that this attribute has been explicitly set. If later 
	// changes occur to a parent of this node, it may optionally ignore the change when it propagates down the child hierarchy.
	enum ExplicitFlag // NOTE: continue the bits in DirtyFlag (stored in same 32bit member 'm_uiFlags')
	{
		EXPLICIT_ParentsVisible		= 1 << 18,
		EXPLICIT_PauseUpdate		= 1 << 19,
		EXPLICIT_ScissorStencil		= 1 << 20,
		EXPLICIT_Stencil			= 1 << 21,
		EXPLICIT_DisplayOrder		= 1 << 22,
		EXPLICIT_CoordinateSystem	= 1 << 23,
	};
	// Various boolean values for node stored in these flags for smaller memory footprint
	enum SettingFlag // NOTE: continue the bits in ExplicitFlag (stored in same 32bit member 'm_uiFlags')
	{
		SETTING_IsRegistered		= 1 << 24,
		SETTING_IsVisible			= 1 << 25,
		SETTING_IsPauseUpdate		= 1 << 26,
		SETTING_AllocScissorStencil	= 1 << 27,
	};
protected:
	uint32							m_uiFlags;

	std::vector<HyAnimFloat *>		m_ActiveAnimFloatsList;

public:
	IHyNode(HyType eNodeType);
	IHyNode(const IHyNode &copyRef);
	IHyNode(IHyNode &&donor) noexcept = delete;
	virtual ~IHyNode();

	IHyNode &operator=(const IHyNode &rhs);
	IHyNode &operator=(IHyNode &&donor) = delete;

	HyTag GetTag() const;
	void SetTag(HyTag iTag);

	HyType GetType() const;
	bool Is2D() const;

	bool IsVisible() const;
	virtual void SetVisible(bool bEnabled);

	bool IsPauseUpdate() const;
	virtual void SetPauseUpdate(bool bUpdateWhenPaused);

	uint32 GetInternalFlags() const;

protected:
	bool IsRegistered() const;

	virtual void Update();																// Only Scene will invoke this
	
	virtual void SetParentsVisible(bool bParentsVisible);								// Only Entity2d/3d will invoke this
	virtual void _setPauseUpdate(bool bUpdateWhenPaused, bool bIsOverriding);			// Only Entity2d/3d will invoke this

	virtual void SetDirty(uint32 uiDirtyFlags);
	bool IsDirty(uint32 uiDirtyFlags) const;
	void ClearDirty(uint32 uiDirtyFlags);

private:
	void SetRegistered(bool bRegister);
	void InsertActiveAnimFloat(HyAnimFloat *pAnimFloat);								// Only HyAnimFloat will invoke this
};

#endif /* IHyNode_h__ */
