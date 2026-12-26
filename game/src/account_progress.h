#pragma once
#include <stdint.h>

constexpr uint32_t ACCOUNT_MAGIC = 0x49414131;
constexpr uint16_t ACCOUNT_VERSION = 1;
constexpr uint32_t ACCOUNT_FOREMAN_AXE = 1;
struct AccountProgress {
    uint32_t magic = ACCOUNT_MAGIC;
    uint16_t version = ACCOUNT_VERSION;
    uint16_t reserved = 0;
    uint32_t unlocks = 0;
};
static_assert(sizeof(AccountProgress)==12, "Account save layout must remain explicit");
