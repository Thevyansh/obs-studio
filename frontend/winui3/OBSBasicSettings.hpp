#pragma once
#include <unknwn.h>
#include <windows.h>
#undef GetCurrentTime

#include <winrt/Windows.Foundation.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>

#include <memory>

class OBSBasic;

class OBSBasicSettings {
public:
	OBSBasicSettings() = default;
	~OBSBasicSettings() = default;

	void Init(winrt::Microsoft::UI::Xaml::Controls::StackPanel const& parentPanel, std::shared_ptr<OBSBasic> const& basicWindow);
};
