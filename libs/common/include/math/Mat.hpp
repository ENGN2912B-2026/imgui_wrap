//  Copyright (c) 2026 Daniel Moreno. All rights reserved.
//

#pragma once

#include <array>
#include <algorithm> // require for std::min, std::max (on MacOS)
#include <functional> // require for std::invoke, std::invoke_result_t

namespace math
{
  template <typename T, size_t Rows, size_t Cols>
  class Mat
  {
    std::array<T, Rows * Cols> data_;
  public:

    using value_type = T;
    constexpr static size_t rows = Rows;
    constexpr static size_t cols = Cols;

    constexpr Mat(std::array<T, Rows * Cols> data= {}) : data_{ std::move(data) } {}

    static Mat identity()
    {
      Mat result{};
      for (size_t i = 0; i < std::min(Rows, Cols); ++i)
      {
        result.data_[i * Cols + i] = static_cast<T>(1);
      }
      return result;
    }

    T* data() { return data_.data(); }

    const T* data() const { return data_.data(); }

    T* operator[](size_t row)
    {
      return &data_[row * Cols];
    }

    const T* operator[](size_t row) const
    {
      return &data_[row * Cols];
    }

    template <typename F>
    constexpr auto map(F&& f) const
    {
      using U = std::invoke_result_t<F, const T&>;
      std::array<U, Rows * Cols> result;
      for (size_t i = 0; i < data_.size(); ++i)
      {
        result[i] = std::invoke(f, data_[i]);
      }
      return result;
    }

    template <typename F>
    constexpr auto mapWith(const Mat& other, F&& f) const
    {
      using U = std::invoke_result_t<F, const T&, const T&>;
      std::array<U, Rows * Cols> result;
      for (size_t i = 0; i < data_.size(); ++i)
      {
        result[i] = std::invoke(f, data_[i], other.data_[i]);
      }
      return result;
    }

    template <typename F>
    Mat& apply(F&& f)
    {
      for (size_t i = 0; i < data_.size(); ++i)
      {
        data_[i] = std::invoke(f, data_[i]);
      }
      return *this;
    }

    template <typename F>
    Mat& applyWith(const Mat& other, F&& f)
    {
      for (size_t i = 0; i < data_.size(); ++i)
      {
        data_[i] = std::invoke(f, data_[i], other.data_[i]);
      }
      return *this;
    }

    template <typename U>
    Mat<U, Rows, Cols> cast() const
    {
      return to<U>();
    }

    template <typename U>
    std::array<U, 4> to() const
    {
      return map([](const T& value) { return static_cast<U>(value); });
    }

    Mat operator+(const Mat& other) const
    {
      return mapWith(other, [](const T& a, const T& b) { return a + b; });
    }

    Mat operator-(const Mat& other) const
    {
      return mapWith(other, [](const T& a, const T& b) { return a - b; });
    }

    Mat& operator+=(const Mat& other)
    {
      return applyWith(other, [](const T& a, const T& b) { return a + b; });
    }

    Mat& operator-=(const Mat& other)
    {
      return applyWith(other, [](const T& a, const T& b) { return a - b; });
    }

    Mat operator*(T scalar) const
    {
      return map([scalar](const T& value) { return value * scalar; });
    }

    Mat operator/(T scalar) const
    {
      return map([scalar](const T& value) { return value / scalar; });
    }

    Mat& operator*=(T scalar)
    {
      return apply([scalar](const T& value) { return value * scalar; });
    }

    Mat& operator/=(T scalar)
    {
      return apply([scalar](const T& value) { return value / scalar; });
    }

    constexpr Mat cwiseMin(const Mat& other) const
    {
      return mapWith(other, [](const T& a, const T& b) { return std::min(a, b); });
    }

    constexpr Mat cwiseMax(const Mat& other) const
    {
      return mapWith(other, [](const T& a, const T& b) { return std::max(a, b); });
    }

    bool operator==(const Mat& other) const
    {
      return data_ == other.data_;
    }

    bool operator!=(const Mat& other) const
    {
      return !(*this == other);
    }
  };

  template <typename T, size_t Rows, size_t Cols>
  Mat<T, Rows, Cols> operator*(T scalar, const Mat<T, Rows, Cols>& mat)
  {
    return mat * scalar;
  }

  using Mat4i = Mat<int, 4, 4>;
  using Mat4f = Mat<float, 4, 4>;
  using Mat4d = Mat<double, 4, 4>;

} // namespace math
