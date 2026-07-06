#include "OBSCustomTitleBar.hpp"
#include "OBSBasic.hpp"
#include "qt-wrappers.hpp"

#include <QMouseEvent>
#include <QWindow>
#include <QStyle>
#include <QHBoxLayout>
#include <QIcon>
#include <QPainter>
#include <QPaintEvent>
#include <QFont>

OBSCustomTitleBar::OBSCustomTitleBar(OBSBasic *main_) : QWidget(main_), main(main_)
{
	setObjectName("OBSCustomTitleBar");
	setFixedHeight(40);

	QHBoxLayout *layout = new QHBoxLayout(this);
	layout->setContentsMargins(10, 0, 0, 0);
	layout->setSpacing(5);

	// Left Section: Logo & Title
	logoLabel = new QLabel(this);
	logoLabel->setPixmap(QIcon(":/res/images/obs.png").pixmap(20, 20));
	logoLabel->setFixedSize(20, 20);
	layout->addWidget(logoLabel);

	titleLabel = new QLabel("OBS Studio", this);
	titleLabel->setObjectName("titleLabel");
	titleLabel->setStyleSheet("font-weight: bold; font-size: 12px; margin-right: 15px;");
	layout->addWidget(titleLabel);

	// Push everything to the right
	layout->addStretch(1);

	// Right Section: Window Control Buttons (Minimize, Maximize, Close)
	// Use Segoe MDL2 Assets font for native Windows 11 icon glyphs
	QFont captionFont("Segoe MDL2 Assets", 10);

	QHBoxLayout *windowButtonsLayout = new QHBoxLayout();
	windowButtonsLayout->setContentsMargins(0, 0, 0, 0);
	windowButtonsLayout->setSpacing(0);

	minimizeButton = new ModernButton(this);
	minimizeButton->setObjectName("minimizeBtn");
	minimizeButton->setVariant(ModernButton::Variant::Ghost);
	minimizeButton->setFont(captionFont);
	minimizeButton->setText(QChar(0xE921)); // ChromeMinimize
	minimizeButton->setFixedSize(46, 40);
	minimizeButton->setFocusPolicy(Qt::NoFocus);
	windowButtonsLayout->addWidget(minimizeButton);

	maximizeButton = new ModernButton(this);
	maximizeButton->setObjectName("maximizeBtn");
	maximizeButton->setVariant(ModernButton::Variant::Ghost);
	maximizeButton->setFont(captionFont);
	maximizeButton->setText(QChar(0xE922)); // ChromeMaximize
	maximizeButton->setFixedSize(46, 40);
	maximizeButton->setFocusPolicy(Qt::NoFocus);
	windowButtonsLayout->addWidget(maximizeButton);

	closeButton = new ModernButton(this);
	closeButton->setObjectName("closeBtn");
	closeButton->setVariant(ModernButton::Variant::Ghost);
	closeButton->setFont(captionFont);
	closeButton->setText(QChar(0xE8BB)); // ChromeClose
	closeButton->setFixedSize(46, 40);
	closeButton->setFocusPolicy(Qt::NoFocus);
	windowButtonsLayout->addWidget(closeButton);

	layout->addLayout(windowButtonsLayout);

	// Window control button connections
	connect(minimizeButton, &QPushButton::clicked, this, [this]() {
		window()->showMinimized();
	});
	connect(maximizeButton, &QPushButton::clicked, this, [this]() {
		if (window()->isMaximized())
			window()->showNormal();
		else
			window()->showMaximized();
	});
	connect(closeButton, &QPushButton::clicked, this, [this]() {
		window()->close();
	});
}

void OBSCustomTitleBar::UpdateMaximizeIcon()
{
	QFont captionFont("Segoe MDL2 Assets", 10);
	maximizeButton->setFont(captionFont);
	if (window()->isMaximized())
		maximizeButton->setText(QChar(0xE923)); // ChromeRestore
	else
		maximizeButton->setText(QChar(0xE922)); // ChromeMaximize
}

bool OBSCustomTitleBar::hitTestMaximizeButton(const QPoint &screenPos) const
{
	if (!maximizeButton || !maximizeButton->isVisible())
		return false;

	QPoint localPos = maximizeButton->mapFromGlobal(screenPos);
	return maximizeButton->rect().contains(localPos);
}

void OBSCustomTitleBar::mousePressEvent(QMouseEvent *event)
{
	if (event->button() == Qt::LeftButton) {
		QWindow *windowHandle = window()->windowHandle();
		if (windowHandle) {
			windowHandle->startSystemMove();
			return;
		}
	}
	QWidget::mousePressEvent(event);
}

void OBSCustomTitleBar::mouseDoubleClickEvent(QMouseEvent *event)
{
	if (event->button() == Qt::LeftButton) {
		if (window()->isMaximized())
			window()->showNormal();
		else
			window()->showMaximized();
		return;
	}
	QWidget::mouseDoubleClickEvent(event);
}

void OBSCustomTitleBar::paintEvent(QPaintEvent *event)
{
	Q_UNUSED(event);
	QPainter painter(this);

	// Don't paint a background — let the DWM acrylic/Mica backdrop show through.
	// Only paint a subtle 1px bottom border for visual separation.
	QColor borderColor(255, 255, 255, 20);
	painter.setPen(borderColor);
	painter.drawLine(0, height() - 1, width(), height() - 1);
}
