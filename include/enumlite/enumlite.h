#pragma once

#include "enumlite_backend_std.h"

#include <array>
#include <bit>
#include <cstddef>
#include <type_traits>
#include <utility>

#ifndef ENUMLITE_DEFAULT_BACKEND
#define ENUMLITE_DEFAULT_BACKEND ::enumlite::std_backend
#endif

#ifndef ENUMLITE_CONSTEXPR
#define ENUMLITE_CONSTEXPR
#endif

namespace enumlite
{

// ============================================================================
// String helpers
// ============================================================================

template <typename Backend>
typename Backend::string_type normalize(const typename Backend::string_type& input)
{
  using size_type = typename Backend::size_type;

  typename Backend::string_type result;

  const size_type size = Backend::size(input);

  size_type first = 0;
  size_type last  = size;

  // Trim leading spaces/tabs.
  while (first < last) {
    const auto c = Backend::at(input, first);

    if (c != ' ' && c != '\t') {
      break;
    }

    ++first;
  }

  // Trim trailing spaces/tabs.
  while (last > first) {
    const auto c = Backend::at(input, last - 1);

    if (c != ' ' && c != '\t') {
      break;
    }

    --last;
  }

  // Ignore leading underscore.
  if (first < last && Backend::at(input, first) == '_') {
    ++first;
  }

  // Ignore trailing underscore.
  if (last > first && Backend::at(input, last - 1) == '_') {
    --last;
  }

  for (size_type i = first; i < last; ++i) {
    auto c = Backend::at(input, i);

    // '-' and '_' are equivalent.
    if (c == '-') {
      c = '_';
    }

    c = Backend::to_lower(c);

    Backend::append(result, c);
  }

  return result;
}

template <typename Backend>
bool string_equal(const typename Backend::string_type& lhs, const typename Backend::string_type& rhs)
{
  if (Backend::size(lhs) != Backend::size(rhs)) {
    return false;
  }

  const auto size = Backend::size(lhs);

  for (typename Backend::size_type i = 0; i < size; ++i) {
    if (Backend::at(lhs, i) != Backend::at(rhs, i)) {
      return false;
    }
  }

  return true;
}

template <typename Backend>
bool enum_string_equal(const typename Backend::string_type& lhs, const typename Backend::string_type& rhs)
{
  const auto lhs_normalized = normalize<Backend>(lhs);
  const auto rhs_normalized = normalize<Backend>(rhs);

  return string_equal<Backend>(lhs_normalized, rhs_normalized);
}

template <typename Backend>
bool ENUMLITE_CONSTEXPR enum_string_equal_literal(const typename Backend::string_type& value, const char* literal)
{
  return enum_string_equal<Backend>(value, Backend::from_literal(literal));
}

// ============================================================================
// Static string list
// ============================================================================

template <typename Backend, std::size_t Capacity>
class static_string_list
{
public:
  using string_type = typename Backend::string_type;
  using size_type   = typename Backend::size_type;

  void push_back(string_type value)
  {
    if (size_ < Capacity) {
      values_[size_++] = std::move(value);
    }
  }

  [[nodiscard]]
  size_type size() const noexcept
  {
    return size_;
  }

  [[nodiscard]]
  bool empty() const noexcept
  {
    return size_ == 0;
  }

  const string_type& operator[](size_type index) const noexcept
  {
    return values_[index];
  }

  string_type& operator[](size_type index) noexcept
  {
    return values_[index];
  }

  auto begin() const noexcept
  {
    return values_.begin();
  }

  auto end() const noexcept
  {
    return values_.begin() + size_;
  }

  auto begin() noexcept
  {
    return values_.begin();
  }

  auto end() noexcept
  {
    return values_.begin() + size_;
  }

private:
  std::array<string_type, Capacity> values_{};
  size_type                         size_ = 0;
};

} // namespace enumlite

// ============================================================================
// Preprocessor utilities
// ============================================================================

#define ENUMLITE_PP_CAT_IMPL(a, b) a##b
#define ENUMLITE_PP_CAT(a, b)      ENUMLITE_PP_CAT_IMPL(a, b)

// ============================================================================
// Recursive macro expansion
//
// C++20 __VA_OPT__ is used to detect the end of the argument list.
//
// The recursive expansion supports large lists without the previous
// artificial limit of 16 arguments.
// ============================================================================

#define ENUMLITE_PP_EMPTY()

#define ENUMLITE_PP_DEFER(id) id ENUMLITE_PP_EMPTY()

