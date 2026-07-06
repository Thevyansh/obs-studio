#include "OBSControlsBar.hpp"
#include "OBSBasic.hpp"
#include "qt-wrappers.hpp"

#include <QHBoxLayout>
#include <QIcon>
#include <QStyle>
#include <QPainter>
#include <QPaintEvent>

OBSControlsBar::OBSControlsBar(OBSBasic *main_) : QWidget(main_), main(main_)
{
	setObjectName("OBSControlsBar");
	setFixedHeight(52);

	QHBoxLayout *layout = new QHBoxLayout(this);
	layout->setContentsMargins(12, 6, 12, 6);
	layout->setSpacing(10);

	// Left Section: Streaming, Recording, Replay Buffer, Virtual Camera
	QHBoxLayout *leftLayout = new QHBoxLayout();
	leftLayout->setContentsMargins(0, 0, 0, 0);
	leftLayout->setSpacing(10);

	streamButton = new ModernButton(this);
	streamButton->setObjectName("streamButton");
	streamButton->setIcon(QIcon(":/res/images/streaming-inactive.svg"));
	streamButton->setFixedSize(40, 40);
	streamButton->setIconSize(QSize(20, 20));
	streamButton->setToolTip(QTStr("Basic.Main.StartStreaming"));
	leftLayout->addWidget(streamButton);

	streamButtonMenu.reset(new QMenu(this));
	startStreamAction = streamButtonMenu->addAction(QTStr("Basic.Main.StartStreaming"));
	stopStreamAction = streamButtonMenu->addAction(QTStr("Basic.Main.StopStreaming"));
	QAction *forceStopStreamAction = streamButtonMenu->addAction(QTStr("Basic.Main.ForceStopStreaming"));

	recordButton = new ModernButton(this);
	recordButton->setObjectName("recordButton");
	recordButton->setIcon(QIcon(":/res/images/recording-inactive.svg"));
	recordButton->setFixedSize(40, 40);
	recordButton->setIconSize(QSize(20, 20));
	recordButton->setToolTip(QTStr("Basic.Main.StartRecording"));
	leftLayout->addWidget(recordButton);

	pauseRecordButton = new ModernButton(this);
	pauseRecordButton->setObjectName("pauseRecordButton");
	pauseRecordButton->setIcon(QIcon(":/res/images/recording-pause-inactive.svg"));
	pauseRecordButton->setFixedSize(40, 40);
	pauseRecordButton->setIconSize(QSize(20, 20));
	pauseRecordButton->setToolTip(QTStr("Basic.Main.PauseRecording"));
	pauseRecordButton->setVisible(false);
	leftLayout->addWidget(pauseRecordButton);

	replayBufferButton = new ModernButton(this);
	replayBufferButton->setObjectName("replayBufferButton");
	replayBufferButton->setIcon(QIcon(":/res/images/save.svg"));
	replayBufferButton->setFixedSize(40, 40);
	replayBufferButton->setIconSize(QSize(20, 20));
	replayBufferButton->setToolTip(QTStr("Basic.Main.StartReplayBuffer"));
	replayBufferButton->setVisible(false);
	leftLayout->addWidget(replayBufferButton);

	virtualCamButton = new ModernButton(this);
	virtualCamButton->setObjectName("virtualCamButton");
	virtualCamButton->setIcon(QIcon(":/res/images/sources/camera.svg"));
	virtualCamButton->setFixedSize(40, 40);
	virtualCamButton->setIconSize(QSize(20, 20));
	virtualCamButton->setToolTip(QTStr("Basic.Main.StartVirtualCam"));
	leftLayout->addWidget(virtualCamButton);

	layout->addLayout(leftLayout);

	// Spacer in the middle
	layout->addStretch(1);

	// Right Section: Studio Mode, Settings
	QHBoxLayout *rightLayout = new QHBoxLayout();
	rightLayout->setContentsMargins(0, 0, 0, 0);
	rightLayout->setSpacing(10);

	studioModeButton = new ModernButton(this);
	studioModeButton->setObjectName("modeSwitch"); // Keep "modeSwitch" for theme compatibility
	studioModeButton->setIcon(QIcon(":/res/images/layout-horizontal.svg"));
	studioModeButton->setFixedSize(40, 40);
	studioModeButton->setIconSize(QSize(20, 20));
	studioModeButton->setToolTip(QTStr("Basic.Main.StudioMode"));
	rightLayout->addWidget(studioModeButton);

	settingsButton = new ModernButton(this);
	settingsButton->setObjectName("settingsButton");
	settingsButton->setVariant(ModernButton::Variant::Ghost);
	settingsButton->setIcon(QIcon(":/res/images/cogs.svg"));
	settingsButton->setFixedSize(40, 40);
	settingsButton->setIconSize(QSize(20, 20));
	settingsButton->setToolTip(QTStr("Basic.Settings"));
	rightLayout->addWidget(settingsButton);

	layout->addLayout(rightLayout);

	// Connections to OBSBasic actions
	connect(streamButton, &QPushButton::clicked, main, &OBSBasic::StreamActionTriggered);
	connect(startStreamAction.get(), &QAction::triggered, main, &OBSBasic::StartStreaming);
	connect(stopStreamAction.get(), &QAction::triggered, main, &OBSBasic::StopStreaming);
	connect(forceStopStreamAction, &QAction::triggered, main, &OBSBasic::ForceStopStreaming);

	connect(recordButton, &QPushButton::clicked, main, &OBSBasic::RecordActionTriggered);
	connect(pauseRecordButton, &QPushButton::clicked, main, &OBSBasic::RecordPauseToggled);

	connect(replayBufferButton, &QPushButton::clicked, main, &OBSBasic::ReplayBufferActionTriggered);

	connect(virtualCamButton, &QPushButton::clicked, main, &OBSBasic::VirtualCamActionTriggered);
	connect(studioModeButton, &QPushButton::clicked, main, &OBSBasic::TogglePreviewProgramMode);
	connect(settingsButton, &QPushButton::clicked, main, &OBSBasic::on_action_Settings_triggered);

	// Status update connections from OBSBasic
	connect(main, &OBSBasic::StreamingPreparing, this, &OBSControlsBar::StreamingPreparing);
	connect(main, &OBSBasic::StreamingStarting, this, &OBSControlsBar::StreamingStarting);
	connect(main, &OBSBasic::StreamingStarted, this, &OBSControlsBar::StreamingStarted);
	connect(main, &OBSBasic::StreamingStopping, this, &OBSControlsBar::StreamingStopping);
	connect(main, &OBSBasic::StreamingStopped, this, &OBSControlsBar::StreamingStopped);

	connect(main, &OBSBasic::RecordingStarted, this, &OBSControlsBar::RecordingStarted);
	connect(main, &OBSBasic::RecordingPaused, this, &OBSControlsBar::RecordingPaused);
	connect(main, &OBSBasic::RecordingUnpaused, this, &OBSControlsBar::RecordingUnpaused);
	connect(main, &OBSBasic::RecordingStopping, this, &OBSControlsBar::RecordingStopping);
	connect(main, &OBSBasic::RecordingStopped, this, &OBSControlsBar::RecordingStopped);

	connect(main, &OBSBasic::ReplayBufStarted, this, &OBSControlsBar::ReplayBufferStarted);
	connect(main, &OBSBasic::ReplayBufStopping, this, &OBSControlsBar::ReplayBufferStopping);
	connect(main, &OBSBasic::ReplayBufStopped, this, &OBSControlsBar::ReplayBufferStopped);

	connect(main, &OBSBasic::VirtualCamStarted, this, &OBSControlsBar::VirtualCamStarted);
	connect(main, &OBSBasic::VirtualCamStopped, this, &OBSControlsBar::VirtualCamStopped);

	connect(main, &OBSBasic::PreviewProgramModeChanged, this, &OBSControlsBar::UpdateStudioModeState);
	connect(main, &OBSBasic::ReplayBufEnabled, this, &OBSControlsBar::EnableReplayBufferButtons);
	connect(main, &OBSBasic::VirtualCamEnabled, this, &OBSControlsBar::EnableVirtualCamButtons);
}

