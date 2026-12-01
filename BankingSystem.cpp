#include <string>
#include <iostream>
using namespace std;
using Money = long long; // cents, not floating point
struct Account { int id; string name; Money balance; };
struct Transaction { int type, from, to; Money amount; };
// Linked queue, following the front/back pointer approach.
class Queue {
    struct Node { Transaction data; Node* next; };
    Node *myFront = nullptr, *myBack = nullptr;
public:
    Queue() = default;
    Queue(const Queue& other);
    Queue& operator=(const Queue& other);
    ~Queue();
    void enqueue(Transaction t);
    bool dequeue(Transaction& t);
    bool empty() const { return myFront == nullptr; }
};
class Bank {
    static const int CAP = 1000;
    Account accounts[CAP]; // kept sorted by account ID
    int count = 0;
    Queue pending;
    struct History { string text; History* next; };
    History* myTop = nullptr; // linked stack, newest first
    int search(int id) const;
    void record(string text);
    static void mergeSort(Account a[], Account temp[], int lo, int hi);
public:
    Bank() = default;
    Bank(const Bank&) = delete;
    Bank& operator=(const Bank&) = delete;
    ~Bank();
    bool create(int id, string name);
    bool update(int id, string name);
    bool remove(int id);
    void inquiry(int id) const;
    void submit(Transaction t) { pending.enqueue(t); }
    void process();
    void report() const;
    void history() const;
    bool save() const;
    bool load();
};
string dollars(Money cents);

#include <fstream>
#include <iomanip>
#include <sstream>
#include <limits>
#include <cstdio>
#include <utility>
string dollars(Money c) { ostringstream s; s << '$' << c/100 << '.' << setw(2) << setfill('0') << c%100; return s.str(); }
void Queue::enqueue(Transaction t) { Node* p = new Node{t,nullptr}; if(myBack) myBack->next=p; else myFront=p; myBack=p; }
bool Queue::dequeue(Transaction& t) { if(empty()) return false; Node* p=myFront; t=p->data; myFront=p->next; if(!myFront) myBack=nullptr; delete p; return true; }
Queue::~Queue() { Transaction t; while(dequeue(t)) {} }
Queue::Queue(const Queue& q) { Queue temp; for(Node* p=q.myFront;p;p=p->next) temp.enqueue(p->data); swap(myFront,temp.myFront); swap(myBack,temp.myBack); }
Queue& Queue::operator=(const Queue& q) { if(this!=&q) { Queue temp(q); swap(myFront,temp.myFront); swap(myBack,temp.myBack); } return *this; }
Bank::~Bank() { while(myTop) { History* p=myTop; myTop=p->next; delete p; } }
int Bank::search(int id) const { int l=0,r=count-1; while(l<=r) { int m=l+(r-l)/2; if(accounts[m].id==id) return m; if(accounts[m].id<id) l=m+1; else r=m-1; } return -1; }
void Bank::record(string s) { myTop=new History{s,myTop}; }
bool Bank::create(int id,string name) { if(id<=0 || name.empty() || count==CAP || search(id)>=0) return false; int i=count; while(i>0 && accounts[i-1].id>id) { accounts[i]=accounts[i-1]; --i; } accounts[i]={id,name,0}; ++count; return true; }
bool Bank::update(int id,string name) { int i=search(id); if(i<0 || name.empty()) return false; accounts[i].name=name; return true; }
bool Bank::remove(int id) { int i=search(id); if(i<0 || accounts[i].balance!=0 || !pending.empty()) return false; for(;i<count-1;++i) accounts[i]=accounts[i+1]; --count; return true; }
void Bank::inquiry(int id) const { int i=search(id); if(i<0) cout<<"Account not found\n"; else cout<<accounts[i].id<<" | "<<accounts[i].name<<" | "<<dollars(accounts[i].balance)<<'\n'; }
void Bank::process() { Transaction t; while(pending.dequeue(t)) { int a=search(t.from), b=search(t.to); bool ok=a>=0 && t.amount>0; if(ok) { Money& x=accounts[a].balance; Money max=numeric_limits<Money>::max(); if(t.type==1 && x<=max-t.amount) x+=t.amount; else if(t.type==2 && x>=t.amount) x-=t.amount; else if(t.type==3 && b>=0 && a!=b && x>=t.amount && accounts[b].balance<=max-t.amount) { x-=t.amount; accounts[b].balance+=t.amount; } else ok=false; } string s=string(ok?"SUCCESS ":"REJECTED ")+(t.type==1?"Deposit":t.type==2?"Withdrawal":"Transfer")+" account "+to_string(t.from)+(t.type==3?" to "+to_string(t.to):"")+" "+dollars(t.amount); record(s); cout<<s<<'\n'; } }
void Bank::mergeSort(Account a[],Account tmp[],int l,int r) { if(l>=r)return; int m=l+(r-l)/2; mergeSort(a,tmp,l,m); mergeSort(a,tmp,m+1,r); int i=l,j=m+1,k=l; while(i<=m && j<=r) tmp[k++]=(a[i].balance>=a[j].balance)?a[i++]:a[j++]; while(i<=m)tmp[k++]=a[i++]; while(j<=r)tmp[k++]=a[j++]; for(i=l;i<=r;++i)a[i]=tmp[i]; }
void Bank::report() const { Account copy[CAP],tmp[CAP]; for(int i=0;i<count;++i)copy[i]=accounts[i]; mergeSort(copy,tmp,0,count-1); for(int i=0;i<count;++i)cout<<copy[i].id<<" | "<<copy[i].name<<" | "<<dollars(copy[i].balance)<<'\n'; }
void Bank::history() const { for(History* p=myTop;p;p=p->next)cout<<p->text<<'\n'; }
bool Bank::save() const { ofstream f("accounts.tmp"); for(int i=0;i<count;++i)f<<accounts[i].id<<' '<<quoted(accounts[i].name)<<' '<<accounts[i].balance<<'\n'; f.close(); return bool(f) && rename("accounts.tmp","accounts.txt")==0; }
bool Bank::load() { ifstream f("accounts.txt"); if(!f)return false; Account temp[CAP],a; int n=0; while(f>>ws && f.peek()!=EOF) { if(!(f>>a.id>>quoted(a.name)>>a.balance) || n==CAP || a.id<=0 || a.name.empty() || a.balance<0 || (n && temp[n-1].id>=a.id))return false; temp[n++]=a; } if(f.bad())return false; for(int i=0;i<n;++i)accounts[i]=temp[i]; count=n; return true; }

