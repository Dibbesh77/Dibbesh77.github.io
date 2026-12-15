// CS 499 - Milestone Three | Algorithms and Data Structures
// Author: Dibbesh Banjade | Original artifact: CS 300 ABCU Advising
// Enhancement: replace the unbalanced BST with std::map, validate course data,
// and check prerequisite relationships before making a new course list available.

#include <algorithm>
#include <chrono>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

struct Course {
    string number;
    string title;
    vector<string> prerequisites;
};

string trim(const string& value) {
    const size_t first = value.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    return value.substr(first, value.find_last_not_of(" \t\r\n") - first + 1);
}

string uppercase(string value) {
    for (char& c : value) {
        c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
    }
    return value;
}

// Commas within quoted CSV fields are part of the field, not separators.
// Also supports a double quote escaped as two consecutive quotes.
bool parseCSV(const string& line, vector<string>& fields) {
    fields.clear();
    string field;
    bool quoted = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '"') {
            if (quoted && i + 1 < line.size() && line[i + 1] == '"') {
                field += '"';
                ++i;
            } else {
                quoted = !quoted;
            }
        } else if (c == ',' && !quoted) {
            fields.push_back(trim(field));
            field.clear();
        } else {
            field += c;
        }
    }
    if (quoted) return false;
    fields.push_back(trim(field));
    return true;
}

class CourseCatalog {
    // std::map uses an ordered tree: lookup/insert are O(log n).
    // The original unbalanced BST could deteriorate to O(n) on sorted input.
    map<string, Course> courses;

    bool hasCycleAt(const string& id, map<string, int>& state) const {
        state[id] = 1; // visiting
        for (const string& requirement : courses.at(id).prerequisites) {
            if (state[requirement] == 1) return true;
            if (state[requirement] == 0 && hasCycleAt(requirement, state)) return true;
        }
        state[id] = 2; // finished
        return false;
    }

public:
    size_t size() const { return courses.size(); }
    bool empty() const { return courses.empty(); }

    const Course* find(const string& rawId) const {
        auto it = courses.find(uppercase(trim(rawId)));
        return it == courses.end() ? nullptr : &it->second;
    }

    bool load(const string& filename, string& message) {
        ifstream input(filename);
        if (!input) {
            message = "Could not open file: " + filename;
            return false;
        }

        // Parse into a temporary map first. A bad file does not wipe out
        // previously loaded, valid course information.
        map<string, Course> proposed;
        string line;
        int lineNumber = 0;
        while (getline(input, line)) {
            ++lineNumber;
            if (trim(line).empty()) continue;
            vector<string> fields;
            if (!parseCSV(line, fields) || fields.size() < 2) {
                message = "Line " + to_string(lineNumber) + ": invalid CSV or missing fields.";
                return false;
            }
            Course course;
            course.number = uppercase(fields[0]);
            course.title = fields[1];
            if (course.number.empty() || course.title.empty()) {
                message = "Line " + to_string(lineNumber) + ": course number/title cannot be empty.";
                return false;
            }
            for (size_t i = 2; i < fields.size(); ++i) {
                string requirement = uppercase(fields[i]);
                if (requirement.empty()) continue;
                if (std::find(course.prerequisites.begin(), course.prerequisites.end(), requirement)
                    != course.prerequisites.end()) {
                    message = "Line " + to_string(lineNumber) + ": duplicate prerequisite " + requirement;
                    return false;
                }
                course.prerequisites.push_back(requirement);
            }
            if (!proposed.emplace(course.number, course).second) {
                message = "Line " + to_string(lineNumber) + ": duplicate course " + course.number;
                return false;
            }
        }
        if (proposed.empty()) {
            message = "File contains no courses.";
            return false;
        }
        for (const auto& entry : proposed) {
            for (const auto& prerequisite : entry.second.prerequisites) {
                if (proposed.count(prerequisite) == 0) {
                    message = entry.first + " references missing prerequisite " + prerequisite;
                    return false;
                }
            }
        }

        // Run depth-first search (DFS) on prerequisite links to catch cycles.
        CourseCatalog candidate;
        candidate.courses = std::move(proposed);
        map<string, int> state;
        for (const auto& entry : candidate.courses) {
            if (state[entry.first] == 0 && candidate.hasCycleAt(entry.first, state)) {
                message = "Circular prerequisite detected near " + entry.first;
                return false;
            }
        }
        courses.swap(candidate.courses);
        message = "Loaded " + to_string(courses.size()) + " courses.";
        return true;
    }

