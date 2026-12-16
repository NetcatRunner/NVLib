/// @file
/// @brief Every hash of NVLib::Hash.
#pragma once

#include <NVLib/Hash/Fnv1a.hpp>
#include <NVLib/Hash/Wyhash.hpp>

/// @namespace NVLib::Hash
/// Non-cryptographic hashes, the same on every platform and at compile time: FNV-1a in 64 and 32 bits, for names, and its
/// `_hash` and `_hash32` literals; wyhash, for large data and tables.
