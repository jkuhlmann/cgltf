#define CGLTF_IMPLEMENTATION
#include "../cgltf.h"

// Parses a small file again and again, and lets one more allocation succeed each time, so that
// each of them fails once. cgltf_parse has to report that, and must not leak or crash.

static int allocations_left = 0;

static void* limited_alloc(void* user, cgltf_size size)
{
    (void)user;
    if (allocations_left == 0)
        return NULL;
    --allocations_left;
    return malloc(size > 0 ? size : 1);
}

static void limited_free(void* user, void* ptr)
{
    (void)user;
    free(ptr);
}

static const char json[] =
    "{\"asset\":{\"version\":\"2.0\"},"
    "\"accessors\":[{\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"}],"
    "\"bufferViews\":[{\"buffer\":0,\"byteLength\":4}],\"buffers\":[{\"byteLength\":4}],"
    "\"materials\":[{\"name\":\"a\"},{\"name\":\"b\"}],"
    "\"extensions\":{\"KHR_materials_variants\":{\"variants\":[{\"name\":\"v\"}]}},"
    "\"nodes\":[{\"mesh\":0}],"
    "\"meshes\":[{\"name\":\"m\",\"primitives\":[{"
    "\"attributes\":{\"POSITION\":0,\"NORMAL\":0},\"targets\":[{\"POSITION\":0},{\"NORMAL\":0}],"
    "\"extensions\":{"
    "\"KHR_draco_mesh_compression\":{\"bufferView\":0,\"attributes\":{\"POSITION\":0}},"
    "\"KHR_materials_variants\":{\"mappings\":["
    "{\"material\":0,\"variants\":[0]},{\"material\":1,\"variants\":[0]}]}}}]}]}";

int main(int, char**)
{
    for (int limit = 0; limit < 1000; ++limit)
    {
        cgltf_options options;
        memset(&options, 0, sizeof(options));
        options.memory.alloc_func = &limited_alloc;
        options.memory.free_func = &limited_free;

        allocations_left = limit;
        cgltf_data* data = NULL;
        cgltf_result result = cgltf_parse(&options, json, sizeof(json) - 1, &data);
        if (result == cgltf_result_success)
        {
            cgltf_free(data);
            return limit > 0 ? 0 : 1;
        }
        if (result != cgltf_result_out_of_memory)
        {
            fprintf(stderr, "Result %d with memory for %d allocations.\n", result, limit);
            return 1;
        }
    }

    fprintf(stderr, "The file was never parsed.\n");
    return 1;
}
