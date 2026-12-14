constexpr int BEGIN_BOSS = 33;
bool tracked(int i) { return i < 9 || i >= BEGIN_BOSS; }
bool boss(int i) { return i < 6 || i >= BEGIN_BOSS; }
struct SiteInfo {
  wchar_t map[72];
  wchar_t image[144];
  int misses, lastDay, change;
  bool confirmed;
};
struct Daily {
  int version, mask;
  I stamp;
  Event entries[64];
  SiteInfo site[64];
  int count;
  bool full;
};
Daily cache;
bool manual[64], busy = false, failed = false;
HANDLE helper;
wchar_t dailyPath[MAX_PATH + 24];
void schedule(bool);
void refresh();
void resetDaily(Daily &d) {
  d = {};
  d.version = 2;
  memcpy(d.entries, base, sizeof base);
  d.count = BEGIN_BOSS;
  d.full = true;
}
bool readDaily(Daily &d) {
  FILE *f = _wfopen(dailyPath, L"rb");
  if (!f)
    return false;
  Daily tmp = {};
  size_t bytes = fread(&tmp, 1, sizeof tmp, f);
  fclose(f);
  if (bytes == 3584 && tmp.version == 1) {
    tmp.version = 2;
    tmp.count = BEGIN_BOSS;
    tmp.full = tmp.mask == 511;
    for (int i = 0; i < 9; i++)
      tmp.site[i].confirmed = (tmp.mask & (1 << i)) != 0;
  } else if (bytes != sizeof tmp || tmp.version != 2)
    return false;
  if (tmp.mask < 0 || tmp.mask > 511 || tmp.stamp <= 0 ||
      tmp.count < BEGIN_BOSS || tmp.count > 64)
    return false;
  for (int i = 0; i < tmp.count; i++)
    if (tracked(i)) {
      auto &e = tmp.entries[i];
      auto &v = tmp.site[i];
      if (e.name[47] || !*e.name || e.times[143] || !valid(e.times) ||
          e.days < 1 || e.days > 127 || v.map[71] || v.image[143] ||
          v.change < 0 || v.change > 4 || v.misses < 0 || v.misses > 2)
        return false;
    }
  d = tmp;
  return true;
}
bool active(int i) {
  if (i >= 9 && i < BEGIN_BOSS)
    return i < p.count;
  return i < cache.count && (manual[i] || cache.site[i].misses < 2);
}
struct Choice {
  wchar_t key[48];
  Event event;
  int custom;
};
Choice choices[64 - BEGIN_BOSS];
void remember() {
  for (int i = BEGIN_BOSS; i < cache.count; i++) {
    auto &v = choices[i - BEGIN_BOSS];
    wcscpy(v.key, cache.entries[i].name);
    v.event = p.e[i];
    v.custom = manual[i];
  }
}
void restore(int i) {
  for (auto &v : choices)
    if (!v.key[47] && !lstrcmpi(v.key, cache.entries[i].name) &&
        !v.event.name[47] && !v.event.times[143] && valid(v.event.times) &&
        v.event.days >= 1 && v.event.days <= 127 && v.event.lead >= 0 &&
        v.event.lead <= 1440) {
      p.e[i] = v.event;
      manual[i] = v.custom == 1;
      break;
    }
}
S action[] = {L"", L"Adicionado", L"Desativado", L"Reativado",
              L"Horários alterados"};
void notice() {
  int n = 0, k = 0;
  for (int i = 0; i < cache.count; i++)
    if (tracked(i) && cache.site[i].change && !manual[i]) {
      n++;
      k = i;
    }
  if (!n)
    return;
  NOTIFYICONDATA notify = ni;
  notify.uFlags = NIF_INFO;
  notify.dwInfoFlags = NIIF_INFO | NIIF_NOSOUND;
  wcscpy(notify.szInfoTitle, L"Aesir Radar • Agenda atualizada");
  if (n == 1)
    wsprintf(notify.szInfo, L"%s — %s", cache.entries[k].name,
             action[cache.site[k].change]);
  else
    wsprintf(notify.szInfo,
             L"%d alterações. Clique no horário de atualização para ver os "
             L"detalhes.",
             n);
  Shell_NotifyIcon(NIM_MODIFY, &notify);
}
void darkFrame(HWND);
INT_PTR CALLBACK report(HWND h, UINT m, WPARAM w, LPARAM) {
  if (m == WM_INITDIALOG) {
    darkFrame(h);
    wchar_t info[12288] = {}, line[430];
    int changes = 0;
    if (cache.stamp) {
      ULARGE_INTEGER u;
      u.QuadPart = (cache.stamp + 11644473600LL) * 10000000;
      FILETIME ft{u.LowPart, u.HighPart};
      SYSTEMTIME st;
      FileTimeToSystemTime(&ft, &st);
      wsprintf(
          info,
          L"Última consulta em %02d/%02d/%d às %02d:%02d (Brasília)\r\n\r\n",
          st.wDay, st.wMonth, st.wYear, st.wHour, st.wMinute);
    }
    if (busy)
      wcscat(info, L"Consultando o site…\r\n");
    if (failed)
      wcscat(info, L"Falha na consulta. Agenda anterior mantida.\r\n");
    for (int i = 0; i < cache.count; i++)
      if (tracked(i) && cache.site[i].change) {
        wsprintf(line, L"%s — %s%s\r\n", action[cache.site[i].change],
                 cache.entries[i].name,
                 manual[i] ? L" (horário manual preservado)" : L"");
        wcscat(info, line);
        changes++;
      }
    if (!changes)
      wcscat(info, L"Nenhuma alteração registrada.\r\n");
    wcscat(info, L"\r\nFontes e disponibilidade\r\n");
    for (int i = 0; i < cache.count; i++)
      if (tracked(i)) {
        auto &v = cache.site[i];
        S state = manual[i]       ? L"Manual"
                  : v.misses >= 2 ? L"Inativo"
                  : v.misses      ? L"Aguardando confirmação"
                  : !v.confirmed  ? L"Último horário disponível"
                  : i == 8 && !wcscmp(cache.entries[i].times,L"22:00") ? L"Portão 21:55 • início 22:00"
                                  : L"Site do Aesir";
        wsprintf(line, L"%s — %s%s%s\r\n", cache.entries[i].name, state,
                 *v.map ? L" • " : L"", v.map);
        wcscat(info, line);
      }
    wcscat(info, L"\r\nPara voltar à agenda automática, edite a linha, escolha "
                 L"Usar site e salve.");
    SetDlgItemText(h, 200, info);
    SetFocus(GetDlgItem(h, 1));
    return FALSE;
  }
  if (m == WM_CTLCOLORDLG || m == WM_CTLCOLORSTATIC || m == WM_CTLCOLOREDIT) {
    auto dc = (HDC)w;
    SetTextColor(dc, RGB(220, 231, 249));
    SetBkColor(dc, RGB(13, 17, 27));
    SetDCBrushColor(dc, RGB(13, 17, 27));
    return (INT_PTR)GetStockObject(DC_BRUSH);
  }
  if (m == WM_COMMAND && (LOWORD(w) == 1 || LOWORD(w) == 2)) {
    EndDialog(h, 1);
    return TRUE;
  }
  return FALSE;
}
