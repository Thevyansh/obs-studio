#pragma once

#include <QWidget>

class ModernAnimations {
public:
	static void fadeIn(QWidget *widget, int durationMs = 200);
	static void fadeOut(QWidget *widget, int durationMs = 200);
};
