#include <cassert>
#include <iostream>
#include <utility>
#include <vector>

using Key = std::pair<long long, int>;

struct Node {
  Key key;
  unsigned long long priority = 0;
  int size = 1;
  long long coins = 0;
  long long pending = 0;
  Node* left = nullptr;
  Node* right = nullptr;
};

unsigned long long NextPriority(unsigned long long& state) {
  constexpr unsigned long long step = 0x9e3779b97f4a7c15ULL;
  constexpr unsigned long long first_factor = 0xbf58476d1ce4e5b9ULL;
  constexpr unsigned long long second_factor = 0x94d049bb133111ebULL;
  constexpr int first_shift = 30;
  constexpr int second_shift = 27;
  constexpr int final_shift = 31;
  state += step;
  unsigned long long value = state;
  value = (value ^ (value >> first_shift)) * first_factor;
  value = (value ^ (value >> second_shift)) * second_factor;
  return value ^ (value >> final_shift);
}

int Size(const Node* node) { return node == nullptr ? 0 : node->size; }

void Pull(Node* node) { node->size = Size(node->left) + 1 + Size(node->right); }

void AddCoin(Node* node, long long amount) {
  if (node != nullptr) {
    node->coins += amount;
    node->pending += amount;
  }
}

void Push(Node* node) {
  if (node->pending != 0) {
    AddCoin(node->left, node->pending);
    AddCoin(node->right, node->pending);
    node->pending = 0;
  }
}

Node* Merge(Node* left, Node* right) {
  if (left == nullptr || right == nullptr) {
    return left == nullptr ? right : left;
  }
  if (left->priority > right->priority) {
    Push(left);
    left->right = Merge(left->right, right);
    Pull(left);
    return left;
  }
  Push(right);
  right->left = Merge(left, right->left);
  Pull(right);
  return right;
}

std::pair<Node*, Node*> Split(Node* node, Key bound) {
  if (node == nullptr) {
    return {nullptr, nullptr};
  }
  Push(node);
  if (node->key < bound) {
    auto [middle, right] = Split(node->right, bound);
    node->right = middle;
    Pull(node);
    return {node, right};
  }
  auto [left, middle] = Split(node->left, bound);
  node->left = middle;
  Pull(node);
  return {left, node};
}

Node* Erase(Node* node, Key key) {
  assert(node != nullptr);
  Push(node);
  if (node->key == key) {
    Node* rest = Merge(node->left, node->right);
    node->left = nullptr;
    node->right = nullptr;
    Pull(node);
    return rest;
  }
  if (key < node->key) {
    node->left = Erase(node->left, key);
  } else {
    node->right = Erase(node->right, key);
  }
  Pull(node);
  return node;
}

int Rank(const Node* node, long long score) {
  int rank = 0;
  while (node != nullptr) {
    if (node->key.first > score) {
      rank += 1 + Size(node->right);
      node = node->left;
    } else {
      node = node->right;
    }
  }
  return rank;
}

void Finish(Node* node) {
  if (node != nullptr) {
    Push(node);
    Finish(node->left);
    Finish(node->right);
  }
}

int main() {
  std::ios_base::sync_with_stdio(false);
  std::cin.tie(0);
  std::cout.tie(0);

  int n;
  int q;
  std::cin >> n >> q;
  std::vector<Node> players(n + 1);
  unsigned long long state =
      reinterpret_cast<unsigned long long>(players.data());
  Node* root = nullptr;
  for (int id = 1; id <= n; ++id) {
    players[id].key = {0, id};
    players[id].priority = NextPriority(state);
    root = Merge(root, &players[id]);
  }
  for (int i = 0; i < q; ++i) {
    int id;
    long long delta;
    std::cin >> id >> delta;
    Node* player = &players[id];
    long long old_score = player->key.first;
    long long new_score = old_score + delta;

    int old_rank = Rank(root, old_score);
    root = Erase(root, player->key);
    long long low = old_score;
    long long high = new_score;
    if (low > high) {
      std::swap(low, high);
    }
    auto [left, tail] = Split(root, {low, 0});
    auto [middle, right] = Split(tail, {high, 0});
    AddCoin(middle, 1);
    root = Merge(left, Merge(middle, right));

    int new_rank = Rank(root, new_score);
    int rank_change = new_rank - old_rank;
    player->coins += rank_change < 0 ? -rank_change : rank_change;
    player->key.first = new_score;
    auto [before, after] = Split(root, player->key);
    root = Merge(Merge(before, player), after);
  }
  Finish(root);
  for (int id = 1; id <= n; ++id) {
    std::cout << players[id].coins << '\n';
  }
}
