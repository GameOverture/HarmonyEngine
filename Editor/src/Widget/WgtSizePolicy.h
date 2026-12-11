/**************************************************************************
*	WgtSizePolicy.h
*
*	Harmony Engine - HyEditor
*	Copyright (c) 2026 Jason Knobler
*
*	GPL/LGPL License:
*	https://github.com/GameOverture/HarmonyEngine/blob/main/Editor/LICENSE
*************************************************************************/
#ifndef WgtSizePolicy_H
#define WgtSizePolicy_H

#include <QWidget>
#include <QSpinBox>
#include <QMouseEvent>

namespace Ui {
class WgtSizePolicy;
}

class WgtSizePolicy : public QWidget
{
	Q_OBJECT

public:
	explicit WgtSizePolicy(QWidget *parent = 0);
	WgtSizePolicy(HySizePolicy horzPolicy, HySizePolicy vertPolicy, bool bLockProportions, QWidget *parent = nullptr);
	virtual ~WgtSizePolicy();

	void Init(HySizePolicy horzPolicy, HySizePolicy vertPolicy, bool bLockProportions); // Required when using default ctor

	QJsonObject Serialize();

public Q_SLOTS:
	void on_chkLockProportions_clicked();

Q_SIGNALS:
	void ValueChanged(QVariant newValue);

protected:
	virtual void focusInEvent(QFocusEvent *pEvent) override;

private:
	Ui::WgtSizePolicy *ui;
};

#endif // WgtSizePolicy_H
