#include <bits/stdc++.h>
using namespace std;

void splitMask(const string &mask, vector<string> &pieces, vector<int> &pieceEnd) {
    string cur = "";
    for (int i = 0; i < (int)mask.size(); i++) {
        if (mask[i] == '?') {
            if (!cur.empty()) {
                pieces.push_back(cur);
                pieceEnd.push_back(i - 1);
                cur = "";
            }
        } else {
            cur += mask[i];
        }
    }
    if (!cur.empty()) {
        pieces.push_back(cur);
        pieceEnd.push_back(mask.size() - 1);
    }
}

int newNode(vector<map<char, int>> &nxt, vector<int> &link, vector<int> &dict, vector<vector<int>> &ends) {
    nxt.push_back(map<char, int>());
    link.push_back(0);
    dict.push_back(0);
    ends.push_back(vector<int>());
    return nxt.size() - 1;
}

void addString(const string &s, int endPos, vector<map<char, int>> &nxt, vector<int> &link, vector<int> &dict, vector<vector<int>> &ends) {
    int v = 0;
    for (char c : s) {
        if (nxt[v].find(c) == nxt[v].end()) {
            int u = newNode(nxt, link, dict, ends);
            nxt[v][c] = u;
        }
        v = nxt[v][c];
    }
    ends[v].push_back(endPos);
}

void build(vector<map<char, int>> &nxt, vector<int> &link, vector<int> &dict, vector<vector<int>> &ends) {
    queue<int> q;
    q.push(0);
    while (!q.empty()) {
        int v = q.front();
        q.pop();
        for (auto &p : nxt[v]) {
            char c = p.first;
            int u = p.second;
            if (v == 0) {
                link[u] = 0;
            } else {
                int f = link[v];
                while (f != 0 && nxt[f].find(c) == nxt[f].end()) {
                    f = link[f];
                }
                auto it = nxt[f].find(c);
                if (it != nxt[f].end()) {
                    link[u] = it->second;
                } else {
                    link[u] = 0;
                }
            }
            if (!ends[link[u]].empty()) {
                dict[u] = link[u];
            } else {
                dict[u] = dict[link[u]];
            }
            q.push(u);
        }
    }
}

void search(const string &t, vector<map<char, int>> &nxt, vector<int> &link, vector<int> &dict, vector<vector<int>> &ends, vector<int> &hits) {
    int v = 0;
    for (int i = 0; i < (int)t.size(); i++) {
        char c = t[i];
        while (v != 0 && nxt[v].find(c) == nxt[v].end()) {
            v = link[v];
        }
        auto it = nxt[v].find(c);
        if (it != nxt[v].end()) {
            v = it->second;
        }
        int x = v;
        while (x != 0) {
            for (int e : ends[x]) {
                int start = i - e;
                if (start >= 0) {
                    hits[start]++;
                }
            }
            x = dict[x];
        }
    }
}

int main() {
    string mask, t;
    cin >> mask >> t;

    int L = mask.size();
    int m = t.size();

    if (L > m) {
        cout << "0 -1\n";
        return 0;
    }

    vector<string> pieces;
    vector<int> pieceEnd;
    splitMask(mask, pieces, pieceEnd);
    int k = pieces.size();

    vector<int> hits(m, 0);

    if (k > 0) {
        vector<map<char, int>> nxt;
        vector<int> link;
        vector<int> dict;
        vector<vector<int>> ends;

        newNode(nxt, link, dict, ends);
        for (int i = 0; i < k; i++) {
            addString(pieces[i], pieceEnd[i], nxt, link, dict, ends);
        }
        build(nxt, link, dict, ends);
        search(t, nxt, link, dict, ends, hits);
    }

    int cnt = 0;
    int first = -1;
    for (int s = 0; s + L <= m; s++) {
        if (hits[s] == k) {
            cnt++;
            if (first == -1) {
                first = s;
            }
        }
    }

    if (cnt == 0) {
        cout << "0 -1\n";
    } else {
        cout << cnt << " " << first << "\n";
    }

    return 0;
}