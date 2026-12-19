void autorun(bool);
void openSettings();
constexpr int EW = 680, EH = 632;
struct Draft {
  wchar_t name[48];
  int mask, times[24], nt, alerts[16], na, tPage, aPage, art;
  bool enabled, online, fresh, anim, login, toTray;
  int sound;
};
Draft draft;
struct Hit {
  RECT r;
  int id;
};
struct Screen {
  int mode, w, h, hover, focus, amount, hour, minute;
  Hit hit[142];
  wchar_t error[130];
  int at(int x, int y) {
    for (int i = 0; i < amount; i++)
      if (PtInRect(&hit[i].r, {x, y}))
        return hit[i].id;
    return 0;
  }
  void target(int id, int x, int y, int w, int h) {
    if (amount < 142)
      hit[amount++] = {{x, y, x + w, y + h}, id};
    if (id == focus) {
      RECT r{x - 2, y - 2, x + w + 2, y + h + 2};
      auto outline=CreateSolidBrush(col(gold));FrameRect(dc,&r,outline);DeleteObject(outline);
    }
  }
  void key(int id, int x, int y, int w, int h, S s, int kind = 0, int sz = 14) {
    RECT r{x, y, x + w, y + h};
    if (RectVisible(dc, &r))
      button(x, y, w, h, s, kind, hover == id, sz);
    target(id, x, y, w, h);
  }
  void flip(int id, int x, int y, bool enabled) {
    toggle(x, y, enabled);
    target(id, x - 6, y - 6, 49, 32);
  }
};
HFONT inputFont;
HBRUSH fieldBrush;
void timeLabel(int m, wchar_t *t, bool alert) {
  if (!alert)
    wsprintf(t, L"%02d:%02d", m / 60, m % 60);
  else if (!m)
    wcscpy(t, L"Na hora");
  else if (m < 60)
    wsprintf(t, L"%d min", m);
  else if (m % 60)
    wsprintf(t, L"%dh%02d", m / 60, m % 60);
  else
    wsprintf(t, L"%d h", m / 60);
}
int findMinute(int *list, int n, int m) {
  for (int i = 0; i < n; i++)
    if (list[i] == m)
      return i;
  return -1;
}
void changeList(Screen &s, bool alert, int value, bool remove) {
  auto &d = draft;
  auto &n = alert ? d.na : d.nt;
  auto &page = alert ? d.aPage : d.tPage;
  int *list = alert ? d.alerts : d.times;
  int pos = findMinute(list, n, value);
  if (pos >= 0) {
    if (!remove) {
      page = pos / 6;
      wcscpy(s.error, L"Esse horário já foi adicionado.");
      return;
    }
    for (int j = pos; j < n - 1; j++)
      list[j] = list[j + 1];
    --n;
    page = min(page, max(0, (n - 1) / 6));
    return;
  }
  if (n >= (alert ? 16 : 24)) {
    wcscpy(s.error, alert ? L"Limite de 16 avisos por evento."
                          : L"Limite de 24 horários por evento.");
    return;
  }
  int i = n++;
  while (i && (alert ? list[i - 1] < value : list[i - 1] > value)) {
    list[i] = list[i - 1];
    i--;
  }
  list[i] = value;
  page = i / 6;
}
void renderList(Screen &s, bool alert, int y) {
  auto &d = draft;
  int n = alert ? d.na : d.nt, pag = alert ? d.aPage : d.tPage;
  auto list = alert ? d.alerts : d.times;
  if (!n)
    txt(28, y + 6, 604,
        alert ? L"Escolha ao menos um aviso."
              : L"Escolha a hora de início em Adicionar horário.",
        14, muted);
  for (int i = pag * 6; i < min(n, pag * 6 + 6); i++) {
    wchar_t a[42];
    timeLabel(list[i], a, alert);
    wcscat(a, L"  ×");
    s.key((alert ? 300 : 200) + i, 26 + (i % 6) * 92, y, 86, 31, a,
          alert ? 1 : 0, 13);
  }
  if (n > 6) {
    s.key(alert ? 47 : 45, 583, y, 32, 31, L"‹", 0, 19);
    s.key(alert ? 48 : 46, 620, y, 32, 31, L"›", 0, 19);
  }
}
void heading(Screen &s, S text, S symbol) {
  box(0, 0, s.w, 59, 0x0d111b);
  box(0, 0, 4, 59, crimson);
  glyph(23, 18, 22, symbol, ice);
  title(61, 7, s.w - 82, text, 28);
  divider(0, 59, s.w);
}
int presets[] = {0, 1, 3, 5, 10, 15, 30, 60};
void paintEdit(Screen &s) {
  auto &d = draft;
  heading(s, d.fresh ? L"Novo evento" : L"Editar evento", L"\xE787");
  txt(26, 76, 274, L"Nome do evento", 14, ink, 1);
  box(26, 100, 414, 36, face, 7);
  if (edit >= 9 && edit < BEGIN_BOSS) {
    txt(456, 76, 195, L"Ícone", 14, ink, 1);
    for (int i = 0; i < 5; i++) {
      int x = 456 + i * 40;
      box(x, 100, 36, 36,
          d.art == i ? 0x324962 : (s.hover == 80 + i ? 0x243449 : face), 7);
      glyph(x + 5, 108, 19, customSymbols[i], d.art == i ? ice : muted);
      s.target(80 + i, x, 100, 36, 36);
    }
  } else {
    icon(edit, 461, 88, 44);
    txt(518, 87, 135, cache.site[edit].misses ? L"Agenda local" : L"Aesir Tale",
        14, ice, 1);
    txt(518, 109, 135, manual[edit] ? L"Horário manual" : L"Sincronizado", 13,
        muted);
  }
  txt(26, 156, 175, L"Dias da semana", 15, ink, 1);
  int masks[] = {127, 62, 65};
  S names[] = {L"Todos", L"Dias úteis", L"Fim de semana"};
  for (int i = 0; i < 3; i++)
    s.key(20 + i, 309 + i * 116, 151, 111, 28, names[i],
          d.mask == masks[i] ? 1 : 3, 13);
  S day[] = {L"Dom", L"Seg", L"Ter", L"Qua", L"Qui", L"Sex", L"Sáb"};
  for (int i = 0; i < 7; i++)
    s.key(10 + i, 26 + 91 * i, 188, 82, 33, day[i], d.mask & (1 << i) ? 1 : 0);
  divider(26, 238, 628);
  wchar_t label[100];
  wsprintf(label, L"Horários de Brasília  (%d/24)", d.nt);
  txt(26, 258, 324, label, 15, ink, 1);
  s.key(30, 470, 250, 183, 33, L"＋ Adicionar horário", 1);
  renderList(s, false, 294);
  divider(26, 342, 628);
  wsprintf(label, L"Avisos antes do início  (%d/16)", d.na);
  txt(26, 362, 299, label, 15, ink, 1);
  s.key(31, 316, 354, 171, 32, L"5 min, 1 min e início", 3, 13);
  s.key(32, 496, 354, 157, 32, L"＋ Outro intervalo", 1, 13);
  for (int j = 0; j < 8; j++) {
    timeLabel(presets[j], label, true);
    int k = findMinute(d.alerts, d.na, presets[j]);
    s.key(50 + j, 26 + j * 79, 397, 73, 31, label, k >= 0 ? 1 : 0, 13);
  }
  renderList(s, true, 439);
  divider(26, 486, 628);
  s.flip(40, 27, 502, d.enabled);
  txt(76, 502, 173, L"Avisos ativos", 14, ink, 1);
  s.flip(41, 250, 502, d.online);
  txt(298, 502, 340, L"Gerar voz HD online", 14, ink, 1);
  txt(26, 532, 628,
      L"Para novos áudios, a Microsoft recebe o nome e a antecedência.", 13,
      muted);
  if (*s.error)
    txt(26, 553, 630, s.error, 13, hot, 1);
  if (!d.fresh)
    s.key(42, 24, 581, 155, 34,
          tracked(edit) ? L"Usar horário do site" : L"Excluir evento", 3, 13);
  s.key(2, 374, 580, 114, 36, L"Cancelar", 3);
  s.key(1, 497, 580, 156, 36, d.fresh ? L"Criar evento" : L"Salvar alterações",
        2);
}
void paintPicker(Screen &s) {
  bool lead = s.mode == 2;
  heading(s, lead ? L"Adicionar aviso" : L"Adicionar horário",
          lead ? L"\xEA8F" : L"\xE823");
  wchar_t buf[80];
  timeLabel(s.hour * 60 + s.minute, buf, lead);
  txt(25, 76, 230, lead ? L"Antecedência" : L"Horário de Brasília", 15, muted,
      1);
  txt(260, 68, 244, buf, 25, ice, 1, DT_RIGHT);
  txt(25, 112, 466, L"Horas", 14, ink, 1);
  for (int i = 0; i < 24; i++) {
    wsprintf(buf, L"%02d", i);
    s.key(100 + i, 25 + (i % 8) * 60, 136 + 33 * (i / 8), 54, 29, buf,
          s.hour == i ? 1 : 0);
  }
  txt(25, 248, 170, L"Minutos", 14, ink, 1);
  for (int i = 0; i < 60; i++) {
    wsprintf(buf, L"%02d", i);
    s.key(200 + i, 25 + (i % 10) * 48, 275 + 32 * (i / 10), 43, 28, buf,
          s.hour != 24 && s.minute == i ? 1 : 0, 13);
  }
  if (lead)
    s.key(124, 26, 489, 107, 35, L"24 horas", s.hour == 24 ? 1 : 0);
  s.key(2, 244, 489, 111, 35, L"Cancelar", 3);
  s.key(1, 365, 489, 134, 35, L"Adicionar", 2);
}
S modes18[] = {L"Sem som", L"Tempo e nome", L"Som do Windows", L"Só o nome"};
void paintSettings(Screen &s) {
  auto &d = draft;
  heading(s, L"Configurações", L"\xE713");
  txt(26, 83, 400, L"Som dos alertas", 17, ink, 1);
  txt(26, 108, 565,
      L"A voz HD usa gravações locais e gera novas frases quando necessário.",
      14, muted);
  int seq[] = {1, 3, 2, 0};
  for (int k = 0; k < 4; k++) {
    int i = seq[k];
    s.key(70 + i, 26 + (k % 2) * 284, 146 + 48 * (k / 2), 272, 39, modes18[i],
          d.sound == i ? 1 : 0);
  }
  divider(26, 252, 555);
  txt(26, 262, 495, L"Iniciar com o Windows", 16, ink, 1);
  s.flip(40, 541, 265, d.login);
  txt(26, 283, 502, L"Ao entrar no Windows, o Radar inicia na bandeja.", 13, muted);
  txt(26, 316, 495, L"Minimizar para a bandeja", 16, ink, 1);
  s.flip(43, 541, 319, d.toTray);
  txt(26, 337, 502, L"Desative para manter o Radar na barra de tarefas ao minimizar.", 13, muted);
  txt(26, 370, 495, L"Animações curtas", 16, ink, 1);
  s.flip(41, 541, 373, d.anim);
  txt(26, 391, 502, L"As animações só aparecem durante as interações.", 13, muted);
  divider(26, 421, 555);
  s.key(42, 21, 443, 169, 37, L"Ver sincronização", 3);
  s.key(2, 301, 443, 120, 37, L"Cancelar", 3);
  s.key(1, 434, 443, 146, 37, L"Salvar", 2);
}

