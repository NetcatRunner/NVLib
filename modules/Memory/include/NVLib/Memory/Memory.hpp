/// @file
/// @brief Every allocator of NVLib::Memory.
#pragma once

#include <NVLib/Memory/Arena.hpp>
#include <NVLib/Memory/ArenaObject.hpp>
#include <NVLib/Memory/LinearAllocator.hpp>
#include <NVLib/Memory/Literals.hpp>
#include <NVLib/Memory/Pool.hpp>

/// @namespace NVLib::Memory
/// Allocators for code that cannot afford the general one: linear allocation in the caller's buffer, growing arenas that
/// keep their blocks, pools of objects recycled at stable addresses, and size literals.
