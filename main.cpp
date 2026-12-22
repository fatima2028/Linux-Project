#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <limits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/wait.h>
#include <signal.h>
#include <ctime>

using namespace std;

string readLine(const string& prompt) {
    cout << prompt;
    string s;
    getline(cin, s);
    return s;
}
int readNumber(const string& prompt, int low, int high) {
    while (true) {
        string s=readLine(prompt);
        stringstream ss(s); int n; char extra;
        if (!(ss>>n) || (ss>>extra)) { cout<<"Invalid input. Enter a number.\n"; continue; }
        if(n<low || n>high) { cout<<"Choice must be from "<<low<<" to "<<high<<".\n"; continue; }
        return n;
    }
}
bool validName(const string& s) {
    if(s.empty() || s=="." || s==".." || s.find("..")!=string::npos) return false;
    for(char c:s) if(!(isalnum((unsigned char)c)||c=='.'||c=='_'||c=='-')) return false;
    return true;
}
string commandOutput(const char* cmd) {
    string result; char buf[256];
    FILE* p=popen(cmd,"r"); if(!p) return "Unable to run command.\n";
    while(fgets(buf,sizeof(buf),p)) result+=buf;
    pclose(p); return result;
}
void logOp(const string& msg) {
    int fd=open("toolkit.log",O_WRONLY|O_CREAT|O_APPEND,0644);
    if(fd<0) return;
    time_t now=time(nullptr); string line=string(ctime(&now)); 
    if(!line.empty() && line.back()=='\n') line.pop_back();
    line+=" - "+msg+"\n"; write(fd,line.c_str(),line.size()); close(fd);
}
void systemInfo() {
    cout<<"\n--- SYSTEM INFORMATION ---\n";
    cout<<"Username: "<<commandOutput("whoami");
    cout<<"Operating system: "<<commandOutput("uname -sr");
    cout<<"Date and time: "<<commandOutput("date");
    cout<<"CPU: "<<commandOutput("lscpu | grep -E 'Model name|CPU(s):' | head -2");
    cout<<"Memory: "<<commandOutput("free -h");
    struct statvfs v{};
    if(statvfs(".",&v)==0) {
        double used=100.0*(v.f_blocks-v.f_bfree)/v.f_blocks;
        cout<<"Disk usage of current filesystem: "<<used<<"%\n";
    }
    cout<<"Uptime: "<<commandOutput("uptime -p");
    logOp("Viewed system information");
}
void processMonitor() {
    while(true) {
        cout<<"\n--- PROCESS MONITORING ---\n1. Display processes\n2. Search process by name\n3. Terminate process by PID\n4. Back\n";
        int c=readNumber("Choice: ",1,4); if(c==4) return;
        if(c==1) cout<<commandOutput("ps -eo pid,ppid,stat,%cpu,%mem,comm --sort=-%cpu | head -16");
        if(c==2) {
            string name=readLine("Process name: ");
            if(name.empty() || name.find_first_of(" ;|&$`")!=string::npos) { cout<<"Invalid process name.\n"; continue; }
            string cmd="pgrep -l -- '"+name+"'";
            string out=commandOutput(cmd.c_str());
            if(out.empty()) cout<<"Process not found.\n"; else cout<<out;
        }
        if(c==3) {
            string s=readLine("PID to terminate: "); long pid=0;
            try { size_t n; pid=stol(s,&n); if(n!=s.size()) throw 1; } catch(...) { cout<<"Invalid PID.\n"; continue; }
            if(pid<=1 || pid==getpid() || pid==getppid()) { cout<<"Protected PID; operation refused.\n"; continue; }
            if(kill((pid_t)pid,0)!=0) { perror("Process check"); continue; }
            string confirm=readLine("Terminate this process? (y/n): ");
            if(confirm=="y" || confirm=="Y") {
                if(kill((pid_t)pid,SIGTERM)==0) cout<<"Termination signal sent.\n";
                else perror("kill");
                logOp("Requested termination of PID "+to_string(pid));
            } else cout<<"Cancelled.\n";
        }
    }
}
void fileManagement() {
    while(true) {
        cout<<"\n--- FILE AND DIRECTORY MANAGEMENT ---\n1.Create file 2.Create directory 3.Copy file 4.Rename file 5.Delete file 6.List current directory 7.File information 8.Back\n";
        int c=readNumber("Choice: ",1,8); if(c==8)return;
        string a,b;
        if(c==1) {
            a=readLine("File name: "); if(!validName(a)){cout<<"Invalid name.\n";continue;}
            int fd=open(a.c_str(),O_WRONLY|O_CREAT|O_EXCL,0644);
            if(fd<0) perror("Create file"); else {close(fd);cout<<"File created.\n";logOp("Created file "+a);}
        } else if(c==2) {
            a=readLine("Directory name: "); if(!validName(a)){cout<<"Invalid name.\n";continue;}
            if(mkdir(a.c_str(),0755)==0){cout<<"Directory created.\n";logOp("Created directory "+a);}else perror("mkdir");
        } else if(c==3) {
            a=readLine("Source file: "); b=readLine("Destination file: ");
            if(!validName(a)||!validName(b)){cout<<"Invalid name.\n";continue;}
            int in=open(a.c_str(),O_RDONLY); if(in<0){perror("Source");continue;}
            int out=open(b.c_str(),O_WRONLY|O_CREAT|O_TRUNC,0644); if(out<0){perror("Destination");close(in);continue;}
            char buf[4096]; ssize_t n; bool ok=true;
            while((n=read(in,buf,sizeof(buf)))>0){ssize_t w=write(out,buf,n);if(w!=n){ok=false;break;}}
            if(n<0) ok=false;
            close(in); close(out);
            cout << (ok ? "File copied.\n" : "Copy failed.\n");
        } else if(c==4) {
            a=readLine("Current name: "); b=readLine("New name: ");
            if(!validName(a)||!validName(b)){cout<<"Invalid name.\n";continue;}
            if(rename(a.c_str(),b.c_str())==0)cout<<"Renamed.\n";else perror("rename");
        } else if(c==5) {
            a=readLine("File to delete: "); if(!validName(a)){cout<<"Invalid name.\n";continue;}
            if(readLine("Confirm delete? (y/n): ")=="y"){if(unlink(a.c_str())==0)cout<<"Deleted.\n";else perror("unlink");}
        } else if(c==6) {
            DIR* d=opendir("."); if(!d){perror("opendir");continue;} dirent* e;
            while((e=readdir(d))) { cout << e->d_name << "\n"; }
            closedir(d);
        } else if(c==7) {
            a=readLine("File name: "); if(!validName(a)){cout<<"Invalid name.\n";continue;}
            struct stat st{}; if(stat(a.c_str(),&st)!=0){perror("stat");continue;}
            cout<<"Size: "<<st.st_size<<" bytes\nPermissions: "<<oct<<(st.st_mode&0777)<<dec<<"\n";
        }
        logOp("File management operation selected");
    }
}
void processCreation() {
    pid_t p1=fork();
    if(p1<0){perror("fork");return;}
    if(p1==0){long sum=0;for(int i=1;i<=100;i++)sum+=i;cout<<"Child 1 PID "<<getpid()<<": sum 1..100 = "<<sum<<endl;_exit(0);}
    pid_t p2=fork();
    if(p2<0){perror("fork");waitpid(p1,nullptr,0);return;}
    if(p2==0){DIR*d=opendir(".");int count=0;if(d){while(readdir(d))count++;closedir(d);}cout<<"Child 2 PID "<<getpid()<<": directory entries = "<<count<<endl;_exit(0);}
    cout<<"Parent PID: "<<getpid()<<". Waiting for children "<<p1<<" and "<<p2<<".\n";
    waitpid(p1,nullptr,0);waitpid(p2,nullptr,0);cout<<"Both children completed.\n";logOp("Created and waited for two child processes");
}
void processExecution() {
    cout<<"\n1. Run helper program 2. Run ls -l 3. Run date 4. Back\n";
    int c=readNumber("Choice: ",1,4); if(c==4)return;
    pid_t p=fork(); if(p<0){perror("fork");return;}
    if(p==0){
        if(c==1) execl("./hello_prog","hello_prog",(char*)nullptr);
        else if(c==2){char* args[]={(char*)"ls",(char*)"-l",nullptr};execvp("ls",args);}
        else execlp("date","date",(char*)nullptr);
        perror("exec");_exit(1);
    }
    int status=0;waitpid(p,&status,0);
    if(WIFEXITED(status)) cout<<"Child exit status: "<<WEXITSTATUS(status)<<"\n";
    logOp("Executed external program");
}
void synchronization() {
    cout<<"\n1.Normal exit 2.Failure exit 3.Orphan demonstration 4.Zombie demonstration 5.Back\n";
    int c=readNumber("Choice: ",1,5); if(c==5)return;
    pid_t p=fork(); if(p<0){perror("fork");return;}
    if(c==3) {
        if(p==0){sleep(2);cout<<"Child PID "<<getpid()<<" now has parent PID "<<getppid()<<".\n";_exit(0);}
        cout<<"Parent exits; child continues briefly.\n";return;
    }
    if(p==4) {
        if(p==0)_exit(0);
        sleep(1);cout<<"Child process state before wait (may be Z):\n"<<commandOutput(("ps -o pid,ppid,stat,comm -p "+to_string(p)).c_str());
        waitpid(p,nullptr,0);cout<<"Parent collected child with waitpid().\n";return;
    }
    if(p==0)_exit(c==1?0:1);
    int status=0;waitpid(p,&status,0);
    if(WIFEXITED(status))cout<<"Child exit status: "<<WEXITSTATUS(status)<<"\n";
    logOp("Demonstrated process termination and synchronization");
}
void permissions() {
    string name=readLine("File name: "); if(!validName(name)){cout<<"Invalid name.\n";return;}
    struct stat st{};if(stat(name.c_str(),&st)!=0){perror("stat");return;}
    cout<<"Current permissions: "<<oct<<(st.st_mode&0777)<<dec<<"\n";
    string s=readLine("New permissions (3 octal digits, e.g. 644; blank to skip): ");
    if(s.empty())return;
    if(s.size()!=3 || s.find_first_not_of("01234567")!=string::npos){cout<<"Invalid permission mode.\n";return;}
    int mode=stoi(s, nullptr, 8);
    if(chmod(name.c_str(),mode)==0)cout<<"Permissions updated.\n";else perror("chmod");
    logOp("Changed permissions for "+name);
}
void advanced() {
    while(true) {
        cout<<"\n--- ADVANCED FEATURES ---\n1.System health report 2.Automatic backup 3.Process status search 4.View log 5.Permission analyzer 6.Resource warning 7.Multiple child management 8.Student file processing integration 9.Back\n";
        int c=readNumber("Choice: ",1,9); if(c==9)return;
        if(c==1) {
            cout<<commandOutput("uptime; free -h; df -h .; ps -e --no-headers | wc -l");
        } else if(c==2) {
            string f=readLine("File to back up: "); if(!validName(f)){cout<<"Invalid name.\n";continue;}
            struct stat st{}; if(stat(f.c_str(),&st)!=0){perror("source");continue;}
            mkdir("Backup",0755); string dest="Backup/"+f+"_backup";
            int in=open(f.c_str(),O_RDONLY),out=open(dest.c_str(),O_WRONLY|O_CREAT|O_TRUNC,0644);
            if(in<0||out<0){
                perror("backup");
                if(in>=0) close(in);
                if(out>=0) close(out);
                continue;
            }
            char b[4096];ssize_t n;while((n=read(in,b,sizeof(b)))>0)write(out,b,n);close(in);close(out);cout<<"Backup saved to "<<dest<<"\n";
        } else if(c==3) {
            string n=readLine("Process name: ");if(n.empty()||n.find_first_of(" ;|&$`")!=string::npos){cout<<"Invalid name.\n";continue;}
            cout<<commandOutput(("pgrep -a -- '"+n+"'").c_str());
        } else if(c==4) cout<<commandOutput("tail -20 toolkit.log");
        else if(c==5) {
            string f=readLine("File name: ");if(!validName(f)){cout<<"Invalid name.\n";continue;}
            struct stat st{};if(stat(f.c_str(),&st)!=0){perror("stat");continue;}
            mode_t m=st.st_mode;cout<<"Owner: "<<((m&S_IRUSR)?"r":"-")<<((m&S_IWUSR)?"w":"-")<<((m&S_IXUSR)?"x":"-")<<"\n";
            cout<<"Group: "<<((m&S_IRGRP)?"r":"-")<<((m&S_IWGRP)?"w":"-")<<((m&S_IXGRP)?"x":"-")<<"\n";
            cout<<"Others: "<<((m&S_IROTH)?"r":"-")<<((m&S_IWOTH)?"w":"-")<<((m&S_IXOTH)?"x":"-")<<"\n";
        } else if(c==6) {
            int m=readNumber("Memory warning threshold % (1-99): ",1,99);
            int d=readNumber("Disk warning threshold % (1-99): ",1,99);
            cout<<"Selected thresholds: memory "<<m<<"%, disk "<<d<<"%.\n";
            cout<<"Use 'free' and 'df' output above to compare current usage.\n";
        } else if(c==7) {
            vector<pid_t> kids;
            for(int i=0;i<3;i++){pid_t p=fork();if(p==0)_exit(i);if(p>0)kids.push_back(p);}
            for(pid_t p:kids){int st;waitpid(p,&st,0);cout<<"Collected child "<<p<<"\n";}
        } else if(c==8) {
            mkdir("StudentRecords",0755);
            int fd=open("StudentRecords/student.txt",O_WRONLY|O_CREAT|O_TRUNC,0644);
            if(fd<0){perror("student file");continue;}
            string rec="Name: Fatima Kamran\nRoll No: 17477\nSection: L\nCourse: Operating Systems\n";
            write(fd,rec.c_str(),rec.size());close(fd);chmod("StudentRecords/student.txt",0644);
            pid_t p=fork();
            if(p==0){execl("./hello_prog","hello_prog","StudentRecords/student.txt",(char*)nullptr);perror("exec");_exit(1);}
            int st;waitpid(p,&st,0);cout<<"Student file processing completed.\n";
            mkdir("Backup",0755);int in=open("StudentRecords/student.txt",O_RDONLY),out=open("Backup/student_backup.txt",O_WRONLY|O_CREAT|O_TRUNC,0644);
            if(in>=0&&out>=0){char b[512];ssize_t n;while((n=read(in,b,sizeof(b)))>0)write(out,b,n);}
            if(in>=0) close(in);
            if(out>=0) close(out);
        }
        logOp("Advanced feature selected");
    }
}
int main() {
    logOp("Toolkit started");
    while(true) {
        cout<<"\n========================================\n LINUX SYSTEM ADMINISTRATION TOOLKIT\n========================================\n";
        cout<<"1. System Information\n2. Process Monitoring\n3. File and Directory Management\n4. Process Creation (fork)\n5. Process Execution (exec)\n6. Process Termination and Synchronization\n7. File Permissions Management\n8. Advanced Features\n9. Exit\n";
        int c=readNumber("Enter your choice: ",1,9);
        switch(c){case 1:systemInfo();break;case 2:processMonitor();break;case 3:fileManagement();break;case 4:processCreation();break;case 5:processExecution();break;case 6:synchronization();break;case 7:permissions();break;case 8:advanced();break;case 9:logOp("Toolkit exited");cout<<"Thank you for using the toolkit. Goodbye!\n";return 0;}
    }
}
