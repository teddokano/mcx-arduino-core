/* Stands in for the SDK's components/osa: its bare-metal version defines
 * SysTick_Handler(), which is the core's (millis()). With
 * USB_DEVICE_CONFIG_USE_TASK 0 the stack only creates and destroys mutexes,
 * and its critical sections don't go through them. */
#ifndef USB_SPIKE_OSA_H
#define USB_SPIKE_OSA_H

#include "fsl_common.h"

typedef void *osa_mutex_handle_t;
typedef enum { KOSA_StatusSuccess = 0, KOSA_StatusError = 1 } osa_status_t;

#define OSA_MUTEX_HANDLE_SIZE         (4U)
#define OSA_MUTEX_HANDLE_DEFINE(name) uint32_t name[1]
#define OSA_SR_ALLOC()                uint32_t osaCurrentSr
#define OSA_ENTER_CRITICAL()          (osaCurrentSr = DisableGlobalIRQ())
#define OSA_EXIT_CRITICAL()           EnableGlobalIRQ(osaCurrentSr)

static inline osa_status_t OSA_MutexCreate(osa_mutex_handle_t h) { (void)h; return KOSA_StatusSuccess; }
static inline osa_status_t OSA_MutexDestroy(osa_mutex_handle_t h) { (void)h; return KOSA_StatusSuccess; }
static inline osa_status_t OSA_MutexLock(osa_mutex_handle_t h, uint32_t ms) { (void)h; (void)ms; return KOSA_StatusSuccess; }
static inline osa_status_t OSA_MutexUnlock(osa_mutex_handle_t h) { (void)h; return KOSA_StatusSuccess; }

#endif
