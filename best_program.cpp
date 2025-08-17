#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <random>
using namespace std;

struct CalendarTeam {
    string name;
    string country;
    string t1 = ""; // home match opponent
    string t2 = ""; // away match opponent

    void print() const {
        cout << "Team: " << name
             << " | Home vs: " << t1
             << " | Away vs: " << t2 << endl;
    }
};


/*
 * Returns list of valid opponent indices for the given team and slot,
 * ensuring no country conflict, no duplicate matches, and respecting slot limits.
 */
vector<int> findPossibleOpponents(const CalendarTeam& team,
                                  const vector<CalendarTeam>& teams,
                                  const string& slot) {
    vector<int> indices;
    for (int i = 0; i < teams.size(); ++i) {
        const auto& opp = teams[i];
        if (opp.name == team.name) continue;
        if (opp.country == team.country) continue;
        if ((team.t1 == opp.name || team.t2 == opp.name) ||
            (opp.t1 == team.name || opp.t2 == team.name)) continue;

        // Only allow assignment if opponent has a free slot in the relevant direction
        if (slot == "t1" && opp.t2 == "") indices.push_back(i);
        else if (slot == "t2" && opp.t1 == "") indices.push_back(i);
    }
    return indices;
}

/*
 * Lookahead function to check if after the current assignment, all teams can still be matched.
 * Returns false if a deadlock is detected (i.e., some team will not have enough valid opponents).
 * Used for backtracking search.
 */
bool lookahead(const vector<CalendarTeam>& pot1, const vector<CalendarTeam>& pot2) {
    // For each team, count how many valid possible opponents remain for both slots.
    for (const auto& team : pot1) {
        int cnt1 = 0, cnt2 = 0;
        if (team.t1 == "") {
            for (const auto& opp : pot2) {
                if (opp.t2 == "" && team.name != opp.name && team.country != opp.country &&
                    team.t2 != opp.name && opp.t1 != team.name && opp.t2 != team.name)
                    cnt1++;
            }
            if (cnt1 == 0) return false;
        }
        if (team.t2 == "") {
            for (const auto& opp : pot2) {
                if (opp.t1 == "" && team.name != opp.name && team.country != opp.country &&
                    team.t1 != opp.name && opp.t1 != team.name && opp.t2 != team.name)
                    cnt2++;
            }
            if (cnt2 == 0) return false;
        }
    }
    for (const auto& team : pot2) {
        int cnt1 = 0, cnt2 = 0;
        if (team.t1 == "") {
            for (const auto& opp : pot1) {
                if (opp.t2 == "" && team.name != opp.name && team.country != opp.country &&
                    team.t2 != opp.name && opp.t1 != team.name && opp.t2 != team.name)
                    cnt1++;
            }
            if (cnt1 == 0) return false;
        }
        if (team.t2 == "") {
            for (const auto& opp : pot1) {
                if (opp.t1 == "" && team.name != opp.name && team.country != opp.country &&
                    team.t1 != opp.name && opp.t1 != team.name && opp.t2 != team.name)
                    cnt2++;
            }
            if (cnt2 == 0) return false;
        }
    }
    return true;
}

/*
 * Improved match assignment using recursive backtracking with lookahead.
 * Tries to assign all matches for both pots (teams and additionalTeams) so that all constraints are respected.
 * Returns true if successful, false if not possible.
 */
