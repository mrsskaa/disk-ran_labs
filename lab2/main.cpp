#include <iostream>
#include <map>
#include <string>
#include <vector>

struct State {
    int length = 0;
    int link = -1;
    std::map<char, int> next;
};

void add(char c, std::vector<State>& states, int& last) {
    int current = states.size();
    states.push_back(State());
    states[current].length = states[last].length + 1;

    int p = last;
    while (p != -1 && states[p].next.count(c) == 0) {
        states[p].next[c] = current;
        p = states[p].link;
    }

    if (p == -1) {
        states[current].link = 0;
    } else {
        int q = states[p].next[c];

        if (states[p].length + 1 == states[q].length) {
            states[current].link = q;
        } else {
            State copy = states[q];
            copy.length = states[p].length + 1;
            int clone = states.size();
            states.push_back(copy);

            while (p != -1 && states[p].next.count(c) != 0 && states[p].next[c] == q) {
                states[p].next[c] = clone;
                p = states[p].link;
            }

            states[q].link = clone;
            states[current].link = clone;
        }
    }

    last = current;
}

std::vector<State> build(const std::string& pattern) {
    std::vector<State> states(1);
    int last = 0;
    int m = pattern.size();

    for (int i = m - 1; i >= 0; i--) {
        add(pattern[i], states, last);
    }

    return states;
}

std::vector<int> match(const std::string& text, std::vector<State>& states) {
    int n = text.size();
    std::vector<int> ms(n);
    int state = 0;
    int length = 0;

    for (int i = n - 1; i >= 0; i--) {
        char c = text[i];

        while (state != 0 && states[state].next.count(c) == 0) {
            state = states[state].link;
            length = states[state].length;
        }

        if (states[state].next.count(c) != 0) {
            state = states[state].next[c];
            length++;
        } else {
            length = 0;
        }

        ms[i] = length;
    }

    return ms;
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    std::string pattern;
    std::string text;
    std::getline(std::cin, pattern);

    if (!std::getline(std::cin, text)) {
        return 0;
    }

    if (!pattern.empty() && pattern.back() == '\r') {
        pattern.pop_back();
    }
    if (!text.empty() && text.back() == '\r') {
        text.pop_back();
    }

    int m = pattern.size();
    int n = text.size();

    if (m == 0) {
        for (int i = 0; i <= n; i++) {
            std::cout << i + 1 << '\n';
        }
        return 0;
    }

    std::vector<State> states = build(pattern);
    std::vector<int> ms = match(text, states);

    for (int i = 0; i < n; i++) {
        if (ms[i] == m) {
            std::cout << i + 1 << '\n';
        }
    }

    return 0;
}