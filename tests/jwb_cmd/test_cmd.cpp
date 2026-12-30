#include "keyboard_report_util.hpp"
#include "keycode.h"
#include "test_common.hpp"
using testing::_; using testing::AnyNumber;
#define RC MOD_BIT(KC_RCTL)
#define LC MOD_BIT(KC_LCTL)
#define SH MOD_BIT(KC_LSFT)
#define GU MOD_BIT(KC_LGUI)
struct Hit { uint8_t mods, key; bool operator==(const Hit &o) const { return mods == o.mods && key == o.key; } };
std::ostream &operator<<(std::ostream &o, const Hit &h) { return o << "{" << int(h.mods) << "," << int(h.key) << "}"; }
class Cmd : public TestFixture {
 protected:
  std::vector<report_keyboard_t> seen;
  // Hold mods in order, tap key n times, release mods; return the distinct key-down reports.
  std::vector<Hit> run(uint8_t base, bool nav, std::vector<uint16_t> mods, uint16_t key, int taps = 1) {
    TestDriver driver; seen.clear();
    std::vector<KeymapKey> ks; uint8_t top = nav ? 2 : base, col = 0;
    for (auto m : mods) ks.push_back(KeymapKey(top, col++, 0, m));
    ks.push_back(KeymapKey(top, col, 0, key));
    set_keymap({}); for (auto &k : ks) add_key(k);
    default_layer_set(1UL << base); if (nav) layer_on(2);
    EXPECT_CALL(driver, send_keyboard_mock(_)).Times(AnyNumber()).WillRepeatedly([&](report_keyboard_t &r) { seen.push_back(r); });
    size_t n = mods.size();
    for (size_t i = 0; i < n; i++) { ks[i].press(); run_one_scan_loop(); }
    for (int t = 0; t < taps; t++) { ks[n].press(); run_one_scan_loop(); idle_for(10); ks[n].release(); run_one_scan_loop(); idle_for(10); }
    held = get_mods();
    for (size_t i = 0; i < n; i++) { ks[i].release(); run_one_scan_loop(); }
    idle_for(10);
    std::vector<Hit> out;
    for (auto &r : seen) for (int i = 0; i < KEYBOARD_REPORT_KEYS; i++) if (r.keys[i]) out.push_back({r.mods, r.keys[i]});
    EXPECT_FALSE(seen.empty()); if (!seen.empty()) { EXPECT_EQ(seen.back().mods, 0); EXPECT_EQ(seen.back().keys[0], 0); }
    layer_clear(); default_layer_set(1); testing::Mock::VerifyAndClearExpectations(&driver);
    return out;
  }
  uint8_t held = 0;
  using V = std::vector<Hit>;
};
TEST_F(Cmd, LettersAreRightCtrl) { for (uint16_t k : {KC_C, KC_V, KC_T, KC_W, KC_1, KC_ENT}) EXPECT_EQ(run(1, false, {KC_RCTL}, k), (V{{RC, (uint8_t)k}})); }
TEST_F(Cmd, RealCtrlIsLeft) { for (uint16_t k : {KC_C, KC_SPC, KC_TAB}) EXPECT_EQ(run(1, false, {KC_LCTL}, k), (V{{LC, (uint8_t)k}})); }
TEST_F(Cmd, SpaceIsLauncher) { EXPECT_EQ(run(1, false, {KC_RCTL}, KC_SPC), (V{{GU, KC_SPC}})); }
TEST_F(Cmd, TabHoldsSuper) {
  EXPECT_EQ(run(1, false, {KC_RCTL}, KC_TAB, 3), (V{{GU, KC_TAB}, {GU, KC_TAB}, {GU, KC_TAB}})); EXPECT_EQ(held, GU);
  bool started = false; size_t drops = 0;  // Super must go down once and up once
  for (auto &r : seen) { if (r.mods & GU) started = true; else if (started) drops++; }
  EXPECT_LE(drops, 1u);
}
TEST_F(Cmd, ShiftTab) { EXPECT_EQ(run(1, false, {KC_RCTL, KC_LSFT}, KC_TAB), (V{{GU | SH, KC_TAB}})); }
TEST_F(Cmd, CmdWorksAgainAfterTab) { run(1, false, {KC_RCTL}, KC_TAB); EXPECT_EQ(run(1, false, {KC_RCTL}, KC_T), (V{{RC, KC_T}})); }
TEST_F(Cmd, CapsCmdIsSuper) { EXPECT_EQ(run(1, true, {KC_LGUI}, KC_LEFT), (V{{GU, KC_LEFT}})); EXPECT_EQ(run(1, true, {KC_LGUI}, KC_HOME), (V{{GU, KC_Y}})); }
TEST_F(Cmd, CapsYStaysHome) { EXPECT_EQ(run(1, true, {KC_LSFT}, KC_HOME), (V{{SH, KC_HOME}})); }
TEST_F(Cmd, MacUntouched) {
  EXPECT_EQ(run(0, true, {KC_LGUI}, KC_HOME), (V{{GU, KC_HOME}}));
  for (uint16_t k : {KC_SPC, KC_TAB}) { EXPECT_EQ(run(0, false, {KC_RCTL}, k), (V{{RC, (uint8_t)k}})); EXPECT_EQ(run(0, false, {KC_LGUI}, k), (V{{GU, (uint8_t)k}})); }
}
