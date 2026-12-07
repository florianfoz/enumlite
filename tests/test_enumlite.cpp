#include "test_assert.hpp"

#include <enumlite/enumlite.h>
#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

// ============================================================================
// Test enums
// ============================================================================$


DEFINE_ENUM(Color, int, RED, 1, GREEN, 2, BLUE, 3)

DEFINE_ENUM(Status, unsigned char, IDLE, 0x01, RUNNING, 0x02, STOPPED, 0x04)

// ============================================================================
// Test flags
// ============================================================================

DEFINE_FLAGS(Permissions, unsigned, READ, 1U, WRITE, 2U, EXECUTE, 4U)

DEFINE_FLAGS(Features, unsigned char, A, 0x01, B, 0x02, C, 0x04)

// ============================================================================
// Helpers
// ============================================================================


static void test_enum_basic()
{
  static_assert(std::is_enum_v<Color::Value>);
  static_assert(std::is_same_v<std::underlying_type_t<Color::Value>, int>);

  ASSERT_EQ(Color::NONE, static_cast<ColorValue>(0));
  ASSERT_EQ(Color::RED, static_cast<Color::Value>(1));
  ASSERT_EQ(Color::GREEN, static_cast<Color::Value>(2));
  ASSERT_EQ(Color::BLUE, static_cast<Color::Value>(3));
}

static void test_enum_metadata()
{
  ASSERT_EQ(Color::names.size(), 4);
  ASSERT_EQ(Color::names[0], "NONE");
  ASSERT_EQ(Color::names[1], "RED");
  ASSERT_EQ(Color::names[2], "GREEN");
  ASSERT_EQ(Color::names[3], "BLUE");

  ASSERT_EQ(Color::members.size(), 4);
  ASSERT_EQ(Color::members[0], Color::NONE);
  ASSERT_EQ(Color::members[1], Color::RED);
  ASSERT_EQ(Color::members[2], Color::GREEN);
  ASSERT_EQ(Color::members[3], Color::BLUE);

  ASSERT_EQ(Color::values, "NONE, RED, GREEN, BLUE");
}

static void test_enum_to_string()
{
  ASSERT_EQ(Color::to_str(Color::NONE), "NONE");
  ASSERT_EQ(Color::to_str(Color::RED), "RED");
  ASSERT_EQ(Color::to_str(Color::GREEN), "GREEN");
  ASSERT_EQ(Color::to_str(Color::BLUE), "BLUE");

  // Unknown enum value.
  ASSERT_EQ(Color::to_str(std::bit_cast<Color::Value>(42)).empty(), true);
}

static void test_enum_from_string()
{
  ASSERT_EQ(Color::from_str("NONE"), Color::NONE);
  ASSERT_EQ(Color::from_str("RED"), Color::RED);
  ASSERT_EQ(Color::from_str("GREEN"), Color::GREEN);
  ASSERT_EQ(Color::from_str("BLUE"), Color::BLUE);

  // Case insensitive.
  ASSERT_EQ(Color::from_str("red"), Color::RED);
  ASSERT_EQ(Color::from_str("GrEeN"), Color::GREEN);

  // '-' and '_' are equivalent.
  ASSERT_EQ(Color::from_str("red"), Color::RED);
  ASSERT_EQ(Color::from_str("_RED"), Color::RED);
  ASSERT_EQ(Color::from_str("RED_"), Color::RED);
  ASSERT_EQ(Color::from_str(" _RED_ "), Color::RED);

  // Spaces and tabs.
  ASSERT_EQ(Color::from_str(" \t BLUE \t "), Color::BLUE);

  // Unknown value.
  ASSERT_EQ(Color::from_str("UNKNOWN"), Color::NONE);
}

static void test_enum_validation()
{
  ASSERT_EQ(Color::is_valid(Color::NONE), false);
  ASSERT_EQ(Color::is_valid(Color::RED), true);
  ASSERT_EQ(Color::is_valid(Color::GREEN), true);
  ASSERT_EQ(Color::is_valid(Color::BLUE), true);

  ASSERT_EQ(Color::is_valid(std::bit_cast<Color::Value>(42)), false);
  ASSERT_EQ(Color::is_valid(std::bit_cast<Color::Value>(255)), false);

  ColorValue v = Color::NONE;
  switch (v) {
  case Color::NONE:
  case Color::RED:
  case Color::GREEN:
  case Color::BLUE:  break;
  }
}

