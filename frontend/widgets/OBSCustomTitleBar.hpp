#pragma once

#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QHBoxLayout>
#include <QPointer>
#include <QMenu>
#include <memory>
#include "ModernButton.hpp"

class OBSBasic;

class OBSCustomTitleBar : public QWidget {
	Q_OBJECT

	OBSBasic *main;

	QLabel *logoLabel;
	QLabel *titleLabel;

	// Window control buttons
	ModernButton *minimizeButton;
	ModernButton *maximizeButton;
	ModernButton *closeButton;

	friend class OBSBasic;

public slots:
	void UpdateMaximizeIcon();

public:
	// Returns true and sets result if the screen point hits the maximize button
	// (used for Windows 11 Snap Layouts support)
	bool hitTestMaximizeButton(const QPoint &screenPos) const;

protected:
	void mousePressEvent(QMouseEvent *event) override;
	void mouseDoubleClickEvent(QMouseEvent *event) override;
	void paintEvent(QPaintEvent *event) override;

public:
	OBSCustomTitleBar(OBSBasic *main);
	virtual ~OBSCustomTitleBar() = default;
};
