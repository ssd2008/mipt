#include <algorithm>
#include <iostream>
#include <vector>

struct Event {
  long long x;
  long long y1;
  long long y2;
  int delta;
};

std::vector<long long> ys;
std::vector<int> cover;
std::vector<long long> covered_length;

void Update(int v, int tl, int tr, int l, int r, int delta) {
  if (r < tl || tr < l) {
    return;
  }
  if (l <= tl && tr <= r) {
    cover[v] += delta;
  } else {
    int tm = (tl + tr) / 2;
    Update(2 * v, tl, tm, l, r, delta);
    Update(2 * v + 1, tm + 1, tr, l, r, delta);
  }

  if (cover[v] > 0) {
    covered_length[v] = ys[tr + 1] - ys[tl];
  } else if (tl == tr) {
    covered_length[v] = 0;
  } else {
    covered_length[v] = covered_length[2 * v] + covered_length[2 * v + 1];
  }
}

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);

  int n;
  std::cin >> n;
  std::vector<Event> events;
  events.reserve(2 * n);
  ys.reserve(2 * n);

  for (int i = 0; i < n; ++i) {
    long long x1;
    long long y1;
    long long x2;
    long long y2;
    std::cin >> x1 >> y1 >> x2 >> y2;
    if (x1 == x2 || y1 == y2) {
      continue;
    }
    events.push_back({x1, y1, y2, 1});
    events.push_back({x2, y1, y2, -1});
    ys.push_back(y1);
    ys.push_back(y2);
  }

  if (events.empty()) {
    std::cout << 0 << '\n';
    return 0;
  }

  std::sort(events.begin(), events.end(),
            [](const Event& a, const Event& b) { return a.x < b.x; });
  std::sort(ys.begin(), ys.end());
  ys.erase(std::unique(ys.begin(), ys.end()), ys.end());

  int segments = static_cast<int>(ys.size()) - 1;
  cover.resize(4 * segments, 0);
  covered_length.resize(4 * segments, 0);

  long long ans = 0;
  long long prev_x = events[0].x;

  for (const Event& event : events) {
    ans += (event.x - prev_x) * covered_length[1];

    int l = std::lower_bound(ys.begin(), ys.end(), event.y1) - ys.begin();
    int r = std::lower_bound(ys.begin(), ys.end(), event.y2) - ys.begin();

    Update(1, 0, segments - 1, l, r - 1, event.delta);
    prev_x = event.x;
  }

  std::cout << ans << '\n';
}
