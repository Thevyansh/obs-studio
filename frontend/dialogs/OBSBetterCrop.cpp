#include "OBSBetterCrop.hpp"
#include <QPainterPath>
#include <QPainter>
#include <QPen>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QMouseEvent>

BetterActionRow::BetterActionRow(const QIcon &icon, const QString &title, const QString &subtitle, QWidget *parent)
	: QFrame(parent)
{
	setCursor(Qt::PointingHandCursor);
	setAttribute(Qt::WA_StyledBackground, true);

	QHBoxLayout *rowLayout = new QHBoxLayout(this);
	rowLayout->setContentsMargins(8, 6, 8, 6);
	rowLayout->setSpacing(12);

	iconLabel = new QLabel(this);
	iconLabel->setPixmap(icon.pixmap(16, 16));
	iconLabel->setFixedSize(16, 16);
	rowLayout->addWidget(iconLabel);

	QVBoxLayout *textLayout = new QVBoxLayout();
	textLayout->setContentsMargins(0, 0, 0, 0);
	textLayout->setSpacing(2);

	titleLabel = new QLabel(title, this);
	titleLabel->setStyleSheet("color: #FFFFFF; font-size: 12px; font-weight: 600; background: transparent;");
	textLayout->addWidget(titleLabel);

	subtitleLabel = new QLabel(subtitle, this);
	subtitleLabel->setStyleSheet("color: #94A3B8; font-size: 10px; font-weight: 400; background: transparent;");
	textLayout->addWidget(subtitleLabel);

	rowLayout->addLayout(textLayout);
	rowLayout->addStretch();

	setStyleSheet(
		"BetterActionRow {"
		"  background-color: transparent;"
		"  border-radius: 8px;"
		"}"
		"BetterActionRow:hover {"
		"  background-color: rgba(255, 255, 255, 0.04);"
		"}"
	);
}

void BetterActionRow::mousePressEvent(QMouseEvent *event)
{
	QFrame::mousePressEvent(event);
	if (event->button() == Qt::LeftButton) {
		emit clicked();
	}
}

#include <widgets/OBSBasic.hpp>
#include <widgets/OBSBasicPreview.hpp>
#include <obs-frontend-api.h>
#include <obs.h>

#include <QGraphicsDropShadowEffect>
#include <QMessageBox>

#define HANDLE_LEFT   (1 << 0)
#define HANDLE_RIGHT  (1 << 1)
#define HANDLE_TOP    (1 << 2)
#define HANDLE_BOTTOM (1 << 3)
#define HANDLE_ALL    0x100

static bool FindSelectedSceneItem(obs_scene_t * /*scene*/, obs_sceneitem_t *item, void *param)
{
	obs_sceneitem_t **found = (obs_sceneitem_t **)param;
	if (obs_sceneitem_selected(item)) {
		*found = item;
		return false;
	}
	if (obs_sceneitem_is_group(item)) {
		obs_sceneitem_group_enum_items(item, FindSelectedSceneItem, param);
		if (*found)
			return false;
	}
	return true;
}

static obs_sceneitem_t *GetSelectedSceneItem()
{
	obs_source_t *source = obs_frontend_get_current_scene();
	if (!source)
		return nullptr;
	obs_scene_t *scene = obs_scene_from_source(source);
	obs_sceneitem_t *found = nullptr;
	if (scene) {
		obs_scene_enum_items(scene, FindSelectedSceneItem, &found);
	}
	obs_source_release(source);
	return found;
}

static obs_source_t *GetSelectedSource()
{
	obs_sceneitem_t *item = GetSelectedSceneItem();
	return item ? obs_sceneitem_get_source(item) : nullptr;
}

static obs_source_t *GetBetterCropFilter(obs_source_t *source)
{
	if (!source)
		return nullptr;
	obs_source_t *found = nullptr;
	obs_source_enum_filters(source, [](obs_source_t * /*source*/, obs_source_t *filter, void *param) {
		obs_source_t **found_ptr = (obs_source_t **)param;
		const char *id = obs_source_get_unversioned_id(filter);
		if (strcmp(id, "better_crop_filter") == 0) {
			*found_ptr = obs_source_get_ref(filter);
		}
	}, &found);
	return found;
}

// -----------------------------------------------------------------------------
// BetterToolbarPopover & OBSBetterSourceToolbar Implementation
// -----------------------------------------------------------------------------

static void SetCropFilterMargins(obs_source_t *source, int left, int top, int right, int bottom, int radius)
{
	obs_source_t *filter = GetBetterCropFilter(source);
	if (!filter) {
		obs_data_t *settings = obs_data_create();
		obs_data_set_bool(settings, "relative", true);
		obs_data_set_int(settings, "left", left);
		obs_data_set_int(settings, "top", top);
		obs_data_set_int(settings, "right", right);
		obs_data_set_int(settings, "bottom", bottom);
		obs_data_set_int(settings, "radius", radius);
		obs_data_set_bool(settings, "bypass", false);

		obs_source_t *new_filter = obs_source_create_private("better_crop_filter", "Better Crop Filter", settings);
		obs_source_filter_add(source, new_filter);
		
		obs_source_release(new_filter);
		obs_data_release(settings);
	} else {
		obs_data_t *settings = obs_source_get_settings(filter);
		obs_data_set_bool(settings, "relative", true);
		obs_data_set_int(settings, "left", left);
		obs_data_set_int(settings, "top", top);
		obs_data_set_int(settings, "right", right);
		obs_data_set_int(settings, "bottom", bottom);
		obs_data_set_int(settings, "radius", radius);
		obs_data_set_bool(settings, "bypass", false);

		obs_source_update(filter, settings);
		obs_data_release(settings);
		obs_source_release(filter);
	}
}

static void SetCornerRadius(obs_source_t *source, int radius)
{
	obs_source_t *filter = GetBetterCropFilter(source);
	if (filter) {
		obs_data_t *settings = obs_source_get_settings(filter);
		obs_data_set_int(settings, "radius", radius);
		obs_source_update(filter, settings);
		obs_data_release(settings);
		obs_source_release(filter);
	} else {
		SetCropFilterMargins(source, 0, 0, 0, 0, radius);
	}
}

static int GetCornerRadius(obs_source_t *source)
{
	obs_source_t *filter = GetBetterCropFilter(source);
	if (filter) {
		obs_data_t *settings = obs_source_get_settings(filter);
		int r = (int)obs_data_get_int(settings, "radius");
		obs_data_release(settings);
		obs_source_release(filter);
		return r;
	}
	return 0;
}

BetterToolbarPopover::BetterToolbarPopover(QWidget *parent) : QFrame(parent)
{
	setWindowFlags(Qt::Popup | Qt::FramelessWindowHint);
	setAttribute(Qt::WA_TranslucentBackground, true);
	setAttribute(Qt::WA_DeleteOnClose, true);
	setWindowOpacity(0.0);

	setStyleSheet(
		"BetterToolbarPopover {"
		"  background: transparent;"
		"  border: none;"
		"}"
		"QPushButton {"
		"  background-color: rgba(35, 35, 40, 220);"
		"  color: #E2E8F0;"
		"  border: 1px solid rgba(70, 70, 85, 120);"
		"  border-radius: 6px;"
		"  font-family: 'Segoe UI', 'Inter', sans-serif;"
		"  font-size: 11px;"
		"  padding: 6px 12px;"
		"}"
		"QPushButton:hover {"
		"  background-color: rgba(59, 130, 246, 210);"
		"  color: white;"
		"  border-color: rgba(96, 165, 250, 235);"
		"}"
		"QPushButton:pressed {"
		"  background-color: rgba(37, 99, 235, 245);"
		"}"
		"QPushButton:disabled {"
		"  background-color: rgba(20, 20, 22, 100);"
		"  color: rgba(148, 163, 184, 100);"
		"  border-color: rgba(50, 50, 60, 50);"
		"}"
		"QLabel {"
		"  color: #94A3B8;"
		"  font-family: 'Segoe UI', 'Inter', sans-serif;"
		"  font-size: 11px;"
		"}"
		"QSlider::groove:horizontal {"
		"  border: 1px solid #475569;"
		"  height: 4px;"
		"  background: #334155;"
		"  border-radius: 2px;"
		"}"
		"QSlider::handle:horizontal {"
		"  background: #3b82f6;"
		"  border: 1px solid #60a5fa;"
		"  width: 14px;"
		"  margin-top: -5px;"
		"  margin-bottom: -5px;"
		"  border-radius: 7px;"
		"}"
	);

	QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect(this);
	shadow->setBlurRadius(16);
	shadow->setXOffset(0);
	shadow->setYOffset(4);
	shadow->setColor(QColor(0, 0, 0, 180));
	setGraphicsEffect(shadow);

	fadeAnim = new QPropertyAnimation(this, "windowOpacity", this);
	fadeAnim->setDuration(150);
	fadeAnim->setEasingCurve(QEasingCurve::OutQuad);

	slideAnim = new QPropertyAnimation(this, "pos", this);
	slideAnim->setDuration(150);
	slideAnim->setEasingCurve(QEasingCurve::OutCubic);
}

void BetterToolbarPopover::AnimateShow(QPoint targetPos)
{
	move(targetPos.x(), targetPos.y() - 6);
	show();

	fadeAnim->stop();
	fadeAnim->setStartValue(0.0);
	fadeAnim->setEndValue(0.98);
	fadeAnim->start();

	slideAnim->stop();
	slideAnim->setStartValue(pos());
	slideAnim->setEndValue(targetPos);
	slideAnim->start();
}

void BetterToolbarPopover::leaveEvent(QEvent *event)
{
	QFrame::leaveEvent(event);
}

bool BetterToolbarPopover::event(QEvent *event)
{
	return QFrame::event(event);
}

void BetterToolbarPopover::paintEvent(QPaintEvent *event)
{
	Q_UNUSED(event);
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing, true);

	QColor bgColor(20, 20, 25, 235);
	painter.setBrush(bgColor);
	painter.setPen(Qt::NoPen);

	// Carat triangle pointing UP at the top-center
	QPainterPath caratPath;
	caratPath.moveTo(width() / 2, 0);
	caratPath.lineTo(width() / 2 - 8, 8);
	caratPath.lineTo(width() / 2 + 8, 8);
	caratPath.closeSubpath();
	painter.drawPath(caratPath);

	// Main body below the carat
	QRectF bodyRect(0, 8, width(), height() - 8);
	painter.drawRoundedRect(bodyRect, 12.0, 12.0);
}

// BetterTooltip Implementation
// -----------------------------------------------------------------------------

