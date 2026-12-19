#include <wctype.h>
// All configuration and queue operations run on the UI thread. A worker gets
// an immutable copy of one message. No polling, registration or idle thread.
#include "qrcodegen.h"
#include <bcrypt.h>
#include <wincrypt.h>
bool personalLoot(S);
namespace Mobile {
enum Kind {
  PvP,
  Local,
  Loot,
  Favorite,
  General,
  Boss,
  EventAlarm,
  Level,
  Test
};
constexpr UINT Done = WM_APP + 68;
constexpr int MaxQueue = 16;
struct Config {
  DWORD magic, flags, enabled, number;
  char topic[40];
} cfgM = {};
Names allowed;
HWND panelWin;
bool sending, unreadable;
wchar_t file[MAX_PATH + 40], statusText[128];
I enabledAt;
unsigned generation;
int lastResult;
I lastResponse;
int signalState(){
 if(!cfgM.topic[0]||!cfgM.enabled||lastResult<0)return -1;
 if(!cfgM.flags||sending||!lastResult)return 0;
 return 1;
}
void repaint() {
  if(win && !testing && IsWindowVisible(win)){RECT r{0,285,190,390};InvalidateRect(win,&r,FALSE);}
  if (panelWin)
    InvalidateRect(panelWin, nullptr, FALSE);
}
void status(S s) {
  lstrcpyn(statusText, s, 128);
  repaint();
}
bool has() { return cfgM.topic[0] != 0; }
bool activeKind(int k) {
  return has() && cfgM.enabled && (cfgM.flags & (1u << k));
}
bool valid(const Config &c) {
  return c.magic == 0x31314D41 && c.enabled <= 1 && c.flags < 256 &&
         c.number <= 131072 && !memcmp(c.topic, "aesir-", 6) &&
         c.topic[38] == 0 && strspn(c.topic + 6, "0123456789abcdef") == 32;
}
void init() {
  wsprintf(file, L"%s\\Celular211.dat", dataRoot);
  FILE *f = _wfopen(file, L"rb");
  if (!f) {
    unreadable = GetFileAttributes(file) != INVALID_FILE_ATTRIBUTES;
    return;
  }
  unreadable = true;
  fseek(f, 0, SEEK_END);
  long n = ftell(f);
  rewind(f);
  BYTE *buf = n > 0 && n < 9 * 1024 * 1024 ? (BYTE *)malloc(n) : nullptr;
  bool ok = buf && fread(buf, n, 1, f) == 1;
  fclose(f);
  DATA_BLOB in = {(DWORD)n, buf}, out = {};
  if (ok && CryptUnprotectData(&in, nullptr, nullptr, nullptr, nullptr,
                               CRYPTPROTECT_UI_FORBIDDEN, &out)) {
    Config tmp = {};
    if (out.cbData >= sizeof tmp)
      memcpy(&tmp, out.pbData, sizeof tmp);
    if (valid(tmp) && out.cbData == sizeof tmp + tmp.number * sizeof(Nick) &&
        allowed.alloc(tmp.number)) {
      if (tmp.number)
        memcpy(allowed.a, out.pbData + sizeof tmp, tmp.number * sizeof(Nick));
      for (int i = 0; i < allowed.n; i++)
        if (allowed.a[i][31] || !isNick(allowed.a[i]))
          ok = false;
      if (ok) {
        cfgM = tmp;
        allowed.buildIndex();
        unreadable = false;
        enabledAt = now();
      }
    }
    SecureZeroMemory(out.pbData, out.cbData);
    LocalFree(out.pbData);
  }
  free(buf);
}
bool persist(Config next, const Names &list) {
  next.number = list.n;
  if (!valid(next))
    return false;
  DWORD n = sizeof next + next.number * sizeof(Nick);
  DATA_BLOB in = {n, (BYTE *)malloc(n)}, out = {};
  if (!in.pbData)
    return false;
  memcpy(in.pbData, &next, sizeof next);
  if (list.n)
    memcpy(in.pbData + sizeof next, list.a, list.n * sizeof(Nick));
  bool ok = CryptProtectData(&in, L"Aesir Radar", nullptr, nullptr, nullptr,
                             CRYPTPROTECT_UI_FORBIDDEN, &out) != 0;
  SecureZeroMemory(in.pbData, n);
  free(in.pbData);
  if (ok) {
    ok = farmWrite(file, out.pbData, out.cbData);
    LocalFree(out.pbData);
  }
  return ok;
}
struct Packet {
  char topic[40];
  wchar_t title[96], body[256];
  int kind;
  unsigned gen;
  HWND target;
};
Packet queue[MaxQueue];
int pending;
struct Stamp {
  unsigned long long hash;
  I at;
} recent[64];
unsigned slot;
// A personal 80A/B drop may also arrive through the global feed.
struct LootMark {
  unsigned long long id;
  I at;
} lootMarks[64];
unsigned lootSlot;
bool duplicateLoot(I at, S nick, S item, int tier) {
  if (!tier)
    return false;
  unsigned long long id = (unsigned long long)at * 1099511628211ULL + tier;
  for (S a = nick; *a; a++)
    id = (id ^ towlower(*a)) * 1099511628211ULL;
  size_t len = wcslen(item);
  if (equipmentTier(item))
    len -= 5;
  while (len && item[len - 1] == ' ')
    --len;
  for (size_t i = 0; i < len; i++)
    id = (id ^ towlower(item[i])) * 1099511628211ULL;
  for (auto &v : lootMarks)
    if (v.at == at && v.id == id)
      return true;
  lootMarks[lootSlot++ % 64] = {id, at};
  return false;
}
bool encode(const Packet &p, char *out, int capacity) {
  char title[384], text[1024];
  if (!WideCharToMultiByte(CP_UTF8, 0, p.title, -1, title, sizeof title, 0,
                           0) ||
      !WideCharToMultiByte(CP_UTF8, 0, p.body, -1, text, sizeof text, 0, 0))
    return false;
  AcquireSRWLockExclusive(&readingJson);
  J j = cJSON_CreateObject();
  bool ok = j && cJSON_AddStringToObject(j, "topic", p.topic) &&
            cJSON_AddStringToObject(j, "title", title) &&
            cJSON_AddStringToObject(j, "message", text) &&
            cJSON_AddNumberToObject(j, "priority",
                                    p.kind == PvP        ? 5
                                    : p.kind == Favorite ? 4
                                                         : 3) &&
            cJSON_PrintPreallocated(j, out, capacity, 0);
  cJSON_Delete(j);
  ReleaseSRWLockExclusive(&readingJson);
  return ok;
}
int post(const Packet &p) {
  char body[2400];
  if (!encode(p, body, sizeof body))
    return 0;
  static HMODULE lib =
      LoadLibraryExW(L"winhttp.dll", 0, LOAD_LIBRARY_SEARCH_SYSTEM32);
  if (!lib)
    return 0;
#define NT_FN(n)                                                               \
  auto n##Fn = (decltype(&WinHttp##n))GetProcAddress(lib, "WinHttp" #n);       \
  if (!n##Fn)                                                                  \
    return 0;
  NT_FN(Open)
  NT_FN(Connect) NT_FN(OpenRequest) NT_FN(SetOption) NT_FN(SetTimeouts) NT_FN(
      SendRequest) NT_FN(ReceiveResponse) NT_FN(QueryHeaders) NT_FN(CloseHandle)
#undef NT_FN
      DWORD code = 0,
            len = sizeof code,
            disable = WINHTTP_DISABLE_REDIRECTS | WINHTTP_DISABLE_COOKIES;
  auto s =
      OpenFn(L"AesirRadar/2.11", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, 0, 0, 0);
  if (!s)
    return 0;
  if (SetTimeoutsFn(s, 3500, 3500, 5000, 6500)) {
    auto c = ConnectFn(s, L"ntfy.sh", 443, 0);
    if (c) {
      auto r = OpenRequestFn(c, L"POST", L"/", 0, 0, 0, WINHTTP_FLAG_SECURE);
      if (r) {
        DWORD size = (DWORD)strlen(body);
        if (SetOptionFn(r, WINHTTP_OPTION_DISABLE_FEATURE, &disable,
                        sizeof disable) &&
            SendRequestFn(r,
                          L"Content-Type: application/json; charset=utf-8\r\n",
                          -1L, body, size, size, 0) &&
            ReceiveResponseFn(r, 0))
          QueryHeadersFn(r,
                         WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                         0, &code, &len, 0);
        CloseHandleFn(r);
      }
      CloseHandleFn(c);
    }
  }
  CloseHandleFn(s);
  return (int)code;
}
DWORD WINAPI deliver(void *arg) {
  Packet *p = (Packet *)arg;
  int code = post(*p);
  PostMessage(p->target, Done, code, p->gen);
  SecureZeroMemory(p, sizeof *p);
  free(p);
  return 0;
}
void pump() {
  if (!pending || sending)
    return;
  auto *p = (Packet *)malloc(sizeof(Packet));
  if (p) {
    *p = queue[0];
    if (QueueUserWorkItem(deliver, p, WT_EXECUTEDEFAULT))
      sending = true;
    else
      free(p);
  }
  memmove(queue, queue + 1, --pending * sizeof(Packet));
  SecureZeroMemory(queue + pending, sizeof(Packet));
  if (!sending) {
    pending = 0;
    lastResult=-1;lastResponse=now();
    status(L"Falha ao iniciar o envio.");
  }
}
void complete(int code, unsigned gen) {
  sending = false;
  if (gen == generation) {
    lastResult=code>=200&&code<300?1:-1;lastResponse=now();
    if (code == 429) {
      pending = 0;
      status(L"Limite do ntfy atingido. Tente mais tarde.");
    } else if (code >= 200 && code < 300)
      status(L"Aceito pelo ntfy. Confira no celular.");
    else
      status(L"Falha no envio. Confira a conexão e teste de novo.");
  }
  pump();
}
void clearPending() {
  ++generation;
  pending = 0;
  SecureZeroMemory(queue, sizeof queue);
  SecureZeroMemory(recent, sizeof recent);
  enabledAt = now();
}
void send(int kind, S title, S body, I key, S nick = nullptr) {
  if (!has() ||
      (kind != Test && (!activeKind(kind) || (nick && allowed.find(nick) < 0))))
    return;
  unsigned long long hash = ((unsigned long long)key * 1099511628211ULL) ^ kind;
  for (S c = body; *c; ++c)
    hash = (hash ^ *c) * 1099511628211ULL;
  I t = now();
  if (kind != Test)
    for (auto &s : recent)
      if (s.hash == hash && t - s.at < 600)
        return;
  if (pending >= MaxQueue) {
    if (kind != PvP) {
      status(L"Fila cheia. Um aviso foi descartado.");
      return;
    }
    --pending;
  }
  if (kind != Test)
    recent[slot++ % 64] = {hash, t};
  int pos = pending++;
  if (kind == PvP) {
    pos = 0;
    while (pos < pending - 1 && queue[pos].kind == PvP)
      ++pos;
    memmove(queue + pos + 1, queue + pos, (pending - 1 - pos) * sizeof(Packet));
  }
  auto &p = queue[pos];
  memcpy(p.topic, cfgM.topic, sizeof p.topic);
  lstrcpyn(p.title, title, 96);
  lstrcpyn(p.body, body, 256);
  p.kind = kind;
  p.gen = generation;
  p.target = win;
#ifdef MOBILE_UNIT
  return;
#else
  pump();
#endif
}
void agenda(bool boss, S what, int minutes, I start) {
  const int kind = boss ? Boss : EventAlarm;
  if (!activeKind(kind))
    return;
  wchar_t line[160];
  if (minutes)
    swprintf(line, 160, L"%ls em %d min · %02d:%02d (Brasília)", what, minutes,
             int(start / 3600 % 24), int(start / 60 % 60));
  else
    swprintf(line, 160, L"%ls começa agora.", what);
  send(kind, boss ? L"Aesir Radar · Boss" : L"Aesir Radar · Evento", line,
       start);
}
void death(int i, S killer, I at, S map, I id) {
  if (i < 0) {
    send(Local, L"Aesir Radar · Possível morte",
         L"Vida zerada no log local. Personagem e causa desconhecidos.",
         now() / 8);
    return;
  }
  if (!activeKind(PvP) || at <= enabledAt)
    return;
  wchar_t line[240];
  swprintf(line, 240, L"%ls morreu em PvP%ls%ls%ls%ls · %02d:%02d:%02d",
           names.a[i], *killer ? L" contra " : L"", killer, *map ? L" · " : L"",
           map, int(at / 3600 % 24), int(at / 60 % 60), int(at % 60));
  send(PvP, L"Aesir Radar · Morte PvP", line, id, names.a[i]);
}
void level(int i, int previous, int current) {
  if (!activeKind(Level) || previous <= 0 || current <= previous)
    return;
  wchar_t line[96];
  swprintf(line, 96, L"%ls alcançou o nível %d!", names.a[i], current);
  send(Level, L"Aesir Radar · Novo nível", line, current, names.a[i]);
}
void loot(int i, const Stat &old, const Stat &fresh) {
  if (!activeKind(Loot) || allowed.find(names.a[i]) < 0)
    return;
  for (int j = fresh.count - 1; j >= 0; j--) {
    const Drop &d = fresh.list[j];
    if (d.at <= enabledAt || d.at < now() - 600 || !personalLoot(d.item))
      continue;
    bool existed = false;
    for (int k = 0; k < old.count; k++) {
      auto &v = old.list[k];
      if (v.at == d.at && !wcscmp(v.item, d.item) && !wcscmp(v.map, d.map)) {
        existed = true;
        break;
      }
    }
    if (existed ||
        duplicateLoot(d.at, names.a[i], d.item, equipmentTier(d.item)))
      continue;
    wchar_t line[196];
    swprintf(line, 196, L"%ls recebeu %ls%ls%ls", names.a[i], d.item,
             *d.map ? L" · " : L"", d.map);
    send(Loot, L"Aesir Radar · Drop pessoal", line, d.at, names.a[i]);
  }
}
void worldDrop(const RareItem &d, bool wanted, unsigned long long key) {
  if (!cfgM.enabled || d.time <= enabledAt || d.time < now() - 600)
    return;
  int kind = wanted && activeKind(Favorite) ? Favorite : General;
  if (!activeKind(kind) || duplicateLoot(d.time, d.nick, d.item, d.tier))
    return;
  wchar_t line[240];
  swprintf(line, 240, L"%ls recebeu %ls (80%ls)%ls%ls", d.nick, d.item,
           d.tier == 1 ? L"A" : L"B", *d.map ? L" · " : L"", d.map);
  send(kind,
       kind == Favorite ? L"Aesir Radar · Item marcado"
                        : L"Aesir Radar · Drop 80A/B",
       line, (I)key);
}
} // namespace Mobile
