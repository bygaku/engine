// StrongType の基本動作のテスト。
// 最初に対象ヘッダを include して、ヘッダ単体でコンパイルできることも確認する。
#include "util/strong_type.h"

#include <gtest/gtest.h>

#include <concepts>
#include <cstdint>
#include <functional>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>

#include "tests/test_printers.h"

namespace rondo {
namespace {

struct FooTag {};
struct BarTag {};

using FooID = StrongType<FooTag, int>;
using BarID = StrongType<BarTag, int>;

// ---- コンパイル時の性質 ----------------------------------------------------

// int から暗黙には作れない（explicit コンストラクタ）。
static_assert(!std::is_convertible_v<int, FooID>);
static_assert(std::is_constructible_v<FooID, int>);

// タグが違う型どうしは変換も比較もできない。
static_assert(!std::is_convertible_v<FooID, BarID>);
static_assert(!std::is_constructible_v<BarID, FooID>);
static_assert(!std::equality_comparable_with<FooID, BarID>);

// 同じ型どうしは比較できる。
static_assert(std::totally_ordered<FooID>);

// constexpr で使える。
static_assert(FooID{}.value == 0);
static_assert(!FooID{}.is_valid());
static_assert(FooID{3}.is_valid());
static_assert(FooID{1} < FooID{2});

// ラップしてもサイズとコピーの性質は変わらない。
static_assert(sizeof(FooID) == sizeof(int));
static_assert(std::is_trivially_copyable_v<FooID>);

// ---- 実行時のテスト --------------------------------------------------------

TEST(StrongTypeTest, DefaultConstructedIsInvalid) {
	constexpr FooID id;
	EXPECT_EQ(id.value, 0);
	EXPECT_FALSE(id.is_valid());
}

TEST(StrongTypeTest, ExplicitConstructionHoldsValue) {
	constexpr FooID id{42};
	EXPECT_EQ(id.value, 42);
	EXPECT_TRUE(id.is_valid());
}

TEST(StrongTypeTest, NegativeValueIsValid) {
	// 無効値は 0 だけ。負の値は有効として扱う。
	EXPECT_TRUE(FooID{-1}.is_valid());
}

TEST(StrongTypeTest, EqualityComparison) {
	EXPECT_EQ(FooID{1}, FooID{1});
	EXPECT_NE(FooID{1}, FooID{2});
	EXPECT_EQ(FooID{}, FooID{0});
}

TEST(StrongTypeTest, OrderingComparison) {
	EXPECT_LT(FooID{1}, FooID{2});
	EXPECT_GT(FooID{3}, FooID{2});
	EXPECT_LE(FooID{2}, FooID{2});
	EXPECT_GE(FooID{2}, FooID{2});
}

TEST(StrongTypeTest, CopyKeepsValue) {
	constexpr FooID a{7};
	FooID           b = a;
	EXPECT_EQ(a, b);
	b = FooID{8};
	EXPECT_EQ(a.value, 7);
	EXPECT_EQ(b.value, 8);
}

TEST(StrongTypeTest, HashMatchesUnderlyingType) {
	constexpr FooID id{123};
	EXPECT_EQ(std::hash<FooID>{}(id), std::hash<int>{}(123));
}

TEST(StrongTypeTest, EqualValuesHaveEqualHashes) {
	EXPECT_EQ(std::hash<FooID>{}(FooID{5}), std::hash<FooID>{}(FooID{5}));
}

TEST(StrongTypeTest, UsableAsUnorderedMapKey) {
	std::unordered_map<FooID, int> map;
	map[FooID{1}] = 10;
	map[FooID{2}] = 20;
	map[FooID{1}] = 11;  // 同じキーは上書きされる

	ASSERT_EQ(map.size(), 2u);
	EXPECT_EQ(map.at(FooID{1}), 11);
	EXPECT_EQ(map.at(FooID{2}), 20);
	EXPECT_EQ(map.count(FooID{3}), 0u);
}

TEST(StrongTypeTest, UsableInUnorderedSet) {
	std::unordered_set<FooID> set;
	EXPECT_TRUE(set.insert(FooID{1}).second);
	EXPECT_FALSE(set.insert(FooID{1}).second);
	EXPECT_TRUE(set.insert(FooID{2}).second);
	EXPECT_EQ(set.size(), 2u);
}

TEST(StrongTypeTest, WorksWithOtherUnderlyingTypes) {
	using WideID = StrongType<FooTag, std::uint64_t>;
	constexpr WideID id{0xFFFF'FFFF'FFFFull};
	EXPECT_TRUE(id.is_valid());
	EXPECT_FALSE(WideID{}.is_valid());
	EXPECT_EQ(std::hash<WideID>{}(id), std::hash<std::uint64_t>{}(0xFFFF'FFFF'FFFFull));
}

}  // namespace
}  // namespace rondo
