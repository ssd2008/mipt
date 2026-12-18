#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using Item = std::pair<int, int>;
using Two = std::vector<Item>;

Two Merge(const Two& left, const Two& right) {
  if (left[0] == right[0]) {
    return {left[0], std::min(left[1], right[1])};
  }
  if (left[0] < right[0]) {
    return {left[0], std::min(left[1], right[0])};
  }
  return {right[0], std::min(left[0], right[1])};
}

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(0);
  std::cout.tie(0);

  int n;
  int q;
  std::cin >> n >> q;

  std::vector<int> lg(n + 1);
  for (int len = 2; len <= n; ++len) {
    lg[len] = lg[len / 2] + 1;
  }

  std::vector<std::vector<Two>> table(lg[n] + 1, std::vector<Two>(n));
  const Item no_element{1000000001, -1};
  for (int i = 0; i < n; ++i) {
    int value;
    std::cin >> value;
    table[0][i] = {Item{value, i}, no_element};
  }

  for (int k = 1; k <= lg[n]; ++k) {
    int len = 1 << k;
    int half = len / 2;
    for (int i = 0; i + len <= n; ++i) {
      table[k][i] = Merge(table[k - 1][i], table[k - 1][i + half]);
    }
  }

  for (int query = 0; query < q; ++query) {
    int l;
    int r;
    std::cin >> l >> r;
    --l;
    --r;
    int k = lg[r - l + 1];
    Two answ = Merge(table[k][l], table[k][r - (1 << k) + 1]);
    std::cout << answ[1].first << '\n';
  }
}
