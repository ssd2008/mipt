#include <iostream>
#include <string>

struct Node {
  int key;
  int size;
  bool red;
  Node* left;
  Node* right;
};

int Size(const Node* node) { return node == nullptr ? 0 : node->size; }

bool IsRed(const Node* node) { return node != nullptr && node->red; }

void Pull(Node* node) { node->size = Size(node->left) + 1 + Size(node->right); }

Node* RotateLeft(Node* node) {
  Node* top = node->right;
  node->right = top->left;
  top->left = node;
  top->red = node->red;
  node->red = true;
  Pull(node);
  Pull(top);
  return top;
}

Node* RotateRight(Node* node) {
  Node* top = node->left;
  node->left = top->right;
  top->right = node;
  top->red = node->red;
  node->red = true;
  Pull(node);
  Pull(top);
  return top;
}

void FlipColors(Node* node) {
  node->red = !node->red;
  node->left->red = !node->left->red;
  node->right->red = !node->right->red;
}

Node* Fix(Node* node) {
  if (IsRed(node->right) && !IsRed(node->left)) {
    node = RotateLeft(node);
  }
  if (IsRed(node->left) && IsRed(node->left->left)) {
    node = RotateRight(node);
  }
  if (IsRed(node->left) && IsRed(node->right)) {
    FlipColors(node);
  }
  Pull(node);
  return node;
}

Node* Insert(Node* node, int key) {
  if (node == nullptr) {
    Node* leaf = new Node;
    leaf->key = key;
    leaf->size = 1;
    leaf->red = true;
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
  return Fix(node);
}

Node* MoveRedLeft(Node* node) {
  FlipColors(node);
  if (IsRed(node->right->left)) {
    node->right = RotateRight(node->right);
    node = RotateLeft(node);
    FlipColors(node);
  }
  return node;
}

Node* MoveRedRight(Node* node) {
  FlipColors(node);
  if (IsRed(node->left->left)) {
    node = RotateRight(node);
    FlipColors(node);
  }
  return node;
}

Node* EraseMin(Node* node) {
  if (node->left == nullptr) {
    delete node;
    return nullptr;
  }
  if (!IsRed(node->left) && !IsRed(node->left->left)) {
    node = MoveRedLeft(node);
  }
  node->left = EraseMin(node->left);
  return Fix(node);
}

Node* Erase(Node* node, int key) {
  if (key < node->key) {
    if (!IsRed(node->left) && !IsRed(node->left->left)) {
      node = MoveRedLeft(node);
    }
    node->left = Erase(node->left, key);
  } else {
    if (IsRed(node->left)) {
      node = RotateRight(node);
    }
    if (key == node->key && node->right == nullptr) {
      delete node;
      return nullptr;
    }
    if (!IsRed(node->right) && !IsRed(node->right->left)) {
      node = MoveRedRight(node);
    }
    if (key == node->key) {
      Node* next = node->right;
      while (next->left != nullptr) {
        next = next->left;
      }
      node->key = next->key;
      node->right = EraseMin(node->right);
    } else {
      node->right = Erase(node->right, key);
    }
  }
  return Fix(node);
}

bool Exists(const Node* node, int key) {
  while (node != nullptr && node->key != key) {
    node = key < node->key ? node->left : node->right;
  }
  return node != nullptr;
}

const Node* Neighbor(const Node* node, int key, bool successor) {
  const Node* best = nullptr;
  while (node != nullptr) {
    if (successor) {
      if (node->key > key) {
        best = node;
        node = node->left;
      } else {
        node = node->right;
      }
    } else if (node->key < key) {
      best = node;
      node = node->right;
    } else {
      node = node->left;
    }
  }
  return best;
}

const Node* Kth(const Node* node, int k) {
  if (node == nullptr) {
    return nullptr;
  }
  int left_size = Size(node->left);
  if (k < left_size) {
    return Kth(node->left, k);
  }
  if (k > left_size) {
    return Kth(node->right, k - left_size - 1);
  }
  return node;
}

void Print(const Node* node) {
  if (node == nullptr) {
    std::cout << "none\n";
  } else {
    std::cout << node->key << '\n';
  }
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

  Node* root = nullptr;
  std::string command;
  int x;
  while (std::cin >> command >> x) {
    if (command == "insert") {
      root = Insert(root, x);
      root->red = false;
    } else if (command == "delete") {
      if (Exists(root, x)) {
        if (!IsRed(root->left) && !IsRed(root->right)) {
          root->red = true;
        }
        root = Erase(root, x);
        if (root != nullptr) {
          root->red = false;
        }
      }
    } else if (command == "exists") {
      std::cout << (Exists(root, x) ? "true\n" : "false\n");
    } else if (command == "next") {
      Print(Neighbor(root, x, true));
    } else if (command == "prev") {
      Print(Neighbor(root, x, false));
    } else {
      Print(x >= 0 && x < Size(root) ? Kth(root, x) : nullptr);
    }
  }
  Destroy(root);
}
