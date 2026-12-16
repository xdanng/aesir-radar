#include <tlhelp32.h>
constexpr int FD = 192, FV = 50;
#include "names.h"
struct Drop {
  I at;
  wchar_t item[64], map[56], mob[48];
  int kind;
};
struct Stat {
  I xp;
  double pct;
  int lvl, found, count, total, ok;
  Drop list[FD];
};
struct Kill {
  I at, id;
  int who;
  wchar_t killer[48], map[56];
};
struct Response {
  Names who;
  I stamp;
  int pvp, n, full, retry;
  Kill kills[FV];
  Stat *ch;
  double *levelSpan;
  int cursor;
} answer;
struct Run {
  I start, xp, last, changed;
  double pct;
  int lvl;
};
struct Reference {
  I xp;
  double pct, span;
  int level;
};

struct Player {
  Run run;
  I sync, loot;
  int deaths;
  Reference ref;
  Stat ch;
};
struct Progress {
  Player *row;
  int cursor, unknown;
  I signal;
} farm;
wchar_t farmIni[MAX_PATH + 32], farmOut[MAX_PATH + 32],
    farmStore[MAX_PATH + 32];
// Keep collection independent of the two notification preferences.
bool warn = true, hd = false;
constexpr int pvpNotice = 1, logNotice = 2, allNotices = pvpNotice | logNotice;
int deathNotices = allNotices;
I pvpMutedThrough = 0;
int selected = 0, view = 0, offset = 0;
I bootAt, lastPvp, nextFull, nextPoll;
HANDLE job;
bool onlineFarm = false;
bool isNick(S a) {
  return *a && wcslen(a) <= 30 &&
         wcsspn(a, L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ012345"
                   L"6789_-") == wcslen(a);
}
bool anyNick() { return names.n > 0; }
int identify(J value, const Names &names) {
  wchar_t a[32];
  if (decodeText(value, a, 32))
    return names.find(a);
  return -1;
}
I fromServer(const char *t) {
  if (!t || strlen(t) != 19)
    return 0;
  SYSTEMTIME s = {};
  int y, m, d, h, u, v;
  if (sscanf(t, "%4d-%2d-%2d %2d:%2d:%2d", &y, &m, &d, &h, &u, &v) != 6 ||
      y < 2020 || y > 2100)
    return 0;
  s.wYear = y;
  s.wMonth = m;
  s.wDay = d;
  s.wHour = h;
  s.wMinute = u;
  s.wSecond = v;
  FILETIME ft;
  if (!SystemTimeToFileTime(&s, &ft))
    return 0;
  return (((I)ft.dwHighDateTime << 32) + ft.dwLowDateTime) / 10000000 -
         11644473600LL;
}
// Reuse the downloaded ranking in the short-lived stats worker. Each fit
// uses the tracked player as the origin to avoid subtracting large squares.
void fitLevels(J root, Response &out) {
  struct Fit {
    double cross, xx, spread;
    int n;
  };
  auto fit = (Fit *)calloc(out.who.n, sizeof(Fit));
  if (!fit)
    return;
  J row;
  cJSON_ArrayForEach(row, root) {
    auto lv = field(row, "level");
    if (!cJSON_IsNumber(lv))
      continue;
    for (int i = 0; i < out.who.n; i++) {
      const auto &p = out.ch[i];
      if (!p.found || lv->valueint != p.lvl)
        continue;
      auto x = field(row, "exp_pct"), y = field(row, "exp");
      if (!cJSON_IsNumber(x) || !cJSON_IsNumber(y) ||
          !(x->valuedouble >= 0 && x->valuedouble <= 100 &&
            y->valuedouble >= 0 && y->valuedouble < 9e15))
        continue;
      double dx = x->valuedouble - p.pct, dy = y->valuedouble - p.xp;
      auto &f = fit[i];
      if (dx * dy <= 0)
        continue;
      f.cross += dx * dy;
      f.xx += dx * dx;
      f.n++;
      f.spread = max(f.spread, dx * dx);
    }
  }
  for (int i = 0; i < out.who.n; i++) {
    const auto &f = fit[i];
    out.levelSpan[i] = 0;
    if (f.n && f.spread >= 0.01)
      out.levelSpan[i] = 100. * f.cross / f.xx;
  }
  free(fit);
}
void farmParse(int type, J obj, Response &answer = ::answer) {
  J r;
  if (type == -2) {
    J list = field(obj, "entries");
    if (!cJSON_IsArray(list) || !str(field(obj, "server_now")))
      return;
    answer.pvp = 1;
    cJSON_ArrayForEach(r, list) {
      int i = identify(field(field(r, "victim"), "name"), answer.who);
      if (i < 0 || answer.n >= FV)
        continue;
      auto &k = answer.kills[answer.n];
      k.who = i;
      k.at = fromServer(str(field(r, "at")));
      J id = field(r, "id");
      if (!k.at || !cJSON_IsNumber(id) || id->valuedouble <= 0 ||
          id->valuedouble > 9e15)
        continue;
      k.id = (I)id->valuedouble;
      decodeText(field(field(r, "killer"), "name"), k.killer, 48);
      decodeText(field(r, "map_name"), k.map, 56);
      answer.n++;
    }
  } else if (type == -1) {
    if (!cJSON_IsArray(obj))
      return;
    cJSON_ArrayForEach(r, obj) {
      int i = identify(field(r, "name"), answer.who);
      if (i < 0)
        continue;
      J xp = field(r, "exp"), pct = field(r, "exp_pct"), lv = field(r, "level");
      if (!cJSON_IsNumber(xp) || !cJSON_IsNumber(pct) || !cJSON_IsNumber(lv) ||
          !(xp->valuedouble >= 0 && xp->valuedouble < 9e15) ||
          !(pct->valuedouble >= 0 && pct->valuedouble <= 100) ||
          lv->valueint < 1)
        continue;
      auto &ch = answer.ch[i];
      ch.xp = (I)xp->valuedouble;
      ch.pct = pct->valuedouble;
      ch.lvl = lv->valueint;
      ch.found = 1;
    }
    fitLevels(obj, answer);
  } else {
    J list = field(obj, "entries"), total = field(obj, "total");
    if (!cJSON_IsArray(list) || !cJSON_IsNumber(total))
      return;
    auto &ch = answer.ch[type];
    ch.total = total->valueint;
    cJSON_ArrayForEach(r, list) {
      if (identify(field(r, "player"), answer.who) != type || ch.count >= FD)
        continue;
      auto &d = ch.list[ch.count];
      d.at = fromServer(str(field(r, "at")));
      if (!d.at || !decodeText(field(r, "item"), d.item, 64))
        continue;
      decodeText(field(r, "map"), d.map, 56);
      decodeText(field(r, "monster"), d.mob, 48);
      d.kind = cJSON_IsTrue(field(r, "roulette")) ? 2
               : cJSON_IsTrue(field(r, "boss"))   ? 1
                                                  : 0;
      ch.count++;
    }
    ch.ok = 1;
  }
}
bool farmWrite(S path, const void *src, size_t n) {
  wchar_t tmp[MAX_PATH + 48];
  wsprintf(tmp, L"%s.tmp", path);
  FILE *f = _wfopen(tmp, L"wb");
  if (!f)
    return false;
  bool ok = fwrite(src, n, 1, f) == 1;
  return fclose(f) == 0 && ok &&
         MoveFileEx(tmp, path, MOVEFILE_REPLACE_EXISTING);
}
bool farmRead(S path, void *dest, size_t n) {
  FILE *f = _wfopen(path, L"rb");
  if (!f)
    return false;
  bool ok = fread(dest, n, 1, f) == 1 && fgetc(f) == EOF;
  fclose(f);
  return ok;
}
#include "roster.h"
#include "rare.h"
#include "mobile.h"
int fetchFarm(bool full, Response &answer, bool rare = false) {
  const auto &names = answer.who;
  answer.full = full;
  answer.stamp = now();
  AcquireSRWLockExclusive(&readingJson);
  static HMODULE mod =
      LoadLibraryExW(L"winhttp.dll", 0, LOAD_LIBRARY_SEARCH_SYSTEM32);
  ReleaseSRWLockExclusive(&readingJson);
  if (!mod)
    return 10;
#define API_FN(n)                                                              \
  auto n##Fn = (decltype(&WinHttp##n))GetProcAddress(mod, "WinHttp" #n);       \
  if (!n##Fn)                                                                  \
    return 11;
  API_FN(Open)
  API_FN(Connect)
  API_FN(OpenRequest)
  API_FN(SendRequest)
  API_FN(ReceiveResponse)
  API_FN(QueryHeaders)
  API_FN(ReadData)
  API_FN(CloseHandle)
  API_FN(SetTimeouts) API_FN(SetOption) static HINTERNET sessions[2],
      clients[2];
  auto &s = sessions[rare], &c = clients[rare];
  if (!s) {
    s = OpenFn(L"AesirRadar/2.7", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, 0, 0, 0);
    if (!s)
      return 12;
    SetTimeoutsFn(s, 3000, 3500, 4000, rare ? 15000 : 5000);
  }
  if (!c)
    c = ConnectFn(s, L"aesirtale.com", 443, 0);
  if (!c)
    return 13;
  bool stop = false;
  if (full)
    answer.cursor = farm.cursor;
  for (int q = full ? -1 : -2; q < (full ? min(3, names.n) : -1) && !stop;
       q++) {
    int i = q;
    if (q >= 0) {
      i = answer.cursor;
      answer.cursor = (answer.cursor + 1) % names.n;
    }
    wchar_t url[224];
    if (i == -2) {
      wcscpy(url,
             rare ? L"/api/world-feed?source=drops&page=1&per_page=50&search=80"
                  : L"/api/ranking/pvp-historico?page=1&per_page=50");
    } else if (i == -1)
      wcscpy(url, L"/api/ranking?mode=level");
    else {
      if (!names.a[i][0])
        continue;
      wsprintf(url,
               L"/api/world-feed?source=drops&page=1&per_page=50&search=%s",
               names.a[i]);
    }
    auto r = OpenRequestFn(c, L"GET", url, 0, 0, 0,
                           WINHTTP_FLAG_SECURE | WINHTTP_FLAG_REFRESH);
    if (!r)
      break;
    DWORD disable = WINHTTP_DISABLE_REDIRECTS | WINHTTP_DISABLE_COOKIES,
          status = 0, len = 4, zip = WINHTTP_DECOMPRESSION_FLAG_GZIP;
    SetOptionFn(r, WINHTTP_OPTION_DECOMPRESSION, &zip, sizeof zip);
    if (SetOptionFn(r, WINHTTP_OPTION_DISABLE_FEATURE, &disable, 4) &&
        SendRequestFn(r, 0, 0, 0, 0, 0, 0) && ReceiveResponseFn(r, 0) &&
        QueryHeadersFn(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                       0, &status, &len, 0) &&
        status == 200) {
      DWORD cap = full ? 1500000 : 150000, got, size = 0;
      char *b = (char *)malloc(cap + 1);
      if (b) {
        while (size < cap && ReadDataFn(r, b + size, cap - size, &got)) {
          if (!got) {
            b[size] = 0;
            AcquireSRWLockExclusive(&readingJson);
            auto root = cJSON_ParseWithLengthOpts(b, size + 1, nullptr, 1);
            if (root) {
              if (rare)
                parseWorld(root);
              else
                farmParse(i, root, answer);
              cJSON_Delete(root);
            }
            ReleaseSRWLockExclusive(&readingJson);
            break;
          }
          size += got;
        }
        free(b);
      }
    } else if (status == 429 || status == 503 || !status) {
      stop = true;
      if (status) {
        wchar_t delay[64] = {};
        DWORD sz = sizeof delay;
        int retry = 120;
        if (QueryHeadersFn(r, WINHTTP_QUERY_RETRY_AFTER, 0, delay, &sz, 0) &&
            _wtoi(delay) > 0)
          retry = _wtoi(delay);
        answer.retry = min(86400, max(10, retry));
      }
    }
    CloseHandleFn(r);
  }
  if (full || stop) {
    CloseHandleFn(c);
    CloseHandleFn(s);
    c = s = nullptr;
  }
  return 0;
}
int requestFarm(bool full) {
  farmConfig(true);
  if (!anyNick())
    return 13;
  if (!prepareResponse(answer, true))
    return 14;
  int err = fetchFarm(full, answer);
  if (err)
    return err;

  return writeResponse(answer) ? 0 : 15;
}
#include "levels.h"
void resetStats() {
  for (int i = 0; i < names.n; i++) {
    auto &ch = farm.row[i].ch;
    farm.row[i].run = {};
    farm.row[i].deaths = 0;
    if (ch.found)
      farm.row[i].run = {now(), ch.xp, now(), now(), ch.pct, ch.lvl};
  }
  farm.unknown = 0;
  farm.signal = 0;
  offset = 0;
  saveFarm();
}
void farmLoad() {
  farmConfig();
  if (!names.a && !names.alloc(0))
    ExitProcess(15);
  if (!farm.row) {
    farm.row = (Player *)calloc(1, sizeof(Player));
    if (!farm.row)
      ExitProcess(15);
  }
  loadLevels();
  bootAt = now();
}
void deathWords(int i, wchar_t *out) {
  wsprintf(out, L"Atenção! %s morreu", names.a[i]);
}
void noticeDeath(int i, bool demo = false, S killer = L"", I eventAt = 0, S map = L"", I id = 0) {
  int kind = i < 0 ? logNotice : pvpNotice;
  if (!demo) {
    if (i < 0) {
      farm.unknown++;
      farm.signal = now();
    } else
      farm.row[i].deaths++;
    Mobile::death(i,killer,eventAt,map,id);
    if (!(deathNotices & kind) ||
        (i >= 0 && eventAt && eventAt <= pvpMutedThrough))
      return;
  }
  wsprintf(msg, L"%s%s\r\n%s%.32s", demo ? L"Teste • " : L"",
           i < 0 ? L"Possível morte no jogo" : names.a[i],
           i < 0     ? L"Vida zerada • log compartilhado"
           : *killer ? L"Morte PvP • "
                     : L"Morte PvP",
           killer);
  showMsg(6, 2);
  visibleDeath = demo ? 0 : kind;
  // The shared log does not distinguish a monster from a player.
  if (i >= 0) {
    wchar_t phrase[80];
    deathWords(i, phrase);
    announce(phrase);
  }
}
void acceptFarm(Response &answer = ::answer) {
  if (!names.same(answer.who) || answer.n < 0 || answer.n > FV)
    return;
  bool changed = false;
  if (answer.pvp && warn) {
    I newest = lastPvp;
    for (int j = answer.n - 1; j >= 0; j--) {
      auto &k = answer.kills[j];
      if (k.who < 0 || k.who >= names.n)
        continue;
      newest = max(newest, k.id);
      if (k.id <= lastPvp || k.at <= bootAt || k.at < now() - 300 ||
          k.at > now() + 60)
        continue;
      k.killer[47] = 0;
      noticeDeath(k.who, false, k.killer, k.at,k.map,k.id);
      changed = true;
    }
    lastPvp = newest;
  }
  if (answer.full) {
    farm.cursor = answer.cursor;
    changed = true;
    onlineFarm = true;
    for (int i = 0; i < names.n; i++)
      if (names.a[i][0]) {
        auto &v = farm.row[i].ch;
        auto &s = answer.ch[i];
        auto &r = farm.row[i].run;
        if (s.found) {
          if (r.start > answer.stamp)
            continue;
          if (!r.start)
            r = {answer.stamp, s.xp, answer.stamp, answer.stamp, s.pct, s.lvl};
          if (s.xp != v.xp)
            r.changed = answer.stamp;
          r.last = answer.stamp;
          if(v.found && farm.row[i].sync >= Mobile::enabledAt) Mobile::level(i,v.lvl,s.lvl);
          updateLevel(i, s, answer.levelSpan[i]);
          v.xp = s.xp;
          v.pct = s.pct;
          v.lvl = s.lvl;
          v.found = 1;
          farm.row[i].sync = answer.stamp;
          changed = true;
        }
        if (s.ok && s.count >= 0 && s.count <= FD) {
          Mobile::loot(i,v,s);
          // The feed is a snapshot. Preserve older records only beyond its time
          // boundary.
          int keep = 0;
          if (s.count >= 50) {
            I boundary = s.list[s.count - 1].at;
            int first = 0;
            while (first < v.count && v.list[first].at >= boundary)
              first++;
            keep = min(v.count - first, FD - s.count);
            memmove(v.list + s.count, v.list + first, sizeof(Drop) * keep);
          }
          v.count = s.count + keep;
          v.total = s.total;
          v.ok = 1;
          memcpy(v.list, s.list, sizeof(Drop) * s.count);
          for (int a = 0; a < v.count; a++) {
            auto &d = v.list[a];
            d.item[63] = d.map[55] = d.mob[47] = 0;
          }
          farm.row[i].loot = answer.stamp;
          changed = true;
        }
      }
  }
  if (changed)
    saveFarm();
  if (changed && tab == 3 && IsWindowVisible(win))
    refresh();
}
