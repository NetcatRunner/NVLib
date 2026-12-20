/// @file
/// @brief Every allocator of NVLib::Memory.
#pragma once

#include <NVLib/Memory/Arena.hpp>
#include <NVLib/Memory/ArenaObject.hpp>
#include <NVLib/Memory/LinearAllocator.hpp>
#include <NVLib/Memory/Literals.hpp>
#include <NVLib/Memory/Pool.hpp>
#include <NVLib/Memory/Resource.hpp>

/// @namespace NVLib::Memory
/// Allocators for code that cannot afford the general one: linear allocation in the caller's buffer, growing arenas that
/// keep their blocks, pools of objects recycled at stable addresses, std::pmr resources for the standard containers, and
/// size literals.
