#include "ModernButton.hpp"
#include <QStyle>

ModernButton::ModernButton(QWidget *parent) : QPushButton(parent)
{
	setObjectName("ModernButton");
	setProperty("variant", "secondary");
	setProperty("buttonSize", "medium");
}

ModernButton::ModernButton(const QString &text, QWidget *parent) : QPushButton(text, parent)
{
	setObjectName("ModernButton");
	setProperty("variant", "secondary");
	setProperty("buttonSize", "medium");
}

void ModernButton::setVariant(Variant var)
{
	if (variant != var) {
		variant = var;
		updateButtonStyle();
	}
}

void ModernButton::setButtonSize(Size sz)
{
	if (buttonSize != sz) {
		buttonSize = sz;
		updateButtonStyle();
	}
}

void ModernButton::updateButtonStyle()
{
	QString varStr;
	switch (variant) {
	case Variant::Primary:
		varStr = "primary";
		break;
	case Variant::Secondary:
		varStr = "secondary";
		break;
	case Variant::Ghost:
		varStr = "ghost";
		break;
	case Variant::Danger:
		varStr = "danger";
		break;
	case Variant::Success:
		varStr = "success";
		break;
	}

	QString sizeStr;
	switch (buttonSize) {
	case Size::Small:
		sizeStr = "small";
		break;
	case Size::Medium:
		sizeStr = "medium";
		break;
	case Size::Large:
		sizeStr = "large";
		break;
	}

	setProperty("variant", varStr);
	setProperty("buttonSize", sizeStr);

	style()->unpolish(this);
	style()->polish(this);
	update();
}
