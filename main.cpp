// Freelancing Management System
//   * BK-tree      -> typo-tolerant task lookup
//   * Bloom filter -> fast "was this task already posted?" pre-check
//   * Suffix tree  -> fast search of "who applied for which task"
// All data is saved to a text file (default: fms_data.txt) after every change.

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <iostream>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#include "BK_Tree.hpp"
#include "PatternSearch.hpp"
#include "Suffix_tree.hpp"
#include "bloom.hpp"
#include "seed_data.hpp"

using namespace std;

namespace {

const char SEP_A = '\x1F';  // separates freelancer id from task inside the search text
const char SEP_B = '\x1E';  // ends one application record
const int MAX_TEXT = 99;

struct Freelancer {
    int id;
    string name;
    int rating;      // 1..5
    string skills;   // free text, comma separated
};

struct Project {
    string title;    // as typed by the client
    string key;      // normalised form (lowercase, single spaces) used for matching
    int minRating;
    string client;
};

struct Application {
    int freelancerId;
    string key;      // key of the project applied to
};

struct InputEnded {};  // thrown when stdin closes

// ---------------------------------------------------------------- input helpers

string readLine(const string &prompt) {
    cout << prompt << flush;
    string line;
    if (!getline(cin, line))
        throw InputEnded();
    if (!line.empty() && line.back() == '\r')
        line.pop_back();
    return line;
}

int readInt(const string &prompt, int lo, int hi) {
    while (true) {
        string line = readLine(prompt);
        try {
            size_t used = 0;
            int v = stoi(line, &used);
            while (used < line.size() && isspace(static_cast<unsigned char>(line[used]))) used++;
            if (used == line.size() && v >= lo && v <= hi)
                return v;
        } catch (...) {
        }
        cout << "Please enter a number between " << lo << " and " << hi << ".\n";
    }
}

string trim(const string &s) {
    size_t a = s.find_first_not_of(" \t");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t");
    return s.substr(a, b - a + 1);
}

// Lowercase and collapse runs of spaces, so "Web  Developer" == "web developer".
string normalise(const string &s) {
    string out;
    bool lastSpace = false;
    for (unsigned char c : trim(s)) {
        if (c == ' ' || c == '\t') {
            if (!lastSpace) out += ' ';
            lastSpace = true;
        } else {
            out += static_cast<char>(tolower(c));
            lastSpace = false;
        }
    }
    return out;
}

// Returns an error message, or "" if the text is acceptable.
string validateText(const string &s, bool allowEmpty = false) {
    if (s.empty())
        return allowEmpty ? "" : "Input cannot be empty.";
    if (s.size() > static_cast<size_t>(MAX_TEXT))
        return "Input must be at most 99 characters.";
    for (unsigned char c : s)
        if (c < 32 || c == 127 || c == '$' || c == '|')
            return "Input cannot contain '$', '|' or control characters.";
    return "";
}

string askText(const string &prompt, bool allowEmpty = false) {
    while (true) {
        string s = trim(readLine(prompt));
        string err = validateText(s, allowEmpty);
        if (err.empty()) return s;
        cout << err << "\n";
    }
}

// ---------------------------------------------------------------- the platform

class Platform {
public:
    explicit Platform(string file) : file_(move(file)) { load(); }
    ~Platform() { destroySuffixTree(); }

    const vector<Freelancer> &freelancers() const { return freelancers_; }
    const vector<Project> &projects() const { return projects_; }

    const Project *findProject(const string &key) const {
        auto it = projectIndex_.find(key);
        return it == projectIndex_.end() ? nullptr : &projects_[it->second];
    }

    // Returns false if a project with the same name already exists.
    bool postProject(const string &title, int minRating, const string &client) {
        string key = normalise(title);
        // The Bloom filter answers "definitely new" instantly; only a "maybe"
        // needs the exact lookup (Bloom filters can give false positives).
        if (bloom_.mightContain(key) && projectIndex_.count(key))
            return false;
        bloom_.insert(key);
        bk_.add(key, minRating);
        projectIndex_[key] = projects_.size();
        projects_.push_back({title, key, minRating, client});
        save();
        return true;
    }

    // Returns false if the freelancer already applied.
    bool apply(int freelancerId, const string &key) {
        for (const auto &a : applications_)
            if (a.freelancerId == freelancerId && a.key == key)
                return false;
        applications_.push_back({freelancerId, key});
        dirty_ = true;
        save();
        return true;
    }

    int addFreelancer(const string &name, const string &skills) {
        int id = static_cast<int>(freelancers_.size());
        freelancers_.push_back({id, name, 3, skills});  // new freelancers start at rating 3
        save();
        return id;
    }

    vector<string> similarTasks(const string &key, int userRating) const {
        return bk_.similar(key, toleranceFor(key.size()), userRating);
    }

    vector<string> projectsAppliedBy(int freelancerId) const {
        vector<string> out;
        for (const auto &a : applications_)
            if (a.freelancerId == freelancerId)
                out.push_back(findProject(a.key)->title);
        return out;
    }

