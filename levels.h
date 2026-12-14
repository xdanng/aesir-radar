// The server reports cumulative XP and a percentage rounded to 0.001.
// Measure XP for 100 percentage points inside each current level, never across
// levels.
void loadLevels() {
  for (int i = 0; i < names.n; i++) {
    auto &a = farm.row[i].ref;
    const auto &ch = farm.row[i].ch;
    if (a.level != ch.lvl || !(a.span >= 0 && a.span < 9e15) ||
        !(a.pct >= 0 && a.pct <= 100) || a.xp < 0 || a.xp > 9000000000000000LL)
      a = {ch.xp, ch.pct, 0, ch.lvl};
  }
}
bool updateLevel(int i, const Stat &ch, double fromRank) {
  auto &a = farm.row[i].ref;
  bool modified = false;
  if (a.level != ch.lvl) {

    a = {ch.xp, ch.pct, 0, ch.lvl};
    modified = true;
  }
  if (fromRank > 0 && fromRank < 9e15) {
    if (!(a.span > 0) || fromRank > a.span * 1.0001 ||
        fromRank < a.span * .9999) {
      a.span = fromRank;
      modified = true;
    }
  }
  return modified;
}
double minutesToNext(int i) {
  const auto &r = farm.row[i].run;
  const auto &v = farm.row[i].ch;
  const auto &a = farm.row[i].ref;
  if (!r.start || !v.found || r.last - r.start < 50 || v.xp <= r.xp ||
      !(v.pct >= 0 && v.pct < 100))
    return -1;
  double span = 0;
  if (a.level == v.lvl) {
    span = a.span;
    if (!span && v.xp > a.xp && v.pct > a.pct)
      span = 100. * (v.xp - a.xp) / (v.pct - a.pct);
  }
  if (!span && v.lvl == r.lvl && v.pct > r.pct)
    span = 100. * (v.xp - r.xp) / (v.pct - r.pct);
  if (!(span > 0 && span < 9e15))
    return -1;
  double remaining = (100. - v.pct) * span / 100.;
  return remaining * (r.last - r.start) / (60. * (v.xp - r.xp));
}
