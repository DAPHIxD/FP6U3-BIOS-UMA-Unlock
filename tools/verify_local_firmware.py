#!/usr/bin/env python3
"""Read-only verification of extracted PE32 modules. Never writes firmware."""
import argparse, hashlib, struct, uuid
from pathlib import Path
IFR_SHA = "1e02b42eac72c6d7e12291281a418919d15ff4704cd23291595373a6cf7b3be1"
GETTER_SHA = "50831d485eefd1c799de6a49bdf07afbaeff3488d281db0fca518f7b92ac413c"
def sha(b): return hashlib.sha256(b).hexdigest()
def rva_offset(data, rva, n):
    if data[:2] != b"MZ": raise ValueError("Expected extracted PE32+ image (not whole ROM/TE)")
    pe = struct.unpack_from("<I", data, 0x3c)[0]
    if data[pe:pe+4] != b"PE\0\0": raise ValueError("Invalid PE")
    sections = struct.unpack_from("<H", data, pe+6)[0]
    optsize = struct.unpack_from("<H", data, pe+20)[0]
    if struct.unpack_from("<H",data,pe+24)[0] != 0x20b: raise ValueError("Expected PE32+")
    for i in range(sections):
        start = pe+24+optsize+40*i
        vs, va, rawsize, raw = struct.unpack_from("<IIII", data, start+8)
        if va <= rva and rva+n <= va+rawsize and raw+rva-va+n <= len(data):
            return raw+rva-va
    raise ValueError("RVA not backed by file data")
def verify_setup(path):
    data = path.read_bytes(); candidates=[]
    for i in range(len(data)-126):
        if data[i] != 5 or data[i+1] != 0x9a: continue
        if struct.unpack_from("<HHH",data,i+6) != (0xe3,1,0x133): continue
        if sha(data[i:i+127]) == IFR_SHA: candidates.append(i)
    if len(candidates)!=1: raise ValueError(f"Expected one exact IFR match, got {len(candidates)}")
    print(f"IFR PASS: file offset {candidates[0]:#x}; SHA-256 {IFR_SHA}")
def verify_apcb(path):
    data=path.read_bytes()
    guid=uuid.UUID("7189e04e-6284-4953-a543-a31f89a1a7bf").bytes_le
    if guid not in data: raise ValueError("APCB protocol GUID not present in extracted image")
    o=rva_offset(data,0xbc4,15); table=rva_offset(data,0x7ee0,8)
    if sha(data[o:o+15]) != GETTER_SHA: raise ValueError("Getter hash mismatch")
    if struct.unpack_from("<Q",data,table)[0]!=3: raise ValueError("Table revision mismatch")
    slot=rva_offset(data,0x7ee0+0xa0,8)
    pe=struct.unpack_from("<I",data,0x3c)[0]
    base=struct.unpack_from("<Q",data,pe+24+24)[0]
    if struct.unpack_from("<Q",data,slot)[0]!=base+0xbc4: raise ValueError("Getter table pointer mismatch")
    print(f"APCB fingerprint PASS: getter file offset {o:#x}; SHA-256 {GETTER_SHA}")
    print("This checks file layout, not runtime safety or compatibility.")
if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--setup",type=Path);parser.add_argument("--apcb",type=Path)
    args=parser.parse_args()
    if not (args.setup or args.apcb): parser.error("specify --setup and/or --apcb")
    try:
        if args.setup: verify_setup(args.setup)
        if args.apcb: verify_apcb(args.apcb)
    except (ValueError,OSError,struct.error) as e: parser.exit(1,f"FAIL: {e}\n")
