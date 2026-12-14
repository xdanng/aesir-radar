// Owned by the UI thread. The network worker only fills incoming.
// Store unique names and tiers, never player names or timestamps.
struct DropCatalog {
  Wish *items;
  int count, capacity, firstB;
  bool dirty, failed;
  wchar_t path[MAX_PATH + 40];
  int lower(S name, int tier) const {
    int lo = tier == 1 ? 0 : firstB, hi = tier == 1 ? firstB : count;
    while (lo < hi) {
      int mid = (lo + hi) / 2;
      if (lstrcmpi(items[mid].name, name) < 0)
        lo = mid + 1;
      else
        hi = mid;
    }
    return lo;
  }
  bool remember(S name, int tier) {
    if (!name || !*name || (tier != 1 && tier != 2) || wcslen(name) >= 96)
      return false;
    int j = lower(name, tier);
    if (j < count && items[j].tier == tier && !lstrcmpi(items[j].name, name))
      return true;
    if (count == capacity) {
      if (capacity >= 32768)
        return false;
      int n = capacity ? capacity * 2 : 64;
      auto *p = (Wish *)realloc(items, n * sizeof(Wish));
      if (!p)
        return false;
      items = p;
      capacity = n;
    }
    memmove(items + j + 1, items + j, (count - j) * sizeof(Wish));
    items[j] = {};
    wcscpy(items[j].name, name);
    items[j].tier = tier;
    if (tier == 1)
      firstB++;
    count++;
    dirty = true;
    return true;
  }
  void flush() {
    if (dirty && farmWrite(path, items, count * sizeof(Wish)))
      dirty = false;
  }
  void load() {
    count = firstB = 0;
    failed = dirty = false;
    wsprintf(path, L"%s\\DropsCatalogo.dat", dataRoot);
    for (auto &w : inventory)
      remember(w.name, w.tier);
    dirty = false;
    FILE *f = _wfopen(path, L"rb");
    if (f) {
      Wish w;
      int n = 0;
      while (fread(&w, sizeof w, 1, f) == 1) {
        if (++n > 32768 || w.name[95] || !remember(w.name, w.tier)) {
          failed = true;
          break;
        }
      }
      if (ferror(f) || ftell(f) != long(n * sizeof(Wish)))
        failed = true;
      fclose(f);
      dirty = false;
      if (failed) {
        wchar_t backup[MAX_PATH + 48];
        wsprintf(backup, L"%s.bak", path);
        if (MoveFileEx(path, backup, MOVEFILE_REPLACE_EXISTING)) {
          dirty = true;
          failed = false;
        }
      }
    } else if (GetLastError() != ERROR_FILE_NOT_FOUND &&
               GetFileAttributes(path) != INVALID_FILE_ATTRIBUTES)
      failed = true;
    for (int i = 0; i < wishes.n; i++)
      if (!remember(wishes.items[i].name, wishes.items[i].tier))
        failed = true;
    if (!failed)
      flush();
  }
  void observe(const RarePage &page) {
    for (int i = 0; i < page.count; i++)
      if (!remember(page.rows[i].item, page.rows[i].tier))
        failed = true;
    if (!failed)
      flush();
  }
} dropCatalog;
