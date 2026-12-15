/// @file
/// @brief Every helper of NVLib::FileSystem.
#pragma once

#include <NVLib/FileSystem/Directory.hpp>
#include <NVLib/FileSystem/File.hpp>
#include <NVLib/FileSystem/FileLock.hpp>
#include <NVLib/FileSystem/Glob.hpp>
#include <NVLib/FileSystem/MappedFile.hpp>
#include <NVLib/FileSystem/Temporary.hpp>

/// @namespace NVLib::FileSystem
/// What `std::filesystem` leaves out: whole files read and written (atomically too), folders created private, measured and
/// emptied, glob patterns, memory-mapped files, locks shared by processes, and temporary directories and files.
