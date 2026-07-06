#pragma once

#include <QPushButton>

class ModernButton : public QPushButton {
	Q_OBJECT

public:
	enum class Variant {
		Primary,
		Secondary,
		Ghost,
		Danger,
		Success
	};

	enum class Size {
		Small,
		Medium,
		Large
	};

private:
	Variant variant = Variant::Secondary;
	Size buttonSize = Size::Medium;

public:
	explicit ModernButton(QWidget *parent = nullptr);
	explicit ModernButton(const QString &text, QWidget *parent = nullptr);
	virtual ~ModernButton() = default;

	void setVariant(Variant var);
	Variant getVariant() const { return variant; }

	void setButtonSize(Size sz);
	Size getButtonSize() const { return buttonSize; }

private:
	void updateButtonStyle();
};
