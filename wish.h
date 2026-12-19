// Preferences are local. Only an explicitly selected item name enters TTS.
struct Wish {
  wchar_t name[96];
  int tier;
};
constexpr Wish inventory[] = {
    {L"Adaga Arcana", 1},
    {L"Adaga Noturna", 2},
    {L"Arco do Trovão", 1},
    {L"Arco Onda", 2},
    {L"Armadura Demoníaca", 2},
    {L"Armadura Minotauro", 1},
    {L"Botas Santas", 1},
    {L"Botas Wyvern", 2},
    {L"Bracelete de Metal", 1},
    {L"Bracelete Titan", 2},
    {L"Escudo Sintético", 1},
    {L"Escudo Titã", 2},
    {L"Espada da Vingança", 2},
    {L"Espada Salamandra", 1},
    {L"Fantasma Nkeez", 1},
    {L"Fantasma Pejula", 2},
    {L"Foice Oráculo", 2},
    {L"Garra Salamandra", 2},
    {L"Garra Titã", 1},
    {L"Hiper Foice", 1},
    {L"Lança Mística", 1},
    {L"Luvas Santas", 1},
    {L"Machado Ancião", 2},
    {L"Machado do Caos", 1},
    {L"Martelo Brutal", 1},
    {L"Martelo Gladiador", 2},
    {L"Orbital da Criação", 1},
    {L"Orbital Mundane", 2},
    {L"Punhos Magikos", 1},
    {L"Punhos Phobos", 2},
    {L"Roupão Alquimista", 2},
    {L"Roupão da Salvação", 1},
    {L"Varinha dos Apóstolos", 1},
};
constexpr int maxWishes = 96;
struct WishList {
  DWORD magic;
  int n;
  Wish items[maxWishes];
} wishes;
wchar_t wishPath[MAX_PATH + 40], seenPath[MAX_PATH + 40];

