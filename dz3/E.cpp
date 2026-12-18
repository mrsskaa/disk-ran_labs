#include <bits/stdc++.h>
using namespace std;

struct Node {
    int next[26];
    int link = -1;
    int len = 0;

    Node() {
        for (int i = 0; i < 26; i++) {
            next[i] = -1;
        }
    }
};

void extend(vector<Node> &t, int &last, int c) {
    int cur = t.size();
    t.push_back(Node());
    t[cur].len = t[last].len + 1;

    int p = last;
    while (p != -1 && t[p].next[c] == -1) {
        t[p].next[c] = cur;
        p = t[p].link;
    }

    if (p == -1) {
        t[cur].link = 0;
    } else {
        int q = t[p].next[c];
        if (t[p].len + 1 == t[q].len) {
            t[cur].link = q;
        } else {
            int clone = t.size();
            t.push_back(t[q]);
            t[clone].len = t[p].len + 1;
            while (p != -1 && t[p].next[c] == q) {
                t[p].next[c] = clone;
                p = t[p].link;
            }
            t[q].link = clone;
            t[cur].link = clone;
        }
    }

    last = cur;
}

int longestCommon(vector<Node> &t, const string &s) {
    int v = 0;
    int l = 0;
    int best = 0;
    for (char ch : s) {
        int c = ch - 'a';
        while (v != 0 && t[v].next[c] == -1) {
            v = t[v].link;
            l = t[v].len;
        }
        if (t[v].next[c] != -1) {
            v = t[v].next[c];
            l++;
        } else {
            v = 0;
            l = 0;
        }
        best = max(best, l);
    }
    return best;
}

int main() {
    string s, t;
    cin >> s >> t;

    vector<Node> sa;
    sa.reserve(2 * s.size() + 1);
    sa.push_back(Node());
    int last = 0;

    for (char ch : s) {
        extend(sa, last, ch - 'a');
    }

    cout << longestCommon(sa, t) << "\n";

    return 0;
}