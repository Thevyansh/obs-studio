#include <obs-module.h>
#include <graphics/vec2.h>

struct better_crop_filter_data {
	obs_source_t *context;

	gs_effect_t *effect;
	gs_eparam_t *param_mul;
	gs_eparam_t *param_add;
	gs_eparam_t *param_multiplier;
	gs_eparam_t *param_crop_size;
	gs_eparam_t *param_corner_radius;

	int left;
	int right;
	int top;
	int bottom;
	int abs_cx;
	int abs_cy;
	int width;
	int height;
	int radius;
	bool absolute;
	bool bypass;

	struct vec2 mul_val;
	struct vec2 add_val;
};

static const char *better_crop_filter_get_name(void *unused)
{
	UNUSED_PARAMETER(unused);
	return "Better Crop";
}

static void *better_crop_filter_create(obs_data_t *settings, obs_source_t *context)
{
	struct better_crop_filter_data *filter = bzalloc(sizeof(*filter));
	char *effect_path = obs_module_file("better_crop_filter.effect");

	filter->context = context;

	obs_enter_graphics();
	filter->effect = gs_effect_create_from_file(effect_path, NULL);
	obs_leave_graphics();

	bfree(effect_path);

	if (!filter->effect) {
		bfree(filter);
		return NULL;
	}

	filter->param_mul = gs_effect_get_param_by_name(filter->effect, "mul_val");
	filter->param_add = gs_effect_get_param_by_name(filter->effect, "add_val");
	filter->param_multiplier = gs_effect_get_param_by_name(filter->effect, "multiplier");
	filter->param_crop_size = gs_effect_get_param_by_name(filter->effect, "crop_size");
	filter->param_corner_radius = gs_effect_get_param_by_name(filter->effect, "corner_radius");

	obs_source_update(context, settings);
	return filter;
}

static void better_crop_filter_destroy(void *data)
{
	struct better_crop_filter_data *filter = data;

	obs_enter_graphics();
	gs_effect_destroy(filter->effect);
	obs_leave_graphics();

	bfree(filter);
}

static void better_crop_filter_update(void *data, obs_data_t *settings)
{
	struct better_crop_filter_data *filter = data;

	filter->absolute = !obs_data_get_bool(settings, "relative");
	filter->left = (int)obs_data_get_int(settings, "left");
	filter->top = (int)obs_data_get_int(settings, "top");
	filter->right = (int)obs_data_get_int(settings, "right");
	filter->bottom = (int)obs_data_get_int(settings, "bottom");
	filter->abs_cx = (int)obs_data_get_int(settings, "cx");
	filter->abs_cy = (int)obs_data_get_int(settings, "cy");
	filter->radius = (int)obs_data_get_int(settings, "radius");
	filter->bypass = obs_data_get_bool(settings, "bypass");
}

static bool relative_clicked(obs_properties_t *props, obs_property_t *p, obs_data_t *settings)
{
	bool relative = obs_data_get_bool(settings, "relative");

	obs_property_set_description(obs_properties_get(props, "left"), relative ? "Left" : "X");
	obs_property_set_description(obs_properties_get(props, "top"), relative ? "Top" : "Y");

	obs_property_set_visible(obs_properties_get(props, "right"), relative);
	obs_property_set_visible(obs_properties_get(props, "bottom"), relative);
	obs_property_set_visible(obs_properties_get(props, "cx"), !relative);
	obs_property_set_visible(obs_properties_get(props, "cy"), !relative);

	UNUSED_PARAMETER(p);
	return true;
}

static obs_properties_t *better_crop_filter_properties(void *data)
{
	obs_properties_t *props = obs_properties_create();

	obs_property_t *p = obs_properties_add_bool(props, "relative", "Relative");

	obs_property_set_modified_callback(p, relative_clicked);

	obs_properties_add_int(props, "left", "Left", -8192, 8192, 1);
	obs_properties_add_int(props, "top", "Top", -8192, 8192, 1);
	obs_properties_add_int(props, "right", "Right", -8192, 8192, 1);
	obs_properties_add_int(props, "bottom", "Bottom", -8192, 8192, 1);
	obs_properties_add_int(props, "cx", "Width", 0, 8192, 1);
	obs_properties_add_int(props, "cy", "Height", 0, 8192, 1);
	obs_properties_add_int(props, "radius", "Corner Radius", 0, 4096, 1);

	UNUSED_PARAMETER(data);
	return props;
}

static void better_crop_filter_defaults(obs_data_t *settings)
{
	obs_data_set_default_bool(settings, "relative", true);
}

static void calc_crop_dimensions(struct better_crop_filter_data *filter, struct vec2 *mul_val, struct vec2 *add_val)
{
	obs_source_t *target = obs_filter_get_target(filter->context);
	uint32_t width;
	uint32_t height;

	if (!target) {
		return;
	} else {
		width = obs_source_get_base_width(target);
		height = obs_source_get_base_height(target);
	}

	if (filter->absolute) {
		filter->width = filter->abs_cx;
		filter->height = filter->abs_cy;
	} else {
		filter->width = (int)width - filter->left - filter->right;
		filter->height = (int)height - filter->top - filter->bottom;
	}

	if (filter->width < 1)
		filter->width = 1;
	if (filter->height < 1)
		filter->height = 1;

	if (width) {
		mul_val->x = (float)filter->width / (float)width;
		add_val->x = (float)filter->left / (float)width;
	}

	if (height) {
		mul_val->y = (float)filter->height / (float)height;
		add_val->y = (float)filter->top / (float)height;
	}
}

