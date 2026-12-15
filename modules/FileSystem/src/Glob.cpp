#include <NVLib/FileSystem/Glob.hpp>

#include <algorithm>
#include <cstddef>
#include <expected>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace NVLib::FileSystem {

    namespace {

        /// A pattern, and how deep its matches can lie.
        struct Pattern {
            std::string_view text;
            std::size_t leading = 0;   // its components before the first `**`, all of them without one
            bool unbounded = false;    // a `**`: a match can lie at any depth
        };

        Pattern parse(std::string_view text) noexcept
        {
            Pattern pattern{.text = text};
            for (std::size_t start = 0; start <= text.size(); start = detail::nextComponent(text, start)) {
                if (detail::componentAt(text, start) == "**") {
                    pattern.unbounded = true;
                    break;
                }
                ++pattern.leading;
            }
            return pattern;
        }

        /// A folder to list: its path, and its path from the root, of `depth` components.
        struct Folder {
            std::filesystem::path path;
            std::string relative;
            std::size_t depth = 0;
        };

        /// Whether an entry of `folder` can match: the folder is not too deep, and its components match the leading ones of
        /// the pattern.
        bool canHoldMatches(const Pattern& pattern, const Folder& folder) noexcept
        {
            if (folder.depth >= pattern.leading && !pattern.unbounded)
                return false;
            std::size_t p = 0;
            std::size_t n = 0;
            for (std::size_t i = 0; i < std::min(folder.depth, pattern.leading); ++i) {
                if (!detail::matchesName(detail::componentAt(folder.relative, n), detail::componentAt(pattern.text, p)))
                    return false;
                p = detail::nextComponent(pattern.text, p);
                n = detail::nextComponent(folder.relative, n);
            }
            return true;
        }

        struct Walk {
            std::vector<std::filesystem::directory_entry> matches;
            std::vector<Folder> pending;   // the folders still to list
        };

        /// Lists `folder`: its entries that match go to `walk.matches`, its sub-folders that can hold a match to
        /// `walk.pending`. An error stops the listing of this folder.
        std::error_code list(const Folder& folder, const Pattern& pattern, Walk& walk)
        {
            std::error_code error;
            for (std::filesystem::directory_iterator entry(folder.path, error), end; !error && entry != end; entry.increment(error)) {
                Folder child{.path = entry->path(), .relative = folder.relative, .depth = folder.depth + 1};
                if (!child.relative.empty())
                    child.relative += '/';
                child.relative += child.path.filename().string();

                if (matchesGlob(child.relative, pattern.text))
                    walk.matches.push_back(*entry);
                std::error_code ignored;   // a type that cannot be read: not a folder to enter
                if (!entry->is_symlink(ignored) && entry->is_directory(ignored) && canHoldMatches(pattern, child))
                    walk.pending.push_back(std::move(child));
            }
            return error;
        }

    }

    std::expected<std::vector<std::filesystem::directory_entry>, std::error_code> glob(const std::filesystem::path& folder, std::string_view pattern)
    {
        const Pattern parsed = parse(pattern);
        Walk walk;
        if (const std::error_code error = list({.path = folder, .relative = "", .depth = 0}, parsed, walk))
            return std::unexpected(error);
        while (!walk.pending.empty()) {
            const Folder next = std::move(walk.pending.back());
            walk.pending.pop_back();
            static_cast<void>(list(next, parsed, walk));   // a sub-folder that cannot be read is skipped
        }
        std::ranges::sort(walk.matches);
        return std::move(walk.matches);
    }
}