BetterTooltip::BetterTooltip(const QString &text, QWidget *parent) : QLabel(text, parent)
{
	setWindowFlags(Qt::ToolTip | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
	setAttribute(Qt::WA_TranslucentBackground);
	setAttribute(Qt::WA_ShowWithoutActivating);

	opacityEffect = new QGraphicsOpacityEffect(this);
	setGraphicsEffect(opacityEffect);
	opacityEffect->setOpacity(0.0);

	setStyleSheet(
		"background-color: rgba(15, 15, 18, 240);"
		"border: none;"
		"color: #E2E8F0;"
		"border-radius: 6px;"
		"padding: 5px 10px;"
		"font-family: 'Segoe UI', 'Inter', sans-serif;"
		"font-size: 10px;"
		"font-weight: 600;"
	);

	adjustSize();

	fadeAnim = new QPropertyAnimation(this, "opacity", this);
	fadeAnim->setDuration(120);

	connect(fadeAnim, &QPropertyAnimation::finished, this, [this]() {
		if (opacityEffect->opacity() == 0.0) {
			hide();
		}
	});

	slideAnim = new QPropertyAnimation(this, "pos", this);
	slideAnim->setDuration(180);
	slideAnim->setEasingCurve(QEasingCurve::OutCubic);
}

qreal BetterTooltip::opacity() const
{
	return opacityEffect->opacity();
}

void BetterTooltip::setOpacity(qreal value)
{
	opacityEffect->setOpacity(value);
}

void BetterTooltip::FadeIn()
{
	fadeAnim->stop();
	fadeAnim->setStartValue(opacityEffect->opacity());
	fadeAnim->setEndValue(1.0);
	fadeAnim->start();
	show();
}

void BetterTooltip::FadeOut()
{
	fadeAnim->stop();
	fadeAnim->setStartValue(opacityEffect->opacity());
	fadeAnim->setEndValue(0.0);
	fadeAnim->start();
}

void BetterTooltip::SlideTo(QPoint targetPos)
{
	if (!isVisible() || opacityEffect->opacity() == 0.0) {
		move(targetPos);
		fadeAnim->stop();
		fadeAnim->setStartValue(opacityEffect->opacity());
		fadeAnim->setEndValue(1.0);
		fadeAnim->start();
		show();
	} else {
		slideAnim->stop();
		slideAnim->setStartValue(pos());
		slideAnim->setEndValue(targetPos);
		slideAnim->start();
	}
}

// HoverHighlight Implementation
// -----------------------------------------------------------------------------

HoverHighlight::HoverHighlight(QWidget *parent) : QWidget(parent)
{
	setAttribute(Qt::WA_StyledBackground, true);
	setStyleSheet(
		"background-color: rgba(255, 255, 255, 0.08);"
		"border-radius: 21px;"
		"border: none;"
	);
	setFixedHeight(42);

	opacityEffect = new QGraphicsOpacityEffect(this);
	setGraphicsEffect(opacityEffect);
	opacityEffect->setOpacity(0.0);

	fadeAnim = new QPropertyAnimation(this, "opacity", this);
	fadeAnim->setDuration(120);
	hide();
}

qreal HoverHighlight::opacity() const
{
	return opacityEffect->opacity();
}

void HoverHighlight::setOpacity(qreal value)
{
	opacityEffect->setOpacity(value);
}

void HoverHighlight::FadeIn()
{
	fadeAnim->stop();
	fadeAnim->setStartValue(opacityEffect->opacity());
	fadeAnim->setEndValue(1.0);
	fadeAnim->start();
	show();
}

void HoverHighlight::FadeOut()
{
	fadeAnim->stop();
	fadeAnim->setStartValue(opacityEffect->opacity());
	fadeAnim->setEndValue(0.0);
	connect(fadeAnim, &QPropertyAnimation::finished, this, [this]() {
		if (opacityEffect->opacity() == 0.0) {
			hide();
		}
	});
	fadeAnim->start();
}

ToolbarButton::ToolbarButton(const QIcon &icon, const QString &text, QWidget *parent)
	: QPushButton(parent), labelText(text)
{
	setIcon(icon);
	setIconSize(QSize(16, 16));
	setFixedWidth(42);
	setFixedHeight(42);
	setMouseTracking(true);
	setCursor(Qt::PointingHandCursor);

	scaleAnim = new QPropertyAnimation(this, "iconSizeVal", this);
	scaleAnim->setDuration(240);
	scaleAnim->setEasingCurve(QEasingCurve::OutQuad);

	widthAnim = new QPropertyAnimation(this, "buttonWidth", this);
	widthAnim->setDuration(240);
	widthAnim->setEasingCurve(QEasingCurve::OutQuad);

	opacityAnim = new QPropertyAnimation(this, "textOpacity", this);
	opacityAnim->setDuration(240);
	opacityAnim->setEasingCurve(QEasingCurve::OutQuad);

	OBSBetterSourceToolbar *toolbar = qobject_cast<OBSBetterSourceToolbar*>(parent);
	if (toolbar) {
		connect(widthAnim, &QPropertyAnimation::valueChanged, toolbar, &OBSBetterSourceToolbar::OnButtonSizeChanged);
	}

	setStyleSheet(
		"ToolbarButton {"
		"  background-color: transparent;"
		"  border: none;"
		"  border-radius: 21px;"
		"}"
	);
}

int ToolbarButton::GetExpandedWidth() const
{
	if (labelText.isEmpty()) {
		return 42;
	}
	QFont f = font();
	f.setPixelSize(12);
	f.setWeight(QFont::DemiBold);
	QFontMetrics fm(f);
	int textW = fm.horizontalAdvance(labelText);
	return 38 + textW + 12;
}

void ToolbarButton::SetLabelText(const QString &text)
{
	labelText = text;
}

void ToolbarButton::enterEvent(QEnterEvent *event)
{
	QPushButton::enterEvent(event);
	if (isHovered) return;
	isHovered = true;

	scaleAnim->stop();
	scaleAnim->setStartValue(iconSizeVal());
	scaleAnim->setEndValue(19);
	scaleAnim->start();

	if (!labelText.isEmpty()) {
		widthAnim->stop();
		widthAnim->setStartValue(width());
		widthAnim->setEndValue(GetExpandedWidth());
		widthAnim->start();

		opacityAnim->stop();
		opacityAnim->setStartValue(textOpacityVal);
		opacityAnim->setEndValue(1.0);
		opacityAnim->start();
	}

	emit hoverEntered(this);
}

void ToolbarButton::leaveEvent(QEvent *event)
{
	QPushButton::leaveEvent(event);
	if (!isHovered) return;

	// Keep button expanded if its popover is active
	bool isActive = false;
	OBSBetterSourceToolbar *toolbar = qobject_cast<OBSBetterSourceToolbar*>(parentWidget());
	if (toolbar) {
		isActive = (this == toolbar->activeAnchor);
	}
	if (isActive) return;

	isHovered = false;

	scaleAnim->stop();
	scaleAnim->setStartValue(iconSizeVal());
	scaleAnim->setEndValue(16);
	scaleAnim->start();

	if (!labelText.isEmpty()) {
		widthAnim->stop();
		widthAnim->setStartValue(width());
		widthAnim->setEndValue(42);
		widthAnim->start();

		opacityAnim->stop();
		opacityAnim->setStartValue(textOpacityVal);
		opacityAnim->setEndValue(0.0);
		opacityAnim->start();
	}

	emit hoverLeft(this);
}

void ToolbarButton::paintEvent(QPaintEvent *event)
{
	Q_UNUSED(event);
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing, true);
	painter.setRenderHint(QPainter::TextAntialiasing, true);

	bool isActive = false;
	OBSBetterSourceToolbar *toolbar = qobject_cast<OBSBetterSourceToolbar*>(parentWidget());
	if (toolbar) {
		isActive = (this == toolbar->activeAnchor);
	}
	
	if (isActive) {
		painter.setBrush(QColor(255, 255, 255, 12));
		painter.setPen(Qt::NoPen);
		painter.drawRoundedRect(rect(), height() / 2.0, height() / 2.0);
	}

	int h = height();
	int isz = iconSizeVal();
	QPixmap pix = icon().pixmap(isz, isz);

	// Draw icon at stable left-centered position
	int iconX = (42 - isz) / 2;
	painter.drawPixmap(iconX, (h - isz) / 2, pix);

	// Draw text at stable offset to the right with current opacity
	if (textOpacityVal > 0.0 && !labelText.isEmpty()) {
		QFont f = font();
		f.setPixelSize(12);
		f.setWeight(QFont::DemiBold);
		painter.setFont(f);

		QFontMetrics fm(f);
		int textX = 38;
		int textY = (h - fm.height()) / 2 + fm.ascent();

		painter.setPen(QColor(226, 232, 240, int(255 * textOpacityVal)));
		painter.drawText(textX, textY, labelText);
	}
}

void OBSBetterSourceToolbar::setTransitionProgress(qreal val)
{
	transitionProgressVal = val;
	UpdateHighlightGeometry();
}

void OBSBetterSourceToolbar::UpdateHighlightGeometry()
{
	if (!hoverHighlight || !hoveredButton) return;

	if (transitionProgressVal >= 1.0) {
		hoverHighlight->setGeometry(hoveredButton->geometry());
	} else {
		QRect geomA = transitionStartRect;
		if (geomA.isEmpty()) {
			int startX = hoveredButton->x() + (hoveredButton->width() - 42) / 2;
			geomA = QRect(startX, hoveredButton->y(), 42, hoveredButton->height());
		}
		QRect geomB = hoveredButton->geometry();

		qreal t = transitionProgressVal;
		int x = int((1.0 - t) * geomA.x() + t * geomB.x());
		int y = int((1.0 - t) * geomA.y() + t * geomB.y());
		int w = int((1.0 - t) * geomA.width() + t * geomB.width());
		int h = int((1.0 - t) * geomA.height() + t * geomB.height());

		hoverHighlight->setGeometry(x, y, w, h);
	}
}

OBSBetterSourceToolbar::OBSBetterSourceToolbar(QWidget *parent) : QWidget(parent)
{
	setAttribute(Qt::WA_StyledBackground, true);
	setFixedHeight(50);

	setStyleSheet(
		"OBSBetterSourceToolbar {"
		"  background: transparent;"
		"  border: none;"
		"}"
	);

	hoverHighlight = new HoverHighlight(this);
	hoverHighlight->lower();

	transitionAnim = new QPropertyAnimation(this, "transitionProgress", this);
	transitionAnim->setDuration(240);
	transitionAnim->setEasingCurve(QEasingCurve::OutQuad);

	QHBoxLayout *barLayout = new QHBoxLayout(this);
	barLayout->setContentsMargins(6, 4, 6, 4);
	barLayout->setSpacing(2);
	barLayout->setAlignment(Qt::AlignVCenter);

	cropBtn = new ToolbarButton(QIcon(":/res/images/crop_white.svg"), "Crop  ▾", this);
	transformBtn = new ToolbarButton(QIcon(":/res/images/transform_white.svg"), "Transform  ▾", this);
	visibilityBtn = new ToolbarButton(QIcon(":/res/images/visible_white.svg"), "Hide", this);
	propertiesBtn = new ToolbarButton(QIcon(":/res/images/cogs_white.svg"), "Properties", this);
	filtersBtn = new ToolbarButton(QIcon(":/res/images/filter_white.svg"), "Filters", this);
	roundedBtn = new ToolbarButton(QIcon(":/res/images/rounded_corners_white.svg"), "Rounded Corners  ▾", this);
	moreBtn = new ToolbarButton(QIcon(":/res/images/dots_vert_white.svg"), "", this);

	barLayout->addWidget(cropBtn);
	barLayout->addWidget(transformBtn);
	barLayout->addWidget(visibilityBtn);
	barLayout->addWidget(propertiesBtn);
	barLayout->addWidget(filtersBtn);
	barLayout->addWidget(roundedBtn);
	barLayout->addWidget(moreBtn);

	connect(cropBtn, &QPushButton::clicked, this, &OBSBetterSourceToolbar::OnCropClicked);
	connect(transformBtn, &QPushButton::clicked, this, &OBSBetterSourceToolbar::OnTransformClicked);
	connect(visibilityBtn, &QPushButton::clicked, this, &OBSBetterSourceToolbar::OnVisibilityClicked);
	connect(propertiesBtn, &QPushButton::clicked, this, &OBSBetterSourceToolbar::OnPropertiesClicked);
	connect(filtersBtn, &QPushButton::clicked, this, &OBSBetterSourceToolbar::OnFiltersClicked);
	connect(roundedBtn, &QPushButton::clicked, this, &OBSBetterSourceToolbar::OnRoundedClicked);
	connect(moreBtn, &QPushButton::clicked, this, &OBSBetterSourceToolbar::OnMoreClicked);

	for (auto btn : {cropBtn, transformBtn, visibilityBtn, propertiesBtn, filtersBtn, roundedBtn, moreBtn}) {
		connect(btn, &ToolbarButton::hoverEntered, this, &OBSBetterSourceToolbar::OnButtonHoverEntered);
		connect(btn, &ToolbarButton::hoverLeft, this, &OBSBetterSourceToolbar::OnButtonHoverLeft);
	}

	updateTimer = new QTimer(this);
	connect(updateTimer, &QTimer::timeout, this, &OBSBetterSourceToolbar::UpdateState);
	updateTimer->start(100);

	adjustSize();
	hide();
}

