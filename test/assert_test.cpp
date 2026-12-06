#include <algorithm>
#include <cctype>
#include <string>

#include "mjt_utils/assert.hpp"
#include "mjt_utils/log.hpp"

auto main(int argc, char* argv[]) -> int {

  bool test_value = true;

  if (argc > 1) {

    std::string arg1_str{argv[1]};
    std::transform(arg1_str.begin(), arg1_str.end(), arg1_str.begin(),
                   [](auto c) { return std::tolower(c); });
    if (arg1_str == "false")
      test_value = false;
    else
      mjt::Logger::log_error("Unkonw argument : {}", argv[1]);
  }

  mjt::mjtassert(test_value, "Should be true");

  return 0;
}