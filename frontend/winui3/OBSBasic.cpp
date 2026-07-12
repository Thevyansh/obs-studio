#include "OBSBasic.hpp"
#include "AudioMixer.hpp"
#include "OBSBasicControls.hpp"
#include "OBSBasicSettings.hpp"
#include "AddSourceDialog.hpp"
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Controls.Primitives.h>
#include <winrt/Microsoft.UI.Xaml.Media.h>
#include <microsoft.ui.xaml.window.h>
#include <cstdio>
#include <filesystem>

using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Controls;
using namespace Microsoft::UI::Xaml::Media;
using namespace Windows::UI::Text;

OBSBasic::~OBSBasic() {
	printf("[WinUI3 OBS] Window closed, shutting down libobs...\n");
	obs_frontend_set_callbacks_internal(nullptr);
	
	if (audioMixer) {
		audioMixer->Shutdown();
		audioMixer = nullptr;
	}
	
	if (display) {
		obs_display_remove_draw_callback(display, OBSBasic::DisplayDrawCallback, this);
		obs_display_destroy(display);
		display = nullptr;
	}
	
	if (childHwnd) {
		DestroyWindow(childHwnd);
		childHwnd = nullptr;
	}
	
	for (auto scene_source : scenes) {
		obs_source_release(scene_source);
	}
	scenes.clear();
	
	if (libobs_initialized) {
		obs_shutdown();
	}
	printf("[WinUI3 OBS] Shutdown complete\n");
}

