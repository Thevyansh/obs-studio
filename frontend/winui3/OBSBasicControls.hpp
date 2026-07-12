#pragma once
#include <unknwn.h>
#include <windows.h>
#undef GetCurrentTime

#include <winrt/Windows.Foundation.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>

#include <memory>

class OBSBasic;

class OBSBasicControls {
public:
	OBSBasicControls() = default;
	~OBSBasicControls() = default;

	void Init(winrt::Microsoft::UI::Xaml::Controls::StackPanel const& parentPanel, std::shared_ptr<OBSBasic> const& basicWindow);

	winrt::Microsoft::UI::Xaml::Controls::Button startStreamButton = nullptr;
	winrt::Microsoft::UI::Xaml::Controls::Button startRecordButton = nullptr;
	winrt::Microsoft::UI::Xaml::Controls::Button startVirtualCamButton = nullptr;
};