void drawScreen(Screen &s) {
  s.amount = 0;
  box(0, 0, s.w, s.h, bg);
  if (s.mode == 0)
    paintEdit(s);
  else if (s.mode == 3)
    paintSettings(s);
  else
    paintPicker(s);
}
INT_PTR CALLBACK dialog(HWND, UINT, WPARAM, LPARAM);
void readDraft() {
  auto &d = draft;
  d = {};
  d.fresh = edit == p.count;
  Event e = d.fresh ? Event{L"", L"", 127, 5, 1} : p.e[edit];
  d.mask = e.days;
  d.enabled = e.on;
  d.online = d.fresh || !VoiceKey(e.name).blocked();
  d.art = d.fresh ? 0 : alarms.art[edit];
  wcscpy(d.name, e.name);
  for (S t = e.times; *t && d.nt < 24;) {
    if (*t == ' ') {
      ++t;
      continue;
    }
    d.times[d.nt++] = _wtoi(t) * 60 + _wtoi(t + 3);
    t += 5;
  }
  if (d.fresh) {
    d.alerts[0] = 5;
    d.na = 1;
  } else
    for (int j = 0; j < 16 && offsetAt(edit, j) >= 0; j++)
      d.alerts[d.na++] = offsetAt(edit, j);
}
bool commitEditor(HWND h, Screen &s) {
  auto &d = draft;
  Event e = {};
  GetDlgItemText(h, 101, e.name, 48);
  S problem = !e.name[wcsspn(e.name, L" ")] ? L"Digite o nome do evento."
              : !d.mask                     ? L"Selecione pelo menos um dia."
              : !d.nt                       ? L"Adicione um horário de início."
              : !d.na                       ? L"Escolha ao menos um aviso."
                                            : nullptr;
  if (problem) {
    wcscpy(s.error, problem);
    return false;
  }
  for (int i = 0; i < d.nt; i++) {
    wchar_t label[10];
    timeLabel(d.times[i], label, false);
    if (i)
      wcscat(e.times, L" ");
    wcscat(e.times, label);
  }
  e.days = d.mask;
  e.lead = d.alerts[0];
  e.on = d.enabled;
  if (!VoiceKey(e.name).allow(d.online)) {
    wcscpy(s.error, L"Não foi possível salvar as opções de voz.");
    return false;
  }
  if (tracked(edit))
    manual[edit] = !sameHours(e, cache.entries[edit]);
  alarms.art[edit] = d.art;
  alarms.rows[edit] = {};
  for (int i = 1; i < d.na; i++)
    alarms.rows[edit].offsets[i - 1] = d.alerts[i] + 1;
  p.e[edit] = e;
  if (d.fresh)
    ++p.count;
  return true;
}
void act(HWND h, Screen &s, int id) {
  auto &d = draft;
  *s.error = 0;
  if (id == 2) {
    EndDialog(h, 0);
    return;
  }
  if (s.mode == 3) {
    if (id >= 70 && id < 74)
      d.sound = id - 70;
    if (id == 40)
      d.login = !d.login;
    if (id == 43)
      d.toTray = !d.toTray;
    if (id == 41)
      d.anim = !d.anim;
    if (id == 42)
      DialogBox(app, MAKEINTRESOURCE(21), h, report);
    if (id == 1) {
      p.sound = d.sound;
      motion = d.anim;
      alarms.noMotion = !motion;
      alarms.keepOnTaskbar = !d.toTray;
      if (d.login != startup)
        autorun(true);
      save();
      scanVoices(true);
      EndDialog(h, 1);
      return;
    }
  } else if (s.mode) {
    if (id >= 100 && id <= 124) {
      s.hour = id - 100;
      if (s.hour == 24)
        s.minute = 0;
    }
    if (id >= 200 && id < 260) {
      if (s.hour == 24)
        s.hour = 0;
      s.minute = id - 200;
    }
    if (id == 1) {
      EndDialog(h, 1 + s.hour * 60 + s.minute);
      return;
    }
  } else {
    if (id >= 10 && id <= 16)
      d.mask ^= 1 << (id - 10);
    if (id >= 20 && id <= 22)
      d.mask = id == 20 ? 127 : id == 21 ? 62 : 65;
    if (id >= 80 && id < 85)
      d.art = id - 80;
    if (id == 30 || id == 32) {
      int result =
          DialogBoxParam(app, MAKEINTRESOURCE(22), h, dialog, id == 30 ? 1 : 2);
      if (result > 0)
        changeList(s, id == 32, result - 1, false);
    }
    if (id == 31) {
      d.na = 3;
      d.alerts[0] = 5;
      d.alerts[1] = 1;
      d.alerts[2] = 0;
      d.aPage = 0;
    }
    if (id >= 50 && id < 58)
      changeList(s, true, presets[id - 50], true);
    if (id >= 200 && id < 200 + d.nt)
      changeList(s, false, d.times[id - 200], true);
    if (id >= 300 && id < 300 + d.na)
      changeList(s, true, d.alerts[id - 300], true);
    if ((id == 45 || id == 46) && d.nt > 6)
      d.tPage = (d.tPage + (id == 45 ? (d.nt - 1) / 6 : 1)) % ((d.nt + 5) / 6);
    if ((id == 47 || id == 48) && d.na > 6)
      d.aPage = (d.aPage + (id == 47 ? (d.na - 1) / 6 : 1)) % ((d.na + 5) / 6);
    if (id == 40)
      d.enabled = !d.enabled;
    if (id == 41)
      d.online = !d.online;
    if (id == 42 && !d.fresh) {
      if (tracked(edit)) {
        auto &src = cache.entries[edit];
        d.nt = 0;
        d.tPage = 0;
        d.mask = src.days;
        for (S t = src.times; *t && d.nt < 24;) {
          if (*t == ' ') {
            ++t;
            continue;
          }
          d.times[d.nt++] = _wtoi(t) * 60 + _wtoi(t + 3);
          t += 5;
        }
      } else if (MessageBox(h, L"Excluir este evento?", L"Aesir Radar",
                            MB_YESNO | MB_ICONQUESTION) == IDYES) {
        --p.count;
        for (int j = edit; j < p.count; j++) {
          p.e[j] = p.e[j + 1];
          alarms.rows[j] = alarms.rows[j + 1];
          alarms.art[j] = alarms.art[j + 1];
        }
        alarms.rows[p.count] = {};
        alarms.art[p.count] = 0;
        EndDialog(h, 1);
        return;
      }
    }
    if (id == 1 && commitEditor(h, s)) {
      EndDialog(h, 1);
      return;
    }
  }
  InvalidateRect(h, 0, FALSE);
}
void centerWindow(HWND h, int w, int ht) {
  RECT r;
  GetWindowRect(GetParent(h), &r);
  RECT a{0, 0, w, ht};
  AdjustWindowRectEx(&a, DWORD(GetWindowLongPtr(h, GWL_STYLE)), FALSE,
                     DWORD(GetWindowLongPtr(h, GWL_EXSTYLE)));
  int width = a.right - a.left, height = a.bottom - a.top;
  MONITORINFO info = {sizeof(info)};
  GetMonitorInfo(MonitorFromWindow(GetParent(h), MONITOR_DEFAULTTONEAREST),
                 &info);
  auto t = info.rcWork;
  SetWindowPos(
      h, 0, max(t.left, min(t.right - width, (r.left + r.right - width) / 2)),
      max(t.top, min(t.bottom - height, (r.top + r.bottom - height) / 2)),
      width, height, SWP_NOZORDER | SWP_NOACTIVATE);
  darkFrame(h);
}
INT_PTR CALLBACK dialog(HWND h, UINT m, WPARAM w, LPARAM l) {
  auto ptr = (Screen *)GetWindowLongPtr(h, DWLP_USER);
  if (m == WM_INITDIALOG) {
    auto s = (Screen *)calloc(1, sizeof(Screen));
    SetWindowLongPtr(h, DWLP_USER, (LONG_PTR)s);
    s->mode = int(l);
    s->w = l == 3 ? 608 : l ? 528 : EW;
    s->h = l == 3 ? 504 : l ? 546 : EH;
    centerWindow(h, s->w, s->h);
    if (!l) {
      readDraft();
      auto ctl = GetDlgItem(h, 101);
      SetWindowText(h, draft.fresh ? L"Novo evento" : L"Editar evento");
      SetWindowLongPtr(ctl, GWL_EXSTYLE,
                       GetWindowLongPtr(ctl, GWL_EXSTYLE) & ~WS_EX_CLIENTEDGE);
      SetWindowLongPtr(ctl, GWL_STYLE,
                       GetWindowLongPtr(ctl, GWL_STYLE) & ~WS_BORDER);
      SetWindowPos(ctl, 0, 36, 106, 394, 25, SWP_FRAMECHANGED | SWP_NOZORDER);
      if (!inputFont)
        inputFont =
            CreateFont(-17, 0, 0, 0, 500, 0, 0, 0, 1, 0, 0, 5, 0, L"Segoe UI");
      SendMessage(ctl, WM_SETFONT, (WPARAM)inputFont, TRUE);
      SendMessage(ctl, EM_SETLIMITTEXT, 32, 0);
      SetWindowText(ctl, draft.name);
      SetFocus(ctl);
      SendMessage(ctl, EM_SETSEL, 0, -1);
    } else if (l == 3) {
      SetWindowText(h, L"Configurações");
      draft.sound = p.sound;
      draft.login = startup;
      draft.toTray = !alarms.keepOnTaskbar;
      draft.anim = motion;
    } else {
      SetWindowText(h,
                    l == 1 ? L"Horário de início" : L"Antecedência do aviso");
      s->hour = l == 1 ? int((now() / 3600 + 1) % 24) : 0;
      s->minute = l == 1 ? 0 : 10;
    }
    return !l ? FALSE : TRUE;
  }
  if (!ptr)
    return FALSE;
  auto &s = *ptr;
  if (m == WM_NCDESTROY) {
    SetWindowLongPtr(h, DWLP_USER, 0);
    free(ptr);
    return FALSE;
  }
  if (m == WM_CTLCOLOREDIT) {
    SetTextColor((HDC)w, col(ink));
    SetBkColor((HDC)w, col(face));
    if (!fieldBrush)
      fieldBrush = CreateSolidBrush(col(face));
    return (INT_PTR)fieldBrush;
  }
  if (m == WM_ERASEBKGND)
    return TRUE;
  if (m == WM_PAINT) {
    PAINTSTRUCT ps;
    auto d = BeginPaint(h, &ps);
    auto oldDC = dc;
    dc = CreateCompatibleDC(d);
    int x = ps.rcPaint.left, y = ps.rcPaint.top, wid = ps.rcPaint.right - x,
        hei = ps.rcPaint.bottom - y;
    auto bm = CreateCompatibleBitmap(d, wid, hei);
    auto o = SelectObject(dc, bm);
    SetViewportOrgEx(dc, -x, -y, 0);
    drawScreen(s);
    BitBlt(d, x, y, wid, hei, dc, x, y, SRCCOPY);
    SelectObject(dc, o);
    DeleteObject(bm);
    DeleteDC(dc);
    dc = oldDC;
    EndPaint(h, &ps);
    return TRUE;
  }
  if (m == WM_MOUSEMOVE) {
    int k = s.at(GET_X_LPARAM(l), GET_Y_LPARAM(l));
    if (k != s.hover) {
      int old = s.hover;
      s.hover = k;
      for (int i = 0; i < s.amount; i++)
        if (s.hit[i].id == old || s.hit[i].id == k)
          InvalidateRect(h, &s.hit[i].r, FALSE);
    }
    SetCursor(LoadCursor(0, k ? IDC_HAND : IDC_ARROW));
    return TRUE;
  }
  if (m == WM_LBUTTONUP) {
    s.focus = 0;
    int k = s.at(GET_X_LPARAM(l), GET_Y_LPARAM(l));
    if (k)
      act(h, s, k);
    return TRUE;
  }
  if (m == WM_NEXTDLGCTL || m == WM_KEYDOWN) {
    if (m == WM_KEYDOWN && (w == VK_SPACE || w == VK_RETURN)) {
      act(h, s, s.focus ? s.focus : 1);
      return TRUE;
    }
    if (m == WM_NEXTDLGCTL && l)
      return FALSE;
    if (m == WM_KEYDOWN && w != VK_RIGHT && w != VK_LEFT && w != VK_UP &&
        w != VK_DOWN && w != VK_TAB)
      return FALSE;
    if (s.amount) {
      int dir = m == WM_NEXTDLGCTL ? (w ? -1 : 1)
                                   : (w == VK_LEFT || w == VK_UP ? -1 : 1);
      int pos = dir == 1 ? -1 : 0;
      for (int i = 0; i < s.amount; i++)
        if (s.hit[i].id == s.focus)
          pos = i;
      if (!s.mode && s.focus && ((pos + dir) >= s.amount || (pos + dir) < 0)) {
        s.focus = 0;
        SetFocus(GetDlgItem(h, 101));
      } else {
        s.focus = s.hit[(pos + dir + s.amount) % s.amount].id;
        SetFocus(h);
      }
      InvalidateRect(h, 0, FALSE);
    }
    return TRUE;
  }
  if (m == WM_COMMAND && (LOWORD(w) == 1 || LOWORD(w) == 2)) {
    act(h, s, LOWORD(w) == 2 ? 2 : s.focus ? s.focus : 1);
    return TRUE;
  }
  if (m == WM_CLOSE) {
    EndDialog(h, 0);
    return TRUE;
  }
  return FALSE;
}
void openSettings() {
  DialogBoxParam(app, MAKEINTRESOURCE(22), win, dialog, 3);
}
