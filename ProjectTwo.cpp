// CS 300 Project Two - ABCU Advising Assistance Program
// Student: Cecil Wooster
// Binary search tree implementation based on Project One pseudocode.
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cctype>
#include <cstddef>

using namespace std;

struct Course {
    string courseNumber;
    string name;
    vector<string> prerequisites;
};

struct Node {
    Course course;
    Node* left = nullptr;
    Node* right = nullptr;
};

struct BinarySearchTree {
    Node* root = nullptr;
    size_t count = 0;
};

// Remove surrounding whitespace without changing the course title.
string trim(const string& value) {
    size_t first = value.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

// Split the supplied comma-delimited format, retaining empty fields.
vector<string> parseLine(const string& line) {
    vector<string> fields;
    string token;
    for (char ch : line) {
        if (ch == ',') {
            fields.push_back(trim(token));
            token.clear();
        } else {
            token += ch;
        }
    }
    fields.push_back(trim(token));
    return fields;
}

bool parseFile(const string& fileName, vector<vector<string>>& candidateRows) {
    candidateRows.clear();
    ifstream file(fileName);
    if (!file.is_open()) {
        cout << "Unable to open course file: " << fileName << '\n';
        return false;
    }
    string line;
    size_t lineNumber = 0;
    while (getline(file, line)) {
        ++lineNumber;
        vector<string> fields = parseLine(line);
        if (fields.size() < 2) {
            cout << "Missing required fields at line " << lineNumber << '\n';
            continue;
        }
        // Empty trailing prerequisite columns are normal in the supplied CSV.
        if (fields[0].empty() || fields[1].empty()) {
            cout << "Missing course number or title at line " << lineNumber << '\n';
            continue;
        }
        while (fields.size() > 2 && fields.back().empty()) {
            fields.pop_back();
        }
        bool blank = false;
        for (size_t i = 2; i < fields.size(); ++i) {
            if (fields[i].empty()) blank = true;
        }
        if (blank) {
            cout << "Empty prerequisite between fields at line " << lineNumber << '\n';
            continue;
        }
        candidateRows.push_back(fields);
    }
    bool readOK = file.eof() && !file.bad();
    file.close();
    if (!readOK) cout << "Error reading course file\n";
    return readOK;
}

// Search all active rows, including courses appearing later in the file.
bool hasValidPrerequisites(const vector<string>& row,
                           const vector<vector<string>>& candidateRows,
                           const vector<bool>& active) {
    for (size_t fieldIndex = 2; fieldIndex < row.size(); ++fieldIndex) {
        bool found = false;
        for (size_t j = 0; j < candidateRows.size(); ++j) {
            if (active[j] && candidateRows[j][0] == row[fieldIndex]) {
                found = true;
                break;
            }
        }
        if (!found) {
            cout << "Skipping " << row[0] << ": missing " << row[fieldIndex] << '\n';
            return false;
        }
    }
    return true;
}

// Repeat validation because removing one course may invalidate another.
vector<bool> validateRows(const vector<vector<string>>& candidateRows) {
    vector<bool> active(candidateRows.size(), true);
    bool changed;
    do {
        changed = false;
        for (size_t i = 0; i < candidateRows.size(); ++i) {
            if (active[i] && !hasValidPrerequisites(candidateRows[i], candidateRows, active)) {
                active[i] = false;
                changed = true;
            }
        }
    } while (changed);
    return active;
}

// Insert using the full alphanumeric course number as the key.
void loadCourse(BinarySearchTree& courses, const Course& course) {
    Node* node = new Node;
    node->course = course;
    if (courses.root == nullptr) {
        courses.root = node;
    } else {
        Node* current = courses.root;
        while (true) {
            if (course.courseNumber < current->course.courseNumber) {
                if (current->left == nullptr) {
                    current->left = node;
                    break;
                }
                current = current->left;
            } else {
                if (current->right == nullptr) {
                    current->right = node;
                    break;
                }
                current = current->right;
            }
        }
    }
    ++courses.count;
}

// Postorder deletion frees children before their parent.
void deleteNodes(Node* node) {
    if (node == nullptr) return;
    deleteNodes(node->left);
    deleteNodes(node->right);
    delete node;
}

void clearTree(BinarySearchTree& courses) {
    deleteNodes(courses.root);
    courses.root = nullptr;
    courses.count = 0;
}

bool loadCourses(const string& fileName, BinarySearchTree& courses) {
    vector<vector<string>> candidateRows;
    if (!parseFile(fileName, candidateRows)) return false;
    vector<bool> active = validateRows(candidateRows);
    // Preserve the existing tree if opening or reading the new file failed.
    clearTree(courses);
    for (size_t i = 0; i < candidateRows.size(); ++i) {
        if (!active[i]) continue;
        const vector<string>& row = candidateRows[i];
        Course course;
        course.courseNumber = row[0];
        course.name = row[1];
        for (size_t fieldIndex = 2; fieldIndex < row.size(); ++fieldIndex) {
            course.prerequisites.push_back(row[fieldIndex]);
        }
        loadCourse(courses, course);
    }
    return true;
}

const Course* findCourse(const BinarySearchTree& courses, const string& courseNumber) {
    const Node* current = courses.root;
    while (current != nullptr) {
        if (current->course.courseNumber == courseNumber) return &current->course;
        if (courseNumber < current->course.courseNumber) current = current->left;
        else current = current->right;
    }
    return nullptr;
}

void searchCourse(const BinarySearchTree& courses, const string& courseNumber) {
    const Course* course = findCourse(courses, courseNumber);
    if (course == nullptr) {
        cout << "Course not found: " << courseNumber << '\n';
        return;
    }
    cout << course->courseNumber << ", " << course->name << '\n';
    if (course->prerequisites.empty()) {
        cout << "Prerequisites: None\n";
    } else {
        cout << "Prerequisites:\n";
        for (const string& prerequisite : course->prerequisites) {
            const Course* candidate = findCourse(courses, prerequisite);
            if (candidate != nullptr) {
                cout << candidate->courseNumber << ", " << candidate->name << '\n';
            }
        }
    }
}

// In-order traversal produces a sorted list without an extra sort.
void printInOrder(const Node* node) {
    if (node == nullptr) return;
    printInOrder(node->left);
    cout << node->course.courseNumber << ", " << node->course.name << '\n';
    printInOrder(node->right);
}

void printCourses(const BinarySearchTree& courses) {
    if (courses.root == nullptr) cout << "No valid courses available.\n";
    else printInOrder(courses.root);
}

int main() {
    BinarySearchTree courses;
    bool loaded = false;
    string choice;
    cout << "Welcome to the course planner.\n";
    do {
        cout << "\n1. Load Courses\n2. Display Courses\n3. Find Course\n9. Exit\n";
        cout << "What would you like to do? ";
        if (!getline(cin, choice)) break;
        choice = trim(choice);
        if (choice == "1") {
            string fileName;
            cout << "Enter course file name: ";
            if (!getline(cin, fileName)) break;
            if (loadCourses(trim(fileName), courses)) {
                loaded = true;
                cout << courses.count << " courses loaded\n";
            }
        } else if (choice == "2") {
            if (loaded) {
                cout << "Here is a sample schedule:\n\n";
                printCourses(courses);
            }
            else cout << "Load courses first.\n";
        } else if (choice == "3") {
            if (loaded) {
                string courseNumber;
                cout << "What course do you want to know about? ";
                if (!getline(cin, courseNumber)) break;
                courseNumber = trim(courseNumber);
                // Allow advisors to type lowercase course codes.
                for (char& ch : courseNumber) {
                    ch = static_cast<char>(toupper(static_cast<unsigned char>(ch)));
                }
                searchCourse(courses, courseNumber);
            } else cout << "Load courses first.\n";
        } else if (choice != "9") {
            cout << choice << " is not a valid option.\n";
        }
    } while (choice != "9");
    clearTree(courses);
    cout << "Thank you for using the course planner!\n";
    return 0;
}
