// Host tests for the game list built from the /c64/ directory
#include "D64List.h"
#include <string>
#include <unity.h>
#include <vector>

void setUp() {}
void tearDown() {}

void test_filters_non_d64() {
  auto l = buildD64List({"game.prg", "readme.txt", "game.d64", "x.d81"});
  TEST_ASSERT_EQUAL(1, l.size());
  TEST_ASSERT_EQUAL_STRING("game", l[0].file.c_str());
}
void test_uppercase_extension_D64_accepted() {
  auto l = buildD64List({"BOULDER.D64"});
  TEST_ASSERT_EQUAL(1, l.size());
  TEST_ASSERT_EQUAL_STRING("BOULDER", l[0].file.c_str());
}
void test_sorted_case_insensitive() {
  auto l = buildD64List({"zork.d64", "Alpha.d64", "beta.d64"});
  TEST_ASSERT_EQUAL(3, l.size());
  TEST_ASSERT_EQUAL_STRING("Alpha", l[0].file.c_str());
  TEST_ASSERT_EQUAL_STRING("beta", l[1].file.c_str());
  TEST_ASSERT_EQUAL_STRING("zork", l[2].file.c_str());
}
void test_strips_extension_for_file() {
  auto l = buildD64List({"a.b.d64"});
  TEST_ASSERT_EQUAL_STRING("a.b", l[0].file.c_str());
}
void test_display_replaces_underscores_and_truncates_to_38() {
  auto l = buildD64List({"Defender_of_the_Crown_(FCS)_S1.d64",
                         "a_very_long_name_that_does_not_fit_on_one_line_at_all.d64"});
  TEST_ASSERT_EQUAL_STRING("a very long name that does not fit on>", l[0].display.c_str());
  TEST_ASSERT_EQUAL_STRING("Defender of the Crown (FCS) S1", l[1].display.c_str());
}
void test_long_name_over_16_chars_loadable() {
  auto l = buildD64List({"B.C._II_-_Grog's_Revenge_(Hokuto_Force).d64"});
  TEST_ASSERT_EQUAL(1, l.size());
  TEST_ASSERT_TRUE(d64NameLoadable(l[0].file));
}
void test_name_with_space() {
  auto l = buildD64List({"boulder dash.d64"});
  TEST_ASSERT_EQUAL_STRING("boulder dash", l[0].file.c_str());
  TEST_ASSERT_TRUE(d64NameLoadable(l[0].file));
}
void test_name_too_long_for_command_not_loadable() {
  TEST_ASSERT_FALSE(d64NameLoadable(std::string(241, 'x')));
  TEST_ASSERT_TRUE(d64NameLoadable(std::string(240, 'x')));
  TEST_ASSERT_FALSE(d64NameLoadable(""));
}
void test_hidden_dotfiles_skipped() {
  auto l = buildD64List({"._spiel.d64", ".hidden.d64", "spiel.d64"});
  TEST_ASSERT_EQUAL(1, l.size());
  TEST_ASSERT_EQUAL_STRING("spiel", l[0].file.c_str());
}
void test_bare_extension_skipped() {
  auto l = buildD64List({".d64", "x.d64"});
  TEST_ASSERT_EQUAL(1, l.size());
}
void test_caps_at_max_entries() {
  std::vector<std::string> names;
  for (int i = 0; i < 600; i++) {
    names.push_back("g" + std::to_string(1000 + i) + ".d64");
  }
  auto l = buildD64List(names);
  TEST_ASSERT_EQUAL(512, l.size());
  TEST_ASSERT_EQUAL_STRING("g1000", l[0].file.c_str());
}
void test_empty_input() { TEST_ASSERT_EQUAL(0, buildD64List({}).size()); }

void test_unloadable_long_names_skipped() {
  auto l = buildD64List({std::string(241, 'x') + ".d64", "ok.d64"});
  TEST_ASSERT_EQUAL(1, l.size());
  TEST_ASSERT_EQUAL_STRING("ok", l[0].file.c_str());
}