    // Names of the freelancers who applied to the task with this key.
    vector<const Freelancer *> applicants(const string &key) {
        vector<const Freelancer *> out;
        if (applications_.empty())
            return out;
        if (dirty_)
            rebuildIndex();
        string pattern;
        pattern += SEP_A;
        pattern += key;
        pattern += SEP_B;
        for (int pos : findOccurrences(pattern, returnRoot(), text_.c_str())) {
            // The record that contains `pos` is the last one starting at or before it.
            size_t rec = upper_bound(recordStart_.begin(), recordStart_.end(), pos) - recordStart_.begin() - 1;
            out.push_back(&freelancers_[applications_[rec].freelancerId]);
        }
        return out;
    }

private:
    string file_;
    vector<Freelancer> freelancers_;
    vector<Project> projects_;
    vector<Application> applications_;
    unordered_map<string, size_t> projectIndex_;
    BloomFilter bloom_{8192};
    BkTree bk_;

    string text_;                 // "<id>\x1F<task>\x1E" per application, then '$'
    vector<int> recordStart_;     // where each application record starts in text_
    bool dirty_ = true;           // suffix tree is rebuilt lazily, only when needed

    void rebuildIndex() {
        text_.clear();
        recordStart_.clear();
        for (const auto &a : applications_) {
            recordStart_.push_back(static_cast<int>(text_.size()));
            text_ += to_string(a.freelancerId);
            text_ += SEP_A;
            text_ += a.key;
            text_ += SEP_B;
        }
        text_ += '$';
        buildSuffixTree(text_.c_str());
        dirty_ = false;
    }

    static vector<string> split(const string &line) {
        vector<string> parts;
        string cur;
        for (char c : line) {
            if (c == '|') { parts.push_back(cur); cur.clear(); }
            else cur += c;
        }
        parts.push_back(cur);
        return parts;
    }

    void seed() {
        for (int i = 0; i < 100; i++)
            freelancers_.push_back({i, SEED_NAMES[i], SEED_RATINGS[i], ""});
    }

    void load() {
        ifstream in(file_);
        if (!in) {
            seed();
            return;
        }
        string line;
        while (getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            vector<string> p = split(line);
            try {
                if (p[0] == "FREELANCER" && p.size() == 5) {
                    freelancers_.push_back({stoi(p[1]), p[2], stoi(p[3]), p[4]});
                } else if (p[0] == "PROJECT" && p.size() == 4) {
                    string key = normalise(p[1]);
                    if (projectIndex_.count(key)) continue;
                    int rating = stoi(p[2]);
                    bloom_.insert(key);
                    bk_.add(key, rating);
                    projectIndex_[key] = projects_.size();
                    projects_.push_back({p[1], key, rating, p[3]});
                } else if (p[0] == "APPLY" && p.size() == 3) {
                    applications_.push_back({stoi(p[1]), p[2]});
                }
            } catch (...) {
                // skip a damaged line instead of refusing to start
            }
        }
        // Drop anything that points at a freelancer or project that does not exist.
        applications_.erase(remove_if(applications_.begin(), applications_.end(),
            [&](const Application &a) {
                return a.freelancerId < 0 || a.freelancerId >= static_cast<int>(freelancers_.size()) ||
                       !projectIndex_.count(a.key);
            }), applications_.end());
        if (freelancers_.empty())
            seed();
        for (size_t i = 0; i < freelancers_.size(); i++)   // ids are positions in the list
            freelancers_[i].id = static_cast<int>(i);
    }