// --- OBS Basic state slots ---

void OBSControlsBar::StreamingPreparing()
{
	streamButton->setEnabled(false);
	streamButton->setToolTip(QTStr("Basic.Main.PreparingStream"));
}

void OBSControlsBar::StreamingStarting(bool broadcastAutoStart)
{
	streamButton->setToolTip(QTStr("Basic.Main.Connecting"));
	UNUSED_PARAMETER(broadcastAutoStart);
}

void OBSControlsBar::StreamingStarted(bool withDelay)
{
	streamButton->setEnabled(true);
	streamButton->setProperty("state-active", true);
	streamButton->style()->unpolish(streamButton);
	streamButton->style()->polish(streamButton);

	streamButton->setToolTip(QTStr("Basic.Main.StopStreaming"));
	streamButton->setIcon(QIcon(":/res/images/streaming-active.svg"));

	if (withDelay) {
		streamButton->setMenu(streamButtonMenu.get());
		startStreamAction->setVisible(false);
		stopStreamAction->setVisible(true);
	}
}

void OBSControlsBar::StreamingStopping()
{
	streamButton->setToolTip(QTStr("Basic.Main.StoppingStreaming"));
}

void OBSControlsBar::StreamingStopped(bool withDelay)
{
	streamButton->setEnabled(true);
	streamButton->setProperty("state-active", false);
	streamButton->style()->unpolish(streamButton);
	streamButton->style()->polish(streamButton);

	streamButton->setToolTip(QTStr("Basic.Main.StartStreaming"));
	streamButton->setIcon(QIcon(":/res/images/streaming-inactive.svg"));

	if (withDelay) {
		if (!streamButton->menu()) {
			streamButton->setMenu(streamButtonMenu.get());
		}
		startStreamAction->setVisible(true);
		stopStreamAction->setVisible(false);
	}
}

