/* CbsSync16 - experimental form-level launcher for TexHoo FP6U3.
 * No direct SetVariable, RouteConfig, flash, or reset. Browser may persist settings.
 * Build: clang --target=x86_64-pc-windows-msvc -ffreestanding -fshort-wchar -fno-stack-protector -O2 -Wall -Wextra -Werror -c CbsSync16.c -o CbsSync16.obj
 * lld-link /subsystem:efi_application /entry:efi_main /nodefaultlib /machine:x64 /out:CbsSync16.efi CbsSync16.obj
 */
typedef unsigned char U8;
typedef unsigned short U16;
typedef unsigned int U32;
typedef unsigned long long N;
typedef N STATUS;
typedef void *HANDLE;
typedef struct {U32 a; U16 b,c; U8 d[8];} GUID;
typedef struct {N sig; U32 rev,size,crc,res;} HDR;
typedef struct CON CON;
struct CON {void *reset; STATUS (*out)(CON*,const U16*);};
typedef struct BS BS;
struct BS {HDR hdr; void *raise,*restore,*allocpages,*freepages,*getmap;
 STATUS (*alloc)(U32,N,void**); STATUS (*free)(void*);
 void *createevent,*settimer,*wait,*signal,*close,*check,*install,*reinstall,*uninstall; STATUS (*handleproto)(HANDLE,const GUID*,void**); void *reserved,*register_notify,*locatehandle,*locatepath,*installtable,*loadimage,*startimage,*exit,*unload,*exitboot,*monotonic,*stall,*watchdog,*connect,*disconnect,*openproto,*closeproto,*openinfo,*protocols; STATUS (*locatebuffer)(U32,const GUID*,void*,N*,HANDLE**);
 STATUS (*locate)(const GUID*,void*,void**);
};
typedef struct {HDR hdr; U16 *vendor; U32 rev; HANDLE inhandle; void *in; HANDLE outhandle; CON *out; HANDLE errhandle; CON *err; void *runtime; BS *boot;} ST;
typedef struct DB DB;
struct DB {void *newpack,*remove,*update; STATUS (*list)(const DB*,U8,const GUID*,N*,HANDLE*); STATUS (*export)(const DB*,HANDLE,N*,void*);};
typedef struct FB FB;
struct FB {STATUS (*send)(const FB*,HANDLE*,N,const GUID*,U16,const void*,N*);};
typedef struct {U16 scan,unicode;} KEY;
typedef struct {STATUS (*scope)(U32); STATUS (*hotkey)(KEY*,U32,U16,U16*);} EXT;
typedef struct {HDR hdr; void *gettime,*settime,*getwake,*setwake,*setmap,*convert; STATUS (*getvar)(const U16*,const GUID*,U32*,N*,void*);} RT;
static const GUID dbguid={0xef9fc172,0xa1b2,0x4693,{0xb3,0x27,0x6d,0x32,0xfc,0x41,0x60,0x42}};
static const GUID fbguid={0xb9d4c360,0xbcfb,0x4f9b,{0x92,0x98,0x53,0xc1,0x36,0x98,0x22,0x58}};
static const GUID extguid={0x1f73b18d,0x4630,0x43c1,{0xa1,0xde,0x6f,0x80,0x85,0x5d,0x7d,0xa4}};
static const GUID cbsguid={0xb04535e3,0x3004,0x4946,{0x9e,0xb7,0x14,0x94,0x28,0x98,0x30,0x53}};
#define ERR(x) ((x)>>63)
#define SMALL 0x8000000000000005ULL
#define ABORT 0x8000000000000015ULL
#define L(x) ((const U16*)L##x)
static ST *st;
static const GUID *volatile reloc_anchor = &cbsguid;
static const GUID amdguid={0x3a997502,0x647a,0x4c82,{0x99,0x8e,0x52,0xef,0x94,0x86,0xa2,0x47}};
static const GUID setupguid={0xec87d643,0xeba4,0x4bb5,{0xa1,0xe5,0x3f,0x3e,0x36,0xb2,0x0d,0xa9}};
_Static_assert(__builtin_offsetof(RT,getvar)==72,"Runtime services layout");
_Static_assert(__builtin_offsetof(BS,locate)==320,"Boot Services layout");
_Static_assert(__builtin_offsetof(ST,boot)==96,"System Table layout");
static void say(const U16*s){st->out->out(st->out,s);}
static void hex(STATUS v){U16 s[19]; const char *d="0123456789ABCDEF"; s[0]='0';s[1]='x'; for(int i=0;i<16;i++)s[i+2]=d[(v>>((15-i)*4))&15];s[18]=0;say(s);say(L("\r\n"));}
static STATUS fail(const U16*s,STATUS v){say(s);hex(v);return ERR(v)?v:ABORT;}
static U32 read32(const U8*p){return (U32)p[0]|((U32)p[1]<<8)|((U32)p[2]<<16)|((U32)p[3]<<24);}
static int same(const U8*p,const U8*q,N n){for(N i=0;i<n;i++)if(p[i]!=q[i])return 0;return 1;}

