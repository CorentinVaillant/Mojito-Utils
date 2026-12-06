#include "log.hpp"

#include <memory>
#include <ostream>

#ifndef __cpp_lib_print
#error "the cpp lib print feature must be enable"
#endif

namespace mjt::Logger {

// -- Attributs -- //
static std::unique_ptr<std::ostream> out_stream = nullptr;
static LogLevel verbose_level =
#ifndef NDEBUG
    LogLevel::DEBUG;
#else
    LogLevel::INFO;
#endif
// -- Methods -- //

auto set_out_stream(std::unique_ptr<std::ostream>&& stream) -> void {
  out_stream = std::move(stream);
}

auto set_log_level(LogLevel lvl) -> void { verbose_level = lvl; }

auto get_output_file(LogLevel) -> std::ostream& {
  if (!out_stream)
    return std::cout;
  else
    return *out_stream;
}
auto get_premessage_str(LogLevel log_lvl) -> const char* {
  switch (log_lvl) {
  case LogLevel::TRACE:
    return "[\e[0;33mTRACE\e[0m]";
  case LogLevel::DEBUG:
    return "[\e[0;34mDEBUG\e[0m]";
  case LogLevel::INFO:
    return "[\e[0;96mINFO\e[0m ]";
  case LogLevel::WARNING:
    return "[\e[1;33mWARN\e[0m ]";
  case LogLevel::ERROR:
    return "[\e[1;31mERROR\e[0m]";
  case LogLevel::CRITICAL:
    return "[\e[1;91mCRIT\e[0m ]";
  default:
    return "[\e[47m    \e0m]";
  }
}

auto is_logged(LogLevel log_lvl) -> bool { return log_lvl >= verbose_level; }

} // namespace mjt::Logger
