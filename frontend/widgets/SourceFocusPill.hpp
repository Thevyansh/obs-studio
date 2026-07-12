#pragma once

#include <QWidget>
#include <QPointer>
#include <obs.hpp>

class QPushButton;
class QComboBox;
class QFrame;
class OBSBasicPreview;

class SourceFocusPill : public QWidget {
	Q_OBJECT
	friend class CornersSubPanel;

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
	void OnCropCancel();
	void OnCropCommit();
	void OnCropAspectChanged(int index);
	void OnCropReset();

private:
	OBSBasicPreview *preview;
	obs_sceneitem_t *currentItem = nullptr;
	CornersSubPanel *subPanel = nullptr;

	QPushButton *lockButton = nullptr;
	QPushButton *visibilityButton = nullptr;
	QPushButton *cropButton = nullptr;
	QPushButton *rotateButton = nullptr;
	QPushButton *cornersButton = nullptr;
	QPushButton *filtersButton = nullptr;
	QPushButton *propertiesButton = nullptr;

	QFrame *sep1 = nullptr;
	QFrame *sep2 = nullptr;

	QPushButton *cropCancelButton = nullptr;
	QPushButton *cropCommitButton = nullptr;
	QComboBox *cropAspectComboBox = nullptr;
	QPushButton *cropResetButton = nullptr;
};

class CornersSubPanel : public QWidget {
	Q_OBJECT

public:
	explicit CornersSubPanel(SourceFocusPill *parent, OBSBasicPreview *preview);
	~CornersSubPanel();

	void UpdatePosition();
	void UpdateState(obs_sceneitem_t *item);

protected:
	virtual void paintEvent(QPaintEvent *event) override;

private slots:
	void OnToggleToggled();
	void OnRemoveClicked();

private:
	SourceFocusPill *pill;
	OBSBasicPreview *preview;
	obs_sceneitem_t *currentItem = nullptr;

	QPushButton *toggleButton = nullptr;
	QPushButton *removeButton = nullptr;
};
