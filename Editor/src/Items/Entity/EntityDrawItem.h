/**************************************************************************
*	EntityDrawItem.h
*
*	Harmony Engine - HyEditor
*	Copyright (c) 2023 Jason Knobler
*
*	GPL/LGPL License:
*	https://github.com/GameOverture/HarmonyEngine/blob/main/Editor/LICENSE
*************************************************************************/
#ifndef ENTITYDRAWITEM_H
#define ENTITYDRAWITEM_H

#include "IDrawExItem.h"

class EntityDraw;
class EntityTreeItemData;
class ProjectItemData;
class EntityModel;
class IEditModeView;
struct EntityPreviewComponent;

// NOTE: this class does not keep its state when removed, it is deleted (should not be passed to UndoCmd's)
class EntityDrawItem : public IDrawExItem
{
	EntityTreeItemData *			m_pEntityTreeItemData;
	IHyBody2d *						m_pChild;
	IEditModeView *					m_pEditView;

public:
	EntityDrawItem(EntityTreeItemData *pModelItemData, EntityDraw *pEntityDraw, HyEntity2d *pParent);
	virtual ~EntityDrawItem();

	EntityDraw &GetEntityDraw();
	EntityTreeItemData *GetEntityTreeItemData() const;
	virtual IHyBody2d *GetHyNode() override;
	EntityDraw *GetSubEntityDraw();
	void FlushHyNode(HyEntity2d *pParent);

	virtual bool IsSelectable() const override;
	virtual bool IsSelected() override;

	virtual void RefreshTransform() override;
	
	virtual void ExtractTransform(HyShape2d &boundingShapeOut, glm::mat4 &transformMtxOut) override;

	IEditModeView *GetEditView();

	// This draw visual has all the current extrapolated data set for the current frame
	QJsonValue ExtractPropertyData(QString sCategory, QString sPropertyName);
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void ExtrapolateProperties(Project &projectRef, IHyLoadable2d *pThisHyNode, EntityTreeItemData *pEntityTreeItemData, bool bIsActiveEditModeItem, ItemType eItemType, const int iSTART_FRAME, const int iDESTINATION_FRAME, const QMap<int, QJsonObject> &keyFrameMapRef, EntityPreviewComponent &previewComponentRef);

#endif // ENTITYDRAWITEM_H