OBSBetterSourceToolbar::~OBSBetterSourceToolbar()
{
	CloseActivePopover();
}

void OBSBetterSourceToolbar::paintEvent(QPaintEvent *event)
{
	Q_UNUSED(event);
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing, true);

	painter.setBrush(QColor(18, 18, 20, 240));
	painter.setPen(Qt::NoPen);

	QRectF drawRect = QRectF(rect()).adjusted(1.0, 1.0, -1.0, -1.0);
	painter.drawRoundedRect(drawRect, 24.0, 24.0);
}

void OBSBetterSourceToolbar::resizeEvent(QResizeEvent *event)
{
	QWidget::resizeEvent(event);
	QPainterPath path;
	path.addRoundedRect(rect(), 25, 25);
	setMask(QRegion(path.toFillPolygon().toPolygon()));

	// Force parent preview position update on resize
	OBSBasicPreview *preview = qobject_cast<OBSBasicPreview*>(parentWidget());
	if (preview) {
		preview->UpdateToolbarPosition();
	}
}

void OBSBetterSourceToolbar::moveEvent(QMoveEvent *event)
{
	QWidget::moveEvent(event);
	if (tooltip && tooltip->isVisible() && lastHoveredButton) {
		QPoint btnBottomCenter = lastHoveredButton->mapToGlobal(QPoint(lastHoveredButton->width() / 2, lastHoveredButton->height() + 8));
		int targetX = btnBottomCenter.x() - tooltip->width() / 2;
		int targetY = btnBottomCenter.y();
		tooltip->move(targetX, targetY);
	}
}

void OBSBetterSourceToolbar::ShowPopover(QPushButton *anchor, QWidget *content)
{
	bool clickSame = (activeAnchor == anchor);
	CloseActivePopover();

	if (clickSame) {
		delete content;
		return;
	}

	BetterToolbarPopover *popover = qobject_cast<BetterToolbarPopover*>(content);
	if (!popover) return;

	// Set pointing hand cursor on all child buttons and action rows in the popover
	for (auto child : popover->findChildren<QWidget*>()) {
		if (qobject_cast<QAbstractButton*>(child) || qobject_cast<BetterActionRow*>(child)) {
			child->setCursor(Qt::PointingHandCursor);
		}
	}

	activePopover = popover;
	activeAnchor = anchor;

	QPoint anchor_pos = anchor->mapToGlobal(QPoint(0, anchor->height()));
	int x = anchor_pos.x() - (popover->sizeHint().width() - anchor->width()) / 2;
	int y = anchor_pos.y() + 2;

	popover->AnimateShow(QPoint(x, y));

	if (anchor == cropBtn) cropBtn->SetLabelText("Crop  ⌃");
	else if (anchor == transformBtn) transformBtn->SetLabelText("Transform  ⌃");
	else if (anchor == roundedBtn) roundedBtn->SetLabelText("Rounded Corners  ⌃");
}

void OBSBetterSourceToolbar::CloseActivePopover()
{
	ToolbarButton *oldAnchor = qobject_cast<ToolbarButton*>(activeAnchor);

	if (activePopover) {
		activePopover->close();
		activePopover = nullptr;
	}
	activeAnchor = nullptr;
	cropBtn->SetLabelText("Crop  ▾");
	transformBtn->SetLabelText("Transform  ▾");
	roundedBtn->SetLabelText("Rounded Corners  ▾");

	if (oldAnchor) {
		if (!oldAnchor->underMouse()) {
			oldAnchor->isHovered = false;
			oldAnchor->scaleAnim->stop();
			oldAnchor->scaleAnim->setStartValue(oldAnchor->iconSizeVal());
			oldAnchor->scaleAnim->setEndValue(16);
			oldAnchor->scaleAnim->start();

			if (!oldAnchor->labelText.isEmpty()) {
				oldAnchor->widthAnim->stop();
				oldAnchor->widthAnim->setStartValue(oldAnchor->width());
				oldAnchor->widthAnim->setEndValue(42);
				oldAnchor->widthAnim->start();

				oldAnchor->opacityAnim->stop();
				oldAnchor->opacityAnim->setStartValue(oldAnchor->textOpacityVal);
				oldAnchor->opacityAnim->setEndValue(0.0);
				oldAnchor->opacityAnim->start();
			}
		}
	}

	bool anyHovered = false;
	ToolbarButton *currentHovered = nullptr;
	for (auto btn : {cropBtn, transformBtn, visibilityBtn, propertiesBtn, filtersBtn, roundedBtn, moreBtn}) {
		if (btn && btn->underMouse()) {
			anyHovered = true;
			currentHovered = btn;
			break;
		}
	}

	if (!anyHovered) {
		hoveredButton = nullptr;
		prevHoveredButton = nullptr;
		if (hoverHighlight) {
			hoverHighlight->FadeOut();
			transitionAnim->stop();
			
			QPropertyAnimation *shrinkAnim = new QPropertyAnimation(hoverHighlight, "geometry", this);
			shrinkAnim->setDuration(240);
			shrinkAnim->setEasingCurve(QEasingCurve::OutQuad);
			shrinkAnim->setStartValue(hoverHighlight->geometry());
			
			if (oldAnchor) {
				int targetX = oldAnchor->x() + (oldAnchor->width() - 42) / 2;
				QRect endGeom(targetX, oldAnchor->y(), 42, oldAnchor->height());
				shrinkAnim->setEndValue(endGeom);
			} else {
				shrinkAnim->setEndValue(hoverHighlight->geometry());
			}
			
			connect(shrinkAnim, &QPropertyAnimation::finished, shrinkAnim, &QObject::deleteLater);
			shrinkAnim->start();
		}
	} else if (currentHovered && currentHovered != oldAnchor) {
		OnButtonHoverEntered(currentHovered);
	}
}

void OBSBetterSourceToolbar::OnButtonHoverEntered(ToolbarButton *button)
{
	if (hoveredButton == button) return;

	prevHoveredButton = hoveredButton;
	hoveredButton = button;

	if (hoverHighlight) {
		if (!hoverHighlight->isVisible() || hoverHighlight->opacity() == 0.0) {
			int startX = button->x() + (button->width() - 42) / 2;
			transitionStartRect = QRect(startX, button->y(), 42, button->height());
			hoverHighlight->setGeometry(transitionStartRect);
			hoverHighlight->FadeIn();

			transitionAnim->stop();
			transitionAnim->setStartValue(0.0);
			transitionAnim->setEndValue(1.0);
			transitionAnim->start();
		} else {
			transitionStartRect = hoverHighlight->geometry();
			transitionAnim->stop();
			transitionAnim->setStartValue(0.0);
			transitionAnim->setEndValue(1.0);
			transitionAnim->start();
		}
	}
}

void OBSBetterSourceToolbar::OnButtonHoverLeft(ToolbarButton *button)
{
	QTimer::singleShot(50, this, [this, button]() {
		bool anyHovered = false;
		for (auto btn : {cropBtn, transformBtn, visibilityBtn, propertiesBtn, filtersBtn, roundedBtn, moreBtn}) {
			if (btn && btn->underMouse()) {
				anyHovered = true;
				break;
			}
		}
		if (!anyHovered) {
			if (activeAnchor) {
				// Lock highlight on active popover anchor instead of fading out
				hoveredButton = qobject_cast<ToolbarButton*>(activeAnchor);
				prevHoveredButton = button;

				if (hoverHighlight && hoveredButton) {
					transitionStartRect = hoverHighlight->geometry();
					transitionAnim->stop();
					transitionAnim->setStartValue(0.0);
					transitionAnim->setEndValue(1.0);
					transitionAnim->start();
				}
			} else {
				hoveredButton = nullptr;
				prevHoveredButton = nullptr;
				if (hoverHighlight) {
					hoverHighlight->FadeOut();
					
					transitionAnim->stop();
					
					QPropertyAnimation *shrinkAnim = new QPropertyAnimation(hoverHighlight, "geometry", this);
					shrinkAnim->setDuration(240);
					shrinkAnim->setEasingCurve(QEasingCurve::OutQuad);
					shrinkAnim->setStartValue(hoverHighlight->geometry());
					
					int targetX = button->x() + (button->width() - 42) / 2;
					QRect endGeom(targetX, button->y(), 42, button->height());
					shrinkAnim->setEndValue(endGeom);
					
					connect(shrinkAnim, &QPropertyAnimation::finished, shrinkAnim, &QObject::deleteLater);
					shrinkAnim->start();
				}
			}
		}
	});
}

void OBSBetterSourceToolbar::OnButtonSizeChanged()
{
	adjustSize();
	UpdateHighlightGeometry();
}

void OBSBetterSourceToolbar::UpdateState()
{
	obs_sceneitem_t *item = GetSelectedSceneItem();
	obs_source_t *source = item ? obs_sceneitem_get_source(item) : nullptr;

	if (source) {
		uint32_t flags = obs_source_get_output_flags(source);
		bool hasVideo = (flags & OBS_SOURCE_VIDEO) != 0;

		if (hasVideo) {
			bool vis = obs_sceneitem_visible(item);
			visibilityBtn->SetLabelText(vis ? "Hide" : "Show");
			visibilityBtn->setIcon(QIcon(vis ? ":/res/images/visible_white.svg" : ":/res/images/invisible_white.svg"));

			adjustSize();
			show();

			OBSBasicPreview *preview = qobject_cast<OBSBasicPreview*>(parentWidget());
			if (preview) {
				preview->UpdateToolbarPosition();
			}
			return;
		}
	}

	CloseActivePopover();
	hide();
}

