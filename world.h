constexpr int worldDone = WM_APP + 33, worldTimer = 33, rareW = 758,
              rareH = 554, perView = 5;
constexpr int dropRowsY = 236, dropRowHeight = 53;
HWND dropSearch;
wchar_t historyNick[48], suggestions[3][48];
int suggestionCount;
bool historyOpen;
RarePage snapshot;
struct HistoryGroup { int rows[50], count; } historyGroups[50];
int historyCount, historyTotal, historyExpanded = -1, historyOffset;
int historySize() {
  return historyCount + (historyExpanded < 0 ? 0 : historyGroups[historyExpanded].count);
}
// Both paint and hit testing use negative indices for detail rows.
int historyLine(int n) {
  if (historyExpanded < 0 || n <= historyExpanded) return n;
  auto &g = historyGroups[historyExpanded];
  int i = n - historyExpanded - 1;
  return i < g.count ? -1 - g.rows[i] : n - g.count;
}
void moveHistory(int delta) {
  historyOffset = max(0, min(historyOffset + delta, historySize() - 4));
}
void openHistory(S nick) {
  if (!*nick) return;
  wcscpy(historyNick, nick);
  snapshot = feed;
  historyOpen = true;
  historyExpanded = -1;
  historyOffset = historyCount = historyTotal = 0;
  for (int i = 0; i < snapshot.count; ++i) {
    auto &r = snapshot.rows[i];
    if (wcscmp(r.nick, nick) || (r.tier != 1 && r.tier != 2)) continue;
    bool duplicate = false;
    for (int j = 0; j < i; ++j)
      if (sameRare(r, snapshot.rows[j])) { duplicate = true; break; }
    if (duplicate) continue;
    int g = 0;
    for (; g < historyCount; ++g) {
      auto &item = snapshot.rows[historyGroups[g].rows[0]];
      if (item.tier == r.tier && !lstrcmpi(item.item, r.item)) break;
    }
    if (g == historyCount) historyGroups[historyCount++].count = 0;
    auto &group = historyGroups[g];
    group.rows[group.count++] = i;
    ++historyTotal;
  }
}
HBRUSH dropSearchBrush;
HFONT dropSearchFont;
wchar_t dropQuery[160];
HWND world, flash;
bool tracking, bubbles, hasBaseline, busyWorld, worldError, pinned;
int pageStart, filterTier, dropHover, netFails, totalMatches;
I nextWorld, latestWorld, sinceWorld;
unsigned trackingGen, requestGen;
Response worldReply;
RareItem queueRare[50];
int pendingRare;
wchar_t prefsPath[MAX_PATH + 40];
#include "wish.h"