// ============================================================================
// Flags
// ============================================================================

static void test_flags_underlying()
{
  static_assert(std::is_enum_v<Permissions::Value>);
  static_assert(std::is_same_v<std::underlying_type_t<Permissions::Value>, unsigned>);

  static_assert(std::is_enum_v<Features::Value>);
  static_assert(std::is_same_v<std::underlying_type_t<Features::Value>, unsigned char>);
}

static void test_flags_members()
{
  constexpr auto all = static_cast<unsigned>(Permissions::ALL);

  constexpr auto expected = static_cast<unsigned>(Permissions::READ) | static_cast<unsigned>(Permissions::WRITE)
                            | static_cast<unsigned>(Permissions::EXECUTE);

  static_assert(all == expected);
  static_assert(all == 7U);

  ASSERT_EQ(static_cast<unsigned>(Permissions::ALL), 7U);

  constexpr auto features_members = static_cast<unsigned char>(Features::ALL);

  static_assert(features_members == 0x07);

  ASSERT_EQ(static_cast<unsigned char>(Features::ALL), 0x07);

  ASSERT_EQ(Features::values, "NONE|A|B|C|ALL");
}

static void test_flags_operators()
{
  const auto read_write = Permissions::READ | Permissions::WRITE;

  ASSERT_EQ(static_cast<unsigned>(read_write), 3U);

  const auto write_execute = Permissions::WRITE | Permissions::EXECUTE;

  ASSERT_EQ(static_cast<unsigned>(write_execute), 6U);

  const auto intersection = read_write & Permissions::WRITE;

  ASSERT_EQ(intersection, Permissions::WRITE);

  const auto xor_value = read_write ^ Permissions::WRITE;

  ASSERT_EQ(xor_value, Permissions::READ);

  const auto inverted = ~Permissions::NONE;

  ASSERT_EQ(static_cast<unsigned>(inverted), ~static_cast<unsigned>(Permissions::NONE));
}

static void test_flags_assignment_operators()
{
  auto value = Permissions::NONE;

  value |= Permissions::READ;
  ASSERT_EQ(value, Permissions::READ);

  value |= Permissions::WRITE;
  ASSERT_EQ(value, (Permissions::READ | Permissions::WRITE));

  value &= Permissions::WRITE;
  ASSERT_EQ(value, Permissions::WRITE);

  value ^= Permissions::WRITE;
  ASSERT_EQ(value, Permissions::NONE);

  value ^= Permissions::EXECUTE;
  ASSERT_EQ(value, Permissions::EXECUTE);
}

static void test_flags_has_flag()
{
  const auto value = Permissions::READ | Permissions::WRITE;

  ASSERT_EQ(Permissions::has_flag(value, Permissions::READ), true);
  ASSERT_EQ(Permissions::has_flag(value, Permissions::WRITE), true);
  ASSERT_EQ(Permissions::has_flag(value, Permissions::EXECUTE), false);

  ASSERT_EQ(Permissions::has_flag(Permissions::ALL, Permissions::READ), true);
  ASSERT_EQ(Permissions::has_flag(Permissions::ALL, Permissions::WRITE), true);
  ASSERT_EQ(Permissions::has_flag(Permissions::ALL, Permissions::EXECUTE), true);
  ASSERT_EQ(Permissions::has_flag(Permissions::NONE, Permissions::NONE), true);
}

static void test_flags_to_string()
{
  ASSERT_EQ(Permissions::to_str(Permissions::NONE), "NONE");

  ASSERT_EQ(Permissions::to_str(Permissions::READ), "READ");

  ASSERT_EQ(Permissions::to_str(Permissions::READ | Permissions::WRITE), "READ|WRITE");

  ASSERT_EQ(Permissions::to_str(Permissions::READ | Permissions::WRITE | Permissions::EXECUTE), "READ|WRITE|EXECUTE");

  ASSERT_EQ(Permissions::to_str(Permissions::ALL), "READ|WRITE|EXECUTE");
}

