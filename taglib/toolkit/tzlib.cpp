/***************************************************************************
    copyright            : (C) 2016 by Tsuda Kageyu
    email                : tsuda.kageyu@gmail.com
 ***************************************************************************/

/***************************************************************************
 *   This library is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU Lesser General Public License version   *
 *   2.1 as published by the Free Software Foundation.                     *
 *                                                                         *
 *   This library is distributed in the hope that it will be useful, but   *
 *   WITHOUT ANY WARRANTY; without even the implied warranty of            *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU     *
 *   Lesser General Public License for more details.                       *
 *                                                                         *
 *   You should have received a copy of the GNU Lesser General Public      *
 *   License along with this library; if not, write to the Free Software   *
 *   Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA         *
 *   02110-1301  USA                                                       *
 *                                                                         *
 *   Alternatively, this file is available under the Mozilla Public        *
 *   License Version 1.1.  You may obtain a copy of the License at         *
 *   http://www.mozilla.org/MPL/                                           *
 ***************************************************************************/

#include "tzlib.h"
#include <climits>

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#ifdef HAVE_ZLIB
# include <cstdint>
# include <dlfcn.h>
#endif

using namespace TagLib;

namespace
{
  using Decompress = void (*)(const ByteVector &, unsigned int, ByteVector &);

#ifdef HAVE_ZLIB

// The plugin that links zlib (tzlibplugin.cpp).  Few tags are compressed: it is
// opened when the first one is read, and TagLib does without where there is none.
#define ZLIB_PLUGIN "libtag_zlib.so"

// What may be opened, said to who reads the library without running it:
// <https://uapi-group.org/specifications/specs/elf_dlopen_metadata/>.
#define DLOPEN_NOTE \
  "[{\"feature\":\"zlib\",\"description\":\"compressed ID3v2 frames\"," \
  "\"priority\":\"suggested\",\"soname\":[\"" ZLIB_PLUGIN "\"]}]"
  const struct
  {
    uint32_t namesz, descsz, type;
    char name[4];
    alignas(4) char desc[sizeof DLOPEN_NOTE];
  } dlopenNote __attribute__((used, section(".note.dlopen"), aligned(4)))
    = { 4, sizeof DLOPEN_NOTE, 0x407c0c0a, "FDO", DLOPEN_NOTE };

  Decompress decompressFunction()
  {
    static const auto function = [] {
      void *plugin = dlopen(ZLIB_PLUGIN, RTLD_NOW);
      return plugin ? reinterpret_cast<Decompress>(dlsym(plugin, "taglib_zlib_decompress")) : nullptr;
    }();
    return function;
  }

#else

  Decompress decompressFunction()
  {
    return nullptr;
  }

#endif
}  // namespace

bool zlib::isAvailable()
{
  return decompressFunction() != nullptr;
}

ByteVector zlib::decompress(const ByteVector &data, unsigned int maxLength)
{
  ByteVector outData;
  if(const Decompress function = decompressFunction())
    function(data, maxLength, outData);
  return outData;
}

ByteVector zlib::decompress(const ByteVector &data)
{
  return decompress(data, UINT_MAX);
}
