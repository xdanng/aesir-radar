int visibleCards() { return max(1, min(3, names.n - selected / 3 * 3)); }
int farmRows, shown;
int farmHit(int x, int y) {
  if (anyNick() && y >= 196 && y < 230) {
    if (x >= 389 && x < 481) return 36;
    if (x >= 487 && x < 626) return 37;
  }
  if (names.n > 3 && y >= 196 && y < 230 && x >= 638 && x < 796)
    return x < 680 ? 34 : x >= 755 ? 35 : -1;
  if (y >= 73 && y < 180 && x >= 22 && x < 796)
    return 20 + (x - 22) * visibleCards() / 774;
  if (y >= 244 && y < 278) {
    if (x >= 671)
      return 24;
    if (x >= 522)
      return 25;
    if (x >= 400)
      return 26;
  }
  if (y >= 355 && y < 392 && x >= 22 && x < 558)
    return 27 + (x - 22) / 134;
  if (y >= height - 50)
    return x >= 747 ? 32 : x >= 692 ? 31 : x >= 22 && x < 192 ? 33 : -1;
  return -1;
}
void fmtXP(I value, wchar_t *out) {
  wchar_t t[50];
  swprintf(t, 50, L"%lld", value);
  int n = (int)wcslen(t);
  for (int i = 0; i < n; i++) {
    if (i && t[i - 1] != '-' && (n - i) % 3 == 0)
      *out++ = '.';
    *out++ = t[i];
  }
  *out = 0;
}
void hm(I t, wchar_t *b) {
  wsprintf(b, L"%02d:%02d", int(t / 3600 % 24), int(t / 60 % 60));
}
void dateLabel(I t, wchar_t *b) {
  ULARGE_INTEGER u;
  u.QuadPart = (t + 11644473600LL) * 10000000;
  FILETIME ft = {u.LowPart, u.HighPart};
  SYSTEMTIME st = {};
  FileTimeToSystemTime(&ft, &st);
  wsprintf(b, L"%02d/%02d", st.wDay, st.wMonth);
}
void farmCards() {
  int count = visibleCards(), width = 774 / count - 7;
  for (int k = 0; k < count; k++) {
    int i = selected / 3 * 3 + k;
    int x = 22 + k * (width + 7);
    auto &ch = farm.row[i].ch;
    bool on = selected == i;
    box(x, 73, width, 107,
        on                ? 0x517ca1
        : hover == 20 + k ? 0x415570
                          : linec,
        12);
    box(x + 1, 74, width - 2, 105, on ? 0x15263c : panel, 11);
    wchar_t a[90];
    txt(x + 14, 85, width - 92, *names.a[i] ? names.a[i] : L"+ Personagem", 15,
        ink, 1);
    if (ch.found) {
      wsprintf(a, L"Nv. %d", ch.lvl);
      txt(x + width - 82, 86, 66, a, 13, ice, 1, DT_RIGHT);
      swprintf(a, 90, L"%.2f%%", ch.pct);
      txt(x + 14, 110, 100, a, 20, ink, 1);
      fmtXP(ch.xp, a);
      wcscat(a, L" EXP");
      txt(x + width - 157, 117, 142, a, 12, muted, 0, DT_RIGHT);
      box(x + 15, 148, width - 31, 4, 0x344159, 4);
      if (ch.pct > 0 && ch.pct <= 100)
        box(x + 15, 148, max(1, int((width - 31) * ch.pct / 100.)), 4,
            on ? hot : ice, 4);
      int n = 0;
      for (int j = 0; j < ch.count; j++)
        if (ch.list[j].at / 86400 == now() / 86400 && !ch.list[j].kind)
          n++;
      if (ch.ok)
        wsprintf(a, L"%d drops hoje   •   %d %s PvP", n, farm.row[i].deaths,
                 farm.row[i].deaths == 1 ? L"morte" : L"mortes");
      else
        wcscpy(a, L"Aguardando drops");
      txt(x + 14, 156, 225, a, 12, muted);
    } else
      txt(x + 14, 119, 220,
          *names.a[i] ? L"Aguardando ranking" : L"Clique para configurar", 14,
          muted);
  }
}
void sessionClock(wchar_t *a, I t, I start) {
  I diff = max(0, t - start);
  wsprintf(a, L"%02d:%02d:%02d", int(diff / 3600), int(diff / 60 % 60),
           int(diff % 60));
}
// Filter the history only. Full snapshots still drive session metrics and pagination.
bool personalLoot(S item) {
  if (equipmentTier(item))
    return true;
  constexpr S sheltoms[] = {L"Celesto", L"Mirage", L"Inferna", L"Enigma", L"Bellum",
                             L"Ordo", L"Gemma", L"Purus", L"Veritas"};
  for (S stone : sheltoms)
    if (!lstrcmpi(item, stone))
      return true;
  return false;
}
void farmPage() {
  int i = selected;
  auto &ch = farm.row[i].ch;
  auto &r = farm.row[i].run;
  int bottom = height - 49;
  wchar_t a[160], b[60], c[60];
  I t = now();
  box(0, 240, W, height - 240, bg);
  if (!anyNick()) {
    title(32, 283, 660, L"Adicione seus personagens", 32);
    txt(34, 343, 740,
        rosterBroken
            ? L"Não foi possível ler Farm26.dat. O arquivo foi preservado."
            : L"Em Personagens, adicione os nomes do ranking para acompanhar o "
              L"farm.",
        16, muted);
    return;
  }
  bool stale = !onlineFarm || t - farm.row[i].sync > 140 ||
               t - farm.row[i].loot > 80 + 60 * ((names.n + 2) / 3);
  if (job && runningFull)
    wcscpy(a, L"Atualizando EXP e drops…");
  else if (farm.row[i].sync && !farm.row[i].loot && names.n > 3)
    wcscpy(a, L"EXP sincronizada • aguardando a vez dos drops");
  else if (!farm.row[i].sync || !farm.row[i].loot)
    wcscpy(a, L"Dados incompletos • confira o nome ou a conexão");
  else {
    hm(farm.row[i].sync, b);
    hm(farm.row[i].loot, c);
    wsprintf(a, L"%sEXP %s  •  Drops %s  •  Brasília",
             stale ? L"Cache  •  " : L"", b, c);
  }
  txt(24, 251, 370, a, 13, stale ? gold : muted);
  wchar_t label[32] = L"Atualizar";
  if (max(nextFull - 10, blockUntil) > t)
    wcscpy(label, blockUntil > t ? L"Em pausa" : L"Auto • 1 min");
  button(400, 244, 111, 32, job && runningFull ? L"Buscando…" : label, 0,
         hover == 26, 13);
  button(522, 244, 138, 32, L"Nova sessão", 0, hover == 25, 13);
  button(671, 244, 124, 32, deathNotices ? L"Silenciar mortes" : L"Ativar ambos",
         deathNotices ? 0 : 1, hover == 24, 13);
  int count = 0;
  for (int j = 0; j < ch.count; j++)
    if (ch.list[j].at >= r.start && !ch.list[j].kind)
      count++;
  I dt = r.last - r.start, gain = ch.xp - r.xp;
  bool enough = r.start && dt >= 50;
  for (int j = 0; j < 5; j++) {
    int x = 22 + j * 155;
    box(x, 285, 148, 63, panel, 8);
    S labels[] = {L"Sessão", L"EXP líquida", L"EXP / hora", L"Próximo nível",
                  L"Drops totais / h"};
    txt(x + 12, 293, 130, labels[j], 12, muted, 1);
    wcscpy(a, L"—");
    if (r.start) {
      if (j == 0)
        sessionClock(a, t, r.start);
      if (j == 1)
        fmtXP(gain, a);
      if (j == 2 && enough)
        fmtXP(I(double(gain) * 3600 / dt), a);
      if (j == 3 && enough) {
        double mins = minutesToNext(i);
        if (mins > 0 && mins < 1)
          wcscpy(a, L"< 1 min");
        else if (mins >= 1 && mins < 600000)
          wsprintf(a, L"~%dh %02dmin", int(mins) / 60, int(mins) % 60);
        else if (gain <= 0)
          wcscpy(a, L"Sem ganho");
        else
          wcscpy(a, L"Calculando…");
      }
      if (j == 4 && farm.row[i].loot - r.start >= 50 &&
          !(ch.count >= 50 && ch.list[ch.count - 1].at >= r.start))
        swprintf(a, 160, L"%.1f", count * 3600. / (farm.row[i].loot - r.start));
    }
    txt(x + 12, 313, 129, a, 17, j == 1 && gain < 0 ? hot : ink, 1);
  }
  S titles[] = {L"Registros", L"Itens", L"Monstros", L"Por dia"};
  for (int k = 0; k < 4; k++)
    button(22 + k * 134, 357, 126, 32, titles[k], view == k ? 1 : 3,
           hover == 27 + k);
  int filtered = 0;
  struct Group {
    int n, ix, roll, boss;
  };
  Group list[FD] = {};
  farmRows = 0;
  for (int j = 0; j < ch.count; j++) {
    auto &d = ch.list[j];
    if ((view == 2 && d.kind) || !personalLoot(d.item))
      continue;
    ++filtered;
    int k = 0;
    for (; k < farmRows; k++) {
      auto &ref = ch.list[list[k].ix];
      if ((view == 1 && !lstrcmpi(d.item, ref.item) && d.kind == ref.kind) ||
          (view == 2 && !lstrcmpi(d.mob, ref.mob) &&
           !lstrcmpi(d.map, ref.map)) ||
          (view == 3 && d.at / 86400 == ref.at / 86400))
        break;
    }
    if (k == farmRows) {
      list[k].ix = j;
      farmRows++;
    }
    list[k].n++;
    if (d.kind == 2)
      list[k].roll++;
    if (d.kind == 1)
      list[k].boss++;
  }
  if (r.start)
    swprintf(a, 160, L"%d filtrados • Início Nv. %d  %.2f%%", filtered, r.lvl, r.pct);
  else
    wsprintf(a, L"%d  •  Celesto ou superior e 80A/B", filtered);
  txt(552, 365, 244, a, 13, muted, 0, DT_RIGHT);
  if (view == 1 || view == 2)
    for (int j = 1; j < farmRows; j++) {
      auto g = list[j];
      int k = j;
      while (k && list[k - 1].n < g.n) {
        list[k] = list[k - 1];
        k--;
      }
      list[k] = g;
    }
  shown = max(1, (bottom - 429) / 36);
  offset = max(0, min(offset, farmRows - shown));
  box(0, 396, W, 28, 0x101723);
  S cols[4][4] = {{L"Data e hora", L"Item • Celesto+ e 80A/B", L"Origem", L"Mapa"},
                  {L"Registros", L"Item • Celesto+ e 80A/B", L"Fonte", L"Último mapa"},
                  {L"Drops", L"Monstro", L"Último drop", L"Mapa"},
                  {L"Data", L"Drops de mobs", L"Boss direto", L"Roleta"}};
  int xs[] = {26, 158, 370, 547, 806};
  for (int j = 0; j < 4; j++)
    txt(xs[j], 401, xs[j + 1] - xs[j] - 10, cols[view][j], 13, muted, 1);
  if (!farmRows)
    txt(26, 431, 700,
        ch.ok ? L"Nenhum drop de Celesto ou superior e nenhum equipamento 80A/80B."
              : L"Aguardando o histórico do site…",
        14, muted);
  for (int j = 0; j < shown && j + offset < farmRows; j++) {
    int y = 427 + j * 36;
    auto &g = list[j + offset];
    auto &d = ch.list[g.ix];
    S origin = d.kind == 2 ? L"Roleta" : d.kind == 1 ? L"Boss" : L"Monstro";
    wchar_t day[18], clock[15];
    dateLabel(d.at, day);
    hm(d.at, clock);
    if (view == 0)
      wsprintf(a, L"%s  %s", day, clock);
    else if (view == 3)
      wcscpy(a, day);
    else
      wsprintf(a, L"%d", g.n);
    txt(26, y + 6, 124, a, 14, ice, 1);
    if (view == 3) {
      wsprintf(a, L"%d", g.n - g.roll - g.boss);
      wsprintf(b, L"%d", g.boss);
      wsprintf(c, L"%d", g.roll);
    } else if (view == 0 && d.kind)
      wsprintf(b, L"%s • %s", origin, d.mob);
    txt(158, y + 6, 201,
        view == 3   ? a
        : view == 2 ? d.mob
                    : d.item,
        14, ink, 1);
    txt(370, y + 6, 168,
        view == 3   ? b
        : view == 2 ? clock
        : view == 1 ? origin
        : d.kind    ? b
                    : d.mob,
        14, d.kind ? gold : muted);
    txt(547, y + 6, 245, view == 3 ? c : d.map, 14, muted);
    divider(24, y + 34, 770);
  }
  divider(0, bottom, W);
  button(22, bottom + 9, 162, 31, L"Testar voz PvP", 0, hover == 33, 13);
  S mode = !warn      ? L"Avisos desligados"
           : watching ? (waitToken ? L"Log em tempo real" : L"Log a cada 2 s")
                      : L"Log não localizado";
  if (warn) {
    if (farm.signal)
      hm(farm.signal, b);
    else
      wcscpy(b, L"—");
    wsprintf(a, L"%s  •  PvP %s  •  Sinais locais: %d  (%s)", mode,
             blockUntil > t                  ? L"em pausa"
             : lastPvOk && t - lastPvOk < 35 ? L"10 s"
                                             : L"pendente",
             farm.unknown, b);
  } else
    wcscpy(a, mode);
  txt(196, bottom + 5, 485, a, 13, muted);
  S hint = !warn ? L"Monitoramento de mortes pausado. Ative um aviso para retomar."
           : !deathNotices ? L"Mortes sem avisos • a contagem continua para todos os personagens."
           : deathNotices == pvpNotice ? L"Somente PvP confirmado • avisos do log local desligados."
           : L"Mobs / log avisa só na tela. O jogo não distingue mobs de PvP no log.";
  if (hover == 36) hint = L"PvP controla voz e aviso na tela para todos os personagens.";
  if (hover == 37) hint = L"Vida zerada no log pode ser mob ou PvP. Este aviso não tem som.";
  if (hover == 24 && deathNotices) hint = L"Silencia as mortes sem alterar os avisos de drops ou eventos.";
  if (hover == 33) hint = L"O teste manual funciona mesmo com os avisos de morte silenciados.";
  txt(196, bottom + 24, 486, hint, 12, muted);
  btn(31, 694, bottom + 7, 47, L"▲");
  btn(32, 747, bottom + 7, 47, L"▼");
}