void OBSBasic::Init() {
	window = Window();
	window.Title(L"OBS Studio - C++/WinUI3 Native Client");
	window.SystemBackdrop(MicaBackdrop());

	Grid rootGrid = Grid();
	
	ColumnDefinition col1 = ColumnDefinition();
	col1.Width(GridLength{ 260, GridUnitType::Pixel });
	ColumnDefinition col2 = ColumnDefinition();
	col2.Width(GridLength{ 1, GridUnitType::Star });
	
	rootGrid.ColumnDefinitions().Append(col1);
	rootGrid.ColumnDefinitions().Append(col2);

	sidebarPanel = StackPanel();
	sidebarPanel.Spacing(8);
	sidebarPanel.Padding(Thickness{ 16, 16, 16, 16 });
	sidebarPanel.Background(SolidColorBrush(winrt::Windows::UI::Color{ 180, 16, 17, 24 }));
	Grid::SetColumn(sidebarPanel, 0);

	TextBlock titleText = TextBlock();
	titleText.Text(L"OBS Studio WinUI3");
	titleText.FontSize(20);
	titleText.FontWeight(FontWeights::SemiBold());
	sidebarPanel.Children().Append(titleText);

	// Scenes Section
	Grid scenesHeaderGrid = Grid();
	ColumnDefinition shCol1 = ColumnDefinition();
	shCol1.Width(GridLength{ 1, GridUnitType::Star });
	ColumnDefinition shCol2 = ColumnDefinition();
	shCol2.Width(GridLength{ 40, GridUnitType::Pixel });
	scenesHeaderGrid.ColumnDefinitions().Append(shCol1);
	scenesHeaderGrid.ColumnDefinitions().Append(shCol2);

	TextBlock scenesHeader = TextBlock();
	scenesHeader.Text(L"Scenes");
	scenesHeader.FontSize(13);
	scenesHeader.FontWeight(FontWeights::SemiBold());
	scenesHeader.Foreground(SolidColorBrush(winrt::Windows::UI::Color{ 255, 139, 142, 159 }));
	Grid::SetColumn(scenesHeader, 0);

	Button addSceneButton = Button();
	addSceneButton.Content(winrt::box_value(L"+"));
	addSceneButton.Width(30);
	addSceneButton.Height(24);
	addSceneButton.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 45, 48, 67 }));
	addSceneButton.CornerRadius(CornerRadius{ 4, 4, 4, 4 });
	Grid::SetColumn(addSceneButton, 1);

	scenesHeaderGrid.Children().Append(scenesHeader);
	scenesHeaderGrid.Children().Append(addSceneButton);
	sidebarPanel.Children().Append(scenesHeaderGrid);
	
	Border scenesBorder = Border();
	scenesBorder.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 31, 33, 46 }));
	scenesBorder.BorderBrush(SolidColorBrush(winrt::Windows::UI::Color{ 255, 45, 48, 67 }));
	scenesBorder.BorderThickness(Thickness{ 1, 1, 1, 1 });
	scenesBorder.CornerRadius(CornerRadius{ 6, 6, 6, 6 });
	scenesBorder.Padding(Thickness{ 2, 2, 2, 2 });

	scenesListView = ListView();
	scenesListView.Height(110);
	scenesListView.SelectionMode(ListViewSelectionMode::Single);
	scenesBorder.Child(scenesListView);
	sidebarPanel.Children().Append(scenesBorder);

	// Sources Section
	Grid sourcesHeaderGrid = Grid();
	ColumnDefinition sohCol1 = ColumnDefinition();
	sohCol1.Width(GridLength{ 1, GridUnitType::Star });
	ColumnDefinition sohCol2 = ColumnDefinition();
	sohCol2.Width(GridLength{ 40, GridUnitType::Pixel });
	sourcesHeaderGrid.ColumnDefinitions().Append(sohCol1);
	sourcesHeaderGrid.ColumnDefinitions().Append(sohCol2);

	TextBlock sourcesHeader = TextBlock();
	sourcesHeader.Text(L"Sources");
	sourcesHeader.FontSize(13);
	sourcesHeader.FontWeight(FontWeights::SemiBold());
	sourcesHeader.Foreground(SolidColorBrush(winrt::Windows::UI::Color{ 255, 139, 142, 159 }));
	Grid::SetColumn(sourcesHeader, 0);

	Button addSourceButton = Button();
	addSourceButton.Content(winrt::box_value(L"+"));
	addSourceButton.Width(30);
	addSourceButton.Height(24);
	addSourceButton.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 45, 48, 67 }));
	addSourceButton.CornerRadius(CornerRadius{ 4, 4, 4, 4 });
	Grid::SetColumn(addSourceButton, 1);

	sourcesHeaderGrid.Children().Append(sourcesHeader);
	sourcesHeaderGrid.Children().Append(addSourceButton);
	sidebarPanel.Children().Append(sourcesHeaderGrid);

	Border sourcesBorder = Border();
	sourcesBorder.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 31, 33, 46 }));
	sourcesBorder.BorderBrush(SolidColorBrush(winrt::Windows::UI::Color{ 255, 45, 48, 67 }));
	sourcesBorder.BorderThickness(Thickness{ 1, 1, 1, 1 });
	sourcesBorder.CornerRadius(CornerRadius{ 6, 6, 6, 6 });
	sourcesBorder.Padding(Thickness{ 2, 2, 2, 2 });

	sourcesListView = ListView();
	sourcesListView.Height(110);
	sourcesListView.SelectionMode(ListViewSelectionMode::Single);
	sourcesBorder.Child(sourcesListView);
	sidebarPanel.Children().Append(sourcesBorder);

	Button toggleVisibilityButton = Button();
	toggleVisibilityButton.Content(winrt::box_value(L"Toggle Visibility"));
	toggleVisibilityButton.HorizontalAlignment(HorizontalAlignment::Stretch);
	toggleVisibilityButton.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 45, 48, 67 }));
	toggleVisibilityButton.CornerRadius(CornerRadius{ 4, 4, 4, 4 });
	sidebarPanel.Children().Append(toggleVisibilityButton);

	// Initialize modular Sub-components
	audioMixer = std::make_shared<AudioMixer>();
	audioMixer->Init(sidebarPanel, shared_from_this());

	controls = std::make_shared<OBSBasicControls>();
	controls->Init(sidebarPanel, shared_from_this());

	rootGrid.Children().Append(sidebarPanel);

	// Settings Page
	settingsPanel = StackPanel();
	settingsPanel.Spacing(16);
	settingsPanel.Padding(Thickness{ 16, 16, 16, 16 });
	settingsPanel.Visibility(Visibility::Collapsed);
	settingsPanel.Background(SolidColorBrush(winrt::Windows::UI::Color{ 180, 16, 17, 24 }));
	Grid::SetColumn(settingsPanel, 0);

	settings = std::make_shared<OBSBasicSettings>();
	settings->Init(settingsPanel, shared_from_this());
	rootGrid.Children().Append(settingsPanel);

	// Dialog Overlay mapping
	dialogOverlay = Grid();
	Grid::SetColumnSpan(dialogOverlay, 2);
	dialogOverlay.Background(SolidColorBrush(winrt::Windows::UI::Color{ 180, 10, 10, 14 }));
	dialogOverlay.Visibility(Visibility::Collapsed);
	dialogOverlay.HorizontalAlignment(HorizontalAlignment::Stretch);
	dialogOverlay.VerticalAlignment(VerticalAlignment::Stretch);

	addSourceDlg = std::make_shared<AddSourceDialog>();
	addSourceDlg->Init(dialogOverlay, shared_from_this());
	rootGrid.Children().Append(dialogOverlay);

	// Loaded Handlers
	rootGrid.Loaded([this, self = shared_from_this()](winrt::Windows::Foundation::IInspectable const&, RoutedEventArgs const&) {
		try {
			printf("[WinUI3 OBS] RootGrid Loaded event fired\n");
			
			printf("[WinUI3 OBS] Initializing libobs core engine...\n");
			if (!obs_startup("en-US", nullptr, nullptr)) {
				fprintf(stderr, "[WinUI3 OBS] Failed to initialize libobs core engine\n");
				return;
			}
			libobs_initialized = true;

			// Register compatibility callback interfaces
			printf("[WinUI3 OBS] Registering frontend API callbacks...\n");
			obs_frontend_set_callbacks_internal(new WinUI3FrontendCallbacks(this));

			// Load plugins dynamically
			printf("[WinUI3 OBS] Loading modules selectively...\n");
			namespace fs = std::filesystem;
			std::string bin_path = "../../obs-plugins/64bit";
			std::string data_path = "../../data/obs-plugins";
			
			if (fs::exists(bin_path)) {
				for (const auto& entry : fs::directory_iterator(bin_path)) {
					if (entry.is_regular_file() && entry.path().extension() == ".dll") {
						std::string filename = entry.path().filename().string();
						if (filename == "frontend-tools.dll" || 
							filename == "decklink-output-ui.dll" ||
							filename == "aja-output-ui.dll" ||
							filename == "obs-websocket.dll" ||
							filename == "obs-browser.dll") {
							printf("[WinUI3 OBS] Skipping UI/Websocket module: %s\n", filename.c_str());
							continue;
						}
						
						std::string module_path = entry.path().string();
						std::string module_name = entry.path().stem().string();
						std::string module_data = data_path + "/" + module_name;
						
						obs_module_t *module = nullptr;
						int res = obs_open_module(&module, module_path.c_str(), module_data.c_str());
						if (res == MODULE_SUCCESS) {
							obs_init_module(module);
						}
					}
				}
			}

			// Configure display video parameters
			printf("[WinUI3 OBS] Resetting video settings...\n");
			obs_video_info ovi = {};
			ovi.adapter = 0;
			ovi.base_width = 1920;
			ovi.base_height = 1080;
			ovi.output_width = 1280;
			ovi.output_height = 720;
			ovi.fps_num = 30;
			ovi.fps_den = 1;
			ovi.graphics_module = "libobs-d3d11";
			ovi.output_format = VIDEO_FORMAT_NV12;
			ovi.colorspace = VIDEO_CS_709;
			ovi.range = VIDEO_RANGE_PARTIAL;
			ovi.scale_type = OBS_SCALE_BICUBIC;
			
			int video_res = obs_reset_video(&ovi);
			if (video_res != OBS_VIDEO_SUCCESS) {
				fprintf(stderr, "[WinUI3 OBS] Failed to reset video: %d\n", video_res);
				return;
			}

			// Configure audio subsystem
			printf("[WinUI3 OBS] Resetting audio settings...\n");
			obs_audio_info oai = {};
			oai.samples_per_sec = 48000;
			oai.speakers = SPEAKERS_STEREO;
			bool audio_res = obs_reset_audio(&oai);
			if (!audio_res) {
				fprintf(stderr, "[WinUI3 OBS] Failed to reset audio\n");
			}

			// Resolve parent window HWND handles
			auto windowNative = window.as<IWindowNative>();
			HWND parentHwnd = nullptr;
			windowNative->get_WindowHandle(&parentHwnd);

			if (!parentHwnd) {
				fprintf(stderr, "[WinUI3 OBS] Error: parentHwnd is null\n");
				return;
			}

			// Render popups bypasses XAML airspace layering issue cleanly
			childHwnd = CreateWindowEx(
				WS_EX_TOOLWINDOW, L"Static", nullptr,
				WS_POPUP | WS_VISIBLE | WS_CLIPSIBLINGS,
				0, 0, 800, 600,
				parentHwnd, nullptr, GetModuleHandle(nullptr), nullptr
			);

			if (!childHwnd) {
				fprintf(stderr, "[WinUI3 OBS] Error: childHwnd creation failed, error %lu\n", GetLastError());
				return;
			}

			printf("[WinUI3 OBS] Borderless Popup HWND created: %p. Creating obs display...\n", childHwnd);

			gs_init_data info = {};
			info.cx = 800;
			info.cy = 600;
			info.format = GS_BGRA;
			info.zsformat = GS_ZS_NONE;
			info.window.hwnd = childHwnd;

			display = obs_display_create(&info, 0xFF1D1F26);

			if (!display) {
				fprintf(stderr, "[WinUI3 OBS] Error: obs_display_create failed\n");
				return;
			}
			
			obs_display_add_draw_callback(display, OBSBasic::DisplayDrawCallback, this);
			printf("[WinUI3 OBS] Added real-time rendering display callback\n");
			
			printf("[WinUI3 OBS] Creating test scenes & sources...\n");
			CreateTestData();

			for (auto scene_source : scenes) {
				const char *name = obs_source_get_name(scene_source);
				wchar_t wname[128];
				MultiByteToWideChar(CP_UTF8, 0, name, -1, wname, 128);
				scenesListView.Items().Append(winrt::box_value(wname));
			}
			
			scenesListView.SelectedIndex(0);
			RebuildSourcesList(scenes[0]);

			// Post-initialize audio mixers and level monitoring
			if (audioMixer) {
				// Re-init devices after libobs is loaded
				audioMixer->desktop_audio_source = obs_source_create("wasapi_output_capture", "Desktop Audio", nullptr, nullptr);
				if (audioMixer->desktop_audio_source) {
					audioMixer->volmeter = obs_volmeter_create(OBS_FADER_IEC);
					if (audioMixer->volmeter) {
						obs_volmeter_attach_source(audioMixer->volmeter, audioMixer->desktop_audio_source);
						obs_volmeter_add_callback(audioMixer->volmeter, AudioMixer::VolmeterCallback, audioMixer.get());
					}
				}
			}

			printf("[WinUI3 OBS] Setup complete\n");
		} catch (winrt::hresult_error const& ex) {
			fprintf(stderr, "[WinUI3 OBS] Loaded Handler WinRT Exception: %ls\n", ex.message().c_str());
		}
	});

	scenesListView.SelectionChanged([this](winrt::Windows::Foundation::IInspectable const&, SelectionChangedEventArgs const&) {
		int selectedIndex = scenesListView.SelectedIndex();
		if (selectedIndex >= 0 && selectedIndex < (int)scenes.size()) {
			obs_set_output_source(0, scenes[selectedIndex]);
			RebuildSourcesList(scenes[selectedIndex]);
		}
	});

	toggleVisibilityButton.Click([this](winrt::Windows::Foundation::IInspectable const&, RoutedEventArgs const&) {
		int selectedIndex = sourcesListView.SelectedIndex();
		if (selectedIndex >= 0 && selectedIndex < (int)current_scene_items.size()) {
			obs_sceneitem_t *item = current_scene_items[selectedIndex];
			bool nextVisible = !obs_sceneitem_visible(item);
			obs_sceneitem_set_visible(item, nextVisible);
			
			int sceneIndex = scenesListView.SelectedIndex();
			if (sceneIndex >= 0 && sceneIndex < (int)scenes.size()) {
				RebuildSourcesList(scenes[sceneIndex]);
			}
		}
	});

	addSceneButton.Click([this](winrt::Windows::Foundation::IInspectable const&, RoutedEventArgs const&) {
		wchar_t name[64];
		swprintf_s(name, L"Scene %d", (int)scenes.size() + 1);
		
		char utf8_name[64];
		WideCharToMultiByte(CP_UTF8, 0, name, -1, utf8_name, 64, nullptr, nullptr);
		
		obs_source_t *new_scene_source = obs_source_create("scene", utf8_name, nullptr, nullptr);
		scenes.push_back(new_scene_source);
		
		scenesListView.Items().Append(winrt::box_value(name));
		scenesListView.SelectedIndex((int)scenes.size() - 1);
	});

	addSourceButton.Click([this](winrt::Windows::Foundation::IInspectable const&, RoutedEventArgs const&) {
		if (addSourceDlg && dialogOverlay) {
			addSourceDlg->existingListView.Items().Clear();
			
			struct EnumSourcesData {
				ListView listView;
			} esData = { addSourceDlg->existingListView };

			obs_enum_sources([](void *param, obs_source_t *source) {
				EnumSourcesData *esd = (EnumSourcesData *)param;
				if (!obs_obj_is_private(source)) {
					const char *name = obs_source_get_name(source);
					wchar_t wname[128];
					MultiByteToWideChar(CP_UTF8, 0, name, -1, wname, 128);
					esd->listView.Items().Append(winrt::box_value(wname));
				}
				return true;
			}, &esData);

			if (childHwnd) {
				ShowWindow(childHwnd, SW_HIDE);
			}
			dialogOverlay.Visibility(Visibility::Visible);
		}
	});

	window.Content(rootGrid);
	window.Activate();

	window.SizeChanged([this](winrt::Windows::Foundation::IInspectable const&, WindowSizeChangedEventArgs const& args) {
		if (childHwnd && display) {
			int cx = (int)args.Size().Width - 280;
			int cy = (int)args.Size().Height - 60;
			if (cx < 100) cx = 100;
			if (cy < 100) cy = 100;
			
			auto windowNative = window.as<IWindowNative>();
			HWND parentHwnd = nullptr;
			windowNative->get_WindowHandle(&parentHwnd);
			
			RECT rect = {};
			GetWindowRect(parentHwnd, &rect);

			MoveWindow(childHwnd, rect.left + 270, rect.top + 40, cx, cy, TRUE);
			obs_display_resize(display, cx, cy);
		}
	});

	window.Closed([this, self = shared_from_this()](winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::WindowEventArgs const&) {
		// Pointers will trigger the BasicWindow destructor cleanly on count 0
	});
}