#define ENUMLITE_PP_OBSTRUCT(...) __VA_ARGS__ ENUMLITE_PP_DEFER(ENUMLITE_PP_EMPTY)()

// ----------------------------------------------------------------------------
// Expansion depth
//
// Enough expansion depth for several hundred pairs.
// ----------------------------------------------------------------------------

#define ENUMLITE_PP_EVAL0(...) __VA_ARGS__

#define ENUMLITE_PP_EVAL1(...) ENUMLITE_PP_EVAL0(ENUMLITE_PP_EVAL0(ENUMLITE_PP_EVAL0(__VA_ARGS__)))

#define ENUMLITE_PP_EVAL2(...) ENUMLITE_PP_EVAL1(ENUMLITE_PP_EVAL1(ENUMLITE_PP_EVAL1(__VA_ARGS__)))

#define ENUMLITE_PP_EVAL3(...) ENUMLITE_PP_EVAL2(ENUMLITE_PP_EVAL2(ENUMLITE_PP_EVAL2(__VA_ARGS__)))

#define ENUMLITE_PP_EVAL4(...) ENUMLITE_PP_EVAL3(ENUMLITE_PP_EVAL3(ENUMLITE_PP_EVAL3(__VA_ARGS__)))

#define ENUMLITE_PP_EVAL5(...) ENUMLITE_PP_EVAL4(ENUMLITE_PP_EVAL4(ENUMLITE_PP_EVAL4(__VA_ARGS__)))

#define ENUMLITE_PP_EVAL6(...) ENUMLITE_PP_EVAL5(ENUMLITE_PP_EVAL5(ENUMLITE_PP_EVAL5(__VA_ARGS__)))

#define ENUMLITE_PP_EVAL(...) ENUMLITE_PP_EVAL6(__VA_ARGS__)

// ============================================================================
// Count pairs
//
// Input:
//
//   A, 1, B, 2, C, 3
//
// Expands to:
//
//   1 + 1 + 1
//
// Therefore it can be used directly as a constant expression:
//
//   static_string_list<Backend, 1 + 1 + 1>
//
// No fixed argument-count macro is required.
// ============================================================================

#define ENUMLITE_PP_PAIR_COUNT(...) ENUMLITE_PP_EVAL(ENUMLITE_PP_PAIR_COUNT_I(__VA_ARGS__))

#define ENUMLITE_PP_PAIR_COUNT_I(a, b, ...)                                                                            \
  1 __VA_OPT__(+ENUMLITE_PP_OBSTRUCT(ENUMLITE_PP_PAIR_COUNT_INDIRECT)()(__VA_ARGS__))

#define ENUMLITE_PP_PAIR_COUNT_INDIRECT() ENUMLITE_PP_PAIR_COUNT_I

#define ENUMLITE_MAX_ENUM_ELEMENTS 255

#define ENUMLITE_CHECK_ENUM_SIZE(...)                                                                                  \
  static_assert(                                                                                                       \
      ENUMLITE_PP_PAIR_COUNT(__VA_ARGS__) <= ENUMLITE_MAX_ENUM_ELEMENTS,                                               \
      "enumlite: too many enum elements (maximum is 255)"                                                              \
  )

// ============================================================================
// Apply macro to pairs
// ============================================================================

#define ENUMLITE_PP_FOR_EACH_PAIR(M, ...) ENUMLITE_PP_EVAL(ENUMLITE_PP_FOR_EACH_PAIR_I(M, __VA_ARGS__))

#define ENUMLITE_PP_FOR_EACH_PAIR_I(M, a, b, ...)                                                                      \
  M(a, b)                                                                                                              \
  __VA_OPT__(ENUMLITE_PP_OBSTRUCT(ENUMLITE_PP_FOR_EACH_PAIR_INDIRECT)()(M, __VA_ARGS__))

#define ENUMLITE_PP_FOR_EACH_PAIR_INDIRECT() ENUMLITE_PP_FOR_EACH_PAIR_I

// ============================================================================
// Apply macro to pairs + one context
// ============================================================================

#define ENUMLITE_PP_FOR_EACH_PAIR_CTX(M, C, ...) ENUMLITE_PP_EVAL(ENUMLITE_PP_FOR_EACH_PAIR_CTX_I(M, C, __VA_ARGS__))

