#include "../Zeal/stat_caps.h"
#include <cassert>
#include <iostream>
using namespace Zeal::StatCaps;
int main() {
  for (int t = 5; t <= 11; ++t) {
    assert(cap(t, 1, 0, 0) == 255);
    assert(cap(t, 60, 5, 5) == 255);
    assert(cap(t, 65, 0, 0) == 280);
    assert(cap(t, 65, 5, 0) == 305);
    assert(cap(t, 65, 5, 5) == ((t == 9 || t == 10) ? 355 : 305));
    assert(cap(t, 63, 2, 3) == ((t == 9 || t == 10) ? 310 : 280));
  }
  assert(cap(4, 65, 5, 5) == 0);
  assert(cap(12, 65, 5, 5) == 0);
  assert(cap(10, 66, 5, 5) == 0);
  assert(cap(10, 65, -1, 99) == 330);
  assert(at_cap("355", 355));
  assert(at_cap(" 355\t", 355));
  assert(at_cap("400", 355));
  assert(!at_cap("354", 355));
  assert(!at_cap("355%", 355));
  assert(!at_cap("?", 355));
  assert(!at_cap("", 355));
  assert(!at_cap("99999999999999999999", 355));
  assert(!at_cap("355", 0));
  int rgb = 0;
  assert(parse_rgb("255", "215", "0", rgb) && rgb == 0xffd700);
  assert(argb(rgb) == 0xffffd700UL);
  assert(parse_rgb("0", "0", "0", rgb) && argb(rgb) == 0xff000000UL);
  assert(parse_rgb("255", "255", "255", rgb) && argb(rgb) == 0xffffffffUL);
  assert(!parse_rgb("256", "0", "0", rgb));
  assert(!parse_rgb("-1", "0", "0", rgb));
  assert(!parse_rgb("1x", "0", "0", rgb));
  assert(!parse_rgb("", "0", "0", rgb));
  assert(parse_hex("54BAFF", rgb) && rgb == kDefaultRgb);
  assert(parse_hex("#ffD700", rgb) && rgb == 0xffd700);
  assert(parse_hex("0x00ff00", rgb) && rgb == 0x00ff00);
  assert(!parse_hex("12345", rgb));
  assert(!parse_hex("1234567", rgb));
  assert(!parse_hex("GG0000", rgb));
  assert(!parse_hex("-12345", rgb));
  assert(argb(-1) == 0xff54baffUL);
  assert(argb(0x1000000) == 0xff54baffUL);
  std::cout << "Stat cap logic: all assertions passed\n";
}
