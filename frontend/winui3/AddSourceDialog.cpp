#include "AddSourceDialog.hpp"
#include "OBSBasic.hpp"
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Controls.Primitives.h>
#include <winrt/Microsoft.UI.Xaml.Media.h>
#include <winrt/Windows.UI.Text.h>
#include <cstdio>
#include <cstdlib>

using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Controls;
using namespace Microsoft::UI::Xaml::Media;
using namespace Windows::UI::Text;

void AddSourceDialog::Init(Grid const& overlayContainer, std::shared_ptr<OBSBasic> const& basicWindow) {
	Border dialogBorder = Border();
	dialogBorder.Width(620);
	dialogBorder.Height(400);
	dialogBorder.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 31, 33, 46 }));
	dialogBorder.BorderBrush(SolidColorBrush(winrt::Windows::UI::Color{ 255, 45, 48, 67 }));
	dialogBorder.BorderThickness(Thickness{ 1, 1, 1, 1 });
	dialogBorder.CornerRadius(CornerRadius{ 8, 8, 8, 8 });
	dialogBorder.Padding(Thickness{ 16, 16, 16, 16 });
	dialogBorder.HorizontalAlignment(HorizontalAlignment::Center);
	dialogBorder.VerticalAlignment(VerticalAlignment::Center);

	Grid dialogInnerGrid = Grid();
	RowDefinition r1 = RowDefinition();
	r1.Height(GridLength{ 40, GridUnitType::Pixel });
	RowDefinition r2 = RowDefinition();
	r2.Height(GridLength{ 1, GridUnitType::Star });
	RowDefinition r3 = RowDefinition();
	r3.Height(GridLength{ 50, GridUnitType::Pixel });
	dialogInnerGrid.RowDefinitions().Append(r1);
	dialogInnerGrid.RowDefinitions().Append(r2);
	dialogInnerGrid.RowDefinitions().Append(r3);

	TextBlock dialogTitle = TextBlock();
	dialogTitle.Text(L"Add Source");
	dialogTitle.FontSize(18);
	dialogTitle.FontWeight(FontWeights::SemiBold());
	Grid::SetRow(dialogTitle, 0);
	dialogInnerGrid.Children().Append(dialogTitle);

	Grid contentGrid = Grid();
	Grid::SetRow(contentGrid, 1);
	ColumnDefinition cc1 = ColumnDefinition();
	cc1.Width(GridLength{ 200, GridUnitType::Pixel });
	ColumnDefinition cc2 = ColumnDefinition();
	cc2.Width(GridLength{ 1, GridUnitType::Star });
	contentGrid.ColumnDefinitions().Append(cc1);
	contentGrid.ColumnDefinitions().Append(cc2);

	// Left column - Source Types
	StackPanel leftPanel = StackPanel();
	leftPanel.Spacing(8);
	Grid::SetColumn(leftPanel, 0);

	TextBlock createNewHeader = TextBlock();
	createNewHeader.Text(L"Source Types");
	createNewHeader.FontSize(12);
	createNewHeader.FontWeight(FontWeights::SemiBold());
	createNewHeader.Foreground(SolidColorBrush(winrt::Windows::UI::Color{ 255, 139, 142, 159 }));

	Border stBorder = Border();
	stBorder.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 22, 23, 32 }));
	stBorder.BorderBrush(SolidColorBrush(winrt::Windows::UI::Color{ 255, 45, 48, 67 }));
	stBorder.BorderThickness(Thickness{ 1, 1, 1, 1 });
	stBorder.CornerRadius(CornerRadius{ 6, 6, 6, 6 });
	stBorder.Padding(Thickness{ 2, 2, 2, 2 });

	sourceTypesListView = ListView();
	sourceTypesListView.Height(210);
	sourceTypesListView.Items().Append(winrt::box_value(L"Colour Source"));
	sourceTypesListView.Items().Append(winrt::box_value(L"Text Source"));
	sourceTypesListView.Items().Append(winrt::box_value(L"Browser Source"));
	sourceTypesListView.Items().Append(winrt::box_value(L"Display Capture"));
	sourceTypesListView.Items().Append(winrt::box_value(L"Game Capture"));
	sourceTypesListView.Items().Append(winrt::box_value(L"Window Capture"));
	sourceTypesListView.Items().Append(winrt::box_value(L"Media Source"));
	sourceTypesListView.SelectedIndex(0);
	stBorder.Child(sourceTypesListView);

	leftPanel.Children().Append(createNewHeader);
	leftPanel.Children().Append(stBorder);
	contentGrid.Children().Append(leftPanel);

	// Right column - Existing Sources
	StackPanel rightPanel = StackPanel();
	rightPanel.Spacing(8);
	rightPanel.Padding(Thickness{ 16, 0, 0, 0 });
	Grid::SetColumn(rightPanel, 1);

	TextBlock existingHeader = TextBlock();
	existingHeader.Text(L"Add an Existing Source");
	existingHeader.FontSize(12);
	existingHeader.FontWeight(FontWeights::SemiBold());
	existingHeader.Foreground(SolidColorBrush(winrt::Windows::UI::Color{ 255, 139, 142, 159 }));

	Border exBorder = Border();
	exBorder.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 22, 23, 32 }));
	exBorder.BorderBrush(SolidColorBrush(winrt::Windows::UI::Color{ 255, 45, 48, 67 }));
	exBorder.BorderThickness(Thickness{ 1, 1, 1, 1 });
	exBorder.CornerRadius(CornerRadius{ 6, 6, 6, 6 });
	exBorder.Padding(Thickness{ 2, 2, 2, 2 });

	existingListView = ListView();
	existingListView.Height(170);
	existingListView.SelectionMode(ListViewSelectionMode::Single);
	exBorder.Child(existingListView);

	makeVisibleCheck = CheckBox();
	makeVisibleCheck.Content(winrt::box_value(L"Make source visible"));
	makeVisibleCheck.IsChecked(true);

	rightPanel.Children().Append(existingHeader);
	rightPanel.Children().Append(exBorder);
	rightPanel.Children().Append(makeVisibleCheck);
	contentGrid.Children().Append(rightPanel);

	dialogInnerGrid.Children().Append(contentGrid);

	// Interlocked selection logic
	sourceTypesListView.SelectionChanged([this](winrt::Windows::Foundation::IInspectable const&, SelectionChangedEventArgs const&) {
		existingListView.SelectedIndex(-1);
	});
	existingListView.SelectionChanged([this](winrt::Windows::Foundation::IInspectable const&, SelectionChangedEventArgs const&) {
		sourceTypesListView.SelectedIndex(-1);
	});

	// Footer Row
	Grid footerGrid = Grid();
	Grid::SetRow(footerGrid, 2);
	ColumnDefinition fc1 = ColumnDefinition();
	fc1.Width(GridLength{ 1, GridUnitType::Star });
	ColumnDefinition fc2 = ColumnDefinition();
	fc2.Width(GridLength{ 120, GridUnitType::Pixel });
	ColumnDefinition fc3 = ColumnDefinition();
	fc3.Width(GridLength{ 120, GridUnitType::Pixel });
	footerGrid.ColumnDefinitions().Append(fc1);
	footerGrid.ColumnDefinitions().Append(fc2);
	footerGrid.ColumnDefinitions().Append(fc3);

	Button addSelectedBtn = Button();
	addSelectedBtn.Content(winrt::box_value(L"Add Selected"));
	addSelectedBtn.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 26, 86, 219 }));
	addSelectedBtn.CornerRadius(CornerRadius{ 4, 4, 4, 4 });
	addSelectedBtn.Width(100);
	Grid::SetColumn(addSelectedBtn, 1);

	Button cancelBtn = Button();
	cancelBtn.Content(winrt::box_value(L"Cancel"));
	cancelBtn.Background(SolidColorBrush(winrt::Windows::UI::Color{ 255, 45, 48, 67 }));
	cancelBtn.CornerRadius(CornerRadius{ 4, 4, 4, 4 });
	cancelBtn.Width(100);
	Grid::SetColumn(cancelBtn, 2);

	footerGrid.Children().Append(addSelectedBtn);
	footerGrid.Children().Append(cancelBtn);
	dialogInnerGrid.Children().Append(footerGrid);

	dialogBorder.Child(dialogInnerGrid);
	overlayContainer.Children().Append(dialogBorder);

	cancelBtn.Click([basicWindow](winrt::Windows::Foundation::IInspectable const&, RoutedEventArgs const&) {
		basicWindow->dialogOverlay.Visibility(Visibility::Collapsed);
		if (basicWindow->childHwnd) {
			ShowWindow(basicWindow->childHwnd, SW_SHOWNOACTIVATE);
		}
	});

	addSelectedBtn.Click([this, basicWindow](winrt::Windows::Foundation::IInspectable const&, RoutedEventArgs const&) {
		int sceneIndex = basicWindow->scenesListView.SelectedIndex();
		if (sceneIndex >= 0 && sceneIndex < (int)basicWindow->scenes.size()) {
			obs_source_t *scene_source = basicWindow->scenes[sceneIndex];
			obs_scene_t *scene = obs_scene_from_source(scene_source);
			if (scene) {
				bool visible = makeVisibleCheck.IsChecked().GetBoolean();
				int existingSel = existingListView.SelectedIndex();
				if (existingSel >= 0) {
					std::wstring wname = winrt::unbox_value<winrt::hstring>(existingListView.SelectedItem()).c_str();
					char name[128];
					WideCharToMultiByte(CP_UTF8, 0, wname.c_str(), -1, name, 128, nullptr, nullptr);
					
					obs_source_t *source = obs_get_source_by_name(name);
					if (source) {
						printf("[WinUI3 OBS] Adding existing source: %s\n", name);
						obs_sceneitem_t *item = obs_scene_add(scene, source);
						if (item) {
							obs_sceneitem_set_visible(item, visible);
						}
						obs_source_release(source);
					}
				} else {
					int typeSel = sourceTypesListView.SelectedIndex();
					if (typeSel >= 0) {
						std::wstring typeName = winrt::unbox_value<winrt::hstring>(sourceTypesListView.SelectedItem()).c_str();
						wchar_t name[128];
						swprintf_s(name, L"%ls %d", typeName.c_str(), (int)basicWindow->current_scene_items.size() + 1);
						
						char utf8_name[128];
						WideCharToMultiByte(CP_UTF8, 0, name, -1, utf8_name, 128, nullptr, nullptr);
						
						printf("[WinUI3 OBS] Creating new source type: %ls named: %s\n", typeName.c_str(), utf8_name);
						obs_source_t *new_source = nullptr;

						if (typeName == L"Colour Source") {
							obs_data_t *settings = obs_data_create();
							uint32_t colors[] = { 0xFFE02424, 0xFF1A56DB, 0xFF00D26A, 0xFFFF5A1F, 0xFF9061F9 };
							obs_data_set_int(settings, "color", colors[rand() % 5]);
							obs_data_set_int(settings, "width", 1920);
							obs_data_set_int(settings, "height", 1080);
							new_source = obs_source_create("color_source_v3", utf8_name, settings, nullptr);
							obs_data_release(settings);
						} else if (typeName == L"Text Source") {
							obs_data_t *settings = obs_data_create();
							obs_data_set_string(settings, "text", "Modern WinUI3 OBS");
							new_source = obs_source_create("text_gdiplus_v2", utf8_name, settings, nullptr);
							obs_data_release(settings);
						} else {
							obs_data_t *settings = obs_data_create();
							obs_data_set_int(settings, "color", 0xFF9061F9);
							new_source = obs_source_create("color_source_v3", utf8_name, settings, nullptr);
							obs_data_release(settings);
						}

						if (new_source) {
							obs_sceneitem_t *item = obs_scene_add(scene, new_source);
							if (item) {
								obs_sceneitem_set_visible(item, visible);
							}
							obs_source_release(new_source);
						}
					}
				}
				basicWindow->RebuildSourcesList(scene_source);
			}
		}
		basicWindow->dialogOverlay.Visibility(Visibility::Collapsed);
		if (basicWindow->childHwnd) {
			ShowWindow(basicWindow->childHwnd, SW_SHOWNOACTIVATE);
		}
	});
}
