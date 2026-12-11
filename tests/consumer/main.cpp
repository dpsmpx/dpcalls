#include <dpcalls.h>
int main()
{
    dp::JsonError error;
    const dp::Json value = dp::json_parse("42", &error);
    return error.ok && value.as_int() == 42 ? 0 : 1;
}