void OBSBasic::RebuildSourcesList(obs_source_t *scene_source) {
	if (!sourcesListView) return;
	sourcesListView.Items().Clear();
	current_scene_items.clear();
	
	obs_scene_t *scene = obs_scene_from_source(scene_source);
	if (!scene) return;
	
	struct EnumData {
		OBSBasic *basic;
	} data = { this };
	
	obs_scene_enum_items(scene, [](obs_scene_t *, obs_sceneitem_t *item, void *param) {
		EnumData *ed = (EnumData *)param;
		ed->basic->current_scene_items.push_back(item);
		
		obs_source_t *source = obs_sceneitem_get_source(item);
		const char *name = obs_source_get_name(source);
		bool visible = obs_sceneitem_visible(item);
		
		wchar_t wname[128];
		MultiByteToWideChar(CP_UTF8, 0, name, -1, wname, 128);
		
		std::wstring itemText = wname;
		if (!visible) {
			itemText += L" (Hidden)";
		}
		
		ed->basic->sourcesListView.Items().Append(winrt::box_value(itemText));
		return true;
	}, &data);
}

void OBSBasic::CreateTestData() {
	obs_source_t *scene1_source = obs_source_create("scene", "Game Capture Scene", nullptr, nullptr);
	obs_scene_t *scene1 = obs_scene_from_source(scene1_source);
	
	obs_data_t *color_settings = obs_data_create();
	obs_data_set_int(color_settings, "color", 0xFFFF0000); // Red
	obs_data_set_int(color_settings, "width", 1920);
	obs_data_set_int(color_settings, "height", 1080);
	
	obs_source_t *color_source = obs_source_create_private("color_source_v3", "Background Red", color_settings);
	obs_scene_add(scene1, color_source);
	
	obs_data_release(color_settings);
	obs_source_release(color_source);
	
	obs_source_t *scene2_source = obs_source_create("scene", "Camera Overlay Scene", nullptr, nullptr);
	obs_scene_t *scene2 = obs_scene_from_source(scene2_source);
	
	obs_data_t *color_settings_blue = obs_data_create();
	obs_data_set_int(color_settings_blue, "color", 0xFF0000FF); // Blue
	obs_data_set_int(color_settings_blue, "width", 1920);
	obs_data_set_int(color_settings_blue, "height", 1080);
	
	obs_source_t *color_source_blue = obs_source_create_private("color_source_v3", "Background Blue", color_settings_blue);
	obs_scene_add(scene2, color_source_blue);
	
	obs_data_release(color_settings_blue);
	obs_source_release(color_source_blue);

	scenes.push_back(scene1_source);
	scenes.push_back(scene2_source);

	obs_set_output_source(0, scene1_source);
}

