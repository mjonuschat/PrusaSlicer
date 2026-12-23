// src/boss/include/boss/foundation/BossL.hpp
//
// Translation-extraction marker for BOSS code. xgettext collects the
// literals passed to it -- see the --keyword list in
// cmake/modules/Localization.cmake. The generator lists each feature's
// header and sources for xgettext, so a feature does not edit list.txt. It mirrors ConfigDefsFDM.cpp's
// file-local L(), which no other translation unit can reach. The name
// differs from L() so a file that already defines its own L() can include
// this header without a conflict.
#pragma once

#include <string>
#include <string_view>

namespace Slic3r::Boss {

inline std::string BossL(const std::string& s) { return s; }

// The same marker for a constexpr string, such as a feature's label.
constexpr std::string_view BossLiteral(std::string_view s) { return s; }

} // namespace Slic3r::Boss
