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

// Store the course identifier, title, and a variable-length list of prerequisite identifiers.
struct Course {
    string courseNumber;
    string name;
    vector<string> prerequisites;
};

// Each tree node owns a course and links to its smaller and larger child branches.
struct Node {
    Course course;
    Node* left = nullptr;
    Node* right = nullptr;
};

// Track the root of the tree and the number of inserted courses.
struct BinarySearchTree {
    Node* root = nullptr;
    size_t count = 0;
};

// Remove surrounding whitespace without changing the course title.
string trim(const string& value) {
    // Locate the first non-whitespace character; an all-whitespace field becomes empty.
    size_t first = value.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    // Find the opposite boundary so internal spaces in titles are preserved.
    size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

// Split the supplied comma-delimited format, retaining empty fields.
vector<string> parseLine(const string& line) {
    vector<string> fields;
    string token;
    // Read characters until a comma marks the end of the current CSV field.
    for (char ch : line) {
        if (ch == ',') {
            // Save the cleaned field and reset the token for the next column.
            fields.push_back(trim(token));
            token.clear();
        } else {
            token += ch;
        }
    }
    // Save the final field even when the line ends with a comma.
    fields.push_back(trim(token));
    return fields;
}

// Read and validate the basic format of each row before checking prerequisite references.
bool parseFile(const string& fileName, vector<vector<string>>& candidateRows) {
    // Reset temporary storage so a new file cannot reuse rows from an earlier load.
    candidateRows.clear();
    // Open the user-specified file and report failure before modifying the tree.
    ifstream file(fileName);
    if (!file.is_open()) {
        cout << "Unable to open course file: " << fileName << '\n';
        return false;
    }
    string line;
    size_t lineNumber = 0;
    // Process one line at a time and retain its number for useful error messages.
    while (getline(file, line)) {
        ++lineNumber;
        vector<string> fields = parseLine(line);
        // Require at least a course number and title; skip malformed rows.
        if (fields.size() < 2) {
            cout << "Missing required fields at line " << lineNumber << '\n';
            continue;
        }
        // Empty trailing prerequisite columns are normal in the supplied CSV.
        if (fields[0].empty() || fields[1].empty()) {
            cout << "Missing course number or title at line " << lineNumber << '\n';
            continue;
        }
        // Remove unused trailing prerequisite columns without removing required fields.
        while (fields.size() > 2 && fields.back().empty()) {
            fields.pop_back();
        }
        // Reject gaps between prerequisite fields rather than treating them as valid identifiers.
        bool blank = false;
        for (size_t i = 2; i < fields.size(); ++i) {
            if (fields[i].empty()) blank = true;
        }
        if (blank) {
            cout << "Empty prerequisite between fields at line " << lineNumber << '\n';
            continue;
        }
        // Keep structurally valid rows for a separate prerequisite validation pass.
        candidateRows.push_back(fields);
    }
    // Distinguish normal end-of-file from a read failure.
    bool readOK = file.eof() && !file.bad();
    file.close();
    if (!readOK) cout << "Error reading course file\n";
    return readOK;
}

// Search all active rows, including courses appearing later in the file.
bool hasValidPrerequisites(const vector<string>& row,
                           const vector<vector<string>>& candidateRows,
                           const vector<bool>& active) {
    // Start at column two (zero-based), where prerequisite identifiers begin.
    for (size_t fieldIndex = 2; fieldIndex < row.size(); ++fieldIndex) {
        bool found = false;
        // Search all remaining valid rows so file order does not affect prerequisite lookup.
        for (size_t j = 0; j < candidateRows.size(); ++j) {
            if (active[j] && candidateRows[j][0] == row[fieldIndex]) {
                found = true;
                break;
            }
        }
        // Reject the entire course if any required prerequisite cannot be found.
        if (!found) {
            cout << "Skipping " << row[0] << ": missing " << row[fieldIndex] << '\n';
            return false;
        }
    }
    return true;
}

// Repeat validation because removing one course may invalidate another.
vector<bool> validateRows(const vector<vector<string>>& candidateRows) {
    // Initially mark every candidate row as eligible for insertion.
    vector<bool> active(candidateRows.size(), true);
    bool changed;
    // Repeat until a complete pass removes no additional courses.
    do {
        changed = false;
        for (size_t i = 0; i < candidateRows.size(); ++i) {
            if (active[i] && !hasValidPrerequisites(candidateRows[i], candidateRows, active)) {
                // Deactivate invalid courses so other rows cannot reference them in later checks.
                active[i] = false;
                changed = true;
            }
        }
    } while (changed);
    return active;
}

// Insert using the full alphanumeric course number as the key.
void loadCourse(BinarySearchTree& courses, const Course& course) {
    // Allocate a node for the course; child pointers initially contain nullptr.
    Node* node = new Node;
    node->course = course;
    // The first inserted course becomes the root of an empty tree.
    if (courses.root == nullptr) {
        courses.root = node;
    } else {
        // Begin at the root and follow branches until an empty child position is found.
        Node* current = courses.root;
        while (true) {
            // Smaller alphanumeric identifiers belong in the left subtree.
            if (course.courseNumber < current->course.courseNumber) {
                if (current->left == nullptr) {
                    // Attach the new node at the first available left child position.
                    current->left = node;
                    break;
                }
                // Continue down the left branch when it is already occupied.
                current = current->left;
            } else {
                // Equal or larger identifiers follow the right branch.
                if (current->right == nullptr) {
                    // Attach the node when the right child position is available.
                    current->right = node;
                    break;
                }
                // Otherwise continue searching down the right branch.
                current = current->right;
            }
        }
    }
    // Update the course count only after the node has been linked into the tree.
    ++courses.count;
}

// Postorder deletion frees children before their parent.
void deleteNodes(Node* node) {
    // An empty branch is the base case that stops recursion.
    if (node == nullptr) return;
    // Release both subtrees before deleting the parent to avoid losing child pointers.
    deleteNodes(node->left);
    deleteNodes(node->right);
    delete node;
}

void clearTree(BinarySearchTree& courses) {
    // Release all allocated nodes, then reset the tree to its initial empty state.
    deleteNodes(courses.root);
    courses.root = nullptr;
    courses.count = 0;
}

bool loadCourses(const string& fileName, BinarySearchTree& courses) {
    // Use temporary rows to parse and validate the file before replacing existing data.
    vector<vector<string>> candidateRows;
    if (!parseFile(fileName, candidateRows)) return false;
    // Identify courses whose prerequisites remain valid after repeated validation.
    vector<bool> active = validateRows(candidateRows);
    // Preserve the existing tree if opening or reading the new file failed.
    clearTree(courses);
    for (size_t i = 0; i < candidateRows.size(); ++i) {
        // Skip rejected rows so invalid courses never enter the search tree.
        if (!active[i]) continue;
        const vector<string>& row = candidateRows[i];
        // Convert the validated CSV columns into a Course record.
        Course course;
        course.courseNumber = row[0];
        course.name = row[1];
        for (size_t fieldIndex = 2; fieldIndex < row.size(); ++fieldIndex) {
            // Store each prerequisite identifier without imposing a fixed limit.
            course.prerequisites.push_back(row[fieldIndex]);
        }
        // Insert the completed record using its course number as the tree key.
        loadCourse(courses, course);
    }
    return true;
}

const Course* findCourse(const BinarySearchTree& courses, const string& courseNumber) {
    // Start the read-only search at the root without changing the tree.
    const Node* current = courses.root;
    // Follow one branch at a time until the identifier matches or the branch ends.
    while (current != nullptr) {
        // Return the stored course directly when the identifier matches.
        if (current->course.courseNumber == courseNumber) return &current->course;
        // Use the ordering property to eliminate the opposite subtree from the search.
        if (courseNumber < current->course.courseNumber) current = current->left;
        else current = current->right;
    }
    // A missing course is represented by a null pointer.
    return nullptr;
}

void searchCourse(const BinarySearchTree& courses, const string& courseNumber) {
    // Locate the requested record before attempting to access its fields.
    const Course* course = findCourse(courses, courseNumber);
    // Report an unsuccessful search without dereferencing a null pointer.
    if (course == nullptr) {
        cout << "Course not found: " << courseNumber << '\n';
        return;
    }
    cout << course->courseNumber << ", " << course->name << '\n';
    // Distinguish courses with no prerequisites from those requiring other courses.
    if (course->prerequisites.empty()) {
        cout << "Prerequisites: None\n";
    } else {
        cout << "Prerequisites:\n";
        for (const string& prerequisite : course->prerequisites) {
            // Look up each prerequisite so both its identifier and title can be displayed.
            const Course* candidate = findCourse(courses, prerequisite);
            if (candidate != nullptr) {
                cout << candidate->courseNumber << ", " << candidate->name << '\n';
            }
        }
    }
}

// In-order traversal produces a sorted list without an extra sort.
void printInOrder(const Node* node) {
    // An empty branch is the base case that stops recursion.
    if (node == nullptr) return;
    // Visit smaller course identifiers first, then print the current course.
    printInOrder(node->left);
    cout << node->course.courseNumber << ", " << node->course.name << '\n';
    // Visit larger identifiers last to maintain ascending alphanumeric order.
    printInOrder(node->right);
}

void printCourses(const BinarySearchTree& courses) {
    // Handle an empty tree before starting the sorted traversal.
    if (courses.root == nullptr) cout << "No valid courses available.\n";
    else printInOrder(courses.root);
}

int main() {
    // Initialize the course tree and track whether a file has loaded successfully.
    BinarySearchTree courses;
    bool loaded = false;
    string choice;
    cout << "Welcome to the course planner.\n";
    do {
        cout << "\n1. Load Courses\n2. Display Courses\n3. Find Course\n9. Exit\n";
        cout << "What would you like to do? ";
        // Read the entire menu response and exit cleanly if input closes.
        if (!getline(cin, choice)) break;
        choice = trim(choice);
        // Option 1 loads a CSV file selected by the user.
        if (choice == "1") {
            string fileName;
            cout << "Enter course file name: ";
            if (!getline(cin, fileName)) break;
            // Mark the data as loaded only when file processing succeeds.
            if (loadCourses(trim(fileName), courses)) {
                loaded = true;
                cout << courses.count << " courses loaded\n";
            }
        } else if (choice == "2") {
            // Option 2 displays the sorted course list only after a successful load.
            if (loaded) {
                cout << "Here is a sample schedule:\n\n";
                printCourses(courses);
            }
            else cout << "Load courses first.\n";
        } else if (choice == "3") {
            // Option 3 prompts for an identifier and displays course details.
            if (loaded) {
                string courseNumber;
                cout << "What course do you want to know about? ";
                if (!getline(cin, courseNumber)) break;
                courseNumber = trim(courseNumber);
                // Allow advisors to type lowercase course codes.
                for (char& ch : courseNumber) {
                    // Convert safely to uppercase so lowercase search input matches stored identifiers.
                    ch = static_cast<char>(toupper(static_cast<unsigned char>(ch)));
                }
                searchCourse(courses, courseNumber);
            } else cout << "Load courses first.\n";
        } else if (choice != "9") {
            // Report unsupported menu choices and allow the user to try again.
            cout << choice << " is not a valid option.\n";
        }
    // Continue displaying the menu until the user chooses to exit.
    } while (choice != "9");
    // Free dynamically allocated tree nodes before the program terminates.
    clearTree(courses);
    cout << "Thank you for using the course planner!\n";
    return 0;
}