void OBSBetterSourceToolbar::OnCropClicked()
{
	QPushButton *anchor = cropBtn;
	BetterToolbarPopover *popover = new BetterToolbarPopover(this);
	
	QVBoxLayout *vbox = new QVBoxLayout(popover);
	vbox->setContentsMargins(12, 20, 12, 12);
	vbox->setSpacing(8);

	QLabel *cropLabel = new QLabel("Crop", popover);
	cropLabel->setStyleSheet("color: #94A3B8; font-family: 'Segoe UI', 'Inter', sans-serif; font-size: 11px; font-weight: 500; margin-bottom: 2px; background: transparent;");
	vbox->addWidget(cropLabel);

	BetterActionRow *editRow = new BetterActionRow(QIcon(":/res/images/crop_white.svg"), "Edit Crop", "Adjust the crop area", popover);
	BetterActionRow *hideRow = new BetterActionRow(QIcon(":/res/images/invisible_white.svg"), "Hide Crop", "Hide the crop overlay", popover);
	BetterActionRow *resetRow = new BetterActionRow(QIcon(":/res/images/reset_white.svg"), "Reset Crop", "Reset to default", popover);

	vbox->addWidget(editRow);
	vbox->addWidget(hideRow);
	vbox->addWidget(resetRow);

	QLabel *presetsLabel = new QLabel("Presets", popover);
	presetsLabel->setStyleSheet("color: #94A3B8; font-family: 'Segoe UI', 'Inter', sans-serif; font-size: 11px; font-weight: 500; margin-top: 8px; margin-bottom: 2px; background: transparent;");
	vbox->addWidget(presetsLabel);

	QGridLayout *grid = new QGridLayout();
	grid->setContentsMargins(0, 0, 0, 0);
	grid->setSpacing(8);

	auto drawPresetIcon = [](int w, int h) -> QIcon {
		QPixmap pix(16, 16);
		pix.fill(Qt::transparent);
		QPainter painter(&pix);
		painter.setRenderHint(QPainter::Antialiasing, true);
		painter.setPen(QPen(QColor(148, 163, 184), 1.5));
		painter.setBrush(Qt::NoBrush);
		int rx = (16 - w) / 2;
		int ry = (16 - h) / 2;
		painter.drawRect(rx, ry, w, h);
		return QIcon(pix);
	};

	QIcon icon1_1 = drawPresetIcon(10, 10);
	QIcon icon16_9 = drawPresetIcon(14, 8);
	QIcon icon4_3 = drawPresetIcon(12, 9);
	QIcon icon9_16 = drawPresetIcon(8, 14);

	struct Preset {
		QString name;
		float ratio;
		QIcon icon;
	};
	QList<Preset> presets = {
		{"1:1 Square", 1.0f, icon1_1},
		{"16:9 Wide", 16.0f / 9.0f, icon16_9},
		{"4:3 Standard", 4.0f / 3.0f, icon4_3},
		{"9:16 Portrait", 9.0f / 16.0f, icon9_16}
	};

	obs_source_t *source = GetSelectedSource();
	if (!source) {
		delete popover;
		return;
	}

	uint32_t src_w = obs_source_get_base_width(source);
	uint32_t src_h = obs_source_get_base_height(source);
	if (src_w == 0 || src_h == 0) {
		src_w = obs_source_get_width(source);
		src_h = obs_source_get_height(source);
	}
	if (src_w == 0) src_w = 1920;
	if (src_h == 0) src_h = 1080;

	int row = 0;
	int col = 0;
	for (const auto &preset : presets) {
		QPushButton *btn = new QPushButton(preset.name, popover);
		btn->setIcon(preset.icon);
		btn->setIconSize(QSize(16, 16));
		
		btn->setStyleSheet(
			"QPushButton {"
			"  background-color: rgba(255, 255, 255, 0.02);"
			"  border: 1px solid rgba(255, 255, 255, 0.05);"
			"  border-radius: 8px;"
			"  color: #E2E8F0;"
			"  font-family: 'Segoe UI', 'Inter', sans-serif;"
			"  font-size: 10px;"
			"  font-weight: 500;"
			"  padding: 8px 10px;"
			"  text-align: left;"
			"}"
			"QPushButton:hover {"
			"  background-color: rgba(255, 255, 255, 0.06);"
			"  border-color: rgba(255, 255, 255, 0.12);"
			"  color: white;"
			"}"
			"QPushButton:pressed {"
			"  background-color: rgba(255, 255, 255, 0.08);"
			"}"
		);

		grid->addWidget(btn, row, col);
		
		float ratio = preset.ratio;
		connect(btn, &QPushButton::clicked, this, [this, source, src_w, src_h, ratio]() {
			int target_w = src_w;
			int target_h = src_h;
			if (float(src_w) / float(src_h) > ratio) {
				target_w = int(float(src_h) * ratio);
			} else {
				target_h = int(float(src_w) / ratio);
			}
			int left = (src_w - target_w) / 2;
			int top = (src_h - target_h) / 2;
			SetCropFilterMargins(source, left, top, left, top, GetCornerRadius(source));
			CloseActivePopover();
		});

		col++;
		if (col > 1) {
			col = 0;
			row++;
		}
	}
	vbox->addLayout(grid);

	connect(editRow, &BetterActionRow::clicked, this, [this, source]() {
		CloseActivePopover();
		OBSBasic *main = OBSBasic::Get();
		OBSBetterCropDialog dlg(source, main);
		dlg.exec();
	});

	connect(hideRow, &BetterActionRow::clicked, this, [this, source]() {
		obs_source_t *filter = GetBetterCropFilter(source);
		if (filter) {
			obs_data_t *settings = obs_source_get_settings(filter);
			obs_data_set_bool(settings, "bypass", true);
			obs_source_update(filter, settings);
			obs_data_release(settings);
			obs_source_release(filter);
		}
		CloseActivePopover();
	});

	connect(resetRow, &BetterActionRow::clicked, this, [this, source]() {
		obs_source_t *filter = GetBetterCropFilter(source);
		if (filter) {
			obs_source_filter_remove(source, filter);
			obs_source_release(filter);
		}
		CloseActivePopover();
	});

	ShowPopover(anchor, popover);
}

void OBSBetterSourceToolbar::OnTransformClicked()
{
	QPushButton *anchor = transformBtn;
	BetterToolbarPopover *popover = new BetterToolbarPopover(this);
	
	QVBoxLayout *vbox = new QVBoxLayout(popover);
	vbox->setContentsMargins(12, 20, 12, 12);
	vbox->setSpacing(8);

	QPushButton *editBtn = new QPushButton("Edit Transform", popover);
	editBtn->setIcon(QIcon(":/res/images/transform_white.svg"));
	editBtn->setIconSize(QSize(13, 13));

	QPushButton *resetBtn = new QPushButton("Reset Transform", popover);
	resetBtn->setIcon(QIcon(":/res/images/reset_white.svg"));
	resetBtn->setIconSize(QSize(13, 13));

	QPushButton *fitBtn = new QPushButton("Fit to Screen", popover);
	fitBtn->setIcon(QIcon(":/res/images/fit_white.svg"));
	fitBtn->setIconSize(QSize(13, 13));

	QPushButton *stretchBtn = new QPushButton("Stretch to Screen", popover);
	stretchBtn->setIcon(QIcon(":/res/images/stretch_white.svg"));
	stretchBtn->setIconSize(QSize(13, 13));

	vbox->addWidget(editBtn);
	vbox->addWidget(resetBtn);
	vbox->addWidget(fitBtn);
	vbox->addWidget(stretchBtn);

	QLabel *centerLabel = new QLabel("Center Alignment:", popover);
	centerLabel->setStyleSheet("margin-top: 4px; margin-bottom: 2px; font-weight: bold;");
	vbox->addWidget(centerLabel);

	// Modern background bounding box for Center Align
	QFrame *centerBox = new QFrame(popover);
	centerBox->setObjectName("suboptionsBox");
	centerBox->setStyleSheet("QFrame#suboptionsBox { background-color: rgba(26, 26, 28, 220); border: 1px solid rgba(255, 255, 255, 0.05); border-radius: 8px; padding: 6px; }");
	QHBoxLayout *centerLayout = new QHBoxLayout(centerBox);
	centerLayout->setContentsMargins(4, 4, 4, 4);
	centerLayout->setSpacing(6);

	QPushButton *centerVBtn = new QPushButton("Vertical", centerBox);
	QPushButton *centerHBtn = new QPushButton("Horizontal", centerBox);
	centerLayout->addWidget(centerVBtn);
	centerLayout->addWidget(centerHBtn);
	vbox->addWidget(centerBox);

	QLabel *rotateLabel = new QLabel("Rotation:", popover);
	rotateLabel->setStyleSheet("margin-top: 4px; margin-bottom: 2px; font-weight: bold;");
	vbox->addWidget(rotateLabel);

	// Modern background bounding box for Rotation
	QFrame *rotBox = new QFrame(popover);
	rotBox->setObjectName("suboptionsBox");
	rotBox->setStyleSheet("QFrame#suboptionsBox { background-color: rgba(26, 26, 28, 220); border: 1px solid rgba(255, 255, 255, 0.05); border-radius: 8px; padding: 6px; }");
	QHBoxLayout *rotLayout = new QHBoxLayout(rotBox);
	rotLayout->setContentsMargins(4, 4, 4, 4);
	rotLayout->setSpacing(6);

	QPushButton *rotCWBtn = new QPushButton("90\xc2\xb0 CW", rotBox);
	QPushButton *rotCCWBtn = new QPushButton("90\xc2\xb0 CCW", rotBox);
	QPushButton *rot180Btn = new QPushButton("180\xc2\xb0", rotBox);
	rotLayout->addWidget(rotCWBtn);
	rotLayout->addWidget(rotCCWBtn);
	rotLayout->addWidget(rot180Btn);
	vbox->addWidget(rotBox);

	OBSBasic *main = OBSBasic::Get();
	obs_sceneitem_t *item = GetSelectedSceneItem();

	connect(editBtn, &QPushButton::clicked, this, [this, main, item]() {
		CloseActivePopover();
		if (item) main->CreateEditTransformWindow(item);
	});
	connect(resetBtn, &QPushButton::clicked, this, [this, main]() {
		CloseActivePopover();
		main->on_actionResetTransform_triggered();
	});
	connect(fitBtn, &QPushButton::clicked, this, [this, main]() {
		CloseActivePopover();
		main->on_actionFitToScreen_triggered();
	});
	connect(stretchBtn, &QPushButton::clicked, this, [this, main]() {
		CloseActivePopover();
		main->on_actionStretchToScreen_triggered();
	});
	connect(centerVBtn, &QPushButton::clicked, this, [this, main]() {
		CloseActivePopover();
		main->on_actionVerticalCenter_triggered();
	});
	connect(centerHBtn, &QPushButton::clicked, this, [this, main]() {
		CloseActivePopover();
		main->on_actionHorizontalCenter_triggered();
	});
	connect(rotCWBtn, &QPushButton::clicked, this, [this, main]() {
		CloseActivePopover();
		main->on_actionRotate90CW_triggered();
	});
	connect(rotCCWBtn, &QPushButton::clicked, this, [this, main]() {
		CloseActivePopover();
		main->on_actionRotate90CCW_triggered();
	});
	connect(rot180Btn, &QPushButton::clicked, this, [this, main]() {
		CloseActivePopover();
		main->on_actionRotate180_triggered();
	});

	ShowPopover(anchor, popover);
}

void OBSBetterSourceToolbar::OnVisibilityClicked()
{
	obs_sceneitem_t *item = GetSelectedSceneItem();
	if (item) {
		bool vis = obs_sceneitem_visible(item);
		obs_sceneitem_set_visible(item, !vis);
	}
}

