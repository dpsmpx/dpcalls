#include <dpcalls_C.h>
int main(void)
{
    dp_json *value = dp_json_parse("42", NULL, NULL);
    int ok = value && dp_json_as_int(value, 0) == 42;
    dp_json_free(value);
    return ok ? 0 : 1;
}
