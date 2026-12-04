
#include "i2c_bus.h"
#include "cmsis_os.h"
#include "FreeRTOS.h"
#include "semphr.h"

static StaticSemaphore_t bus_mutex_mem;     /* static: no heap used */
static osMutexId_t bus_mutex;

void i2c_bus_init(void)
{
    const osMutexAttr_t attr = {
        .name      = "i2c1",
        .attr_bits = osMutexPrioInherit,
        .cb_mem    = &bus_mutex_mem,
        .cb_size   = sizeof bus_mutex_mem,
    };

    bus_mutex = osMutexNew(&attr);
}

void i2c_bus_lock(void)
{
    if (bus_mutex != NULL && osKernelGetState() == osKernelRunning)
    {
        osMutexAcquire(bus_mutex, osWaitForever);
    }
}

void i2c_bus_unlock(void)
{
    if (bus_mutex != NULL && osKernelGetState() == osKernelRunning)
    {
        osMutexRelease(bus_mutex);
    }
}
