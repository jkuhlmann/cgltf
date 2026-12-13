// Checks that little-endian file data is read and written correctly whatever the host byte order is.
// All file data below is spelled out as bytes so that the test does not depend on the host.
#define CGLTF_IMPLEMENTATION
#define CGLTF_WRITE_IMPLEMENTATION
#include "../cgltf_write.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(cond) do { if (!(cond)) { fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #cond); exit(1); } } while (0)

static uint8_t bin[] = {
	0x00, 0x00, 0x80, 0x3F, 0x00, 0x00, 0x20, 0xC0, // 0: float 1.0, -2.5
	0x01, 0x00, 0x02, 0x01, 0xFF, 0xFF, 0x00, 0x80, // 8: u16 1, 258, 65535, 32768 / s16 1, 258, -1, -32768
	0x01, 0x00, 0x00, 0x00, 0x04, 0x03, 0x02, 0x01, // 16: u32 1, 0x01020304
	0x01, 0x00, 0x00, 0x00,                         // 24: u16 sparse index 1, padding
	0x00, 0x00, 0x40, 0x40,                         // 28: float 3.0
	0x01, 0x00, 0x00, 0x00,                         // 32: u32 sparse index 1
};

static void init_accessor(cgltf_accessor* accessor, cgltf_buffer_view* view, cgltf_size offset, cgltf_type type, cgltf_component_type component_type, cgltf_size count)
{
	memset(accessor, 0, sizeof(*accessor));
	accessor->buffer_view = view;
	accessor->offset = offset;
	accessor->type = type;
	accessor->component_type = component_type;
	accessor->count = count;
	accessor->stride = cgltf_calc_size(type, component_type);
}

static void test_accessors()
{
	cgltf_buffer buffer = {};
	buffer.data = bin;
	buffer.size = sizeof(bin);
	cgltf_buffer_view view = {};
	view.buffer = &buffer;
	view.size = sizeof(bin);

	cgltf_accessor a;
	cgltf_float f[4];
	cgltf_uint u[4];
	uint16_t u16[4];
	uint32_t u32[4];

	// Floats, both packed (bulk copy) and strided (element by element)
	init_accessor(&a, &view, 0, cgltf_type_scalar, cgltf_component_type_r_32f, 2);
	CHECK(cgltf_accessor_read_float(&a, 1, f, 1) && f[0] == -2.5f);
	CHECK(cgltf_accessor_unpack_floats(&a, f, 2) == 2 && f[0] == 1.0f && f[1] == -2.5f);
	a.stride = 28;
	CHECK(cgltf_accessor_unpack_floats(&a, f, 2) == 2 && f[0] == 1.0f && f[1] == 3.0f);

	// 16-bit integers
	init_accessor(&a, &view, 8, cgltf_type_scalar, cgltf_component_type_r_16u, 4);
	CHECK(cgltf_accessor_read_index(&a, 1) == 258);
	CHECK(cgltf_accessor_read_uint(&a, 1, u, 1) && u[0] == 258);
	CHECK(cgltf_accessor_read_float(&a, 1, f, 1) && f[0] == 258.0f);
	CHECK(cgltf_accessor_unpack_indices(&a, u16, 2, 4) == 4 && u16[0] == 1 && u16[1] == 258 && u16[2] == 65535 && u16[3] == 32768);
	CHECK(cgltf_accessor_unpack_indices(&a, u32, 4, 4) == 4 && u32[0] == 1 && u32[1] == 258 && u32[2] == 65535 && u32[3] == 32768);
	a.normalized = 1;
	CHECK(cgltf_accessor_read_float(&a, 2, f, 1) && f[0] == 1.0f);

	init_accessor(&a, &view, 8, cgltf_type_vec2, cgltf_component_type_r_16u, 2);
	CHECK(cgltf_accessor_unpack_indices(&a, u16, 2, 4) == 4 && u16[0] == 1 && u16[1] == 258 && u16[2] == 65535 && u16[3] == 32768);

	init_accessor(&a, &view, 8, cgltf_type_scalar, cgltf_component_type_r_16, 4);
	CHECK(cgltf_accessor_read_float(&a, 1, f, 1) && f[0] == 258.0f);
	CHECK(cgltf_accessor_read_float(&a, 3, f, 1) && f[0] == -32768.0f);
	CHECK(cgltf_accessor_read_uint(&a, 2, u, 1) && u[0] == (cgltf_uint)-1);
	a.normalized = 1;
	CHECK(cgltf_accessor_read_float(&a, 2, f, 1) && f[0] == -1 / 32767.0f);

	// 32-bit integers
	init_accessor(&a, &view, 16, cgltf_type_scalar, cgltf_component_type_r_32u, 2);
	CHECK(cgltf_accessor_read_index(&a, 1) == 0x01020304);
	CHECK(cgltf_accessor_read_uint(&a, 1, u, 1) && u[0] == 0x01020304);
	CHECK(cgltf_accessor_unpack_indices(&a, u32, 4, 2) == 2 && u32[0] == 1 && u32[1] == 0x01020304);

	// Sparse accessors, with both index sizes
	for (int i = 0; i < 2; ++i)
	{
		init_accessor(&a, &view, 0, cgltf_type_scalar, cgltf_component_type_r_32f, 2);
		a.is_sparse = 1;
		a.sparse.count = 1;
		a.sparse.indices_buffer_view = &view;
		a.sparse.indices_byte_offset = i ? 32 : 24;
		a.sparse.indices_component_type = i ? cgltf_component_type_r_32u : cgltf_component_type_r_16u;
		a.sparse.values_buffer_view = &view;
		a.sparse.values_byte_offset = 28;
		CHECK(cgltf_accessor_read_float(&a, 0, f, 1) && f[0] == 1.0f);
		CHECK(cgltf_accessor_read_float(&a, 1, f, 1) && f[0] == 3.0f);
		CHECK(cgltf_accessor_unpack_floats(&a, f, 2) == 2 && f[0] == 1.0f && f[1] == 3.0f);
	}
}

