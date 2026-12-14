bool wantHD;
bool applyRoster(Names &tmp, int pick) {
  if (rosterBroken)
    return false;
  if (pick < 0 || pick >= max(1, tmp.n))
    return false;
  if (names.same(tmp)) {
    selected = pick;
    offset = 0;
    return true;
  }
  Progress changed = {};
  changed.row = (Player *)calloc(max(1, tmp.n), sizeof(Player));
  if (!changed.row)
    return false;
  if (tmp.n) {
    changed.signal = farm.signal;
    changed.unknown = farm.unknown;
  }
  bool firstNew = true;
  for (int i = 0; i < tmp.n; i++) {
    int j = names.find(tmp.a[i]);
    if (j >= 0) {
      auto &r = farm.row[j];
      memcpy(&changed.row[i], &r,
             offsetof(Player, ch) + offsetof(Stat, list) +
                 sizeof(Drop) * r.ch.count);
    } else if (firstNew) {
      changed.cursor = i;
      firstNew = false;
    }
  }
  if (!saveRoster(tmp, changed)) {
    free(changed.row);
    return false;
  }
  free(farm.row);
  farm = changed;
  free(names.a);
  names = tmp;
  tmp = {};
  selected = pick;
  offset = 0;
  onlineFarm = false;
  if (!anyNick())
    lastPvp = 0;
  bootAt = now();
  lastPvOk = 0;
  watching = false;
  return true;
}
bool addPlayer(HWND h) {
  HWND e = GetDlgItem(h, 111), list = GetDlgItem(h, 121);
  wchar_t input[64] = {};
  GetWindowText(e, input, 64);
  wchar_t *a = input;
  while (*a == ' ')
    a++;
  int n = wcslen(a);
  while (n && a[n - 1] == ' ')
    a[--n] = 0;
  if (!isNick(a) || SendMessage(list, LB_FINDSTRINGEXACT, -1, (LPARAM)a) >= 0) {
    MessageBox(h,
               isNick(a) ? L"Esse personagem já está na lista."
                         : L"Use de 1 a 30 letras sem acento, números, _ ou -.",
               L"Confira o nome", MB_ICONINFORMATION);
    SetFocus(e);
    return false;
  }
  auto j = SendMessage(list, LB_ADDSTRING, 0, (LPARAM)a);
  if (j < 0)
    return false;
  SendMessage(list, LB_SETCURSEL, j, 0);
  SetWindowText(e, L"");
  SetFocus(e);
  InvalidateRect(h, 0, FALSE);
  return true;
}
INT_PTR CALLBACK players(HWND h, UINT m, WPARAM w, LPARAM l) {
  auto e = GetDlgItem(h, 111), list = GetDlgItem(h, 121);
  if (m == WM_INITDIALOG) {
    wantHD = hd;
    centerWindow(h, 566, 505);
    SetWindowLongPtr(h, GWL_STYLE,
                     GetWindowLongPtr(h, GWL_STYLE) | WS_CLIPCHILDREN);
    ShowWindow(GetDlgItem(h, 112), SW_HIDE);
    ShowWindow(GetDlgItem(h, 113), SW_HIDE);
    if (!inputFont)
      inputFont =
          CreateFont(-17, 0, 0, 0, 500, 0, 0, 0, 1, 0, 0, 5, 0, L"Segoe UI");
    SetWindowLongPtr(e, GWL_EXSTYLE,
                     GetWindowLongPtr(e, GWL_EXSTYLE) & ~WS_EX_CLIENTEDGE);
    SetWindowLongPtr(e, GWL_STYLE, GetWindowLongPtr(e, GWL_STYLE) & ~WS_BORDER);
    SetWindowPos(e, 0, 38, 92, 341, 25, SWP_NOZORDER | SWP_FRAMECHANGED);
    SendMessage(e, WM_SETFONT, (WPARAM)inputFont, TRUE);
    SendMessage(e, EM_SETLIMITTEXT, 62, 0);
    list = CreateWindow(L"LISTBOX", 0,
                        WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_TABSTOP |
                            LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | LBS_HASSTRINGS,
                        36, 167, 493, 142, h, (HMENU)121, app, 0);
    if (!list) {
      EndDialog(h, 0);
      return TRUE;
    }
    SendMessage(list, WM_SETFONT, (WPARAM)inputFont, TRUE);
    for (int i = 0; i < names.n; i++)
      if (SendMessage(list, LB_ADDSTRING, 0, (LPARAM)names.a[i]) < 0) {
        EndDialog(h, 0);
        return TRUE;
      }
    SendMessage(list, LB_SETCURSEL, selected, 0);
    SetFocus(e);
    return FALSE;
  }
  if (m == WM_CTLCOLOREDIT || m == WM_CTLCOLORLISTBOX) {
    SetTextColor((HDC)w, col(ink));
    SetBkColor((HDC)w, col(face));
    if (!fieldBrush)
      fieldBrush = CreateSolidBrush(col(face));
    return (INT_PTR)fieldBrush;
  }
  if (m == WM_ERASEBKGND)
    return TRUE;
  if (m == WM_PAINT) {
    auto prev = dc;
    PAINTSTRUCT ps;
    dc = BeginPaint(h, &ps);
    box(0, 0, 566, 505, bg);
    title(25, 10, 512, L"Personagens do farm", 30);
    txt(26, 51, 520,
        L"Digite o nome do ranking e pressione Enter para adicionar.", 14,
        muted);
    box(26, 82, 364, 40, face, 8);
    button(400, 82, 140, 40, L"+ Adicionar", 1);
    int count = SendMessage(list, LB_GETCOUNT, 0, 0);
    wchar_t label[72];
    wsprintf(label, L"%d %s", count,
             count == 1 ? L"personagem" : L"personagens");
    txt(27, 132, 240, label, 15, ice, 1);
    txt(245, 134, 292, L"Selecione um nome para abrir no Farm", 13, muted, 0,
        DT_RIGHT);
    box(26, 160, 514, 156, face, 8);
    button(26, 326, 185, 32, L"Remover selecionado", 3, false, 13);
    txt(222, 333, 317, L"Os demais mantêm o histórico da sessão.", 13, muted, 0,
        DT_RIGHT);
    toggle(27, 379, wantHD);
    txt(78, 376, 445, L"Gerar voz HD para os nomes", 16, ink, 1);
    txt(27, 405, 520, L"A geração da voz envia a frase com o nome à Microsoft.",
        13, muted);
    divider(26, 435, 513);
    button(258, 450, 126, 36, L"Cancelar", 3);
    button(395, 450, 145, 36, L"Salvar", 2);
    EndPaint(h, &ps);
    dc = prev;
    return TRUE;
  }
  if (m == WM_CLOSE || (m == WM_COMMAND && LOWORD(w) == IDCANCEL)) {
    EndDialog(h, 0);
    return TRUE;
  }
  if (m == WM_LBUTTONUP) {
    int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
    if (x >= 400 && x < 540 && y >= 82 && y < 122) {
      addPlayer(h);
      return TRUE;
    }
    if (x >= 26 && x <= 211 && y >= 326 && y <= 358) {
      int j = SendMessage(list, LB_GETCURSEL, 0, 0);
      if (j >= 0) {
        int n = SendMessage(list, LB_DELETESTRING, j, 0);
        if (n > 0)
          SendMessage(list, LB_SETCURSEL, min(n - 1, j), 0);
        InvalidateRect(h, 0, FALSE);
      }
      return TRUE;
    }
    if (x >= 26 && x < 390 && y >= 370 && y <= 402) {
      wantHD = !wantHD;
      InvalidateRect(h, 0, FALSE);
      return TRUE;
    }
    if (y < 450 || y > 486 || x < 258 || x > 540)
      return FALSE;
    if (x <= 384) {
      EndDialog(h, 0);
      return TRUE;
    }
    if (x < 395)
      return FALSE;
  } else if (m == WM_COMMAND && LOWORD(w) == IDOK) {
    if (GetFocus() == e && GetWindowTextLength(e)) {
      addPlayer(h);
      return TRUE;
    }
  } else if (!(m == WM_COMMAND && LOWORD(w) == 121 && HIWORD(w) == LBN_DBLCLK))
    return FALSE;
  if (GetWindowTextLength(e) && !addPlayer(h))
    return TRUE;
  int n = SendMessage(list, LB_GETCOUNT, 0, 0);
  if (n < 0)
    return TRUE;
  int pick = SendMessage(list, LB_GETCURSEL, 0, 0);
  if (pick < 0 || pick >= n)
    pick = 0;
  Names tmp = {};
  if (!tmp.alloc(n))
    return TRUE;
  for (int i = 0; i < n; i++) {
    auto len = SendMessage(list, LB_GETTEXTLEN, i, 0);
    if (len < 1 || len > 30 ||
        SendMessage(list, LB_GETTEXT, i, (LPARAM)tmp.a[i]) != len ||
        !isNick(tmp.a[i])) {
      free(tmp.a);
      return TRUE;
    }
  }
  bool change = !names.same(tmp);
  bool ok = applyRoster(tmp, pick);
  free(tmp.a);
  if (!ok) {
    MessageBox(h,
               L"Não foi possível salvar a lista. Os dados anteriores foram "
               L"preservados.",
               L"Farm", MB_ICONWARNING);
    return TRUE;
  }
  hd = wantHD;
  WritePrivateProfileString(L"Farm", L"Voz", hd ? L"1" : L"0", farmIni);
  if (change)
    startFarm();
  scanVoices(true);
  EndDialog(h, 1);
  return TRUE;
}
