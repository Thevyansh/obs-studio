#include "App.hpp"
#include <winrt/Microsoft.UI.Xaml.h>
#include <cstdio>
#include <exception>

using namespace winrt;
using namespace Microsoft::UI::Xaml;

int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR, int) {
	setvbuf(stdout, NULL, _IONBF, 0);
	setvbuf(stderr, NULL, _IONBF, 0);
	try {
		printf("[WinUI3 OBS] wWinMain started\n");
		init_apartment(apartment_type::single_threaded);
		Application::Start([](auto&&) {
			try {
				make<App>();
			} catch (winrt::hresult_error const& ex) {
				fprintf(stderr, "[WinUI3 OBS] make<App> WinRT Exception: %ls\n", ex.message().c_str());
			} catch (std::exception const& ex) {
				fprintf(stderr, "[WinUI3 OBS] make<App> C++ Exception: %s\n", ex.what());
			}
		});
		printf("[WinUI3 OBS] Application::Start returned\n");
	} catch (winrt::hresult_error const& ex) {
		fprintf(stderr, "[WinUI3 OBS] wWinMain WinRT Exception: %ls\n", ex.message().c_str());
	} catch (std::exception const& ex) {
		fprintf(stderr, "[WinUI3 OBS] wWinMain C++ Exception: %s\n", ex.what());
	}
	return 0;
}