static U16 rd16(const U8*p){return (U16)(p[0]|((U16)p[1]<<8));}
static const GUID loaded={0x5b1b31a1,0x9562,0x11d2,{0x8e,0x3f,0x00,0xa0,0xc9,0x69,0x72,0x3b}};
static const GUID tse={0xb1da0adf,0x4f77,0x4070,{0xa8,0x8e,0xbf,0xfe,0x1c,0x60,0x52,0x9a}};
typedef struct {U32 revision;HANDLE parent; ST *system;HANDLE device;const U8 *path;void *reserved;U32 optslen;void *opts;void *base;N size;U32 codetype,datatype;void*unload;} IMG;
_Static_assert(__builtin_offsetof(IMG,base)==64,"Loaded Image layout");
_Static_assert(__builtin_offsetof(BS,handleproto)==152,"HandleProtocol layout");
_Static_assert(__builtin_offsetof(BS,locatebuffer)==312,"LocateHandleBuffer layout");
static int tsepath(const U8 *p){if(!p)return 0;for(N i=0;i<64;i++){U16 l=rd16(p+2);if(l<4||l>4096)return 0;if(p[0]==0x7f)return 0;if(p[0]==4&&p[1]==6&&l==20&&same(p+4,(const U8*)&tse,16))return 1;p+=l;}return 0;}
/* Match a loaded EFI image file-path node ending in SetupBrowser.efi. */
static int externalpath(const U8 *p){
 if(!p)return 0;
 static const char name[]="setupbrowser.efi";
 for(N i=0;i<64;i++){
  U16 l=rd16(p+2);if(l<4||l>4096||p[0]==0x7f)return 0;
  if(p[0]==4&&p[1]==4&&l>=6&&!(l&1)){
   N n=(l-4)/2;if(rd16(p+4+2*(n-1))==0&&n>=sizeof name){
    N start=n-sizeof name;int ok=start==0||rd16(p+4+2*(start-1))=='\\';
    for(N j=0;j<sizeof name-1&&ok;j++){U16 c=rd16(p+4+2*(start+j));if(c>='A'&&c<='Z')c+=32;if(c!=(U16)name[j])ok=0;}
    if(ok)return 1;
   }
  }p+=l;
 }return 0;
}
static int owner(BS*b,FB*f){N n=0;HANDLE*h=0;STATUS r=b->locatebuffer(2,&loaded,0,&n,&h);say(L("LoadedImage enumeration: "));hex(r);if(r||!h)return 0;N addr=(N)f->send;int match=0;for(N i=0;i<n;i++){IMG *im=0;if(b->handleproto(h[i],&loaded,(void**)&im)||!im)continue;N base=(N)im->base;if(addr>=base&&addr-base<im->size){say(L("SendForm owner base: "));hex(base);say(L("SendForm owner offset: "));hex(addr-base);int t=tsepath(im->path);say(L("Owner is AMITSE FV file: "));hex(t);int ext=externalpath(im->path);say(L("Owner is SetupBrowser.efi: "));hex(ext);match=(!t&&ext)?1:0;break;}}b->free(h);return match;}

