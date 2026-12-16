namespace Mobile {
constexpr int Width = 812, Height = 574;
int over = -1, page = 0;
bool plain = false, revealed = false;
constexpr int QLen = qrcodegen_BUFFER_LEN_FOR_VERSION(6);
uint8_t qr[QLen];
void qrLicense() {
  MessageBox(win, LR"MIT(QR Code generator library (C)

Copyright (c) Project Nayuki. (MIT License)
https://www.nayuki.io/page/qr-code-generator-library

Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
the Software, and to permit persons to whom the Software is furnished to do so,
subject to the following conditions:
- The above copyright notice and this permission notice shall be included in
  all copies or substantial portions of the Software.
- The Software is provided "as is", without warranty of any kind, express or
  implied, including but not limited to the warranties of merchantability,
  fitness for a particular purpose and noninfringement. In no event shall the
  authors or copyright holders be liable for any claim, damages or other
  liability, whether in an action of contract, tort or otherwise, arising from,
  out of or in connection with the Software or the use or other dealings in the
  Software.)MIT",
             L"Project Nayuki • MIT", MB_OK);
}
void prepareQR() {
  SecureZeroMemory(qr, sizeof qr);
  if (!has() || !revealed)
    return;
  char url[128];
  snprintf(url, sizeof url, "ntfy://ntfy.sh/%s?display=Aesir+Radar",
           cfgM.topic);
  uint8_t temp[QLen];
  if (!qrcodegen_encodeText(plain ? cfgM.topic : url, temp, qr,
                            qrcodegen_Ecc_MEDIUM, 1, 6, qrcodegen_Mask_AUTO,
                            true))
    status(L"Falha ao gerar o código. Use Copiar canal.");
  SecureZeroMemory(temp, sizeof temp);
}
void updateSelection(int index) {
  Names next = {};
  if (!next.alloc(names.n)) {
    status(L"Memória insuficiente.");
    return;
  }
  next.n = 0;
  for (int i = 0; i < names.n; i++)
    if ((allowed.find(names.a[i]) >= 0) != (i == index))
      wcscpy(next.a[next.n++], names.a[i]);
  if (!persist(cfgM, next)) {
    free(next.a);
    status(L"Não foi possível salvar.");
    return;
  }
  free(allowed.a);
  free(allowed.index);
  allowed = next;
  allowed.buildIndex();
  clearPending();
  status(L"Personagens salvos neste PC.");
}
void newTopic() {
  if ((has() || unreadable) &&
      MessageBox(panelWin,
                 L"Gerar outro canal e parar os novos envios para o anterior? "
                 L"Será necessário inscrever o celular novamente. As mensagens "
                 L"anteriores podem continuar no ntfy.",
                 L"Trocar canal",
                 MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
    return;
  unsigned char rand[16];
  if (BCryptGenRandom(nullptr, rand, sizeof rand,
                      BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) {
    status(L"Não foi possível gerar um canal seguro.");
    return;
  }
  Config next = {0x31314D41, has() ? cfgM.flags : 1u, 0, 0, "aesir-"};
  for (int i = 0; i < 16; i++)
    snprintf(next.topic + 6 + i * 2, 3, "%02x", rand[i]);
  Names &list = has() ? allowed : names;
  if (!persist(next, list)) {
    status(L"Erro ao salvar o canal neste PC.");
    return;
  }
  if (!has() && !allowed.copy(names)) {
    status(L"Reabra o Radar para carregar o canal.");
    return;
  }
  allowed.buildIndex();
  cfgM = next;
  unreadable = false;
  clearPending();
  revealed = true;
  prepareQR();
  status(L"Canal criado. Faça a inscrição e teste.");
}
void copyTopic() {
  if (!has() || !OpenClipboard(panelWin)) {
    status(L"Não foi possível copiar.");
    return;
  }
  auto h = GlobalAlloc(GMEM_MOVEABLE, 40 * sizeof(wchar_t));
  auto z = h ? (wchar_t *)GlobalLock(h) : nullptr;
  bool ok = false;
  if (z) {
    MultiByteToWideChar(CP_UTF8, 0, cfgM.topic, -1, z, 40);
    GlobalUnlock(h);
    ok = EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, h);
  }
  if (!ok && h)
    GlobalFree(h);
  CloseClipboard();
  status(ok ? L"Canal copiado. Cole no app ntfy."
            : L"Não foi possível copiar.");
}
void action(int id) {
  if (id < 0)
    return;
  if ((id == 1 || id == 6) && sending) {
    status(L"Aguarde o envio terminar antes de trocar o canal.");
    return;
  }
  if (id == 1) {
    newTopic();
    return;
  }
  if (!has())
    return;
  if (id == 2 || id == 3) {
    plain = id == 3;
    revealed = true;
    prepareQR();
    repaint();
    return;
  }
  if (id == 4) {
    copyTopic();
    return;
  }
  if (id == 5) {
    if (sending || pending) {
      status(L"Envio em andamento. Aguarde.");
      return;
    }
    status(L"Enviando teste…");
    send(
        Test, L"Aesir Radar · Teste",
        L"Seu celular recebeu o teste do Radar 2.11. Nenhum personagem morreu.",
        0);
    if (revealed) {
      revealed = false;
      prepareQR();
      repaint();
    }
    return;
  }
  if (id == 6) {
    if (MessageBox(panelWin,
                   L"Parar os próximos envios e remover o canal deste PC? "
                   L"Cancele também a inscrição no app ntfy. Mensagens já "
                   L"enviadas não serão apagadas.",
                   L"Desvincular",
                   MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
      return;
    if (!DeleteFile(file) && GetLastError() != ERROR_FILE_NOT_FOUND) {
      status(L"Não foi possível remover o canal.");
      return;
    }
    clearPending();
    SecureZeroMemory(&cfgM, sizeof cfgM);
    revealed = false;
    prepareQR();
    free(allowed.a);
    free(allowed.index);
    allowed = {};
    status(L"Canal removido deste PC.");
    return;
  }
  if (id == 7 || (id >= 10 && id < 18)) {
    auto next = cfgM;
    if (id == 7)
      next.enabled = !next.enabled;
    else
      next.flags ^= 1u << (id - 10);
    if (!persist(next, allowed)) {
      status(L"Falha ao salvar. Alteração cancelada.");
      return;
    }
    cfgM = next;
    clearPending();
    if (!warn && (activeKind(PvP) || activeKind(Local))) {
      warn = true;
      bootAt = now();
      nextCheck = nextPoll = 0;
    }
    status(!next.enabled ? L"Envios pausados. O teste continua disponível."
           : !next.flags ? L"Selecione pelo menos um tipo de alerta."
                         : L"Envios automáticos ativados.");
    return;
  }
  if (id == 8) {
    revealed = !revealed;
    prepareQR();
    repaint();
  }
  if (id >= 20 && id < 23 && page * 3 + id - 20 < names.n)
    updateSelection(page * 3 + id - 20);
  if (id == 23 || id == 24) {
    page = max(
        0, min((names.n ? names.n - 1 : 0) / 3, page + (id == 23 ? -1 : 1)));
    repaint();
  }
}
int hit(int x, int y) {
  if (x < 0 || y < 0 || x >= Width || y >= Height)
    return -1;
  if (!has())
    return x >= 45 && x < 337 && y >= 320 && y < 362 ? 1 : -1;
  if (y >= 24 && y < 62 && x >= 610 && x < 786)
    return 7;
  if (x >= 39 && x < 343) {
    if (y >= 96 && y < 128)
      return x < 191 ? 2 : 3;
    if (y >= 139 && y < 337)
      return 8;
    if (y >= 398 && y < 438)
      return x < 161 ? 4 : 5;
    if (y >= 447 && y < 477)
      return x < 191 ? 1 : 6;
  }
  if (x >= 400 && x < 771) {
    if (y >= 128 && y < 128 + 8 * 31)
      return 10 + (y - 128) / 31;
    if (y >= 427 && y < 517) {
      int i = (y - 427) / 30;
      return page * 3 + i < names.n ? 20 + i : -1;
    }
    if (y >= 388 && y < 420 && names.n > 3 && x >= 696)
      return x < 733 ? 23 : 24;
  }
  return -1;
}
void render() {
  box(0, 0, Width, Height, bg);
  title(23, 12, 325, L"Celular", 34);
  txt(25, 52, 584, L"Aesir Radar  2.11   /   Notificações pelo ntfy", 14,
      muted);
  box(610, 24, 176, 38, face, 10);
  txt(624, 32, 105, cfgM.enabled ? L"Ativado" : L"Desativado", 14,
      cfgM.enabled ? sea : muted, 1);
  toggle(735, 33, cfgM.enabled);
  box(22, 81, 338, 449, panel, 14);
  box(377, 81, 413, 449, panel, 14);
  if (!has()) {
    glyph(160, 123, 54, L"\xE8EA", ice);
    txt(35, 198, 312, L"Conecte seu celular", 21, ink, 1, DT_CENTER);
    txt(35, 242, 312, L"1. Instale o app ntfy no celular.", 15, muted, 0,
        DT_CENTER);
    txt(35, 266, 312, L"2. Gere o canal e leia o QR Code.", 15, muted, 0,
        DT_CENTER);
    txt(35, 290, 312, L"3. Envie um teste antes de ativar.", 15, muted, 0,
        DT_CENTER);
    button(45, 320, 292, 42,
           unreadable ? L"Substituir canal indisponível"
                      : L"Gerar canal e QR Code",
           2, over == 1, 15);
    txt(38, 388, 306, L"Canal público com nome aleatório.", 14, gold, 1,
        DT_CENTER);
    txt(32, 413, 318, L"Quem tiver o código pode ler e enviar avisos.", 13,
        muted, 0, DT_CENTER);
    txt(32, 440, 318, L"As mensagens passam pelo ntfy.sh.", 13, muted, 0,
        DT_CENTER);
    txt(32, 465, 318, L"Guarde o código em segredo.", 14, ice, 1, DT_CENTER);
  } else {
    button(39, 96, 149, 32, L"Android", plain ? 0 : 1, over == 2);
    button(194, 96, 149, 32, L"iPhone / manual", plain ? 1 : 0, over == 3);
    if (revealed && qr[0]) {
      int n = qrcodegen_getSize(qr), step = 196 / (n + 8),
          side = step * (n + 8);
      int x = 191 - side / 2, y = 238 - side / 2;
      box(x, y, side, side, 0xffffff);
      for (int j = 0; j < n; j++)
        for (int i = 0; i < n; i++)
          if (qrcodegen_getModule(qr, i, j))
            box(x + (i + 4) * step, y + (j + 4) * step, step, step, 0);
    } else {
      glyph(169, 184, 37, L"\xE72E", ice);
      button(86, 245, 210, 36, L"Mostrar QR Code", 1, over == 8);
    }
    txt(32, 340, 318,
        plain ? L"Leia e copie o texto do QR. No ntfy,"
              : L"Leia o QR com o ntfy instalado.",
        14, ink, 1, DT_CENTER);
    txt(32, 363, 318,
        plain ? L"toque em + e cole o canal em ntfy.sh."
              : L"Se não abrir, use iPhone / manual.",
        14, muted, 0, DT_CENTER);
    button(39, 398, 119, 40, L"Copiar canal", 0, over == 4);
    button(164, 398, 179, 40, sending ? L"Enviando…" : L"Enviar teste", 2,
           over == 5, 15);
    button(39, 447, 149, 30, L"Trocar canal", 3, over == 1, 13);
    button(194, 447, 149, 30, L"Desvincular", 3, over == 6, 13);
    txt(30, 485, 322, L"Canal público. Não compartilhe o QR.", 13, gold, 1,
        DT_CENTER);
    txt(30, 504, 322,
        revealed ? L"Clique no código para ocultá-lo."
                 : L"Use o mesmo canal no app ntfy.",
        12, muted, 0, DT_CENTER);
  }
  txt(400, 96, 360, L"AVISOS NO CELULAR", 13, ice, 1);
  constexpr S labels[] = {L"Mortes PvP",
                          L"Vida zerada · log sem identificação",
                          L"Meus drops · Celesto+ e 80A/B",
                          L"Itens marcados • 80A/B",
                          L"Drops do servidor • 80A/B",
                          L"Bosses",
                          L"Eventos da agenda",
                          L"Subida de nível"};
  for (int j = 0; j < 8; j++) {
    int y = 128 + 31 * j;
    if (over == 10 + j)
      box(391, y, 385, 30, face, 7);
    txt(400, y + 4, 314, labels[j], 14, has() ? ink : muted, 1);
    toggle(729, y + 5, has() && (cfgM.flags & (1u << j)));
  }
  divider(400, 383, 365);
  txt(400, 394, 285, L"PERSONAGENS   /   PVP, DROPS E NÍVEL", 12, ice, 1);
  page = min(page, (names.n ? names.n - 1 : 0) / 3);
  if (names.n > 3) {
    button(696, 389, 33, 30, L"‹", 0, over == 23, 19);
    button(736, 389, 33, 30, L"›", 0, over == 24, 19);
  }
  if (!names.n)
    txt(400, 448, 370, L"Adicione personagens em Meu farm.", 14, muted);
  for (int j = 0; j < 3 && page * 3 + j < names.n; j++) {
    int y = 427 + 30 * j;
    S name = names.a[page * 3 + j];
    if (over == 20 + j)
      box(391, y, 385, 30, face, 7);
    txt(400, y + 4, 305, name, 14, has() ? ink : muted, 1);
    toggle(729, y + 5, has() && allowed.find(name) >= 0);
  }
  S hint =
      over == 11 ? L"O log local não identifica o personagem ou a causa. Este "
                   L"aviso vale para todos."
      : over == 13 || over == 14
          ? L"Ative o monitoramento em Drops 80A / 80B. Os itens marcados usam "
            L"as estrelas dessa tela."
      : over == 15 || over == 16 ? L"Usa os eventos habilitados e os horários "
                                   L"de aviso definidos na agenda."
      : *statusText              ? statusText
      : unreadable ? L"Não foi possível ler o canal deste perfil do Windows."
      : has()
          ? L"Após receber o teste, ative os envios no topo. O Radar precisa "
            L"ficar aberto."
          : L"Os avisos do celular são independentes dos avisos sonoros do PC.";
  txt(24, 540, 765, hint, 14, ice, 1);
}
LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
  case Done:
    complete((int)w, (unsigned)l);
    return 0;
  case WM_ERASEBKGND:
    return 1;
  case WM_PAINT: {
    PAINTSTRUCT ps;
    auto dest = BeginPaint(h, &ps);
    auto saved = dc;
    dc = CreateCompatibleDC(dest);
    auto bmp = CreateCompatibleBitmap(dest, Width, Height);
    auto old = SelectObject(dc, bmp);
    render();
    BitBlt(dest, 0, 0, Width, Height, dc, 0, 0, SRCCOPY);
    SelectObject(dc, old);
    DeleteObject(bmp);
    DeleteDC(dc);
    dc = saved;
    EndPaint(h, &ps);
    return 0;
  }
  case WM_MOUSEMOVE: {
    int k = hit(GET_X_LPARAM(l), GET_Y_LPARAM(l));
    if (k != over) {
      over = k;
      repaint();
      TRACKMOUSEEVENT track = {sizeof(track), TME_LEAVE, h, 0};
      TrackMouseEvent(&track);
    }
    SetCursor(LoadCursor(0, k >= 0 ? IDC_HAND : IDC_ARROW));
    return 0;
  }
  case WM_MOUSELEAVE:
    over = -1;
    repaint();
    return 0;
  case WM_LBUTTONUP:
    action(hit(GET_X_LPARAM(l), GET_Y_LPARAM(l)));
    return 0;
  case WM_KEYDOWN:
    if (w == VK_F1)
      qrLicense();
    if (w == VK_ESCAPE)
      SendMessage(h, WM_CLOSE, 0, 0);
    return 0;
  case WM_SIZE:
    if (w == SIZE_MINIMIZED && revealed) {
      revealed = false;
      prepareQR();
      repaint();
    }
    break;
  case WM_DESTROY:
    panelWin = nullptr;
    over = -1;
    revealed = false;
    prepareQR();

    return 0;
  }
  return DefWindowProc(h, m, w, l);
}
void show() {
  if (panelWin) {
    ShowWindow(panelWin, SW_RESTORE);
    SetForegroundWindow(panelWin);
    return;
  }
  WNDCLASS wc = {};
  wc.hInstance = app;
  wc.hCursor = LoadCursor(0, IDC_ARROW);
  wc.hIcon = LoadIcon(app, MAKEINTRESOURCE(1));
  wc.lpfnWndProc = proc;
  wc.lpszClassName = L"AesirPhone211";
  RegisterClass(&wc);
  initFont();
  RECT r = {0, 0, Width, Height}, area = {};
  DWORD style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
  AdjustWindowRect(&r, style, 0);
  SystemParametersInfo(SPI_GETWORKAREA, 0, &area, 0);
  int w = r.right - r.left, h = r.bottom - r.top;
  panelWin = CreateWindow(wc.lpszClassName, L"Aesir Radar 2.11 • Celular",
                          style, (area.left + area.right - w) / 2,
                          max(area.top, (area.top + area.bottom - h) / 2), w, h,
                          win, 0, app, nullptr);
  if (!panelWin) {
    MessageBox(win, L"Falha ao abrir a tela Celular.", L"Aesir Radar",
               MB_ICONERROR);
    return;
  }
  darkFrame(panelWin);
  ShowWindow(panelWin, SW_SHOW);
  SetForegroundWindow(panelWin);
}
} // namespace Mobile
