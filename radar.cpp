#include "version.h"
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <shellapi.h>
#include <windowsx.h>
#define min(a, b) ((a) < (b) ? (a) : (b))
#define max(a, b) ((a) > (b) ? (a) : (b))
using S = const wchar_t *;
using I = long long;
struct Event {
  wchar_t name[48], times[144];
  int days, lead, on;
};
const Event base[] = {{L"Babel", L"00:30 06:30 12:30 18:30", 127, 5, 1},
                      {L"Valento", L"01:30 07:30 14:30 19:30", 127, 5, 1},
                      {L"Terror do Natal", L"00:00 12:00", 127, 5, 1},
                      {L"Kelvezu", L"02:30 08:30 15:30 21:30", 127, 5, 1},
                      {L"Dark Guardian", L"03:30 09:30 16:30 22:30", 127, 5, 1},
                      {L"Mokova", L"04:30 11:30 23:30", 127, 5, 1},
                      {L"TDM", L"21:00", 127, 5, 1},
                      {L"Arena PvP", L"20:00", 42, 5, 1},
                      {L"Hellsgate", L"22:00", 127, 5, 1}};
S days[] = {L"Dom", L"Seg", L"Ter", L"Qua", L"Qui", L"Sex", L"Sáb"};
S loc[] = {L"Estrada de Ferro do Caos",
           L"Vale Gallubia",
           L"Lago da Ganância",
           L"Covil do Kelvezu",
           L"Ilha Perdida",
           L"Templo Perdido",
           L"Inscrições a partir das 20:58",
           L"Arena de Vígríðr",
           L"Portão abre às 21:55"};
constexpr int W = 818, H = 803, N = 32;
struct Pref {
  int count, sound;
  Event e[64];
} p;
constexpr size_t legacySize = 8 + 32 * sizeof(Event);
HINSTANCE app;
HWND win, pop;
NOTIFYICONDATA ni = {sizeof(ni)};
int tab, scroll, edit, hover = -1, order[64], num, first, top = 232, row = 54,
                       limit = 9, ph = 98;
I due[64], last, alertAt;
bool startup, testing;
wchar_t msg[1024], cfg[MAX_PATH],
    runkey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
