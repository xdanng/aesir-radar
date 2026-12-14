int syncDay;
void beginSync(Daily &d, int day) {
  syncDay = day;
  d.mask = 0;
  d.full = true;
  for (auto &v : d.site) {
    v.change = 0;
    v.confirmed = false;
  }
}
void absent(Daily &d, int i) {
  auto &v = d.site[i];
  v.confirmed = true;
  if (v.misses < 2 && v.lastDay != syncDay) {
    v.misses = v.misses == 1 && v.lastDay == syncDay - 1 ? 2 : 1;
    if (v.misses == 2)
      v.change = 2;
  }
  v.lastDay = syncDay;
}
void accept(Daily &d, int i, Event &e) {
  auto &v = d.site[i];
  v.confirmed = true;
  if (v.misses == 2)
    v.change = 3;
  else if (!v.change && !sameHours(d.entries[i], e))
    v.change = 4;
  v.misses = 0;
  v.lastDay = syncDay;
  copyHours(d.entries[i], e);
  if (i < 9)
    d.mask |= 1 << i;
}
bool decodeText(J obj, wchar_t *out, int cap) {
  const char *t = str(obj);
  if (!t || !*t ||
      !MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, t, -1, out, cap))
    return false;
  for (S p = out; *p; p++)
    if (*p < 32)
      return false;
  return true;
}
void parseBoss(Daily &d, J obj) {
  J list = field(obj, "bosses");
  if (!cJSON_IsArray(list) || !list->child)
    return;
  bool seen[64] = {}, safe = true;
  int positives = 0;
  J b;
  cJSON_ArrayForEach(b, list) {
    Event e = {};
    e.days = 127;
    e.on = 1;
    e.lead = 5;
    J times = field(b, "times");
    if (!decodeText(field(b, "name"), e.name, 48) || !cJSON_IsArray(times)) {
      safe = false;
      continue;
    }
    int i = 0;
    while (i < d.count && (!boss(i) || lstrcmpi(e.name, d.entries[i].name)))
      i++;
    if (i < d.count && seen[i]) {
      safe = false;
      continue;
    }
    if (!times->child) {
      if (i == d.count)
        continue;
      if (i < d.count && cJSON_IsArray(field(b, "off_times")) &&
          field(b, "off_times")->child)
        continue;
      safe = false;
      continue;
    }
    bool ok = true;
    J t;
    cJSON_ArrayForEach(t, times) if (!addTime(e, str(t))) {
      ok = false;
      break;
    }
    if (!ok) {
      safe = false;
      continue;
    }
    if (i == d.count) {
      if (i >= 64) {
        safe = false;
        continue;
      }
      d.entries[i] = e;
      d.count++;
      d.site[i].change = 1;
    }
    seen[i] = true;
    positives++;
    accept(d, i, e);
    wchar_t tmp[144] = {};
    auto &v = d.site[i];
    if (decodeText(field(b, "map"), tmp, 72))
      wcscpy(v.map, tmp);
    if (i >= BEGIN_BOSS) {
      J art = field(b, "art");
      if (decodeText(field(art, "small"), tmp, 144) ||
          decodeText(field(art, "src"), tmp, 144)) {
        if (wcsncmp(tmp, L"/media/bosses/", 14) == 0 && !wcsstr(tmp, L"..") &&
            wcsspn(tmp, L"/abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
                        L"0123456789-_.") == wcslen(tmp))
          wcscpy(v.image, tmp);
      }
    }
  }
  if (safe && positives) {
    for (int i = 0; i < d.count; i++)
      if (boss(i) && !seen[i])
        absent(d, i);
  } else
    d.full = false;
}
void finishSync(Daily &d) {
  for (int i = 0; i < d.count; i++)
    if (tracked(i) && !d.site[i].confirmed) {
      d.full = false;
      if (d.site[i].misses == 1)
        d.site[i].misses = 0;
    }
}
