#include <catch2/catch_all.hpp>
#include <cn/generate.hpp>

TEST_CASE("cmake arguments are quoted for the shell", "[generate]")
{
  using namespace cn;
  Options opt;
  opt.source_folder = "/src";
  opt.cmake_options = {"-DFOO=bar", "-DCMAKE_IGNORE_PREFIX_PATH=/opt/homebrew;/usr/local"};

  const auto cmd = generate_cmake_call(opt);
#if defined(_WIN32)
  REQUIRE(cmd.find(" -DFOO=bar ") != std::string::npos);
  REQUIRE(cmd.find(" -DCMAKE_IGNORE_PREFIX_PATH=/opt/homebrew;/usr/local ") != std::string::npos);
#else
  REQUIRE(cmd.find(" -DFOO=bar ") != std::string::npos);
  REQUIRE(
      cmd.find(" '-DCMAKE_IGNORE_PREFIX_PATH=/opt/homebrew;/usr/local' ") != std::string::npos);
#endif
}

TEST_CASE("quote_argument", "[generate]")
{
  using namespace cn;
#if defined(_WIN32)
  REQUIRE(quote_argument("-DFOO=bar") == "-DFOO=bar");
  REQUIRE(quote_argument("-DFOO=a b") == "\"-DFOO=a b\"");
  REQUIRE(quote_argument("-DFOO=a&b") == "\"-DFOO=a&b\"");
  REQUIRE(quote_argument("-DFOO=\"x\"") == "\"-DFOO=\\\"x\\\"\"");
  REQUIRE(quote_argument("C:\\a b\\") == "\"C:\\a b\\\\\"");
#else
  REQUIRE(quote_argument("-DFOO=bar") == "-DFOO=bar");
  REQUIRE(quote_argument("") == "''");
  REQUIRE(quote_argument("-DFOO=a b") == "'-DFOO=a b'");
  REQUIRE(quote_argument("-DFOO=a;b") == "'-DFOO=a;b'");
  REQUIRE(quote_argument("-DFOO=$HOME") == "'-DFOO=$HOME'");
  REQUIRE(quote_argument("-DFOO=it's") == "'-DFOO=it'\\''s'");
#endif
}
