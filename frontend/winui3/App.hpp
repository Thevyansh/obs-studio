#pragma once
#include <unknwn.h>
#include <windows.h>
#undef GetCurrentTime

#include <winrt/Windows.Foundation.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>

struct App : winrt::Microsoft::UI::Xaml::ApplicationT<App> {
	App() = default;
	void OnLaunched(winrt::Microsoft::UI::Xaml::LaunchActivatedEventArgs const&);
};
