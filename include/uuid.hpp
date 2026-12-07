#pragma once

#include <iostream>
#include <string>

#include <uuid/uuid.h>

using namespace std;

/**
 * ## Generate UUID
 * @brief As the name tells, it generates a random UUID.
 * @returns The UUID as `std::string`
 */
inline string gen_uuid() {
    uuid_t uuid_raw;
    uuid_generate(uuid_raw);

    char uuid_str[37];
    uuid_unparse(uuid_raw, uuid_str);

    return string(uuid_str);
}