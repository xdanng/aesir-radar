constexpr int worldDone = WM_APP + 33, worldTimer = 33, rareW = 758,
              rareH = 554, perView = 7;
HWND world, flash;
bool tracking, bubbles, hasBaseline, busyWorld, worldError, pinned;
int pageStart, filterTier, dropHover, netFails, totalMatches;
I nextWorld, latestWorld, sinceWorld;
unsigned trackingGen, requestGen;
Response worldReply;
RareItem queueRare[50];
int pendingRare;
wchar_t prefsPath[MAX_PATH + 40];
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
  wsprintf(line, L"%s  •  %s", v.nick,
           v.source == 2 ? L"Roleta de boss"
           : v.source    ? L"Boss"
                         : L"Drop");
  txt(18, 48, 367, line, 15, v.tier == 2 ? gold : ice, 1);
  wsprintf(line, L"%s  •  %s", v.mob, v.map);
  txt(18, 76, 367, line, 13, muted);
}
int worldHit(int x, int y) {
  if (y >= 18 && y < 52 && x >= 556 && x < 734)
    return 1;
  if (y >= 75 && y < 107) {
    if (x >= 23 && x < 110)
      return 2;
    if (x >= 119 && x < 193)
      return 3;
    if (x >= 201 && x < 275)
      return 4;
    if (x >= 329 && x < 530)
      return 5;
    if (x >= 550 && x < 735)
      return 6;
  }
  if (y >= 509 && y < 543 && x >= 639 && x < 733)
    return x < 685 ? 7 : 8;
  return 0;
}
void paintWorld() {
  initFont();
  box(0, 0, rareW, rareH, bg);
  box(0, 0, rareW, 64, 0x0e1420);
  box(0, 0, 4, 64, crimson);
  title(23, 9, 312, L"Drops do servidor", 29);
  txt(264, 23, 278, L"Aesir Tale   /   Todos os jogadores", 14, muted);
  button(556, 18, 178, 34,
         tracking ? L"Monitoramento ativo" : L"Ativar monitoramento",
         tracking ? 1 : 2, dropHover == 1, 14);
  S filters[] = {L"Todos", L"80A", L"80B"};
  int pos[] = {23, 119, 201};
  for (int k = 0; k < 3; k++)
    button(pos[k], 75, k ? 74 : 87, 32, filters[k], filterTier == k ? 1 : 0,
           dropHover == k + 2);
  toggle(336, 81, bubbles);
  txt(383, 81, 153, L"Avisos na tela", 14, dropHover == 5 ? ink : muted, 1);
  toggle(558, 81, pinned);
  txt(605, 81, 141, L"Sempre no topo", 14, dropHover == 6 ? ink : muted, 1);
  box(0, 119, rareW, 31, 0x111827);
  int colX[] = {24, 133, 202, 429};
  S labels[] = {L"Brasília", L"Tipo", L"Item e jogador", L"Monstro e mapa"};
  for (int k = 0; k < 4; k++)
    txt(colX[k], 125, k == 1 ? 66 : 218, labels[k], 13, muted, 1);
  int indexes[50];
  totalMatches = 0;
  for (int i = 0; i < feed.count; i++)
    if (!filterTier || feed.rows[i].tier == filterTier)
      indexes[totalMatches++] = i;
  pageStart = max(0, min(pageStart, max(0, totalMatches - perView)));
  wchar_t a[160], time[24], date[24];
  for (int j = 0; j < perView && j + pageStart < totalMatches; j++) {
    auto &r = feed.rows[indexes[pageStart + j]];
    int y = 150 + j * 50;
    hm(r.time, time);
    dateLabel(r.time, date);
    txt(24, y + 5, 95, time, 15, ink, 1);
    txt(24, y + 26, 95, date, 12, muted);
    paintMedal(r, 133, y + 12);
    txt(202, y + 4, 216, r.item, 15, ink, 1);
    txt(202, y + 25, 216, r.nick, 13, ice);
    wsprintf(a, L"%s%s",
             r.source == 2 ? L"Roleta • "
             : r.source    ? L"Boss • "
                           : L"",
             *r.mob ? r.mob : L"—");
    txt(429, y + 4, 301, a, 14, r.source ? gold : ink, 1);
    txt(429, y + 25, 301, *r.map ? r.map : L"—", 13, muted);
    divider(22, y + 49, 713);
  }
  if (!totalMatches)
    txt(25, 280, 708,
        !tracking    ? L"Ative o monitoramento para consultar o servidor."
        : worldError ? L"Não foi possível atualizar. Nova tentativa automática."
        : !hasBaseline ? L"Consultando o servidor…"
                       : L"Nenhum item deste tipo nos últimos registros.",
        16, muted, 0, DT_CENTER);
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
  txt(24, 517, 425, a, 13, worldError ? gold : muted);
  wsprintf(a, L"%d–%d de %d", totalMatches ? pageStart + 1 : 0,
           min(totalMatches, pageStart + perView), totalMatches);
  txt(459, 516, 164, a, 14, ice, 1, DT_RIGHT);
  button(639, 509, 43, 34, L"▲", 0, dropHover == 7);
  button(690, 509, 43, 34, L"▼", 0, dropHover == 8);
}
void flashNext(bool popFirst) {
  if (popFirst && pendingRare) {
    --pendingRare;
    memmove(queueRare, queueRare + 1, pendingRare * sizeof(RareItem));
  }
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
  if (!flash)
    return;
  RECT r;
  SystemParametersInfo(SPI_GETWORKAREA, 0, &r, 0);
  SetWindowPos(flash, HWND_TOPMOST, r.right - 416, r.top + 24, 399, 112,
               SWP_NOACTIVATE | SWP_SHOWWINDOW);
  InvalidateRect(flash, 0, FALSE);
  SetTimer(flash, 1, 10000, 0);
}
void applyWorld(I t) {
  bool matched[50] = {};
  bool start = !pendingRare;
  if (hasBaseline && bubbles) {
    for (int j = incoming.count - 1; j >= 0; j--) {
      const auto &d = incoming.rows[j];
      if (d.time < sinceWorld || d.time < t - 600 || d.time > t + 90)
        continue;
      bool old = false;
      for (int k = 0; k < feed.count; k++)
        if (!matched[k] && sameRare(d, feed.rows[k])) {
          matched[k] = true;
          old = true;
          break;
        }
      if (!old && pendingRare < 50)
        queueRare[pendingRare++] = d;
    }
  }
  feed = incoming;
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
void startWorld(bool enable) {
  ++trackingGen;
  tracking = enable;
  nextWorld = 0;
  hasBaseline = false;
  sinceWorld = now();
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
  startWorld(GetPrivateProfileInt(L"Drops", L"Ativo", 0, prefsPath) != 0);
}
void saveWorld() {
  WritePrivateProfileString(L"Drops", L"Ativo", tracking ? L"1" : L"0",
                            prefsPath);
  WritePrivateProfileString(L"Drops", L"Popups", bubbles ? L"1" : L"0",
                            prefsPath);
}
LRESULT CALLBACK worldProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (m == WM_CREATE) {
    SetWindowLongPtr(h, GWLP_USERDATA,
                     (LONG_PTR)((CREATESTRUCT *)l)->lpCreateParams);
    return 0;
  }
  bool toast = GetWindowLongPtr(h, GWLP_USERDATA) != 0;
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
    if (m == WM_TIMER || m == WM_LBUTTONUP) {
      flashNext(true);
      return 0;
    }
    return DefWindowProc(h, m, w, l);
  }
  if (m == WM_CLOSE || (m == WM_KEYDOWN && w == VK_ESCAPE)) {
    ShowWindow(h, SW_HIDE);
    return 0;
  }
  if (m == WM_MOUSEWHEEL) {
    pageStart += GET_WHEEL_DELTA_WPARAM(w) > 0 ? -2 : 2;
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
    if (k == 1) {
      startWorld(!tracking);
      saveWorld();
    }
    if (k >= 2 && k <= 4) {
      filterTier = k - 2;
      pageStart = 0;
    }
    if (k == 5) {
      bubbles = !bubbles;
      if (!bubbles)
        clearNotifications();
      saveWorld();
    }
    if (k == 6) {
      pinned = !pinned;
      SetWindowPos(h, pinned ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0,
                   SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE);
    }
    if (k == 7 || k == 8)
      pageStart += k == 7 ? -perView : perView;
    updateWorld();
    return 0;
  }
  return DefWindowProc(h, m, w, l);
}
void showWorld() {
  if (!world) {
    DWORD style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT r{0, 0, rareW, rareH};
    AdjustWindowRect(&r, style, FALSE);
    world = CreateWindow(L"RadarWorld", L"Aesir Radar  •  Drops 80A e 80B",
                         style, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left,
                         r.bottom - r.top, 0, 0, app, 0);
    if (!world)
      return;
    darkFrame(world);
  }
  ShowWindow(world, SW_RESTORE);
  SetForegroundWindow(world);
  updateWorld();
}
