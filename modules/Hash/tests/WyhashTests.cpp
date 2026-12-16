#include <NVLib/Hash/Wyhash.hpp>

#include <NVLib/Hash/Fnv1a.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <print>
#include <ratio>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Hash = NVLib::Hash;

namespace {

    /// A vector of `test_vector.cpp`, from the repository of wyhash at version 4.3.
    struct Vector final {
        std::string_view text;
        Hash::Seed seed{};
        std::uint64_t hash = 0;
    };

    constexpr std::array kVectors = {
        Vector{.text = "", .seed = Hash::Seed{0}, .hash = 0x93228a4de0eec5a2},
        Vector{.text = "a", .seed = Hash::Seed{1}, .hash = 0xc5bac3db178713c4},
        Vector{.text = "abc", .seed = Hash::Seed{2}, .hash = 0xa97f2f7b1d9b3314},
        Vector{.text = "message digest", .seed = Hash::Seed{3}, .hash = 0x786d1f1df3801df4},
        Vector{.text = "abcdefghijklmnopqrstuvwxyz", .seed = Hash::Seed{4}, .hash = 0xdca5a8138ad37c87},
        Vector{.text = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789", .seed = Hash::Seed{5}, .hash = 0xb9e734f117cfaf70},
        Vector{.text = "12345678901234567890123456789012345678901234567890123456789012345678901234567890", .seed = Hash::Seed{6}, .hash = 0x6cc5eab49a92d617},
    };

    /// The hash of the bytes 0, 1, 2… of each size from 0 to 256, with the size as the seed. Generated once by the reference
    /// implementation, `wyhash.h` at version 4.3, not by NVLib.
    constexpr std::array<std::uint64_t, 257> kReferenceHashes = {
        0x93228a4de0eec5a2, 0x662952e0c3b4a73f, 0x8304b8b18ff4e6ea, 0x75873b9dbf36fa6b, 0x9df47a12c53593e5, 0x7285ff2b6b78d8ab,
        0x0a870e74f0c6f630, 0xdbe2b92c7869d657, 0xe63516dc0798b3a5, 0x38b6d8071b374ad5, 0x5fa5c75968b0d1a6, 0x9d8a42be3b4f82bc,
        0x1dc7b7a04189942f, 0x971bb1b90c46c3c4, 0x86ab66d9e0e11884, 0x6d08a9792117c7a5, 0x40acc17e986ce08c, 0x241221f46b402e3a,
        0x740bcbd7b289cb80, 0xf85e89c528f8810b, 0xc317436c8a87fee1, 0xb0a2b10dfdd122a3, 0xb5da743aa41fcdff, 0xe8ac2e7c70831ec1,
        0x89e365c834eaef57, 0x9dec4148ecb90c4f, 0x2bcbb9936ecb3301, 0xeb5554081ab1b2f3, 0x2b616c2483dcc5b8, 0x7e2f6bdcafdd3db0,
        0x62c2ba91ddb359bb, 0xbc6ce2a94cc4d4a5, 0xc013d4b54724ce1f, 0x1b91f340464ecd84, 0x62cc4516b50a6bda, 0x37048ad47611d6a6,
        0xbd69aa62f1068c5e, 0x6ee2037f7335433a, 0xded2d006a075a3c8, 0x0a0335d0f57a3265, 0xd29fc075105d21ca, 0x02faa06ef8bfddf9,
        0xe98cd6bd8bbdaec2, 0x43d9581eca78dad9, 0x5b686f314aacfd1f, 0x129c1fb7aaba631a, 0xa0a5c1f3f39c7a45, 0x8bbe7846aa36ef83,
        0xb7899194b0842d7b, 0x9249872925d75cc5, 0x4e9cf00c34f80e15, 0x91108fc719002153, 0xb902873bcb13a10f, 0x7d4b8511256b45bf,
        0x30f4a13f159dd855, 0xbf49118dbd08164c, 0x656f05a43abb060e, 0x36a75ffbf8749407, 0xed3e455607768a3d, 0x41b43665330ade89,
        0x91011da3edd31182, 0xd60c3a5532cd5dc6, 0xa7b0a71317068ae4, 0x79bb11ef82b66945, 0xae34366028c226a1, 0x52429d4b3f101eda,
        0x09285d6883206700, 0x723c9e7673730148, 0x4ed62a6105a1bc12, 0xccbdb432ad696728, 0xe8700abbb1dfc70f, 0x7caf762a783f057e,
        0xad1c9fed437875fa, 0x2e22b2891b5fc3f1, 0x2d5d1c494419a5a8, 0xe4f9ca79ea9cb032, 0xbb57d0483fb95a6a, 0x19494b7931d358bd,
        0xa4de74b928c19598, 0x34e5ee683fb61b8c, 0x1cb3fc9554d5d5fb, 0xd1a6462402fcd062, 0xd323a1ecef229a97, 0xbc88e3a60b2e8a1e,
        0x6211f90b7b8118c6, 0xde1de572a5e4384a, 0x591e916d1f1a8db2, 0x86204e366953ece4, 0x6c9746535ab7bee6, 0x62f2116eef7b95fb,
        0x447ff8547bd677df, 0x6fefa19009c0f78e, 0xcc49230068e6239e, 0xcfe445e3cee8990d, 0x89ddfc4a89ef4786, 0x6d59b3de374a62ca,
        0xf004a199046ca311, 0x357271912adc73e3, 0xd1bb48a984b577d9, 0x681f06bde5c6e46c, 0x5ea41e53175d2c38, 0x21b0417e0a8f87f4,
        0x196be1bfc9f7d54a, 0x2ad142cef16b2785, 0x01928beee5a908e2, 0x029f21583d93cd15, 0x8840e0b8e29e2445, 0x99d95391b72e8acd,
        0x2895466f0311f018, 0x64b0a2af0844caf9, 0x18b11095e77c49d7, 0xc6b08cdc5b2c82d7, 0x5f0c73c86cfba64c, 0x4093e04ece028f55,
        0x28a8554f2e011626, 0x4a4b09e31c9177bf, 0x77dad4bf99d0de3d, 0x75c8a74785fd2c98, 0x296e6a1684234f60, 0x382e3311edf0dac0,
        0x55b3e24b0dfe230d, 0xcdea0989e1ecd6b5, 0x06a1448b82d70ef4, 0x1a21bc14504865dc, 0x156e732a2743e390, 0xc0ebe50342dd030a,
        0xaeba844d82083951, 0xb63c5861b20cee19, 0x94734f2c361cbafd, 0xab3f86586042d82a, 0x06be3cf4c7f9cfca, 0xf0278e023a56bb60,
        0x02845fff664d9b9a, 0x39d5d61f3671c779, 0xb4fc090897eee99f, 0xe7d60aea6ee69985, 0x8ebef264e0ee743b, 0x3b60a04a6df5abd6,
        0xd48f2181a7ba6ef4, 0x5d17b5fc37a6ad9c, 0xc99206e246d9787f, 0xfe83230265444b91, 0x000a7101de887a56, 0x925d5fe495ef9578,
        0x925b5c5e900e7dfe, 0xa16c0c02f4e6a8e0, 0x95fcc8bf37cb3974, 0x7590fa7c92adbdcf, 0xf5948164e7393c05, 0xba9e76235f89390b,
        0x406cced2e4d73555, 0x146e334f08153c46, 0xd6405376f1ab8e31, 0xc8b99f84a6a998ca, 0x97c2c3a79d798203, 0xd84d02385f8e3694,
        0xcc01d3d5e72440af, 0xf65f5ad946ab641f, 0xb5f0ad0e2ccefb23, 0xc95adfd5dc7e58e9, 0x24a424bb27ee98af, 0x92a2440aa08fc246,
        0x6ae986e737c8f91a, 0xd3e939af30f63d31, 0xfe0b1e4e8f4bd72e, 0xfacc2c4be545da7b, 0xd646f53429b6a3d6, 0xb0e51e454be3e11a,
        0xbfc8926c5807d4e5, 0xfeb99b9f5a62aa6b, 0xed96e0857b5d32c8, 0x2d60243310b334ed, 0x5792fa2705c1892c, 0x085ecb9ff4c429a8,
        0x55fd9280be3a9058, 0xe0ea58e845900ec7, 0x071f7a2e5fb4caa8, 0xeba06bb9969bde3e, 0xde7047989b1f2aa1, 0x0675db43cf871ed0,
        0x08244fc2d25a4f93, 0x8ea242450b1e1963, 0xe372fdc2ce07a928, 0x15d6cfe625f92af7, 0x250a4100a33ee44a, 0xb2404cbc84342be8,
        0xf57bea1755a06c17, 0x885cd34e8236f417, 0xfd101974fecc8224, 0x8cfdbfa5891d0ecf, 0x3dd5b0c9b0753d61, 0x535865eefc1628e9,
        0xa5d7a78368655d5e, 0xd676393bf3216dd0, 0x914545da4734e24e, 0x32a5b67455ccd615, 0xfbac3afea8bc518a, 0xea2d1fd580a492f7,
        0xe375a49b32da13db, 0x5fd05fc22f17891e, 0x536c5e562d40a4d4, 0x3dfd7f813d344de3, 0x91c7adaace64eb61, 0x76d58981a8945091,
        0x07d79a0bde8d76a5, 0x46d2ae1ed3eb0e0c, 0xce2e534cef3d9014, 0x37f538abc63d4761, 0x0477ac1012e5e915, 0x0db6a502d787bbbc,
        0x585d534460b1d178, 0x43e5e6d1eacb264c, 0xd72e9d7ef0e11fd9, 0x5de55b2c1ecc8690, 0x6871fd95cd568ae1, 0x89268a035f40b306,
        0x99c278ec0864e2f9, 0xfb9146f1673f65b0, 0xd3c7adf5abef1d6b, 0x71dd9279359484ac, 0xfea4b21b646d993d, 0x1c26f753d166add9,
        0x94cf19cb6a3e2047, 0xf2d0706d13e4ee12, 0x90ef844a9089ffa8, 0xb84adf689f5d785d, 0x2c1fecab52624071, 0x8e84418e595cfa0f,
        0x9248dca647a1856c, 0x5db76bfd28d32634, 0x75fd25eeed32ab9d, 0xbab32836eaddb281, 0xd8625aee690e5f1b, 0x33ec17ac1884421d,
        0x6d75beebebd2196d, 0x437e90ef352ca948, 0x91236d11d5647b6b, 0x4d0a560873f62d86, 0x2f9b5426b2f5b303, 0x273a995f1b26cb7d,
        0x8eab317e565b3fa6, 0x3c37a602fa2b3d6d, 0xd4904c53370c7a3d, 0x51cb43cabc3f1944, 0x644f0bd65a1d508f, 0xcad51cf57f686254,
        0x645ff0736ee33cfc, 0xa27fc7c8ccde09df, 0x36d4630a44e17b7e, 0x40f12a5c5b0de43c, 0xe28a63cb085c8565, 0x258ff5f0493c5eec,
        0xd8837e8472b60c28, 0x8edae19d3aec070e, 0x2a7d609d3de92cf3, 0xa3aa918c3fba82c4, 0x4cda26ec6db32314,
    };

    /// Bytes from 0x80, negative as a `char`, on each path that reads them: 1 to 3 bytes, 4 to 16, then more. From the same
    /// reference implementation.
    constexpr std::array kHighBytes = {
        Vector{.text = "\xFF", .hash = 0xcbeb7bfbca3d8503},
        Vector{.text = "\xE2\x82\xAC", .hash = 0x8772d54cbf49e5c3},   // a euro sign in UTF-8
        Vector{.text = "caf\xC3\xA9", .hash = 0x3991e8ac8600bf83},
        Vector{.text = "\xE2\x82\xAC\xE2\x82\xAC\xE2\x82\xAC\xE2\x82\xAC\xE2\x82\xAC\xE2\x82\xAC", .hash = 0x785b37976eb11f2b},
    };

    constexpr std::size_t kLargestSize = kReferenceHashes.size() - 1;

    /// The bytes 0, 1, 2…
    constexpr std::array<std::byte, kLargestSize> kBytes = [] {
        std::array<std::byte, kLargestSize> bytes{};
        for (std::size_t index = 0; index < bytes.size(); ++index)
            bytes[index] = static_cast<std::byte>(index);
        return bytes;
    }();

}

// ── Compile time: wyhash() is constexpr, and reads the data another way than at run time ─────────

static_assert(std::ranges::all_of(kVectors, [](const Vector& vector) { return Hash::wyhash(vector.text, vector.seed) == vector.hash; }));
static_assert(std::ranges::all_of(kHighBytes, [](const Vector& vector) { return Hash::wyhash(vector.text) == vector.hash; }));

static_assert([] {
    for (std::size_t size = 0; size <= kLargestSize; ++size)
        if (Hash::wyhash(std::span(kBytes).first(size), Hash::Seed{size}) != kReferenceHashes[size])
            return false;
    return true;
}());

// A number is not a seed: wyhash(data, 12), the C habit (data, size), does not compile.
static_assert(std::invocable<decltype([](auto seed) -> decltype(Hash::wyhash("", seed)) { return {}; }), Hash::Seed>);
static_assert(!std::invocable<decltype([](auto seed) -> decltype(Hash::wyhash("", seed)) { return {}; }), std::size_t>);

// ── wyhash() ────────────────────────────────────────────────────────────────────────────────────

TEST(HashWyhashTests, MatchesTheVectorsOfItsAuthor)
{
    for (const Vector& vector : kVectors) {
        const std::string text(vector.text);
        EXPECT_EQ(Hash::wyhash(text, vector.seed), vector.hash) << text;
        EXPECT_EQ(Hash::wyhash(std::as_bytes(std::span(text)), vector.seed), vector.hash) << text;
    }
}

TEST(HashWyhashTests, MatchesTheReferenceImplementationForEverySize)
{
    for (std::size_t size = 0; size <= kLargestSize; ++size) {
        const std::span<const std::byte> data = std::span(kBytes).first(size);
        const std::vector<std::byte> bytes(data.begin(), data.end());   // ends with its allocation: asan sees a read past it
        EXPECT_EQ(Hash::wyhash(bytes, Hash::Seed{size}), kReferenceHashes[size]) << size << " bytes";
    }
}

TEST(HashWyhashTests, ReadsACharAsAByte)
{
    for (const Vector& vector : kHighBytes) {
        const std::string text(vector.text);
        EXPECT_EQ(Hash::wyhash(text), vector.hash) << text;
        EXPECT_EQ(Hash::wyhash(std::as_bytes(std::span(text))), vector.hash) << text;
    }
}

TEST(HashWyhashTests, ReadsDataAtAnyAddress)
{
    constexpr std::size_t kAlignment = alignof(std::uint64_t);

    for (std::size_t offset = 0; offset < kAlignment; ++offset) {
        std::vector<std::byte> shifted(offset);
        shifted.insert(shifted.end(), kBytes.begin(), kBytes.end());
        for (std::size_t size = 0; size <= kLargestSize; ++size)
            EXPECT_EQ(Hash::wyhash(std::span(shifted).subspan(offset, size), Hash::Seed{size}), kReferenceHashes[size])
                << size << " bytes, at the offset " << offset;
    }
}

TEST(HashWyhashTests, GivesAnotherHashForAnotherSeed)
{
    constexpr Hash::Seed kSeed{42};

    EXPECT_EQ(Hash::wyhash("key"), Hash::wyhash("key", Hash::Seed{0}));   // the seed by default
    EXPECT_NE(Hash::wyhash("key", kSeed), Hash::wyhash("key"));
    EXPECT_NE(Hash::wyhash("", kSeed), Hash::wyhash(""));
}

TEST(HashWyhashTests, CountsTheZerosAndTheSize)
{
    for (std::size_t size = 0; size < kLargestSize; ++size)
        EXPECT_NE(Hash::wyhash(std::string(size, '\0')), Hash::wyhash(std::string(size + 1, '\0'))) << size << " zeros";
}

// ── Speed ───────────────────────────────────────────────────────────────────────────────────────

namespace {

