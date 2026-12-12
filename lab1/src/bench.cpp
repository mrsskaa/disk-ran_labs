#include <chrono>
#include <vector>
#include <random>
#include <numeric>
#include <cstdlib>
#include <iomanip>
#include <cassert>
#define main dictionaryMain
#include AVL_SOURCE
#undef main

std::string makeKey(std::size_t value, std::size_t length) {
    std::string key(length, 'a');
    for (int i = 7; i >= 0; i--) {
        key[i] = static_cast<char>('a' + value % 26);
        value /= 26;
    }
    return key;
}

int verify(Node* p, const std::string* low, const std::string* high, std::size_t& count) {
    if (p == nullptr) {
        return 0;
    }
    if (low != nullptr) {
        assert(*low < p->key);
    }
    if (high != nullptr) {
        assert(p->key < *high);
    }
    int left = verify(p->left, low, &p->key, count);
    int right = verify(p->right, &p->key, high, count);
    assert(std::abs(left - right) <= 1);
    assert(p->balance == right - left);
    count++;
    return std::max(left, right) + 1;
}

double milliseconds(std::chrono::steady_clock::time_point begin) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count();
}

void row(const std::string& op, std::size_t n, std::size_t length, unsigned seed, double ms, std::uint64_t sum) {
    std::cout << op << ',' << n << ',' << length << ',' << seed << ',' << std::fixed << std::setprecision(6) << ms << ',' << sum << '\n';
}

int main(int argc, char** argv) {
    if (argc < 6) {
        return 2;
    }
    std::size_t n = std::strtoull(argv[1], nullptr, 10);
    std::size_t length = std::strtoull(argv[2], nullptr, 10);
    unsigned seed = static_cast<unsigned>(std::strtoul(argv[3], nullptr, 10));
    std::string path = argv[4];
    std::string mode = argv[5];
    if (length < 8 || length > 256 || n == 0) {
        return 2;
    }
    std::vector<std::string> keys;
    std::vector<std::string> misses;
    std::vector<std::size_t> order(n);
    keys.reserve(n);
    misses.reserve(n);
    for (std::size_t i = 0; i < n; i++) {
        keys.push_back(makeKey(2 * i, length));
        misses.push_back(makeKey(2 * i + 1, length));
    }
    std::iota(order.begin(), order.end(), 0);
    std::mt19937 generator(seed);
    std::shuffle(order.begin(), order.end(), generator);
    Node* root = nullptr;
    auto begin = std::chrono::steady_clock::now();
    for (std::size_t i : order) {
        bool ok = false;
        root = insert(root, keys[i], i + 17, ok);
        assert(ok);
    }
    row("insert", n, length, seed, milliseconds(begin), n);
    std::size_t count = 0;
    verify(root, nullptr, nullptr, count);
    assert(count == n);
    std::shuffle(order.begin(), order.end(), generator);
    std::uint64_t sum = 0;
    begin = std::chrono::steady_clock::now();
    for (std::size_t i : order) {
        Node* p = find(root, keys[i]);
        assert(p != nullptr);
        sum += p->value;
    }
    row("find_hit", n, length, seed, milliseconds(begin), sum);
    assert(sum == n * (n - 1) / 2 + 17 * n);
    sum = 0;
    begin = std::chrono::steady_clock::now();
    for (std::size_t i : order) {
        Node* p = find(root, misses[i]);
        if (p != nullptr) {
            sum++;
        }
    }
    row("find_miss", n, length, seed, milliseconds(begin), sum);
    assert(sum == 0);
    begin = std::chrono::steady_clock::now();
    bool saved = save(root, path);
    double saveMs = milliseconds(begin);
    assert(saved);
    row("save", n, length, seed, saveMs, n);
    if (mode == "hold") {
        clear(root);
        return 0;
    }
    if (mode == "profile") {
        auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(12);
        while (std::chrono::steady_clock::now() < deadline) {
            assert(load(root, path));
        }
        clear(root);
        return 0;
    }
    if (mode != "replace") {
        clear(root);
        root = nullptr;
    }
    begin = std::chrono::steady_clock::now();
    bool loaded = load(root, path);
    double loadMs = milliseconds(begin);
    assert(loaded);
    row("load", n, length, seed, loadMs, n);
    count = 0;
    verify(root, nullptr, nullptr, count);
    assert(count == n);
    for (std::size_t i : order) {
        Node* p = find(root, keys[i]);
        assert(p != nullptr);
        assert(p->value == i + 17);
    }
    begin = std::chrono::steady_clock::now();
    loaded = load(root, path);
    double replaceMs = milliseconds(begin);
    assert(loaded);
    row("load_replace", n, length, seed, replaceMs, n);
    count = 0;
    verify(root, nullptr, nullptr, count);
    assert(count == n);
    begin = std::chrono::steady_clock::now();
    for (std::size_t i : order) {
        bool ok = false;
        root = erase(root, keys[i], ok);
        assert(ok);
    }
    row("erase", n, length, seed, milliseconds(begin), n);
    assert(root == nullptr);
    clear(root);
    return 0;
}
