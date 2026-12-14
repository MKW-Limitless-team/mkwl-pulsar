#ifndef _SZSREADER_
#define _SZSREADER_

#include <kamek.hpp>
#include <core/egg/mem/ExpHeap.hpp>

namespace Pulsar {
namespace SzsReader {

bool ReadMember(const char* archivePath, const char* memberName, EGG::ExpHeap* heap,
                u8* dest, u32 destCapacity);

} //namespace SzsReader
} //namespace Pulsar

#endif