/* Strictly inspect packages. Return -1 for malformed data, 0 for no match,
 * 1 for a unique matching form, 2 for duplicate matching forms. */
static int inspect(const U8*p,N n){
 N pos=0; int matches=0;
 while(pos<n){
  if(n-pos<20)return -1;
  U32 total=read32(p+pos+16);if(total<20||total>n-pos)return -1;
  N end=pos+total,j=pos+20;
  while(j<end){
   if(end-j<4)return -1;
   U32 len=read32(p+j)&0xffffff;U8 typ=p[j+3];if(len<4||len>end-j)return -1;
   if(typ==2){
    int in=0, form=0, fields=0, store=0, formcount=0, scope=0, targetdepth=0, fsdepth=0, qdepth=0, sixteen=0;
    N k=j+4, e=j+len;
    while(k<e){
     if(e-k<2)return -1;
     const U8 *q=p+k;U8 op=q[0],l=q[1]&127, opens=q[1]>>7;
     if(l<2||l>e-k)return -1;
     if(op==0x29){if(scope<=0)return -1;if(scope==qdepth)qdepth=0;if(scope==targetdepth){form=0;targetdepth=0;}if(scope==fsdepth){in=0;fsdepth=0;}scope--;}
     if(op==0x0e&&l>=18){in=same(q+2,(const U8*)reloc_anchor,16);fsdepth=scope+1;}
     if(in&&op==0x24&&l>=31&&same(q+2,(const U8*)&amdguid,16)&&rd16(q+18)==0x5000&&rd16(q+20)==0x5a8&&same(q+22,(const U8*)"AmdSetup",9))store=1;
     if(in&&op==1&&l>=6){form=(rd16(q+2)==0x702a);if(form){targetdepth=scope+1;formcount++;}}
     if(in&&form&&op==5&&l>=14&&rd16(q+8)==0x5000){
      U16 id=rd16(q+6),off=rd16(q+10);U8 sz=q[13]&3;
      if(id==0xb8&&off==0xc1&&sz==0)fields|=1;
      if(id==0xb9&&off==0xc4&&sz==2&&opens){fields|=2;qdepth=scope+1;}
      if(id==0xba&&off==0x13d&&sz==0)fields|=4;
     }
     if(qdepth&&op==9&&l>=10&&q[5]==2&&read32(q+6)==16384)sixteen++;
     if(op!=0x29&&opens)scope++;
     k+=l;
    }
    if(scope!=0)return -1;
    if(formcount&&store&&fields==7&&sixteen==1)matches+=formcount;
   }
   j+=len;
  }
  pos=end;
 }
 return matches>1?2:matches;
}
static int readvars(RT*r,int require_test){
 U8 amd[0x5a8],setup[0x146];N n=sizeof amd;U32 attr=0;
 STATUS a=r->getvar(L("AmdSetup"),&amdguid,&attr,&n,amd);
 if(a||n!=sizeof amd){say(L("AmdSetup read/size mismatch: "));hex(a);return 0;}
 say(L("AmdSetup size: "));hex(n);say(L("UMA mode: "));hex(amd[0xc1]);say(L("UMA MiB: "));hex(read32(amd+0xc4));say(L("CBS menu flag: "));hex(amd[0x1da]);
 if(require_test&&(amd[0xc1]!=1||amd[0x1da]!=0||read32(amd+0xc4)!=8192)){say(L("Unexpected mode, menu flag or starting UMA. Stop.\r\n"));return 0;}
 n=sizeof setup;attr=0;a=r->getvar(L("Setup"),&setupguid,&attr,&n,setup);
 if(a||n!=sizeof setup){say(L("Setup read/size mismatch: "));hex(a);return 0;}
 say(L("AMI Setup UMA MiB: "));hex(read32(setup+0x133));if(require_test&&(setup[0x132]!=1||read32(setup+0x133)!=16384)){say(L("Expected AMI Forces and 16 GiB. Stop.\r\n"));return 0;}return 1;
}
STATUS efi_main(HANDLE image,ST*s){
 (void)image;if(!s||!s->out||!s->boot||!s->runtime)return ABORT;st=s;BS*b=s->boot;DB*db=0;FB*fb=0;EXT*ex=0;
 STATUS r;N n=0,cap=0;HANDLE*handles=0,selected=0;N matches=0,errors=0;
 say(L("CbsSync16 FP6U3 - EXPERIMENTAL\r\nExpected AMI 16G, AMD 8G, AMD menu flag 0.\r\nNo direct writes or reset. Browser can persist settings.\r\nRisk of boot failure. No verified recovery. Select 16G only.\r\n"));
 int vars=readvars((RT*)s->runtime,1);
 r=b->locate(&fbguid,0,(void**)&fb);say(L("FormBrowser2 status: "));hex(r);
 int havefb=(r==0&&fb!=0&&fb->send&&owner(b,fb));
 r=b->locate(&extguid,0,(void**)&ex);say(L("BrowserEx status: "));hex(r);
 int haveex=(r==0&&ex!=0);
 r=b->locate(&dbguid,0,(void**)&db);if(r||!db)return fail(L("HII database missing: "),r);
 r=db->list(db,2,0,&n,0);if(r!=SMALL||!n||n>1048576||n%sizeof(HANDLE))return fail(L("Cannot list forms: "),r);
 cap=n;r=b->alloc(2,cap,(void**)&handles);if(r||!handles)return fail(L("Allocate handles: "),r);
 r=db->list(db,2,0,&n,handles);if(r||n>cap||n%sizeof(HANDLE)){b->free(handles);return fail(L("List forms: "),r);}
 for(N i=0;i<n/sizeof(HANDLE);i++){
  N z=0,c=0;void*p=0;r=db->export(db,handles[i],&z,0);
  if(r!=SMALL||!z||z>16777216){errors++;continue;}
  c=z;r=b->alloc(2,c,&p);if(r||!p){errors++;continue;}
  r=db->export(db,handles[i],&z,p);
  if(r||z>c){errors++;}else{int m=inspect(p,z);if(m<0)errors++;else {matches+=(N)m;if(m==1)selected=handles[i];}}
  b->free(p);
 }
 b->free(handles);
 say(L("Exact GFX form matches: "));hex(matches);say(L("HII inspection errors: "));hex(errors);
 if(!vars||!havefb||!haveex||matches!=1||errors||!selected||!fb->send||!ex->scope||!ex->hotkey){say(L("PREFLIGHT INCOMPLETE - no form opened.\r\n"));return ABORT;}
 KEY f10={0x14,0}; N action=0;
 r=ex->scope(0);say(L("SetScope(FormLevel): "));hex(r);if(r)return ABORT;
 static U16 hint[]={ 'F','1','0',' ','=',' ','S','a','v','e',' ','c','u','r','r','e','n','t',' ','f','o','r','m',0};
 r=ex->hotkey(&f10,4,0,hint);say(L("Register F10: "));hex(r);if(r){say(L("Hotkey unavailable. No form opened. Reboot before other browser use.\r\n"));return ABORT;}
 say(L("Opening original AMD GFX 0x702A. Select 16G only if accepting risk. F10 submits; Esc exits.\r\n"));
 r=fb->send(fb,&selected,1,reloc_anchor,0x702a,0,&action);
 STATUS cleanup=ex->hotkey(&f10,0,0,0);say(L("Unregister F10: "));hex(cleanup);
 say(L("SendForm result: "));hex(r);say(L("Action request: "));hex(action);
 say(L("Post-form variable readback (not proof of effective VRAM):\r\n"));readvars((RT*)s->runtime,0);
 say(L("No reset by this application. Scope may remain altered until reboot.\r\n"));return r;
}
