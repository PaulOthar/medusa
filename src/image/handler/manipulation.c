#include "medusa_image/handler.h"

#include <string.h>

#include "medusa_image/common.h"
#include "medusa_image/util.h"
#include "medusa_util.h"

//Rule for implementation: Always assume that dest is src

//---------------------------------------------------------------------------------------------------
// Vertical flip
//---------------------------------------------------------------------------------------------------

static void _flip_vertical_bytes(asset_image* src, asset_image* dest){
	int width = src->meta.width;
	int height = src->meta.height;

	int line_bytes = (width * src->meta.bits_per_pixel) / 8;

	uint8_t* src_ptr = src->data;
	uint8_t* dest_ptr = dest->data;

	int index_top = 0;
	int index_bot = (height - 1) * line_bytes;

	for(; index_top < index_bot;){
		for(int i = 0; i < line_bytes; i++){
			int top = src_ptr[i + index_top];
			int bot = src_ptr[i + index_bot];
			//Looks stupid, but remember, it may be the same buffer
			dest_ptr[i + index_top] = bot;
			dest_ptr[i + index_bot] = top;
		}
		index_top += line_bytes;
		index_bot -= line_bytes;
	}
}

static void _flip_vertical_bits(asset_image* src, asset_image* dest){
	int width = src->meta.width;
	int height = src->meta.height;

	int line_bits = width * src->meta.bits_per_pixel;
	int line_bytes = (line_bits + 7) / 8;

	void* src_ptr = src->data;
	void* dest_ptr = dest->data;

	int index_top = 0;
	int index_bot = (height - 1) * line_bits;

	uint8_t top_buffer[line_bytes];
	uint8_t bot_buffer[line_bytes];

	for(; index_top < index_bot;){
		medusa_util_copy_bits_new(src_ptr, index_top, top_buffer, 0, line_bits);
		medusa_util_copy_bits_new(src_ptr, index_bot, bot_buffer, 0, line_bits);

		medusa_util_copy_bits_new(bot_buffer, 0, dest_ptr, index_top, line_bits);
		medusa_util_copy_bits_new(top_buffer, 0, dest_ptr, index_bot, line_bits);

		index_top += line_bits;
		index_bot -= line_bits;
	}
}

int medusa_image_handler_flip_vertical(asset_image* src, asset_image* dest){
	int code = medusa_image_validate_equivalent(src, dest);
	if(code & IMAGE_COMMON_CODE_MISSING_DATA){ return code; }//If a data error was thrown

	dest->meta = src->meta;

	if(src->meta.bits_per_pixel >= 8){ _flip_vertical_bytes(src, dest); }
	else{ _flip_vertical_bits(src, dest); }

	return code;
}

//---------------------------------------------------------------------------------------------------
// Horizontal flip
//---------------------------------------------------------------------------------------------------

static void _flip_horizontal_line(asset_image* src, asset_image* dest, medusa_image_get_function get, medusa_image_set_function set, int line){
	int width = src->meta.width;
	int start = width * line;
	int end = start + width - 1;

	for(; start < end; start++, end--){
		uint32_t left = get(src, start);
		uint32_t right = get(src, end);

		set(dest, start, right);
		set(dest, end, left);
	}
}

int medusa_image_handler_flip_horizontal(asset_image* src, asset_image* dest){
	int code = medusa_image_validate_equivalent(src, dest);
	if(code & IMAGE_COMMON_CODE_MISSING_DATA){ return code; }//If a data error was thrown

	dest->meta = src->meta;

	medusa_image_get_function getter = medusa_image_function_get_pixel(src->meta.bits_per_pixel);
	medusa_image_set_function setter = medusa_image_function_set_pixel(src->meta.bits_per_pixel);

	if(src->meta.bits_per_pixel < 16){
		getter = medusa_image_function_get_palette_index(src->meta.bits_per_pixel);
		setter = medusa_image_function_set_palette_index(src->meta.bits_per_pixel);
	}

	int height = src->meta.height;

	for(int i = 0; i < height; i++){
		_flip_horizontal_line(src, dest, getter, setter, i);
	}

	return code;
}

//---------------------------------------------------------------------------------------------------
// Rotation
//---------------------------------------------------------------------------------------------------

#include <stdlib.h>

typedef int (*_rotated_index_function)(int index, int width, int height);

int _rotated_index_90(int index, int width, int height){
	int x = index % width;
	int y = index / width;

	return x * height + (height - 1 - y);
}

int _rotated_index_180(int index, int width, int height){
	int x = index % width;
	int y = index / width;

	return (height - 1 - y) * width + (width - 1 - x);
}

int _rotated_index_270(int index, int width, int height){
	int x = index % width;
	int y = index / width;

	return (width - 1 - x) * height + y;
}

int _rotate_image(asset_image* src, asset_image* dest, _rotated_index_function rot){
	int code = medusa_image_validate_equivalent(src, dest);
	if(code & IMAGE_COMMON_CODE_MISSING_DATA){ return code; }//If a data error was thrown

	dest->meta = src->meta;

	medusa_image_get_function getter = medusa_image_function_get_pixel(src->meta.bits_per_pixel);
	medusa_image_set_function setter = medusa_image_function_set_pixel(src->meta.bits_per_pixel);

	if(src->meta.bits_per_pixel < 16){
		getter = medusa_image_function_get_palette_index(src->meta.bits_per_pixel);
		setter = medusa_image_function_set_palette_index(src->meta.bits_per_pixel);
	}

	int width = src->meta.width;
	int height = src->meta.height;
	int size = width * height;

	int same_buffer = src->data == dest->data;

	asset_image local_dest = dest[0];
	local_dest.meta.width = height;
	local_dest.meta.height = width;

	if(same_buffer){//if they use the same buffer, then we must set a temporary buffer for dest
		if(dest->data_size >= (2 * dest->effective_data_size)){//If we have enough memory, then dont bother mallocing
			uint8_t* offset = dest->data;
			offset += dest->effective_data_size;
			local_dest.data = offset;
			same_buffer |= 2;
		} else{//Not enough mana
			local_dest.data = malloc(dest->effective_data_size);
		}
	}

	for(int i = 0; i < size; i++){
		int pos = rot(i, width, height);
		setter(&local_dest, pos, getter(src, i));
	}

	if(same_buffer){
		memcpy(src->data, local_dest.data, dest->effective_data_size);
		if(same_buffer == 1){//If it is just the same buffer, not a bigger buffer
			free(local_dest.data);
		}
		local_dest.data = src->data;
	}

	dest[0] = local_dest;

	return code;
}

int medusa_image_handler_rotate_90(asset_image* src, asset_image* dest){
	return _rotate_image(src, dest, _rotated_index_90);
}

int medusa_image_handler_rotate_180(asset_image* src, asset_image* dest){
	return _rotate_image(src, dest, _rotated_index_180);
}

int medusa_image_handler_rotate_270(asset_image* src, asset_image* dest){
	return _rotate_image(src, dest, _rotated_index_270);
}
