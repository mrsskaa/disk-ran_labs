#include <bits/stdc++.h>
using namespace std;

struct Node {
    int go[26];
    int link = 0;
    int cnt = 0;

    Node() {
        for (int i = 0; i < 26; i++) {
            go[i] = -1;
        }
    }
};

int addString(vector<Node> &t, const string &s) {
    int v = 0;
    for (char ch : s) {
        int c = ch - 'a';
        if (t[v].go[c] == -1) {
            t.push_back(Node());
            t[v].go[c] = t.size() - 1;
        }
        v = t[v].go[c];
    }
    return v;
}

void build(vector<Node> &t, vector<int> &order) {
    queue<int> q;
    for (int c = 0; c < 26; c++) {
        if (t[0].go[c] == -1) {
            t[0].go[c] = 0;
        } else {
            t[t[0].go[c]].link = 0;
            q.push(t[0].go[c]);
        }
    }

    while (!q.empty()) {
        int v = q.front();
        q.pop();
        order.push_back(v);
        for (int c = 0; c < 26; c++) {
            int u = t[v].go[c];
            if (u == -1) {
                t[v].go[c] = t[t[v].link].go[c];
            } else {
                t[u].link = t[t[v].link].go[c];
                q.push(u);
            }
        }
    }
}

void countText(vector<Node> &t, const string &text, vector<int> &order) {
    int v = 0;
    for (char ch : text) {
        v = t[v].go[ch - 'a'];
        t[v].cnt++;
    }
    for (int i = order.size() - 1; i >= 0; i--) {
        int u = order[i];
        t[t[u].link].cnt += t[u].cnt;
    }
}

int main() {
    int z;
    cin >> z;

    vector<string> p(z);
    int total = 0;
    for (int i = 0; i < z; i++) {
        cin >> p[i];
        total += p[i].size();
    }

    string text;
    cin >> text;

    vector<Node> trie;
    trie.reserve(total + 1);
    trie.push_back(Node());

    vector<int> endNode(z);
    for (int i = 0; i < z; i++) {
        endNode[i] = addString(trie, p[i]);
    }

    vector<int> order;
    build(trie, order);
    countText(trie, text, order);

    for (int i = 0; i < z; i++) {
        cout << trie[endNode[i]].cnt << "\n";
    }

    return 0;
}