void OBSBasic::UpdateControlsVisuals() {
	if (controls) {
		if (controls->startStreamButton) {
			if (is_streaming) {
				controls->startStreamButton.Content(winrt::box_value(L"Stop Streaming"));
				controls->startStreamButton.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 224, 36, 36 }));
			} else {
				controls->startStreamButton.Content(winrt::box_value(L"Start Streaming"));
				controls->startStreamButton.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 45, 48, 67 }));
			}
		}
		if (controls->startRecordButton) {
			if (is_recording) {
				controls->startRecordButton.Content(winrt::box_value(L"Stop Recording"));
				controls->startRecordButton.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 255, 90, 31 }));
			} else {
				controls->startRecordButton.Content(winrt::box_value(L"Start Recording"));
				controls->startRecordButton.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 45, 48, 67 }));
			}
		}
		if (controls->startVirtualCamButton) {
			if (is_vcam) {
				controls->startVirtualCamButton.Content(winrt::box_value(L"Stop Virtual Camera"));
				controls->startVirtualCamButton.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 26, 86, 219 }));
			} else {
				controls->startVirtualCamButton.Content(winrt::box_value(L"Start Virtual Camera"));
				controls->startVirtualCamButton.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 45, 48, 67 }));
			}
		}
	}
}

void OBSBasic::DisplayDrawCallback(void *, uint32_t, uint32_t) {
	obs_render_main_texture();
}

