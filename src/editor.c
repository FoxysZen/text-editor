#include "editor.h"
#include "buffer.h"
#include "input.h"
#include "terminal.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define TAB_SIZE 4

struct Editor {
    Buffer *buf;

    size_t  screen_rows;
    size_t  screen_cols;

    size_t  scroll_rows;
    size_t  scroll_cols;

    size_t  cursor_row;
    size_t  cursor_col;

    char    exit;
    char   *filename;
};


Editor *editor_create(void)
{
    Editor *e = calloc(1, sizeof(Editor));
    if (!e) return NULL;
    e->buf = buffer_create();
    if (!e->buf)
    {
        free(e);
        return NULL;
    }
    e->exit = 0;
    return e;
}

void editor_free(Editor *e)
{
    if (!e) return;
    buffer_free(e->buf);
    free(e->filename);
    free(e);
}

int editor_open_file(Editor *e, const char *path)
{
    if (!e || !path) return -1;

    e->cursor_row = 0;
    e->cursor_col = 0;
    e->scroll_rows = 0;
    e->scroll_cols = 0;

    if (e->filename) free(e->filename);

    char *filename = malloc(strlen(path) + 1);
    if (!filename) return -1;
    e->filename = filename;
    strcpy(e->filename, path);
    editor_update_size(e);

    return buffer_load(e->buf, path);
}

int editor_update_size(Editor *e)
{
    if (!e) return -1;

    int rows, cols;
    if (terminal_get_size(&rows, &cols) < 0)
    {
        return -1;
    }
    e->screen_rows = (size_t)rows;
    e->screen_cols = (size_t)cols;

    return 0;
}
/**
 * @brief Interprets the key and does its action if possible.
 * 
 * @param e   Pointer to the editor.
 * @param key Key to interpretate.
 * @return int 0 on success, otherwise -1.
 */