void OBSBetterSourceToolbar::OnPropertiesClicked()
{
	obs_source_t *source = GetSelectedSource();
	if (source) {
		OBSBasic::Get()->OpenProperties(source);
	}
}

void OBSBetterSourceToolbar::OnFiltersClicked()
{
	obs_source_t *source = GetSelectedSource();
	if (source) {
		OBSBasic::Get()->OpenFilters(source);
	}
}

void OBSBetterSourceToolbar::OnRoundedClicked()
{
	QPushButton *anchor = roundedBtn;
	BetterToolbarPopover *popover = new BetterToolbarPopover(this);
	
	QVBoxLayout *vbox = new QVBoxLayout(popover);
	vbox->setContentsMargins(12, 20, 12, 12);
	vbox->setSpacing(10);

	QHBoxLayout *header = new QHBoxLayout();
	QLabel *iconLabel = new QLabel(popover);
	iconLabel->setPixmap(QIcon(":/res/images/rounded_corners_white.svg").pixmap(14, 14));
	QLabel *label = new QLabel("Edit Corners:", popover);
	label->setStyleSheet("font-weight: bold;");
	header->addWidget(iconLabel);
	header->addWidget(label);
	header->addStretch();
	vbox->addLayout(header);

	// Modern background bounding box for slider/adjustment
	QFrame *sliderBox = new QFrame(popover);
	sliderBox->setObjectName("suboptionsBox");
	sliderBox->setStyleSheet("QFrame#suboptionsBox { background-color: rgba(26, 26, 28, 220); border: 1px solid rgba(255, 255, 255, 0.05); border-radius: 8px; padding: 6px; }");
	QHBoxLayout *slider_box = new QHBoxLayout(sliderBox);
	slider_box->setContentsMargins(4, 4, 4, 4);

	QSlider *slider = new QSlider(Qt::Horizontal, sliderBox);
	slider->setRange(0, 300);
	slider->setFixedWidth(160);

	QSpinBox *spin = new QSpinBox(sliderBox);
	spin->setRange(0, 300);
	spin->setFixedWidth(60);

	slider_box->addWidget(slider);
	slider_box->addWidget(spin);
	vbox->addWidget(sliderBox);

	obs_source_t *source = GetSelectedSource();
	int cur_r = source ? GetCornerRadius(source) : 0;
	slider->setValue(cur_r);
	spin->setValue(cur_r);

	auto updateRadius = [source](int radius) {
		if (source) {
			SetCornerRadius(source, radius);
		}
	};

	connect(slider, &QSlider::valueChanged, spin, &QSpinBox::setValue);
	connect(spin, &QSpinBox::valueChanged, slider, &QSlider::setValue);
	connect(slider, &QSlider::valueChanged, this, updateRadius);

	QLabel *presetsLabel = new QLabel("Presets:", popover);
	presetsLabel->setStyleSheet("font-weight: bold; margin-top: 4px;");
	vbox->addWidget(presetsLabel);

	// Modern background bounding box for presets
	QFrame *presetsBox = new QFrame(popover);
	presetsBox->setObjectName("suboptionsBox");
	presetsBox->setStyleSheet("QFrame#suboptionsBox { background-color: rgba(26, 26, 28, 220); border: 1px solid rgba(255, 255, 255, 0.05); border-radius: 8px; padding: 6px; }");
	QHBoxLayout *presets = new QHBoxLayout(presetsBox);
	presets->setContentsMargins(4, 4, 4, 4);
	presets->setSpacing(6);

	QPushButton *pNone = new QPushButton("None", presetsBox);
	QPushButton *pSmall = new QPushButton("Small", presetsBox);
	QPushButton *pMed = new QPushButton("Medium", presetsBox);
	QPushButton *pLarge = new QPushButton("Large", presetsBox);
	QPushButton *pFull = new QPushButton("Full", presetsBox);

	presets->addWidget(pNone);
	presets->addWidget(pSmall);
	presets->addWidget(pMed);
	presets->addWidget(pLarge);
	presets->addWidget(pFull);
	vbox->addWidget(presetsBox);

	connect(pNone, &QPushButton::clicked, this, [slider]() { slider->setValue(0); });
	connect(pSmall, &QPushButton::clicked, this, [slider]() { slider->setValue(15); });
	connect(pMed, &QPushButton::clicked, this, [slider]() { slider->setValue(30); });
	connect(pLarge, &QPushButton::clicked, this, [slider]() { slider->setValue(60); });
	connect(pFull, &QPushButton::clicked, this, [slider]() { slider->setValue(120); });

	QPushButton *resetBtn = new QPushButton("Reset Corners", popover);
	resetBtn->setIcon(QIcon(":/res/images/reset_white.svg"));
	resetBtn->setIconSize(QSize(13, 13));
	vbox->addWidget(resetBtn);

	connect(resetBtn, &QPushButton::clicked, this, [slider]() { slider->setValue(0); });

	ShowPopover(anchor, popover);
}

void OBSBetterSourceToolbar::OnMoreClicked()
{
	QPushButton *anchor = moreBtn;
	BetterToolbarPopover *popover = new BetterToolbarPopover(this);
	
	QVBoxLayout *vbox = new QVBoxLayout(popover);
	vbox->setContentsMargins(12, 20, 12, 12);
	vbox->setSpacing(8);

	QPushButton *copyFiltersBtn = new QPushButton("Copy Filters", popover);
	copyFiltersBtn->setIcon(QIcon(":/res/images/filter_white.svg"));
	copyFiltersBtn->setIconSize(QSize(13, 13));

	QPushButton *pasteFiltersBtn = new QPushButton("Paste Filters", popover);
	pasteFiltersBtn->setIcon(QIcon(":/res/images/filter_white.svg"));
	pasteFiltersBtn->setIconSize(QSize(13, 13));

	OBSBasic *main = OBSBasic::Get();
	bool hasCopiedFilters = main->copyFiltersSource() != nullptr;
	pasteFiltersBtn->setEnabled(hasCopiedFilters);

	obs_sceneitem_t *item = GetSelectedSceneItem();
	bool isLocked = item ? obs_sceneitem_locked(item) : false;

	QPushButton *lockBtn = new QPushButton(isLocked ? "Unlock Source" : "Lock Source", popover);
	lockBtn->setIcon(QIcon(isLocked ? ":/res/images/unlocked_white.svg" : ":/res/images/locked_white.svg"));
	lockBtn->setIconSize(QSize(13, 13));

	QPushButton *removeBtn = new QPushButton("Remove Source", popover);
	removeBtn->setIcon(QIcon(":/res/images/trash_white.svg"));
	removeBtn->setIconSize(QSize(13, 13));
	removeBtn->setStyleSheet("color: #EF4444; border: 1px solid rgba(239, 68, 68, 80);");

	vbox->addWidget(copyFiltersBtn);
	vbox->addWidget(pasteFiltersBtn);
	vbox->addWidget(lockBtn);
	vbox->addWidget(removeBtn);

	connect(copyFiltersBtn, &QPushButton::clicked, this, [this, main]() {
		CloseActivePopover();
		main->on_actionCopyFilters_triggered();
	});
	connect(pasteFiltersBtn, &QPushButton::clicked, this, [this, main]() {
		CloseActivePopover();
		main->on_actionPasteFilters_triggered();
	});
	connect(lockBtn, &QPushButton::clicked, this, [this, item, isLocked]() {
		CloseActivePopover();
		if (item) {
			obs_sceneitem_set_locked(item, !isLocked);
		}
	});
	connect(removeBtn, &QPushButton::clicked, this, [this, item]() {
		CloseActivePopover();
		if (item) {
			obs_sceneitem_remove(item);
		}
	});

	ShowPopover(anchor, popover);
}


// -----------------------------------------------------------------------------
// BetterCropDisplay Implementation
// -----------------------------------------------------------------------------

BetterCropDisplay::BetterCropDisplay(obs_source_t *src, obs_source_t *filt, QWidget *parent)
	: OBSQTDisplay(parent), source(src), filter(filt)
{
	setMouseTracking(true);
	setFocusPolicy(Qt::StrongFocus);

	src_w = obs_source_get_base_width(source);
	src_h = obs_source_get_base_height(source);
	if (src_w == 0 || src_h == 0) {
		src_w = obs_source_get_width(source);
		src_h = obs_source_get_height(source);
	}
	if (src_w == 0) src_w = 1920;
	if (src_h == 0) src_h = 1080;

	crop_rect = QRectF(0.0f, 0.0f, float(src_w), float(src_h));

	connect(this, &OBSQTDisplay::DisplayCreated, this, &BetterCropDisplay::OnDisplayCreated);
}

BetterCropDisplay::~BetterCropDisplay()
{
	if (GetDisplay()) {
		obs_display_remove_draw_callback(GetDisplay(), BetterCropDisplay::DrawCallback, this);
	}
	obs_enter_graphics();
	if (box) {
		gs_vertexbuffer_destroy(box);
	}
	obs_leave_graphics();
}

void BetterCropDisplay::Init()
{
	CreateDisplay();

	obs_enter_graphics();
	gs_render_start(true);
	gs_vertex2f(0.0f, 0.0f);
	gs_vertex2f(1.0f, 0.0f);
	gs_vertex2f(0.0f, 1.0f);
	gs_vertex2f(1.0f, 1.0f);
	box = gs_render_save();
	obs_leave_graphics();
}

void BetterCropDisplay::OnDisplayCreated(OBSQTDisplay * /*window*/)
{
	obs_display_add_draw_callback(GetDisplay(), BetterCropDisplay::DrawCallback, this);
}

void BetterCropDisplay::SetCropRect(const QRectF &rect)
{
	crop_rect = rect;
	// Clamp boundaries
	crop_rect.setLeft(std::max(0.0f, (float)crop_rect.left()));
	crop_rect.setTop(std::max(0.0f, (float)crop_rect.top()));
	crop_rect.setRight(std::min(float(src_w), (float)crop_rect.right()));
	crop_rect.setBottom(std::min(float(src_h), (float)crop_rect.bottom()));
	update();
}

void BetterCropDisplay::SetAspectRatio(float ratio)
{
	aspect_ratio = ratio;
	if (aspect_ratio > 0.0f) {
		// Adjust current crop height to match aspect ratio
		float new_w = crop_rect.width();
		float new_h = new_w / aspect_ratio;
		if (crop_rect.top() + new_h <= src_h) {
			crop_rect.setHeight(new_h);
		} else {
			new_h = crop_rect.height();
			new_w = new_h * aspect_ratio;
			if (crop_rect.left() + new_w <= src_w) {
				crop_rect.setWidth(new_w);
			} else {
				// Fit maximally within bounds
				float fit_w = src_h * aspect_ratio;
				if (fit_w <= src_w) {
					crop_rect = QRectF(0.0f, 0.0f, fit_w, src_h);
				} else {
					crop_rect = QRectF(0.0f, 0.0f, src_w, src_w / aspect_ratio);
				}
			}
		}
		emit cropChanged(crop_rect);
		update();
	}
}

void BetterCropDisplay::ResetView()
{
	if (src_w > 0 && src_h > 0) {
		float zoom_x = float(width()) / float(src_w);
		float zoom_y = float(height()) / float(src_h);
		zoom = std::min(zoom_x, zoom_y) * 0.85f;
		pan_offset.setX((width() - src_w * zoom) / 2.0f);
		pan_offset.setY((height() - src_h * zoom) / 2.0f);
	}
	update();
}