#define ENUMLITE_PP_FOR_EACH_PAIR_CTX_I(M, C, a, b, ...)                                                               \
  M(C, a, b)                                                                                                           \
  __VA_OPT__(ENUMLITE_PP_OBSTRUCT(ENUMLITE_PP_FOR_EACH_PAIR_CTX_INDIRECT)()(M, C, __VA_ARGS__))

#define ENUMLITE_PP_FOR_EACH_PAIR_CTX_INDIRECT() ENUMLITE_PP_FOR_EACH_PAIR_CTX_I

// ============================================================================
// Apply macro to pairs + two contexts
// ============================================================================

#define ENUMLITE_PP_FOR_EACH_PAIR_CTX2(M, C1, C2, ...)                                                                 \
  ENUMLITE_PP_EVAL(ENUMLITE_PP_FOR_EACH_PAIR_CTX2_I(M, C1, C2, __VA_ARGS__))

#define ENUMLITE_PP_FOR_EACH_PAIR_CTX2_I(M, C1, C2, a, b, ...)                                                         \
  M(C1, C2, a, b)                                                                                                      \
  __VA_OPT__(ENUMLITE_PP_OBSTRUCT(ENUMLITE_PP_FOR_EACH_PAIR_CTX2_INDIRECT)()(M, C1, C2, __VA_ARGS__))

#define ENUMLITE_PP_FOR_EACH_PAIR_CTX2_INDIRECT() ENUMLITE_PP_FOR_EACH_PAIR_CTX2_I


// ============================================================================
// Enum helpers
// ============================================================================

#define ENUMLITE_DETAIL_ENUM_DECL(name, value) name = value,

#define ENUMLITE_DETAIL_ENUM_NAME(Backend, name, value) Backend::from_literal(#name),

#define ENUMLITE_DETAIL_ENUM_VALUE(Type, name, value) Value::name,

#define ENUMLITE_DETAIL_ENUM_VALUE_STRING(Backend, name, value) ", " #name
#define ENUMLITE_DETAIL_ENUM_VALUE_CONSTEXPR(Type, name, value) static constexpr Value name = Value::name;

