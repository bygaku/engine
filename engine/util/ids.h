#ifndef ENGINE_UTIL_IDS_H_
#define ENGINE_UTIL_IDS_H_

#include <type_traits>

#include "util/strong_type.h"

namespace rondo {

struct ObjectIDTag {};
struct SceneIDTag {};

/**
 * @brief オブジェクトインスタンスの識別子。
 * @note 0 は無効値。デフォルト構築すると無効値になる。
 */
using ObjectID = StrongType<ObjectIDTag, int>;

/**
 * @brief シーンインスタンスの識別子。
 * @note 0 は無効値。デフォルト構築すると無効値になる。
 */
using SceneID = StrongType<SceneIDTag, int>;

inline constexpr ObjectID kInvalidObjectID{};  ///! 0 is an invalid number.
inline constexpr SceneID  kInvalidSceneID{};   ///! 0 is an invalid number.

static_assert(sizeof(ObjectID) == sizeof(int));
static_assert(std::is_trivially_copyable_v<ObjectID>);

static_assert(sizeof(SceneID) == sizeof(int));
static_assert(std::is_trivially_copyable_v<SceneID>);

}  // namespace rondo

#endif  // ENGINE_UTIL_IDS_H_