void OBSControlsBar::RecordingStarted(bool pausable)
{
	recordButton->setProperty("state-active", true);
	recordButton->style()->unpolish(recordButton);
	recordButton->style()->polish(recordButton);

	recordButton->setToolTip(QTStr("Basic.Main.StopRecording"));
	recordButton->setIcon(QIcon(":/res/images/recording-active.svg"));

	pauseRecordButton->setVisible(pausable);
	pauseRecordButton->setEnabled(true);
	pauseRecordButton->setIcon(QIcon(":/res/images/recording-pause.svg"));
}

void OBSControlsBar::RecordingPaused()
{
	pauseRecordButton->setIcon(QIcon(":/res/images/recording-pause-inactive.svg"));
	pauseRecordButton->setToolTip(QTStr("Basic.Main.UnpauseRecording"));
}

void OBSControlsBar::RecordingUnpaused()
{
	pauseRecordButton->setIcon(QIcon(":/res/images/recording-pause.svg"));
	pauseRecordButton->setToolTip(QTStr("Basic.Main.PauseRecording"));
}

void OBSControlsBar::RecordingStopping()
{
	recordButton->setToolTip(QTStr("Basic.Main.StoppingRecording"));
	pauseRecordButton->setEnabled(false);
}

void OBSControlsBar::RecordingStopped()
{
	recordButton->setProperty("state-active", false);
	recordButton->style()->unpolish(recordButton);
	recordButton->style()->polish(recordButton);

	recordButton->setToolTip(QTStr("Basic.Main.StartRecording"));
	recordButton->setIcon(QIcon(":/res/images/recording-inactive.svg"));

	pauseRecordButton->setVisible(false);
}

void OBSControlsBar::ReplayBufferStarted()
{
	replayBufferButton->setProperty("state-active", true);
	replayBufferButton->style()->unpolish(replayBufferButton);
	replayBufferButton->style()->polish(replayBufferButton);
	replayBufferButton->setToolTip(QTStr("Basic.Main.StopReplayBuffer"));
}

void OBSControlsBar::ReplayBufferStopping()
{
	replayBufferButton->setToolTip(QTStr("Basic.Main.StoppingReplayBuffer"));
}

void OBSControlsBar::ReplayBufferStopped()
{
	replayBufferButton->setProperty("state-active", false);
	replayBufferButton->style()->unpolish(replayBufferButton);
	replayBufferButton->style()->polish(replayBufferButton);
	replayBufferButton->setToolTip(QTStr("Basic.Main.StartReplayBuffer"));
}

void OBSControlsBar::VirtualCamStarted()
{
	virtualCamButton->setProperty("state-active", true);
	virtualCamButton->style()->unpolish(virtualCamButton);
	virtualCamButton->style()->polish(virtualCamButton);
	virtualCamButton->setToolTip(QTStr("Basic.Main.StopVirtualCam"));
}

void OBSControlsBar::VirtualCamStopped()
{
	virtualCamButton->setProperty("state-active", false);
	virtualCamButton->style()->unpolish(virtualCamButton);
	virtualCamButton->style()->polish(virtualCamButton);
	virtualCamButton->setToolTip(QTStr("Basic.Main.StartVirtualCam"));
}

void OBSControlsBar::UpdateStudioModeState(bool enabled)
{
	studioModeButton->setProperty("state-active", enabled);
	studioModeButton->style()->unpolish(studioModeButton);
	studioModeButton->style()->polish(studioModeButton);
}

void OBSControlsBar::EnableReplayBufferButtons(bool enabled)
{
	replayBufferButton->setVisible(enabled);
}

void OBSControlsBar::EnableVirtualCamButtons()
{
	virtualCamButton->setVisible(true);
}

void OBSControlsBar::paintEvent(QPaintEvent *event)
{
	QWidget::paintEvent(event);

	QPainter painter(this);

	// Let the theme set a transparent background, but paint a very subtle top border for distinction
	QColor borderColor(255, 255, 255, 12);
	painter.setPen(borderColor);
	painter.drawLine(0, 0, width(), 0);
}