void *WinUI3FrontendCallbacks::obs_frontend_get_main_window_handle(void) {
	if (!basic || !basic->window) return nullptr;
	auto windowNative = basic->window.as<IWindowNative>();
	HWND hwnd = nullptr;
	windowNative->get_WindowHandle(&hwnd);
	return hwnd;
}

void WinUI3FrontendCallbacks::obs_frontend_get_scenes(struct obs_frontend_source_list *sources) {
	if (!basic) return;
	for (auto scene_source : basic->scenes) {
		obs_source_get_ref(scene_source);
		da_push_back(sources->sources, &scene_source);
	}
}

obs_source_t *WinUI3FrontendCallbacks::obs_frontend_get_current_scene(void) {
	return basic ? obs_get_output_source(0) : nullptr;
}

void WinUI3FrontendCallbacks::obs_frontend_set_current_scene(obs_source_t *scene) {
	if (basic) obs_set_output_source(0, scene);
}

void WinUI3FrontendCallbacks::obs_frontend_streaming_start(void) {
	if (basic) {
		basic->is_streaming = true;
		basic->UpdateControlsVisuals();
	}
}

void WinUI3FrontendCallbacks::obs_frontend_streaming_stop(void) {
	if (basic) {
		basic->is_streaming = false;
		basic->UpdateControlsVisuals();
	}
}

bool WinUI3FrontendCallbacks::obs_frontend_streaming_active(void) {
	return basic ? basic->is_streaming : false;
}

void WinUI3FrontendCallbacks::obs_frontend_recording_start(void) {
	if (basic) {
		basic->is_recording = true;
		basic->UpdateControlsVisuals();
	}
}

void WinUI3FrontendCallbacks::obs_frontend_recording_stop(void) {
	if (basic) {
		basic->is_recording = false;
		basic->UpdateControlsVisuals();
	}
}

bool WinUI3FrontendCallbacks::obs_frontend_recording_active(void) {
	return basic ? basic->is_recording : false;
}

void WinUI3FrontendCallbacks::obs_frontend_start_virtualcam(void) {
	if (basic) {
		basic->is_vcam = true;
		basic->UpdateControlsVisuals();
	}
}

void WinUI3FrontendCallbacks::obs_frontend_stop_virtualcam(void) {
	if (basic) {
		basic->is_vcam = false;
		basic->UpdateControlsVisuals();
	}
}

bool WinUI3FrontendCallbacks::obs_frontend_virtualcam_active(void) {
	return basic ? basic->is_vcam : false;
}

