#include "SourceFocusPill.hpp"
#include "OBSBasicPreview.hpp"
#include "OBSBasic.hpp"

#include <QHBoxLayout>
#include <QPushButton>
#include <QMenu>
#include <QAction>
#include <QIcon>
#include <QVariant>
#include <QStyle>
#include <QPainter>
#include <QStyleOption>
#include <qt-wrappers.hpp>

SourceFocusPill::SourceFocusPill(OBSBasicPreview *parent)
	: QWidget(parent, Qt::Tool | Qt::FramelessWindowHint), preview(parent)
{
	setObjectName("SourceFocusPill");
	setAttribute(Qt::WA_TranslucentBackground);
	setAttribute(Qt::WA_ShowWithoutActivating);
	setFocusPolicy(Qt::NoFocus);

	// Design style using stylesheet
	setStyleSheet(
		"QWidget#SourceFocusPill {"
		"  background-color: rgba(28, 28, 30, 225);"
		"  border: 1px solid rgba(255, 255, 255, 45);"
		"  border-radius: 18px;"
		"}"
		"QPushButton {"
		"  background: transparent;"
		"  border: none;"
		"  border-radius: 14px;"
		"  min-width: 28px;"
		"  min-height: 28px;"
		"  max-width: 28px;"
		"  max-height: 28px;"
		"  margin: 0px;"
		"  padding: 0px;"
		"}"
		"QPushButton:hover {"
		"  background-color: rgba(255, 255, 255, 40);"
		"}"
		"QPushButton:pressed {"
		"  background-color: rgba(255, 255, 255, 20);"
		"}"
		"QPushButton:checked {"
		"  background-color: rgba(41, 121, 255, 200);"
		"}"
	);

	QHBoxLayout *layout = new QHBoxLayout(this);
	layout->setContentsMargins(8, 4, 8, 4);
	layout->setSpacing(6);

	lockButton = new QPushButton(this);
	lockButton->setCheckable(true);
	lockButton->setToolTip(QTStr("Basic.Main.Sources.Lock"));
	layout->addWidget(lockButton);

	visibilityButton = new QPushButton(this);
	visibilityButton->setCheckable(true);
	visibilityButton->setToolTip(QTStr("Basic.Main.Sources.Visibility"));
	layout->addWidget(visibilityButton);

	// Vertical separator line
	QFrame *sep1 = new QFrame(this);
	sep1->setFrameShape(QFrame::VLine);
	sep1->setFrameShadow(QFrame::Sunken);
	sep1->setStyleSheet("color: rgba(255, 255, 255, 40); max-width: 1px; margin: 2px 0px;");
	layout->addWidget(sep1);

	cropButton = new QPushButton(this);
	cropButton->setCheckable(true);
	cropButton->setToolTip(QTStr("Crop"));
	cropButton->setIcon(QIcon(":/res/images/crop_white.svg"));
	layout->addWidget(cropButton);

	rotateButton = new QPushButton(this);
	rotateButton->setToolTip(QTStr("Rotate"));
	rotateButton->setIcon(QIcon(":/res/images/rotate_white.svg"));
	layout->addWidget(rotateButton);

	cornersButton = new QPushButton(this);
	cornersButton->setCheckable(true);
	cornersButton->setToolTip(QTStr("Rounded Corners"));
	cornersButton->setIcon(QIcon(":/res/images/rounded_corners_white.svg"));
	cornersButton->setContextMenuPolicy(Qt::CustomContextMenu);
	layout->addWidget(cornersButton);

	// Vertical separator line 2
	QFrame *sep2 = new QFrame(this);
	sep2->setFrameShape(QFrame::VLine);
	sep2->setFrameShadow(QFrame::Sunken);
	sep2->setStyleSheet("color: rgba(255, 255, 255, 40); max-width: 1px; margin: 2px 0px;");
	layout->addWidget(sep2);

	filtersButton = new QPushButton(this);
	filtersButton->setToolTip(QTStr("Filters"));
	filtersButton->setIcon(QIcon(":/res/images/filter_white.svg"));
	layout->addWidget(filtersButton);

	propertiesButton = new QPushButton(this);
	propertiesButton->setToolTip(QTStr("Properties"));
	propertiesButton->setIcon(QIcon(":/res/images/cogs_white.svg"));
	layout->addWidget(propertiesButton);

	setLayout(layout);
	adjustSize();

	connect(lockButton, &QPushButton::clicked, this, &SourceFocusPill::OnLockToggled);
	connect(visibilityButton, &QPushButton::clicked, this, &SourceFocusPill::OnVisibilityToggled);
	connect(cropButton, &QPushButton::clicked, this, &SourceFocusPill::OnCropToggled);
	connect(rotateButton, &QPushButton::clicked, this, &SourceFocusPill::OnRotateClicked);
	connect(cornersButton, &QPushButton::clicked, this, &SourceFocusPill::OnCornersToggled);
	connect(cornersButton, &QPushButton::customContextMenuRequested, this, &SourceFocusPill::OnCornersContextMenu);
	connect(filtersButton, &QPushButton::clicked, this, &SourceFocusPill::OnFiltersClicked);
	connect(propertiesButton, &QPushButton::clicked, this, &SourceFocusPill::OnPropertiesClicked);
}

