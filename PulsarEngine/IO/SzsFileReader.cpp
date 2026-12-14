#include <IO/SzsFileReader.hpp>
#include <core/egg/DVD/DvdRipper.hpp>
#include <core/rvl/dvd/dvd.hpp>
#include <include/c_string.h>

namespace Pulsar {
namespace SzsReader {

static u8 yaz0Window[4096];

static u32 ReadBE32(const u8* p) {
    return (static_cast<u32>(p[0]) << 24) | (static_cast<u32>(p[1]) << 16)
        | (static_cast<u32>(p[2]) << 8) | static_cast<u32>(p[3]);
}

//Decodes until stopAfter output bytes are produced, copying only the wanted range.
static bool Yaz0DecodeRange(const u8* src, u32 srcSize, u32 decodedSize,
                            u32 wantStart, u8* wantBuf, u32 wantCapacity, u32 stopAfter) {
    if(stopAfter > decodedSize) stopAfter = decodedSize;
    u32 srcPos = 0x10;
    u32 outPos = 0;
    u32 flags = 0;
    u32 bits = 0;
    while(outPos < stopAfter) {
        if(bits == 0) {
            if(srcPos >= srcSize) return false;
            flags = src[srcPos++];
            bits = 8;
        }
        --bits;
        const bool literal = (flags & 0x80) != 0;
        flags <<= 1;
        if(literal) {
            if(srcPos >= srcSize) return false;
            const u8 b = src[srcPos++];
            if(outPos >= wantStart && outPos - wantStart < wantCapacity) {
                wantBuf[outPos - wantStart] = b;
            }
            yaz0Window[outPos & 0xFFF] = b;
            ++outPos;
        }
        else {
            if(srcPos + 1 >= srcSize) return false;
            const u32 v = (static_cast<u32>(src[srcPos]) << 8) | src[srcPos + 1];
            srcPos += 2;
            u32 len = v >> 12;
            const u32 off = v & 0xFFF;
            if(len == 0) {
                if(srcPos >= srcSize) return false;
                len = static_cast<u32>(src[srcPos++]) + 18;
            }
            else {
                len += 2;
            }
            if(off >= outPos) return false;
            for(u32 i = 0; i < len; ++i) {
                const u8 b = yaz0Window[(outPos - off - 1) & 0xFFF];
                if(outPos >= wantStart && outPos - wantStart < wantCapacity) {
                    wantBuf[outPos - wantStart] = b;
                }
                yaz0Window[outPos & 0xFFF] = b;
                ++outPos;
                if(outPos >= decodedSize) break;
            }
        }
    }
    return outPos >= stopAfter;
}

struct U8Node {
    u32 typeName;
    u32 dataOffset;
    u32 dataSize;
};

static u32 StrLenBounded(const char* s, u32 maxLen) {
    u32 len = 0;
    while(len < maxLen && s[len] != '\0') ++len;
    return len;
}

bool ReadMember(const char* archivePath, const char* memberName, EGG::ExpHeap* heap,
                u8* dest, u32 destCapacity) {
    DVD::FileInfo info;
    if(!DVD::Open(archivePath, &info)) return false;
    const u32 compSize = info.length;
    DVD::Close(&info);

    u8* compressed = static_cast<u8*>(heap->alloc((compSize + 31) & ~31u, 0x20));
    if(compressed == nullptr) return false;

    u32 rippedSize = 0;
    void* ripped = EGG::DvdRipper::LoadToMainRAM(
        archivePath, compressed, heap, EGG::DvdRipper::ALLOC_FROM_HEAD, 0, nullptr, &rippedSize);
    if(ripped == nullptr) {
        heap->free(compressed);
        return false;
    }

    const u32 decodedSize = ReadBE32(compressed + 4);
    u32 memberOffset = 0;
    u32 memberSize = 0;

    //Pass 1a: decode only the ARC header to locate the node table.
    u8 headerBuf[0x20];
    if(Yaz0DecodeRange(compressed, rippedSize, decodedSize, 0, headerBuf, sizeof(headerBuf), sizeof(headerBuf))) {
        const u32 nodeOffset = ReadBE32(headerBuf + 4);
        const u32 combinedNodeSize = ReadBE32(headerBuf + 8);
        const u32 nodeEnd = nodeOffset + combinedNodeSize;
        u8* nodeBuf = nullptr;
        if(nodeOffset >= sizeof(headerBuf) && combinedNodeSize >= sizeof(U8Node)
            && nodeEnd <= decodedSize && nodeEnd <= heap->getAllocatableSize(0x20)) {
            nodeBuf = static_cast<u8*>(heap->alloc(nodeEnd, 0x20));
        }
        if(nodeBuf != nullptr
            && Yaz0DecodeRange(compressed, rippedSize, decodedSize, 0, nodeBuf, nodeEnd, nodeEnd)) {
            const U8Node* nodes = reinterpret_cast<const U8Node*>(nodeBuf + nodeOffset);
            const u32 nodeCount = nodes[0].dataSize;
            if(nodeCount >= 1 && nodeCount * sizeof(U8Node) <= combinedNodeSize) {
                const u32 strTabSize = combinedNodeSize - nodeCount * sizeof(U8Node);
                const char* strTab = reinterpret_cast<const char*>(nodeBuf + nodeOffset + nodeCount * sizeof(U8Node));
                const u32 memberNameLen = StrLenBounded(memberName, 0xFFFFFFFFu);
                for(u32 i = 1; i < nodeCount; ++i) {
                    const u32 nameOff = nodes[i].typeName & 0x00FFFFFF;
                    if(nameOff >= strTabSize) continue;
                    if((nodes[i].typeName >> 24) != 0) continue;
                    const char* name = strTab + nameOff;
                    if(StrLenBounded(name, strTabSize - nameOff) == memberNameLen
                        && strncmp(name, memberName, memberNameLen) == 0) {
                        memberOffset = nodes[i].dataOffset;
                        memberSize = nodes[i].dataSize;
                        break;
                    }
                }
            }
        }
        if(nodeBuf != nullptr) heap->free(nodeBuf);
    }

    bool ok = memberSize > 0 && memberOffset + memberSize <= decodedSize && memberSize <= destCapacity
        && Yaz0DecodeRange(compressed, rippedSize, decodedSize, memberOffset, dest, memberSize,
                           memberOffset + memberSize);
    heap->free(compressed);
    return ok;
}

} //namespace SzsReader
} //namespace Pulsar
