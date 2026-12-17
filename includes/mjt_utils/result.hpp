#pragma once

#include <concepts>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

#include "log.hpp"

namespace mjt {

///@class IError
///@brief This is an interface for an error type, juste have the to_string
/// method to implement.
class IError {
public:
  [[nodiscard]] virtual auto to_string() const -> std::string = 0;
  virtual ~IError() = default;
};

template <typename E>
concept ErrorConcept = requires() { requires std::derived_from<E, IError>; };

template <ErrorConcept... Args> class VariantError : public IError {

private:
  using Inner = std::variant<Args...>;
  Inner err;

  //== Constructors ==//
public:
  template <typename T>
    requires(!std::same_as<std::remove_cvref_t<T>, VariantError>) &&
            std::constructible_from<std::variant<Args...>, T&&>
  VariantError(T&& rval) : err{std::forward<T>(rval)} {}

  //== Methods ==//
public:
  auto get_variant() const -> const auto& { return err; }
  auto get_variant() -> auto& { return err; }
  auto make_variant() && -> auto { return std::forward<Inner>(err); }

  [[nodiscard]] auto to_string() const -> std::string final {
    return std::visit(
        [](const auto& e) -> auto {
          static_assert(ErrorConcept<std::remove_cvref_t<decltype(e)>>,
                        "Should be derived from IError");
          return e.to_string();
        },
        err);
  }
};

///@class Result
///@brief Use this class to return a result with a potential error.
///@tparam T : The expected result's type.
///@tparam E : The error's type.
template <typename T, typename E> class Result {
  union {
    T val;
    E unex;
  };
  bool has_value;

  // Constructor
  struct OkTag {};
  struct ErrTag {};

  Result(OkTag, T&& v) : val(std::forward<T>(v)), has_value(true) {}
  Result(ErrTag, E&& e) : unex(std::forward<E>(e)), has_value(false) {}

  auto destroy() noexcept {
    if (has_value)
      val.~T();
    else
      unex.~E();
  }

public:
  using Err = E;
  using Ok = T;

  ///@fn ok
  ///@brief Use this method to create an expected result variant.
  ///@param [in] value : The consumed value to place in the "ok" variant.
  static auto ok(T&& value) { return Result(OkTag{}, std::forward<T>(value)); }
  ///@fn err
  ///@brief Use this method to create an unexpected result variant.
  ///@param [in] error : The consumed value to place in the "err" variant.
  static auto err(E&& error) {
    return Result(ErrTag{}, std::forward<E>(error));
  }

  Result(E&& error) noexcept
    requires(!std::same_as<T, E>)
      : unex(std::forward<E>(error)), has_value(false) {}

  Result(T&& value) noexcept
    requires(!std::same_as<T, E>)
      : val(std::forward<T>(value)), has_value(true) {}

  ~Result() { destroy(); }

  Result(const Result& o)
    requires(std::copy_constructible<T> && std::copy_constructible<E>)
      : has_value(o.has_value) {
    if (has_value)
      new (&val) T(o.val);
    else
      new (&unex) E(o.unex);
  }

  Result(Result&& o) noexcept
    requires(std::move_constructible<T> && std::move_constructible<E>)
      : has_value(o.has_value) {
    if (has_value)
      new (&val) T(std::forward<T>(o.val));
    else
      new (&unex) E(std::forward<E>(o.unex));
  }

  auto operator=(Result&& o) noexcept -> Result& {
    if (this == &o)
      return *this;
    destroy();
    has_value = o.has_value;
    if (has_value)
      new (&val) T(std::move(o.val));
    else
      new (&unex) E(std::move(o.unex));
    return *this;
  }

  // -- Observers
  [[nodiscard]] auto is_ok() const noexcept -> bool { return has_value; }
  [[nodiscard]] auto is_err() const noexcept -> bool { return !has_value; }
  explicit operator bool() const noexcept { return has_value; }

  auto operator==(const Result& other) const -> bool
    requires requires(const T& ok_a, const T& ok_b, const E& err_a,
                      const E& err_b) {
      { ok_a == ok_b } -> std::convertible_to<bool>;
      { err_a == err_b } -> std::convertible_to<bool>;
    }
  {
    if (this->has_value != other.has_value)
      return false;
    else if (has_value)
      return this->val == other.val;
    else
      return this->unex == other.unex;
  }

  // -- Value access
public:
  auto unwrap() & -> auto& {
    assert_ok();
    return val;
  }
  auto unwrap() const& -> const auto& {
    assert_ok();
    return val;
  }
  auto unwrap() && {
    assert_ok();
    return std::move(val);
  }

  auto unwrap_err() & -> auto& {
    assert_err();
    return unex;
  }
  auto unwrap_err() const& -> const auto& {
    assert_err();
    return unex;
  }

  auto value_or(T fallback) const& {
    return has_value ? val : std::move(fallback);
  }
  auto value_or(T fallback) && {
    return has_value ? std::move(val) : std::move(fallback);
  }

  template <typename F>
  auto map(F&& f) const& -> Result<std::invoke_result_t<F, const T&>, E> {
    using U = std::invoke_result_t<F, const T&>;
    if (has_value)
      return Result<U, E>::ok(f(val));
    return Result<U, E>::err(E(unex));
  }

  template <typename F>
  auto map_move(F&& f) && -> Result<std::invoke_result_t<F, T>, E> {
    using U = std::invoke_result_t<F, T>;
    if (has_value)
      return Result<U, E>::ok(f(std::forward<T>(val)));
    return Result<U, E>::err(E(std::forward<E>(unex)));
  }

  template <typename F>
  auto map_err(F&& f) const& -> Result<T, std::invoke_result_t<F, const E&>> {
    using E2 = std::invoke_result_t<F, const E&>;
    if (!has_value)
      return Result<T, E2>::err(f(unex));
    return Result<T, E2>::ok(val);
  }

  template <typename F>
  auto and_then(F&& f) const& -> std::invoke_result_t<F, const T&> {
    using R = std::invoke_result_t<F, const T&>;
    if (has_value)
      return f(val);
    return R::err(unex);
  }

  template <typename F>
  auto or_else(F&& f) const& -> std::invoke_result_t<F, const E&> {
    using R = std::invoke_result_t<F, const E&>;
    if (!has_value)
      return f(unex);
    return R(val);
  }

  template <typename S>
  auto replace_ok(S&& val) const& -> Result<S, E>
    requires std::copy_constructible<E>
  {
    using R = Result<S, E>;
    if (!has_value) {
      return R::err(unex);
    }
    return R::ok(std::move(val));
  }

  template <typename S> auto replace_ok(S&& val) && -> Result<S, E> {
    using R = Result<S, E>;
    if (!has_value) {
      return R::err(std::move(unex));
    }
    return R::ok(std::move(val));
  }

private:
  void assert_ok() const
    requires std::is_base_of_v<IError, E>
  {
    if (!has_value) {
      Logger::log_critical("Unwrap on Error  : {}", unex.to_string());
      throw std::runtime_error("unwrap() on Err");
    };
  }

  void assert_ok() const
    requires(!std::is_base_of_v<IError, E>)
  {
    if (!has_value) {
      Logger::log_critical("Unwrap on Error !");
      throw std::runtime_error("unwrap() on Err");
    };
  }

  void assert_err() const {
    if (has_value) {
      Logger::log_critical("Unwrap error on Ok !");
      throw std::runtime_error("unwrap_err() on Ok");
    }
  }
};

//== Common errors ==//

struct CouldNotOpenFile : public IError {
  std::filesystem::path path;

  CouldNotOpenFile(std::filesystem::path path_) : path(std::move(path_)) {}

  [[nodiscard]] auto to_string() const -> std::string final {
    return std::format("Could not open file at {}", path.c_str());
  }
};

static_assert(std::derived_from<CouldNotOpenFile, IError>,
              "CouldNotOpenFile should derived from IError.");

} // namespace mjt

template <typename Err>
  requires std::derived_from<Err, mjt::IError>
struct std::formatter<Err> : std::formatter<std::string> {
  auto format(const Err& err, std::format_context& ctx) const {
    return formatter<string>::format(std::format("{}", err.to_string()), ctx);
  }
};
