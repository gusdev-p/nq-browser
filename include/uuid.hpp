#pragma once

#include <iostream>
#include <string>

#include <uuid/uuid.h>

using namespace std;

inline string gen_uuid() {
    uuid_t uuid_raw;
    uuid_generate(uuid_raw);

    char uuid_str[37];
    uuid_unparse(uuid_raw, uuid_str);

    return string(uuid_str);
}