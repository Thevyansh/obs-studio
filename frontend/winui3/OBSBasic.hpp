#pragma once
#include <unknwn.h>
#include <windows.h>
#undef GetCurrentTime

#include <winrt/Windows.Foundation.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Media.h>
#include <winrt/Windows.UI.Text.h>

#include <obs.hpp>
#include <api/obs-frontend-internal.hpp>
#include <vector>
#include <string>
#include <memory>

class AudioMixer;
class OBSBasicControls;
class OBSBasicSettings;
class AddSourceDialog;
class OBSBasic;

struct WinUI3FrontendCallbacks : obs_frontend_callbacks {
	OBSBasic *basic;
	WinUI3FrontendCallbacks(OBSBasic *b) : basic(b) {}

	void *obs_frontend_get_main_window(void) override { return nullptr; }
	void *obs_frontend_get_main_window_handle(void) override;
	void *obs_frontend_get_system_tray(void) override { return nullptr; }
	void obs_frontend_get_scenes(struct obs_frontend_source_list *sources) override;
	obs_source_t *obs_frontend_get_current_scene(void) override;
	void obs_frontend_set_current_scene(obs_source_t *scene) override;
	void obs_frontend_get_transitions(struct obs_frontend_source_list *) override {}
	obs_source_t *obs_frontend_get_current_transition(void) override { return nullptr; }
	void obs_frontend_set_current_transition(obs_source_t *) override {}
	int obs_frontend_get_transition_duration(void) override { return 0; }
	void obs_frontend_set_transition_duration(int) override {}
	void obs_frontend_release_tbar(void) override {}
	int obs_frontend_get_tbar_position(void) override { return 0; }
	void obs_frontend_set_tbar_position(int) override {}
	void obs_frontend_get_scene_collections(std::vector<std::string> &strings) override { strings.push_back("default"); }
	char *obs_frontend_get_current_scene_collection(void) override { return bstrdup("default"); }
	void obs_frontend_set_current_scene_collection(const char *) override {}
	bool obs_frontend_add_scene_collection(const char *) override { return false; }
	void obs_frontend_get_profiles(std::vector<std::string> &strings) override { strings.push_back("default"); }
	char *obs_frontend_get_current_profile(void) override { return bstrdup("default"); }
	char *obs_frontend_get_current_profile_path(void) override { return bstrdup(""); }
	void obs_frontend_set_current_profile(const char *) override {}
	void obs_frontend_create_profile(const char *) override {}
	void obs_frontend_duplicate_profile(const char *) override {}
	void obs_frontend_delete_profile(const char *) override {}
	void obs_frontend_streaming_start(void) override;
	void obs_frontend_streaming_stop(void) override;
	bool obs_frontend_streaming_active(void) override;
	void obs_frontend_recording_start(void) override;
	void obs_frontend_recording_stop(void) override;
	bool obs_frontend_recording_active(void) override;
	void obs_frontend_recording_pause(bool) override {}
	bool obs_frontend_recording_paused(void) override { return false; }
	bool obs_frontend_recording_split_file(void) override { return false; }
	bool obs_frontend_recording_add_chapter(const char *) override { return false; }
	void obs_frontend_replay_buffer_start(void) override {}
	void obs_frontend_replay_buffer_save(void) override {}
	void obs_frontend_replay_buffer_stop(void) override {}
	bool obs_frontend_replay_buffer_active(void) override { return false; }
	void *obs_frontend_add_tools_menu_qaction(const char *) override { return nullptr; }
	void obs_frontend_add_tools_menu_item(const char *, obs_frontend_cb, void *) override {}
	bool obs_frontend_add_dock_by_id(const char *, const char *, void *) override { return false; }
	void obs_frontend_remove_dock(const char *) override {}
	bool obs_frontend_add_custom_qdock(const char *, void *) override { return false; }
	void obs_frontend_add_event_callback(obs_frontend_event_cb, void *) override {}
	void obs_frontend_remove_event_callback(obs_frontend_event_cb, void *) override {}
	obs_output_t *obs_frontend_get_streaming_output(void) override { return nullptr; }
	obs_output_t *obs_frontend_get_recording_output(void) override { return nullptr; }
	obs_output_t *obs_frontend_get_replay_buffer_output(void) override { return nullptr; }
	config_t *obs_frontend_get_profile_config(void) override { return nullptr; }
	config_t *obs_frontend_get_app_config(void) override { return nullptr; }
	config_t *obs_frontend_get_user_config(void) override { return nullptr; }
	void obs_frontend_open_projector(const char *, int, const char *, const char *) override {}
	void obs_frontend_save(void) override {}
	void obs_frontend_defer_save_begin(void) override {}
	void obs_frontend_defer_save_end(void) override {}
	void obs_frontend_add_save_callback(obs_frontend_save_cb, void *) override {}
	void obs_frontend_remove_save_callback(obs_frontend_save_cb, void *) override {}
	void obs_frontend_add_preload_callback(obs_frontend_save_cb, void *) override {}
	void obs_frontend_remove_preload_callback(obs_frontend_save_cb, void *) override {}
	void obs_frontend_push_ui_translation(obs_frontend_translate_ui_cb) override {}
	void obs_frontend_pop_ui_translation(void) override {}
	obs_service_t *obs_frontend_get_streaming_service(void) override { return nullptr; }
	void obs_frontend_set_streaming_service(obs_service_t *) override {}
	void obs_frontend_save_streaming_service() override {}
	bool obs_frontend_preview_program_mode_active(void) override { return false; }
	void obs_frontend_set_preview_program_mode(bool) override {}
	void obs_frontend_preview_program_trigger_transition(void) override {}
	bool obs_frontend_preview_enabled(void) override { return true; }
	void obs_frontend_set_preview_enabled(bool) override {}
	obs_source_t *obs_frontend_get_current_preview_scene(void) override { return nullptr; }
	void obs_frontend_set_current_preview_scene(obs_source_t *) override {}
	void on_load(obs_data_t *) override {}
	void on_preload(obs_data_t *) override {}
	void on_save(obs_data_t *) override {}
	void on_event(enum obs_frontend_event) override {}
	void obs_frontend_take_screenshot() override {}
	void obs_frontend_take_source_screenshot(obs_source_t *) override {}
	obs_output_t *obs_frontend_get_virtualcam_output(void) override { return nullptr; }
	void obs_frontend_start_virtualcam(void) override;
	void obs_frontend_stop_virtualcam(void) override;
	bool obs_frontend_virtualcam_active(void) override;
	void obs_frontend_reset_video(void) override {}
	void obs_frontend_open_source_properties(obs_source_t *) override {}
	void obs_frontend_open_source_filters(obs_source_t *) override {}
	void obs_frontend_open_source_interaction(obs_source_t *) override {}
	void obs_frontend_open_sceneitem_edit_transform(obs_sceneitem_t *) override {}
	char *obs_frontend_get_current_record_output_path(void) override { return nullptr; }
	const char *obs_frontend_get_locale_string(const char *str) override { return str; }
	bool obs_frontend_is_theme_dark(void) override { return true; }
	char *obs_frontend_get_last_recording(void) override { return nullptr; }
	char *obs_frontend_get_last_screenshot(void) override { return nullptr; }
	char *obs_frontend_get_last_replay(void) override { return nullptr; }
	void obs_frontend_add_undo_redo_action(const char *, const undo_redo_cb, const undo_redo_cb, const char *, const char *, bool) override {}
	obs_canvas_t *obs_frontend_add_canvas(const char *, obs_video_info *, int) override { return nullptr; }
	bool obs_frontend_remove_canvas(obs_canvas_t *) override { return false; }
	void obs_frontend_get_canvases(obs_frontend_canvas_list *) override {}
	void obs_frontend_copy_sceneitem(obs_sceneitem_t *) override {}
	bool obs_frontend_can_paste_sceneitem(bool) override { return false; }
	void obs_frontend_paste_sceneitem(obs_scene_t *, bool) override {}
};

