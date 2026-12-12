/// @file
/// @brief Maths::Matrix, a fixed-size matrix of R×C values: products, transpose, determinant, inverse and linear systems, constexpr.
#pragma once

#include <NVLib/Maths/Compare.hpp>
#include <NVLib/Maths/Concepts.hpp>
#include <NVLib/Maths/Vector.hpp>

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>

namespace NVLib::Maths {

    /// A matrix of `Rows` rows and `Cols` columns, an aggregate stored row by row: `Matrix2d m{1, 2, 3, 4}` is `[[1, 2], [3, 4]]`.
    /// `Matrix2d{}` is zero, and missing values are 0. Vectors are columns: `m * v`, so `a * b * v` applies `b` first.
    /// OpenGL is column-major: upload `transposed(m)`, or pass `GL_TRUE` to `glUniformMatrix*`.
    /// For small sizes, up to about 8×8: it lives on the stack. Integer overflow is that of `T`; an integer division by 0 is an `assert`.
    template <Arithmetic T, std::size_t Rows, std::size_t Cols>
        requires(Rows >= 1 && Cols >= 1)
    struct Matrix {
        std::array<T, Rows * Cols> values{};   ///< Row by row: the value of `row` and `col` is `values[row * Cols + col]`.

        /// @name Construction and access
        /// @{

        /// The identity matrix, 1 on the diagonal: `Matrix2i::identity()` is `{1, 0, 0, 1}`.
        [[nodiscard]] static constexpr Matrix identity() noexcept requires(Rows == Cols)
        {
            Matrix result;
            for (std::size_t i = 0; i < Rows; ++i)
                result[i, i] = T{1};
            return result;
        }

        /// The matrix whose diagonal is `diagonal`, and 0 elsewhere: a scaling.
        [[nodiscard]] static constexpr Matrix diagonal(const Vector<T, Rows>& entries) noexcept requires(Rows == Cols)
        {
            Matrix result;
            for (std::size_t i = 0; i < Rows; ++i)
                result[i, i] = entries.components[i];
            return result;
        }

        /// The matrix whose every value is `value`.
        [[nodiscard]] static constexpr Matrix filled(T value) noexcept
        {
            Matrix result;
            result.values.fill(value);
            return result;
        }

        /// The number of rows.
        [[nodiscard]] static constexpr std::size_t rows() noexcept { return Rows; }
        /// The number of columns.
        [[nodiscard]] static constexpr std::size_t columns() noexcept { return Cols; }

        /// The value of `row` and `col`: `m[1, 0]`. An index out of range is an `assert`.
        [[nodiscard]] constexpr T& operator[](std::size_t row, std::size_t col) noexcept
        {
            assert(row < Rows && col < Cols && "Matrix: index out of range");
            return values[(row * Cols) + col];
        }

        /// The value of `row` and `col`: `m[1, 0]`. An index out of range is an `assert`.
        [[nodiscard]] constexpr const T& operator[](std::size_t row, std::size_t col) const noexcept
        {
            assert(row < Rows && col < Cols && "Matrix: index out of range");
            return values[(row * Cols) + col];
        }

        /// @}

        /// @name Arithmetic, value by value
        /// The matrix product is the free operator*().
        /// @{

        /// `+m`, a copy.
        [[nodiscard]] constexpr Matrix operator+() const noexcept { return *this; }

        /// `-m`, every value negated.
        [[nodiscard]] constexpr Matrix operator-() const noexcept
        {
            Matrix result;
            for (std::size_t i = 0; i < values.size(); ++i)
                result.values[i] = static_cast<T>(-values[i]);
            return result;
        }

        /// Adds `other` value by value.
        constexpr Matrix& operator+=(const Matrix& other) noexcept
        {
            for (std::size_t i = 0; i < values.size(); ++i)
                values[i] = static_cast<T>(values[i] + other.values[i]);
            return *this;
        }

        /// Subtracts `other` value by value.
        constexpr Matrix& operator-=(const Matrix& other) noexcept
        {
            for (std::size_t i = 0; i < values.size(); ++i)
                values[i] = static_cast<T>(values[i] - other.values[i]);
            return *this;
        }

        /// Multiplies every value by `scalar`.
        constexpr Matrix& operator*=(T scalar) noexcept
        {
            for (T& value : values)
                value = static_cast<T>(value * scalar);
            return *this;
        }

