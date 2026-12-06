/**************************************************************************
 *	DlgSetUiPanel.cpp
 *
 *	Harmony Engine - HyEditor
 *	Copyright (c) 2025 Jason Knobler
 *
 *	GPL/LGPL License:
 *	https://github.com/GameOverture/HarmonyEngine/blob/main/Editor/LICENSE
 *************************************************************************/
#include "Global.h"
#include "DlgSetUiPanel.h"
#include "ui_DlgSetUiPanel.h"
#include "Project.h"

#include <QColorDialog>

DlgSetUiPanel::DlgSetUiPanel(Project &projectRef, QString sTitle, HyPanelInit &init, QUuid nodeUuid, QWidget *parent /*= nullptr*/) :
	QDialog(parent),
	m_ProjectRef(projectRef),
	m_Init(init),
	m_NodeUuid(nodeUuid),
	ui(new Ui::DlgSetUiPanel)
{
	ui->setupUi(this);
	setWindowTitle(sTitle);

	ui->vsbSpecifySize->Init(SPINBOXTYPE_Double2d, static_cast<float>(-MAX_INT_RANGE), static_cast<float>(MAX_INT_RANGE));
	connect(ui->vsbSpecifySize, SIGNAL(ValueChanged(QVariant)), this, SLOT(OnSizeChanged(QVariant)));

	if(m_Init.m_eNodeType == HYTYPE_Unknown)
		m_Init.m_eNodeType = HYTYPE_Primitive;

	SyncNodeComboBox();
	SyncWidgets();
}

DlgSetUiPanel::~DlgSetUiPanel()
{
	delete ui;
}

HyPanelInit DlgSetUiPanel::GetPanelInit()
{
	return m_Init;
}

QUuid DlgSetUiPanel::GetNodeUuid()
{
	return m_NodeUuid;
}

/*static*/ QVariant DlgSetUiPanel::SerializePanelInit(const HyPanelInit &init, QUuid nodeUuid)
{
	QJsonObject serializedObj;
	serializedObj.insert("nodeType", HyGlobal::ItemName(HyGlobal::ConvertHyType(init.m_eNodeType), false));
	serializedObj.insert("width", QJsonValue(static_cast<double>(init.m_fWidth)));
	serializedObj.insert("height", QJsonValue(static_cast<double>(init.m_fHeight)));
	serializedObj.insert("nodeUuid", nodeUuid.toString(QUuid::WithoutBraces));
	serializedObj.insert("strokeSize", QJsonValue(static_cast<double>(init.m_fStrokeSize)));
	serializedObj.insert("panelColor", QJsonValue(static_cast<qint64>(init.m_PanelColor.GetAsHexCode())));
	serializedObj.insert("strokeColor", QJsonValue(static_cast<qint64>(init.m_StrokeColor.GetAsHexCode())));
	serializedObj.insert("tertiaryColor", QJsonValue(static_cast<qint64>(init.m_TertiaryColor.GetAsHexCode())));

	return QVariant(serializedObj);
}

/*static*/ HyPanelInit DlgSetUiPanel::DeserializePanelInit(const QJsonObject &serializedObj, QUuid &nodeUuidOut)
{
	HyPanelInit init;
	init.m_eNodeType = HyGlobal::ConvertItemType(HyGlobal::GetTypeFromString(serializedObj["nodeType"].toString()));
	init.m_fWidth = serializedObj["width"].toDouble();
	init.m_fHeight = serializedObj["height"].toDouble();
	init.m_NodePath.Clear();
	init.m_fStrokeSize = serializedObj["strokeSize"].toDouble();
	init.m_PanelColor = serializedObj["panelColor"].toVariant().toUInt();
	init.m_StrokeColor = serializedObj["strokeColor"].toVariant().toUInt();
	init.m_TertiaryColor = serializedObj["tertiaryColor"].toVariant().toUInt();

	nodeUuidOut = QUuid(serializedObj["nodeUuid"].toString());

	return init;
}

void DlgSetUiPanel::SyncNodeComboBox()
{
	const QMap<QUuid, TreeModelItemData *> &projItemMapRef = m_ProjectRef.GetItemMap();

	QList<ProjectItemData *> validItemList;
	for(auto iter = projItemMapRef.keyValueBegin(); iter != projItemMapRef.keyValueEnd(); ++iter)
	{
		if(iter->second->IsProjectItemData() && (iter->second->GetType() == ITEM_Sprite || iter->second->GetType() == ITEM_Spine))
			validItemList.append(static_cast<ProjectItemData *>(iter->second));
	}
	if(validItemList.empty() == false)
	{
		std::sort(validItemList.begin(), validItemList.end(),
			[](const ProjectItemData *pOne, const ProjectItemData *pTwo)
			{
				if(pOne->GetType() == ITEM_Sprite && pTwo->GetType() != ITEM_Sprite)
					return true;
				else if(pTwo->GetType() == ITEM_Sprite && pOne->GetType() != ITEM_Sprite)
					return false;
				else
					return pOne->GetName(true) < pTwo->GetName(true);
			});
	}

	ui->cmbNode->clear();
	for(ProjectItemData *pItem : validItemList)
		ui->cmbNode->addItem(pItem->GetIcon(SUBICON_None), pItem->GetName(true), pItem->GetUuid());
}

