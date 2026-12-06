#include <cmath>
#include <cstdlib>

#include "mjt_utils/assert.hpp"
#include "mjt_utils/log.hpp"
#include "mjt_utils/result.hpp"

struct SafeSqrtError : public mjt::IError {
  float wrong_val;
  SafeSqrtError(float v) : wrong_val(v) {}
  auto to_string() const -> std::string override {
    return std::format("Tried to get the sqrt val of {}.", wrong_val);
  }

  auto operator==(const SafeSqrtError& other) const -> bool {
    return wrong_val == other.wrong_val;
  }
};

auto safe_sqrt(float v) -> mjt::Result<float, SafeSqrtError> {
  if (v < 0.f)
    return SafeSqrtError{v};
  else
    return std::sqrtf(v);
}

auto main(int argc, char* argv[]) -> int {
  float test_val = 1.f;

  if (argc > 1) {
    test_val = std::atof(argv[1]);

    mjt::Logger::log_info("Testing with value : {}", test_val);
  }

  if (test_val >= 0) {
    mjt::assert_ok(safe_sqrt(test_val), "Should be OK");

    auto res = safe_sqrt(test_val);
    auto res_val = std::sqrtf(test_val);

    mjt::mjtassert(res.unwrap() == res_val, "Should be equal");
    mjt::mjtassert(res.or_else([&](auto err) { return res_val + 1.f; }) == res,
                   "Should not replace an OK value.");
    mjt::mjtassert(res.value_or(res_val + 1.f) == res.unwrap(),
                   "Should not replace an OK value.");
    mjt::mjtassert(res.is_ok(), "Should be true");
    mjt::mjtassert(bool(res), "Should be true");
    mjt::mjtassert(!res.is_err(), "Should be false");
    mjt::mjtassert(res.map([&](auto v) { return v + 1; }).unwrap() ==
                       res.unwrap() + 1.f,
                   "Should add 1 to the OK val");

  } else {
    // TODO
  }
}