static void test_flags_to_vec_string()
{
  {
    const auto result = Permissions::to_vec_str(Permissions::NONE);

    ASSERT_EQ(result.size(), 0);
    ASSERT_EQ(result.empty(), true);
  }

  {
    const auto result = Permissions::to_vec_str(Permissions::READ);

    ASSERT_EQ(result.size(), 1);
    ASSERT_EQ(result[0], "READ");
  }

  {
    const auto result = Permissions::to_vec_str(Permissions::READ | Permissions::WRITE);

    ASSERT_EQ(result.size(), 2);
    ASSERT_EQ(result[0], "READ");
    ASSERT_EQ(result[1], "WRITE");
  }

  {
    const auto result = Permissions::to_vec_str(Permissions::ALL);

    ASSERT_EQ(result.size(), 3);
    ASSERT_EQ(result[0], "READ");
    ASSERT_EQ(result[1], "WRITE");
    ASSERT_EQ(result[2], "EXECUTE");
  }
}

static void test_flags_from_string()
{
  ASSERT_EQ(Permissions::from_str("NONE"), Permissions::NONE);

  ASSERT_EQ(Permissions::from_str("READ"), Permissions::READ);

  ASSERT_EQ(Permissions::from_str("READ|WRITE"), (Permissions::READ | Permissions::WRITE));

  ASSERT_EQ(Permissions::from_str("READ|WRITE|EXECUTE"), Permissions::ALL);
  ASSERT_EQ(Permissions::from_str("ALL"), Permissions::ALL);

  // Case insensitive.
  ASSERT_EQ(Permissions::from_str("read|WRITE"), (Permissions::READ | Permissions::WRITE));

  // Leading/trailing spaces.
  ASSERT_EQ(Permissions::from_str(" READ | WRITE "), (Permissions::READ | Permissions::WRITE));

  // Leading/trailing underscores.
  ASSERT_EQ(Permissions::from_str("_READ_|_WRITE_"), (Permissions::READ | Permissions::WRITE));

  // '-' and '_' are equivalent.
  ASSERT_EQ(Permissions::from_str("READ|WRITE"), (Permissions::READ | Permissions::WRITE));

  // Unknown token is ignored by the current API.
  ASSERT_EQ(Permissions::from_str("UNKNOWN"), Permissions::NONE);

  ASSERT_EQ(Permissions::from_str("READ|UNKNOWN"), Permissions::READ);
}

static void test_flags_validation()
{
  ASSERT_EQ(Permissions::is_valid(Permissions::NONE), true);
  ASSERT_EQ(Permissions::is_valid(Permissions::READ), true);
  ASSERT_EQ(Permissions::is_valid(Permissions::WRITE), true);
  ASSERT_EQ(Permissions::is_valid(Permissions::EXECUTE), true);
  ASSERT_EQ(Permissions::is_valid(Permissions::READ | Permissions::WRITE), true);
  ASSERT_EQ(Permissions::is_valid(Permissions::ALL), true);

  // A value containing a bit outside ALL is invalid.
  ASSERT_EQ(Permissions::is_valid(std::bit_cast<Permissions::Value>(8U)), false);

  ASSERT_EQ(Permissions::is_valid(std::bit_cast<Permissions::Value>(0x80U)), false);
}

// ============================================================================
// Smaller underlying type
// ============================================================================

static void test_small_underlying_flags()
{
  ASSERT_EQ(static_cast<unsigned char>(Features::ALL), static_cast<unsigned char>(0x07));

  const auto value = Features::A | Features::C;

  ASSERT_EQ(static_cast<unsigned char>(value), 0x05);

  ASSERT_EQ(Features::has_flag(value, Features::A), true);
  ASSERT_EQ(Features::has_flag(value, Features::B), false);
  ASSERT_EQ(Features::has_flag(value, Features::C), true);

  ASSERT_EQ(Features::to_str(value), "A|C");

  ASSERT_EQ(Features::from_str("A|C"), value);

  ASSERT_EQ(Features::is_valid(value), true);
}

