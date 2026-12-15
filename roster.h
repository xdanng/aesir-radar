struct LegacyNames {
  Nick a[3];
};
struct LegacyFarm {
  LegacyNames who;
  Run run[3];
  I sync[3], loot[3];
  Stat ch[3];
  int deaths[3], unknown;
  I signal;
};
struct LegacyLevels {
  LegacyNames who;
  Reference ref[3];
};
struct FarmHeader {
  DWORD magic;
  int count, cursor, unknown;
  I signal;
};
constexpr DWORD rosterMagic = 0x36324641;
void pathsFarm() {
  wsprintf(farmIni, L"%s\\Farm.ini", dataRoot);
  wsprintf(farmStore, L"%s\\Farm26.dat", dataRoot);
  wsprintf(farmOut, L"%s\\Farm26.net", dataRoot);
  warn = GetPrivateProfileInt(L"Farm", L"Alertas", 1, farmIni) != 0;
  // Old profiles with monitoring disabled stay paused until explicitly enabled.
  int saved = GetPrivateProfileInt(L"Farm", L"AvisosMorte", -1, farmIni);
  if (saved >= 0 && saved <= allNotices) {
    warn = true;
    deathNotices = saved;
  } else
    deathNotices = warn ? allNotices : 0;
  hd = GetPrivateProfileInt(L"Farm", L"Voz", 0, farmIni) != 0;
}
bool validStat(Stat &s) {
  if (s.count < 0 || s.count > FD || !(s.pct >= 0 && s.pct <= 100) ||
      s.xp < 0 || s.xp > 9000000000000000LL)
    return false;
  return true;
}
bool blockIO(FILE *f, void *ptr, size_t bytes, bool save) {
  return !bytes ||
         (save ? fwrite(ptr, 1, bytes, f) : fread(ptr, 1, bytes, f)) == bytes;
}
bool statIO(FILE *f, Stat &s, bool save) {
  if (!blockIO(f, &s, offsetof(Stat, list), save) || !validStat(s) ||
      !blockIO(f, s.list, sizeof(Drop) * s.count, save))
    return false;
  if (!save)
    for (int i = 0; i < s.count; i++) {
      auto &d = s.list[i];
      d.item[63] = d.map[55] = d.mob[47] = 0;
    }
  return true;
}
template <class Func> bool atomicFarm(S path, Func write) {
  wchar_t tmp[MAX_PATH + 48];
  wsprintf(tmp, L"%s.tmp", path);
  FILE *f = _wfopen(tmp, L"wb");
  if (!f)
    return false;
  bool ok = write(f);
  ok = fclose(f) == 0 && ok;
  if (ok &&
      MoveFileEx(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
    return true;
  DeleteFile(tmp);
  return false;
}
bool saveRoster(Names &list, Progress &data) {
  if ((size_t)list.n > 536870912u / sizeof(Player)) return false;
  return atomicFarm(farmStore, [&](FILE *f) {
    FarmHeader h{rosterMagic, list.n, data.cursor, data.unknown, data.signal};
    if (!blockIO(f, &h, sizeof h, true) ||
        !blockIO(f, list.a, list.n * sizeof(Nick), true))
      return false;
    for (int i = 0; i < list.n; i++) {
      auto &r = data.row[i];
      if (!blockIO(f, &r, offsetof(Player, ch), true) || !statIO(f, r.ch, true))
        return false;
    }
    return true;
  });
}
bool saveFarm() { return saveRoster(names, farm); }
bool rosterBroken;
bool readRoster(FILE *f, bool onlyNames) {
  FarmHeader h = {};
  if (!blockIO(f, &h, sizeof h, false) || h.magic != rosterMagic ||
      h.count < 0 || (size_t)h.count > 536870912u / sizeof(Player) ||
      h.cursor < 0 || h.cursor >= max(1, h.count))
    return false;
  auto pos = _ftelli64(f);
  if (_fseeki64(f, 0, SEEK_END))
    return false;
  auto length = _ftelli64(f);
  if (_fseeki64(f, pos, SEEK_SET) ||
      length - pos < (I)h.count * (I)(sizeof(Nick) + offsetof(Player, ch) +
                                      offsetof(Stat, list)))
    return false;
  if (!names.alloc(h.count) ||
      !blockIO(f, names.a, h.count * sizeof(Nick), false))
    return false;
  for (int i = 0; i < h.count; i++)
    if (names.a[i][31] || !isNick(names.a[i]))
      return false;
  farm.cursor = h.cursor;
  farm.unknown = h.unknown;
  farm.signal = h.signal;
  if (onlyNames)
    return true;
  auto rows = (Player *)calloc(max(1, h.count), sizeof(Player));
  if (!rows)
    return false;
  free(farm.row);
  farm.row = rows;
  for (int i = 0; i < h.count; i++) {
    auto &r = rows[i];
    if (!blockIO(f, &r, offsetof(Player, ch), false) || !statIO(f, r.ch, false))
      return false;
  }
  return fgetc(f) == EOF;
}
void farmConfig(bool worker = false) {
  pathsFarm();
  selected = 0;
  FILE *f = _wfopen(farmStore, L"rb");
  if (f) {
    bool ok = readRoster(f, worker);
    fclose(f);
    if (ok)
      return;
    rosterBroken = true;
  } else if (GetFileAttributes(farmStore) != INVALID_FILE_ATTRIBUTES)
    rosterBroken = true;
  if (rosterBroken) {
    names.n = 0;
    return;
  }
  LegacyNames old = {};
  for (int i = 0; i < 3; i++) {
    wchar_t k[16];
    wsprintf(k, L"Nick%d", i + 1);
    GetPrivateProfileString(L"Farm", k, L"", old.a[i], 32, farmIni);
    if (!isNick(old.a[i]))
      old.a[i][0] = 0;
  }
  if (!names.alloc(3))
    return;
  names.n = 0;
  wchar_t path[MAX_PATH + 32];
  wsprintf(path, L"%s\\Farm.dat", dataRoot);
  auto data = (LegacyFarm *)calloc(1, sizeof(LegacyFarm));
  bool found = data && farmRead(path, data, sizeof *data);
  LegacyLevels refs = {};
  wsprintf(path, L"%s\\Farm.levels", dataRoot);
  bool spans = farmRead(path, &refs, sizeof refs);
  auto rows = (Player *)calloc(3, sizeof(Player));
  if (!rows) {
    free(data);
    return;
  }
  free(farm.row);
  farm.row = rows;
  for (int i = 0; i < 3; i++)
    if (*old.a[i] && names.find(old.a[i]) < 0) {
      auto &r = rows[names.n];
      wcscpy(names.a[names.n++], old.a[i]);
      if (found && !data->who.a[i][31] && !lstrcmpi(data->who.a[i], old.a[i]) &&
          validStat(data->ch[i])) {
        r.run = data->run[i];
        r.sync = data->sync[i];
        r.loot = data->loot[i];
        r.ch = data->ch[i];
        r.deaths = data->deaths[i];
        for (int j = 0; j < r.ch.count; j++) {
          auto &d = r.ch.list[j];
          d.item[63] = d.map[55] = d.mob[47] = 0;
        }
        if (spans && !refs.who.a[i][31] && !lstrcmpi(refs.who.a[i], old.a[i]))
          r.ref = refs.ref[i];
      }
    }
  if (found) {
    farm.signal = data->signal;
    farm.unknown = data->unknown;
  }
  free(data);
  if (!worker && names.n)
    saveFarm();
}
void releaseResponse(Response &r) {
  free(r.who.index);
  free(r.who.a);
  free(r.ch);
  free(r.levelSpan);
  r = {};
}
bool prepareResponse(Response &r, bool full) {
  releaseResponse(r);
  if (!r.who.copy(names))
    return false;
  r.who.buildIndex();
  if (!full)
    return true;
  r.ch = (Stat *)calloc(names.n, sizeof(Stat));
  r.levelSpan = (double *)calloc(names.n, sizeof(double));
  return r.ch && r.levelSpan;
}
struct Packet {
  int count, retry, cursor;
  I stamp;
};
bool writeResponse(Response &r) {
  return atomicFarm(farmOut, [&](FILE *f) {
    Packet h{names.n, r.retry, r.cursor, r.stamp};
    if (!blockIO(f, &h, sizeof h, true) ||
        !blockIO(f, names.a, names.n * sizeof(Nick), true) ||
        !blockIO(f, r.levelSpan, names.n * sizeof(double), true))
      return false;
    for (int i = 0; i < names.n; i++)
      if (!statIO(f, r.ch[i], true))
        return false;
    return true;
  });
}
bool readResponse() {
  FILE *f = _wfopen(farmOut, L"rb");
  if (!f)
    return false;
  Packet h = {};
  bool ok = blockIO(f, &h, sizeof h, false) && h.count == names.n &&
            h.cursor >= 0 && h.cursor < h.count &&
            prepareResponse(answer, true) &&
            blockIO(f, answer.who.a, names.n * sizeof(Nick), false) &&
            names.same(answer.who) &&
            blockIO(f, answer.levelSpan, names.n * sizeof(double), false);
  for (int i = 0; ok && i < names.n; i++)
    ok = statIO(f, answer.ch[i], false);
  ok = ok && fgetc(f) == EOF;
  fclose(f);
  if (!ok) {
    releaseResponse(answer);
    return false;
  }
  answer.full = 1;
  answer.stamp = h.stamp;
  answer.cursor = h.cursor;
  answer.retry = h.retry;
  return true;
}
