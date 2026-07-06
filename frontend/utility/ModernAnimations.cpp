#include "ModernAnimations.hpp"
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QEasingCurve>

void ModernAnimations::fadeIn(QWidget *widget, int durationMs)
{
	if (!widget)
		return;

	QGraphicsOpacityEffect *effect = new QGraphicsOpacityEffect(widget);
	widget->setGraphicsEffect(effect);

	QPropertyAnimation *animation = new QPropertyAnimation(effect, "opacity");
	animation->setDuration(durationMs);
	animation->setStartValue(0.0);
	animation->setEndValue(1.0);
	animation->setEasingCurve(QEasingCurve::OutQuad);

	QObject::connect(animation, &QPropertyAnimation::finished, animation, [effect, widget]() {
		widget->setGraphicsEffect(nullptr);
		effect->deleteLater();
	});

	animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void ModernAnimations::fadeOut(QWidget *widget, int durationMs)
{
	if (!widget)
		return;

	QGraphicsOpacityEffect *effect = new QGraphicsOpacityEffect(widget);
	widget->setGraphicsEffect(effect);

	QPropertyAnimation *animation = new QPropertyAnimation(effect, "opacity");
	animation->setDuration(durationMs);
	animation->setStartValue(1.0);
	animation->setEndValue(0.0);
	animation->setEasingCurve(QEasingCurve::OutQuad);

	QObject::connect(animation, &QPropertyAnimation::finished, animation, [effect, widget]() {
		widget->hide();
		widget->setGraphicsEffect(nullptr);
		effect->deleteLater();
	});

	animation->start(QAbstractAnimation::DeleteWhenStopped);
}