I now() {
  FILETIME f;
  GetSystemTimeAsFileTime(&f);
  ULARGE_INTEGER u;
  u.LowPart = f.dwLowDateTime;
  u.HighPart = f.dwHighDateTime;
  return u.QuadPart / 10000000 - 11644473600LL - 10800;
}
int dow(I d) { return (d + 4) % 7; }
bool valid(S t) {
  int n = 0;
  while (*t) {
    if (*t == ' ') {
      ++t;
      continue;
    }
    if (t[0] < '0' || t[0] > '2' || t[1] < '0' || t[1] > '9' ||
        (t[0] == '2' && t[1] > '3') || t[2] != ':' || t[3] < '0' ||
        t[3] > '5' || t[4] < '0' || t[4] > '9' || (t[5] && t[5] != ' '))
      return false;
    t += 5;
    n++;
  }
  return n > 0;
}
I next(const Event &e, I after) {
  I day = after / 86400;
  for (int j = 0; j <= 7; j++, day++)
    if (e.days & (1 << dow(day))) {
      I best = 0;
      for (S t = e.times; *t;) {
        if (*t == ' ') {
          ++t;
          continue;
        }
        I x = day * 86400 + _wtoi(t) * 3600 + _wtoi(t + 3) * 60;
        t += 5;
        if (x > after && (!best || x < best))
          best = x;
      }
      if (best)
        return best;
    }
  return after + 604800;
}
#include "single.h"
#include "alerts.h"
int savedManual = -1;
void load() {
  initPaths();
  FILE *f = _wfopen(cfg, L"rb");
  if (f) {
    bool ok = fread(&p, legacySize, 1, f) && p.count >= 9 && p.count <= N;
    int flags = -1;
    if (ok && fread(&flags, sizeof flags, 1, f) == 1 && flags >= 0 &&
        flags <= 511)
      savedManual = flags;
    fclose(f);
    for (int i = 0; ok && i < p.count; i++) {
      auto &e = p.e[i];
      ok = !e.times[143] && !e.name[47] && valid(e.times) && e.days > 0 &&
           e.days <= 127 && e.lead >= 0 && e.lead <= 1440;
    }
    if (ok && p.sound >= 0 && p.sound <= 3)
      return;
  }
  savedManual = -1;
  p = {9, 1};
  memcpy(p.e, base, sizeof base);
}
#include "sync.h"
#include "voice.h"
void save() {
  if (testing)
    return;
  wchar_t tmp[MAX_PATH + 8];
  wsprintf(tmp, L"%s.tmp", cfg);
  FILE *f = _wfopen(tmp, L"wb");
  bool ok = false;
  if (f) {
    Pref disk = p;
    for (int i = 0; i < 9; i++)
      if (!manual[i])
        copyHours(disk.e[i], base[i]);
    int flags = 0;
    for (int i = 0; i < 9; i++)
      if (manual[i])
        flags |= 1 << i;
    remember();
    ok = fwrite(&disk, legacySize, 1, f) == 1 &&
         fwrite(&flags, sizeof flags, 1, f) == 1;
    if (ok)
      ok = fwrite(choices, sizeof choices, 1, f) == 1;
    if (ok)
      ok = fwrite(&alarms, sizeof alarms, 1, f) == 1;
    ok =
        fclose(f) == 0 && ok && MoveFileEx(tmp, cfg, MOVEFILE_REPLACE_EXISTING);
  }
  if (!ok)
    MessageBox(win,
               L"Não foi possível salvar. Mova o aplicativo para uma pasta com "
               L"permissão de escrita.",
               L"Aesir Radar", MB_ICONWARNING);
}
void sort(I t) {
  num = 0;
  first = -1;
  for (int i = 0; i < cache.count; i++) {
    if (!active(i))
      continue;
    due[i] = next(p.e[i], t);
    if ((tab == 1 && !boss(i)) || (tab == 2 && boss(i)))
      continue;
    if (p.e[i].on && (first < 0 || due[i] < due[first]))
      first = i;
    int j = num++;
    while (j && due[order[j - 1]] > due[i]) {
      order[j] = order[j - 1];
      --j;
    }
    order[j] = i;
  }
  scroll = max(0, min(scroll, num - limit));
}
void refresh() { InvalidateRect(win, 0, FALSE); }
int visibleDeath = 0;
void showMsg(int i, int n) {
  visibleDeath = 0;
  ph = 78 + min(n, 10) * 21;
  RECT r;
  SystemParametersInfo(SPI_GETWORKAREA, 0, &r, 0);
  SetWindowLongPtr(pop, GWLP_USERDATA, i);
  SetWindowPos(pop, HWND_TOPMOST, r.right - 399, r.bottom - ph - 16, 382, ph,
               SWP_NOACTIVATE | SWP_SHOWWINDOW);
  InvalidateRect(pop, 0, TRUE);
  SetTimer(pop, 4, 14000, 0);
}
namespace Mobile { void agenda(bool, S, int, I); }
// Bounded local diagnostics. Do not record names or mobile identifiers.
void alarmLog(const char *status, int slot, int value) {
  if (testing || !*dataRoot) return;
  wchar_t path[MAX_PATH + 32];
  wsprintf(path,L"%s\\Agenda.log",dataRoot);
  FILE *f = _wfopen(path,L"ab");
  if (!f) return;
  fseek(f,0,SEEK_END);
  if (ftell(f) >= 32768) {
    fclose(f);
    f = _wfopen(path,L"wb");
    if (!f) return;
  }
  SYSTEMTIME st; GetSystemTime(&st);
  fprintf(f,"%04u-%02u-%02uT%02u:%02u:%02uZ %s slot=%d value=%d\r\n",
          st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond,status,slot,value);
  fclose(f);
}
I delivered[64][16];
void schedule(bool notify) {
  I t = now(), soon = t + 8 * 86400;
  // A replan may coincide with a pending timer, even during a daily sync.
  if (last && alertAt && t >= alertAt) notify = true;
  if (notify && alertAt && t - alertAt > 300)
    alarmLog("overdue", -1, int(t - alertAt));
  int cnt = 0, id = -1;
  wchar_t pending[1024] = {}, words[3584] = {};
  for (int i = 0; i < cache.count; i++) {
    if (!active(i))
      continue;
    auto &e = p.e[i];
    if (!e.on)
      continue;
    for (int j = 0; j < 16; j++) {
      int minutes = offsetAt(i, j);
      if (minutes < 0)
        break;
      I lead = minutes * 60;
      I a = next(e, t + lead) - lead;
      soon = min(soon, a);
      if (notify && t >= last) {
        I from = max(last, t - 301);
        for (I x = next(e, from + lead); x - lead <= t; x = next(e, x)) {
          I fire = x - lead;
          if (fire <= delivered[i][j]) continue;
          delivered[i][j] = fire;
          // Prefer a later reminder for the same occurrence after a pause.
          int closer = offsetAt(i, j + 1);
          if (closer >= 0 && x - closer * 60 <= t) continue;
          if (x < t - 59) {
            alarmLog("expired", i, int(t - fire));
            continue;
          }
          int remaining = int(max(0LL, x - t + 59) / 60);
          alarmLog("dispatch", i, int(t - fire));
          if (!testing)
            Mobile::agenda(boss(i), e.name, remaining, x);
          if (cnt < 10 && (p.sound == 1 || p.sound == 3)) {
            if (*words)
              wcscat(words, L"|");
            appendVoice(words, e, remaining);
          }
          if (cnt++ < 10) {
            if (id < 0)
              id = i;
            wchar_t line[90];
            wchar_t when[30];
            wsprintf(when, L"%d min", remaining);
            wsprintf(line, L"%02d:%02d  %.24s • %s\r\n", int(x / 3600 % 24),
                     int(x / 60 % 60), e.name, remaining ? when : L"Agora");
            wcscat(pending, line);
          }
        }
      }
    }
  }
  if (cnt) {
    wcscpy(msg, pending);
    showMsg(id, cnt);
    announce(words);
  }
  last = t;
  alertAt = soon;
  KillTimer(win, 2);
  FILETIME ft; GetSystemTimeAsFileTime(&ft);
  ULARGE_INTEGER ticks;
  ticks.LowPart=ft.dwLowDateTime; ticks.HighPart=ft.dwHighDateTime;
  I ms = (soon + 11644473600LL + 10800) * 1000 - I(ticks.QuadPart / 10000);
  if (!SetTimer(win, 2, UINT(max(10LL, min(691200000LL, ms))), 0))
    alarmLog("timer-error", -1, int(GetLastError()));
  refresh();
}
HDC dc;
int height = H;
const int bg = 0x080a11, ink = 0xe8edf5, muted = 0x9aa7bc, sea = 0x8ec1f0,
          gold = 0xf2c783, linec = 0x1d2534;
