#include <cassert>
#include <cstdio>
#define main dictionaryMain
#include "avl_after.cpp"
#undef main

std::string makeKey(unsigned value) {
    std::string key(8, 'a');
    for (int i = 7; i >= 0; i--) {
        key[i] = static_cast<char>('a' + value % 26);
        value /= 26;
    }
    return key;
}

int main(int argc, char** argv) {
    assert(argc == 2);
    const unsigned count = 100000;
    Node* root = nullptr;
    for (unsigned i = count; i != 0; i--) {
        root = new Node{makeKey(i - 1), i - 1, 0, nullptr, root};
    }
    assert(save(root, argv[1]));
    assert(load(root, argv[1]));
    for (unsigned i = 0; i < count; i++) {
        assert(find(root, makeKey(i))->value == i);
    }
    clear(root);
    root = nullptr;
    for (unsigned i = 0; i < count; i++) {
        root = new Node{makeKey(i), i, 0, root, nullptr};
    }
    assert(save(root, argv[1]));
    clear(root);
    root = nullptr;
    assert(load(root, argv[1]));
    for (unsigned i = 0; i < count; i++) {
        bool ok = false;
        root = erase(root, makeKey(i), ok);
        assert(ok);
    }
    assert(root == nullptr);
    std::remove(argv[1]);
    std::cout << "PASS deep_left_right_chains=100000 save_load_clear_erase\n";
}
