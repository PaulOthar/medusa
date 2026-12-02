#include "medusa_image/handler.h"

#include "medusa_image/util.h"

int medusa_image_handler_raster_isometric_floor(asset_image* src, asset_image* dest, int x_src, int y_src, int width, int height, int x_dest, int y_dest){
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

	if(width == 0){ width = src_width; }
	if(height == 0){ height = src_height; }

	for(int y = 0, src_y = y_src; y < height; y++, src_y++){
		if(src_y < 0){ continue; } else if(src_y >= src_height){ return 0; }
		if(x_dest > (dest_width - 2)){ continue; } else if(y_dest > (dest_height - 2)){ return 0; }

		int src_y_off = src_y * src_width;

		int temp_x_dest = x_dest;
		int temp_y_dest = y_dest;
		for(int x = 0, src_x = x_src; x < width; x++, src_x++, temp_x_dest += 2, temp_y_dest++){
			if(src_x < 0){ continue; } else if(src_x >= src_width){ break; }
			if(temp_x_dest < 0){ continue; } else if(temp_x_dest > (dest_width - 2)){ break; }
			if(temp_y_dest < 0){ continue; } else if(temp_y_dest > (dest_height - 2)){ break; }

			uint32_t value = get_func(src, src_x + src_y_off);
			if(!value){ continue; }

			int dest_ptr = temp_x_dest + (temp_y_dest * dest_width);

			//Top left
			set_func(dest, dest_ptr, value);

			//Top right
			set_func(dest, dest_ptr + 1, value);

			//Bottom left
			set_func(dest, dest_ptr + dest_width, value);

			//Bottom right
			set_func(dest, dest_ptr + 1 + dest_width, value);
		}
		x_dest -= 2;
		y_dest += 1;
	}

	return 0;
}

int medusa_image_handler_raster_isometric_wall_right(asset_image* src, asset_image* dest, int x_src, int y_src, int width, int height, int x_dest, int y_dest){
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

	if(width == 0){ width = src_width; }
	if(height == 0){ height = src_height; }

	for(int y = 0, src_y = y_src; y < height; y++, src_y++){
		if(src_y < 0){ continue; } else if(src_y >= src_height){ return 0; }
		if(x_dest > dest_width){ return 0; } else if(y_dest > dest_height){ return 0; }

		int src_y_off = src_y * src_width;

		int temp_x_dest = x_dest;
		int temp_y_dest = y_dest;
		for(int x = 0, src_x = x_src; x < width; x++, src_x++, temp_x_dest += 2, temp_y_dest++){
			if(src_x < 0){ continue; } else if(src_x >= src_width){ break; }
			if(temp_x_dest < 0){ continue; } else if(temp_x_dest > (dest_width - 1)){ break; }
			if(temp_y_dest < 0){ continue; } else if(temp_y_dest > (dest_height - 2)){ break; }

			uint32_t value = get_func(src, src_x + src_y_off);
			if(!value){ continue; }

			int dest_ptr = temp_x_dest + (temp_y_dest * dest_width);

			set_func(dest, dest_ptr, value);
			set_func(dest, dest_ptr + dest_width, value);
			set_func(dest, dest_ptr + 1 + dest_width, value);
			set_func(dest, dest_ptr + 1 + dest_width * 2, value);
		}
		y_dest += 2;
	}

	return 0;
}

int medusa_image_handler_raster_isometric_wall_left(asset_image* src, asset_image* dest, int x_src, int y_src, int width, int height, int x_dest, int y_dest){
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

	if(width == 0){ width = src_width; }
	if(height == 0){ height = src_height; }

	for(int y = 0, src_y = y_src; y < height; y++, src_y++){
		if(src_y < 0){ continue; } else if(src_y >= src_height){ return 0; }
		if(x_dest < 1){ return 0; } else if(y_dest > dest_height){ return 0; }

		int src_y_off = src_y * src_width;

		int temp_x_dest = x_dest;
		int temp_y_dest = y_dest;
		for(int x = 0, src_x = x_src; x < width; x++, src_x++, temp_x_dest -= 2, temp_y_dest++){
			if(src_x < 0){ continue; } else if(src_x >= src_width){ break; }
			if(temp_x_dest < 0){ continue; } else if(temp_x_dest > dest_width){ break; }
			if(temp_y_dest < 0){ continue; } else if(temp_y_dest > dest_height){ break; }

			uint32_t value = get_func(src, src_x + src_y_off);
			if(!value){ continue; }

			int dest_ptr = temp_x_dest + (temp_y_dest * dest_width);

			set_func(dest, dest_ptr, value);
			set_func(dest, dest_ptr + dest_width, value);
			set_func(dest, dest_ptr - 1 + dest_width, value);
			set_func(dest, dest_ptr - 1 + dest_width * 2, value);
		}
		y_dest += 2;
	}

	return 0;
}
