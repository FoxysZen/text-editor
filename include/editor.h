#ifndef EDITOR_H
#define EDITOR_H

#include "buffer.h"
#include <stddef.h>

typedef struct Editor Editor;

/**
 * @brief Creates the editor with its buffer.
 * 
 * @return Editor* Pointer to the editor on success, otherwise NULL.
 */
Editor *editor_create(void);
/**
 * @brief Frees the memory allocated for the editor and its buffer.
 * 
 * @param e Pointer to the editor.
 */
void editor_free(Editor *e);
/**
 * @brief Opens the file and fills the buffer. If the file does not exist, the 
 *        buffer is initialized with one empty line.
 * 
 * @param e    Constant pointer to the editor.
 * @param path The path of the file.
 * @return int 0 on success, otherwise -1;
 */
int editor_open_file(Editor *e, const char *path);

/**
 * @brief Checks the window parameters and updates the editor.
 * 
 * @param e Pointer to the editor.
 * @return int 0 on success, otherwise -1.
 */
int editor_update_size(Editor *e);
/**
 * @brief Interprets the key and does its action if possible.
 * 
 * @param e   Pointer to the editor.
 * @param key Key to interpretate.
 * @return int 0 on success, otherwise -1.
 */
int editor_process_key(Editor *e, int key);
/**
 * @brief Tells when to exit the main loop.
 * 
 * @param e Constant pointer to the editor.
 * @return int 1 if needs to exit, otherwise 0.
 */
int editor_should_quit(const Editor * e);

/**
 * @brief Gets the buffer pointer with the current information.
 * 
 * @param e Constant pointer to the editor.
 * @return const Buffer* Constant pointer to the buffer.
 */
const Buffer *editor_get_buffer(const Editor *e);
/**
 * @brief Gets the name of the opened file.
 * 
 * @param e Constant pointer to the editor.
 * @return const char* The name of the file.
 */
const char *editor_get_filename(const Editor *e);
/**
 * @brief Gets the cursor position in the file.
 * 
 * @param e       Constant pointer to the editor.
 * @param out_row Return pointer to the row of the cursor.
 * @param out_col Return pointer to the col of the cursor.
 * @return int 0 on success, otherwise -1.
 */
int editor_get_cursor(const Editor *e, size_t *out_row, size_t *out_col);
/**
 * @brief Gets the first row and column that is seen in the screen.
 * 
 * @param e       Constant pointer to the editor.
 * @param out_row Return pointer to the first row seen.
 * @param out_col Return pointer to the first column seen.
 * @return int 0 on success, otherwise -1.
 */
int editor_get_scroll(const Editor *e, size_t *out_row, size_t *out_col);
/**
 * @brief Gets the current screen size.
 * 
 * @param e        Constant pointer to the editor.
 * @param out_rows Return pointer with the number of rows of the screen.
 * @param out_cols Return pointer with the number of columns of the screen.
 * @return int 0 on success, otherwise -1.
 */
int editor_get_screen_size(const Editor *e, size_t *out_rows, size_t *out_cols);

#endif /* EDITOR_H */