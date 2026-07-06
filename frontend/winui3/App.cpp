#include "App.hpp"
#include "OBSBasic.hpp"
#include <cstdio>
#include <exception>

using namespace winrt;
using namespace Microsoft::UI::Xaml;

void App::OnLaunched(LaunchActivatedEventArgs const&) {
	try {
		printf("[WinUI3 OBS] App OnLaunched started\n");
		// Instantiate and display the modular OBSBasic main window
		auto basicWindow = std::make_shared<OBSBasic>();
		basicWindow->Init();
	} catch (winrt::hresult_error const& ex) {
		fprintf(stderr, "[WinUI3 OBS] App OnLaunched Exception: %ls\n", ex.message().c_str());
	} catch (std::exception const& ex) {
		fprintf(stderr, "[WinUI3 OBS] App OnLaunched C++ Exception: %s\n", ex.what());
	}
}
