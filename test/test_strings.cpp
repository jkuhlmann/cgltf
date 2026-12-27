#define CGLTF_IMPLEMENTATION
#include "../cgltf.h"

#include <cstring>

static void check(const char* a, const char* b, cgltf_size size) {
    if (strcmp(a, b) != 0 || strlen(a) != size) {
        fprintf(stderr, "Mismatch detected.\n");
        exit(1);
    }
}

int main(int, char**)
{
    char string[64];
    cgltf_size size;

    // cgltf_decode_string
    strcpy(string, "");
    size = cgltf_decode_string(string);
    check(string, "", size);

    strcpy(string, "nothing to replace");
    size = cgltf_decode_string(string);
    check(string, "nothing to replace", size);

    strcpy(string, "\\\" \\/ \\\\ \\b \\f \\r \\n \\t \\u0030");
    size = cgltf_decode_string(string);
    check(string, "\" / \\ \b \f \r \n \t 0", size);

    strcpy(string, "test \\u121b\\u130d\\u1294\\u1276\\u127d test");
    size = cgltf_decode_string(string);
    check(string, "test ማግኔቶች test", size);

    // cgltf_decode_uri
    strcpy(string, "");
    size = cgltf_decode_uri(string);
    check(string, "", size);

    strcpy(string, "nothing to replace");
    size = cgltf_decode_uri(string);
    check(string, "nothing to replace", size);

    strcpy(string, "%2F%D0%BA%D0%B8%D1%80%D0%B8%D0%BB%D0%BB%D0%B8%D1%86%D0%B0");
    size = cgltf_decode_uri(string);
    check(string, "/кириллица", size);

    strcpy(string, "test%20%E1%88%9B%E1%8C%8D%E1%8A%94%E1%89%B6%E1%89%BD%20test"); 
    size = cgltf_decode_uri(string);
    check(string, "test ማግኔቶች test", size);

    strcpy(string, "%%2F%X%AX%%2F%%");
    size = cgltf_decode_uri(string);
    check(string, "%/%X%AX%/%%", size);

    // Decode only the requested prefix, including unpadded tails.
    cgltf_options options = {};
    for (cgltf_size n = 1; n <= 6; ++n)
    {
        void* data = NULL;
        if (cgltf_load_buffer_base64(&options, n, "Zm9vYmFy", &data) != cgltf_result_success ||
            memcmp(data, "foobar", n) != 0)
            return 1;
        free(data);
    }

    for (cgltf_size n = 1; n <= 5; ++n)
    {
        const char* truncated[] = { "", "Z", "Zm", "Zm9", "Zm9v", "Zm9vY", "Zm9vYm" };
        for (cgltf_size j = 0; j < (n * 8 + 5) / 6; ++j)
        {
            void* data = NULL;
            if (cgltf_load_buffer_base64(&options, n, truncated[j], &data) != cgltf_result_io_error || data != NULL)
                return 1;
        }
    }

    const char* alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    for (int i = 0; i < 256; ++i)
    {
        const char* digit = i ? strchr(alphabet, i) : NULL;
        for (int pos = 0; pos < 4; ++pos)
        {
            char input[] = "AAAA";
            input[pos] = (char)i;
            void* data = NULL;
            cgltf_result result = cgltf_load_buffer_base64(&options, 3, input, &data);
            if (digit)
            {
                unsigned int bits = (unsigned int)(digit - alphabet) << (18 - 6 * pos);
                unsigned char expected[] = { (unsigned char)(bits >> 16), (unsigned char)(bits >> 8), (unsigned char)bits };
                if (result != cgltf_result_success || memcmp(data, expected, 3) != 0)
                    return 1;
                free(data);
            }
            else if (result != cgltf_result_io_error || data != NULL)
                return 1;
        }
    }

    return 0;
}
