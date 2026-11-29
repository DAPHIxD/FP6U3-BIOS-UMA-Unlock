/* ExternalUMA: FP6U3 RAM-only AMI HII expansion for the full external EDK II UiApp. No direct variable/APCB/SPI writes; UiApp can save persistent settings. Reboot removes the HII patch. */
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
struct DB {void *newpack,*remove; STATUS (*update)(const DB*,HANDLE,const void*); STATUS (*list)(const DB*,U8,const GUID*,N*,HANDLE*); STATUS (*export)(const DB*,HANDLE,N*,void*);};
typedef struct FB FB;
struct FB {STATUS (*send)(const FB*,HANDLE*,N,const GUID*,U16,const void*,N*);};
typedef struct {U16 scan,unicode;} KEY;
typedef struct {STATUS (*scope)(U32); STATUS (*hotkey)(KEY*,U32,U16,U16*);} EXT;
typedef struct {HDR hdr; void *gettime,*settime,*getwake,*setwake,*setmap,*convert; STATUS (*getvar)(const U16*,const GUID*,U32*,N*,void*);} RT;
static const GUID dbguid={0xef9fc172,0xa1b2,0x4693,{0xb3,0x27,0x6d,0x32,0xfc,0x41,0x60,0x42}};
static const GUID fbguid={0xb9d4c360,0xbcfb,0x4f9b,{0x92,0x98,0x53,0xc1,0x36,0x98,0x22,0x58}};
static const GUID cbsguid={0x7b59104a,0xc00d,0x4158,{0x87,0xff,0xf0,0x4d,0x63,0x96,0xa9,0x15}};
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
static int inspect(const U8*p,N n,N*options,U32*mask){
 N pos=0;int matches=0;
 while(pos<n){if(n-pos<20)return -1;U32 total=read32(p+pos+16);if(total<20||total>n-pos)return -1;N end=pos+total,j=pos+20;
 while(j<end){if(end-j<4)return -1;U32 len=read32(p+j)&0xffffff;U8 typ=p[j+3];if(len<4||len>end-j)return -1;
 if(typ==2){int in=0,form=0,store=0,scope=0,fd=0,fsd=0,qd=0;N k=j+4,e=j+len;
 while(k<e){if(e-k<2)return -1;const U8*q=p+k;U8 op=q[0],l=q[1]&127,opens=q[1]>>7;if(l<2||l>e-k)return -1;
 if(op==0x29){if(scope<=0)return -1;if(scope==qd)qd=0;if(scope==fd){form=0;fd=0;}if(scope==fsd){in=0;store=0;fsd=0;}scope--;}
 if(op==0x0e&&l>=18){in=same(q+2,(const U8*)reloc_anchor,16);fsd=scope+1;store=0;}
 if(in&&op==0x24&&l>=28&&same(q+2,(const U8*)&setupguid,16)&&rd16(q+18)==1&&rd16(q+20)==0x146&&same(q+22,(const U8*)"Setup",6))store=1;
 if(in&&op==1&&l>=6){form=rd16(q+2)==0x2787;if(form)fd=scope+1;}
 if(in&&form&&store&&op==5&&l>=14&&rd16(q+6)==0xe3&&rd16(q+8)==1&&rd16(q+10)==0x133&&(q[13]&3)==2&&opens){matches++;qd=scope+1;}
 if(qd&&op==9&&l>=10&&q[5]==2){U32 v=read32(q+6);(*options)++;say(L("AMI option MiB: "));hex(v);switch(v){case 64:*mask|=1;break;case 128:*mask|=2;break;case 256:*mask|=4;break;case 512:*mask|=8;break;case 1024:*mask|=16;break;case 2048:*mask|=32;break;case 3072:*mask|=64;break;case 4096:*mask|=128;break;case 8192:*mask|=256;break;case 16384:*mask|=512;break;case 0xffffffff:*mask|=1024;break;}}
 if(op!=0x29&&opens)scope++;k+=l;}if(scope)return -1;}
 j+=len;}pos=end;}return matches;}
static int readvars(RT*r){U8 a[0x5a8],b[0x146];N n=sizeof a;U32 at=0;STATUS x=r->getvar(L("AmdSetup"),&amdguid,&at,&n,a);if(x||n!=sizeof a)return 0;say(L("AMD menu flag: "));hex(a[0x1da]);say(L("AMD UMA MiB: "));hex(read32(a+0xc4));n=sizeof b;x=r->getvar(L("Setup"),&setupguid,&at,&n,b);if(x||n!=sizeof b)return 0;say(L("AMI menu flag: "));hex(b[0x127]);say(L("AMI UMA MiB: "));hex(read32(b+0x133));return 1;}