class OBSBasic : public std::enable_shared_from_this<OBSBasic> {
public:
	OBSBasic() = default;
	~OBSBasic();

	void Init();

	winrt::Microsoft::UI::Xaml::Window window = nullptr;
	obs_display_t *display = nullptr;
	HWND childHwnd = nullptr;
	bool libobs_initialized = false;

	std::vector<obs_source_t *> scenes;
	std::vector<obs_sceneitem_t *> current_scene_items;

	bool is_streaming = false;
	bool is_recording = false;
	bool is_vcam = false;

	winrt::Microsoft::UI::Xaml::Controls::ListView scenesListView = nullptr;
	winrt::Microsoft::UI::Xaml::Controls::ListView sourcesListView = nullptr;
	winrt::Microsoft::UI::Xaml::Controls::StackPanel sidebarPanel = nullptr;
	winrt::Microsoft::UI::Xaml::Controls::StackPanel settingsPanel = nullptr;
	winrt::Microsoft::UI::Xaml::Controls::Grid dialogOverlay = nullptr;

	std::shared_ptr<AudioMixer> audioMixer;
	std::shared_ptr<OBSBasicControls> controls;
	std::shared_ptr<OBSBasicSettings> settings;
	std::shared_ptr<AddSourceDialog> addSourceDlg;

	void RebuildSourcesList(obs_source_t *scene_source);
	void CreateTestData();
	void UpdateControlsVisuals();

	static void DisplayDrawCallback(void *param, uint32_t cx, uint32_t cy);
};
