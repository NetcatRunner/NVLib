/// @file
/// @brief Maths::Matrix, a fixed-size matrix: products, transpose, determinant, inverse and linear systems.

#include <NVLib/Maths/Matrix.hpp>
#include <NVLib/Maths/Vector.hpp>

#include <cstdlib>
#include <optional>
#include <print>

int main()
{
    namespace Maths = NVLib::Maths;

    // Matrices read row by row and multiply column vectors: a quarter turn, applied twice, is a half turn.
    constexpr Maths::Matrix2i kQuarterTurn{0, -1,   //
                                           1, 0};
    constexpr Maths::Vector2i kPoint{3, 1};
    const Maths::Vector2i turned = kQuarterTurn * kQuarterTurn * kPoint;
    std::println("{} {}", turned.x(), turned.y());   // -3 -1

    // Rectangular products: a 2×3 times a 3×2 is a 2×2; the sizes are checked at compile time.
    constexpr Maths::Matrix<int, 2, 3> kA{1, 2, 3, 4, 5, 6};
    const Maths::Matrix2i square = kA * Maths::transposed(kA);
    std::println("{} {} {} {}", square[0, 0], square[0, 1], square[1, 0], square[1, 1]);   // 14 32 32 77

    // The determinant tells whether a matrix can be inverted; the inverse undoes it.
    constexpr Maths::Matrix2d kM{4, 7,   //
                                 2, 6};
    std::println("{}", Maths::determinant(kM));   // 10
    if (const std::optional<Maths::Matrix2d> inverse = Maths::inverse(kM))
        std::println("{:.1f} {:.1f} {:.1f} {:.1f}", (*inverse)[0, 0], (*inverse)[0, 1], (*inverse)[1, 0], (*inverse)[1, 1]);   // 0.6 -0.7 -0.2 0.4
    std::println("{}", Maths::inverse(Maths::Matrix2d{1, 2, 2, 4}).has_value());   // false: the second row is twice the first

    // A linear system: 2x + y - z = 8, -3x - y + 2z = -11, -2x + y + 2z = -3.
    constexpr Maths::Matrix3d kSystem{2, 1, -1,    //
                                      -3, -1, 2,   //
                                      -2, 1, 2};
    constexpr Maths::Vector3d kRight{8, -11, -3};
    if (const std::optional<Maths::Vector3d> x = Maths::solve(kSystem, kRight))
        std::println("{:.1f} {:.1f} {:.1f}", x->x(), x->y(), x->z());   // 2.0 3.0 -1.0

    // For OpenGL, which reads column by column, upload the transpose: the translation moves to the last row.
    constexpr float kShift = 5.0F;
    Maths::Matrix4f model = Maths::Matrix4f::identity();
    model[0, 3] = kShift;   // a translation by x = 5, in the last column
    const Maths::Matrix4f forOpenGL = Maths::transposed(model);
    std::println("{} {}", model[0, 3], forOpenGL[3, 0]);   // 5 5

    // Everything works at compile time, the inverse included.
    static_assert(Maths::inverse(kM).has_value() && Maths::trace(kQuarterTurn) == 0);

    return EXIT_SUCCESS;
}
