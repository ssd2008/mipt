#include <algorithm>
#include <iostream>
#include <vector>

struct Query {
  int l;
  int r;
  int x;
  int y;
};

std::vector<std::vector<int>> tree;
std::vector<int> a;

void Build(int v, int l, int r) {
  if (l == r) {
    tree[v].push_back(a[l]);
    return;
  }

  int m = (l + r) / 2;
  Build(2 * v, l, m);
  Build(2 * v + 1, m + 1, r);

  tree[v].resize(tree[2 * v].size() + tree[2 * v + 1].size());
  std::merge(tree[2 * v].begin(), tree[2 * v].end(), tree[2 * v + 1].begin(),
             tree[2 * v + 1].end(), tree[v].begin());
}

int Get(int v, int tl, int tr, const Query& query) {
  if (tr < query.l || query.r < tl) {
    return 0;
  }
  if (query.l <= tl && tr <= query.r) {
    auto left_it = std::lower_bound(tree[v].begin(), tree[v].end(), query.x);
    auto right_it = std::upper_bound(tree[v].begin(), tree[v].end(), query.y);
    return static_cast<int>(right_it - left_it);
  }

  int tm = (tl + tr) / 2;
  int left = Get(2 * v, tl, tm, query);
  int right = Get(2 * v + 1, tm + 1, tr, query);
  return left + right;
}

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(0);

  int n;
  int q;
  std::cin >> n >> q;
  a.resize(n + 1);
  tree.resize(4 * n);

  for (int i = 1; i <= n; ++i) {
    std::cin >> a[i];
  }
  Build(1, 1, n);

  for (int i = 0; i < q; ++i) {
    int l;
    int r;
    int x;
    int y;
    std::cin >> l >> r >> x >> y;

    Query query{l, r, x, y};
    std::cout << Get(1, 1, n, query) << '\n';
  }
}
