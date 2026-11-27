#include <map>
#include <random>
#include <cassert>
#include <vector>
#include <cstdio>
#define main dictionaryMain
#include AVL_SOURCE
#undef main

int inspect(Node* p, const std::string* low, const std::string* high, std::size_t& n) {
    if (p == nullptr) {
        return 0;
    }
    if (low != nullptr) {
        assert(*low < p->key);
    }
    if (high != nullptr) {
        assert(p->key < *high);
    }
    int a = inspect(p->left, low, &p->key, n);
    int b = inspect(p->right, &p->key, high, n);
    assert(std::abs(a - b) <= 1);
    assert(p->height == std::max(a, b) + 1);
    n++;
    return p->height;
}

std::string keyFor(unsigned x) {
    std::string key(8, 'a');
    for (int i = 7; i >= 0; i--) {
        key[i] = static_cast<char>('a' + x % 26);
        x /= 26;
    }
    return key;
}

void check(Node* root, const std::map<std::string, std::uint64_t>& reference) {
    std::size_t n = 0;
    inspect(root, nullptr, nullptr, n);
    assert(n == reference.size());
    for (const auto& item : reference) {
        Node* p = find(root, item.first);
        assert(p != nullptr);
        assert(p->value == item.second);
    }
}

int main(int argc, char** argv) {
    assert(argc == 2);
    std::string path = argv[1];
    Node* root = nullptr;
    std::map<std::string, std::uint64_t> reference;
    std::mt19937 generator(20261120);
    for (unsigned i = 0; i < 50000; i++) {
        std::string key = keyFor(generator() % 2000);
        unsigned op = generator() % 3;
        if (op == 0) {
            std::uint64_t value = generator();
            bool ok = false;
            root = insert(root, key, value, ok);
            assert(ok == reference.emplace(key, value).second);
        } else if (op == 1) {
            bool ok = false;
            root = erase(root, key, ok);
            assert(ok == (reference.erase(key) != 0));
        } else {
            Node* p = find(root, key);
            auto it = reference.find(key);
            assert((p == nullptr) == (it == reference.end()));
            if (p != nullptr) {
                assert(p->value == it->second);
            }
        }
        if (i % 100 == 0) {
            check(root, reference);
        }
        if (i % 1000 == 0) {
            assert(save(root, path));
            assert(load(root, path));
            check(root, reference);
        }
    }
    check(root, reference);
    assert(save(root, path));
    std::ifstream input(path, std::ios::binary);
    std::string good((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    input.close();
    std::size_t truncated = 0;
    for (std::size_t cut = 1; cut < good.size(); cut++) {
        if (cut >= 4 && (cut - 4) % 17 == 0) {
            continue;
        }
        std::ofstream out(path, std::ios::binary);
        out.write(good.data(), cut);
        out.close();
        assert(!load(root, path));
        truncated++;
        check(root, reference);
    }
    std::vector<std::string> broken;
    broken.push_back("BAD!");
    broken.push_back(std::string("AVL1\0A", 6) + std::string(8, '\0'));
    broken.push_back(std::string("AVL1\0a", 6) + std::string(8, '\0') + std::string("\0a", 2) + std::string(8, '\0'));
    broken.push_back(std::string("AVL1\0b", 6) + std::string(8, '\0') + std::string("\0a", 2) + std::string(8, '\0'));
    for (const std::string& data : broken) {
        std::ofstream out(path, std::ios::binary);
        out.write(data.data(), data.size());
        out.close();
        assert(!load(root, path));
        check(root, reference);
    }
    clear(root);
    root = nullptr;
    for (std::size_t length : {std::size_t(1), std::size_t(256)}) {
        bool ok = false;
        std::string key(length, 'a');
        root = insert(root, key, UINT64_MAX, ok);
        assert(ok);
    }
    assert(save(root, path));
    assert(load(root, path));
    assert(find(root, std::string(256, 'a'))->value == UINT64_MAX);
    assert(find(root, "a")->value == UINT64_MAX);
    clear(root);
    root = nullptr;
    assert(save(root, path));
    assert(load(root, path));
    assert(root == nullptr);
    for (unsigned direction = 0; direction < 2; direction++) {
        for (unsigned i = 0; i < 50000; i++) {
            unsigned index = i;
            if (direction == 1) {
                index = 49999 - i;
            }
            bool ok = false;
            root = insert(root, keyFor(index), index, ok);
            assert(ok);
        }
        std::size_t count = 0;
        inspect(root, nullptr, nullptr, count);
        assert(count == 50000);
        for (unsigned i = 0; i < 50000; i++) {
            bool ok = false;
            root = erase(root, keyFor(i), ok);
            assert(ok);
        }
        assert(root == nullptr);
    }
    bool inserted = false;
    root = insert(root, "sentinel", 123, inserted);
    std::ofstream large(path, std::ios::binary);
    large.write("AVL1", 4);
    for (unsigned i = 0; i < 100000; i++) {
        std::string key = keyFor(i);
        std::uint64_t value = i;
        large.put(7);
        large.write(key.data(), key.size());
        large.write(reinterpret_cast<const char*>(&value), sizeof(value));
    }
    large.put(7);
    large.put('a');
    large.close();
    assert(!load(root, path));
    assert(root->key == "sentinel");
    assert(root->value == 123);
    clear(root);
    root = nullptr;
    std::remove(path.c_str());
    std::cout << "PASS random_operations=50000 roundtrips=50 truncated_files=" << truncated << " malformed_files=4 boundary_keys=1,256 value=UINT64_MAX sorted_reverse=50000 late_failure_nodes=100000\n";
    return 0;
}