static void test_enum_foreach_loop()
{
  std::vector<Features::Value> vec;
  vec.reserve(Features::members.size());

  Features::for_each([&](auto elem) { vec.emplace_back(elem); });

  ASSERT_EQ(vec.size(), Features::members.size());

  for (size_t i = 0; i < Features::members.size(); i++) {
    auto canon   = Features::members[i];
    auto current = vec[i];
    ASSERT_EQ(current, canon);
  }
}


static void test_flags_foreach_loop()
{
  std::vector<Permissions::Value> vec;
  vec.reserve(Permissions::members.size());

  Permissions::for_each([&](auto elem) { vec.emplace_back(elem); });

  ASSERT_EQ(vec.size(), Permissions::members.size());

  for (size_t i = 0; i < Permissions::members.size(); i++) {
    auto canon   = Permissions::members[i];
    auto current = vec[i];
    ASSERT_EQ(current, canon);
  }
}

// ============================================================================
// Main
// ============================================================================

int main()
{
  test_enum_basic();
  test_enum_metadata();
  test_enum_to_string();
  test_enum_from_string();
  test_enum_validation();

  test_flags_underlying();
  test_flags_members();
  test_flags_operators();
  test_flags_assignment_operators();
  test_flags_has_flag();
  test_flags_to_string();
  test_flags_to_vec_string();
  test_flags_from_string();
  test_flags_validation();

  test_small_underlying_flags();

  test_enum_foreach_loop();
  test_flags_foreach_loop();

  return 0;
}


// ============================================================================
// Test big enum
// ============================================================================

