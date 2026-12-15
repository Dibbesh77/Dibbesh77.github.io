//============================================================================
// Name        : ProjectTwo.cpp
// Author      : Dibbesh Banjade
// Course      : CS 300
// Description : ABCU Advising Assistance Program
//============================================================================

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <limits>

using namespace std;

// Course object stores course number, title, and prerequisites
struct Course {
    string courseNumber;
    string courseTitle;
    vector<string> prerequisites;
};

// Node object for binary search tree
struct Node {
    Course course;
    Node* left;
    Node* right;

    Node() {
        left = NULL;
        right = NULL;
    }

    Node(Course aCourse) {
        course = aCourse;
        left = NULL;
        right = NULL;
    }
};

// Binary Search Tree class
class BinarySearchTree {
private:
    Node* root;

    // Add a course node to the tree
    void addNode(Node* node, Course course) {
        if (course.courseNumber < node->course.courseNumber) {
            if (node->left == NULL) {
                node->left = new Node(course);
            } else {
                addNode(node->left, course);
            }
        } else {
            if (node->right == NULL) {
                node->right = new Node(course);
            } else {
                addNode(node->right, course);
            }
        }
    }

    // Print courses in alphanumeric order
    void inOrder(Node* node) {
        if (node != NULL) {
            inOrder(node->left);
            cout << node->course.courseNumber << ", " << node->course.courseTitle << endl;
            inOrder(node->right);
        }
    }

    // Delete all nodes in the tree
    void deleteTree(Node* node) {
        if (node != NULL) {
            deleteTree(node->left);
            deleteTree(node->right);
            delete node;
        }
    }

public:
    BinarySearchTree() {
        root = NULL;
    }

    ~BinarySearchTree() {
        deleteTree(root);
    }

    // Clear the tree before loading a new file
    void clear() {
        deleteTree(root);
        root = NULL;
    }

    // Insert course into tree
    void insert(Course course) {
        if (root == NULL) {
            root = new Node(course);
        } else {
            addNode(root, course);
        }
    }

    // Print full course list
    void printCourseList() {
        inOrder(root);
    }

    // Search for a course by course number
    Course search(string courseNumber) {
        Node* current = root;

        while (current != NULL) {
            if (current->course.courseNumber == courseNumber) {
                return current->course;
            } else if (courseNumber < current->course.courseNumber) {
                current = current->left;
            } else {
                current = current->right;
            }
        }

        Course course;
        return course;
    }

    // Check if tree is empty
    bool isEmpty() {
        return root == NULL;
    }
};

// Remove extra spaces from beginning and end of text
string trim(string text) {
    size_t first = text.find_first_not_of(" \t\r\n");
    size_t last = text.find_last_not_of(" \t\r\n");

    if (first == string::npos) {
        return "";
    }

    return text.substr(first, last - first + 1);
}

// Convert course number to uppercase
string toUpperCase(string text) {
    transform(text.begin(), text.end(), text.begin(), ::toupper);
    return text;
}

// Split one CSV line into separate fields
vector<string> splitCSVLine(string line) {
    vector<string> fields;
    string field;
    stringstream ss(line);

    while (getline(ss, field, ',')) {
        fields.push_back(trim(field));
    }

    return fields;
}

// Load course data from file into BST
bool loadCourses(string fileName, BinarySearchTree* bst) {
    ifstream file(fileName.c_str());

    if (!file.is_open()) {
        cout << "Error: Could not open file. Please check the file name." << endl;
        return false;
    }

    bst->clear();

    string line;

    while (getline(file, line)) {
        if (line.empty()) {
            continue;
        }

        vector<string> fields = splitCSVLine(line);

        if (fields.size() < 2) {
            cout << "Error: Invalid line in file: " << line << endl;
            continue;
        }

        Course course;
        course.courseNumber = toUpperCase(fields.at(0));
        course.courseTitle = fields.at(1);

        for (unsigned int i = 2; i < fields.size(); ++i) {
            if (!fields.at(i).empty()) {
                course.prerequisites.push_back(toUpperCase(fields.at(i)));
            }
        }

        bst->insert(course);
    }

    file.close();
    cout << "Course data loaded successfully." << endl;
    return true;
}

// Print one course and its prerequisites
void printCourseInformation(BinarySearchTree* bst, string courseNumber) {
    courseNumber = toUpperCase(courseNumber);

    Course course = bst->search(courseNumber);

    if (course.courseNumber.empty()) {
        cout << "Course " << courseNumber << " was not found." << endl;
        return;
    }

    cout << course.courseNumber << ", " << course.courseTitle << endl;

    if (course.prerequisites.empty()) {
        cout << "Prerequisites: None" << endl;
    } else {
        cout << "Prerequisites: ";

        for (unsigned int i = 0; i < course.prerequisites.size(); ++i) {
            Course prerequisite = bst->search(course.prerequisites.at(i));

            if (!prerequisite.courseNumber.empty()) {
                cout << prerequisite.courseNumber << ", " << prerequisite.courseTitle;
            } else {
                cout << course.prerequisites.at(i);
            }

            if (i < course.prerequisites.size() - 1) {
                cout << "; ";
            }
        }

        cout << endl;
    }
}

// Display menu choices
void displayMenu() {
    cout << endl;
    cout << "1. Load Data Structure." << endl;
    cout << "2. Print Course List." << endl;
    cout << "3. Print Course." << endl;
    cout << "9. Exit" << endl;
    cout << "What would you like to do? ";
}

int main() {
    BinarySearchTree* bst = new BinarySearchTree();
    int choice = 0;
    string fileName;
    string courseNumber;

    cout << "Welcome to the course planner." << endl;

    while (choice != 9) {
        displayMenu();
        cin >> choice;

        if (cin.fail()) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Invalid input. Please enter a number." << endl;
            continue;
        }

        switch (choice) {
        case 1:
            cout << "Enter the course file name: ";
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            getline(cin, fileName);
            loadCourses(fileName, bst);
            break;

        case 2:
            if (bst->isEmpty()) {
                cout << "Please load the course data first." << endl;
            } else {
                cout << "Here is a sample schedule:" << endl;
                bst->printCourseList();
            }
            break;

        case 3:
            if (bst->isEmpty()) {
                cout << "Please load the course data first." << endl;
            } else {
                cout << "What course do you want to know about? ";
                cin >> courseNumber;
                printCourseInformation(bst, courseNumber);
            }
            break;

        case 9:
            cout << "Thank you for using the course planner!" << endl;
            break;

        default:
            cout << choice << " is not a valid option." << endl;
            break;
        }
    }

    delete bst;
    return 0;
}
