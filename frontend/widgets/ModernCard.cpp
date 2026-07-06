#include "ModernCard.hpp"
#include <QStyle>

ModernCard::ModernCard(QWidget *parent) : QFrame(parent)
{
	setObjectName("ModernCard");
	setProperty("elevation", elevation);
	setProperty("rounded", rounded);
	setProperty("hoverable", hoverable);
}

void ModernCard::setElevation(int value)
{
	if (elevation != value) {
		elevation = value;
		updateCardStyle();
	}
}

void ModernCard::setRounded(bool value)
{
	if (rounded != value) {
		rounded = value;
		updateCardStyle();
	}
}

void ModernCard::setHoverable(bool value)
{
	if (hoverable != value) {
		hoverable = value;
		updateCardStyle();
	}
}

void ModernCard::updateCardStyle()
{
	setProperty("elevation", elevation);
	setProperty("rounded", rounded);
	setProperty("hoverable", hoverable);

	style()->unpolish(this);
	style()->polish(this);
	update();
}
