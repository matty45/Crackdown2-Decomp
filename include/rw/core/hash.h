// RenderWare's 32-bit FNV-1 hash. The names are NHL 11's (its map lists rwcore's RwHash32String, RwHash32Buffer and
// RWHASH32_INIT, in CD2's order): CD2's string hash is 0x82B84958 and its start value 0x8206A320.
#ifndef RW_CORE_HASH_H
#define RW_CORE_HASH_H

namespace rw
{
    extern const unsigned int RWHASH32_INIT;

    unsigned int RwHash32String(const char *str, unsigned int hash);
}

#endif