static void test_glb()
{
	static const uint8_t glb[] = {
		'g', 'l', 'T', 'F', 2, 0, 0, 0, 64, 0, 0, 0,
		28, 0, 0, 0, 'J', 'S', 'O', 'N',
		'{', '"', 'a', 's', 's', 'e', 't', '"', ':', '{', '"', 'v', 'e', 'r', 's', 'i', 'o', 'n', '"', ':', '"', '2', '.', '0', '"', '}', '}', ' ',
		8, 0, 0, 0, 'B', 'I', 'N', 0,
		1, 2, 3, 4, 5, 6, 7, 8,
	};
	const char* path = "out_endian.glb";

	cgltf_options options = {};
	cgltf_data* data = NULL;
	CHECK(cgltf_parse(&options, glb, sizeof(glb), &data) == cgltf_result_success);
	CHECK(data->file_type == cgltf_file_type_glb);
	CHECK(data->bin_size == 8 && memcmp(data->bin, glb + 56, 8) == 0);

	options.type = cgltf_file_type_glb;
	CHECK(cgltf_write_file(&options, path, data) == cgltf_result_success);
	cgltf_free(data);

	// Check the bytes of every header field: a reader with the same mistake as the writer would not notice.
	uint8_t out[1024];
	FILE* file = fopen(path, "rb");
	CHECK(file);
	size_t size = fread(out, 1, sizeof(out), file);
	fclose(file);
	remove(path);
	CHECK(size > 36 && size < sizeof(out) && size % 4 == 0);
	CHECK(memcmp(out, glb, 8) == 0);
	CHECK(out[8] == (size & 0xff) && out[9] == (size >> 8) && out[10] == 0 && out[11] == 0);
	size_t json_size = size - 12 - 8 - 8 - 8;
	CHECK(out[12] == (json_size & 0xff) && out[13] == (json_size >> 8) && out[14] == 0 && out[15] == 0);
	CHECK(memcmp(out + 16, "JSON", 4) == 0);
	CHECK(memcmp(out + size - 16, glb + 48, 16) == 0);
}

int main()
{
	test_accessors();
	test_glb();
	return 0;
}