COLORREF col(int a) { return RGB(a >> 16, (a >> 8) & 255, a & 255); }
void box(int x, int y, int w, int h, int c, int r = 0) {
  auto b = GetStockObject(DC_BRUSH);
  SetDCBrushColor(dc, col(c));
  auto o = SelectObject(dc, b);
  SelectObject(dc, GetStockObject(NULL_PEN));
  RoundRect(dc, x, y, x + w + 1, y + h + 1, r, r);
  SelectObject(dc, o);
}
void stroke(int x, int y, int a, int b, int c, int w = 2) {
  auto pen = CreatePen(PS_SOLID, w, col(c));
  auto old = SelectObject(dc, pen);
  MoveToEx(dc, x, y, 0);
  LineTo(dc, a, b);
  SelectObject(dc, old);
  DeleteObject(pen);
}
struct FontSlot {
  int size, bold;
  S face;
  HFONT handle;
};
FontSlot fonts[48];
int nf;
void freeFonts() {
  while (nf)
    DeleteObject(fonts[--nf].handle);
}
void txt(int x, int y, int w, S s, int size, int c, int bold = 0, int align = 0,
         S face = L"Segoe UI") {
  HFONT f = nullptr;
  bool temp = false;
  for (int j = 0; j < nf; j++)
    if (fonts[j].size == size && fonts[j].bold == bold &&
        fonts[j].face == face) {
      f = fonts[j].handle;
      break;
    }
  if (!f) {
    f = CreateFont(-size, 0, 0, 0, bold ? 600 : 400, 0, 0, 0, DEFAULT_CHARSET,
                   0, 0, CLEARTYPE_QUALITY, 0, face);
    if (nf < 48 && IsWindowVisible(win))
      fonts[nf++] = {size, bold, face, f};
    else
      temp = true;
  }
  auto old = SelectObject(dc, f);
  RECT r{x, y, x + w, y + size + 7};
  SetTextColor(dc, col(c));
  SetBkMode(dc, TRANSPARENT);
  DrawText(dc, s, -1, &r,
           DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX | align);
  SelectObject(dc, old);
  if (temp)
    DeleteObject(f);
}
S customSymbols[] = {L"\xE823", L"\xE7C1", L"\xE734", L"\xE716", L"\xE945"};
void icon(int i, int x, int y, int z) {
  if (i >= BEGIN_BOSS) {
    if (*cache.site[i].image && paintPortrait(i, dc, x, y, z))
      return;
    box(x, y, z, z, 0x244456, 12);
    wchar_t glyph[3] = {cache.entries[i].name[0], cache.entries[i].name[1], 0};
    txt(x, y + (z - 22) / 2, z, glyph, 16, gold, 1, DT_CENTER);
    return;
  }
  if (i < 6 && i != 2) {
    auto bm = LoadBitmap(app, MAKEINTRESOURCE(10 + i));
    if (!bm) {
      txt(x, y, z, L"◆", z / 2, 0x8ec1f0, 0, DT_CENTER);
      return;
    }
    auto h = CreateCompatibleDC(dc);
    auto o = SelectObject(h, bm);
    int k = SaveDC(dc);
    auto rg = CreateRoundRectRgn(x, y, x + z + 1, y + z + 1, 12, 12);
    POINT org{};
    GetViewportOrgEx(dc, &org);
    OffsetRgn(rg, org.x, org.y);
    SelectClipRgn(dc, rg);
    SetStretchBltMode(dc, HALFTONE);
    SetBrushOrgEx(dc, 0, 0, 0);
    StretchBlt(dc, x, y, z, z, h, 0, 0, 96, 96, SRCCOPY);
    RestoreDC(dc, k);
    DeleteObject(rg);
    SelectObject(h, o);
    DeleteObject(bm);
    DeleteDC(h);
    return;
  }
  int c = i == 6   ? 0x99dbff
          : i == 7 ? gold
          : i == 8 ? 0xff9564
          : i == 2 ? sea
                   : 0xc7adff;
  box(x, y, z, z,
      i == 6   ? 0x1d405c
      : i == 7 ? 0x503c2b
      : i == 8 ? 0x522c2c
      : i == 2 ? 0x20423e
               : 0x372e52,
      12);
  int a = x + z / 2, b = y + z / 2;
  auto l = [&](int X, int Y, int A, int B) {
    stroke(a + X, b + Y, a + A, b + B, c, 2);
  };
  if (i == 6) {
    for (int j = -1; j <= 1; j += 2) {
      l(11 * j, -11, -11 * j, 11);
      l(2 * j, 9, 9 * j, 2);
      l(11 * j, -11, 6 * j, -10);
      l(11 * j, -11, 10 * j, -6);
    }
  } else if (i == 7) {
    l(-11, -8, 0, -12);
    l(0, -12, 11, -8);
    l(-11, -8, -8, 5);
    l(11, -8, 8, 5);
    l(-8, 5, 0, 12);
    l(8, 5, 0, 12);
    l(0, -6, 0, 6);
    l(-5, -2, 5, -2);
  } else if (i == 8) {
    for (int j = -1; j <= 1; j += 2) {
      l(11 * j, 10, 11 * j, -11);
      l(11 * j, -5, 0, -12);
      l(6 * j, 10, 6 * j, -1);
      l(6 * j, -1, 0, -6);
      l(13 * j, 10, 7 * j, 10);
    }
    l(0, 2, 0, 9);
  } else if (i == 2) {
    l(0, -13, 0, 13);
    l(-11, -7, 11, 7);
    l(-11, 7, 11, -7);
    for (int j = -1; j <= 1; j += 2) {
      l(-4, j * 11, 0, j * 7);
      l(4, j * 11, 0, j * 7);
      l(9 * j, -4, 9 * j, 4);
    }
  } else {
    txt(x, y + (z - 25) / 2, z, customSymbols[alarms.art[i]], 22, c, 0,
        DT_CENTER, L"Segoe MDL2 Assets");
  }
}
#include "farm.h"
#include "watch.h"
#include "theme.h"
#include "editor.h"
#include "players.h"
#include "world.h"
#include "update.h"
#include "mobileui.h"

