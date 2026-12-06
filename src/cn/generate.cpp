#include "generate.hpp"

#include <cn/config.hpp>
#include <cn/fmt.hpp>
#include <cn/graph.hpp>
#include <cn/system.hpp>
#include <cn/util.hpp>

#include <algorithm>
#include <cctype>
#include <cstring>

namespace cn
{

std::string quote_argument(std::string_view arg)
{
#if defined(_WIN32)
  // cmd.exe: wrap in double quotes, which also protects & | < > ^,
  // and escape quotes and the backslashes before them.
  const bool needs_quotes
      = arg.empty() || arg.find_first_of(" \t\"&|<>^") != std::string_view::npos;
  if (!needs_quotes)
    return std::string(arg);

  std::string res = "\"";
  std::size_t backslashes = 0;
  for (char c : arg)
  {
    if (c == '\\')
    {
      backslashes++;
    }
    else
    {
      if (c == '"')
        res.append(backslashes + 1, '\\');
      backslashes = 0;
    }
    res += c;
  }
  res.append(backslashes, '\\');
  res += '"';
  return res;
#else
  // POSIX sh: single-quote anything that is not made only of safe characters,
  // so that e.g. ; or $ in a -D value are not interpreted by the shell.
  const bool needs_quotes
      = arg.empty()
        || std::any_of(
            arg.begin(),
            arg.end(),
            [](unsigned char c) { return !(std::isalnum(c) || std::strchr("-_=./:,+@%", c)); });
  if (!needs_quotes)
    return std::string(arg);

  std::string res = "'";
  for (char c : arg)
  {
    if (c == '\'')
      res += "'\\''";
    else
      res += c;
  }
  res += '\'';
  return res;
#endif
}

std::string generate_cmake_call(Options options)
{
  std::string cmd;
  cmd.reserve(1000);
  cmd += fmt::format("cmake -S {}", quote_argument(options.source_folder));
  cmd += " -GNinja -Wno-dev -DCMAKE_TOOLCHAIN_FILE=cninja-toolchain.cmake ";

  for (auto opt : options.cmake_options)
  {
    cmd += quote_argument(opt);
    cmd += ' ';
  }

  return cmd;
}

std::string generate_build_path(Options options)
{
  if (!options.build_folder.empty())
    return options.build_folder;

  std::string p = "build-";
  auto options_names = options.options;
  std::sort(options_names.begin(), options_names.end());

  for (const auto& opt : options_names)
    p += fmt::format("{}-", opt);

  // Remove last dash character
  p.pop_back();
  return p;
}

std::string generate_toolchain(Options options)
{
  std::string toolchain_file;

  // First write down the commands used
  toolchain_file += "#cninja-options: ";
  for(auto& opt : options.options)
  {
    toolchain_file += opt;
    toolchain_file += " ";
  }

  // Then write down the cmake call used if any
  toolchain_file += "\n#cninja-cmake-invocation: ";
  toolchain_file += generate_cmake_call(options);
  toolchain_file += "\n";

  // Append the toolchain content
  toolchain_file += Graph{options}.generate();

  return toolchain_file;
}

}
