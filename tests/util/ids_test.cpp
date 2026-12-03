/**
 * @file 定数ID のテスト
 */
#include "util/ids.h"

#include <gtest/gtest.h>

#include <concepts>
#include <type_traits>

#include "tests/test_printers.h"

namespace rondo {
namespace {

// ObjectID と SceneID は取り違えられない。
static_assert(!std::is_convertible_v<ObjectID, SceneID>);
static_assert(!std::is_convertible_v<SceneID, ObjectID>);
static_assert(!std::equality_comparable_with<ObjectID, SceneID>);

// 無効値の定数は constexpr で、無効と判定される。
static_assert(!kInvalidObjectID.is_valid());
static_assert(!kInvalidSceneID.is_valid());
static_assert(kInvalidObjectID == ObjectID{});
static_assert(kInvalidSceneID == SceneID{});

TEST(IdsTest, InvalidConstantsAreZero) {
	EXPECT_EQ(kInvalidObjectID.value, 0);
	EXPECT_EQ(kInvalidSceneID.value, 0);
}

TEST(IdsTest, DefaultConstructedEqualsInvalidConstant) {
	EXPECT_EQ(ObjectID{}, kInvalidObjectID);
	EXPECT_EQ(SceneID{}, kInvalidSceneID);
}

TEST(IdsTest, NonZeroIsNotInvalidConstant) {
	EXPECT_NE(ObjectID{1}, kInvalidObjectID);
	EXPECT_NE(SceneID{1}, kInvalidSceneID);
}

}  // namespace
}  // namespace rondo