int editor_process_key(Editor *e, int key)
{
    if (!e || !e->buf) return -1;

    if (key >= 32 && key <= 0x10FFFF)
    {
        if (buffer_insert_char(e->buf, (char)key, e->cursor_row, e->cursor_col) < 0)
        {
            return -1;
        }
        
        size_t len;
        buffer_row_len(buffer_get_row(e->buf, e->cursor_row), &len);
        if (e->cursor_col < len)
        {
            ++e->cursor_col;
        }
        if (e->screen_cols > 0 && e->cursor_col >= e->scroll_cols + e->screen_cols)
        {
            e->scroll_cols = e->cursor_col - e->screen_cols + 1;
        }
        return 0;
    }

    // Special key
    size_t c_row = e->cursor_row;
    size_t c_col = e->cursor_col;
    size_t num_rows;
    buffer_row_count(e->buf, &num_rows);
    switch (key)
    {
        case KEY_ARROW_UP:
            if (c_row > 0)
            {
                --e->cursor_row;
                if (e->cursor_row < e->scroll_rows) --e->scroll_rows;
            }
            break;
        case KEY_ARROW_DOWN:
            if (num_rows > 0 && c_row < num_rows - 1)
            {
                ++e->cursor_row;
                if (e->cursor_row >= e->scroll_rows + e->screen_rows)
                    ++e->scroll_rows;
            }
            break;
        case KEY_ARROW_LEFT:
            if (c_col > 0)
            {
                --e->cursor_col;
                if (e->cursor_col < e->scroll_cols) 
                    e->scroll_cols = e->cursor_col;
            }
            break;
        case KEY_ARROW_RIGHT:
        {
            size_t len;
            buffer_row_len(buffer_get_row(e->buf, c_row), &len);
            if (len >= 1 && c_col < len - 1)
            {
                ++e->cursor_col;
                if (e->cursor_col >= e->scroll_cols + e->screen_cols)
                    ++e->scroll_cols;
            }
            break;
        }
        case KEY_HOME:
            e->cursor_row = 0;
            e->cursor_col = 0;
            e->scroll_rows = 0;
            e->scroll_cols = 0;
            break;
        case KEY_END:
        {
            if (num_rows > 0)
            {
                e->cursor_row = num_rows - 1;
                size_t len = 0;
                buffer_row_len(buffer_get_row(e->buf, e->cursor_row), &len);
                
                if (len > 0) e->cursor_col = len - 1;
                else e->cursor_col = 0;
                e->scroll_rows = e->cursor_row;
                
                if (e->screen_cols > 0 &&
                    e->cursor_col >= e->scroll_cols + e->screen_cols)
                {
                    e->scroll_cols = e->cursor_col - e->screen_cols + 1;
                }
                else
                {
                    e->scroll_cols = 0;
                }
            }
            break;
        }
        case KEY_PAGE_UP:
            if (c_row >= 10)
            {
                e->cursor_row -= 10;
                e->scroll_rows = e->cursor_row;
            }
            else
            {
                e->cursor_row = 0;
                e->scroll_rows = 0;    
            }
            break;
        case KEY_PAGE_DOWN:
            if (num_rows > 11 && c_row < num_rows - 11)
            {
                e->cursor_row += 10;
                e->scroll_rows =  e->cursor_row;   
            }
            else
            {
                if (num_rows >= 1)
                    e->cursor_row = num_rows - 1;
                else e->cursor_row = 0;
                e->scroll_rows = e->cursor_row;
            }
            break;
        // Edit / Control
        case KEY_BACKSPACE:
            if (buffer_delete_char(e->buf, c_row, c_col, 1) < 0)
                return -1;
            if (c_col > 0)
            {
                --e->cursor_col;
                if (e->cursor_col < e->scroll_cols)
                    e->scroll_cols = e->cursor_col;
            }
            break;
        case KEY_DELETE:
            if (buffer_delete_char(e->buf, c_row, c_col, 1) < 0)
                return -1;
            break;
        case KEY_ENTER:
            if (buffer_insert_newline(e->buf, c_row, c_col) < 0)
                return -1;
            e->cursor_row = c_row + 1;
            e->cursor_col = 0;
            e->scroll_cols = 0;
            if (e->cursor_row >= e->scroll_rows + e->screen_rows)
            {
                ++e->scroll_rows;
            }
            break;
        case KEY_TAB:
            for (size_t i = 0; i < TAB_SIZE; ++i)
            {
                if (buffer_insert_char(e->buf, ' ', c_row, c_col + i) < 0)
                    return -1;
            }
            e->cursor_col = c_col + TAB_SIZE;
            if (e->screen_cols > 0 && e->cursor_col >= e->scroll_cols + e->screen_cols)
            {
                e->scroll_cols = e->cursor_col - e->screen_cols + 1;
            }
            break;
        case CTRL_KEY('q'):
            e->exit = 1;
            break;
        case KEY_ESC:
        case KEY_INSERT:
        case KEY_NONE:
        case KEY_UNKNOWN:
            break;
    }

    return 0;
}

int editor_should_quit(const Editor * e)
{
    if (!e) return 1; // If no editor -> exit

    return e->exit;
}

const Buffer *editor_get_buffer(const Editor *e)
{
    if (!e) return NULL;

    return e->buf;
}

const char *editor_get_filename(const Editor *e)
{
    if (!e) return NULL;

    return e->filename;
}

int editor_get_cursor(const Editor *e, size_t *out_row, size_t *out_col)
{
    if (!e || !out_row || !out_col) return -1;

    *out_row = e->cursor_row;
    *out_col = e->cursor_col;

    return 0;
}

int editor_get_scroll(const Editor *e, size_t *out_row, size_t *out_col)
{
    if (!e || !out_row || !out_col) return -1;

    *out_row = e->scroll_rows;
    *out_col = e->scroll_cols;

    return 0;
}

int editor_get_screen_size(const Editor *e, size_t *out_rows, size_t *out_cols)
{
    if (!e || !out_rows || !out_cols) return -1;

    *out_rows = e->screen_rows;
    *out_cols = e->screen_cols;

    return 0;
}
