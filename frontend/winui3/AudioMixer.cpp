#include "AudioMixer.hpp"
#include "OBSBasic.hpp"
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Controls.Primitives.h>
#include <winrt/Microsoft.UI.Xaml.Media.h>
#include <winrt/Windows.UI.Text.h>
#include <cmath>

using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Controls;
using namespace Microsoft::UI::Xaml::Media;
using namespace Windows::UI::Text;

AudioMixer::~AudioMixer() {
	Shutdown();
}

void AudioMixer::Shutdown() {
	if (audioTimer) {
		audioTimer.Stop();
		audioTimer = nullptr;
	}
	if (volmeter) {
		obs_volmeter_remove_callback(volmeter, AudioMixer::VolmeterCallback, this);
		obs_volmeter_destroy(volmeter);
		volmeter = nullptr;
	}
	if (desktop_audio_source) {
		obs_source_release(desktop_audio_source);
		desktop_audio_source = nullptr;
	}
}

void AudioMixer::Init(StackPanel const& parentPanel, std::shared_ptr<OBSBasic> const& basicWindow) {
	TextBlock audioHeader = TextBlock();
	audioHeader.Text(L"Audio Mixer");
	audioHeader.FontSize(13);
	audioHeader.FontWeight(FontWeights::SemiBold());
	audioHeader.Foreground(SolidColorBrush(winrt::Windows::UI::Color{ 255, 139, 142, 159 }));

	TextBlock audioSubHeader = TextBlock();
	audioSubHeader.Text(L"Desktop Audio");
	audioSubHeader.FontSize(11);
	audioSubHeader.Foreground(SolidColorBrush(winrt::Windows::UI::Color{ 255, 170, 173, 185 }));

	Grid meterContainer = Grid();
	meterContainer.Height(12);
	meterContainer.HorizontalAlignment(HorizontalAlignment::Stretch);

	Border meterBackgroundBorder = Border();
	meterBackgroundBorder.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 46, 48, 62 }));
	meterBackgroundBorder.Height(8);
	meterBackgroundBorder.CornerRadius(CornerRadius{ 4, 4, 4, 4 });
	meterBackgroundBorder.HorizontalAlignment(HorizontalAlignment::Stretch);

	meterFillBorder = Border();
	meterFillBorder.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 0, 210, 106 }));
	meterFillBorder.Height(8);
	meterFillBorder.CornerRadius(CornerRadius{ 4, 4, 4, 4 });
	meterFillBorder.HorizontalAlignment(HorizontalAlignment::Left);
	meterFillBorder.Width(0);

	meterContainer.Children().Append(meterBackgroundBorder);
	meterContainer.Children().Append(meterFillBorder);

	volumeLevelText = TextBlock();
	volumeLevelText.Text(L"Volume: 100%");
	volumeLevelText.FontSize(11);
	volumeLevelText.Foreground(SolidColorBrush(winrt::Windows::UI::Color{ 255, 170, 173, 185 }));

	StackPanel volButtonsPanel = StackPanel();
	volButtonsPanel.Orientation(Orientation::Horizontal);
	volButtonsPanel.Spacing(12);

	Button volDownButton = Button();
	volDownButton.Content(winrt::box_value(L" - "));
	volDownButton.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 45, 48, 67 }));
	volDownButton.CornerRadius(CornerRadius{ 4, 4, 4, 4 });
	
	Button volUpButton = Button();
	volUpButton.Content(winrt::box_value(L" + "));
	volUpButton.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 45, 48, 67 }));
	volUpButton.CornerRadius(CornerRadius{ 4, 4, 4, 4 });

	volButtonsPanel.Children().Append(volDownButton);
	volButtonsPanel.Children().Append(volUpButton);

	parentPanel.Children().Append(audioHeader);
	parentPanel.Children().Append(audioSubHeader);
	parentPanel.Children().Append(meterContainer);
	parentPanel.Children().Append(volumeLevelText);
	parentPanel.Children().Append(volButtonsPanel);

	volDownButton.Click([this](winrt::Windows::Foundation::IInspectable const&, RoutedEventArgs const&) {
		current_volume -= 0.1f;
		if (current_volume < 0.0f) current_volume = 0.0f;
		if (desktop_audio_source) {
			obs_source_set_volume(desktop_audio_source, current_volume);
		}
		if (volumeLevelText) {
			volumeLevelText.Text(L"Volume: " + std::to_wstring((int)(current_volume * 100.0f)) + L"%");
		}
	});

	volUpButton.Click([this](winrt::Windows::Foundation::IInspectable const&, RoutedEventArgs const&) {
		current_volume += 0.1f;
		if (current_volume > 1.0f) current_volume = 1.0f;
		if (desktop_audio_source) {
			obs_source_set_volume(desktop_audio_source, current_volume);
		}
		if (volumeLevelText) {
			volumeLevelText.Text(L"Volume: " + std::to_wstring((int)(current_volume * 100.0f)) + L"%");
		}
	});

	// Dynamic ticking fader updates at 30Hz
	audioTimer = DispatcherTimer();
	audioTimer.Interval(std::chrono::milliseconds(33));
	audioTimer.Tick([this](winrt::Windows::Foundation::IInspectable const&, winrt::Windows::Foundation::IInspectable const&) {
		if (meterFillBorder) {
			double targetWidth = (double)audio_level * 2.2;
			if (targetWidth < 0) targetWidth = 0;
			if (targetWidth > 220) targetWidth = 220;
			meterFillBorder.Width(targetWidth);
		}
	});
	audioTimer.Start();
}

void AudioMixer::VolmeterCallback(void *param, const float[],
								 const float peak[MAX_AUDIO_CHANNELS],
								 const float[]) {
	AudioMixer *mixer = (AudioMixer *)param;
	float peak_val = peak[0];
	if (peak_val < 0.000001f) {
		mixer->audio_level = 0.0f;
	} else {
		float db = 20.0f * log10f(peak_val);
		if (db < -60.0f) db = -60.0f;
		if (db > 0.0f) db = 0.0f;
		mixer->audio_level = (db + 60.0f) * (100.0f / 60.0f);
	}
}