    void printAll(ostream& out) const {
        for (const auto& entry : courses) {
            out << entry.second.number << ", " << entry.second.title << '\n';
        }
    }

    void printOne(const string& number, ostream& out) const {
        const Course* course = find(number);
        if (!course) {
            out << "Course not found.\n";
            return;
        }
        out << course->number << ", " << course->title << '\n';
        if (course->prerequisites.empty()) {
            out << "Prerequisites: None\n";
            return;
        }
        out << "Prerequisites: ";
        for (size_t i = 0; i < course->prerequisites.size(); ++i) {
            if (i) out << "; ";
            const Course* requirement = find(course->prerequisites[i]);
            out << requirement->number << ", " << requirement->title;
        }
        out << '\n';
    }
};

// Checks demonstrate successful and unsuccessful input without third-party test tools.
bool selfTest() {
    const string file = "cs499_test_courses.csv";
    auto writeFile = [&](const string& contents) {
        ofstream out(file);
        if (!out) return false;
        out << contents;
        return out.good();
    };
    int passed = 0, total = 0;
    auto check = [&](bool condition, const string& name) {
        ++total;
        if (condition) ++passed;
        else cerr << "FAIL: " << name << '\n';
    };
    CourseCatalog catalog;
    string message;
    check(writeFile("CS200,Data Structures,CS100\nCS100,Intro to Programming\nCS300,\"Algorithms, Advanced\",CS200\n"), "create fixture");
    check(catalog.load(file, message), "load out-of-order valid CSV");
    check(catalog.size() == 3, "all courses loaded");
    check(catalog.find("cs200") != nullptr, "case-insensitive search");
    check(catalog.find("CS999") == nullptr, "unknown course search");
    check(catalog.find("CS300") && catalog.find("CS300")->title == "Algorithms, Advanced", "quoted comma CSV");
    ostringstream ordered;
    catalog.printAll(ordered);
    check(ordered.str().find("CS100") < ordered.str().find("CS200") &&
          ordered.str().find("CS200") < ordered.str().find("CS300"), "sorted output");
    ostringstream details;
    catalog.printOne("CS200", details);
    check(details.str().find("CS100, Intro to Programming") != string::npos, "prerequisite details");
    check(writeFile("CS100,Intro\nCS100,Duplicate\n") && !catalog.load(file, message), "duplicate course rejected");
    check(catalog.size() == 3, "invalid file preserves old data");
    check(writeFile("CS200,Algorithms,CS999\n") && !catalog.load(file, message), "missing prerequisite rejected");
    check(writeFile("CS100,Intro,CS200\nCS200,Advanced,CS100\n") && !catalog.load(file, message), "circular prerequisites rejected");
    check(writeFile("CS100,\"Unclosed title\n") && !catalog.load(file, message), "unclosed quote rejected");
    check(writeFile("CS100,Intro,CS100,CS100\n") && !catalog.load(file, message), "duplicate prerequisite rejected");
    check(writeFile("\n") && !catalog.load(file, message), "empty file rejected");
    check(!catalog.load("nonexistent_cs499_file.csv", message), "missing file rejected");
    std::remove(file.c_str());
    cout << "Self-tests: " << passed << "/" << total << " passed.\n";
    return passed == total;
}