void DlgSetUiPanel::SyncWidgets()
{
	if(m_Init.m_eNodeType == HYTYPE_Entity)
		ui->stackedWidget->setCurrentIndex(PAGE_BoundingVolume);
	else if(m_Init.m_eNodeType == HYTYPE_Primitive)
		ui->stackedWidget->setCurrentIndex(PAGE_Primitive);
	else
		ui->stackedWidget->setCurrentIndex(PAGE_Node);

	QPointF size = QPointF(m_Init.m_fWidth, m_Init.m_fHeight);
	ui->grpSpecifySize->setChecked(size.x() != 0.0f && size.y() != 0.0f);
	ui->vsbSpecifySize->SetValue(size);
	ui->sbPrimFrame->setValue(static_cast<int>(m_Init.m_fStrokeSize));

	SetPrimColor(m_Init.m_PanelColor, ui->btnPanelColor, false);
	SetPrimColor(m_Init.m_StrokeColor, ui->btnFrameColor, false);
	SetPrimColor(m_Init.m_TertiaryColor, ui->btnTertiaryColor, false);

	if(m_Init.IsDefaultColors())
		ui->grpColors->setChecked(false);
	else
		ui->grpColors->setChecked(true);

	if(ui->grpSpecifySize->isChecked())
		ui->vsbSpecifySize->SetValue(size);
	else
		ui->vsbSpecifySize->SetValue(QPointF(0.0f, 0.0f));

	ui->cmbNode->setCurrentIndex(ui->cmbNode->findData(m_NodeUuid));
}

void DlgSetUiPanel::on_radBoundingVolume_toggled(bool bChecked)
{
	if(bChecked)
	{
		m_Init.m_eNodeType = HYTYPE_Entity;
		ui->stackedWidget->setCurrentIndex(PAGE_BoundingVolume);
	}
}

void DlgSetUiPanel::on_radPrimitive_toggled(bool bChecked)
{
	if(bChecked)
	{
		m_Init.m_eNodeType = HYTYPE_Primitive;
		ui->stackedWidget->setCurrentIndex(PAGE_Primitive);
	}
}

void DlgSetUiPanel::on_radNode_toggled(bool bChecked)
{
	if(bChecked)
	{
		m_Init.m_eNodeType = HYTYPE_Unknown;

		const QMap<QUuid, TreeModelItemData *> &projItemMapRef = m_ProjectRef.GetItemMap();
		if(projItemMapRef.contains(ui->cmbNode->currentData().value<QUuid>()))
			m_Init.m_eNodeType = HyGlobal::ConvertItemType(projItemMapRef[ui->cmbNode->currentData().value<QUuid>()]->GetType());
		else
			HyGuiLog("No valid node items found", LOGTYPE_Warning);

		ui->stackedWidget->setCurrentIndex(PAGE_Node);
	}
}

void DlgSetUiPanel::OnSizeChanged(QVariant newSize)
{
	if(ui->grpSpecifySize->isChecked() == false)
	{
		m_Init.m_fWidth = 0.0f;
		m_Init.m_fHeight = 0.0f;
	}
	else
	{
		m_Init.m_fWidth = newSize.toPointF().x();
		m_Init.m_fHeight = newSize.toPointF().y();
	}
}

void DlgSetUiPanel::on_grpColors_toggled(bool bChecked)
{
	if(ui->grpColors->isChecked() == false)
	{
		m_Init.m_PanelColor = SetPrimColor(HyColor::WidgetPanel, ui->btnPanelColor, false);
		m_Init.m_StrokeColor = SetPrimColor(HyColor::WidgetStroke, ui->btnFrameColor, false);
		m_Init.m_TertiaryColor = SetPrimColor(HyColor::WidgetTertiary, ui->btnTertiaryColor, false);
	}
}

void DlgSetUiPanel::on_sbPrimFrame_valueChanged(int arg1)
{
	m_Init.m_fStrokeSize = ui->sbPrimFrame->value();
}

void DlgSetUiPanel::on_btnPanelColor_clicked()
{
	m_Init.m_PanelColor = SetPrimColor(m_Init.m_PanelColor, ui->btnPanelColor, true);
}

void DlgSetUiPanel::on_btnFrameColor_clicked()
{
	m_Init.m_StrokeColor = SetPrimColor(m_Init.m_StrokeColor, ui->btnFrameColor, true);
}

void DlgSetUiPanel::on_btnTertiaryColor_clicked()
{
	m_Init.m_TertiaryColor = SetPrimColor(m_Init.m_TertiaryColor, ui->btnTertiaryColor, true);
}

void DlgSetUiPanel::on_cmbNode_currentIndexChanged(int index)
{
	m_NodeUuid = ui->cmbNode->currentData().toUuid();
}

HyColor DlgSetUiPanel::SetPrimColor(HyColor startingColor, QPushButton *pButton, bool bShowDialog)
{
	QColor color = HyGlobal::ConvertHyColor(startingColor);

	if(bShowDialog)
	{
		QColorDialog *pDlg = new QColorDialog(color, this);
		if(pDlg->exec() == QDialog::Accepted)
			color = pDlg->currentColor();
		delete pDlg;
	}

	if(color.isValid())
	{
		// Override the current stylesheet
		QString sStyleSheet = "QPushButton { background-color: rgb(";
		sStyleSheet += QString::number(color.red());
		sStyleSheet += ", ";
		sStyleSheet += QString::number(color.green());
		sStyleSheet += ", ";
		sStyleSheet += QString::number(color.blue());
		sStyleSheet += "); }";
		pButton->setStyleSheet(sStyleSheet);

		// This is required for a blank stylesheet (Corpy NT6)
		QPalette pal = pButton->palette();
		pal.setColor(QPalette::Button, color);
		pButton->setAutoFillBackground(true);
		pButton->setPalette(pal);

		// Refresh the widget and redraw
		pButton->update();
	}

	return HyGlobal::ConvertQColor(color);
}