        /// Divides every value by `scalar`; an integer 0 is an `assert`.
        constexpr Matrix& operator/=(T scalar) noexcept
        {
            if constexpr (std::integral<T>)
                assert(scalar != 0 && "Matrix: integer division by zero");
            for (T& value : values)
                value = static_cast<T>(value / scalar);
            return *this;
        }

        /// Replaces this square matrix by the product `*this * other`.
        constexpr Matrix& operator*=(const Matrix& other) noexcept requires(Rows == Cols)
        {
            return *this = *this * other;
        }

        /// `a + b`, value by value.
        [[nodiscard]] friend constexpr Matrix operator+(Matrix a, const Matrix& b) noexcept { return a += b; }
        /// `a - b`, value by value.
        [[nodiscard]] friend constexpr Matrix operator-(Matrix a, const Matrix& b) noexcept { return a -= b; }
        /// `m * scalar`, every value scaled.
        [[nodiscard]] friend constexpr Matrix operator*(Matrix m, T scalar) noexcept { return m *= scalar; }
        /// `scalar * m`, every value scaled.
        [[nodiscard]] friend constexpr Matrix operator*(T scalar, Matrix m) noexcept { return m *= scalar; }
        /// `m / scalar`, every value divided.
        [[nodiscard]] friend constexpr Matrix operator/(Matrix m, T scalar) noexcept { return m /= scalar; }

        /// @}

        /// Exact equality of every value; compare floating-point matrices with approxEqual().
        [[nodiscard]] friend constexpr bool operator==(const Matrix&, const Matrix&) noexcept = default;
    };

    /// @name Common matrices
    /// @{
    using Matrix2f = Matrix<float, 2, 2>;          ///< 2×2 floats.
    using Matrix3f = Matrix<float, 3, 3>;          ///< 3×3 floats.
    using Matrix4f = Matrix<float, 4, 4>;          ///< 4×4 floats.
    using Matrix2d = Matrix<double, 2, 2>;         ///< 2×2 doubles.
    using Matrix3d = Matrix<double, 3, 3>;         ///< 3×3 doubles.
    using Matrix4d = Matrix<double, 4, 4>;         ///< 4×4 doubles.
    using Matrix2i = Matrix<std::int32_t, 2, 2>;   ///< 2×2 32-bit signed integers.
    using Matrix3i = Matrix<std::int32_t, 3, 3>;   ///< 3×3 32-bit signed integers.
    using Matrix4i = Matrix<std::int32_t, 4, 4>;   ///< 4×4 32-bit signed integers.
    /// @}

    /// @name Products and structure
    /// @{

    /// The matrix product, R×K times K×C: `a * Matrix2i::identity() == a`. Incompatible sizes do not compile.
    template <Arithmetic T, std::size_t R, std::size_t K, std::size_t C>
    [[nodiscard]] constexpr Matrix<T, R, C> operator*(const Matrix<T, R, K>& a, const Matrix<T, K, C>& b) noexcept
    {
        Matrix<T, R, C> result;
        for (std::size_t row = 0; row < R; ++row)
            for (std::size_t col = 0; col < C; ++col) {
                T sum{};
                for (std::size_t k = 0; k < K; ++k)
                    sum = static_cast<T>(sum + (a[row, k] * b[k, col]));
                result[row, col] = sum;
            }
        return result;
    }

    /// The matrix times the column vector `v`: `Matrix2i{0, -1, 1, 0} * Vector2i{1, 0}` is `{0, 1}`.
    template <Arithmetic T, std::size_t R, std::size_t C>
    [[nodiscard]] constexpr Vector<T, R> operator*(const Matrix<T, R, C>& m, const Vector<T, C>& v) noexcept
    {
        Vector<T, R> result;
        for (std::size_t row = 0; row < R; ++row) {
            T sum{};
            for (std::size_t col = 0; col < C; ++col)
                sum = static_cast<T>(sum + (m[row, col] * v.components[col]));
            result.components[row] = sum;
        }
        return result;
    }

    /// The rows turned into columns: `transposed(Matrix<int, 2, 3>{1, 2, 3, 4, 5, 6})` is `Matrix<int, 3, 2>{1, 4, 2, 5, 3, 6}`.
    template <Arithmetic T, std::size_t R, std::size_t C>
    [[nodiscard]] constexpr Matrix<T, C, R> transposed(const Matrix<T, R, C>& m) noexcept
    {
        Matrix<T, C, R> result;
        for (std::size_t row = 0; row < R; ++row)
            for (std::size_t col = 0; col < C; ++col)
                result[col, row] = m[row, col];
        return result;
    }

