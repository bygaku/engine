#ifndef TESTS_TEST_PRINTERS_H_
#define TESTS_TEST_PRINTERS_H_

#include <ostream>

#include "util/strong_type.h"

namespace rondo {

template <typename Tag, typename T>
void PrintTo(const StrongType<Tag, T>& id, std::ostream* str) {
	*str << "StrongType(" << +id.value << ")";
}

}  // namespace rondo

#endif  // TESTS_TEST_PRINTERS_H_