void BetterCropDisplay::paintEvent(QPaintEvent *event)
{
	OBSQTDisplay::paintEvent(event);
}

void BetterCropDisplay::resizeEvent(QResizeEvent *event)
{
	OBSQTDisplay::resizeEvent(event);
	if (firstResize) {
		ResetView();
		firstResize = false;
	}
}

void BetterCropDisplay::keyPressEvent(QKeyEvent *event)
{
	if (event->isAutoRepeat()) {
		OBSQTDisplay::keyPressEvent(event);
		return;
	}
	if (event->key() == Qt::Key_Space) {
		spacePressed = true;
		setCursor(Qt::OpenHandCursor);
	}
	OBSQTDisplay::keyPressEvent(event);
}

void BetterCropDisplay::keyReleaseEvent(QKeyEvent *event)
{
	if (event->isAutoRepeat()) {
		OBSQTDisplay::keyReleaseEvent(event);
		return;
	}
	if (event->key() == Qt::Key_Space) {
		spacePressed = false;
		if (panning) {
			panning = false;
		}
		setCursor(Qt::ArrowCursor);
	}
	OBSQTDisplay::keyReleaseEvent(event);
}

void BetterCropDisplay::wheelEvent(QWheelEvent *event)
{
	if (event->modifiers() & Qt::AltModifier) {
		int delta = event->angleDelta().y();
		if (delta == 0) {
			delta = event->angleDelta().x();
		}
		if (delta == 0) {
			OBSQTDisplay::wheelEvent(event);
			return;
		}

		float factor = delta > 0 ? 1.12f : (1.0f / 1.12f);
		float new_zoom = zoom * factor;
		new_zoom = std::clamp(new_zoom, 0.02f, 100.0f);

		QPointF mouse_pos = event->position();
		QPointF src_mouse = (mouse_pos - pan_offset) / zoom;
		zoom = new_zoom;
		pan_offset = mouse_pos - src_mouse * zoom;
		update();
	} else {
		OBSQTDisplay::wheelEvent(event);
	}
}

void BetterCropDisplay::mousePressEvent(QMouseEvent *event)
{
	if (spacePressed || event->button() == Qt::MiddleButton) {
		panning = true;
		panStartMouse = event->pos();
		panStartOffset = pan_offset;
		setCursor(Qt::ClosedHandCursor);
	} else if (event->button() == Qt::LeftButton) {
		uint32_t handle = GetHandleAtPos(event->pos());
		if (handle != 0) {
			draggingHandle = handle;
			dragStartCropRect = crop_rect;
			dragStartMouseSource = (event->position() - pan_offset) / zoom;
		}
	}
}

void BetterCropDisplay::mouseReleaseEvent(QMouseEvent *event)
{
	if (panning) {
		panning = false;
		setCursor(spacePressed ? Qt::OpenHandCursor : Qt::ArrowCursor);
	}
	if (draggingHandle != 0) {
		draggingHandle = 0;
	}
}

void BetterCropDisplay::mouseMoveEvent(QMouseEvent *event)
{
	if (panning) {
		pan_offset = panStartOffset + (event->pos() - panStartMouse);
		update();
	} else if (draggingHandle != 0) {
		QPointF current_mouse_src = (event->position() - pan_offset) / zoom;
		QPointF diff = current_mouse_src - dragStartMouseSource;

		QRectF new_rect = dragStartCropRect;
		float min_w = 10.0f;
		float min_h = 10.0f;

		if (draggingHandle == HANDLE_ALL) {
			float new_l = (float)(dragStartCropRect.left() + diff.x());
			float new_t = (float)(dragStartCropRect.top() + diff.y());
			new_l = std::clamp(new_l, 0.0f, float(src_w) - (float)dragStartCropRect.width());
			new_t = std::clamp(new_t, 0.0f, float(src_h) - (float)dragStartCropRect.height());
			new_rect.moveTo(new_l, new_t);
		} else {
			// Horizontal dragging
			if (draggingHandle & HANDLE_LEFT) {
				float new_l = (float)(dragStartCropRect.left() + diff.x());
				new_l = std::clamp(new_l, 0.0f, (float)dragStartCropRect.right() - min_w);
				new_rect.setLeft(new_l);
			} else if (draggingHandle & HANDLE_RIGHT) {
				float new_r = (float)(dragStartCropRect.right() + diff.x());
				new_r = std::clamp(new_r, (float)dragStartCropRect.left() + min_w, float(src_w));
				new_rect.setRight(new_r);
			}

			// Vertical dragging
			if (draggingHandle & HANDLE_TOP) {
				float new_t = (float)(dragStartCropRect.top() + diff.y());
				new_t = std::clamp(new_t, 0.0f, (float)dragStartCropRect.bottom() - min_h);
				new_rect.setTop(new_t);
			} else if (draggingHandle & HANDLE_BOTTOM) {
				float new_b = (float)(dragStartCropRect.bottom() + diff.y());
				new_b = std::clamp(new_b, (float)dragStartCropRect.top() + min_h, float(src_h));
				new_rect.setBottom(new_b);
			}

			// Lock Aspect Ratio if enabled
			if (aspect_ratio > 0.0f) {
				float target_w = new_rect.width();
				float target_h = new_rect.height();
				
				if (draggingHandle == (HANDLE_TOP | HANDLE_LEFT) || draggingHandle == (HANDLE_TOP | HANDLE_RIGHT) ||
				    draggingHandle == (HANDLE_BOTTOM | HANDLE_LEFT) || draggingHandle == (HANDLE_BOTTOM | HANDLE_RIGHT)) {
					// Corners: maintain aspect ratio by fitting width
					target_h = target_w / aspect_ratio;
				} else if (draggingHandle == HANDLE_TOP || draggingHandle == HANDLE_BOTTOM) {
					// Top/Bottom Center: adjust width based on height
					target_w = target_h * aspect_ratio;
				} else {
					// Left/Right Center: adjust height based on width
					target_h = target_w / aspect_ratio;
				}

				// Re-verify bounds and set values
				if (draggingHandle & HANDLE_LEFT) {
					float new_l = new_rect.right() - target_w;
					if (new_l >= 0) new_rect.setLeft(new_l);
				} else {
					float new_r = new_rect.left() + target_w;
					if (new_r <= src_w) new_rect.setRight(new_r);
				}

				if (draggingHandle & HANDLE_TOP) {
					float new_t = new_rect.bottom() - target_h;
					if (new_t >= 0) new_rect.setTop(new_t);
				} else {
					float new_b = new_rect.top() + target_h;
					if (new_b <= src_h) new_rect.setBottom(new_b);
				}
			}
		}

		crop_rect = new_rect;
		emit cropChanged(crop_rect);
		update();
	} else {
		updateCursorShape(event->pos());
	}
}

uint32_t BetterCropDisplay::GetHandleAtPos(const QPoint &pos)
{
	QRectF s = getScreenRect();
	float r = 10.0f; // Click boundary radius
	float mx = pos.x();
	float my = pos.y();

	auto dist = [](float x1, float y1, float x2, float y2) {
		return std::sqrt((x1 - x2) * (x1 - x2) + (y1 - y2) * (y1 - y2));
	};

	// Check corners
	if (dist(mx, my, s.left(), s.top()) < r) return HANDLE_TOP | HANDLE_LEFT;
	if (dist(mx, my, s.right(), s.top()) < r) return HANDLE_TOP | HANDLE_RIGHT;
	if (dist(mx, my, s.left(), s.bottom()) < r) return HANDLE_BOTTOM | HANDLE_LEFT;
	if (dist(mx, my, s.right(), s.bottom()) < r) return HANDLE_BOTTOM | HANDLE_RIGHT;

	// Check edges center points
	if (dist(mx, my, (s.left() + s.right()) / 2.0f, s.top()) < r) return HANDLE_TOP;
	if (dist(mx, my, (s.left() + s.right()) / 2.0f, s.bottom()) < r) return HANDLE_BOTTOM;
	if (dist(mx, my, s.left(), (s.top() + s.bottom()) / 2.0f) < r) return HANDLE_LEFT;
	if (dist(mx, my, s.right(), (s.top() + s.bottom()) / 2.0f) < r) return HANDLE_RIGHT;

	// Check inside crop area
	if (s.contains(pos)) return HANDLE_ALL;

	return 0;
}

QRectF BetterCropDisplay::getScreenRect() const
{
	float x1 = crop_rect.left() * zoom + pan_offset.x();
	float y1 = crop_rect.top() * zoom + pan_offset.y();
	float x2 = crop_rect.right() * zoom + pan_offset.x();
	float y2 = crop_rect.bottom() * zoom + pan_offset.y();
	return QRectF(QPointF(x1, y1), QPointF(x2, y2));
}

void BetterCropDisplay::updateCursorShape(const QPoint &pos)
{
	if (spacePressed) {
		setCursor(Qt::OpenHandCursor);
		return;
	}

	uint32_t handle = GetHandleAtPos(pos);
	if (handle == (HANDLE_TOP | HANDLE_LEFT) || handle == (HANDLE_BOTTOM | HANDLE_RIGHT)) {
		setCursor(Qt::SizeFDiagCursor);
	} else if (handle == (HANDLE_TOP | HANDLE_RIGHT) || handle == (HANDLE_BOTTOM | HANDLE_LEFT)) {
		setCursor(Qt::SizeBDiagCursor);
	} else if (handle == HANDLE_TOP || handle == HANDLE_BOTTOM) {
		setCursor(Qt::SizeVerCursor);
	} else if (handle == HANDLE_LEFT || handle == HANDLE_RIGHT) {
		setCursor(Qt::SizeHorCursor);
	} else if (handle == HANDLE_ALL) {
		setCursor(Qt::SizeAllCursor);
	} else {
		setCursor(Qt::ArrowCursor);
	}
}

void BetterCropDisplay::DrawCallback(void *data, uint32_t cx, uint32_t cy)
{
	BetterCropDisplay *display = static_cast<BetterCropDisplay *>(data);
	display->Render(cx, cy);
}

static void DrawRect(float x, float y, float w, float h, const vec4 &colorVal, gs_vertbuffer_t *box)
{
	gs_effect_t *solid = obs_get_base_effect(OBS_EFFECT_SOLID);
	gs_eparam_t *color = gs_effect_get_param_by_name(solid, "color");
	gs_technique_t *tech = gs_effect_get_technique(solid, "Solid");

	gs_effect_set_vec4(color, &colorVal);

	gs_technique_begin(tech);
	gs_technique_begin_pass(tech, 0);

	gs_matrix_push();
	gs_matrix_translate3f(x, y, 0.0f);
	gs_matrix_scale3f(w, h, 1.0f);

	gs_load_vertexbuffer(box);
	gs_draw(GS_TRISTRIP, 0, 0);

	gs_matrix_pop();

	gs_technique_end_pass(tech);
	gs_technique_end(tech);
}

