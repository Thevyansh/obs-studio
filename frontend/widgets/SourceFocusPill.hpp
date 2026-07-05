#pragma once

#include <QWidget>
#include <QPointer>
#include <obs.hpp>

class QPushButton;
class OBSBasicPreview;

class SourceFocusPill : public QWidget {
	Q_OBJECT

public:
	explicit SourceFocusPill(OBSBasicPreview *parent);
	~SourceFocusPill();

	void UpdateState(obs_sceneitem_t *item);

protected:
	virtual void paintEvent(QPaintEvent *event) override;

private slots:
	void OnLockToggled();
	void OnVisibilityToggled();
	void OnCropToggled();
	void OnRotateClicked();
	void OnCornersToggled();
	void OnCornersContextMenu(const QPoint &pos);
	void OnFiltersClicked();
	void OnPropertiesClicked();

private:
	OBSBasicPreview *preview;
	obs_sceneitem_t *currentItem = nullptr;

	QPushButton *lockButton = nullptr;
	QPushButton *visibilityButton = nullptr;
	QPushButton *cropButton = nullptr;
	QPushButton *rotateButton = nullptr;
	QPushButton *cornersButton = nullptr;
	QPushButton *filtersButton = nullptr;
	QPushButton *propertiesButton = nullptr;
};
