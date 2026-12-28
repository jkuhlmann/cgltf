#define CGLTF_IMPLEMENTATION
#include "../cgltf.h"

#include <cstdio>
#include <ctime>
#include <string>

static std::string repeat(const char* text, int count)
{
    std::string result;
    for (int i = 0; i < count; ++i) {
        result += text;
    }
    return result;
}

static void check(const char* name, const std::string& value, cgltf_result expected)
{
    const std::string json = "{\"asset\":{\"version\":\"2.0\"},\"extras\":" + value + "}";
    cgltf_options options = {};
    cgltf_data* data = NULL;

    const clock_t start = clock();
    const cgltf_result result = cgltf_parse(&options, json.data(), json.size(), &data);
    const double seconds = static_cast<double>(clock() - start) / CLOCKS_PER_SEC;

    if (result == cgltf_result_success) {
        cgltf_free(data);
    }
    if (result != expected) {
        fprintf(stderr, "%s: result %d instead of %d.\n", name, static_cast<int>(result), static_cast<int>(expected));
        exit(1);
    }
    // These take a few milliseconds, and many seconds if closing one goes through all inside it.
    if (seconds > 2) {
        fprintf(stderr, "%s: took %.1f s.\n", name, seconds);
        exit(1);
    }
}

int main(int, char**)
{
    const int count = 100000;

    check("arrays", repeat("[", count) + repeat("]", count), cgltf_result_success);
    check("objects", repeat("{\"a\":", count) + "1" + repeat("}", count), cgltf_result_success);
    check("siblings", "[" + repeat("[{\"a\":[]}],", count) + "1]", cgltf_result_success);

    // A colon needs a key before it
    check("colon after an array", "{\"a\":[1]:2}", cgltf_result_invalid_json);
    check("colon after a bracket", "[:1]", cgltf_result_invalid_json);
    check("colon after a comma", "{\"a\":[1],:2}", cgltf_result_invalid_json);
    check("colon after an object", "{}:2", cgltf_result_invalid_json);
    check("colons after objects", "1}" + repeat("{}:}", count), cgltf_result_invalid_json);
    check("colons in closed arrays", repeat("[", count) + "1" + repeat(":]", count), cgltf_result_invalid_json);

    return 0;
}
