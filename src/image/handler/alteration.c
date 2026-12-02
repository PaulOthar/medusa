#include "medusa_image/handler.h"

#include <string.h>

#include "medusa_image/util.h"

//Rule for implementation: Always assume that dest is src

int medusa_image_handler_greyscale(asset_image* src, asset_image* dest){
	int code = medusa_image_validate_equivalent(src, dest);
	if(code){ return code; }

	//Up to here, they are equivalent (albeit, possibly not equal)
	dest->meta = src->meta;

	if(src->meta.bits_per_pixel < 16){
		uint32_t* palette_src = src->palette;
		uint32_t* palette_dest = dest->palette;
		for(int i = 0; i < src->meta.palette_entries; i++){
			uint32_t color = palette_src[i];
			color = medusa_image_util_pixel_to_greyscale(color);
			palette_dest[i] = color;
		}
		if(src->data == dest->data){ return 0; }//If they are equal, then they already are copied over
		memcpy(dest->data, src->data, src->effective_data_size);
		return 0;
	}

	medusa_image_get_function get_pixel = medusa_image_function_get_pixel(src->meta.bits_per_pixel);

	int image_size = medusa_image_calc_image_size(src);
	for(int i = 0; i < image_size; i++){
		uint32_t color = get_pixel(src, i);
		color = medusa_image_util_pixel_to_greyscale(color);
		medusa_image_set_pixel(dest, i, color);
	}

	return 0;
}

int medusa_image_handler_crop(asset_image* src, asset_image* dest, int x_src, int y_src, int width, int height, int x_dest, int y_dest){
	medusa_image_get_function get_func = medusa_image_function_get_pixel(src->meta.bits_per_pixel);
	medusa_image_set_function set_func = medusa_image_function_set_pixel(dest->meta.bits_per_pixel);

	int bpp = dest->meta.bits_per_pixel;
	if(bpp < 16){//If in indexed mode, only allow same bittage operations
		if(bpp != src->meta.bits_per_pixel){ return IMAGE_COMMON_CODE_GENERIC_ERROR; }
		get_func = medusa_image_function_get_palette_index(bpp);
		set_func = medusa_image_function_set_palette_index(bpp);
	}

	int src_width = src->meta.width, src_height = src->meta.height;
	int dest_width = dest->meta.width, dest_height = dest->meta.height;

	int src_offset = x_src + (y_src * src_width);
	int dest_offset = x_dest + (y_dest * dest_width);

	int dw_m_sw = dest_width - src_width;
	int dh_m_dh = dest_height - src_height;

	int minx = x_dest < 0 ? (-x_dest) : 0;
	int maxx = x_dest > dw_m_sw ? src_width - (x_dest - dw_m_sw) : src_width;
	if((maxx - minx) > width && width > 0){ maxx = minx + width; }

	int miny = y_dest < 0 ? (-y_dest) : 0;
	int maxy = y_dest > dh_m_dh ? src_height - (y_dest - dh_m_dh) : src_height;
	if((maxy - miny) > height && height > 0){ maxy = miny + height; }

	int minx_src = x_src < 0 ? (-x_src) : 0;
	int miny_src = y_src < 0 ? (-y_src) : 0;

	int src_ptr = minx_src + (miny_src * src_width) + src_offset;
	int dest_ptr = minx + (miny * dest_width) + dest_offset;

	int initial_src_ptr = src_ptr;
	int initial_dest_ptr = dest_ptr;

	for(int i = miny; i < maxy; i++){
		for(int l = minx; l < maxx; l++, dest_ptr++, src_ptr++){
			uint32_t value = get_func(src, src_ptr);
			if(!value){ continue; }
			set_func(dest, dest_ptr, value);
		}
		initial_dest_ptr += dest_width; dest_ptr = initial_dest_ptr;
		initial_src_ptr += src_width; src_ptr = initial_src_ptr;
	}

	return 0;
}