bool wishPanel;
int wishPage, wishFilter = 1, wishCount;
#include "drop_catalog.h"
Wish *options;
bool equalWish(const Wish &a, S name, int tier) {
  return tier == a.tier && !lstrcmpi(a.name, name);
}
int findWish(S name, int tier) {
  for (int i = 0; i < wishes.n; i++)
    if (equalWish(wishes.items[i], name, tier))
      return i;
  return -1;
}
bool wanted(const RareItem &d) { return findWish(d.item, d.tier) >= 0; }
void dropPhrase(const Wish &w, wchar_t (&out)[64]) {
  // Use just the public item name. Keep the spoken tier distinct for similar
  // items.
  swprintf(out, 64, L"Drop de %.40ls, oitenta %ls", w.name,
           w.tier == 1 ? L"á" : L"bê");
  for (auto c = out; *c; c++)
    if (*c < 32 || wcschr(L"|\"<>", *c))
      *c = L' ';
}
bool queueDropVoice(bool reset) {
  if (reset)
    wishScan = 0;
  if (!tracking || synthProcess || (p.sound != 1 && p.sound != 3))
    return false;
  while (wishScan < wishes.n) {
    wchar_t line[64] = {};
    dropPhrase(wishes.items[wishScan++], line);
    VoiceKey key(line);
    if (!key.ready() && !key.blocked() && runSynth(key)) {
      SetTimer(win, 5, 1000, 0);
      return true;
    }
  }
  return false;
}
void loadWishes() {
  wsprintf(wishPath, L"%s\\DropsVoz.dat", dataRoot);
  wsprintf(seenPath, L"%s\\DropsVistos.dat", dataRoot);
  WishList w = {};
  bool ok = farmRead(wishPath, &w, sizeof w) && w.magic == 0x31524457 &&
            w.n >= 0 && w.n <= maxWishes;
  for (int i = 0; ok && i < w.n; i++)
    ok = w.items[i].name[0] && !w.items[i].name[95] &&
         (w.items[i].tier == 1 || w.items[i].tier == 2);
  wishes = ok ? w : WishList{0x31524457};
  dropCatalog.load();
}
void chooseWish(S name, int tier) {
  auto next = wishes;
  int i = findWish(name, tier);
  if (i >= 0) {
    --next.n;
    memmove(next.items + i, next.items + i + 1, (next.n - i) * sizeof(Wish));
    next.items[next.n] = {};
  } else {
    if (next.n >= maxWishes) {
      MessageBox(world,
                 L"Lista cheia. Desmarque um item antes de adicionar outro.",
                 L"Drops", MB_OK);
      return;
    }
    auto &w = next.items[next.n++];
    w.tier = tier;
    lstrcpyn(w.name, name, 96);
  }
  if (!farmWrite(wishPath, &next, sizeof next)) {
    MessageBox(world, L"Não foi possível salvar a seleção.", L"Drops",
               MB_ICONWARNING);
    return;
  }
  wishes = next;
  wishScan = 0;
  if (tracking && !testing && win && !synthProcess)
    queueDropVoice(true);
}
void buildOptions() {
  if (!wishFilter) {
    options = wishes.items;
    wishCount = wishes.n;
  } else {
    int offset = wishFilter == 1 ? 0 : dropCatalog.firstB;
    options = dropCatalog.items ? dropCatalog.items + offset : nullptr;
    wishCount =
        (wishFilter == 1 ? dropCatalog.firstB : dropCatalog.count) - offset;
  }
  wishPage = max(0, min(wishPage, max(0, (wishCount - 1) / 12)));
}
int visibleDrops[50];
bool matchesDrop(const RareItem &item, S query) {
  const S fields[] = {item.nick, item.item, item.mob, item.map};
  while (*query) {
    while (iswspace(*query)) ++query;
    if (!*query) break;
    S end = query;
    while (*end && !iswspace(*end)) ++end;
    bool found = false;
    for (S field : fields)
      if (*field && FindNLSStringEx(LOCALE_NAME_INVARIANT,
                                   FIND_FROMSTART | NORM_IGNORECASE | NORM_IGNORENONSPACE,
                                   field, -1, query, int(end - query),
                                   nullptr, nullptr, nullptr, 0) >= 0) {
        found = true;
        break;
      }
    if (!found) return false;
    query = end;
  }
  return true;
}
void indexDrops() {
  totalMatches = 0;
  for (int i = 0; i < feed.count; i++)
    if ((!filterTier || feed.rows[i].tier == filterTier) && matchesDrop(feed.rows[i], dropQuery))
      visibleDrops[totalMatches++] = i;
  pageStart = max(0, min(pageStart, max(0, totalMatches - perView)));
}
void wishlistView() {
  buildOptions();
  wchar_t a[80];
  wsprintf(a, L"Marcados (%d)", wishes.n);
  button(23, 121, 70, 32, L"80A", wishFilter == 1, dropHover == 11);
  button(99, 121, 70, 32, L"80B", wishFilter == 2, dropHover == 12);
  button(175, 121, 133, 32, a, !wishFilter, dropHover == 13);
  txt(322, 128, 407,
      !tracking      ? L"Ative o monitoramento para receber avisos."
      : p.sound == 0 ? L"Sem som • ative a voz nas configurações."
      : p.sound == 2 ? L"Som do Windows • escolha Voz HD para ouvir o nome."
                     : L"Marque os itens para ouvir o nome e a categoria.",
      13, muted, 0, DT_RIGHT);
  if (!wishCount)
    txt(20, 286, 718,
        L"Nenhum item marcado. Escolha uma estrela em 80A ou 80B.", 15, muted,
        0, DT_CENTER);
  for (int n = 0; n < 12 && n + wishPage * 12 < wishCount; n++) {
    auto &w = options[n + wishPage * 12];
    int x = 22 + (n % 2) * 361, y = 168 + n / 2 * 55;
    bool on = findWish(w.name, w.tier) >= 0;
    box(x, y, 352, 48,
        dropHover == 20 + n ? 0x273c56
        : on                ? 0x1c3147
                            : panel,
        8);
    txt(x + 10, y + 8, 30, on ? L"★" : L"☆", 21, on ? gold : muted, 0,
        DT_CENTER, L"Segoe UI Symbol");
    txt(x + 48, y + 13, 242, w.name, 14, on ? ink : 0xc4cee0, 1);
    txt(x + 291, y + 13, 51, w.tier == 1 ? L"80A" : L"80B", 14,
        w.tier == 1 ? ice : gold, 1, DT_CENTER);
  }
}
void ageLabel(wchar_t *dst) {
  if (tracking && (worldError || now() < blockUntil)) {
    wcscpy(dst, L"Conexão em espera • nova tentativa");
    return;
  }
  if (!feed.count) {
    wcscpy(dst, L"Aguardando drops");
    return;
  }
  if (!feed.rows[0].time || feed.rows[0].dateOnly) {
    wsprintf(dst, L"%d registros carregados", feed.count);
    return;
  }
  I dt = max(0LL, now() - feed.rows[0].time);
  if (dt < 60)
    wcscpy(dst, L"Último drop agora");
  else if (dt < 3600)
    wsprintf(dst, L"Último drop há %d min", int(dt / 60));
  else if (dt < 86400)
    wsprintf(dst, L"Último drop há %d h %d min", int(dt / 3600),
             int(dt / 60 % 60));
  else
    wsprintf(dst, L"Último drop há %d dia(s)", int(dt / 86400));
}