void test_crt_accepted_and_marked() {
  auto l = buildD64List({"MM.crt"});
  TEST_ASSERT_EQUAL(1, l.size());
  TEST_ASSERT_TRUE(l[0].cart);
  TEST_ASSERT_EQUAL_STRING("MM", l[0].file.c_str());
  TEST_ASSERT_EQUAL_STRING("MM [crt]", l[0].display.c_str());
  TEST_ASSERT_EQUAL_STRING("MM.crt", gameFileName(l[0]).c_str());
}
void test_d64_not_marked() {
  auto l = buildD64List({"game.d64"});
  TEST_ASSERT_FALSE(l[0].cart);
  TEST_ASSERT_EQUAL_STRING("game.d64", gameFileName(l[0]).c_str());
}
void test_uppercase_CRT_accepted() {
  auto l = buildD64List({"GAME.CRT"});
  TEST_ASSERT_EQUAL(1, l.size());
  TEST_ASSERT_TRUE(l[0].cart);
}
void test_same_name_d64_and_crt_both_listed() {
  auto l = buildD64List({"Foo.crt", "Foo.d64"});
  TEST_ASSERT_EQUAL(2, l.size());
  TEST_ASSERT_FALSE(l[0].cart);
  TEST_ASSERT_TRUE(l[1].cart);
}
void test_long_crt_name_truncated_with_marker() {
  auto l = buildD64List({"Maniac_Mansion_&_Zak_McKracken_(Easyflash)_(de)_(ONS).crt"});
  TEST_ASSERT_EQUAL(38, l[0].display.size());
  TEST_ASSERT_EQUAL_STRING("Maniac Mansion & Zak McKracken > [crt]", l[0].display.c_str());
}
void test_sav_and_other_files_skipped() {
  auto l = buildD64List({"MM.sav", "MM.sav.tmp", "x.prg", "y.d81", "MM.crt"});
  TEST_ASSERT_EQUAL(1, l.size());
}
void test_t64_accepted_and_marked() {
  auto l = buildD64List({"Jumpman.T64"});
  TEST_ASSERT_EQUAL(1, l.size());
  TEST_ASSERT_TRUE(l[0].tape);
  TEST_ASSERT_FALSE(l[0].cart);
  TEST_ASSERT_EQUAL_STRING("Jumpman", l[0].file.c_str());
  TEST_ASSERT_EQUAL_STRING("Jumpman [t64]", l[0].display.c_str());
  TEST_ASSERT_EQUAL_STRING("Jumpman.t64", gameFileName(l[0]).c_str());
}
void test_same_name_order_d64_crt_t64() {
  auto l = buildD64List({"Foo.t64", "Foo.crt", "Foo.d64"});
  TEST_ASSERT_EQUAL(3, l.size());
  TEST_ASSERT_FALSE(l[0].cart || l[0].tape);
  TEST_ASSERT_TRUE(l[1].cart);
  TEST_ASSERT_TRUE(l[2].tape);
}
void test_long_t64_name_truncated_with_marker() {
  auto l = buildD64List({"a_very_long_name_that_does_not_fit_on_one_line.t64"});
  TEST_ASSERT_EQUAL(38, l[0].display.size());
  TEST_ASSERT_EQUAL_STRING("a very long name that does not > [t64]", l[0].display.c_str());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_filters_non_d64);
  RUN_TEST(test_uppercase_extension_D64_accepted);
  RUN_TEST(test_sorted_case_insensitive);
  RUN_TEST(test_strips_extension_for_file);
  RUN_TEST(test_display_replaces_underscores_and_truncates_to_38);
  RUN_TEST(test_long_name_over_16_chars_loadable);
  RUN_TEST(test_name_with_space);
  RUN_TEST(test_name_too_long_for_command_not_loadable);
  RUN_TEST(test_hidden_dotfiles_skipped);
  RUN_TEST(test_bare_extension_skipped);
  RUN_TEST(test_caps_at_max_entries);
  RUN_TEST(test_crt_accepted_and_marked);
  RUN_TEST(test_d64_not_marked);
  RUN_TEST(test_uppercase_CRT_accepted);
  RUN_TEST(test_same_name_d64_and_crt_both_listed);
  RUN_TEST(test_long_crt_name_truncated_with_marker);
  RUN_TEST(test_sav_and_other_files_skipped);
  RUN_TEST(test_empty_input);
  RUN_TEST(test_unloadable_long_names_skipped);
  RUN_TEST(test_t64_accepted_and_marked);
  RUN_TEST(test_same_name_order_d64_crt_t64);
  RUN_TEST(test_long_t64_name_truncated_with_marker);
  return UNITY_END();
}
