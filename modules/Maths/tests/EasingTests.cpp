#include <NVLib/Maths/Easing.hpp>

#include <NVLib/Maths/Constants.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <limits>
#include <ostream>
#include <string>
#include <string_view>
#include <utility>

namespace Maths = NVLib::Maths;

namespace {

    using enum Maths::Easing;

    constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
    constexpr double kInfinity = std::numeric_limits<double>::infinity();
    constexpr double kPi = Maths::kPi<double>;
    constexpr double kTolerance = 1e-12;
    constexpr double kFloatTolerance = 1e-5;
    constexpr double kOvershootTolerance = 1e-3;
    constexpr int kSamples = 1000;
    constexpr int kFineSamples = 100'000;

    /// A curve under test: its enumerator, its name, and its reference formula for t in (0, 1).
    struct Curve {
        Maths::Easing easing{};
        std::string_view name;
        double (*reference)(double) = nullptr;
    };

    /// Prints the curve's name in a failed expectation, instead of its bytes; found by GoogleTest through ADL.
    void PrintTo(const Curve& curve, std::ostream* out)   // NOLINT(readability-identifier-naming): GoogleTest's customization point
    {
        *out << curve.name;
    }

    // NOLINTBEGIN(readability-magic-numbers): the reference formulas of https://easings.net, with their constants, as published

    constexpr double kC1 = 1.70158;
    constexpr double kC2 = kC1 * 1.525;
    constexpr double kC3 = kC1 + 1;
    constexpr double kC4 = (2 * kPi) / 3;
    constexpr double kC5 = (2 * kPi) / 4.5;

    double outBounce(double x)
    {
        constexpr double kN1 = 7.5625;
        constexpr double kD1 = 2.75;
        if (x < 1 / kD1)
            return kN1 * x * x;
        if (x < 2 / kD1) {
            x -= 1.5 / kD1;
            return (kN1 * x * x) + 0.75;
        }
        if (x < 2.5 / kD1) {
            x -= 2.25 / kD1;
            return (kN1 * x * x) + 0.9375;
        }
        x -= 2.625 / kD1;
        return (kN1 * x * x) + 0.984375;
    }

    /// Every curve once, in the order of the enumeration.
    constexpr std::array<Curve, 28> kCurves{{
        {.easing = Linear, .name = "Linear", .reference = [](double x) { return x; }},
        {.easing = InQuad, .name = "InQuad", .reference = [](double x) { return x * x; }},
        {.easing = OutQuad, .name = "OutQuad", .reference = [](double x) { return 1 - ((1 - x) * (1 - x)); }},
        {.easing = InOutQuad, .name = "InOutQuad", .reference = [](double x) { return x < 0.5 ? 2 * x * x : 1 - (std::pow((-2 * x) + 2, 2) / 2); }},
        {.easing = InCubic, .name = "InCubic", .reference = [](double x) { return x * x * x; }},
        {.easing = OutCubic, .name = "OutCubic", .reference = [](double x) { return 1 - std::pow(1 - x, 3); }},
        {.easing = InOutCubic, .name = "InOutCubic", .reference = [](double x) { return x < 0.5 ? 4 * x * x * x : 1 - (std::pow((-2 * x) + 2, 3) / 2); }},
        {.easing = InQuart, .name = "InQuart", .reference = [](double x) { return x * x * x * x; }},
        {.easing = OutQuart, .name = "OutQuart", .reference = [](double x) { return 1 - std::pow(1 - x, 4); }},
        {.easing = InOutQuart, .name = "InOutQuart", .reference = [](double x) { return x < 0.5 ? 8 * x * x * x * x : 1 - (std::pow((-2 * x) + 2, 4) / 2); }},
        {.easing = InSine, .name = "InSine", .reference = [](double x) { return 1 - std::cos((x * kPi) / 2); }},
        {.easing = OutSine, .name = "OutSine", .reference = [](double x) { return std::sin((x * kPi) / 2); }},
        {.easing = InOutSine, .name = "InOutSine", .reference = [](double x) { return -(std::cos(kPi * x) - 1) / 2; }},
        {.easing = InExpo, .name = "InExpo", .reference = [](double x) { return std::pow(2, (10 * x) - 10); }},
        {.easing = OutExpo, .name = "OutExpo", .reference = [](double x) { return 1 - std::pow(2, -10 * x); }},
        {.easing = InOutExpo,
         .name = "InOutExpo",
         .reference = [](double x) { return x < 0.5 ? std::pow(2, (20 * x) - 10) / 2 : (2 - std::pow(2, (-20 * x) + 10)) / 2; }},
        {.easing = InCirc, .name = "InCirc", .reference = [](double x) { return 1 - std::sqrt(1 - std::pow(x, 2)); }},
        {.easing = OutCirc, .name = "OutCirc", .reference = [](double x) { return std::sqrt(1 - std::pow(x - 1, 2)); }},
        {.easing = InOutCirc,
         .name = "InOutCirc",
         .reference = [](double x) { return x < 0.5 ? (1 - std::sqrt(1 - std::pow(2 * x, 2))) / 2 : (std::sqrt(1 - std::pow((-2 * x) + 2, 2)) + 1) / 2; }},
        {.easing = InBack, .name = "InBack", .reference = [](double x) { return (kC3 * x * x * x) - (kC1 * x * x); }},
        {.easing = OutBack, .name = "OutBack", .reference = [](double x) { return 1 + (kC3 * std::pow(x - 1, 3)) + (kC1 * std::pow(x - 1, 2)); }},
        {.easing = InOutBack,
         .name = "InOutBack",
         .reference =
             [](double x) {
                 return x < 0.5 ? (std::pow(2 * x, 2) * (((kC2 + 1) * 2 * x) - kC2)) / 2
                                : ((std::pow((2 * x) - 2, 2) * (((kC2 + 1) * ((x * 2) - 2)) + kC2)) + 2) / 2;
             }},
        {.easing = InElastic,
         .name = "InElastic",
         .reference = [](double x) { return -std::pow(2, (10 * x) - 10) * std::sin(((x * 10) - 10.75) * kC4); }},
        {.easing = OutElastic,
         .name = "OutElastic",
         .reference = [](double x) { return (std::pow(2, -10 * x) * std::sin(((x * 10) - 0.75) * kC4)) + 1; }},
        {.easing = InOutElastic,
         .name = "InOutElastic",
         .reference =
             [](double x) {
                 return x < 0.5 ? -(std::pow(2, (20 * x) - 10) * std::sin(((20 * x) - 11.125) * kC5)) / 2
                                : ((std::pow(2, (-20 * x) + 10) * std::sin(((20 * x) - 11.125) * kC5)) / 2) + 1;
             }},
        {.easing = InBounce, .name = "InBounce", .reference = [](double x) { return 1 - outBounce(1 - x); }},
        {.easing = OutBounce, .name = "OutBounce", .reference = outBounce},
        {.easing = InOutBounce,
         .name = "InOutBounce",
         .reference = [](double x) { return x < 0.5 ? (1 - outBounce(1 - (2 * x))) / 2 : (1 + outBounce((2 * x) - 1)) / 2; }},
    }};

