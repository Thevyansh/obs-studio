#pragma once

#include <QWidget>
#include <QPushButton>
#include <QHBoxLayout>
#include <QPointer>
#include <QMenu>
#include <memory>
#include "ModernButton.hpp"

class OBSBasic;

class OBSControlsBar : public QWidget {
	Q_OBJECT

	OBSBasic *main;

	ModernButton *streamButton;
	ModernButton *recordButton;
	ModernButton *pauseRecordButton;
	ModernButton *replayBufferButton;
	ModernButton *virtualCamButton;
	ModernButton *studioModeButton;
	ModernButton *settingsButton;

	std::unique_ptr<QMenu> streamButtonMenu;
	QPointer<QAction> startStreamAction;
	QPointer<QAction> stopStreamAction;

	friend class OBSBasic;

private slots:
	void StreamingPreparing();
	void StreamingStarting(bool broadcastAutoStart);
	void StreamingStarted(bool withDelay);
	void StreamingStopping();
	void StreamingStopped(bool withDelay);

	void RecordingStarted(bool pausable);
	void RecordingPaused();
	void RecordingUnpaused();
	void RecordingStopping();
	void RecordingStopped();

	void ReplayBufferStarted();
	void ReplayBufferStopping();
	void ReplayBufferStopped();

	void VirtualCamStarted();
	void VirtualCamStopped();

	void UpdateStudioModeState(bool enabled);
	void EnableReplayBufferButtons(bool enabled);
	void EnableVirtualCamButtons();

protected:
	void paintEvent(QPaintEvent *event) override;

public:
	OBSControlsBar(OBSBasic *main);
	virtual ~OBSControlsBar() = default;
};