    /// The sum of the diagonal: `trace(Matrix2i{1, 2, 3, 4})` is 5.
    template <Arithmetic T, std::size_t N>
    [[nodiscard]] constexpr T trace(const Matrix<T, N, N>& m) noexcept
    {
        T sum{};
        for (std::size_t i = 0; i < N; ++i)
            sum = static_cast<T>(sum + m[i, i]);
        return sum;
    }

    /// The row `index` as a vector; an index out of range is an `assert`.
    template <Arithmetic T, std::size_t R, std::size_t C>
    [[nodiscard]] constexpr Vector<T, C> row(const Matrix<T, R, C>& m, std::size_t index) noexcept
    {
        assert(index < R && "row(): index out of range");
        Vector<T, C> result;
        for (std::size_t col = 0; col < C; ++col)
            result.components[col] = m[index, col];
        return result;
    }

    /// The column `index` as a vector; an index out of range is an `assert`.
    template <Arithmetic T, std::size_t R, std::size_t C>
    [[nodiscard]] constexpr Vector<T, R> column(const Matrix<T, R, C>& m, std::size_t index) noexcept
    {
        assert(index < C && "column(): index out of range");
        Vector<T, R> result;
        for (std::size_t row = 0; row < R; ++row)
            result.components[row] = m[row, index];
        return result;
    }

    /// `m` converted to `To` by `static_cast`, which truncates from floating point to integer, as vectorCast().
    template <Arithmetic To, Arithmetic From, std::size_t R, std::size_t C>
    [[nodiscard]] constexpr Matrix<To, R, C> matrixCast(const Matrix<From, R, C>& m) noexcept
    {
        Matrix<To, R, C> result;
        for (std::size_t i = 0; i < m.values.size(); ++i)
            result.values[i] = static_cast<To>(m.values[i]);
        return result;
    }

    /// Whether every value of `a` and `b` is approxEqual() within `tolerance`.
    template <std::floating_point T, std::size_t R, std::size_t C>
    [[nodiscard]] constexpr bool approxEqual(const Matrix<T, R, C>& a, const Matrix<T, R, C>& b, T tolerance = kDefaultTolerance<T>) noexcept
    {
        for (std::size_t i = 0; i < a.values.size(); ++i)
            if (!approxEqual(a.values[i], b.values[i], tolerance))
                return false;
        return true;
    }

    /// @}

    namespace detail {

        /// The row from `first` down whose value in `col` is the largest in magnitude: the partial pivot.
        template <std::floating_point T, std::size_t N>
        constexpr std::size_t pivotRow(const Matrix<T, N, N>& m, std::size_t first) noexcept
        {
            std::size_t pivot = first;
            for (std::size_t row = first + 1; row < N; ++row)
                if (std::abs(m[row, first]) > std::abs(m[pivot, first]))
                    pivot = row;
            return pivot;
        }

        template <Arithmetic T, std::size_t R, std::size_t C>
        constexpr void swapRows(Matrix<T, R, C>& m, std::size_t a, std::size_t b) noexcept
        {
            for (std::size_t col = 0; col < C; ++col)
                std::swap(m[a, col], m[b, col]);
        }

        /// The largest magnitude of the values, or std::nullopt when one is infinite or NaN.
        template <std::floating_point T, std::size_t R, std::size_t C>
        constexpr std::optional<T> largestMagnitude(const Matrix<T, R, C>& m) noexcept
        {
            T largest{};
            for (const T value : m.values) {
                if (!std::isfinite(value))
                    return std::nullopt;
                largest = std::max(largest, std::abs(value));
            }
            return largest;
        }