void BetterCropDisplay::Render(uint32_t /*cx*/, uint32_t /*cy*/)
{
	if (!source)
		return;

	gs_viewport_push();
	gs_projection_push();
	gs_ortho(0.0f, float(width()), 0.0f, float(height()), -100.0f, 100.0f);

	DrawBackdrop();

	// Render source texture using zoom and pan translations
	gs_matrix_push();
	gs_matrix_translate3f(pan_offset.x(), pan_offset.y(), 0.0f);
	gs_matrix_scale3f(zoom, zoom, 1.0f);

	obs_source_video_render(source);

	DrawCropOverlay();

	gs_matrix_pop();

	// Draw handles and border lines in screen space
	DrawCropHandles();

	gs_projection_pop();
	gs_viewport_pop();
}

void BetterCropDisplay::DrawBackdrop()
{
	// Draw a slate gray backdrop for the canvas area
	vec4 bgColor;
	vec4_set(&bgColor, 0.15f, 0.15f, 0.17f, 1.0f);
	DrawRect(0, 0, width(), height(), bgColor, box);
}

void BetterCropDisplay::DrawCropOverlay()
{
	// Draw dark semi-transparent overlays for the cropped-out areas
	vec4 blackOverlay;
	vec4_set(&blackOverlay, 0.0f, 0.0f, 0.0f, 0.65f); // 65% opacity black

	float sw = float(src_w);
	float sh = float(src_h);

	float cl = crop_rect.left();
	float ct = crop_rect.top();
	float cr = crop_rect.right();
	float cb = crop_rect.bottom();

	// Left Overlay
	if (cl > 0.0f) {
		DrawRect(0, 0, cl, sh, blackOverlay, box);
	}
	// Right Overlay
	if (cr < sw) {
		DrawRect(cr, 0, sw - cr, sh, blackOverlay, box);
	}
	// Top Overlay
	if (ct > 0.0f) {
		DrawRect(cl, 0, cr - cl, ct, blackOverlay, box);
	}
	// Bottom Overlay
	if (cb < sh) {
		DrawRect(cl, cb, cr - cl, sh - cb, blackOverlay, box);
	}
}

void BetterCropDisplay::DrawCropHandles()
{
	QRectF s = getScreenRect();

	// Draw outer border (two colors for maximum contrast)
	vec4 whiteColor, blackColor, accentColor;
	vec4_set(&whiteColor, 1.0f, 1.0f, 1.0f, 1.0f);
	vec4_set(&blackColor, 0.0f, 0.0f, 0.0f, 1.0f);
	vec4_set(&accentColor, 0.23f, 0.51f, 0.96f, 1.0f); // Sleek blue

	float x = s.left();
	float y = s.top();
	float w = s.width();
	float h = s.height();

	// White thin border lines
	DrawRect(x, y - 1, w, 2, whiteColor, box);      // Top
	DrawRect(x, y + h - 1, w, 2, whiteColor, box);  // Bottom
	DrawRect(x - 1, y, 2, h, whiteColor, box);      // Left
	DrawRect(x + w - 1, y, 2, h, whiteColor, box);  // Right

	// Draw Photoshop-like thick corner handles
	float len = 16.0f;
	float thick = 4.0f;

	// Top Left Corner
	DrawRect(x, y, len, thick, whiteColor, box);
	DrawRect(x, y, thick, len, whiteColor, box);
	// Top Right Corner
	DrawRect(x + w - len, y, len, thick, whiteColor, box);
	DrawRect(x + w - thick, y, thick, len, whiteColor, box);
	// Bottom Left Corner
	DrawRect(x, y + h - thick, len, thick, whiteColor, box);
	DrawRect(x, y + h - len, thick, len, whiteColor, box);
	// Bottom Right Corner
	DrawRect(x + w - len, y + h - thick, len, thick, whiteColor, box);
	DrawRect(x + w - thick, y + h - len, thick, len, whiteColor, box);

	// Edge Centers
	float center_x = x + w / 2.0f;
	float center_y = y + h / 2.0f;

	// Top Center
	DrawRect(center_x - len / 2, y, len, thick, whiteColor, box);
	// Bottom Center
	DrawRect(center_x - len / 2, y + h - thick, len, thick, whiteColor, box);
	// Left Center
	DrawRect(x, center_y - len / 2, thick, len, whiteColor, box);
	// Right Center
	DrawRect(x + w - thick, center_y - len / 2, thick, len, whiteColor, box);
}


// -----------------------------------------------------------------------------
// OBSBetterCropDialog Implementation
// -----------------------------------------------------------------------------

OBSBetterCropDialog::OBSBetterCropDialog(obs_source_t *src, QWidget *parent)
	: QDialog(parent), source(src)
{
	src_w = obs_source_get_base_width(source);
	src_h = obs_source_get_base_height(source);
	if (src_w == 0 || src_h == 0) {
		src_w = obs_source_get_width(source);
		src_h = obs_source_get_height(source);
	}
	if (src_w == 0) src_w = 1920;
	if (src_h == 0) src_h = 1080;

	// Find or create better_crop_filter
	filter = GetBetterCropFilter(source);
	if (filter) {
		originallyExisted = true;
	}

	LoadOriginalSettings();

	// Set bypass to true temporarily so the display shows the source uncropped!
	if (filter) {
		obs_data_t *settings = obs_source_get_settings(filter);
		obs_data_set_bool(settings, "bypass", true);
		obs_source_update(filter, settings);
		obs_data_release(settings);
	}

	SetupUI();

	// Apply current values to dialog spin boxes
	BlockSpinBoxSignals(true);
	if (orig_relative) {
		cropTypeCombo->setCurrentIndex(0);
		relativeWidget->show();
		absoluteWidget->hide();
	} else {
		cropTypeCombo->setCurrentIndex(1);
		relativeWidget->hide();
		absoluteWidget->show();
	}

	leftSpin->setValue(orig_left);
	topSpin->setValue(orig_top);
	rightSpin->setValue(orig_right);
	bottomSpin->setValue(orig_bottom);

	xSpin->setValue(orig_left);
	ySpin->setValue(orig_top);
	wSpin->setValue(orig_cx == 0 ? src_w : orig_cx);
	hSpin->setValue(orig_cy == 0 ? src_h : orig_cy);
	BlockSpinBoxSignals(false);

	// Initialize Display's crop rect matching the loaded values
	QRectF init_rect;
	if (orig_relative) {
		init_rect = QRectF(orig_left, orig_top, src_w - orig_left - orig_right, src_h - orig_top - orig_bottom);
	} else {
		init_rect = QRectF(orig_left, orig_top, orig_cx == 0 ? src_w : orig_cx, orig_cy == 0 ? src_h : orig_cy);
	}
	cropDisplay->SetCropRect(init_rect);
	UpdateResolutionLabel();
}

OBSBetterCropDialog::~OBSBetterCropDialog()
{
	if (filter) {
		obs_source_release(filter);
	}
}

void OBSBetterCropDialog::LoadOriginalSettings()
{
	if (originallyExisted && filter) {
		obs_data_t *settings = obs_source_get_settings(filter);
		orig_relative = obs_data_get_bool(settings, "relative");
		orig_left = (int)obs_data_get_int(settings, "left");
		orig_top = (int)obs_data_get_int(settings, "top");
		orig_right = (int)obs_data_get_int(settings, "right");
		orig_bottom = (int)obs_data_get_int(settings, "bottom");
		orig_cx = (int)obs_data_get_int(settings, "cx");
		orig_cy = (int)obs_data_get_int(settings, "cy");
		obs_data_release(settings);
	} else {
		orig_relative = true;
		orig_left = 0;
		orig_top = 0;
		orig_right = 0;
		orig_bottom = 0;
		orig_cx = src_w;
		orig_cy = src_h;
	}
}

