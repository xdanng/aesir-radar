int agendaTab, agendaRow, tabFrame = 6, tabFrom;
int rail = 190;
int appWidth() { return W + rail; }
struct Entry {
  int id;
  S caption, icon;
};
constexpr Entry menuItems[] = {
    {1, L"Agenda", L"\xE787"},           {2, L"Bosses", L"\xE7FC"},
    {3, L"Eventos", L"\xE8D6"},          {12, L"Meu farm", L"\xE9D2"},
    {14, L"Drops 80A / 80B", L"\xE7C1"}, {16, L"Celular", L"\xE8EA"}, {8, L"Testar alerta", L"\xE768"},
    {10, L"Sincronização", L"\xE895"},   {11, L"Configurações", L"\xE713"}};
int menuY(int i) {
  int step = height < 580 ? 41 : 45;
  return i < 6 ? 94 + i * step + (i >= 3 ? 14 : 0) : height - 179 + (i - 6) * 42;
}
void sidebar() {
  bool wide = rail >= 162;
  box(0, 0, rail, height, 0x0c111c);
  box(rail - 1, 0, 1, height, linec);
  picture(69, wide ? 11 : (rail - 48) / 2, 9, 48, 48, 64, 64);
  if (wide)
    title(63, 15, rail - 64, L"Aesir Radar", 24);
  divider(14, 65, rail - 28);
  if (wide)
    txt(23, 74, rail - 30, L"NAVEGAÇÃO", 11, muted, 1);
  divider(16, menuY(3) - 9, rail - 32);
  divider(16, height - 192, rail - 32);
  for (int i = 0; i < 9; i++) {
    auto &e = menuItems[i];
    int y = menuY(i);
    bool on = i == tab, over = hover == e.id;
    if (on || over)
      box(10, y, rail - 20, 38, on ? 0x222e44 : face, 9);
    if(i==5){
      int state=Mobile::signalState();
      box(rail-26,y+14,9,9,state>0?0x51e2a4:state<0?hot:gold,9);
    }
    if (on)
      box(10, y + 8, 3, 22, hot, 3);
    glyph(wide ? 19 : (rail - 24) / 2, y + 9, 17, e.icon,
          on     ? hot
          : over ? ink
                 : ice);
    if (wide)
      txt(50, y + 9, rail - 55, e.caption, 14, on || over ? ink : 0xc4cee0,
          on ? 1 : 0);
  }
  bool over = hover == 15;
  box(6, height - 48, rail - 12, 44, over ? 0x273c56 : face, 8);
  glyph(wide ? 11 : (rail - 22) / 2, height - (wide ? 36 : 44), 16,
        L"\xE72C", over ? ink : ice);
  if (wide) {
    txt(36, height - 44, rail - 43, L"Verificar atualização",
        rail >= 190 ? 13 : 12, ink, 1);
    txt(36, height - 26, rail - 43, L"Versão " RADAR_VERSION, 12, ice);
  } else
    txt(0, height - 24, rail, L"v" RADAR_VERSION, 11, ice, 1, DT_CENTER);
}
int idx(int x, int y) {
  if (x < rail) {
    if (x >= 6 && x < rail - 6 && y >= height - 48 && y < height - 4)
      return 15;
    if (x >= 10 && x < rail - 10)
      for (int i = 0; i < 9; i++)
        if (y >= menuY(i) && y < menuY(i) + 38)
          return menuItems[i].id;
    return -1;
  }
  if(tab>=4)return -1;
  x -= rail;
  if (y >= 13 && y < 51) {
    if (x >= 640 && x < 796)
      return tab == 3 ? 23 : 9;
    if (x >= 497 && x < 626)
      return 11;
  }
  if (tab == 3)
    return farmHit(x, y);
  if (y >= top && y < top + limit * row && x > 12 && x < W - 12) {
    int j = scroll + (y - top) / row;
    return j < num ? 100 + order[j] * 2 + (x >= 742) : -1;
  }
  if (y >= height - 48)
    return x >= 20 && x < 236 ? 4 : x >= 752 ? 6 : x >= 700 ? 5 : -1;
  return -1;
}
void bodyRect(HWND h, RECT r) {
  OffsetRect(&r, rail, 0);
  InvalidateRect(h, &r, FALSE);
}
