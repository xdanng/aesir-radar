// Public world feed. The level field belongs to the player, not the equipment.
struct RareItem {
  I time;
  wchar_t item[96], nick[48], mob[64], map[76];
  int tier, source;
  bool dateOnly;
};
struct RarePage {
  RareItem rows[50];
  int count;
  bool valid;
};
RarePage incoming, feed;
int equipmentTier(S item) {
  size_t n = wcslen(item);
  if (n < 6)
    return 0;
  S suffix = item + n - 5;
  return !lstrcmpi(suffix, L"(80A)") ? 1 : !lstrcmpi(suffix, L"(80B)") ? 2 : 0;
}
void parseWorld(J root) {
  J entries = field(root, "entries");
  if (!cJSON_IsArray(entries) || !str(field(root, "server_now")))
    return;
  incoming.count = 0;
  J e;
  cJSON_ArrayForEach(e, entries) {
    RareItem d = {};
    if (!decodeText(field(e, "item"), d.item, 96))
      continue;
    if (!decodeText(field(e, "player"), d.nick, 48))
      d.nick[0] = 0;
    d.tier = equipmentTier(d.item);
    if (!d.tier)
      continue;
    auto tag = d.item + wcslen(d.item) - 5;
    *tag = 0;
    while (tag > d.item && tag[-1] == ' ')
      *--tag = 0;
    d.time = fromServer(str(field(e, "at")));
    if (!*d.item)
      continue;
    if (!d.time) {
      const char *day = str(field(e, "at"));
      if (!day || strlen(day) != 10)
        day = str(field(e, "day"));
      if (day && strlen(day) == 10) {
        char date[20];
        snprintf(date, sizeof date, "%.10s 00:00:00", day);
        d.time = fromServer(date);
        d.dateOnly = d.time != 0;
      }
    }
    if (!decodeText(field(e, "monster"), d.mob, 64))
      d.mob[0] = 0;
    if (!decodeText(field(e, "map"), d.map, 76))
      d.map[0] = 0;
    d.source = cJSON_IsTrue(field(e, "roulette")) ? 2
               : cJSON_IsTrue(field(e, "boss"))   ? 1
                                                  : 0;
    int j = incoming.count++;
    while (j && incoming.rows[j - 1].time < d.time) {
      incoming.rows[j] = incoming.rows[j - 1];
      --j;
    }
    incoming.rows[j] = d;
    if (incoming.count >= 50)
      break;
  }
  incoming.valid = true;
}
bool sameRare(const RareItem &a, const RareItem &b) {
  return a.time == b.time && a.tier == b.tier && a.source == b.source &&
         !wcscmp(a.nick, b.nick) && !wcscmp(a.item, b.item) &&
         !wcscmp(a.mob, b.mob) && !wcscmp(a.map, b.map);
}
SRWLOCK readingJson = SRWLOCK_INIT;
