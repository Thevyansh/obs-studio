#pragma once
#include <unknwn.h>
#include <windows.h>
#undef GetCurrentTime

#include <winrt/Windows.Foundation.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>

#include <obs.hpp>
#include <memory>

class OBSBasic;

class AudioMixer {
public:
	AudioMixer() = default;
	~AudioMixer();

	void Init(winrt::Microsoft::UI::Xaml::Controls::StackPanel const& parentPanel, std::shared_ptr<OBSBasic> const& basicWindow);
	void Shutdown();

	obs_source_t *desktop_audio_source = nullptr;
	obs_volmeter_t *volmeter = nullptr;
	float audio_level = 0.0f;
	float current_volume = 1.0f;

	winrt::Microsoft::UI::Xaml::Controls::Border meterFillBorder = nullptr;
	winrt::Microsoft::UI::Xaml::Controls::TextBlock volumeLevelText = nullptr;
	winrt::Microsoft::UI::Xaml::DispatcherTimer audioTimer = nullptr;

	static void VolmeterCallback(void *param, const float magnitude[],
								 const float peak[MAX_AUDIO_CHANNELS],
								 const float input[]);
};