/* Exact IFR question from user-supplied FP6U3 Setup.bin.efi. */
static const U8 original[127]={0x05,0x9a,0xe7,0x00,0xe8,0x00,0xe3,0x00,0x01,0x00,0x33,0x01,0x10,0x12,0x40,0x00,0x00,0x00,0xff,0xff,0xff,0xff,0x00,0x00,0x00,0x00,0x5b,0x09,0x00,0x00,0x02,0x00,0x08,0x00,0x00,0x09,0x0a,0x05,0x00,0x02,0x02,0xff,0xff,0xff,0xff,0x09,0x0a,0xe3,0x04,0x02,0x02,0x40,0x00,0x00,0x00,0x09,0x0a,0xe4,0x04,0x02,0x02,0x80,0x00,0x00,0x00,0x09,0x0a,0xe5,0x04,0x02,0x02,0x00,0x01,0x00,0x00,0x09,0x0a,0xe6,0x04,0x02,0x02,0x00,0x02,0x00,0x00,0x09,0x0a,0xe7,0x04,0x02,0x02,0x00,0x04,0x00,0x00,0x09,0x0a,0xe8,0x04,0x02,0x02,0x00,0x08,0x00,0x00,0x09,0x0a,0x1c,0x06,0x02,0x02,0x00,0x0c,0x00,0x00,0x09,0x0a,0xe9,0x04,0x02,0x02,0x00,0x10,0x00,0x00,0x29,0x02};
static const GUID strguid={0x0fd96974,0x23aa,0x4cdc,{0xb9,0xcb,0x98,0xd1,0x77,0x50,0x32,0x2a}};
typedef struct HS HS;
struct HS {void *newstr;STATUS (*get)(const HS*,const char*,HANDLE,U16,U16*,N*,void*);};
typedef struct IN IN;
struct IN {void *reset;STATUS (*read)(IN*,KEY*);HANDLE wait;};
#define NOTREADY 0x8000000000000006ULL
static void copy(U8*d,const U8*s,N n){for(N i=0;i<n;i++)d[i]=s[i];}
static void w32(U8*p,U32 x){for(int i=0;i<4;i++)p[i]=(U8)(x>>(i*8));}
static int string_is(HS*h,HANDLE t,U16 id,const U16*word){U16 buf[32];N n=sizeof buf;STATUS r=h->get(h,"en-US",t,id,buf,&n,0);N l=0;while(word[l])l++;return !r&&n==(l+1)*2&&same((const U8*)buf,(const U8*)word,n);}
/* Build a forms-only package list. Other package types are left alone by UpdatePackageList. */
static int forms(const U8*p,N n,U8*out,N cap,N*used){
 if(n<24||read32(p+16)!=n||cap<24)return 0;
 N j=20,o=20;int count=0,ended=0;copy(out,p,20);
 while(j<n){if(n-j<4)return 0;U32 l=read32(p+j)&0xffffff;U8 type=p[j+3];if(l<4||l>n-j)return 0;
 if(type==0xdf){if(l!=4||j+l!=n)return 0;ended=1;break;}
 if(type==2){if(l>cap-o||cap-o-l<4)return 0;copy(out+o,p+j,l);o+=l;count++;}j+=l;}
 if(!count||!ended)return 0;w32(out+o,0xdf000004);o+=4;w32(out+16,(U32)o);*used=o;return 1;}
/* Insert exactly two options before the question END, only in its exact known form. */
static int patch(const U8*p,N n,U8*out,N cap,U16 id8,U16 id16,N*used){
 if(n<24||n>0xffffffffu-20||cap<n+20||read32(p+16)!=n)return 0;
 N j=20,ins=0,pack=0;int count=0;
 while(j<n){if(n-j<4)return 0;U32 l=read32(p+j)&0xffffff;U8 typ=p[j+3];if(l<4||l>n-j)return 0;
 if(typ==2){if(l>0xffffff-20)return 0;N k=j+4,e=j+l;while(k<e){if(e-k<2)return 0;U8 z=p[k+1]&127;if(z<2||z>e-k)return 0;
 if(e-k>=sizeof original&&same(p+k,original,sizeof original)){count++;ins=k+sizeof original-2;pack=j;}k+=z;}}
 j+=l;}
 if(count!=1)return 0;
 copy(out,p,ins);U8 a[10]={9,10,0,0,2,2,0,0,0,0};a[2]=(U8)id8;a[3]=(U8)(id8>>8);w32(a+6,8192);copy(out+ins,a,10);a[2]=(U8)id16;a[3]=(U8)(id16>>8);w32(a+6,16384);copy(out+ins+10,a,10);copy(out+ins+20,p+ins,n-ins);w32(out+16,(U32)(n+20));w32(out+pack,read32(p+pack)+20);*used=n+20;return 1;}
