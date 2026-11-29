#include "signature_sha256.h"
/* TexHoo FP6U3: read-only APCB UMA diagnostic, based on local ROM disassembly.
 * Does not call any APCB write/flush method or UEFI SetVariable.
 * Getter can change internal volatile selection state in AMD's driver.
 * Build with clang x64 MS ABI and lld-link EFI_APPLICATION.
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
 void *createevent,*settimer,*wait,*signal,*close,*check,*install,*reinstall,*uninstall,*handleproto,*reserved,*register_notify,*locatehandle,*locatepath,*installtable,*loadimage,*startimage,*exit,*unload,*exitboot,*monotonic,*stall,*watchdog,*connect,*disconnect,*openproto,*closeproto,*openinfo,*protocols,*locatebuffer;
 STATUS (*locate)(const GUID*,void*,void**);
};
typedef struct {HDR hdr; U16 *vendor; U32 rev; HANDLE inhandle; void *in; HANDLE outhandle; CON *out; HANDLE errhandle; CON *err; void *runtime; BS *boot;} ST;
typedef struct {HDR hdr; void *gettime,*settime,*getwake,*setwake,*setmap,*convert; STATUS (*getvar)(const U16*,const GUID*,U32*,N*,void*);} RT;
typedef STATUS (*GET32)(void*, U8*, U32, U32*);
typedef struct {N revision; void *unused[19]; GET32 get32;} APCB;
static const GUID apcb={0x7189e04e,0x6284,0x4953,{0xa5,0x43,0xa3,0x1f,0x89,0xa1,0xa7,0xbf}};
static const GUID amd={0x3a997502,0x647a,0x4c82,{0x99,0x8e,0x52,0xef,0x94,0x86,0xa2,0x47}};
static const GUID ami={0xec87d643,0xeba4,0x4bb5,{0xa1,0xe5,0x3f,0x3e,0x36,0xb2,0x0d,0xa9}};
static const GUID *volatile anchor=&apcb;
_Static_assert(__builtin_offsetof(APCB,get32)==0xa0,"APCB layout");
_Static_assert(__builtin_offsetof(BS,locate)==320,"BS layout");
_Static_assert(__builtin_offsetof(ST,boot)==96,"ST layout");
_Static_assert(__builtin_offsetof(RT,getvar)==72,"RT layout");
#define L(x) ((const U16*)L##x)
#define UNSUPPORTED 0x8000000000000003ULL
static ST *st;
static void say(const U16*s){st->out->out(st->out,s);}
static void hex(N v){U16 a[19];const char*d="0123456789ABCDEF";a[0]='0';a[1]='x';for(int i=0;i<16;i++)a[i+2]=d[(v>>((15-i)*4))&15];a[18]=0;say(a);say(L("\r\n"));}
static U32 rd(const U8*p){return (U32)p[0]|((U32)p[1]<<8)|((U32)p[2]<<16)|((U32)p[3]<<24);}
static void token(APCB*p,U32 id){U8 group=0xff;U32 v=0xffffffff;STATUS r=p->get32(p,&group,id,&v);say(L("Token: "));hex(id);say(L("Read status: "));hex(r);if(!r){say(L("Purpose/group (raw): "));hex(group);say(L("Value: "));hex(v);}}
STATUS efi_main(HANDLE image,ST *s){(void)image;st=s;RT*rt=(RT*)s->runtime;APCB*p=0;U8 a[0x5a8],b[0x146];N n=sizeof(a);U32 at=0;STATUS r;
 say(L("APCB Probe - FP6U3 - read only\r\n"));
 r=rt->getvar(L("AmdSetup"),&amd,&at,&n,a);say(L("AmdSetup status: "));hex(r);say(L("Size: "));hex(n);if(r||n!=sizeof(a)){say(L("Unexpected AmdSetup. Stop.\r\n"));return UNSUPPORTED;}
 say(L("AMD UMA mode: "));hex(a[0xc1]);say(L("AMD UMA MiB: "));hex(rd(a+0xc4));
 n=sizeof(b);r=rt->getvar(L("Setup"),&ami,&at,&n,b);say(L("AMI Setup status: "));hex(r);if(r||n!=sizeof(b)){say(L("Unexpected AMI Setup. Stop.\r\n"));return UNSUPPORTED;}say(L("AMI UMA MiB: "));hex(rd(b+0x133));
 r=s->boot->locate(anchor,0,(void**)&p);say(L("APCB LocateProtocol: "));hex(r);if(r||!p)return UNSUPPORTED;
 say(L("APCB revision: "));hex(p->revision);if(p->revision!=3)return UNSUPPORTED;
 /* In the supplied exact DXE image, protocol table RVA=0x7ee0,
    getter RVA=0xbc4. Require the expected relative address and prologue. */
 N addr=(N)p->get32;if(addr!=(N)p-0x731cULL){say(L("Unexpected protocol layout. No calls made.\r\n"));return UNSUPPORTED;}
 const U8 expected_sha256[32]={0x50,0x83,0x1d,0x48,0x5e,0xef,0xd1,0xc7,0x99,0xde,0x6a,0x49,0xbd,0xf0,0x7a,0xfb,0xae,0xff,0x34,0x88,0xd2,0x81,0xdb,0x0f,0xca,0x51,0x8f,0x7b,0x92,0xac,0x41,0x3c};
 const U8 *code=(const U8*)addr;if(!sig_matches(code,15,expected_sha256)){say(L("Getter signature mismatch. No calls made.\r\n"));return UNSUPPORTED;}
 say(L("Getter layout matches supplied ROM.\r\n"));token(p,0x37b1f8cf);
 say(L("Finished. No write/flush/reset requested.\r\n"));return 0;
}
