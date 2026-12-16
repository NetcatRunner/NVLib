/// @file
/// @brief Every hash and checksum of NVLib::Hash.
#pragma once

#include <NVLib/Hash/Combine.hpp>
#include <NVLib/Hash/Crc32.hpp>
#include <NVLib/Hash/Fnv1a.hpp>
#include <NVLib/Hash/StringHash.hpp>
#include <NVLib/Hash/Wyhash.hpp>

/// @namespace NVLib::Hash
/// Non-cryptographic hashes, the same on every platform and at compile time: FNV-1a in 64 and 32 bits, for names, and its
/// `_hash` and `_hash32` literals; wyhash, for large data and tables; CRC-32 and CRC-32C, to detect corrupted data;
/// hashCombine(), one hash from two. Also hashValues() and hashRange(), for the `std::hash` of a type: never to be stored;
/// StringHash, for a table of strings.
