"""Prepare simulator-only copies of the pre-Apple-Silicon C/C++ archives.

Their arm64 objects share iOS's calling convention. Retarget platform metadata
on relocatable objects only. The device libraries are never changed or linked
from this temporary directory. No executable code or symbol offsets change.
"""
import struct,subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[1]
out=root/'build/simlibs'
out.mkdir(parents=True,exist_ok=True)
for lib in (root/'vendor/cocos2d/external').glob('*/prebuilt/ios/*.a'):
    path=out/lib.name
    if path.exists() and path.stat().st_mtime>=max(lib.stat().st_mtime, Path(__file__).stat().st_mtime):continue
    subprocess.run(['xcrun','lipo',lib,'-thin','arm64','-output',path],check=True)
    data=bytearray(path.read_bytes())
    assert data[:8]==b'!<arch>\n'
    pos=8
    while pos<len(data):
        head=data[pos:pos+60]
        assert head[-2:]==b'`\n'
        size=int(head[48:58])
        offset=pos+60+(int(head[3:16]) if head.startswith(b'#1/') else 0)
        pos+=60+size+(size%2)
        if data[offset:offset+4]!=b'\xcf\xfa\xed\xfe':continue
        cpu,sub,kind,num,total=struct.unpack_from('<5I',data,offset+4)
        assert cpu==0x100000c and kind==1
        cursor=offset+32
        commands=[]
        for _ in range(num):
            cmd,length=struct.unpack_from('<II',data,cursor)
            assert length>=8 and cursor+length<=offset+32+total
            chunk=data[cursor:cursor+length]
            if cmd==0x32: # LC_BUILD_VERSION, PLATFORM_IOSSIMULATOR
                struct.pack_into('<I',chunk,8,7)
            if cmd!=0x25: # pre-Xcode 10 LC_VERSION_MIN_IPHONEOS predates simulator platform IDs
                commands.append(chunk)
            cursor+=length
        block=b''.join(commands)
        struct.pack_into('<II',data,offset+16,len(commands),len(block))
        data[offset+32:offset+32+total]=block.ljust(total,b'\0')
    path.write_bytes(data)

