#ifndef ENGINE_UTIL_STRONG_TYPE_H_
#define ENGINE_UTIL_STRONG_TYPE_H_

#include <compare>
#include <cstddef>
#include <functional>
#include <utility>

namespace rondo {

/**
 * @brief 既存の型 'T' をもとに、新しい独立した型を作成する。
 * @tparam Tag 新しい型名
 * @tparam Type 既存の型名
 *
 * @note 意図しない暗黙の型変換をコンパイル時に防ぐ。
 */
template <typename Tag, typename Type>
struct StrongType {
	Type value{};

	constexpr StrongType() = default;
	constexpr explicit StrongType(Type v) : value(std::move(v)) {}
	constexpr auto operator<=>(const StrongType&) const = default;

	[[nodiscard]] constexpr bool is_valid() const noexcept { return value != Type{}; }
};

}  // namespace rondo

namespace std {
/**
 * @brief std::hash の特殊化
 */
template <typename Tag, typename Type>
struct hash<rondo::StrongType<Tag, Type>> {
	size_t operator()(const rondo::StrongType<Tag, Type>& st) const noexcept {
		return hash<Type>{}(st.value);
	}
};

}  // namespace std

#endif  // ENGINE_UTIL_STRONG_TYPE_H_
