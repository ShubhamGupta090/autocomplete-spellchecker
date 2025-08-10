#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>

using namespace std;

struct TrieNode {
    bool isEndOfWord;
    int frequency;
    unordered_map<char, TrieNode*> children;

    TrieNode() {
        isEndOfWord = false;
        frequency = 0;
    }
};

class Trie {
private:
    TrieNode* root;

    void collectAllWords(TrieNode* node, string prefix, vector<pair<string, int>>& results) {
        if (node->isEndOfWord) {
            results.push_back({prefix, node->frequency});
        }
        for (auto& child : node->children) {
            collectAllWords(child.second, prefix + child.first, results);
        }
    }

public:
    Trie() {
        root = new TrieNode();
    }

    void insert(string word, int freq) {
        TrieNode* current = root;
        for (char c : word) {
            if (!current->children[c]) {
                current->children[c] = new TrieNode();
            }
            current = current->children[c];
        }
        current->isEndOfWord = true;
        current->frequency = freq;
    }

    vector<pair<string, int>> autocomplete(string prefix) {
        TrieNode* current = root;
        vector<pair<string, int>> results;

        for (char c : prefix) {
            if (!current->children[c]) {
                return results;
            }
            current = current->children[c];
        }

        collectAllWords(current, prefix, results);

        sort(results.begin(), results.end(), [](auto &a, auto &b) {
            if (a.second == b.second) return a.first < b.first;
            return a.second > b.second;
        });

        return results;
    }

    bool incrementFrequency(string word) {
        TrieNode* current = root;
        for (char c : word) {
            if (!current->children[c]) {
                return false;
            }
            current = current->children[c];
        }
        if (current->isEndOfWord) {
            current->frequency++;
            return true;
        }
        return false;
    }

    void collectAllWordsForFile(TrieNode* node, string prefix, vector<pair<string, int>>& words) {
        if (node->isEndOfWord) {
            words.push_back({prefix, node->frequency});
        }
        for (auto& child : node->children) {
            collectAllWordsForFile(child.second, prefix + child.first, words);
        }
    }

    vector<pair<string, int>> getAllWords() {
        vector<pair<string, int>> words;
        collectAllWordsForFile(root, "", words);
        return words;
    }
};

// ------------------ Utility Functions ------------------

// Save all words back to file
void saveAllWordsToFile(Trie &trie, string filename) {
    ofstream out(filename);
    vector<pair<string, int>> words = trie.getAllWords();
    for (auto& w : words) {
        out << w.first << " " << w.second << "\n";
    }
}

// Load words from file into Trie
void loadWordsFromFile(Trie &trie, string filename) {
    ifstream in(filename);
    string word;
    int freq;
    while (in >> word >> freq) {
        trie.insert(word, freq);
    }
}

// Calculate Levenshtein Distance
int levenshteinDistance(const string &a, const string &b) {
    int n = a.size();
    int m = b.size();
    vector<vector<int>> dp(n + 1, vector<int>(m + 1));

    for (int i = 0; i <= n; i++) dp[i][0] = i;
    for (int j = 0; j <= m; j++) dp[0][j] = j;

    for (int i = 1; i <= n; i++) {
        for (int j = 1; j <= m; j++) {
            if (a[i - 1] == b[j - 1])
                dp[i][j] = dp[i - 1][j - 1];
            else
                dp[i][j] = 1 + min({dp[i - 1][j], dp[i][j - 1], dp[i - 1][j - 1]});
        }
    }
    return dp[n][m];
}

// Spell checker suggestions
vector<string> getSpellingSuggestions(Trie &trie, string word, int maxDistance) {
    vector<string> suggestions;
    vector<pair<string, int>> allWords = trie.getAllWords();
    for (auto &w : allWords) {
        if (levenshteinDistance(word, w.first) <= maxDistance) {
            suggestions.push_back(w.first);
        }
    }
    sort(suggestions.begin(), suggestions.end());
    return suggestions;
}

// ------------------ Main Program ------------------
int main() {
    Trie trie;
    string filename = "words_db.txt";

    loadWordsFromFile(trie, filename);

    int choice;
    do {
        cout << "\n--- SmartSearch Menu ---\n";
        cout << "1. Search suggestions\n";
        cout << "2. Add new word\n";
        cout << "3. Exit\n";
        cout << "Enter choice: ";
        cin >> choice;

        if (choice == 1) {
            string prefix;
            cout << "Enter prefix: ";
            cin >> prefix;

            vector<pair<string, int>> suggestions = trie.autocomplete(prefix);
            if (suggestions.empty()) {
                cout << "No exact suggestions found.\n";

                // Spell check
                vector<string> spellSuggestions = getSpellingSuggestions(trie, prefix, 2);
                if (!spellSuggestions.empty()) {
                    cout << "Did you mean:\n";
                    for (auto &s : spellSuggestions) {
                        cout << "- " << s << "\n";
                    }
                } else {
                    cout << "No similar words found.\n";
                }
            } else {
                cout << "Suggestions (by frequency):\n";
                for (auto& s : suggestions) {
                    cout << s.first << " (freq: " << s.second << ")\n";
                }

                string selected;
                cout << "Type the exact word you searched for (or 'none'): ";
                cin >> selected;
                if (selected != "none") {
                    if (trie.incrementFrequency(selected)) {
                        saveAllWordsToFile(trie, filename);
                        cout << "✅ Frequency updated for '" << selected << "'.\n";
                    } else {
                        cout << "⚠ Word not found exactly in database.\n";
                    }
                }
            }

        } else if (choice == 2) {
            string word;
            int freq;
            cout << "Enter new word: ";
            cin >> word;
            cout << "Enter frequency: ";
            cin >> freq;

            trie.insert(word, freq);
            saveAllWordsToFile(trie, filename);
            cout << "✅ Word added to database.\n";
        }

    } while (choice != 3);

    return 0;
}
