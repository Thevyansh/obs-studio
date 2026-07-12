#include "OBSBasicSettings.hpp"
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

void OBSBasicSettings::Init(StackPanel const& parentPanel, std::shared_ptr<OBSBasic> const& basicWindow) {
	TextBlock settingsTitle = TextBlock();
	settingsTitle.Text(L"Settings");
	settingsTitle.FontSize(20);
	settingsTitle.FontWeight(FontWeights::SemiBold());

	TextBlock videoSettingsHeader = TextBlock();
	videoSettingsHeader.Text(L"Video Settings");
	videoSettingsHeader.FontSize(14);
	videoSettingsHeader.FontWeight(FontWeights::SemiBold());
	videoSettingsHeader.Foreground(SolidColorBrush(winrt::Windows::UI::Color{ 255, 139, 142, 159 }));

	TextBlock baseResText = TextBlock();
	baseResText.Text(L"Base Resolution: 1920x1080");
	baseResText.FontSize(11);

	TextBlock outputResText = TextBlock();
	outputResText.Text(L"Output Resolution: 1280x720");
	outputResText.FontSize(11);

	TextBlock fpsText = TextBlock();
	fpsText.Text(L"FPS Target: 30");
	fpsText.FontSize(11);

	TextBlock outputSettingsHeader = TextBlock();
	outputSettingsHeader.Text(L"Output Settings");
	outputSettingsHeader.FontSize(14);
	outputSettingsHeader.FontWeight(FontWeights::SemiBold());
	outputSettingsHeader.Foreground(SolidColorBrush(winrt::Windows::UI::Color{ 255, 139, 142, 159 }));

	TextBlock encoderText = TextBlock();
	encoderText.Text(L"Video Encoder: x264 (Software)");
	encoderText.FontSize(11);

	TextBlock audioBitrateText = TextBlock();
	audioBitrateText.Text(L"Audio Bitrate: 160 kbps");
	audioBitrateText.FontSize(11);

	Button settingsBackButton = Button();
	settingsBackButton.Content(winrt::box_value(L"Back to Controls"));
	settingsBackButton.HorizontalAlignment(HorizontalAlignment::Stretch);
	settingsBackButton.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 45, 48, 67 }));
	settingsBackButton.CornerRadius(CornerRadius{ 4, 4, 4, 4 });

	parentPanel.Children().Append(settingsTitle);
	parentPanel.Children().Append(videoSettingsHeader);
	parentPanel.Children().Append(baseResText);
	parentPanel.Children().Append(outputResText);
	parentPanel.Children().Append(fpsText);
	parentPanel.Children().Append(outputSettingsHeader);
	parentPanel.Children().Append(encoderText);
	parentPanel.Children().Append(audioBitrateText);
	parentPanel.Children().Append(settingsBackButton);

	settingsBackButton.Click([basicWindow](winrt::Windows::Foundation::IInspectable const&, RoutedEventArgs const&) {
		printf("[WinUI3 OBS] Closing Settings panel...\n");
		if (basicWindow->sidebarPanel && basicWindow->settingsPanel) {
			basicWindow->settingsPanel.Visibility(Visibility::Collapsed);
			basicWindow->sidebarPanel.Visibility(Visibility::Visible);
		}
	});
}
