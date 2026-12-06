#pragma once

#include <cstdint>
#include <span>
#include <utility>

namespace mjt {
template <typename T>
static constexpr auto reverse_endian(std::span<T> data) -> void {
  std::span<uint8_t> b_span = {reinterpret_cast<uint8_t *>(data.data()),
                               data.size() * sizeof(T)};

  for (size_t i = 0; i < b_span.size(); i += sizeof(T))
    for (size_t b = 0; b < sizeof(T) / 2; b++)
      std::swap(b_span[i + b], b_span[i + sizeof(T) - b - 1]);
}

///@class RAIIWrapper
///@brief A wrapper to adapt none RAII type to RAII types
///@tparam T : The type to adapte
///@tparam Destroyer : The caller to destroy the object, the user have to check
/// if the object is still valid.
///@tparam Invalidate : The caller to invalidate the object,
/// default to [](T &){}.
template <typename T, auto Destroyer, auto Invalidate = [](T &) {}>
class RAIIWrapper {
protected:
  T value;

  //== Constructors ==//
protected:
  RAIIWrapper(const RAIIWrapper &) = default;
  auto operator=(const RAIIWrapper &) -> RAIIWrapper & = default;

public:
  constexpr RAIIWrapper(T &&v) : value(std::forward<T>(v)) {}
  constexpr auto operator=(T &&v) -> RAIIWrapper & {
    value = std::forward<T>(v);
  }

  RAIIWrapper(RAIIWrapper &&rval) noexcept
      : RAIIWrapper(std::move(rval).discard()) {}

  auto operator=(RAIIWrapper &&rval) noexcept -> RAIIWrapper & {
    if (this != &rval) {
      destroy();
      invalidate();
      *this = rval.discard();
    }
    return *this;
  }

  ~RAIIWrapper() noexcept {
    destroy();
    invalidate();
  }

private:
  auto invalidate() & noexcept -> void { return Invalidate(value); }
  auto destroy() & noexcept -> void { return Destroyer(value); }
  auto discard() && noexcept -> T {
    T result = std::forward<T>(value);
    invalidate();
    return result;
  }

public:
  auto operator->() const & -> const T & { return value; }
  auto operator->() & -> T & { return value; }
  auto operator*() const & -> const T & { return value; }
  auto operator*() & -> T & { return value; }

  operator T &() & { return value; }
  operator const T &() const & { return value; }
};
} // namespace mjt