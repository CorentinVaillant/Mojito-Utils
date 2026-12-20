
#include "mjt_utils/log.hpp"
#include <iostream>

auto main(int argc, char* argv[]) -> int {

  mjt::LogLevel log_ok{
      .value = mjt::Logger::INFO.value,
      .prefix = "[\e[1;32mOK   \e[0m]",
  };

  mjt::LogLevel log_unregistered{
      .value = 10000,
      .prefix = "SHOULD NOT APEAR !",
  };

  mjt::Logger::add_log_lvl(log_ok, std::clog);

  mjt::Logger::log_trace("Trace : {}", mjt::Logger::TRACE.value);
  mjt::Logger::log_debug("Debug : {}", mjt::Logger::DEBUG.value);
  mjt::Logger::log_info("Info : {}", mjt::Logger::INFO.value);
  mjt::Logger::log(log_ok, "Ok : {}", log_ok.value);
  mjt::Logger::log_warning("Warning : {}", mjt::Logger::WARNING.value);
  mjt::Logger::log_error("Error : {}", mjt::Logger::ERROR.value);
  mjt::Logger::log_critical("Critical : {}", mjt::Logger::CRITICAL.value);
  mjt::Logger::log(log_unregistered, "Should not apear !");

  return 0;
}