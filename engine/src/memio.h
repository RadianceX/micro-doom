//
// Copyright(C) 1993-1996 Id Software, Inc.
// Copyright(C) 2005-2014 Simon Howard
// Copyright(C) 2021-2022 Graham Sanderson
//
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//

/**
 * @file
 * @brief In-memory stream I/O.
 */

#ifndef MEMIO_H
#define MEMIO_H

typedef struct _MEMFILE MEMFILE;

typedef enum
{
    MEM_SEEK_SET,
    MEM_SEEK_CUR,
    MEM_SEEK_END,
} mem_rel_t;

/**
 * @brief Open a memory area for reading.
 *
 * @param buf Memory.
 * @param buflen Length in bytes.
 * @return Stream.
 */
MEMFILE *mem_fopen_read(const void *buf, size_t buflen);

/**
 * @brief Read from a memory stream.
 *
 * @param buf Destination.
 * @param size Size of an item.
 * @param nmemb Number of items.
 * @param stream Stream.
 * @return Number of items read.
 */
size_t mem_fread(void *buf, size_t size, size_t nmemb, MEMFILE *stream);

/**
 * @brief Open a memory stream for writing.
 *
 * @return Stream.
 */
MEMFILE *mem_fopen_write(void);

/**
 * @brief Write to a memory stream.
 *
 * @param ptr Data.
 * @param size Size of an item.
 * @param nmemb Number of items.
 * @param stream Stream.
 * @return Number of items written.
 */
size_t mem_fwrite(const void *ptr, size_t size, size_t nmemb, MEMFILE *stream);

/**
 * @brief Buffer behind a memory stream.
 *
 * @param stream Stream.
 * @param buf Receives the buffer.
 * @param buflen Receives its length.
 */
void mem_get_buf(MEMFILE *stream, void **buf, size_t *buflen);

/**
 * @brief Close a memory stream.
 *
 * @param stream Stream.
 */
void mem_fclose(MEMFILE *stream);

/**
 * @brief Position in a memory stream.
 *
 * @param stream Stream.
 * @return Position in bytes.
 */
long mem_ftell(MEMFILE *stream);

/**
 * @brief Seek in a memory stream.
 *
 * @param stream Stream.
 * @param offset Offset.
 * @param whence Reference of the offset.
 * @return 0 on success.
 */
int mem_fseek(MEMFILE *stream, signed long offset, mem_rel_t whence);

#endif /* #ifndef MEMIO_H */
