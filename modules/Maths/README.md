# 🧮 NVLib::Maths

Maths for applications, games and tools: numbers, statistics, vectors, matrices, rotations and reproducible randomness.
`constexpr` wherever the computation allows it; a result that does not exist is a `std::nullopt`, never an exception.

| | |
|---|---|
| **Target** | `NVLib::Maths`, compiled (`libNVLibMaths`), almost all of it in the headers |
| **Depends on** | `NVLib::Core` |
| **Namespace** | `NVLib::Maths` |
| **Everything** | `#include <NVLib/Maths/Maths.hpp>` |

## Headers

| Header | What it gives |
|---|---|
| **Numbers** | |
| `<NVLib/Maths/Constants.hpp>` | Mathematical constants, for every floating-point type |
| `<NVLib/Maths/Compare.hpp>` | Comparing floating-point numbers within a tolerance |
| `<NVLib/Maths/Scalar.hpp>` | Sign, rounded division, wrapping, mapping between ranges, smooth steps |
| `<NVLib/Maths/Angle.hpp>` | Degrees, radians, and angles wrapped into one turn |
| `<NVLib/Maths/Checked.hpp>` | Integer arithmetic that detects or clamps overflow |
| `<NVLib/Maths/Integer.hpp>` | Primality, square root, power, factorial, binomial |
| `<NVLib/Maths/Statistics.hpp>` | Mean, variance, median, quantile, minimum and maximum of any range |
| `<NVLib/Maths/Concepts.hpp>` | The concepts that constrain the module's templates |
| **Geometry** | |
| `<NVLib/Maths/Vector.hpp>` | Fixed-size vectors |
| `<NVLib/Maths/Matrix.hpp>` | Fixed-size matrices: products, determinant, inverse, linear systems |
| `<NVLib/Maths/Transform.hpp>` | 2D and 3D transforms, view and projections |
| `<NVLib/Maths/Quaternion.hpp>` | 3D rotations, without gimbal lock |
| `<NVLib/Maths/Box.hpp>` | Axis-aligned boxes: hit tests, culling, collisions |
| **Motion and randomness** | |
| `<NVLib/Maths/Easing.hpp>` | The standard easing curves of animations |
| `<NVLib/Maths/Random.hpp>` | A seeded generator with the same sequences on every platform |
| **Text** | |
| `<NVLib/Maths/Format.hpp>` | `std::format` and `std::print` for the types above |

## Example

```cpp
#include <NVLib/Maths/Format.hpp>
#include <NVLib/Maths/Statistics.hpp>
#include <NVLib/Maths/Vector.hpp>

#include <print>
#include <vector>

namespace Maths = NVLib::Maths;

int main()
{
    const Maths::Vector2d position{3.0, -1.0};
    const Maths::Vector2d target{6.0, 3.0};
    std::println("{}", Maths::distance(position, target));         // 5
    if (const auto direction = Maths::normalized(target - position))
        std::println("{}", *direction);                            // (0.6, 0.8)

    const std::vector<int> latencies{12, 15, 11, 250, 13};
    std::println("{}", Maths::median(latencies).value_or(0));      // 13
}
```

> [!WARNING]
> `Random` is made for games, simulations and tests: never use it for keys, tokens or passwords.

More in [`examples/`](examples) · [All the modules](../../README.md#-modules)
