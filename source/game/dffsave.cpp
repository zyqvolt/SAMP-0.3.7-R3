#include "game/modelfile.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 0x000b9a60
DWORD __stdcall ModelSaveChunk(const CModelFileChunk* chunk, const char* filename)
{
    CModelFileStream output;
    output.Write(chunk, 12);
    output.Write(chunk->stream.data, chunk->stream.length);
    return output.SaveFile(filename);
}

// 0x000b9b00
DWORD CDffFile::SaveFile(const char* filename)
{
    CModelFileStream output;
    if (!root)
        return 0;
    DWORD length = geometryList->length + extension->length + frames->length + structure->length;
    root->length = length + atomic->length + 60;
    output.Write(root, 12);
    structure->length = 12;
    output.Write(structure, 12);
    structure->stream.Reset();
    {
        DWORD value = structure->stream.ReadDword();
        output.WriteDword(value);
    }
    output.WriteDword(0);
    output.WriteDword(0);
    output.Write(frames, 12);
    output.Write(frames->stream.data, frames->stream.length);
    output.Write(geometryList, 12);
    output.Write(geometryList->stream.data, geometryList->stream.length);
    output.Write(atomic, 12);
    output.Write(atomic->stream.data, atomic->stream.length);
    output.Write(extension, 12);
    output.Write(extension->stream.data, extension->stream.length);
    return output.SaveFile(filename);
}

// 0x000b9ce0
DWORD CDffFile::SaveCompressedFile(const char* filename)
{
    CModelFileStream output;
    if (!root)
        return 0;
    DWORD value = 0x504d4153;
    output.Write(&value, 4);
    output.WriteByte(1);
    value = root->stream.length;
    output.Write(&value, 4);
    root->stream.Compress();
    value = root->stream.length;
    output.Write(&value, 4);
    output.Write(root->stream.data, root->stream.length);
    return output.SaveFile(filename);
}

// 0x000b9e50
DWORD CDffFile::AppendCollisionFile(const char* filename)
{
    CModelFileChunk chunk;
    if (!root || !extension)
        return (DWORD)-1;
    if (!chunk.stream.LoadFile(filename))
        return (DWORD)-2;
    chunk.length = chunk.stream.length;
    chunk.type = 0x253f2ff;
    return AppendChunk(extension, &chunk);
}
