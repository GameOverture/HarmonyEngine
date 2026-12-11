/**************************************************************************
*	WgtSizePolicy.cpp
*
*	Harmony Engine - HyEditor
*	Copyright (c) 2026 Jason Knobler
*
*	GPL/LGPL License:
*	https://github.com/GameOverture/HarmonyEngine/blob/main/Editor/LICENSE
*************************************************************************/
#include "Global.h"
#include "WgtSizePolicy.h"
#include "ui_WgtSizePolicy.h"

WgtSizePolicy::WgtSizePolicy(QWidget *parent) :
	QWidget(parent),
	ui(new Ui::WgtSizePolicy)
{
	ui->setupUi(this);
	// NOTE: WHEN THIS CONSTRUCTOR IS USED. Init() MUST BE CALLED
}

WgtSizePolicy::WgtSizePolicy(HySizePolicy horzPolicy, HySizePolicy vertPolicy, bool bLockProportions, QWidget *parent /*= nullptr*/) :
	QWidget(parent),
	ui(new Ui::WgtSizePolicy)
{
	ui->setupUi(this);
	Init(horzPolicy, vertPolicy, bLockProportions);
}

/*virtual*/ WgtSizePolicy::~WgtSizePolicy()
{
	delete ui;
}

void WgtSizePolicy::Init(HySizePolicy horzPolicy, HySizePolicy vertPolicy, bool bLockProportions)
{
	ui->cmbHorz->clear();
	ui->cmbHorz->addItems(HyGlobal::GetSizePolicyNameList());
	ui->cmbVert->clear();
	ui->cmbVert->addItems(HyGlobal::GetSizePolicyNameList());

	ui->cmbHorz->setCurrentIndex(horzPolicy);
	ui->cmbVert->setCurrentIndex(vertPolicy);
	ui->chkLockProportions->setChecked(bLockProportions);
}

QJsonObject WgtSizePolicy::Serialize()
{
	QJsonObject sizePolicyObj;
	sizePolicyObj.insert("horzPolicy", HyGlobal::GetSizePolicyNameList()[ui->cmbHorz->currentIndex()]);
	sizePolicyObj.insert("vertPolicy", HyGlobal::GetSizePolicyNameList()[ui->cmbVert->currentIndex()]);
	sizePolicyObj.insert("lockProportions", ui->chkLockProportions->isChecked());
	
	return sizePolicyObj;
}

void WgtSizePolicy::on_chkLockProportions_clicked()
{
	bool bChecked = ui->chkLockProportions->isChecked();
	if(bChecked)
	{
		ui->cmbVert->setVisible(false);
		ui->lblHorz->setVisible(false);
		ui->lblVert->setVisible(false);
	}
	else
	{
		ui->cmbVert->setVisible(true);
		ui->lblHorz->setVisible(true);
		ui->lblVert->setVisible(true);
	}
}

/*virtual*/ void WgtSizePolicy::focusInEvent(QFocusEvent *pEvent) /*override*/
{
	QWidget::focusInEvent(pEvent);
	//switch(ui->stackedWidget->currentIndex())
	//{
	//case SPINBOXTYPE_Int2d:
	//	ui->intSpinBoxX->setFocus(Qt::TabFocusReason);
	//	ui->intSpinBoxX->selectAll();
	//	break;
	//case SPINBOXTYPE_Double2d:
	//	ui->doubleSpinBoxX->setFocus(Qt::TabFocusReason);
	//	ui->doubleSpinBoxX->selectAll();
	//	break;
	//case SPINBOXTYPE_Int3d:
	//	ui->intSpinBox3dX->setFocus(Qt::TabFocusReason);
	//	ui->intSpinBox3dX->selectAll();
	//	break;
	//case SPINBOXTYPE_Double3d:
	//	ui->doubleSpinBox3dX->setFocus(Qt::TabFocusReason);
	//	ui->doubleSpinBox3dX->selectAll();
	//	break;
	//case SPINBOXTYPE_Int4d:
	//	ui->intSpinBox4dX->setFocus(Qt::TabFocusReason);
	//	ui->intSpinBox4dX->selectAll();
	//	break;
	//case SPINBOXTYPE_Double4d:
	//	ui->doubleSpinBox4dX->setFocus(Qt::TabFocusReason);
	//	ui->doubleSpinBox4dX->selectAll();
	//	break;
	//}
}
