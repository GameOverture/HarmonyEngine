/**************************************************************************
*	EntityDraw.h
*
*	Harmony Engine - HyEditor
*	Copyright (c) 2018 Jason Knobler
*
*	GPL/LGPL License:
*	https://github.com/GameOverture/HarmonyEngine/blob/main/Editor/LICENSE
*************************************************************************/
#ifndef ENTITYDRAW_H
#define ENTITYDRAW_H

#include "Global.h"
#include "IDrawEx.h"
#include "EntityModel.h"
#include "EntityDrawItem.h"

class EntityDraw : public IDrawEx
{
	HyEntity2d * 							m_pRootEntity;

	QList<IHyNode2d *>						m_PreserveCloneList;

	bool									m_bPlayingPreview;

	EditModeState							m_eEditModeState;
	HyPrimitive2d							m_EditModeWindowOutline;

	// Custom TileMap Cursors
	QCursor									m_CursorFill;
	QCursor									m_CursorEyeDrop;
	QCursor									m_CursorEraser;

	// SubEntity
	bool									m_bSubTimelinePaused;
	int										m_iSubTimelineStartFrame;
	int										m_iSubTimelineRemainingFrames;
	bool									m_bSubTimelineDirty;			// If a timeline property has been modified, this indicates we need to re-extrapolate the properties with new inputs
	int										m_iSubElapsedTimelineFrames;
	int										m_iSubRemainingTimelineFrames;

public:
	EntityDraw(ProjectItemData *pProjItem, const FileDataPair *pInitFileDataRef);
	virtual ~EntityDraw();

	virtual void OnUndoStackIndexChanged(int iIndex) override;

	virtual void OnKeyPressEvent(QKeyEvent *pEvent) override;
	virtual void OnKeyReleaseEvent(QKeyEvent *pEvent) override;

	virtual void OnMousePressEvent(QMouseEvent *pEvent) override;
	virtual void OnMouseMoveEvent(QMouseEvent *pEvent) override;
	virtual void OnMouseReleaseEvent(QMouseEvent *pEvent) override;

	virtual void RefreshTransforms() override;

	HyEntity2d *GetRootEntity();

	EditModeState GetEditModeState() const;
	bool OnSetEditMode(bool bEnable);
	EntityDrawItem *GetCurEditItem() const;

	// Pass an valid/empty QMap for `keyFramesMapRef` when invoking this function from the root entity. It will be used and populated with the proper (sub-entity overriding) keyframes internally.
	void SetExtrapolatedDrawProperties(const int iDESTINATION_FRAME, QMap<EntityTreeItemData *, QMap<int, QJsonObject>> &keyFramesMapRef);
	void MergeKeyFrames(QMap<EntityTreeItemData *, QMap<int, QJsonObject>> &keyFramesMapRef, EntityTreeItemData *pEntItemData, EntityModel *pEntityModel);

	bool IsSubTimelinePaused() const;
	int GetSubTimelineFrame() const;
	bool SubTimelineEvent(int iMainTimelineFrame, QJsonObject timelineObj);

	EntityDrawItem *FindDrawItem(EntityTreeItemData *pEntTreeItemData);

protected:
	void DeleteClones();
	void FlushRootEntity();

	virtual void OnApplyJsonMeta(QJsonObject &itemMetaObj) override;
	virtual void OnResizeRenderer() override;
	virtual void OnRequestSelection(QList<IDrawExItem *> selectionList) override;
	virtual void OnPerformTransform() override;
};

#endif // ENTITYDRAW_H
