#include "util/id_generator.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <thread>
#include <unordered_set>
#include <vector>

#include "tests/test_printers.h"
#include "util/ids.h"
#include "util/strong_type.h"

namespace rondo {
namespace {

TEST(IDGeneratorTest, FirstIdIsOne) {
	IDGenerator<ObjectID> generator;
	EXPECT_EQ(generator.Next(), ObjectID{1});
}

TEST(IDGeneratorTest, NeverReturnsInvalid) {
	IDGenerator<ObjectID> generator;
	for (int i = 0; i < 1000; ++i) {
		ASSERT_TRUE(generator.Next().is_valid()) << "i = " << i;
	}
}

TEST(IDGeneratorTest, IdsIncreaseByOne) {
	IDGenerator<ObjectID> generator;
	ObjectID              prev = generator.Next();
	for (int i = 0; i < 1000; ++i) {
		const ObjectID next = generator.Next();
		ASSERT_EQ(next.value, prev.value + 1);
		prev = next;
	}
}

TEST(IDGeneratorTest, GeneratorsAreIndependent) {
	IDGenerator<ObjectID> a;
	IDGenerator<ObjectID> b;
	EXPECT_EQ(a.Next(), ObjectID{1});
	EXPECT_EQ(a.Next(), ObjectID{2});
	EXPECT_EQ(b.Next(), ObjectID{1});
}

TEST(IDGeneratorTest, WorksForEachIdType) {
	IDGenerator<ObjectID> objects;
	IDGenerator<SceneID>  scenes;
	EXPECT_EQ(objects.Next(), ObjectID{1});
	EXPECT_EQ(scenes.Next(), SceneID{1});
	EXPECT_EQ(objects.Next(), ObjectID{2});
	EXPECT_EQ(scenes.Next(), SceneID{2});
}

TEST(IDGeneratorTest, WorksWithUnsigned64BitId) {
	struct WideTag {};
	using WideID = StrongType<WideTag, std::uint64_t>;

	IDGenerator<WideID> generator;
	EXPECT_EQ(generator.Next(), WideID{1});
	EXPECT_EQ(generator.Next(), WideID{2});
}

TEST(IDGeneratorTest, UniqueAcrossThreads) {
	constexpr int kThreadCount  = 8;
	constexpr int kIdsPerThread = 20000;

	IDGenerator<ObjectID>              generator;
	std::vector<std::vector<ObjectID>> results(kThreadCount);

	std::vector<std::thread> threads;
	threads.reserve(kThreadCount);
	for (auto& out : results) {
		threads.emplace_back([&generator, &out] {
			out.reserve(kIdsPerThread);
			for (int i = 0; i < kIdsPerThread; ++i) {
				out.push_back(generator.Next());
			}
		});
	}
	for (auto& thread : threads) {
		thread.join();
	}

	std::unordered_set<ObjectID> seen;
	seen.reserve(static_cast<std::size_t>(kThreadCount) * kIdsPerThread);
	for (const auto& ids : results) {
		// スレッド内では発行順に増加している。
		EXPECT_TRUE(std::is_sorted(ids.begin(), ids.end()));
		for (const ObjectID id : ids) {
			ASSERT_TRUE(id.is_valid());
			ASSERT_TRUE(seen.insert(id).second) << "duplicated id: " << id.value;
		}
	}

	// 1 から N までが過不足なく発行されている。
	constexpr int kTotal = kThreadCount * kIdsPerThread;
	EXPECT_EQ(seen.size(), static_cast<std::size_t>(kTotal));
	EXPECT_TRUE(seen.contains(ObjectID{1}));
	EXPECT_TRUE(seen.contains(ObjectID{kTotal}));
	EXPECT_FALSE(seen.contains(ObjectID{kTotal + 1}));

	// 全スレッドの終了後は続きの値から発行される。
	EXPECT_EQ(generator.Next(), ObjectID{kTotal + 1});
}

#if GTEST_HAS_DEATH_TEST
// 値の型の上限を超えると assert で止まる（Debug ビルドのみ）。
// int だと 21 億回呼ぶ必要があるので、int16_t の ID で確かめる。
TEST(IDGeneratorDeathTest, AssertsWhenExhausted) {
	struct SmallTag {};
	using SmallID = StrongType<SmallTag, std::int16_t>;

	IDGenerator<SmallID> generator;
	for (int i = 0; i < 32767; ++i) {
		(void)generator.Next();
	}
	EXPECT_DEBUG_DEATH((void)generator.Next(), "ID exhausted");
}
#endif  // GTEST_HAS_DEATH_TEST

}  // namespace
}  // namespace rondo
