/*
    aglea
    Copyright (C) 2026  miyabi-no1-fan

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/
#pragma once
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <functional>
#include <ranges>

namespace aglea {

// M rows, N columns, stored row-major.
template <typename T, std::size_t M, std::size_t N>
struct mat : std::array<std::array<T, N>, M> {
    static_assert(std::is_arithmetic_v<T>);

    // zero-initialized
    constexpr mat() noexcept : std::array<std::array<T, N>, M>() {}

    // element-wise conversion; overlapping region is copied, the rest stays zero
    template <typename Ts, std::size_t Ms, std::size_t Ns>
    explicit constexpr mat(const mat<Ts, Ms, Ns>& o) noexcept : mat() {
        for (std::size_t i = 0; i < std::min(M, Ms); i++)
            for (std::size_t j = 0; j < std::min(N, Ns); j++)
                (*this)[i][j] = static_cast<T>(o[i][j]);
    }

    // mat2 m = {{1, 2}, {3, 4}};
    template <typename U, std::size_t... Ns>
        requires(sizeof...(Ns) == M && ((Ns == N) && ...))
    constexpr mat(const U (&... rows)[Ns]) noexcept : mat() {
        const U* src[M] = { rows... };
        for (std::size_t i = 0; i < M; i++)
            for (std::size_t j = 0; j < N; j++) (*this)[i][j] = static_cast<T>(src[i][j]);
    }

    static constexpr mat zeros() noexcept { return mat(); }

    static constexpr mat identity() noexcept
        requires(M == N)
    {
        mat x;
        for (std::size_t i = 0; i < N; i++) x[i][i] = T(1);
        return x;
    }

    template <std::convertible_to<T> U>
    static constexpr mat fill(const U& v) noexcept {
        mat x;
        std::ranges::fill(x | std::views::join, static_cast<T>(v));
        return x;
    }

    constexpr mat& operator+=(const mat& o) noexcept {
        for (auto [a, b] : std::views::zip(*this | std::views::join, o | std::views::join)) a += b;
        return *this;
    }
    constexpr mat& operator-=(const mat& o) noexcept {
        for (auto [a, b] : std::views::zip(*this | std::views::join, o | std::views::join)) a -= b;
        return *this;
    }
    constexpr mat& operator*=(const T& s) noexcept {
        for (auto& v : *this | std::views::join) v *= s;
        return *this;
    }
    constexpr mat& operator/=(const T& s) noexcept {
        for (auto& v : *this | std::views::join) v /= s;
        return *this;
    }

    // clang-format off
    constexpr mat operator+(const mat& o) const noexcept { mat r = *this; return r += o; }
    constexpr mat operator-(const mat& o) const noexcept { mat r = *this; return r -= o; }
    constexpr mat operator*(const T& s)   const noexcept { mat r = *this; return r *= s; }
    constexpr mat operator/(const T& s)   const noexcept { mat r = *this; return r /= s; }
    constexpr mat operator-()             const noexcept { return mat() - *this; }
    friend constexpr mat operator*(const T& s, const mat& m) noexcept { return m * s; }
    // clang-format on

    constexpr auto operator<=>(const mat&) const noexcept = default;

    template <std::size_t L>
    constexpr mat<T, M, L> operator*(const mat<T, N, L>& o) const noexcept {
        mat<T, M, L> c;
        for (std::size_t i = 0; i < M; i++)
            for (std::size_t j = 0; j < L; j++)
                for (std::size_t k = 0; k < N; k++) c[i][j] += (*this)[i][k] * o[k][j];
        return c;
    }

    constexpr mat& operator*=(const mat<T, N, N>& o) noexcept { return *this = *this * o; }

    constexpr mat<T, N, M> transpose() const noexcept {
        mat<T, N, M> x;
        for (std::size_t i = 0; i < M; i++)
            for (std::size_t j = 0; j < N; j++) x[j][i] = (*this)[i][j];
        return x;
    }

    template <typename R = T>
    constexpr R trace() const noexcept
        requires(M == N)
    {
        R res{};
        for (std::size_t i = 0; i < N; i++) res += static_cast<R>((*this)[i][i]);
        return res;
    }

    // submatrix with row r and column c removed
    constexpr auto minor(std::size_t r, std::size_t c) const noexcept
        requires(M > 1 && N > 1)
    {
        mat<T, M - 1, N - 1> res;
        for (std::size_t i = 0; i < M - 1; i++)
            for (std::size_t j = 0; j < N - 1; j++) res[i][j] = (*this)[i + (i >= r)][j + (j >= c)];
        return res;
    }

    template <typename R = T>
    constexpr R determinant() const noexcept
        requires(M == N)
    {
        if constexpr (N == 1) {
            return static_cast<R>((*this)[0][0]);
        } else if constexpr (N == 2) {
            R a = static_cast<R>((*this)[0, 0]);
            R b = static_cast<R>((*this)[0, 1]);
            R c = static_cast<R>((*this)[1, 0]);
            R d = static_cast<R>((*this)[1, 1]);
            return a * d - b * c;
        } else {
            R det{};
            for (std::size_t j = 0; j < N; j++) {
                R term = static_cast<R>((*this)[0][j]) * minor(0, j).template determinant<R>();
                det += (j % 2) ? -term : term;
            }
            return det;
        }
    }

    // sqrt(sum of squares); column vectors only
    template <typename R = T>
    constexpr R length() const noexcept
        requires(N == 1)
    {
        R sq = std::ranges::fold_left(*this | std::views::join, R{}, [](R acc, const T& v) {
            return acc + static_cast<R>(v) * static_cast<R>(v);
        });
        return std::sqrt(sq);
    }

    constexpr std::array<T, std::min(M, N)> diagonal() const noexcept {
        std::array<T, std::min(M, N)> res;
        for (std::size_t i = 0; i < res.size(); i++) res[i] = (*this)[i][i];
        return res;
    }
};

// column vector
template <typename T, std::size_t M>
struct vec : mat<T, M, 1> {
    constexpr vec() noexcept = default;
    constexpr vec(const mat<T, M, 1>& v) noexcept : mat<T, M, 1>(v) {}

    // conversion between element types / sizes
    template <typename Tx, std::size_t Mx>
    constexpr vec(const vec<Tx, Mx>& o) noexcept : mat<T, M, 1>(o) {}

    // vec3(1, 2, 3)
    template <typename... U>
        requires(sizeof...(U) == M)
    constexpr vec(const U&... args) noexcept {
        std::size_t i = 0;
        (((*this)[i++] = static_cast<T>(args)), ...);
    }

    // vec4(vec3(1, 2, 3), 4)
    template <std::size_t Mx, typename Tx, typename... U>
        requires(sizeof...(U) > 0 && sizeof...(U) + Mx == M)
    constexpr vec(const vec<Tx, Mx>& o, const U&... args) noexcept {
        std::size_t i = 0;
        for (; i < Mx; i++) (*this)[i] = static_cast<T>(o[i]);
        (((*this)[i++] = static_cast<T>(args)), ...);
    }

    constexpr T& operator[](std::size_t i) noexcept {
        assert(i < M);
        return mat<T, M, 1>::operator[](i)[0];
    }
    constexpr const T& operator[](std::size_t i) const noexcept {
        assert(i < M);
        return mat<T, M, 1>::operator[](i)[0];
    }

    static constexpr vec normalize(const vec& v) noexcept { return v / v.length(); }

    template <typename R = T, typename Tx, typename Ty>
    static constexpr R dot(const vec<Tx, M>& x, const vec<Ty, M>& y) noexcept {
        R d{};
        for (auto [a, b] : std::views::zip(x | std::views::join, y | std::views::join))
            d += static_cast<R>(a) * static_cast<R>(b);
        return d;
    }

    // 2D: scalar z-component; 3D: vector
    template <typename R = T, typename Tx, typename Ty>
    static constexpr auto cross(const vec<Tx, M>& x, const vec<Ty, M>& y) noexcept
        requires(M == 2 || M == 3)
    {
        auto X = [&](std::size_t i) { return static_cast<R>(x[i]); };
        auto Y = [&](std::size_t i) { return static_cast<R>(y[i]); };
        if constexpr (M == 2) return X(0) * Y(1) - X(1) * Y(0);
        else
            return vec<R, 3>(X(1) * Y(2) - X(2) * Y(1), X(2) * Y(0) - X(0) * Y(2),
                             X(0) * Y(1) - X(1) * Y(0));
    }
};

using vec2 = vec<float, 2>;
using vec3 = vec<float, 3>;
using vec4 = vec<float, 4>;

using uvec2 = vec<unsigned, 2>;
using uvec3 = vec<unsigned, 3>;
using uvec4 = vec<unsigned, 4>;

using ivec2 = vec<int, 2>;
using ivec3 = vec<int, 3>;
using ivec4 = vec<int, 4>;

using mat2x2 = mat<float, 2, 2>;
using mat3x3 = mat<float, 3, 3>;
using mat4x4 = mat<float, 4, 4>;

using mat2 = mat2x2;
using mat3 = mat3x3;
using mat4 = mat4x4;

}  // namespace aglea

namespace std {
template <typename T, std::size_t M, std::size_t N>
struct hash<aglea::mat<T, M, N>> {
    std::size_t operator()(const aglea::mat<T, M, N>& v) const noexcept {
        std::size_t seed = 0;

        // https://stackoverflow.com/a/57595105
        auto combine = [&seed](const T& v) {
            seed ^= std::hash<T>{}(v) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
        };

        std::ranges::for_each(v | std::views::join, combine);

        return seed;
    }
};
template <typename T, std::size_t M>
struct hash<aglea::vec<T, M>> : hash<aglea::mat<T, M, 1>> {};
}  // namespace std
