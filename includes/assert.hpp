#pragma once

#include <optional>
#include <stdexcept>
#include <utility>

#include "log.hpp"
#include "result.hpp"

namespace mjt {
template <typename... Args>
static inline auto mjtassert(bool v, std::format_string<Args...> fmt,
                             Args&&... args) -> void {
  if (v)
    return;

  Logger::log_critical("Assertion failed : {}",
                       std::format(fmt, std::forward<Args>(args)...));

  throw std::runtime_error("Assertion failled !");
}

template <typename T, typename... Args>
static inline auto assert_value(std::optional<T>&& opt_val,
                                std::format_string<Args...> fmt, Args&&... args)
    -> T {
  mjtassert(opt_val.has_value(), fmt, std::forward<Args>(args)...);
  return std::forward<T>(opt_val.value());
}
template <typename T>
static inline auto assert_value(std::optional<T>&& opt_val) -> T {
  return assert_value(std::forward<std::optional<T>>(opt_val),
                      "Expected value, got std::nullopt");
}

template <typename T, typename E, typename... Args>
static inline auto assert_ok(Result<T, E>&& res_val,
                             std::format_string<Args...> fmt, Args&&... args)
    -> T {
  mjtassert(res_val.is_ok(), fmt, std::forward<Args>(args)...);
  return std::forward<T>(res_val.unwrap());
}

template <typename T, typename E, typename... Args>
  requires std::is_base_of_v<IError, E>
static inline auto assert_ok(Result<T, E>&& res_val) -> T {
  return assert_ok(std::forward<Result<T, E>>(res_val),
                   "Expected value, got Err : {}.",
                   res_val ? "No Err" : res_val.unwrap_err().to_string());
}

template <typename T, typename E, typename... Args>
static inline auto assert_ok(Result<T, E>&& res_val) -> T {
  return assert_ok(std::forward<Result<T, E>>(res_val),
                   "Expected value, got Err of type {}.", typeid(E).name());
}

} // namespace mjt