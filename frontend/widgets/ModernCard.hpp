#pragma once

#include <QFrame>

class ModernCard : public QFrame {
	Q_OBJECT

	int elevation = 0;
	bool rounded = true;
	bool hoverable = false;

public:
	explicit ModernCard(QWidget *parent = nullptr);
	virtual ~ModernCard() = default;

	void setElevation(int value);
	int getElevation() const { return elevation; }

	void setRounded(bool value);
	bool isRounded() const { return rounded; }

	void setHoverable(bool value);
	bool isHoverable() const { return hoverable; }

private:
	void updateCardStyle();
};
