#define CGLTF_IMPLEMENTATION
#define CGLTF_WRITE_IMPLEMENTATION
#include "../cgltf_write.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

static int failures = 0;

static void check(bool condition, const char* message)
{
	if (!condition)
	{
		fprintf(stderr, "FAIL: %s\n", message);
		++failures;
	}
}

static std::string make_scene(const char* draco_id)
{
	std::string json = "{";
	json += "\"asset\": {\"version\": \"2.0\"},";
	json += "\"extensionsUsed\": [\"KHR_draco_mesh_compression\"],";
	json += "\"buffers\": [{\"byteLength\": 64}],";
	json += "\"bufferViews\": [{\"buffer\": 0, \"byteLength\": 64}],";
	json += "\"accessors\": [";
	json += "{\"componentType\": 5126, \"count\": 3, \"type\": \"VEC3\", \"min\": [0, 0, 0], \"max\": [1, 1, 0]},";
	json += "{\"componentType\": 5123, \"count\": 3, \"type\": \"SCALAR\"}";
	json += "],";
	json += "\"meshes\": [{\"primitives\": [{";
	json += "\"attributes\": {\"POSITION\": 0},";
	json += "\"indices\": 1,";
	json += "\"extensions\": {\"KHR_draco_mesh_compression\": {\"bufferView\": 0, \"attributes\": {\"POSITION\": ";
	json += draco_id;
	json += "}}}";
	json += "}]}]";
	json += "}";
	return json;
}

static cgltf_size draco_attribute_id(const cgltf_data* data, const cgltf_attribute* attribute)
{
	return (cgltf_size)((const char*)attribute->data - (const char*)data->accessors) / sizeof(cgltf_accessor);
}

static void check_scene(const char* draco_id)
{
	std::string json = make_scene(draco_id);

	cgltf_options options = {};
	cgltf_data* data = NULL;
	cgltf_result result = cgltf_parse(&options, json.c_str(), json.size(), &data);
	if (result != cgltf_result_success)
	{
		fprintf(stderr, "FAIL: draco attribute ID %s: cgltf_parse returned %d\n", draco_id, (int)result);
		++failures;
		return;
	}

	check(cgltf_validate(data) == cgltf_result_success, "cgltf_validate failed");
	check(data->meshes_count == 1 && data->meshes[0].primitives_count == 1, "unexpected mesh count");

	const cgltf_primitive& prim = data->meshes[0].primitives[0];
	check(prim.has_draco_mesh_compression, "missing draco extension");
	check(prim.draco_mesh_compression.attributes_count == 1, "unexpected draco attribute count");

	if (prim.draco_mesh_compression.attributes_count == 1)
	{
		const cgltf_attribute* attribute = &prim.draco_mesh_compression.attributes[0];
		check(strcmp(attribute->name, "POSITION") == 0, "unexpected draco attribute name");
		check(attribute->type == cgltf_attribute_type_position && attribute->index == 0, "unexpected draco attribute type");
		check(draco_attribute_id(data, attribute) == (cgltf_size)atoi(draco_id), "draco attribute ID was not preserved");
	}

	check(prim.attributes_count == 1 && prim.attributes[0].data == &data->accessors[0], "primitive attribute mapping changed");
	check(prim.indices == &data->accessors[1], "primitive index mapping changed");

	cgltf_options write_options = {};
	cgltf_size size = cgltf_write(&write_options, NULL, 0, data);
	check(size > 0, "cgltf_write returned zero size");

	std::string written(size, '\0');
	check(cgltf_write(&write_options, &written[0], size, data) == size, "cgltf_write size mismatch");

	std::string expected = std::string("\"POSITION\": ") + draco_id;
	check(written.find(expected) != std::string::npos, "written draco attribute ID was not preserved");

	cgltf_data* reparsed = NULL;
	result = cgltf_parse(&options, written.c_str(), written.size(), &reparsed);
	check(result == cgltf_result_success, "reparsing written scene failed");
	if (result == cgltf_result_success)
	{
		const cgltf_primitive& reparsed_prim = reparsed->meshes[0].primitives[0];
		check(reparsed_prim.draco_mesh_compression.attributes_count == 1, "reparsed draco attribute count mismatch");
		if (reparsed_prim.draco_mesh_compression.attributes_count == 1)
		{
			const cgltf_attribute* attribute = &reparsed_prim.draco_mesh_compression.attributes[0];
			check(draco_attribute_id(reparsed, attribute) == (cgltf_size)atoi(draco_id), "reparsed draco attribute ID was not preserved");
		}
	}
	cgltf_free(reparsed);
	cgltf_free(data);
}

static void check_invalid_scene(const char* draco_id)
{
	std::string json = make_scene(draco_id);

	cgltf_options options = {};
	cgltf_data* data = NULL;
	cgltf_result result = cgltf_parse(&options, json.c_str(), json.size(), &data);
	check(result == cgltf_result_invalid_gltf, "invalid draco attribute ID was accepted");
	cgltf_free(data);
}

int main(int, char**)
{
	check_scene("0");
	check_scene("1");
	check_scene("17");
	check_invalid_scene("-1");

	if (failures != 0)
	{
		fprintf(stderr, "%d failure(s)\n", failures);
		return 1;
	}

	return 0;
}
