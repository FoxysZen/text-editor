#ifndef BUFFER_H
#define BUFFER_H

#include <stddef.h>

typedef struct Row Row;
typedef struct Buffer Buffer;

/**
 * @brief Creates a new buffer.
 * 
 * @return Buffer* Pointer to the new buffer.
 */
Buffer *buffer_create(void);
/**
 * @brief Frees memory of the buffer.
 * 
 * @param buf Pointer to the buffer to free. If it is NULL, function returns.
 */
void buffer_free(Buffer *buf);

/**
 * @brief Loads a text file in the buffer. If the file does not exist, the 
 *        buffer will be initialized to one empty line.
 * 
 * @param buf  Pointer to the buffer to load in.
 * @param path Path to the file to load.
 * @return int 0 if load is successful, on error -1.
 */
int buffer_load(Buffer *buf, const char *path);
/**
 * @brief Saves the buffer in the file in disk.
 * 
 * @param buf  Pointer to the buffer to save.
 * @param path Path of the file to save.
 * @return int 0 if save is successful, otherwise -1
 */
int buffer_save(Buffer *buf, const char *path);

/**
 * @brief Inserts a newline in (row, col)
 * 
 * @param buf Pointer to the buffer where the character will be inserted.
 * @param row The row where the newline will be inserted.
 * @param col The col where the newline will be inserted.
 * @return int 0 if the character was inserted, otherwise -1.
 */
int buffer_insert_newline(Buffer *buf, size_t row, size_t col);
/**
 * @brief Inserts a character in (row, col).
 * 
 * @param buf Pointer to the buffer where the character will be inserted.
 * @param c   The character to insert.
 * @param row The row where the character will be inserted.
 * @param col The col where the character will be inserted.
 * @return int 0 if the character was inserted, otherwise -1.
 */
int buffer_insert_char(Buffer *buf, char c, size_t row, size_t col);
/**
 * @brief Deletes the character in (row, col).
 * 
 * @param buf       Pointer to the buffer where the character will be deleted.
 * @param row       The row where the character will be deleted.
 * @param col       The col where the character will be deleted.
 * @param backspace Indicates if the delete was a backspace.
 * @return int 0 if the character was deleted, otherwise -1.
 */
int buffer_delete_char(Buffer *buf, size_t row, size_t col, int backspace);

/**
 * @brief Gets the number of rows in the buffer.
 * 
 * @param buf       Pointer to the buffer.
 * @param out_count Pointer to store the number of rows.
 * @return int 0 on success. On error -1.
 */
int buffer_row_count(const Buffer *buf, size_t *out_count);
/**
 * @brief Gets the row data of the buffer.
 * 
 * @param buf Pointer to the buffer.
 * @param row The number of the row.
 * @return const Row* Constant pointer to the row.
 */
const Row *buffer_get_row(const Buffer *buf, size_t row);
/**
 * @brief Tells if the buffer is unsaved.
 * 
 * @param buf Pointer to the buffer to check.
 * @return int 1 if it is unsaved, 0 if no change was made.
 */
int buffer_is_dirty(const Buffer *buf);

/**
 * @brief Gets the text inside a row.
 * 
 * @param r The row that contains the line.
 * @return const char* Line of text in that row.
 */
const char *buffer_row_text(const Row *r);
/**
 * @brief Gets the length of the text in the row.
 * 
 * @param r       The row to check.
 * @param out_len Pointer to store the length.
 * @return int 0 if success, otherwise -1.
 */
int buffer_row_len(const Row *r, size_t *out_len);

#endif /* BUFFER_H */