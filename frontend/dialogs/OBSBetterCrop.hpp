#pragma once

#include <obs.hpp>
#include <widgets/OBSQTDisplay.hpp>

#include <QDialog>
#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QTimer>
#include <QComboBox>
#include <QSpinBox>
#include <QSlider>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QGraphicsDropShadowEffect>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QRectF>
#include <QPointF>
#include <QFrame>
#include <QPointer>
#include <QVariantAnimation>
#include <QEnterEvent>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>

enum class ItemHandle : uint32_t;

// Premium action row with icon, title, description, and shortcut badge
class BetterActionRow : public QFrame {
	Q_OBJECT

	QLabel *iconLabel = nullptr;
	QLabel *titleLabel = nullptr;
	QLabel *subtitleLabel = nullptr;

signals:
	void clicked();

public:
	BetterActionRow(const QIcon &icon, const QString &title, const QString &subtitle, QWidget *parent = nullptr);

protected:
	virtual void mousePressEvent(QMouseEvent *event) override;
};

// A premium popup window with dark glassmorphism styling and QML-style slide/fade in transitions
class BetterToolbarPopover : public QFrame {
	Q_OBJECT
	Q_PROPERTY(qreal windowOpacity READ windowOpacity WRITE setWindowOpacity)

	QPropertyAnimation *fadeAnim = nullptr;
	QPropertyAnimation *slideAnim = nullptr;

public:
	BetterToolbarPopover(QWidget *parent = nullptr);
	void AnimateShow(QPoint targetPos);

protected:
	virtual void leaveEvent(QEvent *event) override;
	virtual bool event(QEvent *event) override;
	virtual void paintEvent(QPaintEvent *event) override;
};

// Sleek animated tooltip label
class BetterTooltip : public QLabel {
	Q_OBJECT
	Q_PROPERTY(qreal opacity READ opacity WRITE setOpacity)

	QGraphicsOpacityEffect *opacityEffect = nullptr;
	QPropertyAnimation *fadeAnim = nullptr;
	QPropertyAnimation *slideAnim = nullptr;

public:
	BetterTooltip(const QString &text, QWidget *parent = nullptr);
	qreal opacity() const;
	void setOpacity(qreal value);
	void FadeIn();
	void FadeOut();
	void SlideTo(QPoint targetPos);
};

// Modern sliding background highlight
class HoverHighlight : public QWidget {
	Q_OBJECT
	Q_PROPERTY(qreal opacity READ opacity WRITE setOpacity)

	QGraphicsOpacityEffect *opacityEffect = nullptr;
	QPropertyAnimation *fadeAnim = nullptr;

public:
	HoverHighlight(QWidget *parent = nullptr);
	qreal opacity() const;
	void setOpacity(qreal value);
	void FadeIn();
	void FadeOut();
};

// Hover-highlighting tool button
class ToolbarButton : public QPushButton {
	Q_OBJECT
	friend class OBSBetterSourceToolbar;
	Q_PROPERTY(int iconSizeVal READ iconSizeVal WRITE setIconSizeVal)
	Q_PROPERTY(int buttonWidth READ buttonWidth WRITE setButtonWidth)
	Q_PROPERTY(qreal textOpacity READ textOpacity WRITE setTextOpacity)

	QString labelText;
	QPropertyAnimation *scaleAnim = nullptr;
	QPropertyAnimation *widthAnim = nullptr;
	QPropertyAnimation *opacityAnim = nullptr;
	qreal textOpacityVal = 0.0;
	bool isHovered = false;

signals:
	void hoverEntered(ToolbarButton *button);
	void hoverLeft(ToolbarButton *button);

public:
	ToolbarButton(const QIcon &icon, const QString &text, QWidget *parent = nullptr);
	int iconSizeVal() const { return iconSize().width(); }
	void setIconSizeVal(int sz) { setIconSize(QSize(sz, sz)); }
	
	int buttonWidth() const { return width(); }
	void setButtonWidth(int w) { setFixedWidth(w); }
	
	qreal textOpacity() const { return textOpacityVal; }
	void setTextOpacity(qreal o) { textOpacityVal = o; update(); }
	
	int GetExpandedWidth() const;
	void SetLabelText(const QString &text);
	QString GetLabelText() const { return labelText; }

protected:
	virtual void enterEvent(QEnterEvent *event) override;
	virtual void leaveEvent(QEvent *event) override;
	virtual void paintEvent(QPaintEvent *event) override;
};

// Custom Floating Source Toolbar replacing BetterCropPill
class OBSBetterSourceToolbar : public QWidget {
	Q_OBJECT
	friend class ToolbarButton;

	HoverHighlight *hoverHighlight = nullptr;

	ToolbarButton *cropBtn = nullptr;
	ToolbarButton *transformBtn = nullptr;
	ToolbarButton *visibilityBtn = nullptr;
	ToolbarButton *propertiesBtn = nullptr;
	ToolbarButton *filtersBtn = nullptr;
	ToolbarButton *roundedBtn = nullptr;
	ToolbarButton *moreBtn = nullptr;

	Q_PROPERTY(qreal transitionProgress READ transitionProgress WRITE setTransitionProgress)

