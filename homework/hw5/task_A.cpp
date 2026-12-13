#include <iostream>

constexpr int cModulo = 1000000000;

struct Node {
  long long key;
  int height;
  Node* left;
  Node* right;
};

int Height(const Node* node) { return node == nullptr ? 0 : node->height; }

void Pull(Node* node) {
  node->height = 1 + std::max(Height(node->left), Height(node->right));
}

int Balance(const Node* node) {
  return Height(node->left) - Height(node->right);
}

Node* RotateLeft(Node* node) {
  Node* top = node->right;
  node->right = top->left;
  top->left = node;
  Pull(node);
  Pull(top);
  return top;
}

Node* RotateRight(Node* node) {
  Node* top = node->left;
  node->left = top->right;
  top->right = node;
  Pull(node);
  Pull(top);
  return top;
}

Node* Insert(Node* node, long long key) {
  if (node == nullptr) {
    Node* leaf = new Node;
    leaf->key = key;
    leaf->height = 1;
    leaf->left = nullptr;
    leaf->right = nullptr;
    return leaf;
  }
  if (key < node->key) {
    node->left = Insert(node->left, key);
  } else if (key > node->key) {
    node->right = Insert(node->right, key);
  } else {
    return node;
  }
  Pull(node);
  int balance = Balance(node);
  if (balance > 1) {
    if (Balance(node->left) < 0) {
      node->left = RotateLeft(node->left);
    }
    return RotateRight(node);
  }
  if (balance < -1) {
    if (Balance(node->right) > 0) {
      node->right = RotateRight(node->right);
    }
    return RotateLeft(node);
  }
  return node;
}

long long LowerBound(const Node* node, long long key, long long best) {
  if (node == nullptr) {
    return best;
  }
  if (node->key < key) {
    return LowerBound(node->right, key, best);
  }
  return LowerBound(node->left, key, node->key);
}

void Destroy(Node* node) {
  if (node != nullptr) {
    Destroy(node->left);
    Destroy(node->right);
    delete node;
  }
}

int main() {
  std::ios_base::sync_with_stdio(false);
  std::cin.tie(0);
  std::cout.tie(0);

  int q;
  std::cin >> q;
  Node* root = nullptr;
  long long last_answer = 0;
  char previous = '+';
  for (int i = 0; i < q; ++i) {
    char operation;
    long long x;
    std::cin >> operation >> x;
    if (operation == '+') {
      if (previous == '?') {
        x = (x + last_answer) % cModulo;
      }
      root = Insert(root, x);
    } else {
      last_answer = LowerBound(root, x, -1);
      std::cout << last_answer << '\n';
    }
    previous = operation;
  }
  Destroy(root);
}