DEFINE_ENUM(
    BigEnum, int, //
    ITEM_0, 0, ITEM_1, 1, ITEM_2, 2, ITEM_3, 3, ITEM_4, 4, ITEM_5, 5, ITEM_6, 6, ITEM_7, 7, ITEM_8, 8, ITEM_9, 9,
    ITEM_10, 10, ITEM_11, 11, ITEM_12, 12, ITEM_13, 13, ITEM_14, 14, ITEM_15, 15, ITEM_16, 16, ITEM_17, 17, ITEM_18, 18,
    ITEM_19, 19, ITEM_20, 20, ITEM_21, 21, ITEM_22, 22, ITEM_23, 23, ITEM_24, 24, ITEM_25, 25, ITEM_26, 26, ITEM_27, 27,
    ITEM_28, 28, ITEM_29, 29, ITEM_30, 30, ITEM_31, 31, ITEM_32, 32, ITEM_33, 33, ITEM_34, 34, ITEM_35, 35, ITEM_36, 36,
    ITEM_37, 37, ITEM_38, 38, ITEM_39, 39, ITEM_40, 40, ITEM_41, 41, ITEM_42, 42, ITEM_43, 43, ITEM_44, 44, ITEM_45, 45,
    ITEM_46, 46, ITEM_47, 47, ITEM_48, 48, ITEM_49, 49, ITEM_50, 50, ITEM_51, 51, ITEM_52, 52, ITEM_53, 53, ITEM_54, 54,
    ITEM_55, 55, ITEM_56, 56, ITEM_57, 57, ITEM_58, 58, ITEM_59, 59, ITEM_60, 60, ITEM_61, 61, ITEM_62, 62, ITEM_63, 63,
    ITEM_64, 64, ITEM_65, 65, ITEM_66, 66, ITEM_67, 67, ITEM_68, 68, ITEM_69, 69, ITEM_70, 70, ITEM_71, 71, ITEM_72, 72,
    ITEM_73, 73, ITEM_74, 74, ITEM_75, 75, ITEM_76, 76, ITEM_77, 77, ITEM_78, 78, ITEM_79, 79, ITEM_80, 80, ITEM_81, 81,
    ITEM_82, 82, ITEM_83, 83, ITEM_84, 84, ITEM_85, 85, ITEM_86, 86, ITEM_87, 87, ITEM_88, 88, ITEM_89, 89, ITEM_90, 90,
    ITEM_91, 91, ITEM_92, 92, ITEM_93, 93, ITEM_94, 94, ITEM_95, 95, ITEM_96, 96, ITEM_97, 97, ITEM_98, 98, ITEM_99, 99,
    ITEM_100, 100, ITEM_101, 101, ITEM_102, 102, ITEM_103, 103, ITEM_104, 104, ITEM_105, 105, ITEM_106, 106, ITEM_107,
    107, ITEM_108, 108, ITEM_109, 109, ITEM_110, 110, ITEM_111, 111, ITEM_112, 112, ITEM_113, 113, ITEM_114, 114,
    ITEM_115, 115, ITEM_116, 116, ITEM_117, 117, ITEM_118, 118, ITEM_119, 119, ITEM_120, 120, ITEM_121, 121, ITEM_122,
    122, ITEM_123, 123, ITEM_124, 124, ITEM_125, 125, ITEM_126, 126, ITEM_127, 127, ITEM_128, 128, ITEM_129, 129,
    ITEM_130, 130, ITEM_131, 131, ITEM_132, 132, ITEM_133, 133, ITEM_134, 134, ITEM_135, 135, ITEM_136, 136, ITEM_137,
    137, ITEM_138, 138, ITEM_139, 139, ITEM_140, 140, ITEM_141, 141, ITEM_142, 142, ITEM_143, 143, ITEM_144, 144,
    ITEM_145, 145, ITEM_146, 146, ITEM_147, 147, ITEM_148, 148, ITEM_149, 149, ITEM_150, 150, ITEM_151, 151, ITEM_152,
    152, ITEM_153, 153, ITEM_154, 154, ITEM_155, 155, ITEM_156, 156, ITEM_157, 157, ITEM_158, 158, ITEM_159, 159,
    ITEM_160, 160, ITEM_161, 161, ITEM_162, 162, ITEM_163, 163, ITEM_164, 164, ITEM_165, 165, ITEM_166, 166, ITEM_167,
    167, ITEM_168, 168, ITEM_169, 169, ITEM_170, 170, ITEM_171, 171, ITEM_172, 172, ITEM_173, 173, ITEM_174, 174,
    ITEM_175, 175, ITEM_176, 176, ITEM_177, 177, ITEM_178, 178, ITEM_179, 179, ITEM_180, 180, ITEM_181, 181, ITEM_182,
    182, ITEM_183, 183, ITEM_184, 184, ITEM_185, 185, ITEM_186, 186, ITEM_187, 187, ITEM_188, 188, ITEM_189, 189,
    ITEM_190, 190, ITEM_191, 191, ITEM_192, 192, ITEM_193, 193, ITEM_194, 194, ITEM_195, 195, ITEM_196, 196, ITEM_197,
    197, ITEM_198, 198, ITEM_199, 199, ITEM_200, 200, ITEM_201, 201, ITEM_202, 202, ITEM_203, 203, ITEM_204, 204,
    ITEM_205, 205, ITEM_206, 206, ITEM_207, 207, ITEM_208, 208, ITEM_209, 209, ITEM_210, 210, ITEM_211, 211, ITEM_212,
    212, ITEM_213, 213, ITEM_214, 214, ITEM_215, 215, ITEM_216, 216, ITEM_217, 217, ITEM_218, 218, ITEM_219, 219,
    ITEM_220, 220, ITEM_221, 221, ITEM_222, 222, ITEM_223, 223, ITEM_224, 224, ITEM_225, 225, ITEM_226, 226, ITEM_227,
    227, ITEM_228, 228, ITEM_229, 229, ITEM_230, 230, ITEM_231, 231, ITEM_232, 232, ITEM_233, 233, ITEM_234, 234,
    ITEM_235, 235, ITEM_236, 236, ITEM_237, 237, ITEM_238, 238, ITEM_239, 239, ITEM_240, 240, ITEM_241, 241, ITEM_242,
    242, ITEM_243, 243, ITEM_244, 244, ITEM_245, 245, ITEM_246, 246, ITEM_247, 247, ITEM_248, 248, ITEM_249, 249,
    ITEM_250, 250, ITEM_251, 251, ITEM_252, 252, ITEM_253, 253, ITEM_254, 254
)