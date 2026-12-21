#include "production_catalog_guard.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
    static const char valid_id[] = "МАСТЕРИНГ-01";
    static const char invalid_utf8[] = {'A', '-', '0', '1', (char)0xC0};
    static const char invalid_syntax[] = "MASTERING/01";

    assert(ventu_production_id_validate(valid_id, sizeof(valid_id) - 1u) == VENTU_PRODUCTION_ID_OK);
    assert(ventu_production_id_validate(NULL, 0u) == VENTU_PRODUCTION_ID_EMPTY);
    assert(ventu_production_id_validate("", 0u) == VENTU_PRODUCTION_ID_EMPTY);
    assert(ventu_production_id_validate(invalid_utf8, sizeof(invalid_utf8)) == VENTU_PRODUCTION_ID_INVALID_UTF8);
    assert(ventu_production_id_validate(invalid_syntax, sizeof(invalid_syntax) - 1u) == VENTU_PRODUCTION_ID_INVALID_SYNTAX);
    assert(ventu_production_id_hash(valid_id, sizeof(valid_id) - 1u) != 0u);
    assert(ventu_production_id_hash(valid_id, sizeof(valid_id) - 1u) ==
           ventu_production_id_hash(valid_id, sizeof(valid_id) - 1u));
    assert(ventu_production_id_hash(invalid_syntax, sizeof(invalid_syntax) - 1u) == 0u);

    puts("Ventu production catalog guard tests passed.");
    return 0;
}