bool assignMatchesRecursive(vector<CalendarTeam>& pot1, vector<CalendarTeam>& pot2, int idx1 = 0, int idx2 = 0) {
    // Find next team in pot1 with unassigned t1 or t2
    for (; idx1 < pot1.size(); ++idx1) {
        if (pot1[idx1].t1 == "") {
            // Try to assign t1 (home match) for pot1[idx1]
            vector<int> candidates;
            for (int i = 0; i < pot2.size(); ++i) {
                if (pot2[i].t2 == "" &&
                    pot1[idx1].name != pot2[i].name &&
                    pot1[idx1].country != pot2[i].country &&
                    pot1[idx1].t2 != pot2[i].name &&
                    pot2[i].t1 != pot1[idx1].name &&
                    pot2[i].t2 != pot1[idx1].name)
                    candidates.push_back(i);
            }
            random_device rd; mt19937 g(rd());
            shuffle(candidates.begin(), candidates.end(), g);
            for (int j : candidates) {
                // Try this assignment
                pot1[idx1].t1 = pot2[j].name;
                pot2[j].t2 = pot1[idx1].name;
                if (lookahead(pot1, pot2)) {
                    if (assignMatchesRecursive(pot1, pot2, idx1, idx2))
                        return true;
                }
                // Backtrack
                pot1[idx1].t1 = "";
                pot2[j].t2 = "";
            }
            return false; // No valid assignment for this slot
        }
        if (pot1[idx1].t2 == "") {
            // Try to assign t2 (away match) for pot1[idx1]
            vector<int> candidates;
            for (int i = 0; i < pot2.size(); ++i) {
                if (pot2[i].t1 == "" &&
                    pot1[idx1].name != pot2[i].name &&
                    pot1[idx1].country != pot2[i].country &&
                    pot1[idx1].t1 != pot2[i].name &&
                    pot2[i].t1 != pot1[idx1].name &&
                    pot2[i].t2 != pot1[idx1].name)
                    candidates.push_back(i);
            }
            random_device rd; mt19937 g(rd());
            shuffle(candidates.begin(), candidates.end(), g);
            for (int j : candidates) {
                // Try this assignment
                pot1[idx1].t2 = pot2[j].name;
                pot2[j].t1 = pot1[idx1].name;
                if (lookahead(pot1, pot2)) {
                    if (assignMatchesRecursive(pot1, pot2, idx1, idx2))
                        return true;
                }
                // Backtrack
                pot1[idx1].t2 = "";
                pot2[j].t1 = "";
            }
            return false;
        }
    }
    // All matches in pot1 assigned, check pot2
    for (; idx2 < pot2.size(); ++idx2) {
        if (pot2[idx2].t1 == "") {
            // Try to assign t1 (home match) for pot2[idx2]
            vector<int> candidates;
            for (int i = 0; i < pot1.size(); ++i) {
                if (pot1[i].t2 == "" &&
                    pot2[idx2].name != pot1[i].name &&
                    pot2[idx2].country != pot1[i].country &&
                    pot2[idx2].t2 != pot1[i].name &&
                    pot1[i].t1 != pot2[idx2].name &&
                    pot1[i].t2 != pot2[idx2].name)
                    candidates.push_back(i);
            }
            random_device rd; mt19937 g(rd());
            shuffle(candidates.begin(), candidates.end(), g);
            for (int j : candidates) {
                // Try this assignment
                pot2[idx2].t1 = pot1[j].name;
                pot1[j].t2 = pot2[idx2].name;
                if (lookahead(pot1, pot2)) {
                    if (assignMatchesRecursive(pot1, pot2, idx1, idx2))
                        return true;
                }
                // Backtrack
                pot2[idx2].t1 = "";
                pot1[j].t2 = "";
            }
            return false;
        }
        if (pot2[idx2].t2 == "") {
            // Try to assign t2 (away match) for pot2[idx2]
            vector<int> candidates;
            for (int i = 0; i < pot1.size(); ++i) {
                if (pot1[i].t1 == "" &&
                    pot2[idx2].name != pot1[i].name &&
                    pot2[idx2].country != pot1[i].country &&
                    pot2[idx2].t1 != pot1[i].name &&
                    pot1[i].t1 != pot2[idx2].name &&
                    pot1[i].t2 != pot2[idx2].name)
                    candidates.push_back(i);
            }
            random_device rd; mt19937 g(rd());
            shuffle(candidates.begin(), candidates.end(), g);
            for (int j : candidates) {
                // Try this assignment
                pot2[idx2].t2 = pot1[j].name;
                pot1[j].t1 = pot2[idx2].name;
                if (lookahead(pot1, pot2)) {
                    if (assignMatchesRecursive(pot1, pot2, idx1, idx2))
                        return true;
                }
                // Backtrack
                pot2[idx2].t2 = "";
                pot1[j].t1 = "";
            }
            return false;
        }
    }
    // All assigned!
    return true;
}

int main() {
    // Example: 4 teams per pot (adjust as needed for 9 teams each)
    vector<CalendarTeam> teams = {
        {"PSG", "France"},
        {"Dortmund", "Germany"},
        {"Liverpool", "England"},
        {"Chelsea", "England"}
    };

    vector<CalendarTeam> additionalTeams = {
        {"Ajax", "Netherlands"},
        {"Arsenal", "England"},
        {"Atletico Madrid", "Spain"},
        {"Juventus", "Italy"}
    };

    bool ok = assignMatchesRecursive(teams, additionalTeams);
    if (!ok) {
        cout << "No valid assignment possible!\n";
        return 1;
    }

    cout << "Champions League Matches (Pot 1):\n";
    for (const auto& t : teams) {
        t.print();
    }
    cout << "Champions League Matches (Pot 2):\n";
    for (const auto& t : additionalTeams) {
        t.print();
    }
    return 0;
}
