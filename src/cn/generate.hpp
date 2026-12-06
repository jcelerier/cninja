#pragma once
#include <cn/options.hpp>

#include <string>
#include <string_view>

namespace cn
{
//! Quote an argument so that the platform shell passes it unchanged
std::string quote_argument(std::string_view arg);
std::string generate_cmake_call(Options options);
std::string generate_build_path(Options options);
std::string generate_toolchain(Options options);
}
