// CS 300 Project Two
// Advising Assistance Program
// Zachary Russo

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

using namespace std;

// Stores all information for one course.
struct Course {
    string courseNumber;
    string courseTitle;
    vector<string> prerequisites;
};

// Node used by the binary search tree.
struct Node {
    Course course;
    Node* left;
    Node* right;

    explicit Node(const Course& courseValue)
        : course(courseValue), left(nullptr), right(nullptr) {}
};

class BinarySearchTree {
private:
    Node* root;

    // Recursively inserts a course according to its course number.
    Node* insertNode(Node* node, const Course& course) {
        if (node == nullptr) {
            return new Node(course);
        }

        if (course.courseNumber < node->course.courseNumber) {
            node->left = insertNode(node->left, course);
        } else if (course.courseNumber > node->course.courseNumber) {
            node->right = insertNode(node->right, course);
        }

        return node;
    }

    // In-order traversal prints the BST in alphanumeric order.
    void printInOrder(Node* node) const {
        if (node == nullptr) {
            return;
        }

        printInOrder(node->left);
        cout << node->course.courseNumber << ", " << node->course.courseTitle << '\n';
        printInOrder(node->right);
    }

    // Releases all dynamically allocated tree nodes.
    void clearNodes(Node* node) {
        if (node == nullptr) {
            return;
        }

        clearNodes(node->left);
        clearNodes(node->right);
        delete node;
    }

public:
    BinarySearchTree() : root(nullptr) {}

    ~BinarySearchTree() {
        clear();
    }

    void clear() {
        clearNodes(root);
        root = nullptr;
    }

    bool empty() const {
        return root == nullptr;
    }

    void insert(const Course& course) {
        root = insertNode(root, course);
    }

    const Course* search(const string& courseNumber) const {
        Node* current = root;

        while (current != nullptr) {
            if (courseNumber == current->course.courseNumber) {
                return &current->course;
            }

            if (courseNumber < current->course.courseNumber) {
                current = current->left;
            } else {
                current = current->right;
            }
        }

        return nullptr;
    }

    void printCourseList() const {
        printInOrder(root);
    }
};

