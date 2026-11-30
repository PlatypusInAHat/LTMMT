#include "../validate.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    assert(valid_user("quang123"));
    assert(valid_user("Binh_1"));
    assert(!valid_user(""));
    assert(!valid_user("quang binh"));
    assert(!valid_user("q|b"));
    assert(!valid_user("abcdefghijklmnopqrstuvwxyz123456"));

    assert(valid_text("Highlands Coffee", 240));
    assert(valid_text("Ha Noi", 240));
    assert(!valid_text("", 240));
    assert(!valid_text("A|B", 240));
    assert(!valid_text("A;B", 240));
    assert(!valid_text("abcdef", 5));

    assert(valid_password("abc123"));
    assert(!valid_password(""));
    assert(!valid_password("a|b"));
    assert(!valid_password("a\nb"));

    assert(valid_id("1"));
    assert(valid_id("123"));
    assert(!valid_id("0"));
    assert(!valid_id("-1"));
    assert(!valid_id("2ab"));
    assert(!valid_id("99999999999999999999999"));

    puts("PASS: test_validate");
    return 0;
}