#include <sstream>
#include <limits>
#include <fstream>
#include <stdexcept>
string line(string prompt) { cout<<prompt; string s; if(!getline(cin,s))throw runtime_error("Input closed"); return s; }
int number(string prompt) { while(true) { istringstream s(line(prompt)); int n; char extra; if(s>>n && !(s>>extra))return n; cout<<"Enter a valid integer.\n"; } }
Money amount() { while(true) { string s=line("Amount ($): "); Money n=0; int decimals=0; bool dot=false, digit=false,ok=true; for(char c:s) { if(c=='.'&&!dot){dot=true;continue;} if(c<'0'||c>'9'||(dot&&++decimals>2)||n>(numeric_limits<Money>::max()-(c-'0'))/10){ok=false;break;} digit=true;n=n*10+c-'0'; } if(ok&&digit) { while(decimals<2){if(n>numeric_limits<Money>::max()/10){ok=false;break;}n*=10;++decimals;} if(ok&&n>0)return n; } cout<<"Enter a positive amount with at most two decimal places.\n"; } }
int main() { Bank bank; if(ifstream("accounts.txt").good()&&!bank.load()){cerr<<"Invalid account file; refusing to overwrite.\n";return 1;} try { while(true) { cout<<"\nBANKING SYSTEM\n1 Create\n2 Update name\n3 Delete\n4 Balance\n5 Deposit\n6 Withdraw\n7 Transfer\n8 Process queued transactions\n9 Balance report\n10 Transaction history\n0 Process, save and exit\n"; int c=number("Choice: "); if(c==0)break; if(c==1||c==2){int id=number("Account ID: ");string name=line("Name: ");cout<<((c==1?bank.create(id,name):bank.update(id,name))?"Success\n":"Rejected\n");} else if(c==3)cout<<(bank.remove(number("Account ID: "))?"Deleted\n":"Rejected (check balance and pending queue)\n"); else if(c==4)bank.inquiry(number("Account ID: ")); else if(c>=5&&c<=7){int from=number("Account ID: "),to=c==7?number("Destination ID: "):0; bank.submit({c-4,from,to,amount()});cout<<"Queued; select 8 to process.\n";} else if(c==8)bank.process(); else if(c==9)bank.report(); else if(c==10)bank.history(); else cout<<"Invalid choice\n"; } } catch(const runtime_error&){cout<<"\nInput closed.\n";} bank.process(); if(!bank.save()){cerr<<"Save failed.\n";return 1;} }