        /// Gauss-Jordan elimination with partial pivoting: `a⁻¹ · b`, or std::nullopt when `a` is singular within `tolerance`
        /// or when a value is not finite. `b` is the identity for an inverse, a column for a linear system.
        template <std::floating_point T, std::size_t N, std::size_t M>
        constexpr std::optional<Matrix<T, N, M>> gaussJordan(Matrix<T, N, N> a, Matrix<T, N, M> b, T tolerance) noexcept
        {
            assert(tolerance >= 0 && "Matrix: the tolerance must not be negative");
            const std::optional<T> largest = largestMagnitude(a);
            if (!largest)
                return std::nullopt;
            const T threshold = tolerance * *largest;

            for (std::size_t col = 0; col < N; ++col) {
                const std::size_t pivot = pivotRow(a, col);
                if (!(std::abs(a[pivot, col]) > threshold))   // the zero matrix too: 0 > 0 is false
                    return std::nullopt;
                swapRows(a, col, pivot);
                swapRows(b, col, pivot);

                const T pivotValue = a[col, col];
                for (std::size_t k = col; k < N; ++k)
                    a[col, k] /= pivotValue;
                for (std::size_t k = 0; k < M; ++k)
                    b[col, k] /= pivotValue;

                for (std::size_t row = 0; row < N; ++row) {
                    const T factor = a[row, col];
                    if (row == col || factor == T{0})
                        continue;
                    for (std::size_t k = col; k < N; ++k)
                        a[row, k] -= factor * a[col, k];
                    for (std::size_t k = 0; k < M; ++k)
                        b[row, k] -= factor * b[col, k];
                }
            }
            if (!largestMagnitude(b))   // an infinite b, or an overflow
                return std::nullopt;
            return b;
        }

    }

    /// @name Linear algebra
    /// Square floating-point matrices, by Gaussian elimination with partial pivoting, O(N³), `constexpr`, no square root.
    /// A matrix is singular when a pivot is not above `tolerance` × its largest magnitude: inverse() and solve() then give
    /// `std::nullopt`, as for the zero matrix, two equal rows, a non-finite value or a result that overflows.
    /// Convert an integer matrix with `matrixCast<double>()` first.
    /// @{

    /// The determinant, exact by the closed formulas up to 3×3: `determinant(Matrix2d{1, 2, 3, 4})` is -2.
    /// 0, or close to it, for a singular matrix. Integers up to 3×3 too, which overflow like `T`.
    template <Arithmetic T, std::size_t N>
        requires(std::floating_point<T> || N <= 3)
    [[nodiscard]] constexpr T determinant(const Matrix<T, N, N>& m) noexcept
    {
        if constexpr (N == 1)
            return m[0, 0];
        else if constexpr (N == 2)
            return static_cast<T>((m[0, 0] * m[1, 1]) - (m[0, 1] * m[1, 0]));
        else if constexpr (N == 3)
            return static_cast<T>((m[0, 0] * ((m[1, 1] * m[2, 2]) - (m[1, 2] * m[2, 1])))
                                  - (m[0, 1] * ((m[1, 0] * m[2, 2]) - (m[1, 2] * m[2, 0])))
                                  + (m[0, 2] * ((m[1, 0] * m[2, 1]) - (m[1, 1] * m[2, 0]))));
        else {
            Matrix<T, N, N> a = m;
            T result{1};
            for (std::size_t col = 0; col < N; ++col) {
                const std::size_t pivot = detail::pivotRow(a, col);
                if (a[pivot, col] == T{0})
                    return T{0};
                if (pivot != col) {
                    detail::swapRows(a, col, pivot);
                    result = -result;
                }
                result *= a[col, col];
                for (std::size_t row = col + 1; row < N; ++row) {
                    const T factor = a[row, col] / a[col, col];
                    for (std::size_t k = col; k < N; ++k)
                        a[row, k] -= factor * a[col, k];
                }
            }
            return result;
        }
    }

    /// The inverse, such that `m * *inverse(m)` is approxEqual() to the identity; `std::nullopt` when `m` is singular.
    template <std::floating_point T, std::size_t N>
    [[nodiscard]] constexpr std::optional<Matrix<T, N, N>> inverse(const Matrix<T, N, N>& m, T tolerance = kDefaultTolerance<T>) noexcept
    {
        return detail::gaussJordan(m, Matrix<T, N, N>::identity(), tolerance);
    }

    /// The `x` such that `a * x == b`, without computing the inverse; `std::nullopt` when `a` is singular.
    template <std::floating_point T, std::size_t N>
    [[nodiscard]] constexpr std::optional<Vector<T, N>> solve(const Matrix<T, N, N>& a, const Vector<T, N>& b, T tolerance = kDefaultTolerance<T>) noexcept
    {
        return detail::gaussJordan(a, Matrix<T, N, 1>{b.components}, tolerance).transform([](const Matrix<T, N, 1>& x) {
            return Vector<T, N>{x.values};
        });
    }

    /// @}
}
