/// @file
/// @brief Every allocator of NVLib::Memory.
#pragma once

#include <NVLib/Memory/Arena.hpp>
#include <NVLib/Memory/ArenaObject.hpp>
#include <NVLib/Memory/LinearAllocator.hpp>
#include <NVLib/Memory/Literals.hpp>

/// @namespace NVLib::Memory
/// Allocators for code that cannot afford the general one: linear allocation in the caller's buffer, growing arenas that
/// keep their blocks, and size literals.
