#include <winhttp.h>
#include "cJSON.h"
// Separate cache. Manual edits and preferences remain in the v1 settings file.
#include "catalog.h"
#include "portraits.h"
bool writeDaily(Daily &d) {
  wchar_t path[MAX_PATH + 32];
  wsprintf(path, L"%s.tmp", dailyPath);
  FILE *f = _wfopen(path, L"wb");
  if (!f)
    return false;
  bool ok = fwrite(&d, sizeof d, 1, f) == 1;
  return fclose(f) == 0 && ok &&
         MoveFileEx(path, dailyPath,
                    MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}
void copyHours(Event &a, const Event &b) {
  wcscpy(a.times, b.times);
  a.days = b.days;
}
bool sameHours(const Event &a, const Event &b) {
  return a.days == b.days && !wcscmp(a.times, b.times);
}
void applyHours() {
  for (int i = 0; i < cache.count; i++)
    if (tracked(i)) {
      if (i >= BEGIN_BOSS && !*p.e[i].name) {
        p.e[i] = cache.entries[i];
        restore(i);
      }
      if (!manual[i])
        copyHours(p.e[i], cache.entries[i]);
    }
}
void initDaily() {
  wcscpy(dailyPath, cfg);
  wcscpy(wcsrchr(dailyPath, '\\') + 1, L"AesirRadar.sync");
  resetDaily(cache);
  readDaily(cache);
  // The announcement changed the schedule after the midnight sync on 14 Dec.
  // Only migrate old cache values. User overrides are applied separately.
  if(cache.stamp/86400<=20801){
    const S old[]={L"20:00",L"19:00",L"12:55 20:55"};
    for(int i=6;i<=8;i++)if(!wcscmp(cache.entries[i].times,old[i-6]))
      copyHours(cache.entries[i],base[i]);
  }
  for (int i = 0; i < 9; i++)
    manual[i] = savedManual < 0 ? !sameHours(p.e[i], base[i])
                                : (savedManual & (1 << i)) != 0;
  FILE *f = _wfopen(cfg, L"rb");
  if (f) {
    if (!fseek(f, legacySize + sizeof(int), SEEK_SET))
      fread(choices, sizeof choices, 1, f);
    fclose(f);
  }
  applyHours();
}
using J = cJSON *;
J field(J root, const char *key) {
  return cJSON_GetObjectItemCaseSensitive(root, key);
}
char *str(J v) { return cJSON_GetStringValue(v); }
bool addTime(Event &e, const char *t) {
  if (!t || strlen(t) != 5)
    return false;
  wchar_t v[6] = {};
  for (int j = 0; j < 5; j++)
    v[j] = (unsigned char)t[j];
  if (!valid(v) || wcslen(e.times) > 137)
    return false;
  if (wcsstr(e.times, v))
    return false;
  if (*e.times)
    wcscat(e.times, L" ");
  wcscat(e.times, v);
  return true;
}
#include "detect.h"
void parseMatch(Daily &d, int index, J obj) {
  J list = field(obj, "schedule");
  if (cJSON_IsFalse(field(obj, "enabled")) ||
      (cJSON_IsTrue(field(obj, "enabled")) && cJSON_IsArray(list) &&
       !list->child)) {
    absent(d, index);
    return;
  }
  if (!cJSON_IsTrue(field(obj, "enabled")) || !cJSON_IsArray(list))
    return;
  Event week[7] = {};
  J v;
  cJSON_ArrayForEach(v, list) {
    J day = field(v, "weekday");
    if (!cJSON_IsNumber(day) || day->valueint != day->valuedouble ||
        day->valueint < 0 || day->valueint > 7)
      return;
    for (int j = 0; j < 7; j++)
      if (day->valueint == 7 || day->valueint == j)
        if (!addTime(week[j], str(field(v, "start"))))
          return;
  }
  Event e = {};
  for (int j = 0; j < 7; j++)
    if (*week[j].times) {
      if (e.days && wcscmp(e.times, week[j].times))
        return; // never infer extra weekday/time pairs
      wcscpy(e.times, week[j].times);
      e.days |= 1 << j;
    }
  if (e.days)
    accept(d, index, e);
}
int dateOf(const char *t) {
  if (!t || strlen(t) < 16 || t[4] != '-' || t[7] != '-')
    return -1;
  SYSTEMTIME st = {};
  st.wYear = atoi(t);
  st.wMonth = atoi(t + 5);
  st.wDay = atoi(t + 8);
  FILETIME f;
  if (!SystemTimeToFileTime(&st, &f))
    return -1;
  return int((((I)f.dwHighDateTime << 32) + f.dwLowDateTime) / 864000000000LL);
}
void parseGate(Daily &d, J obj) {
  if(cJSON_IsFalse(field(obj,"enabled")) || cJSON_IsArray(field(obj,"schedule"))){
    parseMatch(d,8,obj);
    return;
  }
  int day = dateOf(str(field(obj, "server_now")));
  J rows = field(obj, "entries");
  if (day < 1 || !cJSON_IsArray(rows))
    return;
  int latest=0;
  J v;
  cJSON_ArrayForEach(v,rows){
    int date=dateOf(str(field(v,"at")));
    if(date<0||date>day)return;
    latest=max(latest,date);
  }
  if ((latest > 0 && day - latest > 3) ||
      (!rows->child && cJSON_IsNumber(field(obj, "total")) &&
       field(obj, "total")->valueint == 0)) {
    absent(d, 8);
    return;
  }
  // Session timestamps are gate openings, not the announced start.
  if(!latest)return;
  Event e=base[8];
  accept(d, 8, e);
}
// Only the short-lived child loads WinHTTP and parses JSON.
int download() {
  if (cache.stamp / 86400 == now() / 86400)
    return 0;
  HMODULE mod = LoadLibraryExW(L"winhttp.dll", 0, LOAD_LIBRARY_SEARCH_SYSTEM32);
  if (!mod)
    return 10;
#define API_FN(n)                                                              \
  auto n##Fn = (decltype(&WinHttp##n))GetProcAddress(mod, "WinHttp" #n);       \
  if (!n##Fn)                                                                  \
    return 11;
  API_FN(Open)
  API_FN(Connect)
  API_FN(OpenRequest) API_FN(SendRequest) API_FN(ReceiveResponse) API_FN(
      QueryHeaders) API_FN(ReadData) API_FN(CloseHandle) API_FN(SetTimeouts)
      API_FN(SetOption) auto s =
          OpenFn(L"AesirRadar/1.2", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, 0, 0, 0);
  if (!s)
    return 12;
  SetTimeoutsFn(s, 4000, 5000, 5000, 7000);
  auto c = ConnectFn(s, L"aesirtale.com", 443, 0);
  if (!c)
    return 13;
  S paths[] = {L"/api/guide/bosses", L"/api/tdm/status", L"/api/arena/status",
               L"/api/hellsgate/sessoes?page=1&per_page=50"};
  beginSync(cache, int(now() / 86400));
  for (int i = 0; i < 4 + cache.count - BEGIN_BOSS; i++) {
    int index = BEGIN_BOSS + i - 4;
    if (i >= 4) {
      S url = cache.site[index].image;
      if (!cache.site[index].confirmed || cache.site[index].misses ||
          wcsncmp(url, L"/media/bosses/", 14) || wcsstr(url, L"..") ||
          wcsspn(url, L"/abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ01"
                      L"23456789-_.") != wcslen(url))
        continue;
      Portrait pic;
      if (readPortrait(index, pic))
        continue;
    }
    auto r =
        OpenRequestFn(c, L"GET", i < 4 ? paths[i] : cache.site[index].image, 0,
                      0, 0, WINHTTP_FLAG_SECURE | WINHTTP_FLAG_REFRESH);
    if (!r)
      continue;
    DWORD disable = WINHTTP_DISABLE_REDIRECTS | WINHTTP_DISABLE_COOKIES,
          status = 0, len = 4;
    if (SetOptionFn(r, WINHTTP_OPTION_DISABLE_FEATURE, &disable,
                    sizeof disable) &&
        SendRequestFn(r, 0, 0, 0, 0, 0, 0) && ReceiveResponseFn(r, 0) &&
        QueryHeadersFn(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                       0, &status, &len, 0) &&
        status == 200) {
      constexpr int cap = 512 * 1024;
      char *buf = (char *)malloc(cap + 1);
      if (buf) {
        DWORD size = 0, got;
        while (size < cap && ReadDataFn(r, buf + size, cap - size, &got)) {
          if (!got) {
            if (i >= 4) {
              storeImage(index, buf, size);
              break;
            }
            buf[size] = 0;
            J obj = cJSON_ParseWithLengthOpts(buf, size + 1, nullptr, 1);
            if (obj) {
              if (!i)
                parseBoss(cache, obj);
              else if (i < 3)
                parseMatch(cache, i + 5, obj);
              else
                parseGate(cache, obj);
              cJSON_Delete(obj);
            }
            break;
          }
          size += got;
        }
        free(buf);
      }
    }
    CloseHandleFn(r);
  }
  CloseHandleFn(c);
  CloseHandleFn(s);
  finishSync(cache);
  cache.stamp = now();
  return writeDaily(cache) ? 0 : 14;
}
void daily() {
  if (testing)
    return;
  I t = now();
  if (busy) {
    if (WaitForSingleObject(helper, 0) == WAIT_TIMEOUT || !IsWindowEnabled(win))
      return;
    CloseHandle(helper);
    busy = false;
    failed = !readDaily(cache) || cache.stamp / 86400 != t / 86400;
    if (!failed) {
      schedule(true);
      applyHours();
      schedule(false);
      notice();
    }
    refresh();
  }
  KillTimer(win, 3);
  if (!failed && cache.stamp / 86400 != t / 86400) {
    wchar_t path[MAX_PATH], args[MAX_PATH + 32];
    GetModuleFileName(0, path, MAX_PATH);
    wsprintf(args, L"\"%s\" /daily", path);
    STARTUPINFO si = {sizeof(si)};
    PROCESS_INFORMATION pi = {};
    if (CreateProcess(path, args, 0, 0, FALSE,
                      CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, 0, 0, &si,
                      &pi)) {
      CloseHandle(pi.hThread);
      helper = pi.hProcess;
      busy = true;
      SetTimer(win, 3, 1000, 0);
      refresh();
      return;
    }
    failed = true;
  }
  SetTimer(win, 3, UINT((86400 - t % 86400 + 5) * 1000), 0);
}
void dailyLabel(wchar_t *s) {
  if (busy)
    wcscpy(s, L"Consultando o site…");
  else if (failed || !cache.mask)
    wcscpy(s, L"Agenda local");
  else
    wsprintf(s, L"%s %02d:%02d", cache.full ? L"Atualizado às" : L"Parcial às",
             int(cache.stamp / 3600 % 24), int(cache.stamp / 60 % 60));
}
