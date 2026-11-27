#include <cassert>
#define main dictionaryMain
#include AVL_SOURCE
#undef main

int main(int argc, char** argv) {
    assert(argc == 2);
    std::ofstream sentinel(argv[1], std::ios::binary);
    sentinel << "KEEP";
    sentinel.close();
    Node* root = nullptr;
    bool ok = false;
    root = insert(root, std::string(257, 'a'), 42, ok);
    bool saved = save(root, argv[1]);
    Node* restored = nullptr;
    bool loaded = load(restored, argv[1]);
    std::ifstream file(argv[1], std::ios::binary);
    std::string data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    std::cout << "key_length=257 save=" << saved << " load=" << loaded << " target_unchanged=" << (data == "KEEP") << '\n';
    clear(root);
    clear(restored);
    return 0;
}