    void save() const {
        string tmp = file_ + ".tmp";
        {
            ofstream out(tmp);
            if (!out) {
                cerr << "Warning: could not write " << file_ << "\n";
                return;
            }
            for (const auto &f : freelancers_)
                out << "FREELANCER|" << f.id << '|' << f.name << '|' << f.rating << '|' << f.skills << '\n';
            for (const auto &p : projects_)
                out << "PROJECT|" << p.title << '|' << p.minRating << '|' << p.client << '\n';
            for (const auto &a : applications_)
                out << "APPLY|" << a.freelancerId << '|' << a.key << '\n';
        }
        if (rename(tmp.c_str(), file_.c_str()) != 0)
            cerr << "Warning: could not replace " << file_ << "\n";
    }
};

// Turns what the user typed into an existing project, offering typo
// corrections when there is no exact match. userRating < 0 means "ignore rating".
const Project *resolveTask(Platform &pf, const string &raw, int userRating) {
    string key = normalise(raw);
    if (const Project *p = pf.findProject(key))
        return p;

    int limit = userRating < 0 ? 1000000 : userRating;
    vector<string> matches = pf.similarTasks(key, limit);
    if (matches.empty()) {
        cout << "No task with that name (or a similar spelling) found.\n";
        return nullptr;
    }
    cout << "No exact match. Did you mean one of these?\n";
    for (size_t i = 0; i < matches.size(); i++)
        cout << "  " << i + 1 << ". " << pf.findProject(matches[i])->title << "\n";
    int choice = readInt("Enter the number (0 for none): ", 0, static_cast<int>(matches.size()));
    return choice == 0 ? nullptr : pf.findProject(matches[choice - 1]);
}

// ---------------------------------------------------------------- freelancer side

void freelancerApply(Platform &pf, const Freelancer &me) {
    cout << "Enter the tasks you want to apply for, one per line ('end' to finish).\n";
    while (true) {
        string raw = trim(readLine("Task: "));
        if (raw == "end") break;
        if (raw.empty()) continue;
        string err = validateText(raw);
        if (!err.empty()) { cout << err << "\n"; continue; }

        const Project *p = resolveTask(pf, raw, -1);
        if (!p) continue;
        if (p->minRating > me.rating) {
            cout << "\"" << p->title << "\" needs rating " << p->minRating
                 << " but yours is " << me.rating << ".\n";
        } else if (pf.apply(me.id, p->key)) {
            cout << "Applied for \"" << p->title << "\".\n";
        } else {
            cout << "You already applied for \"" << p->title << "\".\n";
        }
    }
}

void showProfile(Platform &pf, const Freelancer &me) {
    cout << "\n--- Profile ---\nID: " << me.id << "\nName: " << me.name << "\nRating: " << me.rating
         << "\nSkills: " << (me.skills.empty() ? "(none listed)" : me.skills) << "\nApplications:";
    vector<string> mine = pf.projectsAppliedBy(me.id);
    if (mine.empty()) cout << " none";
    cout << "\n";
    for (const auto &t : mine) cout << "  - " << t << "\n";
}

void freelancerMenu(Platform &pf) {
    cout << "\n-1 Log in with my freelancer ID\n-2 Register as a new freelancer\n-0 Back\n";
    int c = readInt("Choice: ", 0, 2);
    if (c == 0) return;

    int id;
    if (c == 1) {
        int n = static_cast<int>(pf.freelancers().size());
        id = readInt("Freelancer ID (0-" + to_string(n - 1) + "): ", 0, n - 1);
    } else {
        string name = askText("Your name: ");
        string skills = askText("Your skills (comma separated, may be empty): ", true);
        id = pf.addFreelancer(name, skills);
        cout << "Registered! Your freelancer ID is " << id << " (starting rating 3).\n";
    }

    while (true) {
        const Freelancer &me = pf.freelancers()[id];
        cout << "\nHello " << me.name << " (rating " << me.rating << ")\n"
             << "-1 Apply for tasks\n-2 View my profile\n-3 Browse open tasks\n-0 Log out\n";
        int op = readInt("Choice: ", 0, 3);
        if (op == 0) break;
        if (op == 1) freelancerApply(pf, me);
        else if (op == 2) showProfile(pf, me);
        else {
            if (pf.projects().empty()) cout << "No tasks posted yet.\n";
            for (const auto &p : pf.projects())
                cout << "  - " << p.title << " (min rating " << p.minRating << ", client: " << p.client << ")"
                     << (p.minRating > me.rating ? "  [rating too low]" : "") << "\n";
        }
    }
    cout << "Thank you " << pf.freelancers()[id].name << "!\n";
}

// ---------------------------------------------------------------- client side

void printApplicants(Platform &pf, const Project &p) {
    cout << p.title << " (min rating " << p.minRating << ", client: " << p.client << "):\n";
    vector<const Freelancer *> list = pf.applicants(p.key);
    if (list.empty()) {
        cout << "  no applicants yet\n";
        return;
    }
    cout << "  " << list.size() << " applicant(s): ";
    for (size_t i = 0; i < list.size(); i++)
        cout << (i ? ", " : "") << list[i]->name << " (ID " << list[i]->id << ")";
    cout << "\n";
}

void clientMenu(Platform &pf) {
    string client = askText("Your name (client): ");
    while (true) {
        cout << "\n-1 Post a project\n-2 Show applicants for all projects\n"
             << "-3 Show applicants for one project\n-0 Back\n";
        int op = readInt("Choice: ", 0, 3);
        if (op == 0) break;

        if (op == 1) {
            string title = askText("Project/task name: ");
            int rating = readInt("Minimum freelancer rating required (1-5): ", 1, 5);
            if (pf.postProject(title, rating, client))
                cout << "\"" << title << "\" posted.\n";
            else
                cout << "A project with that name already exists.\n";
        } else if (op == 2) {
            if (pf.projects().empty()) cout << "No projects posted yet.\n";
            for (const auto &p : pf.projects()) printApplicants(pf, p);
        } else {
            string raw = askText("Project/task to search: ");
            if (const Project *p = resolveTask(pf, raw, -1))
                printApplicants(pf, *p);
        }
    }
}

} // namespace

int main(int argc, char **argv) {
    Platform pf(argc > 1 ? argv[1] : "fms_data.txt");
    cout << "Welcome to the Freelancing Management System!\n";
    try {
        while (true) {
            cout << "\nPlease choose:\n-1 Freelancer\n-2 Client\n-3 Exit\n";
            int x = readInt("Choice: ", 1, 3);
            if (x == 1) freelancerMenu(pf);
            else if (x == 2) clientMenu(pf);
            else break;
        }
    } catch (const InputEnded &) {
        cout << "\n";
    }
    cout << "Goodbye!\n";
    return 0;
}
