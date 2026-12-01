#include <cstdio>
#include <cstdint>
#include <cassert>
static int vivos=0, abortados=0;
struct ClientContext{ClientContext* n=nullptr;int rc=0;bool ab=false;ClientContext(){vivos++;}
 ClientContext* next()const{return n;} ClientContext* next(ClientContext* x){n=x;return x;}
 void ref(){rc++;} void abort(){ab=true;abortados++;} void unref(){if(--rc==0){vivos--;delete this;}}};
struct WiFiServer{protected: ClientContext* _unclaimed=nullptr; public: void add(){auto c=new ClientContext; if(!_unclaimed)_unclaimed=c; else{auto p=_unclaimed;while(p->n)p=p->n;p->n=c;}} int len(){int k=0;for(auto p=_unclaimed;p;p=p->n)k++;return k;}};
class ServidorLimitado : public WiFiServer {
public:
#include "_podar.h"
};
int main(){for(int tot=0;tot<8;tot++)for(int mx=1;mx<4;mx++){ServidorLimitado s;vivos=abortados=0;for(int i=0;i<tot;i++)s.add();
 int n=s.podar(mx);int esp=tot>mx?tot-mx:0;assert(n==esp);assert(s.len()==(tot<mx?tot:mx));assert(vivos==s.len());assert(abortados==esp);}
 puts("podar: ok (0-7 conexões, limites 1-3)");}