void tray() {
 Shell_NotifyIcon(NIM_ADD,&ni);
}
void openWin() {
  ShowWindow(win, SW_RESTORE);
  SetForegroundWindow(win);
  SetTimer(win, 1, 1000, 0);
  refresh();
}
void minimizeRadar() {
  KillTimer(win, 1);
  KillTimer(win, 6);
  sliding = -1;
  KillTimer(win, 7);
  tabFrame = 6;
  if (!alarms.keepOnTaskbar)
    ShowWindow(win, SW_HIDE);
  freeFonts();
  if (titleHandle) {
    RemoveFontMemResourceEx(titleHandle);
    titleHandle = nullptr;
  }
}
void autorun(bool toggle) {

  wchar_t path[MAX_PATH + 24] = {}, val[MAX_PATH + 24] = {};
  path[0] = '"';
  GetModuleFileName(0, path + 1, MAX_PATH);
  wcscat(path, L"\" /tray");
  DWORD n = sizeof val;
  if (toggle) {
    LONG res = startup
                   ? RegDeleteKeyValue(HKEY_CURRENT_USER, runkey, L"AesirRadar")
                   : RegSetKeyValue(HKEY_CURRENT_USER, runkey, L"AesirRadar",
                                    REG_SZ, path, (wcslen(path) + 1) * 2);
    if (res)
      MessageBox(win, L"Não foi possível alterar a inicialização.",
                 L"Aesir Radar", MB_ICONWARNING);
  }
  startup = !RegGetValue(HKEY_CURRENT_USER, runkey, L"AesirRadar",
                         RRF_RT_REG_SZ, 0, val, &n) &&
            !lstrcmpi(val, path);
}
void click(int id) {
  if (id == 16) {
    tab=5;hover=-1;Mobile::show();if(world)ShowWindow(world,SW_HIDE);refresh();
    return;
  }
  if (id == 15) {
    Updates::start(true);
    return;
  }
  if (id == 14) {
    tab=4;hover=-1;showWorld();if(Mobile::panelWin)ShowWindow(Mobile::panelWin,SW_HIDE);refresh();
    return;
  }
  if(id==12||(id>=1&&id<=3)){
    if(world)ShowWindow(world,SW_HIDE);
    if(Mobile::panelWin)ShowWindow(Mobile::panelWin,SW_HIDE);
    if(tab>=4)tab=0;
  }
  if (id == 13 && tab == 3) {
    tab = agendaTab;
    scroll = agendaRow;
    tabFrom = tab;
    tabFrame = 6;
    hover = -1;
    refresh();
    return;
  }
  if (id == 12 && tab == 3)
    return;
  if (id == 12 || id >= 20 && id < 38) {
    if (id == 12) {
      agendaTab = tab;
      agendaRow = scroll;
      hover = -1;
      tab = 3;
      tabFrame = 6;
      tabFrom = 3;
      KillTimer(win, 7);
      KillTimer(win, 6);
      sliding = -1;
      refresh();
    } else
      farmClick(id);
    return;
  }
  if (id == 11) {
    openSettings();
    refresh();
    return;
  }
  if (id == 10) {
    DialogBox(app, MAKEINTRESOURCE(21), win, report);
    return;
  }

  if (id >= 1 && id <= 3) {
    if (tab == 3 && id == agendaTab + 1) {
      click(13);
      return;
    }
    tab = id - 1;
    scroll = 0;
  }
  if (id == 4)
    autorun(true);
  if (id == 5)
    scroll = max(0, scroll - limit);
  if (id == 6)
    scroll = min(max(0, num - limit), scroll + limit);
  if (id == 7) {
    openSettings();
    refresh();
    return;
  }
  if (id == 8) {
    int sel = chooseSound(true);
    if (sel < 0)
      return;
    int i = sel % 64, j = sel / 64;
    if (i < 0 || i >= 64 || !active(i))
      return;
    wsprintf(msg,L"Teste de %.40s\r\nAviso automático %s",p.e[i].name,p.e[i].on?L"ligado":L"desligado");
    showMsg(i,2);
    wchar_t testWords[64] = {};
    appendVoice(testWords, p.e[i], offsetAt(i, j));
    announce(testWords);
  }
  if (id >= 100 && !active((id - 100) / 2))
    return;
  if (id >= 100 || id == 9) {
    edit = id == 9 ? p.count : (id - 100) / 2;
    if (id == 9 && edit >= N) {
      MessageBox(win, L"Limite de 32 eventos.", L"Aesir Radar", 0);
      return;
    }
    if (id >= 100 && id % 2) {
      p.e[edit].on = !p.e[edit].on;
      BOOL can = TRUE;
      if (motion &&
          SystemParametersInfo(SPI_GETCLIENTAREAANIMATION, 0, &can, 0) && can) {
        sliding = edit;
        phase = 0;
        slideOn = p.e[edit].on;
        SetTimer(win, 6, 20, 0);
      }
    } else {
      if (!DialogBox(app, MAKEINTRESOURCE(20), win, dialog))
        return;
      if (id == 9) {
        tab = 2;
        scroll = 0;
      }
    }
    save();
    schedule(false);
    scanVoices(true);
  }
  refresh();
}
#include "keys.h"
UINT taskbar;
LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (m == taskbar && taskbar) {
    tray();
    return 0;
  }
  switch (m) {
  case WM_DRAWITEM: return TRUE;
  case WM_COMMAND:{
    int idxKey=LOWORD(w)-3000;
    if(idxKey>=0&&idxKey<usedKeys&&keys[idxKey].h==(HWND)l&&HIWORD(w)==BN_CLICKED){
      int id=keys[idxKey].id;click(id);refresh();
    }
    return 0;
  }
  case Mobile::Done:
    Mobile::complete((int)w, (unsigned)l);
    return 0;
  case worldDone:
    worldResult((int)w);
    return 0;
  case logMessage:
    changedLog(w);
    return 0;
  case pvpMessage:
    finishPvp((int)w);
    return 0;
  case WM_PAINT: {
    PAINTSTRUCT ps;
    auto d = BeginPaint(h, &ps);
    // Embedded panels paint their own pixels. The main window still paints
    // beneath its transparent keyboard controls on Agenda and Meu farm.
    HWND section = tab == 4 ? world : tab == 5 ? Mobile::panelWin : nullptr;
    if (section && IsWindowVisible(section)) {
      RECT bounds;
      GetWindowRect(section, &bounds);
      MapWindowPoints(HWND_DESKTOP, h, reinterpret_cast<POINT *>(&bounds), 2);
      ExcludeClipRect(d, bounds.left, bounds.top, bounds.right, bounds.bottom);
    }
    dc = CreateCompatibleDC(d);
    OffsetRect(&ps.rcPaint, -rail, 0);
    if (tab == 3 && ps.rcPaint.left == 32 && ps.rcPaint.right == 165 &&
        ps.rcPaint.top == 312 && ps.rcPaint.bottom == 340 &&
        farm.row[selected].run.start) {
      auto b = CreateCompatibleBitmap(d, 133, 28);
      auto old = SelectObject(dc, b);
      box(0, 0, 133, 28, panel);
      wchar_t time[48];
      sessionClock(time, now(), farm.row[selected].run.start);
      txt(2, 1, 129, time, 17, ink, 1);
      BitBlt(d, rail + 32, 312, 133, 28, dc, 0, 0, SRCCOPY);
      SelectObject(dc, old);
      DeleteObject(b);
      DeleteDC(dc);
      EndPaint(h, &ps);
      return 0;
    }
    if (keyIndex<0 && rail>=162 && tab < 3 && ps.rcPaint.left == 583 && ps.rcPaint.right == 794 &&
        first >= 0 && due[first] > now()) {
      auto b = CreateCompatibleBitmap(d, 211, 49);
      auto old = SelectObject(dc, b);
      SetViewportOrgEx(dc, -583, -98, 0);
      box(583, 98, 211, 49, 0x0d111b);
      countdown(now());
      BitBlt(d, rail + 583, 98, 211, 49, dc, 583, 98, SRCCOPY);
      SelectObject(dc, old);
      DeleteObject(b);
      DeleteDC(dc);
      EndPaint(h, &ps);
      return 0;
    }
    if (keyIndex<0 && rail>=162 && tab < 3 && ps.rcPaint.left == 746 && ps.rcPaint.right == 796 &&
        ps.rcPaint.bottom - ps.rcPaint.top == 26) {

      auto b = CreateCompatibleBitmap(d, 50, 26);
      auto o = SelectObject(dc, b);
      int y = ps.rcPaint.top;
      int k = scroll + (y - top) / row;
      if (k >= 0 && k < num) {
        int i = order[k];
        box(0, 0, 50, 26,
            hover == 100 + i * 2 || hover == 101 + i * 2 ? 0x161f30 : bg);
        toggle(7, 3, p.e[i].on, i);
        BitBlt(d, rail + 746, y, 50, 26, dc, 0, 0, SRCCOPY);
      }
      SelectObject(dc, o);
      DeleteObject(b);
      DeleteDC(dc);
      EndPaint(h, &ps);
      return 0;
    }
    if (keyIndex<0 && rail>=162 && tab < 3 && ps.rcPaint.top >= top &&
        ps.rcPaint.bottom <= top + row * limit && ps.rcPaint.left == 12 &&
        ps.rcPaint.right == W - 12) {
      auto b = CreateCompatibleBitmap(d, W, row);
      auto o = SelectObject(dc, b);
      I t = now();
      for (int j = (ps.rcPaint.top - top) / row;
           j < limit && j + scroll < num && top + j * row < ps.rcPaint.bottom;
           j++) {
        int y = top + j * row;
        RECT rowR{12, y, W - 12, y + row};
        OffsetRect(&rowR, rail, 0);
        if (!RectVisible(d, &rowR))
          continue;
        SetViewportOrgEx(dc, 0, -y, 0);
        box(0, y, W, row, bg);
        rowPaint(j, t);
        BitBlt(d, rail + 12, y, W - 24, row, dc, 12, y, SRCCOPY);
      }
      SelectObject(dc, o);
      DeleteObject(b);
      DeleteDC(dc);
      EndPaint(h, &ps);
      return 0;
    }
    auto bm = CreateCompatibleBitmap(d, appWidth(), height);
    auto old = SelectObject(dc, bm);
    paint();
    buildKeys();
    BitBlt(d, 0, 0, appWidth(), height, dc, 0, 0, SRCCOPY);
    SelectObject(dc, old);
    DeleteObject(bm);
    DeleteDC(dc);
    EndPaint(h, &ps);
    return 0;
  }
  case WM_ERASEBKGND:
    return 1;
  case WM_SIZE:
    if (w == SIZE_MINIMIZED)
      minimizeRadar();
    else if (w == SIZE_RESTORED && h == win && IsWindowVisible(h)) {
      SetTimer(h, 1, 1000, 0);
      refresh();
    }
    return 0;
  case WM_TIMER:
    if (w == 52) {
      if (alertAt && now() >= alertAt) schedule(true);
      return 0;
    }
    if (w == Updates::timer) {
      Updates::tick();
      return 0;
    }
    if (w == worldTimer) {
      worldTick();
      return 0;
    }
    if (w == 8) {
      farmTick();
      return 0;
    }
    if (w == 1 && tab == 3) {
      static I minute = 0;
      I t = now() / 60;
      if (t != minute) {
        minute = t;
        refresh();
      } else if (farm.row[selected].run.start) {
        RECT area{32, 312, 165, 340};
        bodyRect(win, area);
      }
      return 0;
    }
    if (w == 1 && tab >= 4)
      return 0;
    if (w == 6) {
      phase += 3;
      int id = sliding;
      if (phase >= 17) {
        KillTimer(win, 6);
        sliding = -1;
      }
      for (int j = 0; j < limit && j + scroll < num; j++)
        if (order[scroll + j] == id) {
          int y = top + j * row + 14;
          RECT a{746, y, 796, y + 26};
          bodyRect(h, a);
        }
      return 0;
    }
    if (w == 5) {
      scanVoices(false);
      if(wishPanel)updateWorld();
      return 0;
    }
    if (w == 3) {
      if (!busy)
        failed = false;
      bool wasBusy = busy;
      daily();
      if (wasBusy && !busy)
        scanVoices(true);
      return 0;
    }
    if (w == 2)
      schedule(true);
    else {
      if ((num && now() >= due[order[0]]) ||
          (first >= 0 && due[first] <= now()) || now() % 86400 < 2)
        refresh();
      else if (first >= 0 && tab != 3) {
        RECT rr{583, 98, 794, 147};
        bodyRect(win, rr);
      }
    }
    return 0;
  case WM_TIMECHANGE:
  case WM_POWERBROADCAST:
    if (win) {
      schedule(true);
      if (cache.stamp / 86400 != now() / 86400) {
        bool wasBusy = busy;
        daily();
        if (wasBusy && !busy)
          scanVoices(true);
      }
    }
    return TRUE;
  case WM_MOUSEMOVE: {
    int k = idx(GET_X_LPARAM(l), GET_Y_LPARAM(l));
    if (k != hover) {
      int prev = hover;
      hover = k;
      TRACKMOUSEEVENT mev = {sizeof(mev), TME_LEAVE, h, 0};
      TrackMouseEvent(&mev);
      if ((prev >= 100 || prev == -1) && (k >= 100 || k == -1)) {
        if (prev / 2 != k / 2)
          for (int j = 0; j < limit && scroll + j < num; j++) {
            int code = 50 + order[j + scroll];
            if (code == prev / 2 || code == k / 2) {
              RECT r{12, top + j * row, W - 12, top + j * row + row};
              bodyRect(h, r);
            }
          }
      } else
        refresh();
    }
    SetCursor(LoadCursor(0, k < 0 ? IDC_ARROW : IDC_HAND));
    return 0;
  }
  case WM_MOUSELEAVE:
    hover = -1;
    refresh();
    return 0;
  case WM_LBUTTONUP:
    SetFocus(win);
    if(tab<3 && GET_X_LPARAM(l)>=rail+420 && GET_X_LPARAM(l)<rail+611){
      int id=idx(GET_X_LPARAM(l),GET_Y_LPARAM(l));
      if(id>=100 && wcslen(p.e[(id-100)/2].times)>23){
        auto &e=p.e[(id-100)/2];
        MessageBox(win,e.times,e.name,MB_OK|MB_ICONINFORMATION);return 0;
      }
    }
    click(idx(GET_X_LPARAM(l), GET_Y_LPARAM(l)));
    return 0;
  case WM_MOUSEWHEEL:
    if (tab == 3) {
      offset += GET_WHEEL_DELTA_WPARAM(w) > 0 ? -2 : 2;
      refresh();
      return 0;
    }
    if(tab>=4)return 0;
    scroll += GET_WHEEL_DELTA_WPARAM(w) > 0 ? -1 : 1;
    refresh();
    return 0;
  case WM_KEYDOWN:
    if(w==VK_F2 && keyIndex>=0 && keyIndex<usedKeys && keys[keyIndex].id>=100){
      auto &e=p.e[(keys[keyIndex].id-100)/2];MessageBox(win,e.times,e.name,MB_OK|MB_ICONINFORMATION);return 0;
    }
    if(w==VK_TAB&&usedKeys){
      int dir=GetKeyState(VK_SHIFT)<0?-1:1;
      int ix=keyIndex<0?(dir>0?0:usedKeys-1):(keyIndex+usedKeys+dir)%usedKeys;
      SetFocus(keys[ix].h);return 0;
    }
    if((w==VK_NEXT||w==VK_PRIOR)&&tab!=3){click(w==VK_NEXT?6:5);return 0;}
    if (w == VK_ESCAPE)
      ShowWindow(win, SW_MINIMIZE);
    if (w == VK_DOWN || w == VK_UP) {
      if (tab == 3) {
        offset += w == VK_UP ? -1 : 1;
        refresh();
        return 0;
      }
      if(tab>=4)return 0;
      scroll += w == VK_UP ? -1 : 1;
      refresh();
    }
    return 0;
  case WM_APP + 1:
    if (l == WM_LBUTTONUP)
      openWin();
    else if (l == WM_RBUTTONUP) {
      POINT a;
      GetCursorPos(&a);
      HMENU menu = CreatePopupMenu();
      AppendMenu(menu, 0, 1, L"Abrir agenda");
      AppendMenu(menu, 0, 3, L"Drops 80A / 80B");
      AppendMenu(menu, 0, 4, L"Verificar atualizações • v" RADAR_VERSION);
      AppendMenu(menu, 0, 2, L"Sair");
      SetForegroundWindow(h);
      int k = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, a.x, a.y, 0,
                             h, 0);
      DestroyMenu(menu);
      if (k == 1) { openWin(); click(1); }
      if (k == 4)
        Updates::start(true);
      if (k == 3)
        { openWin(); click(14); }
      if (k == 2)
        DestroyWindow(h);
    }
    return 0;
  case WM_APP + 2:
    openWin();
    return 0;
  case WM_DESTROY:
    if (world)
      DestroyWindow(world);
    if (flash)
      DestroyWindow(flash);
    endLog();
    if (job)
      CloseHandle(job);
    if (synthProcess)
      CloseHandle(synthProcess);
    Shell_NotifyIcon(NIM_DELETE, &ni);
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProc(h, m, w, l);
}
LRESULT CALLBACK toast(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (m == WM_TIMER || m == WM_LBUTTONDOWN) {
    KillTimer(h, 4);
    ShowWindow(h, SW_HIDE);
    return 0;
  }
  if (m == WM_PAINT) {
    PAINTSTRUCT ps;
    dc = BeginPaint(h, &ps);
    box(0, 0, 382, ph, bg);
    box(0, 0, 4, ph, crimson);
    icon(GetWindowLongPtr(h, GWLP_USERDATA), 18, 19, 42);
    txt(75, 12, 280, L"Aesir Radar   /   Brasília", 15, sea, 1);
    txt(350, 10, 25, L"×", 19, muted);
    RECT r{75, 39, 378, ph};
    auto f = CreateFont(-16, 0, 0, 0, 600, 0, 0, 0, 1, 0, 0, 5, 0, L"Segoe UI");
    auto o = SelectObject(dc, f);
    SetTextColor(dc, col(ink));
    DrawText(dc, msg, -1, &r, DT_NOPREFIX | DT_END_ELLIPSIS);
    SelectObject(dc, o);
    DeleteObject(f);
    EndPaint(h, &ps);
    return 0;
  }
  return DefWindowProc(h, m, w, l);
}
int WINAPI WinMain(HINSTANCE a, HINSTANCE, LPSTR cmd, int) {
  SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
  wchar_t ownPath[MAX_PATH];
  DWORD pathLength = GetModuleFileName(0, ownPath, MAX_PATH);
  if (!pathLength || pathLength >= MAX_PATH) {
    MessageBox(nullptr, L"Coloque o Radar em uma pasta com caminho mais curto.",
               L"Aesir Radar", MB_ICONWARNING);
    return 17;
  }
  app = a;
  if (!strcmp(cmd, "/update-check"))
    return Updates::check();
  initPaths();
  if (!strcmp(cmd, "/farm") || !strcmp(cmd, "/pvp"))
    return requestFarm(!strcmp(cmd, "/farm"));
  if (!strncmp(cmd, "/synth ", 7))
    return createAudio(cmd + 7);
  if (!strncmp(cmd, "/say ", 5)) {
    S text = wcsstr(GetCommandLineW(), L" /say ");
    if (text && text[6] && playNames(text + 6))
      return 0;
    MessageBeep(MB_ICONASTERISK);
    return 16;
  }
  if (!strcmp(cmd, "/daily")) {
    load();
    initDaily();
    return download();
  }
  testing = strstr(cmd, "/verify") != 0;
  S cls = testing ? L"AesirCheck" : L"AesirRadarLocal1";
  HANDLE mutex = CreateMutex(0, FALSE, cls);
  if (GetLastError() == ERROR_ALREADY_EXISTS) {
    auto h = FindWindow(cls, 0);
    for (int i = 0; !h && i < 20; i++) {
      Sleep(50);
      h = FindWindow(cls, 0);
    }
    if (!h && !testing)
      MessageBox(nullptr,
                 L"Outra instância do Radar está iniciando. Aguarde alguns "
                 L"segundos e tente novamente.",
                 L"Aesir Radar " RADAR_VERSION, MB_ICONINFORMATION);
    if (h)
      PostMessage(h, WM_APP + 2, 0, 0);
    return 0;
  }
  load();
  initDaily();
  readAlarms();
  farmLoad();
  if (!testing) {
    Mobile::init();
    if (Mobile::activeKind(Mobile::PvP) || Mobile::activeKind(Mobile::Local))
      warn = true;
  }
  motion = !alarms.noMotion;
  autorun(false);
  taskbar = RegisterWindowMessage(L"TaskbarCreated");
  WNDCLASS wc = {};
  wc.lpszClassName = cls;
  wc.hInstance = a;
  wc.hIcon = LoadIcon(a, MAKEINTRESOURCE(1));
  if (!wc.hIcon)
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
  wc.hCursor = LoadCursor(0, IDC_ARROW);
  wc.lpfnWndProc = proc;
  RegisterClass(&wc);
  DWORD style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
  RECT r;
  SystemParametersInfo(SPI_GETWORKAREA, 0, &r, 0);
  limit = max(3, min(9, (r.bottom - r.top - 365) / row));
  height = max(Mobile::Height, top + 50 + limit * row);
  rail = r.right - r.left >= 1040 ? 190 : r.right - r.left >= 1000 ? 164 : 64;
  RECT q{0, 0, appWidth(), height};
  AdjustWindowRect(&q, style, 0);
  int width = q.right - q.left, hh = q.bottom - q.top;
  win = CreateWindow(cls, L"Aesir Radar", style, (r.right + r.left - width) / 2,
                     (r.top + r.bottom - hh) / 2, width, hh, 0, 0, a, 0);
  if (!win) {
    DWORD code = GetLastError();
    wchar_t str[150];
    wsprintf(
        str,
        L"Não foi possível criar a janela do Radar. Código do Windows %lu.",
        code);
    if (!testing)
      MessageBox(nullptr, str, L"Aesir Radar " RADAR_VERSION, MB_ICONERROR);
    return 18;
  }
  darkFrame(win);
  wc.lpszClassName = L"RadarAviso";
  wc.lpfnWndProc = toast;
  RegisterClass(&wc);
  pop = CreateWindowEx(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST,
                       wc.lpszClassName, L"Aviso Aesir", WS_POPUP, 0, 0, 382,
                       98, 0, 0, a, 0);
  wc.lpszClassName = L"RadarWorld";
  wc.lpfnWndProc = worldProc;
  RegisterClass(&wc);
  ni.hWnd = win;
  ni.uID = 1;
  ni.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
  ni.uCallbackMessage = WM_APP + 1;
  ni.hIcon = wc.hIcon;
  wcscpy(ni.szTip, L"Aesir Radar • Abrir agenda");
  if (strstr(cmd, "/openfarm")) {
    tab = 3;
    tabFrom = 3;
  }
  if (testing) {
    I sun = 20799LL * 86400;
    while (dow(sun / 86400) != 0)
      sun += 86400;
    if (next(base[7], sun) != sun + 86400 + 20 * 3600 ||
        next(base[2], sun + 86399) != sun + 86400 ||
        next(base[6], sun + 75599) != sun + 75600 || valid(L"24:00") ||
        !valid(L"00:00 23:59") || !win || !pop ||
        !FindResource(a, MAKEINTRESOURCE(20), RT_DIALOG))
      return 3;
    initFont();
    auto ed = CreateDialog(a, MAKEINTRESOURCE(20), win, dialog);
    if (!ed || !GetDlgItem(ed, 101) || draft.mask != p.e[0].days || !draft.na)
      return 5;
    DestroyWindow(ed);
    auto d = GetDC(win);
    dc = CreateCompatibleDC(d);
    BITMAPINFO bi = {};
    auto &b = bi.bmiHeader;
    b.biSize = 40;
    b.biWidth = appWidth();
    b.biHeight = height;
    b.biPlanes = 1;
    b.biBitCount = 32;
    void *bits;
    auto bitmap = CreateDIBSection(d, &bi, DIB_RGB_COLORS, &bits, 0, 0);
    SelectObject(dc, bitmap);
    if (strstr(cmd, "farm")) {
      tab = 3;
      if (readResponse())
        acceptFarm();
    }
    paint();
    GdiFlush();
    FILE *f = fopen("preview.bmp", "wb");
    if (!f)
      return 19;
    BITMAPFILEHEADER hdr = {0x4d42, DWORD(54 + appWidth() * height * 4), 0, 0,
                            54};
    fwrite(&hdr, 14, 1, f);
    fwrite(&b, 40, 1, f);
    fwrite(bits, 4, appWidth() * height, f);
    fclose(f);
    p.sound = 0;
    I tt = now();
    int minute = int(tt / 60 % 1440);
    int past = int(tt % 60);
    p.count = 1;
    p.e[0] = base[0];
    p.e[0].lead = 0;
    alarms.rows[0] = {};
    wsprintf(p.e[0].times, L"%02d:%02d", minute / 60, minute % 60);
    last = tt - past - 1;
    schedule(true);
    if (!IsWindowVisible(pop) || !wcsstr(msg, L"Babel"))
      return 7;
    ShowWindow(pop, SW_HIDE);
    schedule(true);
    if (IsWindowVisible(pop))
      return 8;
    return 0;
  }
  tray();
  Updates::init(strstr(cmd, "/updated") != nullptr);
  schedule(false);
  SetTimer(win, 52, 15000, 0);
  startFarm();
  initWorld();
  daily();
  if (!busy)
    scanVoices(true);
  if (!strstr(cmd, "/tray"))
    openWin();
  MSG m;
  while (GetMessage(&m, 0, 0, 0) > 0) {
    TranslateMessage(&m);
    DispatchMessage(&m);
  }
  freeFonts();
  if (inputFont)
    DeleteObject(inputFont);
  if (fieldBrush)
    DeleteObject(fieldBrush);
  if (titleHandle)
    RemoveFontMemResourceEx(titleHandle);
  CloseHandle(mutex);
  if (Updates::install)
    Updates::restart(Updates::paths, tab == 3 ? L"/openfarm" : L"");
  return 0;
}
