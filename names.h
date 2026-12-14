using Nick = wchar_t[32];
struct Names {
  int n;
  Nick *a;
  int *index;
  unsigned mask;
  unsigned hash(S s) const {
    unsigned v = 2166136261u;
    while (*s) {
      unsigned x = *s++;
      if (x >= 'A' && x <= 'Z')
        x += 32;
      v = (v ^ x) * 16777619u;
    }
    return v & mask;
  }
  void buildIndex() {
    if (n < 8 || index)
      return;
    unsigned size = 16;
    while (size / 2 < (unsigned)n)
      size *= 2;
    index = (int *)calloc(size, sizeof(int));
    if (!index)
      return;
    mask = size - 1;
    for (int j = 0; j < n; j++) {
      unsigned h = hash(a[j]);
      while (index[h])
        h = (h + 1) & mask;
      index[h] = j + 1;
    }
  }
  bool alloc(int size) {
    auto data = (Nick *)calloc(max(size, 1), sizeof(Nick));
    if (!data)
      return false;
    free(index);
    index = nullptr;
    free(a);
    a = data;
    n = size;
    return true;
  }
  bool copy(const Names &src) {
    if (!alloc(src.n))
      return false;
    if (n)
      memcpy(a, src.a, n * sizeof(Nick));
    return true;
  }
  bool same(const Names &src) const {
    return n == src.n && (!n || !memcmp(a, src.a, n * sizeof(Nick)));
  }
  int find(S s) const {
    if (index) {
      for (unsigned h = hash(s); index[h]; h = (h + 1) & mask) {
        int j = index[h] - 1;
        if (!_wcsicmp(a[j], s))
          return j;
      }
      return -1;
    }
    for (int i = 0; i < n; i++)
      if (!_wcsicmp(a[i], s))
        return i;
    return -1;
  }
} names;
