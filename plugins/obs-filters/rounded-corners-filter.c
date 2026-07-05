#include <obs-module.h>
#include <obs-source.h>
#include <obs.h>
#include <util/platform.h>

struct rounded_corners_data {
	obs_source_t *context;

	gs_effect_t *effect;
	gs_eparam_t *radius_param;
	gs_eparam_t *size_param;

	int radius;
	float texwidth, texheight;
};

static const char *rounded_corners_getname(void *unused)
{
	UNUSED_PARAMETER(unused);
	return "Rounded Corners";
}

static void rounded_corners_update(void *data, obs_data_t *settings)
{
	struct rounded_corners_data *filter = data;
	filter->radius = (int)obs_data_get_int(settings, "radius");
}

static void rounded_corners_destroy(void *data)
{
	struct rounded_corners_data *filter = data;

	if (filter->effect) {
		obs_enter_graphics();
		gs_effect_destroy(filter->effect);
		obs_leave_graphics();
	}

	bfree(data);
}

static void *rounded_corners_create(obs_data_t *settings, obs_source_t *context)
{
	struct rounded_corners_data *filter = bzalloc(sizeof(struct rounded_corners_data));
	char *effect_path = obs_module_file("rounded_corners.effect");

	filter->context = context;

	obs_enter_graphics();

	filter->effect = gs_effect_create_from_file(effect_path, NULL);
	if (filter->effect) {
		filter->radius_param = gs_effect_get_param_by_name(filter->effect, "radius");
		filter->size_param = gs_effect_get_param_by_name(filter->effect, "size");
	}

	obs_leave_graphics();

	bfree(effect_path);

	if (!filter->effect) {
		rounded_corners_destroy(filter);
		return NULL;
	}

	rounded_corners_update(filter, settings);
	return filter;
}

static void rounded_corners_render(void *data, gs_effect_t *effect)
{
	UNUSED_PARAMETER(effect);

	struct rounded_corners_data *filter = data;

	const enum gs_color_space preferred_spaces[] = {
		GS_CS_SRGB,
		GS_CS_SRGB_16F,
		GS_CS_709_EXTENDED,
	};

	const enum gs_color_space source_space = obs_source_get_color_space(
		obs_filter_get_target(filter->context), OBS_COUNTOF(preferred_spaces), preferred_spaces);
	if (source_space == GS_CS_709_EXTENDED) {
		obs_source_skip_video_filter(filter->context);
	} else {
		const enum gs_color_format format = gs_get_format_from_space(source_space);
		if (obs_source_process_filter_begin_with_color_space(filter->context, format, source_space,
								     OBS_ALLOW_DIRECT_RENDERING)) {
			filter->texwidth = (float)obs_source_get_width(obs_filter_get_target(filter->context));
			filter->texheight = (float)obs_source_get_height(obs_filter_get_target(filter->context));

			struct vec2 size_vec;
			vec2_set(&size_vec, filter->texwidth, filter->texheight);

			gs_effect_set_float(filter->radius_param, (float)filter->radius);
			gs_effect_set_vec2(filter->size_param, &size_vec);

			gs_blend_state_push();
			gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);

			obs_source_process_filter_end(filter->context, filter->effect, 0, 0);

			gs_blend_state_pop();
		}
	}
}

static obs_properties_t *rounded_corners_properties(void *data)
{
	obs_properties_t *props = obs_properties_create();

	obs_properties_add_int_slider(props, "radius", "Corner Radius (px)", 0, 500, 1);

	UNUSED_PARAMETER(data);
	return props;
}

static void rounded_corners_defaults(obs_data_t *settings)
{
	obs_data_set_default_int(settings, "radius", 20);
}

static enum gs_color_space rounded_corners_get_color_space(void *data, size_t count,
							  const enum gs_color_space *preferred_spaces)
{
	UNUSED_PARAMETER(count);
	UNUSED_PARAMETER(preferred_spaces);

	const enum gs_color_space potential_spaces[] = {
		GS_CS_SRGB,
		GS_CS_SRGB_16F,
		GS_CS_709_EXTENDED,
	};

	struct rounded_corners_data *const filter = data;
	const enum gs_color_space source_space = obs_source_get_color_space(
		obs_filter_get_target(filter->context), OBS_COUNTOF(potential_spaces), potential_spaces);

	return source_space;
}

struct obs_source_info rounded_corners_filter = {
	.id = "rounded_corners_filter",
	.type = OBS_SOURCE_TYPE_FILTER,
	.output_flags = OBS_SOURCE_VIDEO,
	.get_name = rounded_corners_getname,
	.create = rounded_corners_create,
	.destroy = rounded_corners_destroy,
	.video_render = rounded_corners_render,
	.update = rounded_corners_update,
	.get_properties = rounded_corners_properties,
	.get_defaults = rounded_corners_defaults,
	.video_get_color_space = rounded_corners_get_color_space,
};
