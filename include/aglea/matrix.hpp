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
#include <iterator>
#include <ranges>
#include <stdexcept>

namespace aglea {

template <typename T, std::size_t M, std::size_t N>
class mat {
    std::array<std::array<T, N>, M> data;

   public:
    /*
        CONSTRUCTORS
    */

    // default is zero-initialized
    constexpr mat() : data() {}

    // conversion
    template <typename Ts, std::size_t Ms, std::size_t Ns>
    explicit constexpr mat(const mat<Ts, Ms, Ns>& o) : mat() {
        for (std::size_t i = 0; i < std::min(M, Ms); i++)
            for (std::size_t j = 0; j < std::min(N, Ns); j++)
                (*this)[i, j] = static_cast<T>(o[i, j]);
    }

    template <typename U, std::size_t... Ns>
        requires(sizeof...(Ns) == M) && ((Ns == N) && ...)
    constexpr mat(const U (&... rows)[Ns]) : mat() {
        if constexpr (M > 0) {
            const U* src[M] = { rows... };
            for (std::size_t i = 0; i < M; i++)
                for (std::size_t j = 0; j < N; j++) (*this)[i, j] = static_cast<T>(src[i][j]);
        }
    }

    template <std::forward_iterator It>
    explicit constexpr mat(It first, It last)
        requires(N == 1)
        : mat() {
        if ((std::size_t)std::ranges::distance(first, last) != M)
            throw std::invalid_argument("mat constructor: construct vector len mismatch");
        for (std::size_t i = 0; i < M; i++) (*this)[i, 0] = static_cast<T>(*first++);
    }

    template <std::ranges::forward_range R>
    explicit constexpr mat(const R& r)
        requires(N == 1)
        : mat(std::ranges::begin(r), std::ranges::end(r)) {}

    static constexpr mat identity()
        requires(M == N)
    {
        mat x = zeros();
        for (std::size_t i = 0; i < N; i++) x[i, i] = T(1);
        return x;
    }

    static constexpr mat zeros() { return mat(); }

    // clang-format off
    /*
        INDEXING
    */
    constexpr const std::array<T, N>& operator[](std::size_t i) const { assert(i < M); return data[i]; }
    constexpr const T& operator[](std::size_t i, std::size_t j) const { assert(i < M && j < N); return data[i][j]; }

    constexpr std::array<T, N>& operator[](std::size_t i) { assert(i < M); return data[i]; }
    constexpr T& operator[](std::size_t i, std::size_t j) { assert(i < M && j < N); return data[i][j]; }

    /*
        BASIC ARITHMETIC
    */
    constexpr mat operator+(const mat& other) const { return map(other, [](auto&& a, auto&& b) { return a + b; }); }
    constexpr mat operator-(const mat& other) const { return map(other, [](auto&& a, auto&& b) { return a - b; }); }
    constexpr mat operator*(const T& scalar) const { return map([&scalar](auto&& a) { return a * scalar; }); }
    constexpr mat operator/(const T& scalar) const { return map([&scalar](auto&& a) { return a / scalar; }); }
    constexpr mat& operator+=(const mat& other) { return for_each([&other](T& v, std::size_t i, std::size_t j) { v += other[i, j]; }); }
    constexpr mat& operator-=(const mat& other) { return for_each([&other](T& v, std::size_t i, std::size_t j) { v -= other[i, j]; }); }
    constexpr mat& operator*=(const T& scalar) { return for_each([&scalar](T& v, std::size_t, std::size_t) { v *= scalar; }); }
    constexpr mat& operator/=(const T& scalar) { return for_each([&scalar](T& v, std::size_t, std::size_t) { v /= scalar; }); }
    friend constexpr mat operator*(const T& scalar, const mat& self) { return self * scalar; }
    constexpr mat operator-() const { mat v; v.for_each([this](auto&& elm, std::size_t i, std::size_t j) {elm = -(*this)[i, j];}); return v; }
    constexpr auto operator<=>(const mat& other) const noexcept = default;
    // clang-format on

    /*
        LINEAR ALGEBRA CORE
    */

    template <typename R = T>
    constexpr R trace() const
        requires(M == N)
    {
        R res{};
        for (std::size_t i = 0; i < N; i++) res += static_cast<R>((*this)[i, i]);
        return res;
    }

