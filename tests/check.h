// A very small test runner for tests/, so the tests need nothing but a C++ compiler.
//   TEST(name) { CHECK(x); CHECK_EQ(a, b); CHECK_NEAR(a, b, tolerance); }
// main() runs every TEST in the file and returns 1 if any check failed.
#pragma once

#include <cmath>
#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

namespace check {

struct Test {
  const char *name;
  void (*fn)();
};

inline std::vector<Test> &tests() {
  static std::vector<Test> all;
  return all;
}

inline int &failures() {
  static int n = 0;
  return n;
}

inline const char *&current() {
  static const char *name = "";
  return name;
}

struct Register {
  Register(const char *name, void (*fn)()) { tests().push_back({name, fn}); }
};

template<typename T> std::string show(const T &v) {
  std::ostringstream s;
  s << v;
  return s.str();
}
inline std::string show(const char *v) { return v ? std::string("\"") + v + "\"" : "null"; }
inline std::string show(bool v) { return v ? "true" : "false"; }

inline void fail(const char *file, int line, const std::string &what) {
  failures()++;
  std::printf("  FAIL %s (%s:%d): %s\n", current(), file, line, what.c_str());
}

inline bool same(const char *a, const char *b) { return std::string(a) == std::string(b); }
template<typename A, typename B> bool same(const A &a, const B &b) { return a == b; }

inline int run_all() {
  int failed_tests = 0;
  for (const auto &t : tests()) {
    current() = t.name;
    const int before = failures();
    t.fn();
    const bool ok = failures() == before;
    if (!ok) failed_tests++;
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", t.name);
  }
  std::printf("\n%zu tests, %d failed\n", tests().size(), failed_tests);
  return failed_tests == 0 ? 0 : 1;
}

}  // namespace check

#define TEST(name) \
  static void name(); \
  static check::Register register_##name(#name, name); \
  static void name()

#define CHECK(cond) \
  do { \
    if (!(cond)) check::fail(__FILE__, __LINE__, "expected " #cond); \
  } while (0)

#define CHECK_EQ(actual, expected) \
  do { \
    const auto a_ = (actual); \
    const auto e_ = (expected); \
    if (!check::same(a_, e_)) \
      check::fail(__FILE__, __LINE__, \
                  #actual " is " + check::show(a_) + ", expected " + check::show(e_)); \
  } while (0)

#define CHECK_NEAR(actual, expected, tolerance) \
  do { \
    const double a_ = (actual); \
    const double e_ = (expected); \
    if (!(std::fabs(a_ - e_) <= (tolerance))) \
      check::fail(__FILE__, __LINE__, \
                  #actual " is " + check::show(a_) + ", expected " + check::show(e_) + " +- " + \
                      check::show(tolerance)); \
  } while (0)

int main() { return check::run_all(); }
