#include <iostream>
#include <fstream>
#include <string>
#include <unistd.h>
using namespace std;
int main(int argc, char* argv[]) {
    cout << "Student File Processing Program started (PID " << getpid() << ")\n";
    if (argc > 1) {
        ifstream file(argv[1]);
        if (!file) { cerr << "Unable to open student file.\n"; return 1; }
        string line; int count=0;
        cout << "Contents of " << argv[1] << ":\n";
        while (getline(file,line)) { cout << "  " << line << '\n'; ++count; }
        cout << "Total lines processed: " << count << '\n';
    } else {
        cout << "Hello from the executed helper program!\n";
    }
    return 0;
}
