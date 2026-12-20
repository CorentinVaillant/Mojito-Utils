#include "mjt_utils/log.hpp"

#include <ostream>

//==== Log Output ====//

auto mjt::LogOuput::CombinedOstreams::operator<<(std::string_view str)
    -> CombinedOstreams& {

  for (auto& stream : outputs) *stream << str;

  return *this;
}

auto mjt::LogOuput::CombinedOstreams::flush() -> void {
  for (auto* s : outputs) s->flush();
}

auto mjt::LogOuput::get_level_outputs(LogLevel log_lvl) -> CombinedOstreams& {
  return combined_outputs[log_lvl];
}

auto mjt::LogOuput::operator<<(LogLevel log_lvl) -> CombinedOstreams& {
  return get_level_outputs(log_lvl) << log_lvl.prefix;
}

mjt::LogOuput::LogOuput(std::vector<LogLevel>&& levels, size_t min_level,
                        std::ostream& out)
    : min_level(min_level) {
  for (const auto& lvl : levels) combined_outputs[lvl].outputs.push_back(&out);
}

//==== Logger ====//

namespace mjt::Logger {

// -- Attributs -- //
constexpr size_t DEFAULT_VERBOSE =
#ifndef NDEBUG
    DEBUG.value;
#else
    INFO.value;
#endif

// -- Methods -- //

auto set_output(LogOuput&& out) -> void { get_output() = std::move(out); }
auto get_output() -> LogOuput& {
  static LogOuput log_out =
      LogOuput({TRACE, DEBUG, INFO, WARNING, ERROR, CRITICAL}, DEFAULT_VERBOSE);
  return log_out;
}
auto add_log_lvl(LogLevel lvl, std::span<std::ostream*> outs) -> void {
  get_output().combined_outputs[lvl] = LogOuput::CombinedOstreams{
      std::vector<std::ostream*>{outs.begin(), outs.end()}};
}
auto add_log_lvl(LogLevel lvl, std::ostream& out) -> void {
  get_output().combined_outputs[lvl] =
      LogOuput::CombinedOstreams{std::vector<std::ostream*>{&out}};
}

auto set_log_level(size_t verbose) -> void{
  get_output().min_level = verbose;
}


} // namespace mjt::Logger
