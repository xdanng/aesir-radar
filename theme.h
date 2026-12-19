constexpr int panel = 0x131927, face = 0x1a2232, crimson = 0xe21c33,
              hot = 0xff5062, ice = 0x8ec1f0;
S titleFont = L"Grenze Gotisch";
bool motion = true;
int sliding = -1, phase = 0;
bool slideOn;
HANDLE titleHandle;
void darkFrame(HWND h) {
  static auto lib =
      LoadLibraryEx(L"dwmapi.dll", 0, LOAD_LIBRARY_SEARCH_SYSTEM32);
  using SetAttr = HRESULT(WINAPI *)(HWND, DWORD, LPCVOID, DWORD);
  static auto fun =
      lib ? (SetAttr)GetProcAddress(lib, "DwmSetWindowAttribute") : nullptr;
  if (fun) {
    int yes = 1;
    fun(h, 20, &yes, 4);
    DWORD dark = col(0x080a11);
    fun(h, 35, &dark, 4);
  }
}
void initFont() {
  if (titleHandle)
    return;
  auto r = FindResource(app, MAKEINTRESOURCE(72), RT_RCDATA);
  if (r) {
    DWORD n;
    titleHandle = AddFontMemResourceEx(LockResource(LoadResource(app, r)),
                                       SizeofResource(app, r), 0, &n);
  }
}
void picture(int resource, int x, int y, int w, int h, int sw, int sh) {
  auto bmp = LoadBitmap(app, MAKEINTRESOURCE(resource));
  if (!bmp)
    return;
  auto mem = CreateCompatibleDC(dc);
  auto old = SelectObject(mem, bmp);
  if (w == sw && h == sh)
    BitBlt(dc, x, y, w, h, mem, 0, 0, SRCCOPY);
  else {
    SetStretchBltMode(dc, HALFTONE);
    SetBrushOrgEx(dc, 0, 0, nullptr);
    StretchBlt(dc, x, y, w, h, mem, 0, 0, sw, sh, SRCCOPY);
  }
  SelectObject(mem, old);
  DeleteDC(mem);
  DeleteObject(bmp);
}
void glyph(int x, int y, int sz, S text, int color) {
  txt(x, y, sz + 6, text, sz, color, 0, DT_CENTER, L"Segoe MDL2 Assets");
}
void toggle(int x, int y, bool enabled, int i = -2) {
  int shift = enabled ? 17 : 0;
  if (sliding == i)
    shift = slideOn ? phase : 17 - phase;
  box(x, y, 37, 20, enabled ? crimson : 0x323a49, 20);
  box(x + 3 + shift, y + 3, 14, 14, enabled ? ink : muted, 14);
}
void button(int x, int y, int w, int h, S s, int kind, bool over = false,
            int size = 14) {
  int c = kind == 2   ? (over ? 0xfb3046 : 0xcd1730)
          : kind == 1 ? (over ? 0x345875 : 0x1c3955)
          : over      ? 0x263248
          : kind == 3 ? bg
                      : face;
  if (kind == 1) {
    box(x, y, w, h, 0x5984a9, 9);
    box(x + 1, y + 1, w - 2, h - 2, c, 7);
  } else
    box(x, y, w, h, c, 9);
  txt(x + 2, y + (h - size - 4) / 2, w - 4, s, size,
      kind == 1            ? 0xbce0ff
      : kind == 3 && !over ? muted
                           : ink,
      1, DT_CENTER);
}
void divider(int x, int y, int w) { box(x, y, w, 1, linec); }
void title(int x, int y, int width, S s, int size) {
  txt(x, y, width, s, size, ink, 0, 0, titleHandle ? titleFont : L"Georgia");
}
void lineDiamond(int x, int y, int c) {
  for (int i = -4; i <= 4; i++)
    box(x - 4 + abs(i), y + i, 9 - abs(i) * 2, 1, c);
}
void btn(int id, int x, int y, int w, S s, bool active = false) {
  button(x, y, w, 33, s, active ? 2 : 3, hover == id);
}
#include "farmui.h"
#include "menu.h"
void countdown(I t) {
  wchar_t a[40];
  int n = int(due[first] - t);
  if (n < 0)
    n = 0;
  wsprintf(a, L"%02d:%02d:%02d", n / 3600, n / 60 % 60, n % 60);
  txt(586, 98, 202, a, 37, gold, 1, DT_RIGHT, L"Segoe UI");
}
void banner(I t) {
  box(0, 64, W, 126, 0x0d111b);
  int art = first >= 0 && first < 6 && first != 2 ? first : 6;
  picture(60 + art, 210, 64, 394, 126, 394, 126);
  divider(0, 64, W);
  divider(0, 189, W);
  // Engraved rule around the encounter portrait.
  for(int side=0;side<2;side++){
    int yy=side?188:65;
    box(0,yy,818,1,0x5a4936);
    box(24,yy,100,1,gold);box(694,yy,100,1,gold);
    lineDiamond(130,yy,gold);lineDiamond(688,yy,gold);
  }
  if (first < 0) {
    title(28, 93, 300, num ? L"Alertas desligados" : L"Sem eventos", 32);
    return;
  }
  lineDiamond(32,96,gold);
  txt(46, 86, 225, boss(first) ? L"Próximo boss" : L"Próximo evento", 14, ice, 1);
  title(26, 101, 296, p.e[first].name, 33);
  S desc = first == 8 && !sameHours(p.e[first],base[8]) ? L"Hellsgate" : first == 6 && wcscmp(p.e[first].times, base[6].times)
               ? L"Team Death Match"
           : *cache.site[first].map ? cache.site[first].map
           : first >= BEGIN_BOSS    ? L"Boss do Aesir"
           : first < 9              ? loc[first]
                                    : L"Evento personalizado";
  txt(28, 144, 299, desc, 14, muted);
  I alarm=0;
  for(int k=0;k<16;k++){
    int lead=offsetAt(first,k);if(lead<0)break;
    I at=due[first]-60LL*lead;
    if(at>t&&(!alarm||at<alarm))alarm=at;
  }
  wchar_t note[84];
  if(alarm)wsprintf(note,L"Aviso %s às %02d:%02d",alarm/86400==t/86400?L"hoje":days[dow(alarm/86400)],int(alarm/3600%24),int(alarm/60%60));
  else wcscpy(note,L"Último aviso já passou");
  txt(28,164,296,note,13,gold,1);
  txt(585, 81, 201, L"Tempo até o início", 13, ice, 1, DT_RIGHT);
  countdown(t);
  wchar_t a[120];
  wsprintf(a, L"%s às %02d:%02d   •   Brasília",
           due[first] / 86400 == t / 86400 ? L"Hoje"
                                           : days[dow(due[first] / 86400)],
           int(due[first] / 3600 % 24), int(due[first] / 60 % 60));
  txt(550, 150, 237, a, 14, ink, 0, DT_RIGHT);
}
void rowPaint(int j, I t) {
  int i = order[j + scroll], y = top + j * row;
  auto &e = p.e[i];
  bool over = hover == 100 + i * 2 || hover == 101 + i * 2;
  box(12, y, W - 24, row - 1, over ? 0x1c2838 : i==first ? 0x181b23 : bg, 7);
  if (over)
    box(13, y + 9, 3, row - 18, crimson, 2);
  divider(24, y + row - 1, W - 48);
  if(i==first)lineDiamond(19,y+26,gold);
  icon(i,26,y+7,39);
  txt(80, y + 4, 205, e.name, 16, e.on ? ink : muted, 1);
  S r = e.days == 127  ? L"Todos os dias"
        : e.days == 62 ? L"Dias úteis"
        : e.days == 65 ? L"Fim de semana"
        : e.days == 42 ? L"Seg, qua e sex"
                       : L"Semanal";
  wchar_t a[230];
  wsprintf(a, L"%s%s", r,
           tracked(i) && manual[i]                     ? L"  •  Manual"
           : i == 8 && sameHours(e, base[8])             ? L"  •  Portão 21:55"
           : i == 6 && !wcscmp(e.times, base[6].times) ? L"  •  Inscrição 20:58"
                                                       : L"");
  txt(80, y + 27, 210, a, 13, i == 8 ? gold : muted);
  wsprintf(a, L"%s %02d:%02d",
           due[i] / 86400 == t / 86400 ? L"Hoje" : days[dow(due[i] / 86400)],
           int(due[i] / 3600 % 24), int(due[i] / 60 % 60));
  txt(303, y + 16, 106, a, 15, e.on ? ice : muted, 1);
  wchar_t times[144];wcscpy(times,e.times);
  int count=0;for(S a=e.times;*a;a++)if(*a==L':')count++;
  if(count>4){
    I stamp=t;
    for(int k=0;k<3;k++){
      stamp=next(e,stamp);
      wsprintf(times+6*k,L"%02d:%02d ",int(stamp/3600%24),int(stamp/60%60));
    }
    wsprintf(times+18,L" +%d",count-3);
  }
  txt(420,y+17,191,times,13,muted);
  formatOffsets(i, a, true);
  txt(615, y + 17, 127, e.on ? a : L"Desligado", 13, e.on ? ink : muted, 0,
      DT_CENTER);
  toggle(753, y + 17, e.on, i);
}
void paint() {
  initFont();
  I t = now();
  sort(t);
  sidebar();
  SetViewportOrgEx(dc, rail, 0, 0);
  box(0, 0, W, height, bg);
  if(tab>=4){SetViewportOrgEx(dc,0,0,0);return;}
  wchar_t status[90] = {};
  title(25, 12, 278, menuItems[tab].caption, 32);
  if (!*status) {
    if (tab == 3)
      wsprintf(status, L"%d %s", names.n,
               names.n == 1 ? L"personagem" : L"personagens");
    else
      dailyLabel(status);
    if (synthProcess)
      wcscpy(status, L"Gerando voz…");
  }
  txt(203,23,277,status,13,failed&&tab!=3?gold:muted,0,DT_RIGHT);
  S soundLabels[]={L"Sem som",L"Tempo e nome",L"Som do Windows",L"Só o nome"};
  button(497,14,129,36,soundLabels[p.sound],0,hover==11,13);
  button(640, 14, 156, 36, tab == 3 ? L"Personagens" : L"+ Novo evento", 2,
         hover == (tab == 3 ? 23 : 9), 15);
  if (tab == 3)
    farmCards();
  else
    banner(t);
  if (tab == 3) {
    if (names.n) {
      txt(24, 201, 228, names.a[selected], 19, ink, 1);
      txt(258, 204, 124, L"Avisos de morte", 14, muted, 1, DT_RIGHT);
      for (int k = 0; k < 2; k++) {
        int x = k ? 487 : 389, width = k ? 139 : 92;
        bool enabled = deathNotices & (k ? logNotice : pvpNotice);
        box(x, 196, width, 34, hover == 36+k ? 0x29384e : panel, 8);
        toggle(x + 8, 203, enabled);
        txt(x + 52, 203, width - 54, k ? L"Mobs / log" : L"PvP",
            14, enabled ? ink : muted, 1);
      }
    }
    if (names.n > 3) {
      wchar_t page[48];
      wsprintf(page, L"%d / %d", selected / 3 + 1, (names.n + 2) / 3);
      button(638, 196, 40, 34, L"‹", 0, hover == 34, 21);
      txt(678, 204, 77, page, 14, ice, 1, DT_CENTER);
      button(755, 196, 40, 34, L"›", 0, hover == 35, 21);
    }
    divider(22, 235, W - 44);
    farmPage();
    SetViewportOrgEx(dc, 0, 0, 0);
    return;
  }
  box(0, 190, W, 42, 0x101723);
  txt(26, 202, 210, L"Evento", 13, muted, 1);
  txt(303, 202, 110, L"Próximo início", 13, muted, 1);
  txt(420, 202, 165, L"Horários", 13, muted, 1);
  txt(615, 202, 127, L"Avisos", 13, muted, 1, DT_CENTER);
  glyph(761, 204, 14, L"\xEA8F", muted);
  for (int j = 0; j < limit && j + scroll < num; j++)
    rowPaint(j, t);
  if (!num)
    txt(10, top + 40, W - 20, L"Nenhum evento nesta categoria", 16, muted, 0,
        DT_CENTER);
  int y = height - 50;
  divider(0, y, W);
  toggle(24, y + 15, startup);
  txt(73, y + 15, 223, L"Iniciar com o Windows", 14, hover == 4 ? ink : muted);
  wsprintf(status, L"%d–%d de %d", num ? scroll + 1 : 0,
           min(num, scroll + limit), num);
  txt(555, y + 15, 133, status, 14, muted, 0, DT_RIGHT);
  btn(5, 703, y + 8, 40, L"▲");
  btn(6, 750, y + 8, 40, L"▼");
  SetViewportOrgEx(dc, 0, 0, 0);
}
