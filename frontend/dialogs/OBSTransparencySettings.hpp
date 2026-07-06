#pragma once

#include <QDialog>

class QCheckBox;
class QSlider;
class QLabel;

class OBSTransparencySettings : public QDialog {
	Q_OBJECT

	QCheckBox *acrylicCheckbox;
	QSlider *opacitySlider;
	QLabel *opacityValueLabel;

	bool originalAcrylic;
	int originalOpacity;

public:
	OBSTransparencySettings(QWidget *parent);
	virtual ~OBSTransparencySettings() = default;

private slots:
	void OnAcrylicToggled(bool checked);
	void OnOpacityChanged(int value);
	void OnAccepted();
	void OnRejected();
};