static void better_crop_filter_tick(void *data, float seconds)
{
	struct better_crop_filter_data *filter = data;

	vec2_zero(&filter->mul_val);
	vec2_zero(&filter->add_val);
	calc_crop_dimensions(filter, &filter->mul_val, &filter->add_val);

	UNUSED_PARAMETER(seconds);
}

static const char *get_tech_name_and_multiplier(enum gs_color_space current_space, enum gs_color_space source_space,
						float *multiplier)
{
	const char *tech_name = "Draw";
	*multiplier = 1.f;

	switch (source_space) {
	case GS_CS_SRGB:
	case GS_CS_SRGB_16F:
		if (current_space == GS_CS_709_SCRGB) {
			tech_name = "DrawMultiply";
			*multiplier = obs_get_video_sdr_white_level() / 80.0f;
		}
		break;
	case GS_CS_709_EXTENDED:
		switch (current_space) {
		case GS_CS_SRGB:
		case GS_CS_SRGB_16F:
			tech_name = "DrawTonemap";
			break;
		case GS_CS_709_SCRGB:
			tech_name = "DrawMultiply";
			*multiplier = obs_get_video_sdr_white_level() / 80.0f;
			break;
		case GS_CS_709_EXTENDED:
			break;
		}
		break;
	case GS_CS_709_SCRGB:
		switch (current_space) {
		case GS_CS_SRGB:
		case GS_CS_SRGB_16F:
			tech_name = "DrawMultiplyTonemap";
			*multiplier = 80.0f / obs_get_video_sdr_white_level();
			break;
		case GS_CS_709_EXTENDED:
			tech_name = "DrawMultiply";
			*multiplier = 80.0f / obs_get_video_sdr_white_level();
			break;
		case GS_CS_709_SCRGB:
			break;
		}
	}

	return tech_name;
}

static void better_crop_filter_render(void *data, gs_effect_t *effect)
{
	UNUSED_PARAMETER(effect);

	struct better_crop_filter_data *filter = data;

	if (filter->bypass) {
		obs_source_skip_video_filter(filter->context);
		return;
	}

	const enum gs_color_space preferred_spaces[] = {
		GS_CS_SRGB,
		GS_CS_SRGB_16F,
		GS_CS_709_EXTENDED,
	};

	const enum gs_color_space source_space = obs_source_get_color_space(
		obs_filter_get_target(filter->context), OBS_COUNTOF(preferred_spaces), preferred_spaces);
	float multiplier;
	const char *technique = get_tech_name_and_multiplier(gs_get_color_space(), source_space, &multiplier);
	const enum gs_color_format format = gs_get_format_from_space(source_space);
	if (obs_source_process_filter_begin_with_color_space(filter->context, format, source_space,
							     OBS_NO_DIRECT_RENDERING)) {
		gs_effect_set_vec2(filter->param_mul, &filter->mul_val);
		gs_effect_set_vec2(filter->param_add, &filter->add_val);
		gs_effect_set_float(filter->param_multiplier, multiplier);

		struct vec2 crop_size_val;
		crop_size_val.x = (float)filter->width;
		crop_size_val.y = (float)filter->height;
		gs_effect_set_vec2(filter->param_crop_size, &crop_size_val);
		gs_effect_set_float(filter->param_corner_radius, (float)filter->radius);

		gs_blend_state_push();
		gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);

		obs_source_process_filter_tech_end(filter->context, filter->effect, filter->width, filter->height,
						   technique);

		gs_blend_state_pop();
	}
}

static uint32_t better_crop_filter_width(void *data)
{
	struct better_crop_filter_data *crop = data;
	if (crop->bypass) {
		obs_source_t *target = obs_filter_get_target(crop->context);
		return target ? obs_source_get_base_width(target) : 1;
	}
	return (uint32_t)crop->width;
}

static uint32_t better_crop_filter_height(void *data)
{
	struct better_crop_filter_data *crop = data;
	if (crop->bypass) {
		obs_source_t *target = obs_filter_get_target(crop->context);
		return target ? obs_source_get_base_height(target) : 1;
	}
	return (uint32_t)crop->height;
}

static enum gs_color_space better_crop_filter_get_color_space(void *data, size_t count,
							       const enum gs_color_space *preferred_spaces)
{
	const enum gs_color_space potential_spaces[] = {
		GS_CS_SRGB,
		GS_CS_SRGB_16F,
		GS_CS_709_EXTENDED,
	};

	struct better_crop_filter_data *const filter = data;
	const enum gs_color_space source_space = obs_source_get_color_space(
		obs_filter_get_target(filter->context), OBS_COUNTOF(potential_spaces), potential_spaces);

	enum gs_color_space space = source_space;
	for (size_t i = 0; i < count; ++i) {
		space = preferred_spaces[i];
		if (space == source_space)
			break;
	}

	return space;
}

struct obs_source_info better_crop_filter = {
	.id = "better_crop_filter",
	.type = OBS_SOURCE_TYPE_FILTER,
	.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_SRGB,
	.get_name = better_crop_filter_get_name,
	.create = better_crop_filter_create,
	.destroy = better_crop_filter_destroy,
	.update = better_crop_filter_update,
	.get_properties = better_crop_filter_properties,
	.get_defaults = better_crop_filter_defaults,
	.video_tick = better_crop_filter_tick,
	.video_render = better_crop_filter_render,
	.get_width = better_crop_filter_width,
	.get_height = better_crop_filter_height,
	.video_get_color_space = better_crop_filter_get_color_space,
};
