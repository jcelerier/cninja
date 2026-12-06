#include <cn/check.hpp>
#include <cn/generate.hpp>
#include <cn/options.hpp>

#include <cstdlib>
#if !defined(_WIN32)
#include <sys/wait.h>
#endif

namespace
{
// Run a command and return its exit code: on POSIX, system() returns a wait
// status, which returned as-is from main would be truncated (e.g. 256 -> 0).
int run_command(const std::string& cmd)
{
  const int ret = std::system(cmd.c_str());
#if !defined(_WIN32)
  if (ret == -1)
    return 1;
  if (WIFEXITED(ret))
    return WEXITSTATUS(ret);
  if (WIFSIGNALED(ret))
    return 128 + WTERMSIG(ret);
  return 1;
#else
  return ret;
#endif
}
}

int main(int argc, char** argv)
try
{
  using namespace cn;

  // Set-up
  const auto options = parse_options(argc, argv);

  // Sanity checks
  if (!check_environment())
    return 1;

  // If we are in a build dir we just run a build
  if (!fs::exists("build.ninja"))
  {
    const auto build_path = generate_build_path(options);

    // Create or go to build folder
    {
      fs::create_directory(build_path);

      std::error_code ec;
      fs::current_path(build_path, ec);
      if (ec)
      {
        fmt::print("Could not cd into {} ; aborting.\n", build_path);
        return 1;
      }
    }

    // Run cmake if necessary
    if (!fs::exists("build.ninja"))
    {
      fmt::print("Creating toolchain file...\n");
      {
        std::ofstream f("cninja-toolchain.cmake");
        f << generate_toolchain(options);
      }

      const auto cmd = generate_cmake_call(options);
      fmt::print("Configuring: \n$ {}\n", cmd);
      if (int ret = run_command(cmd); ret != 0)
      {
        return ret;
      }
    }
  }

  // Run the build
  return run_command("cmake --build .");
}
catch (const std::exception& e)
{
  fmt::print("Error: {}\nRun \"cninja help\" for help.", e.what());
  return 1;
}
