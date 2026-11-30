#include "buffer.h"
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Row {
    char *line;
    size_t length;
    size_t cap;
};

struct Buffer {
    Row *row;
    size_t num_rows;
    size_t cap_rows;
    int dirty;
};

Buffer *buffer_create(void)
{
    Buffer *buf = calloc(1, sizeof(Buffer));
    if (!buf) return NULL;
    return buf;
}

void buffer_free(Buffer *buf)
{
    if (!buf) return;

    for (size_t i = 0; i < buf->num_rows; ++i)
    {
        free(buf->row[i].line);
    }
    free(buf->row);
    free(buf);
}

static void clean_buffer(Buffer *buf)
{
    for (size_t i = 0; i < buf->num_rows; ++i)
    {
        free(buf->row[i].line);
    }
    free(buf->row);
    buf->row = NULL;
    buf->num_rows = 0;
    buf->cap_rows = 0;
    buf->dirty = 0;
}

static void cleanup(Buffer *buf, FILE *file, char *line)
{
    clean_buffer(buf);

    free(line);
    fclose(file);
}

static int create_one_empty_line(Buffer *buf)
{
    if (buf->num_rows == 0)
    {
        size_t new_cap = buf->cap_rows;
        if (new_cap == 0) new_cap = 16;
        Row *new_rows = realloc(buf->row, new_cap * sizeof(*new_rows));
        if (!new_rows)
        {
            return -1;
        }

        buf->row = new_rows;
        buf->cap_rows = new_cap;
    }

    size_t row_cap = 16;
    char *row = malloc(row_cap);
    if (!row)
    {
        return -1;
    }
    row[0] = '\0';
    buf->row[0].line = row;
    buf->row[0].length = 0;
    buf->row[0].cap = row_cap;
    buf->num_rows = 1;

    return 0;
}

int buffer_load(Buffer *buf, const char *path)
{
    if (!buf || !path) return -1;

    clean_buffer(buf);

    FILE *file = fopen(path, "r");
    if (!file)
    {
        if (errno == ENOENT)
        {
            return create_one_empty_line(buf);
        }
        else
        {
            return -1;
        }
    }
        

    char *line = NULL;
    int length = 0;
    size_t cap = 0;
    ssize_t nread = 0;
    nread = getline(&line, &cap, file);
    while (nread > 0)
    {
        length = (int)nread;
        if (buf->num_rows == buf->cap_rows)
        {
            size_t new_cap = 0;
            if (buf->cap_rows == 0)
            {
                new_cap = 16;
            }
            else
            {
                new_cap = buf->cap_rows * 2;
            }

            Row *new_rows = realloc(buf->row, new_cap * sizeof(*new_rows));
            if (!new_rows)
            {
                cleanup(buf, file, line);
                return -1;
            }

            buf->row = new_rows;
            buf->cap_rows = new_cap;
        }

        // Avoid the newline chars
        if (line[length - 1] == '\n') --length;
        if (length > 0 && line[length - 1] == '\r') --length;

        size_t row_cap = ((size_t)length + 1) * 2;
        char *row = malloc(row_cap);
        if (!row)
        {
            cleanup(buf, file, line);
            return -1;
        }

        buf->row[buf->num_rows].line = row;
        buf->row[buf->num_rows].length = length;
        buf->row[buf->num_rows].cap = row_cap;

        for (size_t j = 0; j < (size_t)length; ++j)
        {
            row[j] = line[j];
        }
        row[length] = '\0'; // Make it usable

        ++buf->num_rows;
        nread = getline(&line, &cap, file);
    }

    int ret = 0;
    if (ferror(file) != 0)
    {
        ret = -1;
        clean_buffer(buf);
    }

    free(line);
    fclose(file);

    return ret;
}

int buffer_save(Buffer *buf, const char *path)
{
    if (!buf || !path) return -1;
    if (buf->num_rows > 0 && !buf->row) return -1;

    FILE *file = fopen(path, "w");
    if (!file) return -1;

    for (size_t i = 0; i < buf->num_rows; ++i)
    {
        if (!buf->row[i].line && buf->row[i].length > 0)
        {
            if (fclose(file) != 0) return -1;
            return -1;
        }

        if (buf->row[i].line && buf->row[i].length > 0)
        {
            size_t tmp = fwrite(buf->row[i].line, 1, buf->row[i].length, file);
            if (tmp != buf->row[i].length)
            {
                if (fclose(file) != 0) return -1;
                return -1;
            }
        }

        if (fputc('\n', file) == EOF)
        {
            if (fclose(file) != 0) return -1;
            return -1;
        }
    }

    if (ferror(file) != 0)
    {
        if (fclose(file) != 0) return -1;
        return -1;
    }

    if (fclose(file) != 0) return -1;

    buf->dirty = 0;

    return 0;
}

int buffer_row_count(const Buffer *buf, size_t *out_count)
{
    if (!buf || !out_count) return -1;

    *out_count = buf->num_rows;
    return 0;
}

const Row *buffer_get_row(const Buffer *buf, size_t row)
{
    if (!buf) return NULL;
    if (!buf->row || row >= buf->num_rows) return NULL;

    return &buf->row[row];
}

int buffer_is_dirty(const Buffer *buf)
{
    if (!buf) return -1;

    return buf->dirty;
}

const char *buffer_row_text(const Row *r)
{
    if (!r) return NULL;

    return r->line;
}

int buffer_row_len(const Row *r, size_t *out_len)
{
    if (!r || !out_len) return -1;

    *out_len = r->length;

    return 0;
}

