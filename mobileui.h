namespace Mobile {
constexpr int Width = 812, Height = 574;
int over = -1, page = 0;
bool choose=true, pulse=true;
int focusId=-1;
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
  focusId=-1;choose=false;lastResult=0;lastResponse=0;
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
  if(id==90||id==91){
    choose=id==90;revealed=false;prepareQR();over=focusId=-1;repaint();return;
  }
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
        L"Teste de conexão do Aesir Radar. Os avisos do jogo chegarão por este canal.",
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
                   L"Desconectar",
                   MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
      return;
    if (!DeleteFile(file) && GetLastError() != ERROR_FILE_NOT_FOUND) {
      status(L"Não foi possível remover o canal.");
      return;
    }
    clearPending();
    lastResult=0;lastResponse=0;choose=true;over=focusId=-1;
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
  if(choose)return x>=48&&x<764&&y>=176&&y<294?91:-1;
  if(x>=22&&x<122&&y>=19&&y<60)return 90;
  if(!has())return x>=225&&x<587&&y>=374&&y<422?1:-1;
  if (y >= 44 && y < 74 && x >= 610 && x < 786)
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
int signalColor(){
  int st=signalState();return st<0?0xff5367:st>0?0x52e6a0:gold;
}
void lamp(){
 int c=signalColor();
 box(592,24,20,20,bg);
 box(593,25,18,18,pulse?((c>>2)&0x3f3f3f):0x171e2b,18);
 box(597,29,10,10,pulse?c:((c>>1)&0x7f7f7f),10);
}
S stateLabel(){
 if(unreadable)return L"Canal indisponível";
 if(!has())return L"Desconectado";
 if(!cfgM.enabled)return L"Envios pausados";
 if(!cfgM.flags)return L"Escolha os avisos";
 if(sending)return L"Enviando…";
 if(lastResult<0)return L"Falha no envio";
 if(!lastResult)return L"Teste pendente";
 return L"Envios ativos";
}
struct PhoneKey{int id,x,y,w,h;};
PhoneKey targets[25];int keyCount;
void layoutKeys(){
 keyCount=0;
 auto add=[](int id,int x,int y,int w,int h){targets[keyCount++]={id,x,y,w,h};};
 if(choose){add(91,48,176,716,118);return;}
 add(90,22,19,100,41);
 if(!has()){add(1,225,374,362,48);return;}
 add(7,610,44,176,30);add(2,39,96,149,32);add(3,194,96,149,32);
 add(8,39,139,304,198);add(4,39,398,119,40);add(5,164,398,179,40);
 for(int i=0;i<8;i++)add(10+i,400,128+31*i,371,30);
 if(names.n>3){add(23,696,389,33,30);add(24,736,389,33,30);}
 for(int j=0;j<3&&page*3+j<names.n;j++)add(20+j,400,427+30*j,371,29);
 add(1,39,447,149,30);add(6,194,447,149,30);
}
void paintFocus(){
 layoutKeys();
 for(int i=0;i<keyCount;i++)if(targets[i].id==focusId){
   auto &a=targets[i];RECT r{a.x-1,a.y-1,a.x+a.w+1,a.y+a.h+1};
   auto b=CreateSolidBrush(col(gold));FrameRect(dc,&r,b);DeleteObject(b);
 }
}
void phoneSwitch(int y,bool on){
 box(729,y,37,20,on?0x197550:0x394453,20);
 box(on?749:732,y+3,14,14,ink,14);
}
void render(){
  box(0,0,Width,Height,bg);
  if(!choose)button(22,19,100,41,L"‹  Voltar",0,over==90);
  int x=choose?43:141;
  title(x,10,420,choose?L"Notificações no celular":L"Celular   /   ntfy",32);
  wchar_t summary[100]={};
  if(lastResponse)wsprintf(summary,L"%s às %02d:%02d:%02d  •  Confira o recebimento no celular",
   lastResult>0?L"ntfy aceitou o envio":L"Falha no envio",int(lastResponse/3600%24),int(lastResponse/60%60),int(lastResponse%60));
  else wcscpy(summary,has()?L"Envie um teste e confira no celular.":L"Receba os alertas do Radar durante o jogo.");
  txt(x,51,445,summary,13,muted);
  lamp();txt(616,23,170,stateLabel(),15,signalColor(),1);
  if(!choose&&has()){
    txt(611,49,118,L"Envio automático",13,ink,1);
    box(735,48,37,20,cfgM.enabled?0x197550:0x394453,20);
    box(cfgM.enabled?755:738,51,14,14,ink,14);
  }
  if(choose){
    divider(48,94,716);lineDiamond(405,94,gold);
    txt(48,119,680,L"Como você quer receber os avisos?",21,ink,1);
    box(48,176,716,118,over==91?0x24354b:0x182438,13);
    glyph(76,210,37,L"\xE8EA",ice);
    txt(143,192,350,L"ntfy",23,ink,1);
    txt(143,230,391,has()?L"Gerencie o canal vinculado neste computador.":L"Conecte pelo QR Code no Android ou iPhone.",15,ink);
    txt(143,256,384,L"Gratuito • aplicativo ntfy",13,ice);
    button(559,213,182,43,has()?L"Gerenciar  ›":L"Continuar  ›",2,over==91,15);
    box(48,314,716,107,panel,13);
    glyph(77,349,33,L"\xE724",muted);
    txt(143,334,340,L"Telegram Bot",20,muted,1);
    txt(143,369,410,L"A integração ainda não está disponível.",14,muted);
    txt(563,354,175,L"Em breve",15,gold,1,DT_CENTER);
    txt(48,462,710,L"Os alertas do PC continuam independentes dos envios para o celular.",14,muted);
    txt(48,502,711,unreadable?L"Canal ilegível. Abra o ntfy para substituí-lo.":L"Mantenha o Radar aberto no PC, inclusive na bandeja.",14,ice,1);
    return;
  }
  if(!has()){
    box(48,99,716,414,panel,14);
    title(88,123,620,L"Vincule o celular ao ntfy",30);
    S steps[]={L"Instale o aplicativo ntfy no celular.",L"Gere o canal e leia o QR Code ou copie o nome do canal.",L"Envie um teste, confira no celular e ative o envio automático."};
    for(int i=0;i<3;i++){
      wchar_t n[5];wsprintf(n,L"%d",i+1);
      txt(90,195+49*i,29,n,17,gold,1);txt(130,195+49*i,610,steps[i],16,ink);
    }
    button(225,374,362,48,unreadable?L"Substituir canal indisponível":L"Gerar canal e QR Code",2,over==1,16);
    txt(65,449,682,L"Canal público no ntfy.sh. Quem tiver o código pode ler e enviar avisos.",14,gold,1,DT_CENTER);
    txt(65,475,682,L"Mantenha o QR Code em segredo.",14,muted,0,DT_CENTER);
    txt(38,536,740,statusText,14,ice,1,DT_CENTER);return;
  }
  box(22,81,338,449,panel,14);
  box(377,81,413,449,panel,14);
  {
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
    button(194, 447, 149, 30, L"Desconectar", 3, over == 6, 13);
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
    phoneSwitch(y+5,(cfgM.flags & (1u << j))!=0);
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
    phoneSwitch(y+5,allowed.find(name)>=0);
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
          ? cfgM.enabled?L"Envios ativos. Mantenha o Radar aberto.":L"Após receber o teste, ative os envios no topo."
          : L"Os avisos do celular são independentes dos avisos sonoros do PC.";
  txt(24, 540, 765, hint, 14, ice, 1);
}
LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
  case Done:
    complete((int)w, (unsigned)l);
    return 0;
  case WM_TIMER:
    if(w==81){
      pulse=!pulse;RECT r{592,24,612,44};InvalidateRect(h,&r,FALSE);
      return 0;
    }
    break;
  case WM_ERASEBKGND:
    return 1;
  case WM_PAINT: {
    PAINTSTRUCT ps;
    auto dest = BeginPaint(h, &ps);
    auto saved = dc;
    if(ps.rcPaint.left==592&&ps.rcPaint.right==612&&ps.rcPaint.top==24&&ps.rcPaint.bottom==44){
      dc=dest;lamp();dc=saved;EndPaint(h,&ps);return 0;
    }
    dc = CreateCompatibleDC(dest);
    auto bmp = CreateCompatibleBitmap(dest, Width, Height);
    auto old = SelectObject(dc, bmp);
    render();paintFocus();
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
    focusId=-1;repaint();
    action(hit(GET_X_LPARAM(l), GET_Y_LPARAM(l)));
    return 0;
  case WM_KEYDOWN:
    if(w==VK_TAB||w==VK_UP||w==VK_DOWN||w==VK_LEFT||w==VK_RIGHT){
      layoutKeys();int dir=(w==VK_LEFT||w==VK_UP||(w==VK_TAB&&GetKeyState(VK_SHIFT)<0))?-1:1;
      int pos=dir>0?-1:0;
      for(int i=0;i<keyCount;i++)if(targets[i].id==focusId)pos=i;
      focusId=targets[(pos+dir+keyCount)%keyCount].id;repaint();return 0;
    }
    if((w==VK_SPACE||w==VK_RETURN)&&!(l&(1L<<30))){
      if(choose)action(91);else if(focusId>=0)action(focusId);return 0;
    }
    if(w==VK_BACK&&!choose){action(90);return 0;}
    if (w == VK_F1)
      qrLicense();
    if (w == VK_ESCAPE)
      PostMessage(win,WM_KEYDOWN,VK_ESCAPE,0);
    return 0;
  case WM_SIZE:
    KillTimer(h,81);pulse=true;
    if(w!=SIZE_MINIMIZED&&motion)SetTimer(h,81,850,0);
    if (w == SIZE_MINIMIZED && revealed) {
      revealed = false;
      prepareQR();
      repaint();
    }
    break;
  case WM_DESTROY:
    KillTimer(h,81);panelWin = nullptr;
    over = -1;
    revealed = false;
    prepareQR();

    return 0;
  }
  return DefWindowProc(h, m, w, l);
}
void show() {
  if (panelWin) {
    SetWindowPos(panelWin,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_SHOWWINDOW);
    return;
  }
  choose=true;focusId=over=-1;page=0;plain=false;
  WNDCLASS wc = {};
  wc.hInstance = app;
  wc.hCursor = LoadCursor(0, IDC_ARROW);
  wc.hIcon = LoadIcon(app, MAKEINTRESOURCE(1));
  wc.lpfnWndProc = proc;
  wc.lpszClassName = L"AesirPhone211";
  RegisterClass(&wc);
  initFont();
  RECT r = {0, 0, Width, Height}, area = {};
  DWORD style = WS_CHILD | WS_CLIPCHILDREN;
  SystemParametersInfo(SPI_GETWORKAREA, 0, &area, 0);
  int w = r.right - r.left, h = r.bottom - r.top;
  panelWin = CreateWindow(wc.lpszClassName, L"Aesir Radar • Celular",
                          style, rail+3,0,Width,Height, win, 0, app, nullptr);
  if (!panelWin) {
    MessageBox(win, L"Falha ao abrir a tela Celular.", L"Aesir Radar",
               MB_ICONERROR);
    return;
  }
  darkFrame(panelWin);
  ShowWindow(panelWin, SW_SHOW);
  if(motion)SetTimer(panelWin,81,850,0);
}
} // namespace Mobile
