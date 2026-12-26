/**************************************************************************
 *	HyActor2d.h
 *	
 *	Harmony Engine
 *	Copyright (c) 2025 Jason Knobler
 *
 *	MIT License:
 *	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
 *************************************************************************/
#ifndef HyActor2d_h__
#define HyActor2d_h__

#include "Afx/HyStdAfx.h"
#include "Scene/Nodes/Loadables/Bodies/Objects/HyEntity2d.h"
#include "Scene/Physics/Fixtures/HyShape2d.h"
#include "Utilities/HyLocomotionPhys.h"

class HyActor2d : public HyEntity2d
{
protected:
	enum ActorAttributes
	{
		ACTORATTRIB_HaltSimulatation		= 1 << 7,
		ACTORATTRIB_IsAirborne				= 1 << 8,

		ACTORATTRIB_NEXTFLAG				= 1 << 9,
	};
	static_assert((int)ACTORATTRIB_HaltSimulatation == (int)ENTITYATTRIB_NEXTFLAG, "HyActor2d is not matching with base classes attrib flags");

	HyLocomotionPhys2d						m_ActorMover; // This is simulated externally to the world via 'm_Locomotion'::UpdatePhysical, and is its dimensions are converted to meters instead of pixels

public:
	HyActor2d(HyEntity2d *pParent = nullptr);
	HyActor2d(float fWidth, float fHeight, const HyLocomotionParams &locomotionInit, HyEntity2d *pParent = nullptr);
	HyActor2d(const HyActor2d &copyRef);
	HyActor2d(HyActor2d &&donor) noexcept = delete;
	virtual ~HyActor2d(void);

	HyActor2d &operator=(const HyActor2d &rhs);
	HyActor2d &operator=(HyActor2d &&donor) noexcept = delete;

	bool IsSimulated() const;
	void EnableSimulation();
	void DisableSimulation();

	void SetSize(float fWidth, float fHeight);
	const b2Capsule &GetMover() const;

	bool IsOnGround() const;

	void SetThrottle(glm::vec2 vThrottle);
	void Jump();
	
protected:
	virtual IHyNode2d *OnClone(uint32 uiCloneFlags) override;

	virtual void Update() override;
};
typedef HyActor2d HyActor;

#endif /* HyActor2d */
