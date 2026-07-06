#include "ModernDock.hpp"
#include <utility/ModernAnimations.hpp>
#include <QShowEvent>
#include <QStyle>
#include <QAbstractScrollArea>
#include <OBSApp.hpp>
#include <QTimer>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")
#endif

ModernDock::ModernDock(QWidget *parent) : OBSDock(parent)
{
	initModernDock();
}

ModernDock::ModernDock(const QString &title, QWidget *parent) : OBSDock(title, parent)
{
	initModernDock();
}

void ModernDock::initModernDock()
{
	setObjectName("ModernDock");
	setProperty("modern", true);
	setAttribute(Qt::WA_StyledBackground, true);

#ifdef _WIN32
	/* Pre-set translucent background so that every future HWND created
	 * for this widget (float, re-dock, float again …) starts with an
	 * alpha-capable surface.  The flag is harmless while the dock is
	 * embedded because it shares the main window's HWND. */
	bool enableAcrylic = config_get_bool(App()->GetUserConfig(), "Appearance", "EnableAcrylicBackdrop");
	if (enableAcrylic) {
		setAttribute(Qt::WA_TranslucentBackground, true);
	}
#endif

	connect(this, &QDockWidget::topLevelChanged, this, [this]() {
		/* Defer so the new HWND is fully realised after a
		 * reparent / float / dock transition. */
		QTimer::singleShot(50, this, &ModernDock::UpdateAcrylic);
	});
}

void ModernDock::showEvent(QShowEvent *event)
{
	if (widget()) {
		widget()->setAttribute(Qt::WA_StyledBackground, true);
	}
	OBSDock::showEvent(event);
	QTimer::singleShot(50, this, &ModernDock::UpdateAcrylic);
}

bool ModernDock::event(QEvent *e)
{
#ifdef _WIN32
	if (e->type() == QEvent::WinIdChange) {
		/* A new HWND was just assigned (happens on every
		 * float / re-dock cycle).  Schedule DWM attribute
		 * application for after the window is fully realised. */
		if (isFloating()) {
			QTimer::singleShot(50, this, &ModernDock::applyDwmAcrylic);
		}
	}
#endif
	return OBSDock::event(e);
}

/* ---- DWM helpers ---------------------------------------------------- */

void ModernDock::applyDwmAcrylic()
{
#ifdef _WIN32
	bool enableAcrylic = config_get_bool(App()->GetUserConfig(), "Appearance", "EnableAcrylicBackdrop");
	if (!isFloating() || !enableAcrylic)
		return;

	HWND hwnd = (HWND)winId();

	/* Dark title-bar chrome */
	BOOL dark = TRUE;
	DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));

	/* Extend the DWM frame across the entire client area. */
	MARGINS margins = {-1, -1, -1, -1};
	DwmExtendFrameIntoClientArea(hwnd, &margins);

	/* Request the Acrylic backdrop material. */
	DWORD backdrop = 3; // DWMSBT_TRANSIENTWINDOW (Acrylic)
	DwmSetWindowAttribute(hwnd, 38, &backdrop, sizeof(backdrop));

	/* Force a frame change so DWM re-evaluates the window. */
	SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
		     SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE |
			     SWP_NOZORDER | SWP_NOACTIVATE);

	/* DWM only renders the Acrylic backdrop once the window has
	 * received a non-client activation.  Floating docks that are
	 * created by restoreState() or undocking never receive a real
	 * WM_NCACTIVATE from the system because only the main window
	 * has focus.  Simulate one here so the very first frame shows
	 * the backdrop instead of an opaque grey surface. */
	DefWindowProc(hwnd, WM_NCACTIVATE, TRUE, 0);
#endif
}

void ModernDock::UpdateAcrylic()
{
#ifdef _WIN32
	bool enableAcrylic = config_get_bool(App()->GetUserConfig(), "Appearance", "EnableAcrylicBackdrop");
	if (isFloating() && enableAcrylic) {
		setAttribute(Qt::WA_TranslucentBackground, true);
		QPalette pal = palette();
		pal.setColor(QPalette::Window, QColor(0, 0, 0, 0));
		setPalette(pal);

		applyDwmAcrylic();
	} else {
		/* Only clear translucent background when acrylic is
		 * globally disabled.  If it is enabled we must keep
		 * the flag set so that any *future* HWND created for
		 * this dock already has an alpha-capable surface. */
		if (!enableAcrylic) {
			setAttribute(Qt::WA_TranslucentBackground, false);
		}
		setPalette(QPalette());
		if (isFloating()) {
			HWND hwnd = (HWND)winId();
			BOOL dark = TRUE;
			DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));

			MARGINS margins = {0, 0, 0, 0};
			DwmExtendFrameIntoClientArea(hwnd, &margins);
			DWORD backdrop = 1; // DWMSBT_NONE
			DwmSetWindowAttribute(hwnd, 38, &backdrop, sizeof(backdrop));
		}
	}
#endif

	int opacityPercentage = config_get_int(App()->GetUserConfig(), "Appearance", "DockOpacity");
	double opacity = opacityPercentage / 100.0;

	QString qss = QString(
		"ModernDock > QWidget { background: rgba(0, 0, 0, %1) !important; }"
		"ModernDock::title { background: rgba(0, 0, 0, %1) !important; }"
	).arg(opacity);

	setStyleSheet(qss);
	update();
}

bool ModernDock::nativeEvent(const QByteArray &eventType, void *message, qintptr *result)
{
#ifdef _WIN32
	MSG *msg = static_cast<MSG *>(message);
	if (msg->message == WM_NCACTIVATE) {
		*result = DefWindowProc(msg->hwnd, WM_NCACTIVATE, TRUE, 0);
		return true;
	}
#endif
	return QDockWidget::nativeEvent(eventType, message, result);
}