    /// The nanoseconds of one `hash` of `size` bytes, the best of several runs.
    double nanosecondsPerHash(std::size_t size, const std::function<std::uint64_t(std::string_view)>& hash)
    {
        constexpr int kRuns = 5;
        constexpr std::size_t kBytesPerRun = 1 << 25;
        constexpr std::size_t kMostHashes = 1 << 20;

        std::string data(size, 'x');
        const std::size_t count = std::min(kBytesPerRun / size, kMostHashes);
        std::uint64_t sum = 0;
        auto best = std::chrono::duration<double, std::nano>::max();
        for (int run = 0; run < kRuns; ++run) {
            const auto start = std::chrono::steady_clock::now();
            for (std::size_t index = 0; index < count; ++index) {
                data.front() = static_cast<char>(sum);   // each hash depends on the previous one
                sum += hash(data);
            }
            best = std::min<std::chrono::duration<double, std::nano>>(best, std::chrono::steady_clock::now() - start);
        }
        EXPECT_NE(sum, 0U);   // the hashes are used: they are computed
        return best.count() / static_cast<double>(count);
    }

}

// build/release/bin/NVLibHashTests --gtest_also_run_disabled_tests --gtest_filter='*DISABLED_*'
TEST(HashWyhashTests, DISABLED_MeasuresItsSpeed)
{
    constexpr std::array<std::size_t, 4> kSizes = {8, 64, 1024, 1 << 20};

    std::println("{:>9} {:>12} {:>12} {:>12}", "bytes", "wyhash", "fnv1a", "std::hash");
    for (const std::size_t size : kSizes)
        std::println("{:>9} {:>9.1f} ns {:>9.1f} ns {:>9.1f} ns", size, nanosecondsPerHash(size, [](std::string_view data) { return Hash::wyhash(data); }),
                     nanosecondsPerHash(size, [](std::string_view data) { return Hash::fnv1a(data); }),
                     nanosecondsPerHash(size, std::hash<std::string_view>()));
}