	QTimer *updateTimer = nullptr;
	QPointer<BetterToolbarPopover> activePopover;
	QPointer<BetterTooltip> tooltip;
	QPushButton *activeAnchor = nullptr;
	ToolbarButton *lastHoveredButton = nullptr;
	ToolbarButton *hoveredButton = nullptr;
	ToolbarButton *prevHoveredButton = nullptr;
	QPropertyAnimation *transitionAnim = nullptr;
	qreal transitionProgressVal = 0.0;
	QRect transitionStartRect;

	void ShowPopover(QPushButton *anchor, QWidget *content);
	void CloseActivePopover();
	void UpdateHighlightGeometry();

public:
	qreal transitionProgress() const { return transitionProgressVal; }
	void setTransitionProgress(qreal val);

protected:
	virtual void paintEvent(QPaintEvent *event) override;
	virtual void resizeEvent(QResizeEvent *event) override;
	virtual void moveEvent(QMoveEvent *event) override;

private slots:
	void UpdateState();
	void OnCropClicked();
	void OnTransformClicked();
	void OnVisibilityClicked();
	void OnPropertiesClicked();
	void OnFiltersClicked();
	void OnRoundedClicked();
	void OnMoreClicked();
	void OnButtonHoverEntered(ToolbarButton *button);
	void OnButtonHoverLeft(ToolbarButton *button);
	void OnButtonSizeChanged();

public:
	OBSBetterSourceToolbar(QWidget *parent = nullptr);
	~OBSBetterSourceToolbar();
};

// Canvas view for Photoshop-style crop UI
class BetterCropDisplay : public OBSQTDisplay {
	Q_OBJECT

	obs_source_t *source = nullptr;
	obs_source_t *filter = nullptr;
	QRectF crop_rect; // Crop area in native source pixel space [0, 0, src_w, src_h]

	float zoom = 1.0f;
	QPointF pan_offset;
	bool spacePressed = false;
	bool panning = false;
	QPoint panStartMouse;
	QPointF panStartOffset;

	uint32_t src_w = 0;
	uint32_t src_h = 0;

	// Crop dragging state
	uint32_t draggingHandle = 0; // 0 = None, 1 = MoveAll, or flags for edges/corners
	QRectF dragStartCropRect;
	QPointF dragStartMouseSource;

	gs_vertbuffer_t *box = nullptr;

	float aspect_ratio = 0.0f; // 0.0f means freeform
	bool firstResize = true;

	static void DrawCallback(void *data, uint32_t cx, uint32_t cy);
	void Render(uint32_t cx, uint32_t cy);
	void DrawCropOverlay();
	void DrawCropHandles();
	void DrawBackdrop();

	uint32_t GetHandleAtPos(const QPoint &pos);
	QRectF getScreenRect() const;
	void updateCursorShape(const QPoint &pos);

signals:
	void cropChanged(const QRectF &rect);

private slots:
	void OnDisplayCreated(OBSQTDisplay *window);

public:
	BetterCropDisplay(obs_source_t *source, obs_source_t *filter, QWidget *parent = nullptr);
	~BetterCropDisplay();

	void Init();
	void SetCropRect(const QRectF &rect);
	QRectF GetCropRect() const { return crop_rect; }

	void SetAspectRatio(float ratio);

	void ResetView();

protected:
	virtual void paintEvent(QPaintEvent *event) override;
	virtual void resizeEvent(QResizeEvent *event) override;
	virtual void keyPressEvent(QKeyEvent *event) override;
	virtual void keyReleaseEvent(QKeyEvent *event) override;
	virtual void wheelEvent(QWheelEvent *event) override;
	virtual void mousePressEvent(QMouseEvent *event) override;
	virtual void mouseReleaseEvent(QMouseEvent *event) override;
	virtual void mouseMoveEvent(QMouseEvent *event) override;
};

// Advanced Crop Dialog
class OBSBetterCropDialog : public QDialog {
	Q_OBJECT

	obs_source_t *source = nullptr;
	obs_source_t *filter = nullptr;
	bool originallyExisted = false;

	// Original crop settings for cancel/rollback
	bool orig_relative = true;
	int orig_left = 0;
	int orig_top = 0;
	int orig_right = 0;
	int orig_bottom = 0;
	int orig_cx = 0;
	int orig_cy = 0;

	// UI Layout elements
	BetterCropDisplay *cropDisplay = nullptr;
	QComboBox *cropTypeCombo = nullptr;
	QComboBox *presetCombo = nullptr;

	QSpinBox *leftSpin = nullptr;
	QSpinBox *topSpin = nullptr;
	QSpinBox *rightSpin = nullptr;
	QSpinBox *bottomSpin = nullptr;

	QSpinBox *xSpin = nullptr;
	QSpinBox *ySpin = nullptr;
	QSpinBox *wSpin = nullptr;
	QSpinBox *hSpin = nullptr;

	QWidget *relativeWidget = nullptr;
	QWidget *absoluteWidget = nullptr;

	QLabel *resLabel = nullptr;

	uint32_t src_w = 0;
	uint32_t src_h = 0;

	void SetupUI();
	void LoadOriginalSettings();
	void BlockSpinBoxSignals(bool block);
	void UpdateResolutionLabel();

private slots:
	void OnCropTypeChanged(int index);
	void OnPresetChanged(int index);
	void OnSpinBoxChanged();
	void OnDisplayCropChanged(const QRectF &rect);
	void OnResetClicked();
	void OnApply();
	void OnCancel();

public:
	OBSBetterCropDialog(obs_source_t *source, QWidget *parent = nullptr);
	~OBSBetterCropDialog();
};