SourceFocusPill::~SourceFocusPill() {}

void SourceFocusPill::paintEvent(QPaintEvent *)
{
	QStyleOption opt;
	opt.initFrom(this);
	QPainter p(this);
	style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);
}

void SourceFocusPill::UpdateState(obs_sceneitem_t *item)
{
	currentItem = item;
	if (!item) {
		hide();
		return;
	}

	bool isLocked = obs_sceneitem_locked(item);
	bool isVisible = obs_sceneitem_visible(item);

	lockButton->setChecked(isLocked);
	lockButton->setIcon(QIcon(isLocked ? ":/res/images/locked_white.svg" : ":/res/images/unlocked_white.svg"));

	visibilityButton->setChecked(!isVisible);
	visibilityButton->setIcon(QIcon(isVisible ? ":/res/images/visible_white.svg" : ":/res/images/invisible_white.svg"));

	// Disable editing options if locked
	cropButton->setEnabled(!isLocked);
	rotateButton->setEnabled(!isLocked);
	cornersButton->setEnabled(!isLocked);
	
	// Synchronize crop button state with persistentCropMode
	cropButton->setChecked(preview->persistentCropMode);

	// Synchronize corners button state with persistentCornersMode
	cornersButton->setChecked(preview->persistentCornersMode);

	show();
}

void SourceFocusPill::OnLockToggled()
{
	if (!currentItem) return;

	bool locked = lockButton->isChecked();
	obs_sceneitem_set_locked(currentItem, locked);

	// Force preview redraw
	preview->update();
}

void SourceFocusPill::OnVisibilityToggled()
{
	if (!currentItem) return;

	// In OBS, visibility toggle is checked when hidden in SourceTreeItem,
	// but here we toggle actual visibility.
	bool visible = !visibilityButton->isChecked();
	obs_sceneitem_set_visible(currentItem, visible);
	
	// Force preview redraw
	preview->update();
}