    template <std::size_t L>
    constexpr mat<T, M, L> operator*(const mat<T, N, L>& other) const {
        auto c = mat<T, M, L>::zeros();
        for (std::size_t i = 0; i < M; i++)
            for (std::size_t j = 0; j < L; j++)
                for (std::size_t k = 0; k < N; k++) c[i, j] += (*this)[i, k] * other[k, j];
        return c;
    }

    constexpr mat<T, M, N>& operator*=(const mat<T, N, N>& other) {
        auto c = mat<T, M, N>::zeros();
        for (std::size_t i = 0; i < M; i++)
            for (std::size_t j = 0; j < N; j++)
                for (std::size_t k = 0; k < N; k++) c[i, j] += (*this)[i, k] * other[k, j];
        *this = c;
        return *this;
    }

    constexpr mat<T, N, M> transpose() const {
        mat<T, N, M> x;
        for (std::size_t i = 0; i < M; i++)
            for (std::size_t j = 0; j < N; j++) x[j, i] = (*this)[i, j];
        return x;
    }

    template <typename R = T>
    constexpr R length() const
        requires(N == 1)
    {
        R result{};
        this->for_each([&result](auto& v, std::size_t, std::size_t) {
            R x = static_cast<R>(v);
            x *= x;  // v^2
            result += x;
        });
        return std::sqrt(result);
    }

    template <typename R = T>
    constexpr R determinant() const
        requires(M == N && N < 3)
    {
        if constexpr (N == 0) {
            return static_cast<R>(1);
        } else if constexpr (N == 1) {
            return static_cast<R>((*this)[0, 0]);
        } else if constexpr (N == 2) {
            R a = static_cast<R>((*this)[0, 0]);
            R b = static_cast<R>((*this)[0, 1]);
            R c = static_cast<R>((*this)[1, 0]);
            R d = static_cast<R>((*this)[1, 1]);
            return a * d - b * c;
        }
    }

    /*
        UTILITY
    */

    constexpr std::array<T, std::min(M, N)> diagonal() const {
        auto res = std::array<T, std::min(M, N)>();
        for (std::size_t i = 0; i < std::min(M, N); i++) res[i] = (*this)[i, i];
        return res;
    }

    template <typename R = T>
    constexpr R sum() const {
        R sum{};
        this->for_each([&sum](auto& v, std::size_t, std::size_t) { sum += static_cast<R>(v); });
        return sum;
    }

    template <typename R = T>
    constexpr R mean() const
        requires(M > 0 && N > 0)
    {
        return sum<R>() / static_cast<R>(M * N);
    }

    constexpr const T& min() const
        requires(M > 0 && N > 0)
    {
        const T* best = &(*this)[0, 0];
        this->for_each(
            [&best](const T& v, std::size_t, std::size_t) { best = (v < *best) ? &v : best; });
        return *best;
    }

    constexpr const T& max() const
        requires(M > 0 && N > 0)
    {
        const T* best = &(*this)[0, 0];
        this->for_each(
            [&best](const T& v, std::size_t, std::size_t) { best = (v > *best) ? &v : best; });
        return *best;
    }

    template <typename U>
        requires(std::convertible_to<U, T>)
    constexpr mat& fill(const U& v) {
        this->for_each([&v](T& x, std::size_t, std::size_t) { x = T(v); });
        return *this;
    }

    // result[i, j] = f(self[i, j], other[i, j]), for all i, j in [0, min(M, Mo, Mr)), [0, min(N,
    // No, Nr))
    template <typename Tr = T, std::size_t Mr = M, std::size_t Nr = N, typename F, typename To,
              std::size_t Mo, std::size_t No>
    constexpr mat<Tr, Mr, Nr> map(const mat<To, Mo, No>& other, F&& f) const {
        mat<Tr, Mr, Nr> res;
        for (std::size_t i = 0; i < std::min(std::min(M, Mo), Mr); i++)
            for (std::size_t j = 0; j < std::min(std::min(N, No), Nr); j++)
                res[i, j] = Tr(f((*this)[i, j], other[i, j]));
        return res;
    }