// Removes leading and trailing whitespace from a string.
string trim(const string& text) {
    size_t first = text.find_first_not_of(" \t\r\n");
    if (first == string::npos) {
        return "";
    }

    size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

// Converts course input to uppercase so searches are case-insensitive.
string toUpper(string text) {
    transform(text.begin(), text.end(), text.begin(),
              [](unsigned char character) { return static_cast<char>(toupper(character)); });
    return text;
}

// Splits one CSV row. The supplied course data does not contain quoted commas,
// so a simple comma-separated parser is sufficient for this project.
vector<string> splitCsvLine(const string& line) {
    vector<string> tokens;
    string token;
    stringstream stream(line);

    while (getline(stream, token, ',')) {
        tokens.push_back(trim(token));
    }

    // getline does not preserve a final empty field after a trailing comma.
    // Add it so the row structure still reflects the input file.
    if (!line.empty() && line.back() == ',') {
        tokens.push_back("");
    }

    return tokens;
}

// Reads and validates the file before placing course objects into the BST.
bool loadCourses(const string& fileName, BinarySearchTree& courses) {
    ifstream inputFile(fileName);

    if (!inputFile.is_open()) {
        cout << "Error: Could not open file " << fileName << ".\n";
        return false;
    }

    vector<vector<string>> records;
    unordered_set<string> courseNumbers;
    string line;
    int lineNumber = 0;

    while (getline(inputFile, line)) {
        ++lineNumber;

        // Ignore fully blank lines, but validate every actual course record.
        if (trim(line).empty()) {
            continue;
        }

        vector<string> tokens = splitCsvLine(line);

        if (tokens.size() < 2 || tokens[0].empty() || tokens[1].empty()) {
            cout << "Error: Invalid course format on line " << lineNumber
                 << ". Each course needs a course number and title.\n";
            return false;
        }

        tokens[0] = toUpper(tokens[0]);

        if (courseNumbers.find(tokens[0]) != courseNumbers.end()) {
            cout << "Error: Duplicate course number " << tokens[0]
                 << " on line " << lineNumber << ".\n";
            return false;
        }

        courseNumbers.insert(tokens[0]);
        records.push_back(tokens);
    }

    inputFile.close();

    if (records.empty()) {
        cout << "Error: The course data file is empty.\n";
        return false;
    }

    // Validate prerequisites only after all course numbers are known.
    // Empty fields are ignored because the provided input uses trailing commas.
    for (const vector<string>& record : records) {
        for (size_t index = 2; index < record.size(); ++index) {
            string prerequisite = toUpper(trim(record[index]));

            if (prerequisite.empty()) {
                continue;
            }

            if (courseNumbers.find(prerequisite) == courseNumbers.end()) {
                cout << "Error: Prerequisite " << prerequisite
                     << " for " << record[0]
                     << " does not exist in the file.\n";
                return false;
            }
        }
    }

    // Only replace the current tree after the entire file passes validation.
    courses.clear();

    for (const vector<string>& record : records) {
        Course course;
        course.courseNumber = record[0];
        course.courseTitle = record[1];

        for (size_t index = 2; index < record.size(); ++index) {
            string prerequisite = toUpper(trim(record[index]));
            if (!prerequisite.empty()) {
                course.prerequisites.push_back(prerequisite);
            }
        }

        courses.insert(course);
    }

    cout << records.size() << " courses loaded successfully.\n";
    return true;
}

// Prints one course and the course number/title of each prerequisite.
void printCourseInformation(const BinarySearchTree& courses, const string& requestedNumber) {
    string courseNumber = toUpper(trim(requestedNumber));
    const Course* course = courses.search(courseNumber);

    if (course == nullptr) {
        cout << "Course " << courseNumber << " was not found.\n";
        return;
    }

    cout << course->courseNumber << ", " << course->courseTitle << '\n';

    if (course->prerequisites.empty()) {
        cout << "Prerequisites: None\n";
        return;
    }

    cout << "Prerequisites: ";

    for (size_t index = 0; index < course->prerequisites.size(); ++index) {
        const string& prerequisiteNumber = course->prerequisites[index];
        const Course* prerequisiteCourse = courses.search(prerequisiteNumber);

        if (index > 0) {
            cout << "; ";
        }

        cout << prerequisiteNumber;
        if (prerequisiteCourse != nullptr) {
            cout << ", " << prerequisiteCourse->courseTitle;
        }
    }

    cout << '\n';
}

void printMenu() {
    cout << "1. Load Data Structure.\n";
    cout << "2. Print Course List.\n";
    cout << "3. Print Course.\n";
    cout << "9. Exit\n";
    cout << "What would you like to do? ";
}

int main() {
    BinarySearchTree courses;
    bool dataLoaded = false;
    string input;

    cout << "Welcome to the course planner.\n";

    while (true) {
        printMenu();
        getline(cin, input);

        stringstream inputStream(trim(input));
        int choice;
        char extraCharacter;

        if (!(inputStream >> choice) || (inputStream >> extraCharacter)) {
            cout << input << " is not a valid option.\n";
            continue;
        }

        if (choice == 1) {
            cout << "Enter the course data file name: ";
            string fileName;
            getline(cin, fileName);
            fileName = trim(fileName);

            dataLoaded = loadCourses(fileName, courses);
        } else if (choice == 2) {
            if (!dataLoaded || courses.empty()) {
                cout << "Please load the course data first using option 1.\n";
                continue;
            }

            cout << "Here is a sample schedule:\n";
            courses.printCourseList();
        } else if (choice == 3) {
            if (!dataLoaded || courses.empty()) {
                cout << "Please load the course data first using option 1.\n";
                continue;
            }

            cout << "What course do you want to know about? ";
            string courseNumber;
            getline(cin, courseNumber);
            printCourseInformation(courses, courseNumber);
        } else if (choice == 9) {
            cout << "Thank you for using the course planner!\n";
            break;
        } else {
            cout << choice << " is not a valid option.\n";
        }
    }

    return 0;
}
