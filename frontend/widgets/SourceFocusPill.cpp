#include "SourceFocusPill.hpp"
#include "OBSBasicPreview.hpp"
#include "OBSBasic.hpp"

#include <QHBoxLayout>
#include <QPushButton>
#include <QComboBox>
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
	subPanel = new CornersSubPanel(this, parent);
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
	sep1 = new QFrame(this);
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
	sep2 = new QFrame(this);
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

	// Photoshop Crop Controls
	cropCancelButton = new QPushButton(this);
	cropCancelButton->setToolTip(QTStr("Cancel"));
	cropCancelButton->setIcon(QIcon(":/res/images/close.svg"));
	layout->addWidget(cropCancelButton);

	cropCommitButton = new QPushButton(this);
	cropCommitButton->setToolTip(QTStr("Commit"));
	cropCommitButton->setText("✔");
	cropCommitButton->setStyleSheet("font-weight: bold; font-size: 16px; color: #4CAF50;");
	layout->addWidget(cropCommitButton);

	cropAspectComboBox = new QComboBox(this);
	cropAspectComboBox->setToolTip(QTStr("Aspect Ratio"));
	cropAspectComboBox->addItems({QTStr("Free"), "1:1", "16:9", "4:3"});
	cropAspectComboBox->setStyleSheet(
		"QComboBox {"
		"  background-color: rgba(255, 255, 255, 15);"
		"  color: white;"
		"  border: 1px solid rgba(255, 255, 255, 30);"
		"  border-radius: 4px;"
		"  padding: 2px 6px;"
		"  min-width: 60px;"
		"}"
		"QComboBox::drop-down {"
		"  border: none;"
		"}"
		"QComboBox QAbstractItemView {"
		"  background-color: rgb(28, 28, 30);"
		"  color: white;"
		"  selection-background-color: rgba(255, 255, 255, 30);"
		"}"
	);
	layout->addWidget(cropAspectComboBox);

	cropResetButton = new QPushButton(this);
	cropResetButton->setToolTip(QTStr("Reset"));
	cropResetButton->setIcon(QIcon(":/res/images/refresh.svg"));
	layout->addWidget(cropResetButton);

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

	connect(cropCancelButton, &QPushButton::clicked, this, &SourceFocusPill::OnCropCancel);
	connect(cropCommitButton, &QPushButton::clicked, this, &SourceFocusPill::OnCropCommit);
	connect(cropAspectComboBox, qOverload<int>(&QComboBox::currentIndexChanged), this, &SourceFocusPill::OnCropAspectChanged);
	connect(cropResetButton, &QPushButton::clicked, this, &SourceFocusPill::OnCropReset);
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

	bool cropMode = preview->persistentCropMode;

	lockButton->setVisible(!cropMode);
	visibilityButton->setVisible(!cropMode);
	cropButton->setVisible(!cropMode);
	rotateButton->setVisible(!cropMode);
	cornersButton->setVisible(!cropMode);
	filtersButton->setVisible(!cropMode);
	propertiesButton->setVisible(!cropMode);
	if (sep1) sep1->setVisible(!cropMode);
	if (sep2) sep2->setVisible(!cropMode);

	cropCancelButton->setVisible(cropMode);
	cropCommitButton->setVisible(cropMode);
	cropAspectComboBox->setVisible(cropMode);
	cropResetButton->setVisible(cropMode);

	if (cropMode) {
		cropAspectComboBox->setCurrentIndex(preview->cropAspectIndex);
	}

	adjustSize();

	if (subPanel) {
		subPanel->UpdateState(item);
		if (preview->persistentCornersMode && isVisible && !isLocked && !cropMode) {
			subPanel->UpdatePosition();
			subPanel->show();
		} else {
			subPanel->hide();
		}
	}

	show();
}

void SourceFocusPill::OnLockToggled()
{
	if (!currentItem) return;

	bool locked = lockButton->isChecked();

	OBSBasic *main = OBSBasic::Get();
	obs_scene_t *scene = main->GetCurrentScene();
	OBSDataAutoRelease undo_data = obs_scene_save_transform_states(scene, true);

	obs_sceneitem_set_locked(currentItem, locked);

	OBSDataAutoRelease redo_data = obs_scene_save_transform_states(scene, true);

	auto undo_redo = [](const std::string &data) {
		obs_scene_load_transform_states(data.c_str());
		OBSBasicPreview::Get()->update();
		OBSBasicPreview::Get()->UpdateFocusPill();
	};
	main->undo_s.add_action(
		QTStr(locked ? "Undo.Lock" : "Undo.Unlock"),
		undo_redo, undo_redo,
		obs_data_get_json(undo_data),
		obs_data_get_json(redo_data));

	preview->update();
}