int buffer_insert_newline(Buffer *buf, size_t row, size_t col)
{
    if (!buf || !buf->row || row >= buf->num_rows) return -1;

    if (row == buf->num_rows - 1 && col >= buf->row[row].length)
    {
        size_t new_num_rows = buf->num_rows + 1;
        if (buf->num_rows >= buf->cap_rows) // Needs space
        {
            size_t new_cap = new_num_rows * 2;
            Row *new_rows = realloc(buf->row, sizeof(Row) * new_cap);
            if (!new_rows) return -1;
            buf->row = new_rows;
            buf->cap_rows = new_cap;
        }
        
        buf->row[row + 1].line = malloc(1);
        if (!buf->row[row + 1].line) return -1;
        buf->row[row + 1].line[0] = '\0';
        buf->row[row + 1].length = 0;
        buf->row[row + 1].cap = 1;
    }
    else
    {
        if (col > buf->row[row].length)
        {
            col = buf->row[row].length;
        }
        // Create one more row if no space left
        size_t new_num_rows = buf->num_rows + 1;
        if (new_num_rows >= buf->cap_rows)
        {
            size_t new_cap = new_num_rows * 2;
            Row *new_rows = realloc(buf->row, sizeof(Row) * new_cap);
            if (!new_rows) return -1;
            buf->row = new_rows;
            buf->cap_rows = new_cap;
        }

        // Separate row
        size_t new_len = buf->row[row].length - col;
        char *new_line = malloc(new_len + 1);
        if (!new_line) return -1;

        // Move row + 1 and below 1 under
        size_t rows = buf->num_rows - row;
        memmove(&buf->row[row + 1], &buf->row[row], sizeof(Row) * rows);

        buf->row[row + 1].line = new_line;

        if (new_len > 0 && buf->row[row].line)
        {
            memmove(buf->row[row + 1].line, buf->row[row].line + col, new_len + 1);
        }
        else if (new_len == 0)
        {
            new_line[0] = '\0';
        }
        if (buf->row[row].line) buf->row[row].line[col] = '\0';
        buf->row[row].length = col;
        buf->row[row + 1].length = new_len;
        buf->row[row + 1].cap = new_len + 1;
    }
    
    ++buf->num_rows;
    buf->dirty = 1;
    return 0;
}

int buffer_insert_char(Buffer *buf, char c, size_t row, size_t col)
{
    if (!buf || !c || !buf->row || row >= buf->num_rows) return -1;

    Row *r = &buf->row[row];
    if (!r->line && r->length > 0) return -1;
    if (col > r->length) col = r->length;

    if (!r->line || r->length + 2 > r->cap) // +2 -> 'c' + '\0'
    {
        size_t new_cap;
        if (r->cap == 0)
        {
            new_cap = 32;
        }
        else
        {
            new_cap = r->cap * 2;
        }

        char *new_line = realloc(r->line, new_cap);
        if (!new_line) return -1;
        if (!r->line) new_line[0] = '\0';
        r->line = new_line;
        r->cap = new_cap;
    }

    // Move everything one position to the right
    memmove(r->line + col + 1, r->line + col, r->length - col + 1);

    r->line[col] = c;
    ++r->length;
    buf->dirty = 1;

    return 0;
}

int buffer_delete_char(Buffer *buf, size_t row, size_t col, int backspace)
{
    if (!buf || !buf->row || row >= buf->num_rows) return -1;

    Row *r = &buf->row[row];
    if (!r->line && r->length > 0) return -1;
    if (col > r->length) col = r->length;

    if (backspace) // <-
    {
        if (col != 0) // Normal case
        {
            memmove(r->line + col - 1, r->line + col, r->length - col + 1);
            --r->length;
            buf->dirty = 1;
        }
        else // Add lines
        {
            if (row == 0) return 0; // Nothing to delete

            if (!buf->row[row - 1].line) return -1;
            Row *pre = &buf->row[row - 1];

            size_t new_len = pre->length + r->length;
            if ((new_len + 1 > pre->cap)) // Needs space
            {
                char *line = realloc(pre->line, (new_len + 1) * 2);
                if (!line) return -1;
                
                pre->line = line;
                pre->cap = (new_len + 1) * 2;
            }

            if (r->length > 0 && r->line)
            {
                memmove(pre->line + pre->length, r->line, r->length);
            }
            pre->line[new_len] = '\0';

            // Move all below layers 1 up
            free(r->line);
            size_t rows = buf->num_rows - row - 1;
            memmove(&buf->row[row], &buf->row[row + 1], sizeof(Row) * rows);

            pre->length = new_len;
            --buf->num_rows;
            buf->dirty = 1;
        }
    }
    else // ->
    {
        if (col < r->length) // Normal case
        {
            memmove(r->line + col, r->line + col + 1, r->length - col);
            --r->length;
            buf->dirty = 1;
        }
        else // Add lines
        {
            if (row + 1 >= buf->num_rows) return 0;
            // row = row + row+1
            if (!buf->row[row + 1].line) return -1;
            Row *nxt = &buf->row[row + 1];

            size_t new_len = r->length + nxt->length;
            if (new_len + 1 > r->cap) // Needs space
            {
                char *line = realloc(r->line, (new_len + 1) * 2);
                if (!line) return -1;

                r->line = line;
                r->cap = (new_len + 1) * 2;
            }

            if (nxt->length > 0 && nxt->line)
            {
                memmove(r->line + r->length, nxt->line, nxt->length);
            }
            r->line[new_len] = '\0';

            // Move all below layers 1 up
            free(nxt->line);
            size_t rows = buf->num_rows - row - 2;
            memmove(&buf->row[row + 1], &buf->row[row + 2], sizeof(Row) * rows);

            r->length = new_len;
            --buf->num_rows;
            buf->dirty = 1;
        }
    }

    return 0;
}
