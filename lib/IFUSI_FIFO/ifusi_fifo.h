#ifndef __IFUSI_FIFO_H
#define __IFUSI_FIFO_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef struct FIFO_T fifo_t;

typedef struct {
    bool (*FIFO_Put)(fifo_t *fifo, uint8_t data);
    bool (*FIFO_Get)(fifo_t *fifo, uint8_t *data);
    bool (*FIFO_IsFull)(fifo_t *fifo);
    bool (*FIFO_IsEmpty)(fifo_t *fifo);
}fifo_vt_t;

struct FIFO_T {
    uint8_t *buffer;      /**< Pointer to the buffer that holds the data */
    size_t head;         /**< Index of the head of the FIFO */
    size_t tail;         /**< Index of the tail of the FIFO */
    size_t read;
    size_t max_size;     /**< Maximum size of the FIFO */
    size_t current_size; /**< Current number of elements in the FIFO */
    fifo_vt_t *vt;       /**< Pointer to the virtual table for FIFO operations */

};



fifo_t* FIFO_Init(size_t size);
bool FIFO_Delete(fifo_t* fifo);


#endif // __IFUSI_FIFO_H