// Wordle - Console Edition (C++)
// Compile: g++ -std=c++17 -O2 -o wordle wordle.cpp
// Run:     ./wordle

#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <random>
#include <chrono>
#include <ctime>

using namespace std;

// ---------- Word list (5-letter words) ----------
static const vector<string> WORD_LIST = {
    "apple","brave","crane","dwell","eagle","flute","grape","house","input","joint",
    "knelt","lemon","mango","noble","ocean","piano","quilt","river","stone","table",
    "unity","vivid","water","xenon","yield","zebra","again","broad","crisp","drink",
    "earth","fable","glass","heart","ideal","jolly","kneed","light","mount","north",
    "oasis","panic","query","round","shine","tiger","urban","vocal","world","young",
    "adopt","blend","charm","dance","exact","fancy","gloom","hasty","index","jumbo",
    "known","lucky","moist","novel","olive","pride","quick","reach","solar","trust"
};

// ---------- ANSI color helpers ----------
namespace Color {
    const string RESET  = "\033[0m";
    const string GREEN  = "\033[1;42;30m"; // bold, green bg, black text
    const string YELLOW = "\033[1;43;30m"; // bold, yellow bg, black text
    const string GRAY   = "\033[1;100;97m"; // bold, gray bg, white text
    const string CYAN   = "\033[1;36m";
    const string RED    = "\033[1;31m";
    const string BOLD   = "\033[1m";
}

enum class LetterState { ABSENT, PRESENT, CORRECT };

string toUpper(const string& s) {
    string r = s;
    transform(r.begin(), r.end(), r.begin(), [](unsigned char c){ return toupper(c); });
    return r;
}

string toLower(const string& s) {
    string r = s;
    transform(r.begin(), r.end(), r.begin(), [](unsigned char c){ return tolower(c); });
    return r;
}

// Evaluate a guess against the target word using standard Wordle rules
// (handles duplicate letters correctly).
vector<LetterState> evaluateGuess(const string& guess, const string& target) {
    int n = (int)target.size();
    vector<LetterState> result(n, LetterState::ABSENT);
    vector<bool> targetUsed(n, false);

    // First pass: exact matches
    for (int i = 0; i < n; i++) {
        if (guess[i] == target[i]) {
            result[i] = LetterState::CORRECT;
            targetUsed[i] = true;
        }
    }

    // Second pass: present-but-wrong-position matches
    for (int i = 0; i < n; i++) {
        if (result[i] == LetterState::CORRECT) continue;
        for (int j = 0; j < n; j++) {
            if (!targetUsed[j] && guess[i] == target[j]) {
                result[i] = LetterState::PRESENT;
                targetUsed[j] = true;
                break;
            }
        }
    }
    return result;
}

void printColoredGuess(const string& guess, const vector<LetterState>& states) {
    for (size_t i = 0; i < guess.size(); i++) {
        char c = toupper(guess[i]);
        switch (states[i]) {
            case LetterState::CORRECT: cout << Color::GREEN  << ' ' << c << ' ' << Color::RESET; break;
            case LetterState::PRESENT: cout << Color::YELLOW << ' ' << c << ' ' << Color::RESET; break;
            case LetterState::ABSENT:  cout << Color::GRAY   << ' ' << c << ' ' << Color::RESET; break;
        }
        cout << ' ';
    }
    cout << '\n';
}

// Track and display the best-known state of every letter used so far.
void updateKeyboardState(vector<LetterState>& letterState /* size 26 */,
                          const string& guess, const vector<LetterState>& states) {
    for (size_t i = 0; i < guess.size(); i++) {
        int idx = tolower(guess[i]) - 'a';
        LetterState cur = states[i];
        LetterState& stored = letterState[idx];
        // Priority: CORRECT > PRESENT > ABSENT > (unset, represented as ABSENT initially with a flag)
        if (cur == LetterState::CORRECT) {
            stored = LetterState::CORRECT;
        } else if (cur == LetterState::PRESENT && stored != LetterState::CORRECT) {
            stored = LetterState::PRESENT;
        } else if (cur == LetterState::ABSENT && stored != LetterState::CORRECT && stored != LetterState::PRESENT) {
            stored = LetterState::ABSENT;
        }
    }
}