void SourceFocusPill::OnCropToggled()
{
	if (!currentItem) return;

	preview->persistentCropMode = cropButton->isChecked();
	
	// Migrates scene-item crop if it exists when turning crop mode ON
	if (preview->persistentCropMode) {
		obs_source_t *source = obs_sceneitem_get_source(currentItem);
		if (source) {
			obs_sceneitem_crop scene_crop;
			obs_sceneitem_get_crop(currentItem, &scene_crop);
			if (scene_crop.left > 0 || scene_crop.top > 0 || scene_crop.right > 0 || scene_crop.bottom > 0) {
				obs_source_t *filter = preview->GetCropFilter(source);
				if (filter) {
					obs_data_t *settings = obs_source_get_settings(filter);
					obs_data_set_int(settings, "left", obs_data_get_int(settings, "left") + scene_crop.left);
					obs_data_set_int(settings, "top", obs_data_get_int(settings, "top") + scene_crop.top);
					obs_data_set_int(settings, "right", obs_data_get_int(settings, "right") + scene_crop.right);
					obs_data_set_int(settings, "bottom", obs_data_get_int(settings, "bottom") + scene_crop.bottom);
					obs_data_set_bool(settings, "relative", true);
					obs_source_update(filter, settings);
					obs_data_release(settings);
				}
				obs_sceneitem_crop zero_crop = {0, 0, 0, 0};
				obs_sceneitem_set_crop(currentItem, &zero_crop);
			}
		}
	}

	// Force preview redraw to switch to green borders/handles
	preview->update();
}

void SourceFocusPill::OnRotateClicked()
{
	OBSBasic *main = OBSBasic::Get();
	QMetaObject::invokeMethod(main, "on_actionRotate90CW_triggered");
	
	// Keep the pill in sync with new rotation
	preview->UpdateFocusPill();
}

void SourceFocusPill::OnCornersToggled()
{
	if (!currentItem) return;

	obs_source_t *source = obs_sceneitem_get_source(currentItem);
	if (!source) return;

	preview->persistentCornersMode = cornersButton->isChecked();

	if (preview->persistentCornersMode) {
		struct FindData {
			obs_source_t *found;
		} data = {nullptr};

		obs_source_enum_filters(
			source,
			[](obs_source_t *, obs_source_t *filter, void *p) {
				FindData *d = (FindData *)p;
				if (strcmp(obs_source_get_unversioned_id(filter), "rounded_corners_filter") == 0) {
					d->found = filter;
				}
			},
			&data);

		if (data.found) {
			if (!obs_source_enabled(data.found)) {
				obs_source_set_enabled(data.found, true);
			}
		} else {
			obs_data_t *settings = obs_data_create();
			obs_data_set_int(settings, "radius", 40);

			obs_source_t *filter = obs_source_create("rounded_corners_filter", "Rounded Corners", settings, nullptr);
			if (filter) {
				obs_source_filter_add(source, filter);
				obs_source_release(filter);
			}
			obs_data_release(settings);
		}
	}

	preview->update();
}

void SourceFocusPill::OnCornersContextMenu(const QPoint &pos)
{
	if (!currentItem) return;

	obs_source_t *source = obs_sceneitem_get_source(currentItem);
	if (!source) return;

	struct FindData {
		obs_source_t *found;
	} data = {nullptr};

	obs_source_enum_filters(
		source,
		[](obs_source_t *, obs_source_t *filter, void *p) {
			FindData *d = (FindData *)p;
			if (strcmp(obs_source_get_unversioned_id(filter), "rounded_corners_filter") == 0) {
				d->found = filter;
			}
		},
		&data);

	if (!data.found) return;

	QMenu menu(this);
	QAction *removeAction = menu.addAction(QTStr("Remove Rounded Corners"));
	
	QAction *selected = menu.exec(cornersButton->mapToGlobal(pos));
	if (selected == removeAction) {
		obs_source_filter_remove(source, data.found);
		preview->persistentCornersMode = false;
		cornersButton->setChecked(false);
		preview->update();
	}
}

void SourceFocusPill::OnFiltersClicked()
{
	OBSBasic *main = OBSBasic::Get();
	QMetaObject::invokeMethod(main, "on_sourceFiltersButton_clicked");
}

void SourceFocusPill::OnPropertiesClicked()
{
	OBSBasic *main = OBSBasic::Get();
	QMetaObject::invokeMethod(main, "on_sourcePropertiesButton_clicked");
}
