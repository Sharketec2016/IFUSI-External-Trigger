#include "ifusi_fifo.h"
#include "ifusi_error.h"
#include <stdlib.h>

const char *fifo_tag = "ifusi_fifo";

bool fifo_put(fifo_t* fifo, uint8_t data);
bool fifo_get(fifo_t* fifo, uint8_t* data);
bool fifo_isFull(fifo_t* fifo);
bool fifo_isEmpty(fifo_t* fifo);


static fifo_vt_t vt = {
    .FIFO_Put = fifo_put,
    .FIFO_Get = fifo_get,
    .FIFO_IsFull = fifo_isFull,
    .FIFO_IsEmpty = fifo_isEmpty
};

fifo_t* FIFO_Init(size_t size)
{
    if (size < 1)
    {
        ESP_LOGE(fifo_tag, "Passed size for fifo init was less than minimum size of 1 : %d", size);
        return NULL;
    }

    fifo_t *fifo = (fifo_t*)malloc(sizeof(fifo_t));
    fifo->head = fifo->tail = fifo->current_size = fifo->read = 0;
    fifo->max_size = size;

    fifo->buffer = (uint8_t*)malloc(sizeof(uint8_t)*size);

    if (!fifo->buffer)
    {
        ESP_LOGE(fifo_tag, "Could not allocate memory for fifo");
        return NULL;
    }
    fifo->vt = &vt;

    return fifo;
}

bool FIFO_Delete(fifo_t* fifo)
{
    if (!fifo)
    {
        ESP_LOGE(fifo_tag, "Could not delete fifo. Fifo pointer was NULL");
        return false;
    }
    free(fifo->buffer);
    free(fifo);

    return true;
}

bool fifo_put(fifo_t* fifo, uint8_t data)
{
    if (!fifo)
    {
        ESP_LOGE(fifo_tag, "Fifo pointer was null. Could not put new items into fifo");
        return false;
    }

    if ( (fifo->head + 1) == fifo->tail )
    {
        ESP_LOGE(fifo_tag, "Cannot push new data. Head and Tail at the same index");
        return false;
    }

    fifo->head = (fifo->head + 1) % fifo->max_size;
    fifo->buffer[fifo->head] = data;
    fifo->current_size++;

    return true;
}

bool fifo_get(fifo_t* fifo, uint8_t* data)
{
    if (!fifo)
    {
        ESP_LOGE(fifo_tag, "Fifo pointer was null. Could not get data from fifo");
        return false;
    }


    
    fifo->tail = (fifo->tail + 1) % fifo->max_size;
    *data = fifo->buffer[fifo->tail];
    fifo->current_size--;
    return true;

}

bool fifo_isFull(fifo_t* fifo)
{
    return fifo->current_size == fifo->max_size;
}

bool fifo_isEmpty(fifo_t* fifo)
{
    return fifo->current_size == 0;
}
