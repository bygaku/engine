#ifndef ENGINE_UTIL_ID_GENERATOR_H_
#define ENGINE_UTIL_ID_GENERATOR_H_

#include <atomic>
#include <cassert>
#include <cstdint>
#include <limits>

namespace rondo {

/**
 * @brief スレッドセーフで重複しない ID 生成を行う。
 * @note 値は '1' から始まります。 '0' は無効を示します。
 */
template <typename ID>
class IDGenerator {
public:
	constexpr IDGenerator() noexcept = default;

#pragma region Delete
	IDGenerator(const IDGenerator&)            = delete;
	IDGenerator& operator=(const IDGenerator&) = delete;
	IDGenerator(IDGenerator&&)                 = delete;
	IDGenerator& operator=(IDGenerator&&)      = delete;
#pragma endregion

	/**
	 * @brief 一意の識別子を生成する。
	 * @return 次の識別子の値。
	 */
	[[nodiscard]] ID Next() noexcept {
		using Type      = decltype(ID::value);
		const auto next = counter_.fetch_add(1, std::memory_order_relaxed) + 1;
		assert(next <= static_cast<std::uint64_t>(std::numeric_limits<Type>::max()) && "ID exhausted");
		return ID{static_cast<Type>(next)};
	}

private:
	std::atomic<std::uint64_t> counter_{0};
};

}  // namespace rondo

#endif  // ENGINE_UTIL_ID_GENERATOR_H_
