#include "leis/platform/file.h"

#include <fstream>
#include <ios>

namespace leis
{
std::vector<u32> ReadSpv(const char *Path)
{
    std::ifstream File(Path, std::ios::ate | std::ios::binary);
    if(!File.is_open())
    {
        fprintf(stderr, "cannot open %s\n", Path);
        return {};
    }

    size_t ByteSize = (size_t)File.tellg();
    if(ByteSize == 0 || ByteSize % 4 != 0)
    {
        fprintf(stderr, "%s is not SPIRV-V (%lld bytes)\n", Path, (long long)ByteSize);
        return {};
    }
    std::vector<u32> Words((size_t)(ByteSize / 4));
    File.seekg(0);
    if(!File.read((char *)Words.data(), ByteSize))
    {
        fprintf(stderr, "failed reading %s\n", Path);
        return {};
    }
    return Words;
}
} // namespace leis
