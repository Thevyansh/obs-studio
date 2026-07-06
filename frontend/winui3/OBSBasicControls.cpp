#include "OBSBasicControls.hpp"
#include "OBSBasic.hpp"
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Controls.Primitives.h>
#include <winrt/Microsoft.UI.Xaml.Media.h>
#include <winrt/Windows.UI.Text.h>
#include <cstdio>

using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Controls;
using namespace Microsoft::UI::Xaml::Media;
using namespace Windows::UI::Text;

void OBSBasicControls::Init(StackPanel const& parentPanel, std::shared_ptr<OBSBasic> const& basicWindow) {
	TextBlock controlsHeader = TextBlock();
	controlsHeader.Text(L"Controls");
	controlsHeader.FontSize(13);
	controlsHeader.FontWeight(FontWeights::SemiBold());
	controlsHeader.Foreground(SolidColorBrush(winrt::Windows::UI::Color{ 255, 139, 142, 159 }));
	parentPanel.Children().Append(controlsHeader);

	startStreamButton = Button();
	startStreamButton.Content(winrt::box_value(L"Start Streaming"));
	startStreamButton.HorizontalAlignment(HorizontalAlignment::Stretch);
	startStreamButton.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 45, 48, 67 }));
	startStreamButton.CornerRadius(CornerRadius{ 4, 4, 4, 4 });
	parentPanel.Children().Append(startStreamButton);

	startRecordButton = Button();
	startRecordButton.Content(winrt::box_value(L"Start Recording"));
	startRecordButton.HorizontalAlignment(HorizontalAlignment::Stretch);
	startRecordButton.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 45, 48, 67 }));
	startRecordButton.CornerRadius(CornerRadius{ 4, 4, 4, 4 });
	parentPanel.Children().Append(startRecordButton);

	startVirtualCamButton = Button();
	startVirtualCamButton.Content(winrt::box_value(L"Start Virtual Camera"));
	startVirtualCamButton.HorizontalAlignment(HorizontalAlignment::Stretch);
	startVirtualCamButton.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 45, 48, 67 }));
	startVirtualCamButton.CornerRadius(CornerRadius{ 4, 4, 4, 4 });
	parentPanel.Children().Append(startVirtualCamButton);

	Button settingsButton = Button();
	settingsButton.Content(winrt::box_value(L"Settings"));
	settingsButton.HorizontalAlignment(HorizontalAlignment::Stretch);
	settingsButton.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 45, 48, 67 }));
	settingsButton.CornerRadius(CornerRadius{ 4, 4, 4, 4 });
	parentPanel.Children().Append(settingsButton);

	// Wire streaming toggle
	startStreamButton.Click([basicWindow](winrt::Windows::Foundation::IInspectable const&, RoutedEventArgs const&) {
		basicWindow->is_streaming = !basicWindow->is_streaming;
		basicWindow->UpdateControlsVisuals();
		if (basicWindow->is_streaming) {
			printf("[WinUI3 OBS] Starting stream output...\n");
		} else {
			printf("[WinUI3 OBS] Stopping stream output...\n");
		}
	});

	// Wire recording toggle
	startRecordButton.Click([basicWindow](winrt::Windows::Foundation::IInspectable const&, RoutedEventArgs const&) {
		basicWindow->is_recording = !basicWindow->is_recording;
		basicWindow->UpdateControlsVisuals();
		if (basicWindow->is_recording) {
			printf("[WinUI3 OBS] Starting local recording...\n");
		} else {
			printf("[WinUI3 OBS] Stopping local recording...\n");
		}
	});

	// Wire virtual camera toggle
	startVirtualCamButton.Click([basicWindow](winrt::Windows::Foundation::IInspectable const&, RoutedEventArgs const&) {
		basicWindow->is_vcam = !basicWindow->is_vcam;
		basicWindow->UpdateControlsVisuals();
		if (basicWindow->is_vcam) {
			printf("[WinUI3 OBS] Starting virtual camera...\n");
		} else {
			printf("[WinUI3 OBS] Stopping virtual camera...\n");
		}
	});

	// Wire Settings open drawer
	settingsButton.Click([basicWindow](winrt::Windows::Foundation::IInspectable const&, RoutedEventArgs const&) {
		printf("[WinUI3 OBS] Opening Settings panel...\n");
		if (basicWindow->sidebarPanel && basicWindow->settingsPanel) {
			basicWindow->sidebarPanel.Visibility(Visibility::Collapsed);
			basicWindow->settingsPanel.Visibility(Visibility::Visible);
		}
	});
}
