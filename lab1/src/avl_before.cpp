#include <iostream>
#include <fstream>
#include <string>
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <exception>
#include <vector>
#include <utility>

struct Node {
    std::string key;
    std::uint64_t value;
    int balance = 0;
    Node* left = nullptr;
    Node* right = nullptr;
};

struct PathEntry {
    Node** link;
    int direction;
};

Node* rotateRight(Node* p) {
    Node* q = p->left;
    p->left = q->right;
    q->right = p;
    p->balance += 1 - std::min(q->balance, 0);
    q->balance += 1 + std::max(p->balance, 0);
    return q;
}

Node* rotateLeft(Node* p) {
    Node* q = p->right;
    p->right = q->left;
    q->left = p;
    p->balance -= 1 + std::max(q->balance, 0);
    q->balance -= 1 - std::min(p->balance, 0);
    return q;
}

Node* balance(Node* p) {
    if (p->balance == 2) {
        if (p->right->balance < 0) {
            p->right = rotateRight(p->right);
        }
        return rotateLeft(p);
    }
    if (p->balance == -2) {
        if (p->left->balance > 0) {
            p->left = rotateLeft(p->left);
        }
        return rotateRight(p);
    }
    return p;
}

Node* insert(Node* root, const std::string& key, std::uint64_t value, bool& ok) {
    std::vector<PathEntry> path;
    Node** link = &root;
    while (*link != nullptr) {
        Node* node = *link;
        if (key == node->key) {
            ok = false;
            return root;
        }
        if (key < node->key) {
            path.push_back({link, -1});
            link = &node->left;
        } else {
            path.push_back({link, 1});
            link = &node->right;
        }
    }
    *link = new Node{key, value};
    ok = true;
    for (auto it = path.rbegin(); it != path.rend(); ++it) {
        Node* node = *it->link;
        node->balance += it->direction;
        if (node->balance == 0) {
            break;
        }
        if (node->balance == -2 || node->balance == 2) {
            *it->link = balance(node);
            break;
        }
    }
    return root;
}

Node* erase(Node* root, const std::string& key, bool& ok) {
    std::vector<PathEntry> path;
    Node** link = &root;
    while (*link != nullptr && (*link)->key != key) {
        Node* node = *link;
        if (key < node->key) {
            path.push_back({link, -1});
            link = &node->left;
        } else {
            path.push_back({link, 1});
            link = &node->right;
        }
    }
    if (*link == nullptr) {
        ok = false;
        return root;
    }
    Node* node = *link;
    if (node->left != nullptr && node->right != nullptr) {
        Node* target = node;
        path.push_back({link, 1});
        link = &node->right;
        while ((*link)->left != nullptr) {
            path.push_back({link, -1});
            link = &(*link)->left;
        }
        node = *link;
        target->key.swap(node->key);
        std::swap(target->value, node->value);
    }
    if (node->left != nullptr) {
        *link = node->left;
    } else {
        *link = node->right;
    }
    delete node;
    ok = true;
    for (auto it = path.rbegin(); it != path.rend(); ++it) {
        Node* ancestor = *it->link;
        ancestor->balance -= it->direction;
        ancestor = balance(ancestor);
        *it->link = ancestor;
        if (ancestor->balance != 0) {
            break;
        }
    }
    return root;
}

Node* find(Node* p, const std::string& key) {
    while (p != nullptr && p->key != key) {
        if (key < p->key) {
            p = p->left;
        } else {
            p = p->right;
        }
    }
    return p;
}

void clear(Node* p) {
    while (p != nullptr) {
        if (p->left != nullptr) {
            Node* left = p->left;
            p->left = left->right;
            left->right = p;
            p = left;
        } else {
            Node* next = p->right;
            delete p;
            p = next;
        }
    }
}

void saveNodes(Node* p, std::ofstream& out) {
    std::vector<Node*> path;
    while (p != nullptr || !path.empty()) {
        while (p != nullptr) {
            path.push_back(p);
            p = p->left;
        }
        p = path.back();
        path.pop_back();
        out.put(static_cast<char>(p->key.size() - 1));
        out.write(p->key.data(), p->key.size());
        out.write(reinterpret_cast<const char*>(&p->value), sizeof(p->value));
        p = p->right;
    }
}

bool save(Node* root, const std::string& path) {
    std::ofstream out(path, std::ios::binary);

    if (!out) {
        return false;
    }

    out.write("AVL1", 4);
    saveNodes(root, out);
    out.close();

    return out.good();
}

bool load(Node*& root, const std::string& path) {
    std::ifstream in(path, std::ios::binary);

    if (!in) {
        std::error_code ec;
        bool exists = std::filesystem::exists(path, ec);

        if (ec || exists) {
            return false;
        }

        clear(root);
        root = nullptr;
        return true;
    }

    if (in.peek() == std::char_traits<char>::eof()) {
        if (in.bad()) {
            return false;
        }

        clear(root);
        root = nullptr;
        return true;
    }

    char magic[4];

    if (!in.read(magic, 4) || std::string(magic, 4) != "AVL1") {
        return false;
    }

    Node* temp = nullptr;
    std::string previous;

    try {
        while (true) {
            int len = in.get();

            if (len == std::char_traits<char>::eof()) {
                break;
            }

            std::string key(len + 1, '\0');
            std::uint64_t value;

            if (!in.read(key.data(), key.size()) ||
                !in.read(reinterpret_cast<char*>(&value), sizeof(value))) {
                clear(temp);
                return false;
            }

            for (char c : key) {
                if (c < 'a' || c > 'z') {
                    clear(temp);
                    return false;
                }
            }

            if (!previous.empty() && key <= previous) {
                clear(temp);
                return false;
            }

            previous = key;
            bool ok = false;
            temp = insert(temp, key, value, ok);
        }
    } catch (...) {
        clear(temp);
        throw;
    }

    if (in.bad()) {
        clear(temp);
        return false;
    }

    clear(root);
    root = temp;

    return true;
}

void toLower(std::string& s) {
    for (char& c : s) {
        if (c >= 'A' && c <= 'Z') {
            c = c - 'A' + 'a';
        }
    }
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    Node* root = nullptr;
    std::string cmd;

    while (std::cin >> cmd) {
        try {
            if (cmd == "+") {
                std::string key;
                std::uint64_t value;

                if (!(std::cin >> key >> value)) {
                    break;
                }

                toLower(key);

                bool ok = false;
                root = insert(root, key, value, ok);

                if (ok) {
                    std::cout << "OK\n";
                } else {
                    std::cout << "Exist\n";
                }
            } else if (cmd == "-") {
                std::string key;

                if (!(std::cin >> key)) {
                    break;
                }

                toLower(key);

                bool ok = false;
                root = erase(root, key, ok);

                if (ok) {
                    std::cout << "OK\n";
                } else {
                    std::cout << "NoSuchWord\n";
                }
            } else if (cmd == "!") {
                std::string op;
                std::string path;

                if (!(std::cin >> op >> path)) {
                    break;
                }

                bool ok = false;

                if (op == "Save") {
                    ok = save(root, path);
                } else if (op == "Load") {
                    ok = load(root, path);
                }

                if (ok) {
                    std::cout << "OK\n";
                } else {
                    std::cout << "ERROR: File error\n";
                }
            } else {
                toLower(cmd);

                Node* p = find(root, cmd);

                if (p != nullptr) {
                    std::cout << "OK: " << p->value << '\n';
                } else {
                    std::cout << "NoSuchWord\n";
                }
            }
        } catch (const std::exception& error) {
            std::cout << "ERROR: " << error.what() << '\n';
        }
    }

    clear(root);
    return 0;
}