    // NOLINTEND(readability-magic-numbers)

    /// kCurves holds every enumerator once, in order, so the parameterized tests miss no curve.
    constexpr bool coversEveryCurve()
    {
        for (std::size_t i = 0; i < kCurves.size(); ++i)
            if (std::to_underlying(kCurves[i].easing) != i)
                return false;
        return kCurves.size() == std::to_underlying(InOutBounce) + 1UZ;
    }
    static_assert(coversEveryCurve());

    /// The name of a curve, for the failure messages.
    std::string_view nameOf(Maths::Easing easing)
    {
        return kCurves[std::to_underlying(easing)].name;
    }

    /// Back and Elastic leave [0, 1] on purpose.
    bool overshoots(const Curve& curve)
    {
        return curve.name.ends_with("Back") || curve.name.ends_with("Elastic");
    }

    /// The three curves of a family.
    struct Family {
        Maths::Easing in{};
        Maths::Easing out{};
        Maths::Easing inOut{};
    };

    constexpr std::array<Family, 9> kFamilies{{
        {.in = InQuad, .out = OutQuad, .inOut = InOutQuad},
        {.in = InCubic, .out = OutCubic, .inOut = InOutCubic},
        {.in = InQuart, .out = OutQuart, .inOut = InOutQuart},
        {.in = InSine, .out = OutSine, .inOut = InOutSine},
        {.in = InExpo, .out = OutExpo, .inOut = InOutExpo},
        {.in = InCirc, .out = OutCirc, .inOut = InOutCirc},
        {.in = InBack, .out = OutBack, .inOut = InOutBack},
        {.in = InElastic, .out = OutElastic, .inOut = InOutElastic},
        {.in = InBounce, .out = OutBounce, .inOut = InOutBounce},
    }};

    /// The time of sample `i` out of `count`, in [0, 1].
    double sampleTime(int i, int count)
    {
        return static_cast<double>(i) / count;
    }

    /// The lowest and the highest value of a curve over [0, 1].
    struct Span {
        double low = 0;
        double high = 0;
    };

    Span span(Maths::Easing easing)
    {
        Span result{.low = kInfinity, .high = -kInfinity};
        for (int i = 0; i <= kFineSamples; ++i) {
            const double value = Maths::ease(easing, sampleTime(i, kFineSamples));
            result.low = std::min(result.low, value);
            result.high = std::max(result.high, value);
        }
        return result;
    }