    // result[i, j] = f(self[i, j]), for all i, j in [0, min(M, Mr)), [0, min(N, Nr))
    template <typename Tr = T, std::size_t Mr = M, std::size_t Nr = N, typename F>
    constexpr mat<Tr, Mr, Nr> map(F&& f) const {
        mat<Tr, Mr, Nr> res;
        for (std::size_t i = 0; i < std::min(M, Mr); i++)
            for (std::size_t j = 0; j < std::min(N, Nr); j++) res[i, j] = Tr(f((*this)[i, j]));
        return res;
    }

    // f(self[i, j], i, j), for all i, j in [0, M), [0, N)
    template <typename F>
    constexpr auto& for_each(this auto& self, F&& f) {
        for (std::size_t i = 0; i < M; i++)
            for (std::size_t j = 0; j < N; j++) (void)f(self[i, j], i, j);
        return self;
    }
};

template <typename T, std::size_t M>
class vec : public mat<T, M, 1> {
   public:
    constexpr vec() = default;
    constexpr vec(const mat<T, M, 1>& v) : mat<T, M, 1>(v) {}

    template <typename Tx, std::size_t Mx>
    friend class vec;

    template <typename Tx, std::size_t Mx>
    constexpr vec(const vec<Tx, Mx>& o) : mat<T, M, 1>(o) {}

    template <typename... U>
        requires(sizeof...(U) == M)
    constexpr vec(const U&... arg) : vec() {
        std::size_t i = 0;
        (((*this)[i++] = static_cast<T>(arg)), ...);
    }

    template <std::size_t Mx, typename Tx, typename... U>
        requires(sizeof...(U) + Mx == M)
    constexpr vec(const vec<Tx, Mx>& o, const U&... arg) : vec() {
        std::size_t i = 0;
        for (; i < Mx; i++) (*this)[i] = static_cast<T>(o[i]);
        (((*this)[i++] = static_cast<T>(arg)), ...);
    }

    using mat<T, M, 1>::operator[];

    constexpr T& operator[](std::size_t i) {
        assert(i < M);
        return mat<T, M, 1>::operator[](i, 0);
    }

    constexpr const T& operator[](std::size_t i) const {
        assert(i < M);
        return mat<T, M, 1>::operator[](i, 0);
    }

    static constexpr vec normalize(const vec& self) { return self / self.length(); }

    template <typename R = T, typename Tx = T, typename Ty = T>
    static constexpr R dot(const vec<Tx, M>& x, const vec<Ty, M>& y) {
        R dot{};
        for (std::size_t i = 0; i < M; i++) dot += static_cast<R>(x[i]) * static_cast<R>(y[i]);
        return dot;
    }

    template <typename R = T, typename Tx = T, typename Ty = T>
    static constexpr R cross(const vec<Tx, M>& x, const vec<Ty, M>& y)
        requires(M == 2)
    {
        return mat<R, M, 2>{
            { static_cast<R>(x[0]), static_cast<R>(x[1]) },
            { static_cast<R>(y[0]), static_cast<R>(y[1]) },
        }
            .determinant();
    }

    template <typename R = T, typename Tx = T, typename Ty = T>
    static constexpr vec<R, M> cross(const vec<Tx, M>& x, const vec<Ty, M>& y)
        requires(M == 3)
    {
        mat<R, 2, 2> i = {
            { static_cast<R>(x[1]), static_cast<R>(x[2]) },
            { static_cast<R>(y[1]), static_cast<R>(y[2]) },
        };

        mat<R, 2, 2> j = {
            { static_cast<R>(x[0]), static_cast<R>(x[2]) },
            { static_cast<R>(y[0]), static_cast<R>(y[2]) },
        };

        mat<R, 2, 2> k = {
            { static_cast<R>(x[0]), static_cast<R>(x[1]) },
            { static_cast<R>(y[0]), static_cast<R>(y[1]) },
        };

        return { i.determinant(), -j.determinant(), k.determinant() };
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

        for (std::size_t i = 0; i < M; i++)
            for (std::size_t j = 0; j < N; j++) combine(v[i, j]);

        return seed;
    }
};
template <typename T, std::size_t M>
struct hash<aglea::vec<T, M>> {
    std::size_t operator()(const aglea::vec<T, M>& v) const noexcept {
        return std::hash<aglea::mat<T, M, 1>>{}(static_cast<const aglea::mat<T, M, 1>&>(v));
    }
};
}  // namespace std
