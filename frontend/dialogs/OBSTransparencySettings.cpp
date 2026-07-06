#include "OBSTransparencySettings.hpp"
#include <widgets/OBSBasic.hpp>
#include <OBSApp.hpp>
#include <QCheckBox>
#include <QSlider>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDialogButtonBox>
#include <QFormLayout>

#include "moc_OBSTransparencySettings.cpp"

OBSTransparencySettings::OBSTransparencySettings(QWidget *parent) : QDialog(parent)
{
	setWindowTitle(QTStr("TransparencySettings.Title"));
	setModal(true);
	setWindowModality(Qt::WindowModality::WindowModal);
	setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
	setFixedWidth(400);

	// Load original values
	originalAcrylic = config_get_bool(App()->GetUserConfig(), "Appearance", "EnableAcrylicBackdrop");
	originalOpacity = config_get_int(App()->GetUserConfig(), "Appearance", "DockOpacity");
	if (originalOpacity <= 0) {
		originalOpacity = 70;
	}

	QVBoxLayout *mainLayout = new QVBoxLayout(this);

	QFormLayout *formLayout = new QFormLayout();

	acrylicCheckbox = new QCheckBox(this);
	acrylicCheckbox->setChecked(originalAcrylic);
	formLayout->addRow(QTStr("TransparencySettings.EnableAcrylic"), acrylicCheckbox);

	opacitySlider = new QSlider(Qt::Horizontal, this);
	opacitySlider->setRange(0, 100);
	opacitySlider->setValue(originalOpacity);

	opacityValueLabel = new QLabel(QString("%1%").arg(originalOpacity), this);
	opacityValueLabel->setMinimumWidth(40);

	QHBoxLayout *sliderLayout = new QHBoxLayout();
	sliderLayout->addWidget(opacitySlider);
	sliderLayout->addWidget(opacityValueLabel);

	formLayout->addRow(QTStr("TransparencySettings.DockOpacity"), sliderLayout);

	mainLayout->addLayout(formLayout);

	QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	mainLayout->addWidget(buttonBox);

	// Connections
	connect(acrylicCheckbox, &QCheckBox::toggled, this, &OBSTransparencySettings::OnAcrylicToggled);
	connect(opacitySlider, &QSlider::valueChanged, this, &OBSTransparencySettings::OnOpacityChanged);
	connect(buttonBox, &QDialogButtonBox::accepted, this, &OBSTransparencySettings::OnAccepted);
	connect(buttonBox, &QDialogButtonBox::rejected, this, &OBSTransparencySettings::OnRejected);

	adjustSize();
}

void OBSTransparencySettings::OnAcrylicToggled(bool checked)
{
	config_set_bool(App()->GetUserConfig(), "Appearance", "EnableAcrylicBackdrop", checked);
	OBSBasic::Get()->UpdateAcrylicBackdrop();
}

void OBSTransparencySettings::OnOpacityChanged(int value)
{
	opacityValueLabel->setText(QString("%1%").arg(value));
	OBSBasic::Get()->UpdateDockOpacity(value);
}

void OBSTransparencySettings::OnAccepted()
{
	// Save permanently
	config_set_bool(App()->GetUserConfig(), "Appearance", "EnableAcrylicBackdrop", acrylicCheckbox->isChecked());
	config_set_int(App()->GetUserConfig(), "Appearance", "DockOpacity", opacitySlider->value());
	config_save_safe(App()->GetUserConfig(), "tmp", nullptr);
	accept();
}

void OBSTransparencySettings::OnRejected()
{
	// Restore originals
	config_set_bool(App()->GetUserConfig(), "Appearance", "EnableAcrylicBackdrop", originalAcrylic);
	config_set_int(App()->GetUserConfig(), "Appearance", "DockOpacity", originalOpacity);
	config_save_safe(App()->GetUserConfig(), "tmp", nullptr);

	OBSBasic::Get()->UpdateAcrylicBackdrop();
	OBSBasic::Get()->UpdateDockOpacity(originalOpacity);

	reject();
}