#define ENUMLITE_DETAIL_ENUM_TO_STRING(Backend, Type, name, value_)                                                    \
  if (value == Value::name) {                                                                                          \
    return Backend::from_literal(#name);                                                                               \
  }

#define ENUMLITE_DETAIL_ENUM_FROM_STRING(Backend, Type, name, value_)                                                  \
  if (enumlite::enum_string_equal_literal<Backend>(str, #name)) {                                                      \
    return Value::name;                                                                                                \
  }


// ============================================================================
// DEFINE_ENUM
// ============================================================================

#define DEFINE_ENUM(Type, Underlying, ...) DEFINE_ENUM_EX(Type, ENUMLITE_DEFAULT_BACKEND, Underlying, __VA_ARGS__)

#define DEFINE_ENUM_EX(Type, Backend, Underlying, ...)                                                                 \
                                                                                                                       \
  ENUMLITE_CHECK_ENUM_SIZE(__VA_ARGS__);                                                                               \
                                                                                                                       \
  enum class Type##Value : Underlying{NONE = 0, ENUMLITE_PP_FOR_EACH_PAIR(ENUMLITE_DETAIL_ENUM_DECL, __VA_ARGS__)};    \
                                                                                                                       \
  struct Type final {                                                                                                  \
    Type() = delete;                                                                                                   \
                                                                                                                       \
    using Value = Type##Value;                                                                                         \
                                                                                                                       \
    static constexpr Value NONE = Value::NONE;                                                                         \
    ENUMLITE_PP_FOR_EACH_PAIR_CTX(ENUMLITE_DETAIL_ENUM_VALUE_CONSTEXPR, Value, __VA_ARGS__)                            \
                                                                                                                       \
    inline static std::array<Backend::string_type, ENUMLITE_PP_PAIR_COUNT(__VA_ARGS__) + 1> names = std::array{        \
        Backend::from_literal("NONE"), ENUMLITE_PP_FOR_EACH_PAIR_CTX(ENUMLITE_DETAIL_ENUM_NAME, Backend, __VA_ARGS__)  \
    };                                                                                                                 \
                                                                                                                       \
    inline static ENUMLITE_CONSTEXPR std::array<Value, ENUMLITE_PP_PAIR_COUNT(__VA_ARGS__) + 1> members =              \
        std::array{Value::NONE, ENUMLITE_PP_FOR_EACH_PAIR_CTX(ENUMLITE_DETAIL_ENUM_VALUE, Value, __VA_ARGS__)};        \
                                                                                                                       \
    inline static Backend::string_type values = Backend::from_literal(                                                 \
        "NONE" ENUMLITE_PP_FOR_EACH_PAIR_CTX(ENUMLITE_DETAIL_ENUM_VALUE_STRING, Backend, __VA_ARGS__)                  \
    );                                                                                                                 \
                                                                                                                       \
    template <typename F>                                                                                              \
    static void for_each(F&& f)                                                                                        \
    {                                                                                                                  \
      for (auto value : members) f(value);                                                                             \
    };                                                                                                                 \
                                                                                                                       \
    static ENUMLITE_CONSTEXPR Backend::string_type to_str(Value value)                                                 \
    {                                                                                                                  \
      if (value == Type::NONE) {                                                                                       \
        return Backend::from_literal("NONE");                                                                          \
      }                                                                                                                \
                                                                                                                       \
      ENUMLITE_PP_FOR_EACH_PAIR_CTX2(ENUMLITE_DETAIL_ENUM_TO_STRING, Backend, Value, __VA_ARGS__)                      \
                                                                                                                       \
      return {};                                                                                                       \
    }                                                                                                                  \
                                                                                                                       \
    static ENUMLITE_CONSTEXPR Value from_str(const Backend::string_type& str)                                          \
    {                                                                                                                  \
      if (enumlite::enum_string_equal_literal<Backend>(str, "NONE")) {                                                 \
        return Value::NONE;                                                                                            \
      }                                                                                                                \
                                                                                                                       \
      ENUMLITE_PP_FOR_EACH_PAIR_CTX2(ENUMLITE_DETAIL_ENUM_FROM_STRING, Backend, Value, __VA_ARGS__)                    \
                                                                                                                       \
      return Value::NONE;                                                                                              \
    }                                                                                                                  \
                                                                                                                       \
    static ENUMLITE_CONSTEXPR bool is_valid(Value value) noexcept                                                      \
    {                                                                                                                  \
      if (value == Value::NONE) return false;                                                                          \
                                                                                                                       \
      for (const auto v : members) {                                                                                   \
        if (v == value) {                                                                                              \
          return true;                                                                                                 \
        }                                                                                                              \
      }                                                                                                                \
                                                                                                                       \
      return false;                                                                                                    \
    }                                                                                                                  \
  };

// ============================================================================
// Flag helpers
// ============================================================================

#define ENUMLITE_DETAIL_FLAG_DECL(name, value) name = value,

#define ENUMLITE_DETAIL_FLAG_OR_VALUE(Underlying, name, value) | static_cast<Underlying>(value)

#define ENUMLITE_DETAIL_FLAG_VALUE_STRING(Backend, name, value) "|" #name


#define ENUMLITE_DETAIL_FLAG_TO_STRING(Backend, Type, name, value_)                                                    \
  do {                                                                                                                 \
    if (has_flag(value, Type::name)) {                                                                                 \
      if (!Backend::empty(result)) {                                                                                   \
        Backend::append(result, Backend::from_literal("|"));                                                           \
      }                                                                                                                \
                                                                                                                       \
      Backend::append(result, Backend::from_literal(#name));                                                           \
    }                                                                                                                  \
  } while (false);

#define ENUMLITE_DETAIL_FLAG_TO_VEC_STR(Backend, Type, name, value_)                                                   \
  do {                                                                                                                 \
    if (has_flag(value, Type::name)) {                                                                                 \
      result.push_back(Backend::from_literal(#name));                                                                  \
    }                                                                                                                  \
  } while (false);

#define ENUMLITE_DETAIL_FLAG_FROM_STRING(Backend, Type, name, value_)                                                  \
  if (enumlite::enum_string_equal_literal<Backend>(token, #name)) {                                                    \
    using U = std::underlying_type_t<Type>;                                                                            \
    result  = static_cast<Type>(static_cast<U>(result) | static_cast<U>(Type::name));                                  \
  }

// ============================================================================
// DEFINE_FLAGS
// ============================================================================

#define DEFINE_FLAGS(Type, Underlying, ...) DEFINE_FLAGS_EX(Type, ENUMLITE_DEFAULT_BACKEND, Underlying, __VA_ARGS__)

#define DEFINE_FLAGS_EX(Type, Backend, Underlying, ...)                                                                \
                                                                                                                       \
  ENUMLITE_CHECK_ENUM_SIZE(__VA_ARGS__);                                                                               \
                                                                                                                       \
  enum class Type##Value : Underlying{                                                                                 \
      NONE = 0, ENUMLITE_PP_FOR_EACH_PAIR(ENUMLITE_DETAIL_FLAG_DECL, __VA_ARGS__) ALL = static_cast<Underlying>(0)     \
                    ENUMLITE_PP_FOR_EACH_PAIR_CTX(ENUMLITE_DETAIL_FLAG_OR_VALUE, Underlying, __VA_ARGS__)              \
  };                                                                                                                   \
                                                                                                                       \
  struct Type final {                                                                                                  \
    Type() = delete;                                                                                                   \
                                                                                                                       \
    using Value = Type##Value;                                                                                         \
                                                                                                                       \
    static constexpr Value NONE = Value::NONE;                                                                         \
    ENUMLITE_PP_FOR_EACH_PAIR_CTX(ENUMLITE_DETAIL_ENUM_VALUE_CONSTEXPR, Value, __VA_ARGS__)                            \
    static constexpr Value ALL = Value::ALL;                                                                           \
                                                                                                                       \
    inline static std::array<Backend::string_type, ENUMLITE_PP_PAIR_COUNT(__VA_ARGS__) + 1> names = std::array{        \
        Backend::from_literal("NONE"), ENUMLITE_PP_FOR_EACH_PAIR_CTX(ENUMLITE_DETAIL_ENUM_NAME, Backend, __VA_ARGS__)  \
    };                                                                                                                 \
                                                                                                                       \
    inline static ENUMLITE_CONSTEXPR std::array<Value, ENUMLITE_PP_PAIR_COUNT(__VA_ARGS__) + 1> members =              \
        std::array{Value::NONE, ENUMLITE_PP_FOR_EACH_PAIR_CTX(ENUMLITE_DETAIL_ENUM_VALUE, Value, __VA_ARGS__)};        \
                                                                                                                       \
    inline static Backend::string_type values = Backend::from_literal(                                                 \
        "NONE" ENUMLITE_PP_FOR_EACH_PAIR_CTX(ENUMLITE_DETAIL_FLAG_VALUE_STRING, Backend, __VA_ARGS__) "|ALL"           \
    );                                                                                                                 \
                                                                                                                       \
    template <typename F>                                                                                              \
    static void for_each(F&& f)                                                                                        \
    {                                                                                                                  \
      for (auto value : members) f(value);                                                                             \
    };                                                                                                                 \
                                                                                                                       \
    static ENUMLITE_CONSTEXPR bool has_flag(Value value, Value flag) noexcept                                          \
    {                                                                                                                  \
      using U = std::underlying_type_t<Value>;                                                                         \
                                                                                                                       \
      return (static_cast<U>(value) & static_cast<U>(flag)) == static_cast<U>(flag);                                   \
    }                                                                                                                  \
                                                                                                                       \
    static ENUMLITE_CONSTEXPR Backend::string_type to_str(Value value)                                                 \
    {                                                                                                                  \
      if (value == Value::NONE) {                                                                                      \
        return Backend::from_literal("NONE");                                                                          \
      }                                                                                                                \
                                                                                                                       \
      Backend::string_type result;                                                                                     \
                                                                                                                       \
      ENUMLITE_PP_FOR_EACH_PAIR_CTX2(ENUMLITE_DETAIL_FLAG_TO_STRING, Backend, Value, __VA_ARGS__)                      \
                                                                                                                       \
      return result;                                                                                                   \
    }                                                                                                                  \
                                                                                                                       \
    static ENUMLITE_CONSTEXPR enumlite::static_string_list<Backend, ENUMLITE_PP_PAIR_COUNT(__VA_ARGS__)>               \
                              to_vec_str(Value value)                                                                  \
    {                                                                                                                  \
      enumlite::static_string_list<Backend, ENUMLITE_PP_PAIR_COUNT(__VA_ARGS__)> result;                               \
                                                                                                                       \
      ENUMLITE_PP_FOR_EACH_PAIR_CTX2(ENUMLITE_DETAIL_FLAG_TO_VEC_STR, Backend, Value, __VA_ARGS__)                     \
                                                                                                                       \
      return result;                                                                                                   \
    }                                                                                                                  \
                                                                                                                       \
    static ENUMLITE_CONSTEXPR Value from_str(const Backend::string_type& str)                                          \
    {                                                                                                                  \
      if (enumlite::enum_string_equal_literal<Backend>(str, "NONE")) {                                                 \
        return Value::NONE;                                                                                            \
      }                                                                                                                \
      if (enumlite::enum_string_equal_literal<Backend>(str, "ALL")) {                                                  \
        return Value::ALL;                                                                                             \
      }                                                                                                                \
                                                                                                                       \
      Value result = Value::NONE;                                                                                      \
                                                                                                                       \
      typename Backend::size_type token_start = 0;                                                                     \
      const auto                  length      = Backend::size(str);                                                    \
                                                                                                                       \
      for (typename Backend::size_type i = 0; i <= length; ++i) {                                                      \
        if (i != length && Backend::at(str, i) != '|') {                                                               \
          continue;                                                                                                    \
        }                                                                                                              \
                                                                                                                       \
        auto token = Backend::substr(str, token_start, i - token_start);                                               \
                                                                                                                       \
        ENUMLITE_PP_FOR_EACH_PAIR_CTX2(ENUMLITE_DETAIL_FLAG_FROM_STRING, Backend, Value, __VA_ARGS__)                  \
                                                                                                                       \
        token_start = i + 1;                                                                                           \
      }                                                                                                                \
                                                                                                                       \
      return result;                                                                                                   \
    }                                                                                                                  \
                                                                                                                       \
    static ENUMLITE_CONSTEXPR bool is_valid(Value value) noexcept                                                      \
    {                                                                                                                  \
      using U = std::underlying_type_t<Value>;                                                                         \
                                                                                                                       \
      const U raw = static_cast<U>(value);                                                                             \
      const U all = static_cast<U>(Value::ALL);                                                                        \
                                                                                                                       \
      return (raw | all) == all;                                                                                       \
    }                                                                                                                  \
  };                                                                                                                   \
                                                                                                                       \
  inline ENUMLITE_CONSTEXPR Type::Value operator|(Type::Value lhs, Type::Value rhs) noexcept                           \
  {                                                                                                                    \
    using U = std::underlying_type_t<Type::Value>;                                                                     \
                                                                                                                       \
    const U bits = static_cast<U>(static_cast<U>(lhs) | static_cast<U>(rhs));                                          \
    return std::bit_cast<Type::Value>(bits);                                                                           \
  }                                                                                                                    \
                                                                                                                       \
  inline ENUMLITE_CONSTEXPR Type::Value operator&(Type::Value lhs, Type::Value rhs) noexcept                           \
  {                                                                                                                    \
    using U = std::underlying_type_t<Type::Value>;                                                                     \
                                                                                                                       \
    const U bits = static_cast<U>(static_cast<U>(lhs) & static_cast<U>(rhs));                                          \
    return std::bit_cast<Type::Value>(bits);                                                                           \
  }                                                                                                                    \
                                                                                                                       \
  inline ENUMLITE_CONSTEXPR Type::Value operator^(Type::Value lhs, Type::Value rhs) noexcept                           \
  {                                                                                                                    \
    using U = std::underlying_type_t<Type::Value>;                                                                     \
                                                                                                                       \
    const U bits = static_cast<U>(static_cast<U>(lhs) ^ static_cast<U>(rhs));                                          \
    return std::bit_cast<Type::Value>(bits);                                                                           \
  }                                                                                                                    \
                                                                                                                       \
  inline ENUMLITE_CONSTEXPR Type::Value operator~(Type::Value value) noexcept                                          \
  {                                                                                                                    \
    using U = std::underlying_type_t<Type::Value>;                                                                     \
                                                                                                                       \
    const U bits = static_cast<U>(~static_cast<U>(value));                                                             \
    return std::bit_cast<Type::Value>(bits);                                                                           \
  }                                                                                                                    \
                                                                                                                       \
  inline ENUMLITE_CONSTEXPR Type::Value& operator|=(Type::Value& lhs, Type::Value rhs) noexcept                        \
  {                                                                                                                    \
    lhs = lhs | rhs;                                                                                                   \
    return lhs;                                                                                                        \
  }                                                                                                                    \
                                                                                                                       \
  inline ENUMLITE_CONSTEXPR Type::Value& operator&=(Type::Value& lhs, Type::Value rhs) noexcept                        \
  {                                                                                                                    \
    lhs = lhs & rhs;                                                                                                   \
    return lhs;                                                                                                        \
  }                                                                                                                    \
                                                                                                                       \
  inline ENUMLITE_CONSTEXPR Type::Value& operator^=(Type::Value& lhs, Type::Value rhs) noexcept                        \
  {                                                                                                                    \
    lhs = lhs ^ rhs;                                                                                                   \
    return lhs;                                                                                                        \
  }
