// blinkie/layout_unit.h
//
// Mirror of Chromium Blink's LayoutUnit:
//   third_party/blink/renderer/platform/geometry/layout_unit.h
//
// Fixed-point 32-bit signed value with kFractionalBits=6, granularity 1/64
// CSS px, range about +/- 33 million CSS px. Saturating arithmetic at the
// int32 boundaries.
//
// Why fixed-point: layout sums lengths thousands of times per page; floats
// are not associative across long sums and produce platform-dependent
// results. Fixed-point is associative within range and reproducible.

#pragma once

#include <cmath>
#include <compare>
#include <cstdint>
#include <limits>
#include <ostream>

namespace blinkie {

class LayoutUnit {
 public:
  static constexpr int kFractionalBits = 6;
  static constexpr int kFractionalDenom = 1 << kFractionalBits;  // 64
  static constexpr int32_t kRawMax = std::numeric_limits<int32_t>::max();
  static constexpr int32_t kRawMin = std::numeric_limits<int32_t>::min();

  constexpr LayoutUnit() = default;
  constexpr explicit LayoutUnit(int v) : raw_(SatFromInt(v)) {}
  explicit LayoutUnit(float v) : raw_(SatFromFloat(v)) {}
  explicit LayoutUnit(double v) : raw_(SatFromFloat(static_cast<float>(v))) {}

  static constexpr LayoutUnit FromRaw(int32_t r) {
    LayoutUnit u;
    u.raw_ = r;
    return u;
  }
  static constexpr LayoutUnit Max() { return FromRaw(kRawMax); }
  static constexpr LayoutUnit Min() { return FromRaw(kRawMin); }

  constexpr int32_t raw() const { return raw_; }

  // Conversion. ToInt() truncates toward zero, matching Blink.
  constexpr int ToInt() const { return raw_ / kFractionalDenom; }
  constexpr float ToFloat() const {
    return static_cast<float>(raw_) / kFractionalDenom;
  }
  constexpr double ToDouble() const {
    return static_cast<double>(raw_) / kFractionalDenom;
  }

  // Round-toward-floor (toward -inf), Blink "Floor()" semantics.
  constexpr int Floor() const {
    return raw_ >= 0
               ? raw_ / kFractionalDenom
               : -((-static_cast<int64_t>(raw_) + kFractionalDenom - 1) /
                   kFractionalDenom);
  }
  // Round-toward-ceiling (toward +inf).
  constexpr int Ceil() const {
    return raw_ >= 0
               ? static_cast<int>((static_cast<int64_t>(raw_) +
                                   kFractionalDenom - 1) / kFractionalDenom)
               : -((-static_cast<int64_t>(raw_)) / kFractionalDenom);
  }
  // Round half away from zero.
  constexpr int Round() const {
    return raw_ >= 0
               ? static_cast<int>((static_cast<int64_t>(raw_) +
                                   kFractionalDenom / 2) / kFractionalDenom)
               : -static_cast<int>((-static_cast<int64_t>(raw_) +
                                    kFractionalDenom / 2) / kFractionalDenom);
  }

  // Arithmetic. Saturating at int32 boundaries.
  constexpr LayoutUnit operator-() const {
    if (raw_ == kRawMin) return FromRaw(kRawMax);  // saturate
    return FromRaw(-raw_);
  }
  constexpr LayoutUnit& operator+=(LayoutUnit o) {
    raw_ = SatAdd(raw_, o.raw_);
    return *this;
  }
  constexpr LayoutUnit& operator-=(LayoutUnit o) {
    raw_ = SatSub(raw_, o.raw_);
    return *this;
  }
  constexpr LayoutUnit& operator*=(int s) {
    raw_ = SatMulInt(raw_, s);
    return *this;
  }
  constexpr LayoutUnit operator+(LayoutUnit o) const {
    return FromRaw(SatAdd(raw_, o.raw_));
  }
  constexpr LayoutUnit operator-(LayoutUnit o) const {
    return FromRaw(SatSub(raw_, o.raw_));
  }
  constexpr LayoutUnit operator*(int s) const {
    return FromRaw(SatMulInt(raw_, s));
  }

  // Multiplication by another LayoutUnit needs an int64 intermediate to
  // avoid wrap and a shift back by kFractionalBits.
  constexpr LayoutUnit operator*(LayoutUnit o) const {
    int64_t product = static_cast<int64_t>(raw_) * o.raw_;
    int64_t shifted = product / kFractionalDenom;  // toward-zero on neg
    return FromRaw(SatFromInt64(shifted));
  }
  constexpr LayoutUnit operator/(LayoutUnit o) const {
    if (o.raw_ == 0) return FromRaw(raw_ >= 0 ? kRawMax : kRawMin);
    int64_t numerator =
        static_cast<int64_t>(raw_) * kFractionalDenom;
    return FromRaw(SatFromInt64(numerator / o.raw_));
  }
  constexpr LayoutUnit operator/(int s) const {
    if (s == 0) return FromRaw(raw_ >= 0 ? kRawMax : kRawMin);
    return FromRaw(raw_ / s);
  }

  // Comparison.
  friend constexpr auto operator<=>(LayoutUnit a, LayoutUnit b) = default;
  friend constexpr bool operator==(LayoutUnit, LayoutUnit) = default;

 private:
  // Internals. All saturating.
  static constexpr int32_t SatFromInt(int v) {
    int64_t r = static_cast<int64_t>(v) * kFractionalDenom;
    return SatFromInt64(r);
  }
  static int32_t SatFromFloat(float v) {
    if (std::isnan(v)) return 0;
    double r = static_cast<double>(v) * kFractionalDenom;
    if (r >= static_cast<double>(kRawMax)) return kRawMax;
    if (r <= static_cast<double>(kRawMin)) return kRawMin;
    // Round half to even.
    return static_cast<int32_t>(std::nearbyint(r));
  }
  static constexpr int32_t SatFromInt64(int64_t r) {
    if (r > kRawMax) return kRawMax;
    if (r < kRawMin) return kRawMin;
    return static_cast<int32_t>(r);
  }
  static constexpr int32_t SatAdd(int32_t a, int32_t b) {
    return SatFromInt64(static_cast<int64_t>(a) + b);
  }
  static constexpr int32_t SatSub(int32_t a, int32_t b) {
    return SatFromInt64(static_cast<int64_t>(a) - b);
  }
  static constexpr int32_t SatMulInt(int32_t a, int b) {
    return SatFromInt64(static_cast<int64_t>(a) * b);
  }

  int32_t raw_ = 0;
};

inline std::ostream& operator<<(std::ostream& os, LayoutUnit u) {
  return os << u.ToDouble() << "px";
}

}  // namespace blinkie
