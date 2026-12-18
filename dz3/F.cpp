#include <bits/stdc++.h>
using namespace std;

vector<int> oddPalindromes(const string &s) {
    int n = s.size();
    vector<int> d(n);
    int l = 0, r = -1;
    for (int i = 0; i < n; i++) {
        int k = 1;
        if (i <= r) {
            k = min(d[l + r - i], r - i + 1);
        }
        while (i - k >= 0 && i + k < n && s[i - k] == s[i + k]) {
            k++;
        }
        d[i] = k;
        if (i + k - 1 > r) {
            l = i - k + 1;
            r = i + k - 1;
        }
    }
    return d;
}

vector<int> evenPalindromes(const string &s) {
    int n = s.size();
    vector<int> d(n);
    int l = 0, r = -1;
    for (int i = 0; i < n; i++) {
        int k = 0;
        if (i <= r) {
            k = min(d[l + r - i + 1], r - i + 1);
        }
        while (i - k - 1 >= 0 && i + k < n && s[i - k - 1] == s[i + k]) {
            k++;
        }
        d[i] = k;
        if (i + k - 1 > r) {
            l = i - k;
            r = i + k - 1;
        }
    }

    return d;
}

int main() {
    string s;
    cin >> s;

    vector<int> d1 = oddPalindromes(s);
    vector<int> d2 = evenPalindromes(s);

    long long ans = 0;
    for (int i = 0; i < (int)s.size(); i++) {
        ans += d1[i] + d2[i];
    }

    cout << ans << "\n";

    return 0;
}