#include "seen.h"
void showWorld();
void updateWorld() {
  if (world && IsWindowVisible(world) && !IsIconic(world))
    InvalidateRect(world, 0, FALSE);
}
void paintMedal(const RareItem &d, int x, int y) {
  bool high = d.tier == 2;
  box(x, y, 49, 26, high ? 0x422f1b : 0x1e364f, 7);
  txt(x, y + 3, 49, high ? L"80B" : L"80A", 14, high ? gold : ice, 1,
      DT_CENTER);
}
void paintFlash() {
  if (!pendingRare)
    return;
  auto &v = queueRare[0];
  box(0, 0, 399, 112, panel);
  box(0, 0, 4, 112, v.tier == 2 ? gold : ice);
  paintMedal(v, 17, 15);
  txt(78, 15, 281, v.item, 17, ink, 1);
  txt(361, 12, 30, L"×", 18, muted);
  wchar_t line[180];
  if (!queueIds[0])
    wcscpy(line, L"TESTE  •  Exemplo de aviso");
  else if (grouped[0])
    wsprintf(line, L"%s  •  mais %d drops recuperados", v.nick, grouped[0]);
  else
    wsprintf(line, L"%s  •  %s", v.nick,
             caughtUp[0]     ? L"Recuperado"
             : wanted(v)     ? L"★ Item marcado"
             : v.source == 2 ? L"Roleta de boss"
             : v.source      ? L"Boss"
                             : L"Drop");
  txt(18, 48, 367, line, 15, v.tier == 2 ? gold : ice, 1);
  wsprintf(line, L"%s  •  %s", v.mob, v.map);
  txt(18, 76, 367, line, 13, muted);
}
int worldHit(int x, int y) {
  if (!wishPanel && y >= 153 && y < 174 && x >= 300 && x < 732) {
    int i = (x - 300) / 144;
    if (i < suggestionCount) return 170 + i;
  }
  if (historyOpen && !wishPanel && x >= 330 && y >= 210 && y < 501) {
    if (y < 244 && x >= 666) return 100;
    if (y >= 465) return x >= 693 ? 102 : x >= 634 ? 101 : 0;
    if (y >= 301 && y < 461) {
      int n = historyOffset + (y - 301) / 40;
      if (n < historySize() && historyLine(n) >= 0) return 110 + historyLine(n);
    }
    return 0;
  }
  if (y >= 18 && y < 52 && x >= 556 && x < 734)
    return 1;
  if (y >= 74 && y < 108) {
    if (x >= 22 && x < 211)
      return 9;
    if (x >= 218 && x < 458)
      return 10;
    if (x >= 556 && x < 734)
      return 14;
  }
  if (wishPanel) {
    if (y >= 121 && y < 153) {
      if (x >= 23 && x < 93)
        return 11;
      if (x >= 99 && x < 169)
        return 12;
      if (x >= 175 && x < 308)
        return 13;
    }
    if (y >= 168 && y < 498 && x >= 22 && x < 735 && (x - 22) % 361 < 352 &&
        (y - 168) % 55 < 48) {
      int i = (y - 168) / 55 * 2 + (x - 22) / 361;
      if (wishPage * 12 + i < wishCount)
        return 20 + i;
    }
  } else {
    if (y >= 121 && y < 153) {
      if (x >= 23 && x < 110)
        return 2;
      if (x >= 119 && x < 193)
        return 3;
      if (x >= 201 && x < 275)
        return 4;
      if (x >= 292 && x < 536)
        return 5;
      if (x >= 550 && x < 735)
        return 6;
    }
    if (y >= 174 && y < 205 && x >= 631 && x < 734)
      return 15;
    if (y >= dropRowsY && y < dropRowsY + perView * dropRowHeight &&
        x >= 22 && x < 740) {
      int row = (y - dropRowsY) / dropRowHeight;
      if (pageStart + row < totalMatches)
        return (x >= 690 ? 40 : x >= 83 && x < 330 && (y - dropRowsY) % dropRowHeight >= 26 && *feed.rows[visibleDrops[pageStart + row]].nick ? 70 : 60) + row;
    }
  }
  if (y >= 509 && y < 543 && x >= 639 && x < 733)
    return x < 685 ? 7 : 8;
  return 0;
}
void dropDate(const RareItem &r, wchar_t *out) {
  if (!r.time) {
    wcscpy(out, L"Não informado");
    return;
  }
  ULARGE_INTEGER ticks;
  ticks.QuadPart = (r.time + 11644473600LL) * 10000000;
  FILETIME ft{ticks.LowPart, ticks.HighPart};
  SYSTEMTIME st{};
  FileTimeToSystemTime(&ft, &st);
  wsprintf(out, L"%02d/%02d/%04d", st.wDay, st.wMonth, st.wYear);
}
void dropDetails(HWND owner, const RareItem &r) {
  wchar_t date[40], time[16] = {};
  dropDate(r, date);
  if (r.time && !r.dateOnly)
    hm(r.time, time);
  auto value = [](S text) { return *text ? text : L"Não informado"; };
  wchar_t details[480];
  swprintf(details, 480, L"%ls (80%ls)\r\n\r\nPersonagem   %ls\r\nData   %ls%ls%ls\r\nMob   %ls\r\nMapa   %ls",
           r.item, r.tier == 1 ? L"A" : L"B", value(r.nick), date,
           *time ? L" às " : L"", time, value(r.mob), value(r.map));
  MessageBox(owner, details, L"Detalhes do drop", MB_OK);
}
void paintWorld() {
  initFont();
  box(0, 0, rareW, rareH, bg);
  box(0, 0, rareW, 64, 0x0e1420);
  box(0, 0, 4, 64, crimson);
  title(23, 9, 312, L"Drops do servidor", 29);
  wchar_t age[80];
  ageLabel(age);
  txt(268, 23, 280, age, 14, ice, 1);
  button(556, 18, 178, 34,
         tracking ? L"Monitoramento ativo" : L"Ativar monitoramento",
         tracking ? 1 : 2, dropHover == 1, 14);
  wchar_t a[160], time[24];
  button(22, 74, 189, 34, L"Drops gerais", !wishPanel, dropHover == 9);
  wsprintf(a, L"★  Itens com áudio  (%d)", wishes.n);
  button(218, 74, 240, 34, a, wishPanel, dropHover == 10);
  button(556, 74, 178, 34, L"Testar aviso", 0, dropHover == 14);
  if (wishPanel)
    wishlistView();
  else {
    S filters[] = {L"Todos", L"80A", L"80B"};
    int pos[] = {23, 119, 201};
    for (int k = 0; k < 3; k++)
      button(pos[k], 121, k ? 74 : 87, 32, filters[k], filterTier == k,
             dropHover == k + 2);
    toggle(301, 127, bubbles);
    txt(346, 127, 190, L"Avisos gerais na tela", 14,
        dropHover == 5 ? ink : muted, 1);
    toggle(558, 127, pinned);
    txt(605, 127, 141, L"Sempre no topo", 14, dropHover == 6 ? ink : muted, 1);
    txt(23, 153, 600, L"Buscar por nick, item, mob ou mapa", 13, ice, 1);
    box(22, 174, 601, 32, face, 7);
    button(631, 174, 103, 32, L"Limpar", 0, dropHover == 15);
    box(0, 212, rareW, 24, 0x111827);
    txt(24, 214, 306, L"Item / personagem", 13, muted, 1);
    txt(340, 214, 230, L"Mob / mapa", 13, muted, 1);
    txt(574, 214, 116, L"Data / Brasília", 13, muted, 1);
    txt(688, 214, 57, L"Áudio", 13, muted, 1, DT_CENTER);
    for (int j = 0; j < perView && j + pageStart < totalMatches; j++) {
      auto &r = feed.rows[visibleDrops[pageStart + j]];
      int y = dropRowsY + j * dropRowHeight;
      if (dropHover == 60 + j)
        box(22, y + 1, 716, dropRowHeight - 2, panel, 6);
      paintMedal(r, 24, y + 12);
      txt(83, y + 4, 247, r.item, 16, ink, 1);
      txt(83, y + 27, 247, *r.nick ? r.nick : L"Não informado", 14,
          *r.nick ? ice : muted);
      wchar_t stamp[40];
      dropDate(r, stamp);
      txt(574, y + 5, 114, stamp, 14, r.time ? ink : muted, 1);
      if (r.time && !r.dateOnly) {
        hm(r.time, time);
        txt(574, y + 27, 111, time, 13, muted);
      }
      wsprintf(a, L"%s%s",
               r.source == 2 ? L"Roleta • "
               : r.source    ? L"Boss • "
                             : L"",
               *r.mob ? r.mob : L"Não informado");
      txt(340, y + 5, 224, a, 14, *r.mob ? (r.source ? gold : ink) : muted, 1);
      txt(340, y + 27, 224, *r.map ? r.map : L"Não informado", 13, muted);
      bool selected = wanted(r);
      txt(695, y + 10, 43, selected ? L"★" : L"☆", 21,
          selected || dropHover == 40 + j ? gold : muted, 0, DT_CENTER,
          L"Segoe UI Symbol");
      divider(22, y + dropRowHeight - 1, 713);
    }
    if (!totalMatches)
      txt(25, 280, 708,
          *dropQuery ? L"Nenhum drop encontrado. Use Limpar para remover a busca."
          : !tracking ? L"Ative o monitoramento para consultar o servidor."
          : worldError
              ? L"Não foi possível atualizar. Nova tentativa automática."
          : !hasBaseline ? L"Consultando o servidor…"
                         : L"Nenhum item deste tipo nos últimos registros.",
          16, muted, 0, DT_CENTER);
  }
  suggestionCount = 0;
  if (!wishPanel && *dropQuery) {
    for (int i = 0; i < totalMatches && suggestionCount < 3; ++i) {
      S nick = feed.rows[visibleDrops[i]].nick;
      if (!*nick) continue;
      int k = 0;
      while (k < suggestionCount && wcscmp(suggestions[k], nick)) ++k;
      if (k != suggestionCount) continue;
      wcscpy(suggestions[suggestionCount++], nick);
      button(300 + k * 144, 153, 140, 20, nick, false, dropHover == 170 + k, 12);
    }
  }
  if (historyOpen && !wishPanel) {
    box(330, 210, 428, 291, panel, 8);
    txt(343, 215, 228, historyNick, 18, ice, 1);
    wchar_t line[180];
    wsprintf(line, L"%d drops", historyTotal);
    txt(575, 218, 90, line, 14, ink, 1);
    button(666, 214, 77, 28, L"Fechar", false, dropHover == 100, 13);
    txt(343, 243, 395, L"Histórico registrado pelo Radar", 14, gold, 1);
    int lo = -1, hi = -1;
    for (int g = 0; g < historyCount; ++g)
      for (int j = 0; j < historyGroups[g].count; ++j) {
        int i = historyGroups[g].rows[j];
        I t = snapshot.rows[i].time;
        if (!t) continue;
        if (lo < 0 || t < snapshot.rows[lo].time) lo = i;
        if (hi < 0 || t > snapshot.rows[hi].time) hi = i;
      }
    auto stamp = [](const RareItem &r, wchar_t *out) {
      dropDate(r, out);
      if (r.time && !r.dateOnly) {
        wchar_t clock[16]; hm(r.time, clock);
        wcscat(out, L" "); wcscat(out, clock);
      }
    };
    if (lo >= 0) {
      wchar_t begin[48], end[48];
      stamp(snapshot.rows[lo], begin); stamp(snapshot.rows[hi], end);
      wsprintf(line, L"Datas disponíveis: %s – %s", begin, end);
    } else wcscpy(line, L"Período: Não informado");
    txt(343, 267, 400, line, 13, muted);
    if (!historyTotal) txt(343, 310, 390, L"Nenhum drop registrado.", 14, muted);
    for (int j = 0; j < 4 && historyOffset + j < historySize(); ++j) {
      int g = historyLine(historyOffset + j), y = 301 + j * 40;
      if (g >= 0) {
        auto &group = historyGroups[g];
        auto &r = snapshot.rows[group.rows[0]];
        box(340, y, 405, 37, dropHover == 110 + g ? bg : face, 6);
        txt(349, y + 7, 20, g == historyExpanded ? L"−" : L"+", 16, ice);
        txt(372, y + 8, 273, *r.item ? r.item : L"Não informado", 14, ink, 1);
        wsprintf(line, L"80%c   ×%d", r.tier == 1 ? 'A' : 'B', group.count);
        txt(650, y + 8, 90, line, 14, gold, 1);
      } else {
        auto &r = snapshot.rows[-1 - g];
        stamp(r, line);
        txt(350, y, 150, line, 13, ink);
        txt(505, y, 230, *r.mob ? r.mob : L"Não informado", 13, ice);
        txt(350, y + 18, 388, *r.map ? r.map : L"Não informado", 13, muted);
      }
    }
    txt(343, 471, 284, L"Recorte ao abrir • até 50 registros", 13, muted);
    button(634, 465, 53, 30, L"↑", false, dropHover == 101);
    button(693, 465, 53, 30, L"↓", false, dropHover == 102);
  }
  divider(0, 501, rareW);
  hm(latestWorld, time);
  if (!tracking)
    wcscpy(a, L"Pausado • histórico mantido nesta janela");
  else if (worldError || now() < blockUntil)
    wcscpy(a, L"Sem atualização • nova tentativa automática");
  else if (!latestWorld)
    wcscpy(a, L"Buscando registros…");
  else
    wsprintf(a, L"Atualizado às %s:%02d  •  Consulta a cada 30 s", time,
             int(latestWorld % 60));
  if (wishPanel) {
    if (!wishes.n)
      wcscpy(a, L"Teste visual sem estrelas. Voz HD gerada online pelo nome do "
                L"item.");
    else {
      auto &pick = wishes.items[wishes.n - 1];
      wchar_t line[64] = {};
      dropPhrase(pick, line);
      VoiceKey v(line);
      S status = !p.sound       ? L"Sem som"
                 : p.sound == 2 ? L"Som do Windows"
                 : v.ready()    ? L"Voz HD"
                 : synthProcess ? L"Gerando voz HD…"
                                : L"Voz do Windows";
      swprintf(a, 160, L"Teste  •  %.34ls (80%ls)  •  %ls", pick.name,
               pick.tier == 1 ? L"A" : L"B", status);
    }
  }
  if (saveFailed)
    wcscpy(a, L"Falha ao salvar o histórico. Nova tentativa automática.");
  if(dropCatalog.dirty||dropCatalog.failed)wcscpy(a,L"Não foi possível salvar o catálogo completo neste PC.");
  txt(24, 517, 471, a, 13,
      dropCatalog.dirty||dropCatalog.failed||saveFailed || (!wishPanel && worldError) ? gold : muted);
  if (wishPanel)
    wsprintf(a, L"Página %d de %d", wishPage + 1,
             max(1, (wishCount + 11) / 12));
  else
    wsprintf(a, L"%d–%d de %d", totalMatches ? pageStart + 1 : 0,
             min(totalMatches, pageStart + perView), totalMatches);
  txt(459, 516, 164, a, 14, ice, 1, DT_RIGHT);
  button(639, 509, 43, 34, L"▲", 0, dropHover == 7);
  button(690, 509, 43, 34, L"▼", 0, dropHover == 8);
}
void flashNext(bool popFirst) {
  if (popFirst)
    shiftQueue();
  while (pendingRare && queueIds[0] && !bubbles && !wanted(queueRare[0])) {
    markSeen(queueIds[0]);
    shiftQueue();
  }
  flushSeen();
  if (!pendingRare) {
    if (flash) {
      KillTimer(flash, 1);
      ShowWindow(flash, SW_HIDE);
    }
    return;
  }
  if (!flash)
    flash = CreateWindowEx(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE,
                           L"RadarWorld", L"Drop do servidor", WS_POPUP, 0, 0,
                           399, 112, 0, 0, app, (LPVOID)1);
  if (!flash) {
    pendingRare = 0;
    return;
  }
  RECT r;
  SystemParametersInfo(SPI_GETWORKAREA, 0, &r, 0);
  SetWindowPos(flash, HWND_TOPMOST, r.right - 416, r.top + 24, 399, 112,
               SWP_NOACTIVATE | SWP_SHOWWINDOW);
  InvalidateRect(flash, 0, FALSE);
  SetTimer(flash, 1, 10000, 0);
  markSeen(queueIds[0]);
  flushSeen();
  int k = findWish(queueRare[0].item, queueRare[0].tier);
  if (k >= 0) {
    wchar_t phrase[64] = {};
    dropPhrase(wishes.items[k], phrase);
#ifdef TEST_NOTIFY
    ++spoken;
    wcscpy(testPhrase, phrase);
#else
    announce(phrase);
#endif
  }
}
void applyWorld(I t) {
  bool start = !pendingRare;
  dropCatalog.observe(incoming);
  buildOptions();
  collectDrops(t);
  feed = incoming;
  indexDrops();
  latestWorld = t;
  hasBaseline = true;
  worldError = false;
  netFails = 0;
  if (start && pendingRare)
    flashNext(false);
}
DWORD WINAPI worldFetch(void *) {
  int err = fetchFarm(false, worldReply, true);
  PostMessage(win, worldDone, err, 0);
  return 0;
}
void worldTick() {
  I t = now();
  if (tracking && world && IsWindowVisible(world) && !IsIconic(world) &&
      t < blockUntil)
    updateWorld();
  if (!tracking || busyWorld || t < nextWorld || t < blockUntil)
    return;
  requestGen = trackingGen;
  incoming.valid = false;
  worldReply.retry = 0;
  nextWorld = t + 30;
  busyWorld = QueueUserWorkItem(worldFetch, 0, WT_EXECUTEDEFAULT) != 0;
  if (!busyWorld) {
    worldError = true;
    updateWorld();
  }
}
void worldResult(int err) {
  busyWorld = false;
  if (!tracking || requestGen != trackingGen) {
    worldTick();
    return;
  }
  if (!err && incoming.valid)
    applyWorld(now());
  else {
    worldError = true;
    netFails = min(4, netFails + 1);
    nextWorld = now() + (30 << netFails);
    if (worldReply.retry)
      blockUntil = max(blockUntil, now() + worldReply.retry);
  }
  updateWorld();
}
void clearNotifications() {
  pendingRare = 0;
  flashNext(false);
}
void startWorld(bool enable, bool resume = false) {
  ++trackingGen;
  tracking = enable;
  nextWorld = 0;
  sinceWorld = now();
  hasBaseline = false;
  if (enable && resume)
    restoreSeen();
  else {
    resetSeen();
    if (*seenPath)
      DeleteFile(seenPath);
  }
  worldError = false;
  netFails = 0;
  KillTimer(win, worldTimer);
  if (enable) {
    worldTick();
    SetTimer(win, worldTimer, 30000, 0);
  } else
    clearNotifications();
  updateWorld();
}
void initWorld() {
  wsprintf(prefsPath, L"%s\\Servidor.ini", dataRoot);
  bubbles = GetPrivateProfileInt(L"Drops", L"Popups", 1, prefsPath) != 0;
  loadWishes();
  int defaultActive = 0;
  startWorld(
      GetPrivateProfileInt(L"Drops", L"Ativo", defaultActive, prefsPath) != 0,
      true);
}
void saveWorld() {
  WritePrivateProfileString(L"Drops", L"Ativo", tracking ? L"1" : L"0",
                            prefsPath);
  WritePrivateProfileString(L"Drops", L"Popups", bubbles ? L"1" : L"0",
                            prefsPath);
}
LRESULT CALLBACK dropSearchProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  auto original = reinterpret_cast<WNDPROC>(GetWindowLongPtr(h, GWLP_USERDATA));
  if (m == WM_MOUSEWHEEL)
    return SendMessage(GetParent(h), m, w, l);
  if (m == WM_KEYDOWN && w == 'A' && GetKeyState(VK_CONTROL) < 0) {
    SendMessage(h, EM_SETSEL, 0, -1);
    return 0;
  }
  if (m == WM_KEYDOWN && w == VK_ESCAPE) {
    if (*dropQuery) SetWindowText(h, L"");
    else SetFocus(GetParent(h));
    return 0;
  }
  return CallWindowProc(original, h, m, w, l);
}
LRESULT CALLBACK worldProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (m == WM_CREATE) {
    SetWindowLongPtr(h, GWLP_USERDATA,
                     (LONG_PTR)((CREATESTRUCT *)l)->lpCreateParams);
    if (!GetWindowLongPtr(h, GWLP_USERDATA)) {
      dropSearch = CreateWindowEx(0, L"EDIT", dropQuery,
          WS_CHILD | (wishPanel ? 0 : WS_VISIBLE) | WS_TABSTOP | ES_AUTOHSCROLL,
          34, 178, 579, 22, h, (HMENU)101, app, nullptr);
      if (dropSearch) {
        dropSearchFont = CreateFont(-16, 0, 0, 0, FW_NORMAL, 0, 0, 0,
                                    DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
        SendMessage(dropSearch, WM_SETFONT,
                    (WPARAM)(dropSearchFont ? dropSearchFont : GetStockObject(DEFAULT_GUI_FONT)), FALSE);
        SendMessage(dropSearch, EM_SETLIMITTEXT, 159, 0);

        auto original = SetWindowLongPtr(dropSearch, GWLP_WNDPROC, (LONG_PTR)dropSearchProc);
        SetWindowLongPtr(dropSearch, GWLP_USERDATA, original);
      }
    }
    return 0;
  }
  bool toast = GetWindowLongPtr(h, GWLP_USERDATA) != 0;
  if (!toast && m == WM_COMMAND && (HWND)l == dropSearch && HIWORD(w) == EN_CHANGE) {
    GetWindowText(dropSearch, dropQuery, 160);
    indexDrops();
    historyOpen = false;
    RECT history{0, 153, rareW, rareH};
    InvalidateRect(h, &history, FALSE);
    return 0;
  }
  if (!toast && m == WM_CTLCOLOREDIT && (HWND)l == dropSearch) {
    auto target = (HDC)w;
    SetTextColor(target, col(ink));
    SetBkColor(target, col(face));
    if (!dropSearchBrush) dropSearchBrush = CreateSolidBrush(col(face));
    return (LRESULT)dropSearchBrush;
  }
  if (!toast && m == WM_DESTROY) {
    if (dropSearchBrush) DeleteObject(dropSearchBrush);
    dropSearchBrush = nullptr;
    if (dropSearchFont) DeleteObject(dropSearchFont);
    dropSearchFont = nullptr;
    dropSearch = nullptr;
  }
  if (m == WM_ERASEBKGND)
    return 1;
  if (m == WM_PAINT) {
    PAINTSTRUCT ps;
    HDC draw = BeginPaint(h, &ps);
    auto saved = dc;
    dc = CreateCompatibleDC(draw);
    int width = toast ? 399 : rareW, ht = toast ? 112 : rareH;
    auto b = CreateCompatibleBitmap(draw, width, ht);
    auto o = SelectObject(dc, b);
    if (toast)
      paintFlash();
    else
      paintWorld();
    BitBlt(draw, 0, 0, width, ht, dc, 0, 0, SRCCOPY);
    SelectObject(dc, o);
    DeleteObject(b);
    DeleteDC(dc);
    dc = saved;
    EndPaint(h, &ps);
    return 0;
  }
  if (toast) {
    if (m == WM_CLOSE) {
      flashNext(true);
      return 0;
    }
    if (m == WM_TIMER || m == WM_LBUTTONUP) {
      flashNext(true);
      return 0;
    }
    return DefWindowProc(h, m, w, l);
  }
  if (historyOpen && m == WM_KEYDOWN && w == VK_ESCAPE) {
    historyOpen = false; updateWorld(); return 0;
  }
  if (m == WM_CLOSE || (m == WM_KEYDOWN && w == VK_ESCAPE)) {
    if(GetParent(h)==win)PostMessage(win,WM_KEYDOWN,VK_ESCAPE,0);
    else ShowWindow(h, SW_HIDE);
    return 0;
  }
  if (m == WM_MOUSEWHEEL) {
    if (historyOpen && !wishPanel) moveHistory(GET_WHEEL_DELTA_WPARAM(w) > 0 ? -1 : 1);
    else if (wishPanel)
      wishPage = max(0, min(wishPage + (GET_WHEEL_DELTA_WPARAM(w) > 0 ? -1 : 1),
                            max(0, (wishCount - 1) / 12)));
    else {
      pageStart += GET_WHEEL_DELTA_WPARAM(w) > 0 ? -2 : 2;
      indexDrops();
    }
    updateWorld();
    return 0;
  }
  if (m == WM_MOUSEMOVE || m == WM_MOUSELEAVE) {
    int k = m == WM_MOUSELEAVE ? 0 : worldHit(GET_X_LPARAM(l), GET_Y_LPARAM(l));
    if (k != dropHover) {
      dropHover = k;
      TRACKMOUSEEVENT tr{sizeof(tr), TME_LEAVE, h, 0};
      TrackMouseEvent(&tr);
      updateWorld();
    }
    SetCursor(LoadCursor(0, k ? IDC_HAND : IDC_ARROW));
    return 0;
  }
  if (m == WM_LBUTTONUP) {
    int k = worldHit(GET_X_LPARAM(l), GET_Y_LPARAM(l));
    if (k == 100) historyOpen = false;
    if (k == 101 || k == 102) moveHistory(k == 101 ? -4 : 4);
    if (k >= 70 && k < 70 + perView)
      openHistory(feed.rows[visibleDrops[pageStart + k - 70]].nick);
    if (k >= 170 && k < 170 + suggestionCount) openHistory(suggestions[k - 170]);
    if (k >= 110 && k < 110 + historyCount) {
      int g = k - 110;
      historyExpanded = historyExpanded == g ? -1 : g;
      historyOffset = g;
      moveHistory(0);
    }
    if (k >= 70) SetFocus(h);
    if (k == 7 || k == 8 || (k >= 2 && k <= 4) || k == 10) historyOpen = false;
    if (k == 1) {
      startWorld(!tracking);
      saveWorld();
      if (tracking)
        scanVoices(true);
    }
    if (k >= 2 && k <= 4) {
      filterTier = k - 2;
      pageStart = 0;
    }
    if (k == 5) {
      bubbles = !bubbles;
      if (!bubbles && pendingRare && !wanted(queueRare[0]))
        flashNext(true);
      saveWorld();
    }
    if (k == 6) {
      pinned = !pinned;
      SetWindowPos(GetParent(h)==win?win:h, pinned ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0,
                   SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE);
    }
    if (k == 7 || k == 8) {
      if (wishPanel)
        wishPage += k == 7 ? -1 : 1;
      else
        pageStart += k == 7 ? -perView : perView;
    }
    if (k == 9 || k == 10) {
      wishPanel = k == 10;
      if (dropSearch)
        ShowWindow(dropSearch, wishPanel ? SW_HIDE : SW_SHOWNA);
    }
    if (k == 15 && dropSearch) {
      SetWindowText(dropSearch, L"");
      SetFocus(dropSearch);
    }
    if (k >= 60 && k < 60 + perView && pageStart + k - 60 < totalMatches)
      dropDetails(h, feed.rows[visibleDrops[pageStart + k - 60]]);
    if (k >= 11 && k <= 13) {
      wishFilter = k == 13 ? 0 : k - 10;
      wishPage = 0;
    }
    if (k >= 20 && k < 32 && wishPage >= 0 &&
        wishPage * 12 + k - 20 < wishCount) {
      auto &item = options[wishPage * 12 + k - 20];
      chooseWish(item.name, item.tier);
    }
    if (k >= 40 && k < 40 + perView && pageStart >= 0 &&
        pageStart + k - 40 < totalMatches) {
      auto &item = feed.rows[visibleDrops[pageStart + k - 40]];
      chooseWish(item.item, item.tier);
    }
    if (k == 14) {
      RareItem demo = {};
      demo.time = now();
      wcscpy(demo.map, L"Prévia local");
      wcscpy(demo.mob, L"Sem registro no histórico");
      if (wishes.n) {
        auto &pick = wishes.items[wishes.n - 1];
        wcscpy(demo.item, pick.name);
        demo.tier = pick.tier;
      } else {
        wcscpy(demo.item, L"Exemplo sem áudio");
        demo.tier = 1;
      }
      if (pendingRare && queueIds[0] == 0)
        flashNext(true);
      bool start = !pendingRare;
      if (enqueueDrop(demo, 0, false) && start)
        flashNext(false);
    }
    if (wishPanel)
      buildOptions();
    else
      indexDrops();
    updateWorld();
    return 0;
  }
  return DefWindowProc(h, m, w, l);
}
void showWorld() {
  if (!world) {
    DWORD style = WS_CHILD | WS_CLIPCHILDREN;
    RECT r{0,0,rareW,rareH};
    world = CreateWindow(L"RadarWorld",
                         L"Aesir Radar  •  Drops 80A e 80B"
                         ,
                         style, rail+24, 0, rareW, rareH, win, 0, app, 0);
    if (!world)
      return;
    darkFrame(world);
  }
  SetWindowPos(world, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
  updateWorld();
}