void printKeyboard(const vector<LetterState>& letterState, const vector<bool>& used) {
    const string rows[3] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
    cout << "\n";
    for (const auto& row : rows) {
        for (char c : row) {
            int idx = c - 'a';
            if (!used[idx]) {
                cout << Color::BOLD << ' ' << (char)toupper(c) << ' ' << Color::RESET << ' ';
                continue;
            }
            switch (letterState[idx]) {
                case LetterState::CORRECT: cout << Color::GREEN  << ' ' << (char)toupper(c) << ' ' << Color::RESET; break;
                case LetterState::PRESENT: cout << Color::YELLOW << ' ' << (char)toupper(c) << ' ' << Color::RESET; break;
                case LetterState::ABSENT:  cout << Color::GRAY   << ' ' << (char)toupper(c) << ' ' << Color::RESET; break;
            }
            cout << ' ';
        }
        cout << "\n";
    }
    cout << "\n";
}

string pickRandomWord() {
    static mt19937 rng((unsigned)chrono::high_resolution_clock::now().time_since_epoch().count());
    uniform_int_distribution<size_t> dist(0, WORD_LIST.size() - 1);
    return WORD_LIST[dist(rng)];
}

bool isValidWord(const string& s) {
    if (s.size() != 5) return false;
    for (char c : s) if (!isalpha((unsigned char)c)) return false;
    return true;
}

int main() {
    const int MAX_GUESSES = 6;
    const int WORD_LEN = 5;

    cout << Color::CYAN << Color::BOLD;
    cout << "=========================\n";
    cout << "   W O R D L E  (CLI)\n";
    cout << "=========================\n" << Color::RESET;
    cout << "Guess the 5-letter word in " << MAX_GUESSES << " tries.\n";
    cout << Color::GREEN << " X " << Color::RESET << " = correct spot   ";
    cout << Color::YELLOW << " X " << Color::RESET << " = wrong spot   ";
    cout << Color::GRAY << " X " << Color::RESET << " = not in word\n\n";

    bool playAgain = true;
    while (playAgain) {
        string target = toLower(pickRandomWord());
        vector<string> history;
        vector<vector<LetterState>> historyStates;

        vector<LetterState> letterState(26, LetterState::ABSENT);
        vector<bool> used(26, false);

        int attempt = 0;
        bool won = false;

        while (attempt < MAX_GUESSES) {
            cout << Color::BOLD << "Guess " << (attempt + 1) << "/" << MAX_GUESSES << ": " << Color::RESET;
            string guess;
            if (!(cin >> guess)) {
                cout << "\nInput closed. Exiting.\n";
                return 0;
            }
            guess = toLower(guess);

            if (!isValidWord(guess)) {
                cout << Color::RED << "Please enter a valid " << WORD_LEN << "-letter word (letters only).\n" << Color::RESET;
                continue;
            }

            vector<LetterState> states = evaluateGuess(guess, target);
            history.push_back(guess);
            historyStates.push_back(states);

            for (char c : guess) used[tolower(c) - 'a'] = true;
            updateKeyboardState(letterState, guess, states);

            cout << "\n";
            for (size_t i = 0; i < history.size(); i++) {
                printColoredGuess(history[i], historyStates[i]);
            }
            printKeyboard(letterState, used);

            if (guess == target) {
                won = true;
                break;
            }
            attempt++;
        }

        if (won) {
            cout << Color::GREEN << Color::BOLD;
            cout << "You got it in " << (int)history.size() << "/" << MAX_GUESSES << "!\n" << Color::RESET;
        } else {
            cout << Color::RED << Color::BOLD;
            cout << "Out of guesses! The word was: " << toUpper(target) << "\n" << Color::RESET;
        }

        cout << "\nPlay again? (y/n): ";
        string resp;
        cin >> resp;
        playAgain = (!resp.empty() && tolower(resp[0]) == 'y');
        cout << "\n";
    }

    cout << Color::CYAN << "Thanks for playing!\n" << Color::RESET;
    return 0;
}