void SourceFocusPill::OnVisibilityToggled()
{
	if (!currentItem) return;

	bool visible = !visibilityButton->isChecked();

	OBSBasic *main = OBSBasic::Get();
	obs_scene_t *scene = main->GetCurrentScene();
	OBSDataAutoRelease undo_data = obs_scene_save_transform_states(scene, true);

	obs_sceneitem_set_visible(currentItem, visible);

	OBSDataAutoRelease redo_data = obs_scene_save_transform_states(scene, true);

	auto undo_redo = [](const std::string &data) {
		obs_scene_load_transform_states(data.c_str());
		OBSBasicPreview::Get()->update();
		OBSBasicPreview::Get()->UpdateFocusPill();
	};
	main->undo_s.add_action(
		QTStr(visible ? "Undo.ShowSceneItem" : "Undo.HideSceneItem"),
		undo_redo, undo_redo,
		obs_data_get_json(undo_data),
		obs_data_get_json(redo_data));

	preview->update();
}

void SourceFocusPill::OnCropToggled()
{
	if (!currentItem) return;

	preview->SetPersistentCropMode(cropButton->isChecked());
}

void SourceFocusPill::OnCropCancel()
{
	preview->CancelCrop();
}

void SourceFocusPill::OnCropCommit()
{
	preview->CommitCrop();
}

void SourceFocusPill::OnCropAspectChanged(int index)
{
	preview->cropAspectIndex = index;
}

void SourceFocusPill::OnCropReset()
{
	preview->ResetCropFilter();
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

	if (subPanel) {
		subPanel->UpdateState(currentItem);
		if (preview->persistentCornersMode) {
			subPanel->UpdatePosition();
			subPanel->show();
		} else {
			subPanel->hide();
		}
	}

	preview->update();
}

void SourceFocusPill::OnCornersContextMenu(const QPoint &pos)
{
	// Context menu is replaced by CornersSubPanel, but we keep the empty signature
	// to avoid modifying other calls if any.
	UNUSED_PARAMETER(pos);
}

CornersSubPanel::CornersSubPanel(SourceFocusPill *parent, OBSBasicPreview *preview_)
	: QWidget(parent, Qt::Tool | Qt::FramelessWindowHint), pill(parent), preview(preview_)
{
	setObjectName("CornersSubPanel");
	setAttribute(Qt::WA_TranslucentBackground);
	setAttribute(Qt::WA_ShowWithoutActivating);
	setFocusPolicy(Qt::NoFocus);

	QHBoxLayout *layout = new QHBoxLayout(this);
	layout->setContentsMargins(4, 3, 4, 3);
	layout->setSpacing(4);

	setStyleSheet(
		"QWidget#CornersSubPanel {"
		"  background-color: rgba(20, 20, 20, 230);"
		"  border: 1px solid rgba(255, 255, 255, 30);"
		"  border-radius: 6px;"
		"}"
		"QPushButton {"
		"  background-color: transparent;"
		"  border: none;"
		"  border-radius: 4px;"
		"  padding: 4px;"
		"  min-width: 20px;"
		"  min-height: 20px;"
		"}"
		"QPushButton:hover {"
		"  background-color: rgba(255, 255, 255, 25);"
		"}"
		"QPushButton:checked {"
		"  background-color: rgba(255, 255, 255, 40);"
		"}"
	);

	toggleButton = new QPushButton(this);
	toggleButton->setCheckable(true);
	toggleButton->setToolTip(QTStr("Toggle Rounded Corners"));
	toggleButton->setIcon(QIcon(":/res/images/visible_white.svg"));
	layout->addWidget(toggleButton);

	removeButton = new QPushButton(this);
	removeButton->setToolTip(QTStr("Remove Rounded Corners"));
	removeButton->setIcon(QIcon(":/res/images/trash_white.svg"));
	layout->addWidget(removeButton);

	setLayout(layout);
	adjustSize();

	connect(toggleButton, &QPushButton::clicked, this, &CornersSubPanel::OnToggleToggled);
	connect(removeButton, &QPushButton::clicked, this, &CornersSubPanel::OnRemoveClicked);
}

CornersSubPanel::~CornersSubPanel() {}

void CornersSubPanel::paintEvent(QPaintEvent *)
{
	QStyleOption opt;
	opt.initFrom(this);
	QPainter p(this);
	style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);
}