// Compare the actual original BST style with the map using synthetic course IDs.
// Timing is hardware-dependent; this is a repeatable illustration, not a universal speed claim.
struct BenchNode {
    string key;
    BenchNode* left = nullptr;
    BenchNode* right = nullptr;
    explicit BenchNode(string id) : key(std::move(id)) {}
};
void bstInsert(BenchNode*& root, const string& key) {
    if (!root) { root = new BenchNode(key); return; }
    BenchNode* current = root;
    while (true) {
        BenchNode*& next = (key < current->key) ? current->left : current->right;
        if (!next) { next = new BenchNode(key); return; }
        current = next;
    }
}
bool bstFind(const BenchNode* node, const string& key) {
    while (node) {
        if (node->key == key) return true;
        node = key < node->key ? node->left : node->right;
    }
    return false;
}
void freeTree(BenchNode* root) {
    if (!root) return;
    vector<BenchNode*> stack{root};
    while (!stack.empty()) {
        BenchNode* current = stack.back();
        stack.pop_back();
        if (current->left) stack.push_back(current->left);
        if (current->right) stack.push_back(current->right);
        delete current;
    }
}
void benchmark() {
    const int n = 5000;
    vector<string> keys;
    for (int i = 0; i < n; ++i) {
        ostringstream stream;
        stream << "CS" << setw(5) << setfill('0') << i;
        keys.push_back(stream.str());
    }
    for (bool sorted : {true, false}) {
        vector<string> input = keys;
        if (!sorted) { mt19937 generator(42); shuffle(input.begin(), input.end(), generator); }
        BenchNode* root = nullptr;
        map<string, int> ordered;
        auto start = chrono::steady_clock::now();
        for (const auto& key : input) bstInsert(root, key);
        auto bstInserted = chrono::steady_clock::now();
        for (const auto& key : input) ordered.emplace(key, 1);
        auto mapInserted = chrono::steady_clock::now();
        volatile int found = 0;
        for (const auto& key : keys) if (bstFind(root, key)) ++found;
        auto bstSearched = chrono::steady_clock::now();
        for (const auto& key : keys) if (ordered.count(key)) ++found;
        auto mapSearched = chrono::steady_clock::now();
        auto millis = [](auto first, auto second) {
            return chrono::duration<double, milli>(second - first).count();
        };
        cout << (sorted ? "Sorted" : "Shuffled") << " inputs, " << n << " courses (ms):\n"
             << "  BST insert: " << millis(start, bstInserted)
             << " | map insert: " << millis(bstInserted, mapInserted) << '\n'
             << "  BST lookup: " << millis(mapInserted, bstSearched)
             << " | map lookup: " << millis(bstSearched, mapSearched) << '\n';
        freeTree(root);
    }
}

int main(int argc, char* argv[]) {
    if (argc > 1 && string(argv[1]) == "--self-test") return selfTest() ? 0 : 1;
    if (argc > 1 && string(argv[1]) == "--benchmark") { benchmark(); return 0; }

    CourseCatalog catalog;
    string line, message;
    cout << "Welcome to the ABCU course planner.\n";
    while (true) {
        cout << "\n1. Load course data\n2. Print course list\n3. Print one course\n9. Exit\nChoice: ";
        if (!getline(cin, line)) break;
        line = trim(line);
        if (line == "9") { cout << "Thanks for using the course planner.\n"; break; }
        if (line == "1") {
            cout << "CSV file name or path: ";
            string path;
            if (!getline(cin, path)) break;
            if (catalog.load(trim(path), message)) cout << message << '\n';
            else cout << "Error: " << message << '\n';
        } else if (line == "2") {
            if (catalog.empty()) cout << "Load a course file first.\n";
            else catalog.printAll(cout);
        } else if (line == "3") {
            if (catalog.empty()) { cout << "Load a course file first.\n"; continue; }
            cout << "Course number: ";
            string id;
            if (!getline(cin, id)) break;
            catalog.printOne(id, cout);
        } else cout << "Please select 1, 2, 3, or 9.\n";
    }
}