void OBSBetterCropDialog::SetupUI()
{
	setWindowTitle("Advanced Crop Editor");
	setMinimumSize(960, 640);
	resize(1100, 700);

	// Premium dark theme stylesheet matching modern tools
	setStyleSheet(
		"OBSBetterCropDialog {"
		"  background-color: #1E1E22;"
		"}"
		"QFrame#sidebar {"
		"  background-color: #141416;"
		"  border-left: 1px solid #2B2B30;"
		"}"
		"QLabel {"
		"  color: #94A3B8;"
		"  font-family: 'Segoe UI', sans-serif;"
		"  font-size: 11px;"
		"}"
		"QLabel#title {"
		"  color: #F8FAFC;"
		"  font-weight: bold;"
		"  font-size: 14px;"
		"}"
		"QLabel#sectionTitle {"
		"  color: #3B82F6;"
		"  font-weight: bold;"
		"  font-size: 11px;"
		"  text-transform: uppercase;"
		"  margin-top: 15px;"
		"}"
		"QComboBox, QSpinBox {"
		"  background-color: #2D2D34;"
		"  color: #F1F5F9;"
		"  border: 1px solid #475569;"
		"  border-radius: 4px;"
		"  padding: 4px 8px;"
		"  font-family: 'Segoe UI', sans-serif;"
		"  font-size: 12px;"
		"}"
		"QComboBox:focus, QSpinBox:focus {"
		"  border-color: #3B82F6;"
		"}"
		"QPushButton {"
		"  background-color: #2D2D34;"
		"  color: #F1F5F9;"
		"  border: 1px solid #475569;"
		"  border-radius: 4px;"
		"  padding: 6px 16px;"
		"  font-family: 'Segoe UI', sans-serif;"
		"  font-weight: bold;"
		"  font-size: 12px;"
		"}"
		"QPushButton:hover {"
		"  background-color: #3E3E47;"
		"}"
		"QPushButton#okBtn {"
		"  background-color: #3B82F6;"
		"  border-color: #2563EB;"
		"  color: white;"
		"}"
		"QPushButton#okBtn:hover {"
		"  background-color: #60A5FA;"
		"}"
		"QPushButton#resetBtn {"
		"  background-color: #EF4444;"
		"  border-color: #DC2626;"
		"  color: white;"
		"}"
		"QPushButton#resetBtn:hover {"
		"  background-color: #F87171;"
		"}"
	);

	QHBoxLayout *mainLayout = new QHBoxLayout(this);
	mainLayout->setContentsMargins(0, 0, 0, 0);
	mainLayout->setSpacing(0);

	// Display Area
	QVBoxLayout *displayCol = new QVBoxLayout();
	displayCol->setContentsMargins(15, 15, 15, 15);
	displayCol->setSpacing(10);

	QHBoxLayout *headerLayout = new QHBoxLayout();
	QLabel *titleLabel = new QLabel("Advanced Crop View", this);
	titleLabel->setObjectName("title");
	resLabel = new QLabel("Resolution: 1920x1080 -> 1920x1080", this);
	resLabel->setStyleSheet("font-size: 12px; font-weight: 500; color: #F1F5F9;");
	headerLayout->addWidget(titleLabel);
	headerLayout->addStretch();
	headerLayout->addWidget(resLabel);

	cropDisplay = new BetterCropDisplay(source, filter, this);

	QLabel *helpLabel = new QLabel("Hotkeys: Alt + Scroll Wheel to Zoom Centered | Hold Space + Drag Mouse to Pan", this);
	helpLabel->setStyleSheet("color: #64748B; font-style: italic;");

	displayCol->addLayout(headerLayout);
	displayCol->addWidget(cropDisplay, 1);
	displayCol->addWidget(helpLabel);

	// Sidebar panel
	QFrame *sidebar = new QFrame(this);
	sidebar->setObjectName("sidebar");
	sidebar->setFixedWidth(260);

	QVBoxLayout *sideLayout = new QVBoxLayout(sidebar);
	sideLayout->setContentsMargins(16, 20, 16, 20);
	sideLayout->setSpacing(12);

	QLabel *settingsTitle = new QLabel("Crop Settings", this);
	settingsTitle->setObjectName("title");
	sideLayout->addWidget(settingsTitle);

	// Aspect ratio presets
	QLabel *presetLbl = new QLabel("Aspect Ratio Preset", this);
	presetLbl->setObjectName("sectionTitle");
	presetCombo = new QComboBox(this);
	presetCombo->addItem("Freeform");
	presetCombo->addItem("16:9");
	presetCombo->addItem("4:3");
	presetCombo->addItem("1:1");
	presetCombo->addItem("9:16");
	sideLayout->addWidget(presetLbl);
	sideLayout->addWidget(presetCombo);

	// Crop Type
	QLabel *typeLbl = new QLabel("Crop Calculation Mode", this);
	typeLbl->setObjectName("sectionTitle");
	cropTypeCombo = new QComboBox(this);
	cropTypeCombo->addItem("Relative (Margins)");
	cropTypeCombo->addItem("Absolute (Resolution)");
	sideLayout->addWidget(typeLbl);
	sideLayout->addWidget(cropTypeCombo);

	// Margin values (Relative)
	relativeWidget = new QWidget(this);
	QVBoxLayout *relLayout = new QVBoxLayout(relativeWidget);
	relLayout->setContentsMargins(0, 0, 0, 0);
	relLayout->setSpacing(8);

	auto addSpin = [&](const QString &label, QSpinBox *&spin, int minVal, int maxVal) {
		QHBoxLayout *row = new QHBoxLayout();
		QLabel *lbl = new QLabel(label, this);
		spin = new QSpinBox(this);
		spin->setRange(minVal, maxVal);
		row->addWidget(lbl);
		row->addWidget(spin);
		relLayout->addLayout(row);
	};

	addSpin("Left Margin", leftSpin, -8192, 8192);
	addSpin("Top Margin", topSpin, -8192, 8192);
	addSpin("Right Margin", rightSpin, -8192, 8192);
	addSpin("Bottom Margin", bottomSpin, -8192, 8192);
	sideLayout->addWidget(relativeWidget);

	// X, Y, Width, Height (Absolute)
	absoluteWidget = new QWidget(this);
	QVBoxLayout *absLayout = new QVBoxLayout(absoluteWidget);
	absLayout->setContentsMargins(0, 0, 0, 0);
	absLayout->setSpacing(8);

	auto addAbsSpin = [&](const QString &label, QSpinBox *&spin, int minVal, int maxVal) {
		QHBoxLayout *row = new QHBoxLayout();
		QLabel *lbl = new QLabel(label, this);
		spin = new QSpinBox(this);
		spin->setRange(minVal, maxVal);
		row->addWidget(lbl);
		row->addWidget(spin);
		absLayout->addLayout(row);
	};

	addAbsSpin("Crop X", xSpin, 0, 8192);
	addAbsSpin("Crop Y", ySpin, 0, 8192);
	addAbsSpin("Crop Width", wSpin, 1, 8192);
	addAbsSpin("Crop Height", hSpin, 1, 8192);
	sideLayout->addWidget(absoluteWidget);

	sideLayout->addStretch();

	// Action buttons
	QPushButton *resetBtn = new QPushButton("Reset", this);
	resetBtn->setObjectName("resetBtn");
	QPushButton *cancelBtn = new QPushButton("Cancel", this);
	QPushButton *okBtn = new QPushButton("Apply", this);
	okBtn->setObjectName("okBtn");

	QHBoxLayout *btnRow = new QHBoxLayout();
	btnRow->addWidget(cancelBtn);
	btnRow->addWidget(okBtn);

	sideLayout->addWidget(resetBtn);
	sideLayout->addSpacing(5);
	sideLayout->addLayout(btnRow);

	mainLayout->addLayout(displayCol, 1);
	mainLayout->addWidget(sidebar);

	// Connections
	connect(cropTypeCombo, &QComboBox::currentIndexChanged, this, &OBSBetterCropDialog::OnCropTypeChanged);
	connect(presetCombo, &QComboBox::currentIndexChanged, this, &OBSBetterCropDialog::OnPresetChanged);

	connect(leftSpin, &QSpinBox::valueChanged, this, &OBSBetterCropDialog::OnSpinBoxChanged);
	connect(topSpin, &QSpinBox::valueChanged, this, &OBSBetterCropDialog::OnSpinBoxChanged);
	connect(rightSpin, &QSpinBox::valueChanged, this, &OBSBetterCropDialog::OnSpinBoxChanged);
	connect(bottomSpin, &QSpinBox::valueChanged, this, &OBSBetterCropDialog::OnSpinBoxChanged);

	connect(xSpin, &QSpinBox::valueChanged, this, &OBSBetterCropDialog::OnSpinBoxChanged);
	connect(ySpin, &QSpinBox::valueChanged, this, &OBSBetterCropDialog::OnSpinBoxChanged);
	connect(wSpin, &QSpinBox::valueChanged, this, &OBSBetterCropDialog::OnSpinBoxChanged);
	connect(hSpin, &QSpinBox::valueChanged, this, &OBSBetterCropDialog::OnSpinBoxChanged);

	connect(cropDisplay, &BetterCropDisplay::cropChanged, this, &OBSBetterCropDialog::OnDisplayCropChanged);

	connect(resetBtn, &QPushButton::clicked, this, &OBSBetterCropDialog::OnResetClicked);
	connect(cancelBtn, &QPushButton::clicked, this, &OBSBetterCropDialog::OnCancel);
	connect(okBtn, &QPushButton::clicked, this, &OBSBetterCropDialog::OnApply);

	cropDisplay->Init();
}

void OBSBetterCropDialog::BlockSpinBoxSignals(bool block)
{
	leftSpin->blockSignals(block);
	topSpin->blockSignals(block);
	rightSpin->blockSignals(block);
	bottomSpin->blockSignals(block);
	xSpin->blockSignals(block);
	ySpin->blockSignals(block);
	wSpin->blockSignals(block);
	hSpin->blockSignals(block);
}

void OBSBetterCropDialog::UpdateResolutionLabel()
{
	QRectF r = cropDisplay->GetCropRect();
	resLabel->setText(QString("Resolution: %1x%2 -> %3x%4")
				  .arg(src_w)
				  .arg(src_h)
				  .arg((int)std::round(r.width()))
				  .arg((int)std::round(r.height())));
}

void OBSBetterCropDialog::OnCropTypeChanged(int index)
{
	if (index == 0) {
		relativeWidget->show();
		absoluteWidget->hide();
	} else {
		relativeWidget->hide();
		absoluteWidget->show();
	}
}

void OBSBetterCropDialog::OnPresetChanged(int index)
{
	if (index == 0) {
		cropDisplay->SetAspectRatio(0.0f);
	} else if (index == 1) {
		cropDisplay->SetAspectRatio(16.0f / 9.0f);
	} else if (index == 2) {
		cropDisplay->SetAspectRatio(4.0f / 3.0f);
	} else if (index == 3) {
		cropDisplay->SetAspectRatio(1.0f);
	} else if (index == 4) {
		cropDisplay->SetAspectRatio(9.0f / 16.0f);
	}
}

void OBSBetterCropDialog::OnSpinBoxChanged()
{
	BlockSpinBoxSignals(true);
	bool relative = (cropTypeCombo->currentIndex() == 0);
	QRectF rect;

	if (relative) {
		int l = leftSpin->value();
		int t = topSpin->value();
		int r = rightSpin->value();
		int b = bottomSpin->value();

		rect = QRectF(l, t, src_w - l - r, src_h - t - b);

		// Sync absolute inputs
		xSpin->setValue(l);
		ySpin->setValue(t);
		wSpin->setValue(src_w - l - r);
		hSpin->setValue(src_h - t - b);
	} else {
		int x = xSpin->value();
		int y = ySpin->value();
		int w = wSpin->value();
		int h = hSpin->value();

		rect = QRectF(x, y, w, h);

		// Sync relative inputs
		leftSpin->setValue(x);
		topSpin->setValue(y);
		rightSpin->setValue(src_w - x - w);
		bottomSpin->setValue(src_h - y - h);
	}

	BlockSpinBoxSignals(false);
	cropDisplay->SetCropRect(rect);
	UpdateResolutionLabel();
}

void OBSBetterCropDialog::OnDisplayCropChanged(const QRectF &rect)
{
	BlockSpinBoxSignals(true);
	int l = (int)std::round(rect.left());
	int t = (int)std::round(rect.top());
	int r = (int)std::round((float)src_w - rect.right());
	int b = (int)std::round((float)src_h - rect.bottom());

	int w = (int)std::round(rect.width());
	int h = (int)std::round(rect.height());

	leftSpin->setValue(l);
	topSpin->setValue(t);
	rightSpin->setValue(r);
	bottomSpin->setValue(b);

	xSpin->setValue(l);
	ySpin->setValue(t);
	wSpin->setValue(w);
	hSpin->setValue(h);

	BlockSpinBoxSignals(false);
	UpdateResolutionLabel();
}

void OBSBetterCropDialog::OnResetClicked()
{
	cropDisplay->SetCropRect(QRectF(0.0f, 0.0f, float(src_w), float(src_h)));
	OnDisplayCropChanged(cropDisplay->GetCropRect());
	cropDisplay->ResetView();
}

void OBSBetterCropDialog::OnApply()
{
	bool relative = (cropTypeCombo->currentIndex() == 0);
	int left = leftSpin->value();
	int top = topSpin->value();
	int right = rightSpin->value();
	int bottom = bottomSpin->value();
	int cx = wSpin->value();
	int cy = hSpin->value();

	obs_data_t *settings = obs_data_create();
	obs_data_set_bool(settings, "relative", relative);
	obs_data_set_int(settings, "left", left);
	obs_data_set_int(settings, "top", top);
	obs_data_set_int(settings, "right", right);
	obs_data_set_int(settings, "bottom", bottom);
	obs_data_set_int(settings, "cx", cx);
	obs_data_set_int(settings, "cy", cy);
	obs_data_set_bool(settings, "bypass", false); // Un-bypass it now!

	if (!filter) {
		filter = obs_source_create_private("better_crop_filter", "Better Crop Filter", settings);
		obs_source_filter_add(source, filter);
	} else {
		obs_source_update(filter, settings);
	}
	obs_data_release(settings);

	accept();
}

void OBSBetterCropDialog::OnCancel()
{
	// Restore original settings
	if (originallyExisted && filter) {
		obs_data_t *settings = obs_data_create();
		obs_data_set_bool(settings, "relative", orig_relative);
		obs_data_set_int(settings, "left", orig_left);
		obs_data_set_int(settings, "top", orig_top);
		obs_data_set_int(settings, "right", orig_right);
		obs_data_set_int(settings, "bottom", orig_bottom);
		obs_data_set_int(settings, "cx", orig_cx);
		obs_data_set_int(settings, "cy", orig_cy);
		obs_data_set_bool(settings, "bypass", false); // Un-bypass it!
		obs_source_update(filter, settings);
		obs_data_release(settings);
	} else if (filter) {
		// If it was created during dialogue setup but didn't exist before, remove it
		obs_source_filter_remove(source, filter);
	}

	reject();
}
