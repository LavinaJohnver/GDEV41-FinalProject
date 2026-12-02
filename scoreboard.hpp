// --------------------------------------------------------------------------
// scoreboard.hpp
//
// Manages the top 10 high scores written to scores.txt. Scoreboard is the 
// table plus the file reading/writing while NameEntry is the arcade-style 
// box for typing player initials.
// --------------------------------------------------------------------------

#ifndef SCOREBOARD_HPP
#define SCOREBOARD_HPP

#include <raylib.h>
#include <stdio.h>
#include <string.h>

#define MAX_SCORES 10   // how many entries scoreboard keeps
#define NAME_LEN 3      // max initials per name
#define SCORE_FILE "scores.txt"

struct ScoreEntry {
    char name[NAME_LEN + 1];
    int  score;
};

class Scoreboard {
    ScoreEntry entries[MAX_SCORES];
    int count = 0;

    // highest first
    void SortDescending() {
        for (int i = 0; i < count - 1; i++) {
            int best = i;
            for (int j = i + 1; j < count; j++) {
                if (entries[j].score > entries[best].score) best = j;
            }
            if (best != i) {
                ScoreEntry tmp = entries[i];
                entries[i] = entries[best];
                entries[best] = tmp;
            }
        }
    }

    void CopyName(int slot, const char* from) {
        strncpy(entries[slot].name, from, NAME_LEN);
        entries[slot].name[NAME_LEN] = '\0';
    }

public:
    void Load() {
        count = 0;

        FILE* f = fopen(SCORE_FILE, "r");
        if (f == NULL) return;     // if no file yet = empty board

        while (count < MAX_SCORES) {
            char name[64];
            int value;
            if (fscanf(f, "%63s %d", name, &value) != 2) break;

            CopyName(count, name);
            entries[count].score = value;
            count++;
        }

        fclose(f);
        SortDescending();
    }

    void Save() const {
        FILE* f = fopen(SCORE_FILE, "w");
        if (f == NULL) return;     // error handling in case can't write for whatever resaon

        for (int i = 0; i < count; i++) {
            fprintf(f, "%s %d\n", entries[i].name, entries[i].score);
        }

        fclose(f);
    }

    int Count() const { return count; }
    const ScoreEntry& Get(int i) const { return entries[i]; }
    int Best() const { return (count > 0) ? entries[0].score : 0; }

    // find which row incoming score would be added to/replaced then -1 if it doesn't make it in
    int RankFor(int value) const {
        for (int i = 0; i < count; i++) {
            if (value > entries[i].score) return i;
        }
        return (count < MAX_SCORES) ? count : -1;
    }

    // inserts, writes file, then returns the row it is added to/replaces (-1 if it missed)
    int Submit(const char* name, int value) {
        int rank = RankFor(value);
        if (rank < 0) return -1;

        if (count < MAX_SCORES) count++;

        for (int i = count - 1; i > rank; i--) {
            entries[i] = entries[i - 1];
        }

        CopyName(rank, name);
        entries[rank].score = value;

        Save();
        return rank;
    }

    void Draw(float x, float y, int fontSize, int highlightRank = -1) const {
        if (count == 0) {
            DrawText("No scores yet", (int)x, (int)y, fontSize, GRAY);
            return;
        }

        int lineHeight = fontSize + 8;
        int scoreRight = (int)x + 250;   // right edge the numbers line up against

        for (int i = 0; i < count; i++) {
            Color c = (i == highlightRank) ? ORANGE : DARKGRAY;
            int row = (int)y + i * lineHeight;

            DrawText(TextFormat("%2d.", i + 1), (int)x, row, fontSize, c);
            DrawText(entries[i].name, (int)x + fontSize * 2, row, fontSize, c);

            const char* value = TextFormat("%d", entries[i].score);
            DrawText(value, scoreRight - MeasureText(value, fontSize), row, fontSize, c);
        }
    }
};

// arcadelike initials box
struct NameEntry {
    char name[NAME_LEN + 1];
    int  length;

    NameEntry() { Reset(); }

    void Reset() {
        name[0] = '\0';
        length = 0;
    }

    const char* Name() const { return name; }

    bool Update() {
        // GetCharPressed drains a queue, so keep going until it is empty
        int key = GetCharPressed();
        while (key > 0) {
            bool isLetter = (key >= 'A' && key <= 'Z') || (key >= 'a' && key <= 'z');
            bool isDigit  = (key >= '0' && key <= '9');

            // letters and digits only so space doesn't break the file format
            if (length < NAME_LEN && (isLetter || isDigit)) {
                char c = (char)key;

                // keep board uppercase
                if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';

                name[length] = c;
                length++;

                name[length] = '\0';
            }

            key = GetCharPressed();
        }

        if (IsKeyPressed(KEY_BACKSPACE) && length > 0) {
            length--;
            name[length] = '\0';
        }

        return IsKeyPressed(KEY_ENTER) && length > 0;
    }

    void Draw(float x, float y, int fontSize) const {
        char shown[NAME_LEN + 1];
        for (int i = 0; i < NAME_LEN; i++) {
            shown[i] = (i < length) ? name[i] : '_';
        }
        shown[NAME_LEN] = '\0';

        DrawText(shown, (int)x, (int)y, fontSize, BLACK);
    }
};

#endif
