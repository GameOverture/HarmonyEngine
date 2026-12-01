/**************************************************************************
*	EntityWidget.h
*
*	Harmony Engine - HyEditor
*	Copyright (c) 2018 Jason Knobler
*
*	GPL/LGPL License:
*	https://github.com/GameOverture/HarmonyEngine/blob/main/Editor/LICENSE
*************************************************************************/
#ifndef ENTITYWIDGET_H
#define ENTITYWIDGET_H

#include "Global.h"
#include "EntityModel.h"
#include "IWidget.h"

#include <QElapsedTimer>

namespace Ui {
class EntityWidget;
}

class PropertiesTreeMultiModel;

enum ShowLayoutsSetting
{
	SHOWLAYOUTS_All = 0,
	SHOWLAYOUTS_RootPlusSelected,
	SHOWLAYOUTS_RootOnly,
	SHOWLAYOUTS_SelectedOnly,
	SHOWLAYOUTS_None
};

class EntityWidget : public IWidget
{
	Q_OBJECT

	QMenu								m_ContextMenu;

	EntityPropertiesTreeMultiModel *	m_pMultiPropModel;

	QTimer *							m_pPreviewUpdateTimer;
	QList<QUuid>						m_PreviewSelectedItemsList; // Used to restore what selected items were after previewing ends
	QElapsedTimer						m_PreviewElapsedTimer;
	int									m_iPreviewStartingFrame;

public:
	explicit EntityWidget(ProjectItemData &itemRef, QWidget *pParent = nullptr);
	~EntityWidget();

	virtual void OnGiveMenuActions(QMenu *pMenu) override;
	virtual void OnUpdateActions() override;
	virtual void OnFocusState(int iStateIndex, QVariant subState) override;

	void ShowCustomBaseClassTextBox(bool bShow);
	void SyncCustomBaseClassText();

	void SetAnimStatesEnabled(bool bEnable);

	QModelIndexList GetSelectedItems() const;
	void RequestSelectedItems(QList<QUuid> uuidList); // Will clear and select only what 'uuidList' contains
	void RequestSelectedItemChange(EntityTreeItemData *pTreeItemData, QItemSelectionModel::SelectionFlags flags);

	ShowLayoutsSetting GetShowLayoutsSetting() const;
	QUuid FindLayoutItemFromSelected() const;

	void ExpandAllGuiLayouts();

	void SetExtrapolatedProperties();

	bool IsEditMode() const;
	void SetEditMode(EntityTreeItemData *pItemToEdit);

protected:
	virtual void showEvent(QShowEvent *pEvent) override;
	virtual void resizeEvent(QResizeEvent *pEvent) override;

	void StopPreview();
	void ToggleEditMode(EntityTreeItemData *pCurItemData);

	void OnToggleSetConstructor();

	void CycleEditMode(bool bNext);

public Q_SLOTS:
	void OnKeySpace();

private Q_SLOTS:
	void OnKeyQ();
	void OnKeyE();
	void OnKeyShiftQ();
	void OnKeyShiftE();
	void OnKeyF();
	void OnKeyShiftF();
	void OnKeyEsc();

	void on_cmbBaseClass_activated(int iIndex);
	void on_txtCustomBaseClass_editingFinished();

	void on_chkEnableAnimStates_clicked();

	void on_nodeTree_doubleClicked(const QModelIndex &index);

	void OnContextMenu(const QPoint &pos);
	void OnTreeFocusIndexChanged(const QModelIndex &curIndex, const QModelIndex &prevIndex);
	void OnTreeSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected);
	void OnCollapsedNode(const QModelIndex &indexRef);

	void on_actionAddChildren_triggered();
	void on_actionAddTileMap_triggered();
	
	void on_actionAddPrimitive_triggered();
	void on_actionAddPrimBox_triggered();
	void on_actionAddPrimCircle_triggered();
	void on_actionAddPrimLineSegment_triggered();
	void on_actionAddPrimPolygon_triggered();
	void on_actionAddPrimCapsule_triggered();
	void on_actionAddPrimLineChain_triggered();

	void on_actionAddShape_triggered();
	void on_actionAddChain_triggered();
	void on_actionAddPoint_triggered();

	void on_actionAddLayoutHorz_triggered();
	void on_actionAddLayoutVert_triggered();
	void on_actionAddSpacer_triggered();

	void on_actionAddLabel_triggered();
	void on_actionAddRichLabel_triggered();
	void on_actionAddButton_triggered();
	void on_actionAddRackMeter_triggered();
	void on_actionAddBarMeter_triggered();
	void on_actionAddCheckBox_triggered();
	void on_actionAddRadioButton_triggered();
	void on_actionAddTextField_triggered();
	void on_actionAddComboBox_triggered();
	void on_actionAddSlider_triggered();

	void on_cmbShowLayouts_activated(int iIndex);

	void on_actionOrderChildrenUp_triggered();
	void on_actionOrderChildrenDown_triggered();
	
	void on_actionReplaceItems_triggered();
	void on_actionRemoveItems_triggered();

	void on_actionConvertShape_triggered();

	void on_actionRenameItem_triggered();

	void on_actionUnpackFromArray_triggered();
	void on_actionPackToArray_triggered();
	void on_actionDuplicateToArray_triggered();
	
	void on_actionCutEntityItems_triggered();
	void on_actionCopyEntityItems_triggered();
	void on_actionPasteEntityItems_triggered();

	void on_actionEditMode_toggled(bool bChecked);
	void on_chkEditMode_clicked();
	void on_chkSetConstructor_clicked();

	void OnPreviewUpdate(); // Update callback when playing preview (spacebar)

private:
	Ui::EntityWidget *ui;
};

#endif // ENTITYWIDGET_H