    /// The tests every curve must pass, run once per curve: `EveryCurve/MathsEasingTests.KeepsNaN/InQuad`.
    // NOLINTNEXTLINE(readability-identifier-naming): named after its test suite; abstract only until TEST_P supplies TestBody()
    class MathsEasingTests : public testing::TestWithParam<Curve> {};

}

// ── Every curve ──────────────────────────────────────────────────────────────

INSTANTIATE_TEST_SUITE_P(EveryCurve, MathsEasingTests, testing::ValuesIn(kCurves),
                         [](const testing::TestParamInfo<Curve>& param) { return std::string{param.param.name}; });

TEST_P(MathsEasingTests, StartsExactlyAtZeroAndEndsExactlyAtOne)
{
    const Maths::Easing easing = GetParam().easing;
    EXPECT_EQ(Maths::ease(easing, 0.0), 0.0);
    EXPECT_EQ(Maths::ease(easing, 1.0), 1.0);
    EXPECT_EQ(Maths::ease(easing, 0.0F), 0.0F);
    EXPECT_EQ(Maths::ease(easing, 1.0F), 1.0F);
}

TEST_P(MathsEasingTests, ClampsTimeBeforeZeroAndAfterOne)
{
    const Maths::Easing easing = GetParam().easing;
    EXPECT_EQ(Maths::ease(easing, -0.0), 0.0);
    EXPECT_EQ(Maths::ease(easing, -0.5), 0.0);
    EXPECT_EQ(Maths::ease(easing, std::numeric_limits<double>::lowest()), 0.0);
    EXPECT_EQ(Maths::ease(easing, -kInfinity), 0.0);
    EXPECT_EQ(Maths::ease(easing, 1.5), 1.0);
    EXPECT_EQ(Maths::ease(easing, std::numeric_limits<double>::max()), 1.0);
    EXPECT_EQ(Maths::ease(easing, kInfinity), 1.0);
}

TEST_P(MathsEasingTests, KeepsNaN)
{
    const Maths::Easing easing = GetParam().easing;
    EXPECT_TRUE(std::isnan(Maths::ease(easing, kNaN)));
    EXPECT_TRUE(std::isnan(Maths::ease(easing, std::numeric_limits<float>::quiet_NaN())));
}

TEST_P(MathsEasingTests, MatchesItsReferenceFormulaAtTheQuarters)
{
    const Curve& curve = GetParam();
    for (const double t : {0.25, 0.5, 0.75})
        EXPECT_NEAR(Maths::ease(curve.easing, t), curve.reference(t), kTolerance) << "t = " << t;
}

TEST_P(MathsEasingTests, MatchesItsReferenceFormulaEverywhere)
{
    const Curve& curve = GetParam();
    for (int i = 1; i < kSamples; ++i) {
        const double t = sampleTime(i, kSamples);
        EXPECT_NEAR(Maths::ease(curve.easing, t), curve.reference(t), kTolerance) << "t = " << t;
    }
}

TEST_P(MathsEasingTests, MatchesItsReferenceFormulaInFloat)
{
    const Curve& curve = GetParam();
    for (int i = 1; i < kSamples; ++i) {
        const auto t = static_cast<float>(sampleTime(i, kSamples));
        EXPECT_NEAR(Maths::ease(curve.easing, t), curve.reference(t), kFloatTolerance) << "t = " << t;
    }
}

// ── ease() ───────────────────────────────────────────────────────────────────

TEST(MathsEasingTests, QuadIsAQuarterInAndThreeQuartersOutAtHalfTime)
{
    EXPECT_EQ(Maths::ease(Maths::Easing::InQuad, 0.5), 0.25);
    EXPECT_EQ(Maths::ease(Maths::Easing::OutQuad, 0.5), 0.75);
}

TEST(MathsEasingTests, LinearIsTheTimeItself)
{
    for (int i = 0; i <= kSamples; ++i) {
        const double t = sampleTime(i, kSamples);
        EXPECT_EQ(Maths::ease(Linear, t), t);
    }
}

TEST(MathsEasingTests, ReturnsTheTypeOfTheTime)
{
    static_assert(std::same_as<decltype(Maths::ease(InQuad, std::declval<float>())), float>);
    static_assert(std::same_as<decltype(Maths::ease(InQuad, std::declval<double>())), double>);
    static_assert(std::same_as<decltype(Maths::ease(InQuad, std::declval<long double>())), long double>);
    static_assert(noexcept(Maths::ease(InQuad, std::declval<double>())));
    EXPECT_EQ(Maths::ease(InQuad, 0.5F), 0.25F);
    EXPECT_EQ(Maths::ease(InQuad, 0.5L), 0.25L);
    EXPECT_EQ(Maths::ease(OutBounce, 0.5L), 0.765625L);
}

