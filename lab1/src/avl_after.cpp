
#include <iostream>
#include <fstream>
#include <string>
#include <algorithm>
#include <cstdint>
#include <filesystem>

struct Node {
    std::string key;
    std::uint64_t value;
    int height = 1;
    Node* left = nullptr;
    Node* right = nullptr;
};

int getHeight(Node* p) {
    if (p == nullptr) {
        return 0;
    }
    return p->height;
}

void updateHeight(Node* p) {
    p->height = std::max(getHeight(p->left), getHeight(p->right)) + 1;
}

Node* rotateRight(Node* p) {
    Node* q = p->left;
    p->left = q->right;
    q->right = p;

    updateHeight(p);
    updateHeight(q);

    return q;
}

Node* rotateLeft(Node* p) {
    Node* q = p->right;
    p->right = q->left;
    q->left = p;

    updateHeight(p);
    updateHeight(q);

    return q;
}

Node* balance(Node* p) {
    updateHeight(p);

    int b = getHeight(p->right) - getHeight(p->left);

    if (b > 1) {
        if (getHeight(p->right->left) > getHeight(p->right->right)) {
            p->right = rotateRight(p->right);
        }
        return rotateLeft(p);
    }

    if (b < -1) {
        if (getHeight(p->left->right) > getHeight(p->left->left)) {
            p->left = rotateLeft(p->left);
        }
        return rotateRight(p);
    }

    return p;
}

Node* insert(Node* p, const std::string& key, std::uint64_t value, bool& ok) {
    if (p == nullptr) {
        ok = true;
        return new Node{key, value};
    }

    if (key < p->key) {
        p->left = insert(p->left, key, value, ok);
    } else if (key > p->key) {
        p->right = insert(p->right, key, value, ok);
    } else {
        return p;
    }

    return balance(p);
}

Node* erase(Node* p, const std::string& key, bool& ok) {
    if (p == nullptr) {
        return nullptr;
    }

    if (key < p->key) {
        p->left = erase(p->left, key, ok);
    } else if (key > p->key) {
        p->right = erase(p->right, key, ok);
    } else {
        ok = true;

        if (p->left == nullptr || p->right == nullptr) {
            Node* q;

            if (p->left != nullptr) {
                q = p->left;
            } else {
                q = p->right;
            }

            delete p;
            return q;
        }

        Node* q = p->right;

        while (q->left != nullptr) {
            q = q->left;
        }

        p->key = q->key;
        p->value = q->value;

        bool temp = false;
        p->right = erase(p->right, q->key, temp);
    }

    return balance(p);
}

Node* find(Node* p, const std::string& key) {
    while (p != nullptr) {
        if (key == p->key) {
            return p;
        }

        if (key < p->key) {
            p = p->left;
        } else {
            p = p->right;
        }
    }

    return nullptr;
}

void clear(Node* p) {
    if (p == nullptr) {
        return;
    }

    clear(p->left);
    clear(p->right);
    delete p;
}

void saveNodes(Node* p, std::ofstream& out) {
    if (p == nullptr) {
        return;
    }

    saveNodes(p->left, out);

    out.put(static_cast<char>(p->key.size() - 1));
    out.write(p->key.data(), p->key.size());
    out.write(reinterpret_cast<const char*>(&p->value), sizeof(p->value));

    saveNodes(p->right, out);
}

bool validKey(const std::string& key) {
    if (key.empty() || key.size() > 256) {
        return false;
    }
    for (char c : key) {
        if (c < 'a' || c > 'z') {
            return false;
        }
    }
    return true;
}

bool validKeys(Node* p) {
    if (p == nullptr) {
        return true;
    }
    if (!validKey(p->key)) {
        return false;
    }
    return validKeys(p->left) && validKeys(p->right);
}

bool save(Node* root, const std::string& path) {
    if (!validKeys(root)) {
        return false;
    }
    std::ofstream out(path, std::ios::binary);

    if (!out) {
        return false;
    }

    out.write("AVL1", 4);
    saveNodes(root, out);
    out.close();

    return out.good();
}

void clearChain(Node* p) {
    while (p != nullptr) {
        Node* next = p->right;
        delete p;
        p = next;
    }
}

Node* buildBalanced(Node*& current, std::size_t count) {
    if (count == 0) {
        return nullptr;
    }
    Node* left = buildBalanced(current, count / 2);
    Node* root = current;
    current = current->right;
    root->left = left;
    root->right = buildBalanced(current, count - count / 2 - 1);
    updateHeight(root);
    return root;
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
    Node* tail = nullptr;
    std::size_t count = 0;
    std::string previous;

    while (true) {
        int len = in.get();

        if (len == std::char_traits<char>::eof()) {
            break;
        }

        std::string key(len + 1, '\0');
        std::uint64_t value;

        if (!in.read(key.data(), key.size()) ||
            !in.read(reinterpret_cast<char*>(&value), sizeof(value))) {
            clearChain(temp);
            return false;
        }

        for (char c : key) {
            if (c < 'a' || c > 'z') {
                clearChain(temp);
                return false;
            }
        }

        if (!previous.empty() && key <= previous) {
            clearChain(temp);
            return false;
        }

        Node* node = new Node{key, value};
        if (tail == nullptr) {
            temp = node;
        } else {
            tail->right = node;
        }
        tail = node;
        count++;
        previous = key;
    }

    if (in.bad()) {
        clearChain(temp);
        return false;
    }

    Node* current = temp;
    temp = buildBalanced(current, count);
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
    }

    clear(root);
    return 0;
}