static STATUS exportone(BS*b,DB*d,HANDLE h,U8**p,N*n){*p=0;*n=0;STATUS r=d->export(d,h,n,0);if(r!=SMALL||!*n||*n>16777216)return ABORT;N cap=*n;r=b->alloc(2,cap,(void**)p);if(r||!*p)return ABORT;r=d->export(d,h,n,*p);if(r||*n>cap){b->free(*p);*p=0;return ABORT;}return 0;}
static int verify(BS*b,DB*d,HANDLE h,const U8*expected,N en){U8*p=0,*f=0;N n=0,z=0;int ok=0;if(exportone(b,d,h,&p,&n))return 0;if(!b->alloc(2,n,(void**)&f)&&f){if(forms(p,n,f,n,&z)&&z==en&&same(f,expected,z))ok=1;b->free(f);}b->free(p);return ok;}

STATUS efi_main(HANDLE image,ST*s){(void)image;if(!s||!s->out||!s->boot||!s->runtime||!s->in)return ABORT;st=s;BS*b=s->boot;DB*db=0;FB*fb=0;HS*hs=0;STATUS r;N n=0,cap=0;HANDLE*h=0,target=0;N matches=0,errors=0,options=0;U32 mask=0;
 say(L("ExternalUMA FP6U3 - external browser HII preparation\r\nNo direct NVRAM/APCB/SPI writes. Browser saves can be persistent.\r\n"));int vars=readvars((RT*)s->runtime);
 r=b->locate(&fbguid,0,(void**)&fb);int external=0;if(!r&&fb&&fb->send)external=owner(b,fb);
 r=b->locate(&dbguid,0,(void**)&db);if(r||!db||!db->update)return fail(L("HII database missing: "),r);
 r=b->locate(&strguid,0,(void**)&hs);if(r||!hs||!hs->get)return fail(L("HII string protocol missing: "),r);
 r=db->list(db,2,0,&n,0);if(r!=SMALL||!n||n>1048576||n%sizeof(HANDLE))return fail(L("Cannot list forms: "),r);
 cap=n;r=b->alloc(2,cap,(void**)&h);if(r||!h)return fail(L("Allocate handles: "),r);r=db->list(db,2,0,&n,h);if(r||n>cap||n%sizeof(HANDLE)){b->free(h);return fail(L("List forms: "),r);}
 for(N i=0;i<n/sizeof(HANDLE);i++){N z=0;U8*p=0;if(exportone(b,db,h[i],&p,&z)){errors++;continue;}int m=inspect(p,z,&options,&mask);if(m<0)errors++;else{matches+=(N)m;if(m==1)target=h[i];}b->free(p);}b->free(h);
 say(L("Exact AMI UMA question matches: "));hex(matches);say(L("Option count: "));hex(options);say(L("Option mask: "));hex(mask);say(L("HII inspection errors: "));hex(errors);
 if(!(vars&&external&&target&&matches==1&&options==9&&mask==0x4ff&&!errors)){say(L("EXTERNAL UMA PREFLIGHT FAIL. No HII update.\r\n"));return ABORT;}
 U16 id8=0x4ea,id16=0x4eb;
 if(!string_is(hs,target,0x4e9,L("4G"))||!string_is(hs,target,id8,L("8G"))||!string_is(hs,target,id16,L("16G"))){say(L("Existing string labels not verified. No HII update.\r\n"));return ABORT;}
 U8*p=0,*orig=0,*mod=0;N sz=0,os=0,ms=0;int changed=0;STATUS result=ABORT;
 if(exportone(b,db,target,&p,&sz))return ABORT;
 if(b->alloc(2,sz,(void**)&orig)||!orig)goto end;
 if(!forms(p,sz,orig,sz,&os))goto end;
 if(b->alloc(2,os+20,(void**)&mod)||!mod)goto end;
 if(!patch(orig,os,mod,os+20,id8,id16,&ms))goto end;
 say(L("EXTERNAL UMA PREFLIGHT PASS.\r\nAdding 8G and 16G to HII RAM database only.\r\n"));
 changed=1;r=db->update(db,target,mod);say(L("HII update status: "));hex(r);
 if(r||!verify(b,db,target,mod,ms)){say(L("Updated form not verified; restoring original.\r\n"));goto end;}
 say(L("EXTERNAL UMA PASS: original 9 + 8G + 16G.\r\nHII patch remains active for this boot only.\r\nRun UiApp.efi for the full external browser.\r\nUse AMI Setup > Advanced > Graphics Configuration.\r\nReboot to discard the RAM-only HII patch.\r\n"));
 changed=0;result=0;
end:
 if(changed){r=db->update(db,target,orig);say(L("Restore original HII status: "));hex(r);if(r||!verify(b,db,target,orig,os)){say(L("HII RESTORE NOT VERIFIED. Do not save; reboot.\r\n"));result=ABORT;}else say(L("Original HII forms restored and verified.\r\n"));}
 if(mod)b->free(mod);if(orig)b->free(orig);if(p)b->free(p);
 say(L("Post-patch readback:\r\n"));readvars((RT*)s->runtime);say(L("No application reset or direct firmware writes requested.\r\n"));return result;
}