void CornersSubPanel::UpdateState(obs_sceneitem_t *item)
{
	currentItem = item;
	if (!item) return;

	obs_source_t *source = obs_sceneitem_get_source(item);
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

	if (data.found) {
		bool enabled = obs_source_enabled(data.found);
		toggleButton->setChecked(enabled);
		toggleButton->setIcon(QIcon(enabled ? ":/res/images/visible_white.svg" : ":/res/images/invisible_white.svg"));
		toggleButton->setToolTip(enabled ? QTStr("Turn Off Rounded Corners") : QTStr("Turn On Rounded Corners"));
	}
}

void CornersSubPanel::UpdatePosition()
{
	if (!pill || !pill->isVisible()) return;

	QPoint btnPos = pill->cornersButton->mapToGlobal(QPoint(0, pill->cornersButton->height()));
	int x = btnPos.x() + (pill->cornersButton->width() - width()) / 2;
	int y = btnPos.y() + 4;

	move(x, y);
}

void CornersSubPanel::OnToggleToggled()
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

	if (data.found) {
		bool enabled = obs_source_enabled(data.found);
		obs_source_set_enabled(data.found, !enabled);
		
		toggleButton->setChecked(!enabled);
		toggleButton->setIcon(QIcon(!enabled ? ":/res/images/visible_white.svg" : ":/res/images/invisible_white.svg"));
		toggleButton->setToolTip(!enabled ? QTStr("Turn Off Rounded Corners") : QTStr("Turn On Rounded Corners"));

		// Register Undo/Redo Action
		const char *filter_uuid = obs_source_get_uuid(data.found);
		OBSBasic *main = OBSBasic::Get();
		
		auto undo_redo = [](const std::string &uuid, bool val) {
			OBSSourceAutoRelease filter = obs_get_source_by_uuid(uuid.c_str());
			if (filter) {
				obs_source_set_enabled(filter, val);
			}
			OBSBasicPreview *preview = OBSBasicPreview::Get();
			if (preview) {
				preview->update();
				preview->UpdateFocusPill();
			}
		};
		main->undo_s.add_action(
			QTStr(!enabled ? "Undo.ShowSceneItem" : "Undo.HideSceneItem"),
			std::bind(undo_redo, std::placeholders::_1, enabled),
			std::bind(undo_redo, std::placeholders::_1, !enabled),
			filter_uuid, filter_uuid);
	}

	preview->update();
}

void CornersSubPanel::OnRemoveClicked()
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

	if (data.found) {
		const char *source_uuid = obs_source_get_uuid(source);
		const char *filter_name = obs_source_get_name(data.found);
		obs_data_t *settings = obs_source_get_settings(data.found);
		std::string settings_json(obs_data_get_json(settings));
		obs_data_release(settings);

		auto undo_action = [](const std::string &suuid, const std::string &fname, const std::string &sjson) {
			OBSSourceAutoRelease src = obs_get_source_by_uuid(suuid.c_str());
			if (src) {
				OBSDataAutoRelease setts = obs_data_create_from_json(sjson.c_str());
				obs_source_t *filt = obs_source_create("rounded_corners_filter", fname.c_str(), setts, nullptr);
				if (filt) {
					obs_source_filter_add(src, filt);
					obs_source_release(filt);
				}
			}
			OBSBasicPreview *preview = OBSBasicPreview::Get();
			if (preview) {
				preview->update();
				preview->UpdateFocusPill();
			}
		};

		auto redo_action = [](const std::string &suuid) {
			OBSSourceAutoRelease src = obs_get_source_by_uuid(suuid.c_str());
			if (src) {
				struct FindData {
					obs_source_t *found;
				} d = {nullptr};
				obs_source_enum_filters(src, [](obs_source_t *, obs_source_t *filter, void *p) {
					if (strcmp(obs_source_get_unversioned_id(filter), "rounded_corners_filter") == 0) {
						((FindData*)p)->found = filter;
					}
				}, &d);
				if (d.found) {
					obs_source_filter_remove(src, d.found);
				}
			}
			OBSBasicPreview *preview = OBSBasicPreview::Get();
			if (preview) {
				preview->update();
				preview->UpdateFocusPill();
			}
		};

		OBSBasic *main = OBSBasic::Get();
		main->undo_s.add_action(
			QTStr("Undo.Delete").arg(filter_name),
			std::bind(undo_action, std::placeholders::_1, std::string(filter_name), settings_json),
			std::bind(redo_action, std::placeholders::_1),
			source_uuid, source_uuid);

		obs_source_filter_remove(source, data.found);
	}

	preview->persistentCornersMode = false;
	pill->cornersButton->setChecked(false);
	hide();

	preview->update();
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
