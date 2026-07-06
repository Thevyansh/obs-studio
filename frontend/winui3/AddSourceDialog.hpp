#pragma once
#include <unknwn.h>
#include <windows.h>
#undef GetCurrentTime

#include <winrt/Windows.Foundation.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>

#include <memory>

class OBSBasic;

class AddSourceDialog {
public:
	AddSourceDialog() = default;
	~AddSourceDialog() = default;

	void Init(winrt::Microsoft::UI::Xaml::Controls::Grid const& overlayContainer, std::shared_ptr<OBSBasic> const& basicWindow);

	winrt::Microsoft::UI::Xaml::Controls::ListView sourceTypesListView = nullptr;
	winrt::Microsoft::UI::Xaml::Controls::ListView existingListView = nullptr;
	winrt::Microsoft::UI::Xaml::Controls::CheckBox makeVisibleCheck = nullptr;
};