TEST(MathsEasingTests, ValueOutsideTheEnumerationBehavesAsLinear)
{
    const auto unknown = static_cast<Maths::Easing>(200);
    EXPECT_EQ(Maths::ease(unknown, 0.3), 0.3);
    EXPECT_EQ(Maths::ease(unknown, 0.0), 0.0);
    EXPECT_EQ(Maths::ease(unknown, 1.0), 1.0);
    EXPECT_EQ(Maths::ease(unknown, -1.0), 0.0);
    EXPECT_EQ(Maths::ease(unknown, 2.0), 1.0);
    EXPECT_TRUE(std::isnan(Maths::ease(unknown, kNaN)));
}

TEST(MathsEasingTests, OutIsInPlayedBackwardAndUpsideDown)
{
    for (const Family& family : kFamilies)
        for (int i = 0; i <= kSamples; ++i) {
            const double t = sampleTime(i, kSamples);
            EXPECT_NEAR(Maths::ease(family.out, t), 1 - Maths::ease(family.in, 1 - t), kTolerance)
                << nameOf(family.out) << ", t = " << t;
        }
}

TEST(MathsEasingTests, InOutPassesThroughTheMiddleAndIsSymmetric)
{
    for (const Family& family : kFamilies) {
        EXPECT_NEAR(Maths::ease(family.inOut, 0.5), 0.5, kTolerance) << nameOf(family.inOut);
        for (int i = 0; i <= kSamples; ++i) {
            const double t = sampleTime(i, kSamples);
            EXPECT_NEAR(Maths::ease(family.inOut, t) + Maths::ease(family.inOut, 1 - t), 1.0, kTolerance)
                << nameOf(family.inOut) << ", t = " << t;
        }
    }
}

TEST(MathsEasingTests, CurvesWithoutOvershootNeverGoBack)
{
    for (const Curve& curve : kCurves) {
        if (overshoots(curve) || curve.name.ends_with("Bounce"))
            continue;
        double previous = 0;
        for (int i = 0; i <= kSamples; ++i) {
            const double value = Maths::ease(curve.easing, sampleTime(i, kSamples));
            EXPECT_GE(value, previous - kTolerance) << curve.name << ", sample " << i;
            previous = value;
        }
    }
}

TEST(MathsEasingTests, CurvesWithoutOvershootStayBetweenZeroAndOne)
{
    for (const Curve& curve : kCurves) {
        if (overshoots(curve))
            continue;
        const Span values = span(curve.easing);
        EXPECT_GE(values.low, 0.0) << curve.name;
        EXPECT_LE(values.high, 1.0) << curve.name;
    }
}

TEST(MathsEasingTests, BackPullsBackAndOvershootsByATenth)
{
    const Span in = span(InBack);
    EXPECT_NEAR(in.low, -0.1, kOvershootTolerance);
    EXPECT_EQ(in.high, 1.0);
    const Span out = span(OutBack);
    EXPECT_EQ(out.low, 0.0);
    EXPECT_NEAR(out.high, 1.1, kOvershootTolerance);
    const Span inOut = span(InOutBack);
    EXPECT_NEAR(inOut.low, -0.1, kOvershootTolerance);
    EXPECT_NEAR(inOut.high, 1.1, kOvershootTolerance);
}

TEST(MathsEasingTests, ElasticOscillatesBeyondZeroAndOne)
{
    const Span in = span(InElastic);
    EXPECT_NEAR(in.low, -0.373, kOvershootTolerance);
    EXPECT_EQ(in.high, 1.0);
    const Span out = span(OutElastic);
    EXPECT_EQ(out.low, 0.0);
    EXPECT_NEAR(out.high, 1.373, kOvershootTolerance);
    const Span inOut = span(InOutElastic);
    EXPECT_NEAR(inOut.low, -0.118, kOvershootTolerance);
    EXPECT_NEAR(inOut.high, 1.118, kOvershootTolerance);
}

TEST(MathsEasingTests, BounceTouchesOneBetweenBouncesThatLoseThreeQuartersOfTheirHeight)
{
    constexpr double kLength = 2.75;   // the time of the fall is 1 / 2.75
    // Back to 1 at the end of the fall and of each bounce.
    for (const double end : {1.0, 2.0, 2.5})
        EXPECT_NEAR(Maths::ease(OutBounce, end / kLength), 1.0, kTolerance) << "u = " << end;
    // The middles of the bounces, 1/4, 1/16 then 1/64 below 1.
    EXPECT_NEAR(Maths::ease(OutBounce, 1.5 / kLength), 0.75, kTolerance);
    EXPECT_NEAR(Maths::ease(OutBounce, 2.25 / kLength), 0.9375, kTolerance);
    EXPECT_NEAR(Maths::ease(OutBounce, 2.625 / kLength), 0.984375, kTolerance);
}
